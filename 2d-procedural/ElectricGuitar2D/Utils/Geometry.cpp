#include "Geometry.h"
#include <cmath>

namespace {
    const float PI = 3.14159265358979f;

    float cross(Vec2 a, Vec2 b, Vec2 c) {
        return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
    }
}

namespace Geo {

Polygon sampleBeziers(const std::vector<Bezier>& curves, int perCurve) {
    Polygon out;
    for (const Bezier& q : curves) {
        for (int i = 0; i < perCurve; ++i) {
            float t = i / (float)perCurve, u = 1.0f - t;
            float w0 = u * u * u, w1 = 3 * u * u * t, w2 = 3 * u * t * t, w3 = t * t * t;
            out.push_back({ w0 * q.a.x + w1 * q.b.x + w2 * q.c.x + w3 * q.d.x,
                            w0 * q.a.y + w1 * q.b.y + w2 * q.c.y + w3 * q.d.y });
        }
    }
    return out;
}

float signedArea(const Polygon& p) {
    float s = 0.0f;
    for (size_t i = 0; i < p.size(); ++i) {
        Vec2 a = p[i], b = p[(i + 1) % p.size()];
        s += a.x * b.y - b.x * a.y;
    }
    return s * 0.5f;
}

Triangles earClip(const Polygon& p) {
    std::vector<int> ids;
    for (int i = 0; i < (int)p.size(); ++i)
        ids.push_back(i);
    float sign = signedArea(p) >= 0 ? 1.0f : -1.0f;

    Triangles out;
    int guard = 0;
    while (ids.size() > 2 && guard++ < 40000) {
        bool ear = false;
        for (size_t i = 0; i < ids.size(); ++i) {
            int ia = ids[(i + ids.size() - 1) % ids.size()];
            int ib = ids[i];
            int ic = ids[(i + 1) % ids.size()];
            Vec2 a = p[ia], b = p[ib], c = p[ic];
            if (sign * cross(a, b, c) < 1e-9f) continue;           

            bool occupied = false;
            for (int j : ids) {
                if (j == ia || j == ib || j == ic) continue;
                if (sign * cross(a, b, p[j]) >= 0 && sign * cross(b, c, p[j]) >= 0 &&
                    sign * cross(c, a, p[j]) >= 0) {
                    occupied = true;
                    break;
                }
            }
            if (occupied) continue;

            out.insert(out.end(), { a.x, a.y, b.x, b.y, c.x, c.y });
            ids.erase(ids.begin() + i);
            ear = true;
            break;
        }
        if (!ear) break;
    }
    return out;
}

Triangles fan(const Polygon& p) {
    Triangles out;
    for (size_t i = 1; i + 1 < p.size(); ++i)
        out.insert(out.end(), { p[0].x, p[0].y, p[i].x, p[i].y, p[i + 1].x, p[i + 1].y });
    return out;
}

Polygon circle(float cx, float cy, float r, int segments) {
    Polygon p;
    for (int i = 0; i < segments; ++i) {
        float a = i / (float)segments * 2.0f * PI;
        p.push_back({ cx + r * std::cos(a), cy + r * std::sin(a) });
    }
    return p;
}

Polygon roundedRect(float cx, float cy, float hx, float hy, float r, int n) {
    const float corners[4][3] = {
        {  hx - r,  hy - r, 0 }, { -hx + r,  hy - r, 1 },
        { -hx + r, -hy + r, 2 }, {  hx - r, -hy + r, 3 }
    };
    Polygon p;
    for (const auto& c : corners) {
        for (int i = 0; i <= n; ++i) {
            float a = (c[2] + i / (float)n) * PI * 0.5f;
            p.push_back({ cx + c[0] + r * std::cos(a), cy + c[1] + r * std::sin(a) });
        }
    }
    return p;
}

Polygon quad(Vec2 a, Vec2 b, float h) {
    float dx = b.x - a.x, dy = b.y - a.y, len = std::sqrt(dx * dx + dy * dy);
    float nx = -dy / len * h, ny = dx / len * h;
    return { { a.x + nx, a.y + ny }, { a.x - nx, a.y - ny },
             { b.x - nx, b.y - ny }, { b.x + nx, b.y + ny } };
}

Polygon rotate(const Polygon& p, Vec2 c, float angle) {
    float cs = std::cos(angle), sn = std::sin(angle);
    Polygon out;
    for (Vec2 v : p)
        out.push_back({ c.x + (v.x - c.x) * cs - (v.y - c.y) * sn,
                        c.y + (v.x - c.x) * sn + (v.y - c.y) * cs });
    return out;
}

Polygon offset(const Polygon& p, float d) {
    float sg = signedArea(p) > 0 ? 1.0f : -1.0f;
    size_t n = p.size();
    Polygon out;
    for (size_t i = 0; i < n; ++i) {
        Vec2 a = p[(i + n - 1) % n], b = p[(i + 1) % n];
        float tx = b.x - a.x, ty = b.y - a.y, len = std::sqrt(tx * tx + ty * ty);
        if (len < 1e-6f) len = 1.0f;
        out.push_back({ p[i].x + sg * ty / len * d, p[i].y - sg * tx / len * d });
    }
    return out;
}

Polygon translate(const Polygon& p, float dx, float dy) {
    Polygon out;
    for (Vec2 v : p) out.push_back({ v.x + dx, v.y + dy });
    return out;
}

Polygon mirrorY(const Polygon& p) {
    Polygon out;
    for (Vec2 v : p) out.push_back({ v.x, -v.y });
    return out;
}

} 
