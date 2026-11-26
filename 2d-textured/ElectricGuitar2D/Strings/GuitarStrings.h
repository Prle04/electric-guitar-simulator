#pragma once
#include <array>
#include <vector>
#include "../Rendering/Renderer.h"

// 6 zica, svaka iz 3 dela: rep-most, most-kraj, kraj - glava.
class GuitarStrings {
public:
    bool build(Renderer& r);
    void update(Renderer& r, float inchesPerPixel, double time);
    void pluck(int stringIndex, double time);
    bool active(double time) const;
private:
    struct Segment { int string; Vec2 a, b; float shadowOffset; int shadowItem, stringItem; bool vibrates; };
    std::vector<Segment> segments;
    std::array<double, 6> lastPluck{};
    std::array<float, 6> strength{}; //0 ako zica nije okinuta, da ne bi svirao na pocetku programa
};
