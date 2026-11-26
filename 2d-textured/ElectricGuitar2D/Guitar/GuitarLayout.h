#pragma once
#include <cmath>


namespace GuitarLayout {
    constexpr float Scale = 24.75f;                
    constexpr float BridgeX = 7.64f;
    constexpr float NutX = BridgeX + Scale;
    constexpr float ViewCenterX = 18.95f;          

    //Pozicija za sliku
    constexpr float TextureLeft = -1.6f, TextureRight = 39.6f;
    constexpr float TextureBottom = -8.6f, TextureTop = 7.594336f;

    //Polozaj praga
    inline float fretX(int fret) {
        return NutX - Scale * (1.0f - std::pow(2.0f, -fret / 12.0f));
    }

    //Kraj fretboarda
    inline float fretboardEndX() { return fretX(22) - 0.28f; }

    //Sve zice i pozicija
    constexpr int StringCount = 6;
    constexpr float Gauge[StringCount] = { 0.046f, 0.036f, 0.026f, 0.017f, 0.013f, 0.010f };
    constexpr bool Wound[StringCount] = { true, true, true, false, false, false };
    constexpr float Compensation[StringCount] = { -0.10f, -0.07f, -0.04f, -0.08f, -0.05f, -0.02f };

    //Pozicija svake zice na tri mesta jer zica nije paralelna sa fretboardom
    inline float stringYAtBridge(int i) { return 1.02f - 0.408f * i; }
    inline float stringYAtNut(int i) { return 0.71f - 0.284f * i; }
    inline float stringYAtTailpiece(int i) { return 0.98f - 0.392f * i; }

    //Most nije bas prav pa i to utice na poziciju
    constexpr float BridgeSlant = 0.04f;
    inline float bridgeXAt(float y) { return BridgeX - BridgeSlant * y; }
    inline float saddleX(int i) { return bridgeXAt(stringYAtBridge(i)) + Compensation[i]; }

    //Vraca Y za X na zici i
    inline float stringYAt(int i, float x) {
        float a = saddleX(i);
        return stringYAtBridge(i) + (stringYAtNut(i) - stringYAtBridge(i)) * (x - a) / (NutX + 0.1f - a);
    }

    //Opisuje glavu gitare i tamo ono cudo za stimovanje stade mi mozak :)
    constexpr float TunerOffset[3] = { 1.86f, 3.06f, 4.26f };

    inline float tunerX(int k) { 
        return NutX + TunerOffset[k];
    }
    inline float postX(int i) { 
        return tunerX(i < 3 ? i : 5 - i);
    }
    inline float postY(int i) {
        const float y[3] = { 0.92f, 1.02f, 1.12f };
        return i < 3 ? y[i] : -y[5 - i];
    }

    // Potenciometri: neck volume, bridge volume, neck tone, bridge tone
    constexpr float KnobX[4] = { 3.17f, 5.68f, 4.29f, 6.69f };
    constexpr float KnobY[4] = { -3.08f, -3.29f, -4.86f, -5.06f };
    constexpr float KnobRadius = 0.52f;

    // Prekidac za pickup-ove (centar podloske) i njegov vrh
    constexpr float SwitchX = 15.27f, SwitchY = 3.06f;
    constexpr float SwitchTipHalf = 0.16f;     
}
