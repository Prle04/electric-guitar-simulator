#pragma once
#include <cmath>


namespace GuitarLayout {
    constexpr float Scale = 24.75f;                 
    constexpr float BridgeX = 7.64f;
    constexpr float NutX = BridgeX + Scale;
    constexpr float TailpieceX = 6.17f;
    constexpr float BridgePickupX = 9.24f;
    constexpr float NeckPickupX = 13.3f;
    constexpr float ViewCenterX = 18.95f;           

    //Vraca X koordinatu praga na giatri
    inline float fretX(int fret) {
        return NutX - Scale * (1.0f - std::pow(2.0f, -fret / 12.0f));
    }

    
    //Kraj (logicki pocetak fretborda)
    inline float fretboardEndX() {
        return fretX(22) - 0.28f;
    }

    constexpr float FretboardHalfAtNut = 0.85f;
    constexpr float FretboardHalfAtEnd = 1.12f;


    //Odredjujemo koliko se fretbord siri i kolika je sirina na odredjenom delu.
    inline float fretboardSlope() {
        return (FretboardHalfAtEnd - FretboardHalfAtNut) / (NutX - fretboardEndX());
    }
    inline float fretboardHalfWidth(float x) {
        return FretboardHalfAtNut + (NutX - x) * fretboardSlope();
    }


    //Podesavamo pozicije vrata i ovih cuda za stimovanje nmg se setim imena :)
    inline float headstockHalfAt(float x) {
        return 1.25f + (x - (NutX + 1.25f)) * (0.35f / 4.15f);
    }
    constexpr float TunerOffset[3] = { 1.86f, 3.06f, 4.26f };
    inline float tunerX(int k) { return NutX + TunerOffset[k]; }
    inline float postX(int i) { return tunerX(i < 3 ? i : 5 - i); }
    inline float postY(int i) {
        const float y[3] = { 0.92f, 1.02f, 1.12f };
        return i < 3 ? y[i] : -y[5 - i];
    }



    //Info o zicama tipa gornje 3 su obmnotane i metalom
    constexpr int StringCount = 6;
    constexpr float Gauge[StringCount] = { 0.046f, 0.036f, 0.026f, 0.017f, 0.013f, 0.010f };
    constexpr bool Wound[StringCount] = { true, true, true, false, false, false };
    constexpr float Compensation[StringCount] = { -0.10f, -0.07f, -0.04f, -0.08f, -0.05f, -0.02f };


    //Racunamo polozaje zica jer ima mnogo faktora koji uticu tipa most nije savrseno prav
    inline float stringYAtBridge(int i) { return 1.02f - 0.408f * i; }
    inline float stringYAtNut(int i) { return 0.71f - 0.284f * i; }
    inline float stringYAtTailpiece(int i) { return 0.98f - 0.392f * i; }

    constexpr float BridgeSlant = 0.04f;
    inline float bridgeXAt(float y) { return BridgeX - BridgeSlant * y; }
    inline float saddleX(int i) { return bridgeXAt(stringYAtBridge(i)) + Compensation[i]; }

    //Za bilo koji X odredjuje Y na zici jer zica ne ide ravno vec malo ima nagib pa treba interpolacija
    inline float stringYAt(int i, float x) {
        float a = saddleX(i);
        return stringYAtBridge(i) + (stringYAtNut(i) - stringYAtBridge(i)) * (x - a) / (NutX + 0.1f - a);
    }

    
}
