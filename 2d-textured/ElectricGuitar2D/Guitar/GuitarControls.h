#pragma once
#include <array>
#include "../Rendering/Renderer.h"


class GuitarControls {
    std::array<int, 4> pointers{ {-1,-1,-1,-1} };
    int switchTip = -1;
public:
    bool build(Renderer& r);
    void update(Renderer& r, const std::array<float, 4>& levels, int position, float switchDrag);
};
