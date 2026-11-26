#include "Geometry.h"
#include <cmath>

namespace {
    const float PI = 3.14159265358979f;

    void vertex(Mesh& m, float x, float y, float u, float v) {
        m.insert(m.end(), { x, y, u, v });
    }
}

namespace Geo {

Mesh rect(float x0, float y0, float x1, float y1) {
    Mesh m;
    vertex(m, x0, y0, 0, 0); vertex(m, x1, y0, 1, 0); vertex(m, x1, y1, 1, 1);
    vertex(m, x0, y0, 0, 0); vertex(m, x1, y1, 1, 1); vertex(m, x0, y1, 0, 1);
    return m;
}

Mesh strip(Vec2 a, Vec2 b, float halfWidth, float u0, float u1) {
    float dx = b.x - a.x, dy = b.y - a.y, len = std::sqrt(dx * dx + dy * dy);
    if (len < 1e-6f) return {};
    float nx = -dy / len * halfWidth, ny = dx / len * halfWidth;
    Mesh m;
    vertex(m, a.x - nx, a.y - ny, u0, 0); vertex(m, b.x - nx, b.y - ny, u1, 0); vertex(m, b.x + nx, b.y + ny, u1, 1);
    vertex(m, a.x - nx, a.y - ny, u0, 0); vertex(m, b.x + nx, b.y + ny, u1, 1); vertex(m, a.x + nx, a.y + ny, u0, 1);
    return m;
}

Mesh disk(float cx, float cy, float radius, int segments) {
    Mesh m;
    for (int i = 0; i < segments; ++i) {
        float a0 = i / (float)segments * 2.0f * PI;
        float a1 = (i + 1) / (float)segments * 2.0f * PI;
        vertex(m, cx, cy, 0.5f, 0.5f);
        vertex(m, cx + radius * std::cos(a0), cy + radius * std::sin(a0), 0, 0);
        vertex(m, cx + radius * std::cos(a1), cy + radius * std::sin(a1), 0, 0);
    }
    return m;
}

void append(Mesh& dst, const Mesh& src) {
    dst.insert(dst.end(), src.begin(), src.end());
}

} // namespace Geo
