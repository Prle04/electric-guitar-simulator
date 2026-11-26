#pragma once
#include <array>
#include <vector>
#include "../Rendering/Renderer.h"
class GuitarStrings {
public:
    void build(Renderer& r);
    void update(Renderer& r, float inchesPerPixel, double time);
    void pluck(int stringIndex, double time);
    bool active(double time) const;
private:
    struct Segment { int string; Vec2 a, b; float shadowOffset; int shadowItem, stringItem; };
    std::vector<Segment> segments;
    std::array<double, 6> lastPluck{};
    std::array<float, 6> strength{};
    float lastPixel = -1.0f;
};
