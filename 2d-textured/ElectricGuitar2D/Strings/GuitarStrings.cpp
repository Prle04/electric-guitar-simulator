#include "GuitarStrings.h"
#include "../Guitar/GuitarLayout.h"
#include <algorithm>
#include <cmath>
using namespace GuitarLayout;

bool GuitarStrings::build(Renderer& r) {

    unsigned int plain = r.loadTexture("Textures/string_plain.png", true, false);
    unsigned int wound = r.loadTexture("Textures/string_wound.png", true, false);

    segments.clear();

   
    for (int i = 0; i < StringCount; ++i) {
        //4 bitne tacke za zicu
        Vec2 tail = { 6.05f, stringYAtTailpiece(i) };
        Vec2 saddle = { saddleX(i), stringYAtBridge(i) };
        Vec2 nut = { NutX + 0.1f, stringYAtNut(i) };
        float side = postY(i) > 0 ? 1.0f : -1.0f;
        Vec2 post = { postX(i), postY(i) - side * 0.09f };


        //Od 4 prethodne tacke pravimo 3 dela:
        const Segment parts[3] = {
            { i, tail, saddle, 0.06f, -1, -1, false },
            { i, saddle, nut, 0.08f, -1, -1, true },     
            { i, nut, post, 0.03f, -1, -1, false }
        };
        //Svakom segmentu dodeljujemo id
        for (Segment s : parts) {
            s.shadowItem = r.add(Mesh(), Style::shadow(0.28f));
            s.stringItem = r.add(Mesh(), Style::textured(Wound[i] ? wound : plain));
            segments.push_back(s);
        }
    }
    return plain != 0 && wound != 0;
}

void GuitarStrings::pluck(int i, double t) {
    if (i < 0 || i >= 6)
        return;
    lastPluck[i] = t;
    strength[i] = 1.0f;
}

//Crtamo samo ako ima potrebe
bool GuitarStrings::active(double t) const {
    for (int i = 0; i < 6; ++i) 
        if (strength[i] > 0 && t - lastPluck[i] < 2.1)
            return true;
    return false;
}

void GuitarStrings::update(Renderer& r, float px, double t) {
    if (px <= 0) 
        return;

    for (const auto& s : segments) {
        //Odredjujemo debljinu na ekranu u zavisnosti od zuma
        float g = Gauge[s.string], h = std::max(g * 0.5f, 0.6f * px);
        float coverage = std::min(1.0f, g / (2 * h));
        r.item(s.stringItem).alpha = 0.35f + 0.65f * coverage;

        //Koliko jako zica vibrira
        const int steps = s.vibrates ? 48 : 1;
        const double age = t - lastPluck[s.string];
        const float amp = (s.vibrates && strength[s.string] > 0 && age >= 0 && age < 2.1) ?
            0.11f * std::exp(-2.5f * (float)age) * std::sin(2 * 3.14159265f * 14.0f * (float)age) : 0.0f;

        //Koliko se namotaja crta
        const float pitch = g * 0.9f;
        const float windingsPerInch = (Wound[s.string] && pitch > 3.0f * px) ? 1.0f / pitch : 0.0f;
        
        //Pravljenje temena zice
        float dx = s.b.x - s.a.x, dy = s.b.y - s.a.y, len = std::sqrt(dx * dx + dy * dy);
        Mesh mesh;
        Vec2 prev = s.a;
        for (int k = 1; k <= steps; ++k) {
            float u0 = (float)(k - 1) / steps, u1 = (float)k / steps;
            Vec2 next = { s.a.x + dx * u1, s.a.y + dy * u1 + amp * std::sin(3.14159265f * u1) };
            Geo::append(mesh, Geo::strip(prev, next, h, u0 * len * windingsPerInch, u1 * len * windingsPerInch));
            prev = next;
        }
        r.update(s.stringItem, mesh);

        //Senka
        float o = s.shadowOffset;
        r.item(s.shadowItem).alpha = 0.3f * (0.4f + 0.6f * coverage);
        r.update(s.shadowItem, Geo::strip({ s.a.x + o, s.a.y - o * 1.4f }, { s.b.x + o, s.b.y - o * 1.4f }, h * 1.4f));
    }
}
