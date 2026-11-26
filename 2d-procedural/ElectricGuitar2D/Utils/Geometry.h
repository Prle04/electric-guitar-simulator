#pragma once
#include <vector>


struct Vec2 {
    float x, y;
};

using Polygon = std::vector<Vec2>;     
using Triangles = std::vector<float>; 

struct Bezier {
    Vec2 a, b, c, d;                   
};

namespace Geo {
    Polygon sampleBeziers(const std::vector<Bezier>& curves, int perCurve);

    Triangles earClip(const Polygon& p);

    Triangles fan(const Polygon& p);

    Polygon circle(float cx, float cy, float r, int segments = 48);
    Polygon roundedRect(float cx, float cy, float hx, float hy, float r, int segmentsPerCorner = 6);
    Polygon quad(Vec2 a, Vec2 b, float halfWidth);           // traka od a do b
    Polygon rotate(const Polygon& p, Vec2 center, float angle);
    Polygon offset(const Polygon& p, float distance);         // + siri, - suzava
    Polygon translate(const Polygon& p, float dx, float dy);
    Polygon mirrorY(const Polygon& p);
    float signedArea(const Polygon& p);
}
