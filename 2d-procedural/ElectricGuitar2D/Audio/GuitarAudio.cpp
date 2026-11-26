#include "GuitarAudio.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
#pragma comment(lib,"winmm.lib")
namespace { constexpr int Rate = 44100, Frames = 882, Buffers = 4; constexpr double Pi = 3.141592653589793; }
GuitarAudio::GuitarAudio() = default;
GuitarAudio::~GuitarAudio() {
    running = false;
    if (eventHandle)
        SetEvent(eventHandle);
    if (worker.joinable())
        worker.join();
    if (device) { 
        waveOutReset(device);waveOutClose(device);
    }
    if (eventHandle)
        CloseHandle(eventHandle);
}
bool GuitarAudio::start() {
    eventHandle = CreateEvent(nullptr, FALSE, FALSE, nullptr);
    if (!eventHandle)
        return false;
    WAVEFORMATEX format{};
    format.wFormatTag = WAVE_FORMAT_PCM;
    format.nChannels = 1;
    format.nSamplesPerSec = Rate;
    format.wBitsPerSample = 16;
    format.nBlockAlign = 2;
    format.nAvgBytesPerSec = Rate * 2;
    if (waveOutOpen(&device, WAVE_MAPPER, &format, (DWORD_PTR)eventHandle, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR)
        return false;
    running = true;
    worker = std::thread(&GuitarAudio::stream, this);
    return true;
}
void GuitarAudio::pluck(int index, int midi) {
    if (index < 0 || index >= 6 || midi < 0)
        return;
    std::lock_guard<std::mutex> lock(mutex);
    auto& v = voices[index];
    v.frequency = 440.0 * std::pow(2.0, (midi - 69) / 12.0);
    v.phase = 0;
    v.level = 0.22;
    v.neckLow = 0;
    v.bridgeLow = 0;
}
void GuitarAudio::setControls(const std::array<float, 4>& knobs, int pickupPosition) {
    std::lock_guard<std::mutex> lock(mutex);
    for (int i = 0;i < 4;++i)
        controls[i] = std::max(0.0f, std::min(1.0f, knobs[i]));
    pickup = std::max(0, std::min(2, pickupPosition));
}
void GuitarAudio::setAmpControls(const std::array<float, 6>& knobs) {
    std::lock_guard<std::mutex> lock(mutex);
    for (int i = 0;i < 6;++i)
        ampControls[i] = std::max(0.f, std::min(1.f, knobs[i]));
}
void GuitarAudio::stream() {
    std::array<std::vector<int16_t>, Buffers> samples;
    std::array<WAVEHDR, Buffers> headers{};
    for (int b = 0;b < Buffers;++b) {
        samples[b].resize(Frames);
        headers[b].lpData = (LPSTR)samples[b].data();
        headers[b].dwBufferLength = Frames * 2;
    }
    int queued = 0;
    while (running) {
        bool didQueue = false;
        for (int b = 0;b < Buffers && running;++b) {
            if (headers[b].dwFlags & WHDR_INQUEUE)
                continue;
            if (headers[b].dwFlags & WHDR_PREPARED)
                waveOutUnprepareHeader(device, &headers[b], sizeof(WAVEHDR));
            {
                std::lock_guard<std::mutex> lock(mutex);
                for (int k = 0;k < Frames;++k) {
                    double mixed = 0;
                    for (auto& v : voices) {
                        if (v.level < 0.00001)
                            continue;
                        const double p = v.phase;
                        // Two differently voiced virtual pickup signals: warm neck and bright bridge.
                        const double neckWave = std::sin(p) + 0.23 * std::sin(2 * p) + 0.07 * std::sin(3 * p);
                        const double bridgeWave = std::sin(p) + 0.55 * std::sin(2 * p) + 0.30 * std::sin(3 * p) + 0.12 * std::sin(4 * p);
                        // Tone knobs control first-order low-pass cutoff (approx 300Hz..9000Hz).
                        const double nCut = 300.0 * std::pow(30.0, controls[2]);
                        const double bCut = 300.0 * std::pow(30.0, controls[3]);
                        const double nA = 1.0 - std::exp(-2.0 * Pi * nCut / Rate);
                        const double bA = 1.0 - std::exp(-2.0 * Pi * bCut / Rate);
                        v.neckLow += nA * (neckWave - v.neckLow);
                        v.bridgeLow += bA * (bridgeWave - v.bridgeLow);
                        const double nGain = controls[0] * controls[0];
                        const double bGain = controls[1] * controls[1];
                        double pickupSignal = 0.0;
                        if (pickup == 0)
                            pickupSignal = v.neckLow * nGain;
                        else if (pickup == 2)
                            pickupSignal = v.bridgeLow * bGain;
                        else 
                            pickupSignal = 0.5 * (v.neckLow * nGain + v.bridgeLow * bGain);
                        mixed += v.level * pickupSignal;
                        v.phase += 2 * Pi * v.frequency / Rate;
                        if (v.phase > 2 * Pi)
                            v.phase -= 2 * Pi;
                        v.level *= 0.99991;
                    }
                    // Preamp gain and independent overdrive intensity.
                    // With overdrive at zero, clean mode remains largely linear.
                    const double gain = 0.75 + 9.25 * ampControls[0];
                    const double drive = ampControls[1];
                    const double input = mixed * gain;
                    const double clean = input;
                    const double saturated = std::tanh(input * (1.0 + drive * 12.0)) /
                        std::tanh(1.0 + drive * 12.0);
                    const double preamp = clean * (1.0 - drive) + saturated * drive;
                    // Lightweight three-band tone shaping. Splitting the signal into
                    // low (<250Hz), middle (250-2500Hz), and high (>2500Hz).
                    const double lowAlpha = 1.0 - std::exp(-2.0 * Pi * 250.0 / Rate);
                    const double highAlpha = 1.0 - std::exp(-2.0 * Pi * 2500.0 / Rate);
                    bassState += lowAlpha * (preamp - bassState);
                    midState += highAlpha * (preamp - midState);
                    const double low = bassState;
                    const double mid = midState - bassState;
                    const double high = preamp - midState;
                    const double bassGain = std::pow(2.0, 2.0 * (ampControls[2] - 0.5));
                    const double middleGain = std::pow(2.0, 2.0 * (ampControls[3] - 0.5));
                    const double trebleGain = std::pow(2.0, 2.0 * (ampControls[4] - 0.5));
                    const double master = ampControls[5] * ampControls[5];
                    const double result = (low * bassGain + mid * middleGain + high * trebleGain) * master * 0.45;
                    // Output soft limiter protects against clipping when several strings play.
                    const double output = std::tanh(result);
                    samples[b][k] = (int16_t)(std::max(-1.0, std::min(1.0, output)) * 29000);
                }
            }
            headers[b].dwFlags = 0;
            if (waveOutPrepareHeader(device, &headers[b], sizeof(WAVEHDR)) == MMSYSERR_NOERROR) {
                if (waveOutWrite(device, &headers[b], sizeof(WAVEHDR)) == MMSYSERR_NOERROR) { 
                    didQueue = true;
                    ++queued;
                }
            }
        }
        if (!didQueue)
            WaitForSingleObject(eventHandle, 20);
    }
    waveOutReset(device);
    for (auto& h : headers)
        if (h.dwFlags & WHDR_PREPARED)
            waveOutUnprepareHeader(device, &h, sizeof(WAVEHDR));
}
