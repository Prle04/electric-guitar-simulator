#pragma once
#include <array>
#include <atomic>
#include <mutex>
#include <thread>
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOGDI
#define NOGDI
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmsystem.h>
class GuitarAudio {
public:
    GuitarAudio();
    ~GuitarAudio();
    bool start();
    void pluck(int stringIndex, int midi);
    void setControls(const std::array<float, 4>& knobs, int pickupPosition);
    void setAmpControls(const std::array<float, 6>& ampKnobs);
private:
    struct Voice { double phase = 0, frequency = 0, level = 0, neckLow = 0, bridgeLow = 0; };
    std::array<Voice, 6> voices{};
    std::array<float, 4> controls{ {1.f,1.f,1.f,1.f} }; // neck vol, bridge vol, neck tone, bridge tone
    std::array<float, 6> ampControls{ {0.3f,0.f,0.5f,0.5f,0.5f,0.7f} };
    double bassState = 0, midState = 0;
    int pickup = 1; // 0 neck, 1 both, 2 bridge
    std::mutex mutex;
    std::atomic<bool> running{ false };
    std::thread worker;
    HWAVEOUT device = nullptr;
    HANDLE eventHandle = nullptr;
    void stream();
};