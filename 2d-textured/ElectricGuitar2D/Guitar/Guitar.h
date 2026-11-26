#pragma once
#include <array>
#include "GuitarControls.h"
#include "../Strings/GuitarStrings.h"

class Guitar {
    GuitarControls controls;
    GuitarStrings strings;
    std::array<int, 6> fretMarkers{};
public:
    bool build(Renderer& renderer);                        
    void update(Renderer& renderer, float inchesPerPixel, double time);
    void setChordFrets(Renderer& renderer, const std::array<int, 6>& frets);
    void setControls(Renderer& renderer, const std::array<float, 4>& levels, int position, float switchDrag) { controls.update(renderer, levels, position, switchDrag); }
    void pluck(int index, double time) { strings.pluck(index, time); }
    bool vibrating(double time) const { return strings.active(time); }  
};
