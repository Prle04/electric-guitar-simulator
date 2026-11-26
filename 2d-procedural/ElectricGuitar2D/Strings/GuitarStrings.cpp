#include "GuitarStrings.h"
#include "../Guitar/GuitarLayout.h"
#include <algorithm>
#include <cmath>
using namespace GuitarLayout;

void GuitarStrings::build(Renderer& r) {
    segments.clear();
    for (int i = 0;i < StringCount;++i) {
        Vec2 tail = { 6.05f,stringYAtTailpiece(i) };
        Vec2 saddle = { saddleX(i),stringYAtBridge(i) };
        Vec2 nut = { NutX + 0.1f,stringYAtNut(i) };
        float side = postY(i) > 0 ? 1.0f : -1.0f;
        Vec2 post = { postX(i),postY(i) - side * 0.09f };
        const Segment parts[3] = { {i,tail,saddle,0.06f,-1,-1},{i,saddle,nut,0.08f,-1,-1},{i,nut,post,0.03f,-1,-1} };
        for (auto s : parts) {
            s.shadowItem = r.add(Triangles(6, 0.0f), Style::shadow(0.28f));
            DrawItem st; st.mat = Material::String;
            st.color = Wound[i] ? Color{ 0.86f,0.84f,0.80f } : Color{ 0.95f,0.95f,0.96f };
            st.p[0] = Wound[i] ? 1.0f : 0.0f; st.p[1] = Gauge[i] * 0.9f;
            s.stringItem = r.add(Triangles(6, 0.0f), st);
            segments.push_back(s);
        }
    }
    lastPixel = -1.0f;
}
void GuitarStrings::pluck(int i, double t) {
    if (i < 0 || i >= 6)return;
    lastPluck[i] = t; strength[i] = 1.0f;
}
bool GuitarStrings::active(double t) const {
    for (int i = 0;i < 6;++i)if (strength[i] > 0 && t - lastPluck[i] < 2.1)return true;
    return false;
}
void GuitarStrings::update(Renderer& r, float px, double t) {
    if (px <= 0)return;
    // Geometry is refreshed while animating and once after animation finishes.
    lastPixel = px;
    for (const auto& s : segments) {
        float g = Gauge[s.string], h = std::max(g * 0.5f, 0.6f * px);
        float coverage = std::min(1.0f, g / (2 * h));
        float dx = s.b.x - s.a.x, dy = s.b.y - s.a.y, len = std::sqrt(dx * dx + dy * dy);
        DrawItem& st = r.item(s.stringItem);
        st.localCenter = { (s.a.x + s.b.x) * 0.5f,(s.a.y + s.b.y) * 0.5f };
        st.localSize = { len * 0.5f,h };st.axis = { dx / len,dy / len };st.alpha = 0.35f + 0.65f * coverage;
        Triangles mesh;
        const int steps = (std::fabs(s.a.x - saddleX(s.string)) < 0.001f && std::fabs(s.b.x - (NutX + 0.1f)) < 0.001f) ? 48 : 1;
        const double age = t - lastPluck[s.string];
        const float amp = (strength[s.string] > 0 && age >= 0 && age < 2.1 && steps>1) ?
            0.11f * std::exp(-2.5f * (float)age) * std::sin(2 * 3.14159265f * 14.0f * (float)age) : 0.0f;
        Vec2 prev = s.a;
        for (int k = 1;k <= steps;++k) {
            float u = (float)k / steps;
            Vec2 next = { s.a.x + dx * u,s.a.y + dy * u + amp * std::sin(3.14159265f * u) };
            Triangles tri = Geo::fan(Geo::quad(prev, next, h));
            mesh.insert(mesh.end(), tri.begin(), tri.end());
            prev = next;
        }
        r.update(s.stringItem, mesh);
        float o = s.shadowOffset;
        r.item(s.shadowItem).alpha = 0.3f * (0.4f + 0.6f * coverage);
        r.update(s.shadowItem, Geo::fan(Geo::quad({ s.a.x + o,s.a.y - o * 1.4f }, { s.b.x + o,s.b.y - o * 1.4f }, h * 1.4f)));
    }
}
