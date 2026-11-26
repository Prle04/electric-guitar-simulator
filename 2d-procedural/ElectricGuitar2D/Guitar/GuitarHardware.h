#pragma once
#include "../Rendering/Renderer.h"
#include <array>

// Sve sto stoji na telu: pickguard, humbuckeri, potenciometri, prekidac, most, tailpiece.
class GuitarHardware {
    std::array<int, 4> knobItems{ {-1,-1,-1,-1} };
    int switchTip = -1;
public:
    void updateControls(Renderer& r, const std::array<float, 4>& levels, int position, float switchDrag);
    void buildPickguard(Renderer& r);
    void buildPickups(Renderer& r);
    void buildControls(Renderer& r);
    void buildTailpiece(Renderer& r);
    void buildBridge(Renderer& r);
};