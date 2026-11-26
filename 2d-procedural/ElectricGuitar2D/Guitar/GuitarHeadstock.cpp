#include "GuitarHeadstock.h"
#include "GuitarLayout.h"

using namespace GuitarLayout;

namespace {
    const Color NICKEL = { 0.95f, 0.93f, 0.88f };
    const Color CHROME = { 1, 1, 1 };

    // Gornja polovina glave ("open book" vrh); donja je ogledalo.
    std::vector<Bezier> headTop() {
        const float n = NutX;
        return {
            { { n,         0.93f }, { n + 0.55f, 0.93f }, { n + 0.95f, 1.12f }, { n + 1.25f, 1.25f } },
            { { n + 1.25f, 1.25f }, { n + 2.60f, 1.36f }, { n + 4.00f, 1.48f }, { n + 5.40f, 1.60f } },
            { { n + 5.40f, 1.60f }, { n + 5.60f, 1.62f }, { n + 5.80f, 1.60f }, { n + 5.95f, 1.50f } },
            { { n + 5.95f, 1.50f }, { n + 6.08f, 1.35f }, { n + 6.12f, 1.05f }, { n + 6.08f, 0.85f } },
            { { n + 6.08f, 0.85f }, { n + 5.98f, 0.50f }, { n + 5.85f, 0.20f }, { n + 5.77f, 0.00f } }
        };
    }

    // Poklopac truss roda ("zvono")
    std::vector<Bezier> trussCover() {
        const float n = NutX;
        return {
            { { n + 0.27f,  0.18f }, { n + 0.65f,  0.20f }, { n + 0.95f,  0.45f }, { n + 1.25f,  0.46f } },
            { { n + 1.25f,  0.46f }, { n + 1.62f,  0.46f }, { n + 1.62f, -0.46f }, { n + 1.25f, -0.46f } },
            { { n + 1.25f, -0.46f }, { n + 0.95f, -0.45f }, { n + 0.65f, -0.20f }, { n + 0.27f, -0.18f } },
            { { n + 0.27f, -0.18f }, { n + 0.27f, -0.06f }, { n + 0.27f,  0.06f }, { n + 0.27f,  0.18f } }
        };
    }

    // Keystone dugme u lokalnim koordinatama (x preko, y ka spolja)
    const Vec2 KEYSTONE[] = {
        { 0, 0 }, { 0.15f, 0.02f }, { 0.24f, 0.25f }, { 0.28f, 0.48f }, { 0.22f, 0.62f },
        { 0, 0.66f }, { -0.22f, 0.62f }, { -0.28f, 0.48f }, { -0.24f, 0.25f }, { -0.15f, 0.02f }
    };

    void addDisk(Renderer& r, float x, float y, float rad, const Color& c, float detail = 0.0f) {
        r.add(Geo::fan(Geo::circle(x, y, rad)), Style::metal(c, Shape::Dome, { x, y }, { rad, rad }, detail));
    }
}

void GuitarHeadstock::buildShadow(Renderer& r) {
    DrawItem s;
    s.mat = Material::BoxShadow;
    s.alpha = 0.5f;
    s.localCenter = { NutX + 3.37f, -0.45f };
    s.localSize = { 3.0f, 1.55f };
    s.p[0] = 0.6f; s.p[1] = 0.7f;
    s.wire = false;
    r.add(Geo::fan({ { NutX - 0.5f, -3.4f }, { NutX + 7, -3.4f }, { NutX + 7, 3.4f }, { NutX - 0.5f, 3.4f } }), s);
}

void GuitarHeadstock::buildTuners(Renderer& r) {
    for (int k = 0; k < 3; ++k) {
        float x = tunerX(k);
        for (float s : { 1.0f, -1.0f }) {
            float e = headstockHalfAt(x);
            // osovina koja viri iz glave
            r.add(Geo::fan(Geo::quad({ x, s * (e - 0.1f) }, { x, s * (e + 0.22f) }, 0.06f)),
                  Style::metal(NICKEL, Shape::Cylinder, { x, s * e }, { 0.06f, 0.2f }));
            // dugme
            Polygon key;
            for (const Vec2& v : KEYSTONE)
                key.push_back({ x + v.x, s * (e + 0.18f + v.y) });
            r.add(Geo::fan(key), Style::plastic({ 0.90f, 0.88f, 0.77f }, Shape::Dome,
                                                { x, s * (e + 0.5f) }, { 0.3f, 0.36f }, 1.0f));
        }
    }
}

void GuitarHeadstock::buildFace(Renderer& r) {
    // glava: gornja polovina + vrh + ogledalo donje polovine
    Polygon top = Geo::sampleBeziers(headTop(), 14);
    top.push_back({ NutX + 5.77f, 0.0f });
    Polygon bottom = Geo::mirrorY(top);
    Polygon head = top;
    for (int i = (int)bottom.size() - 2; i >= 0; --i) 
        head.push_back(bottom[i]);
    r.add(Geo::earClip(head), Style::lacquer({ 0.03f, 0.03f, 0.035f }, { NutX + 3.05f, 0 }, { 3.1f, 1.6f }));

    // poklopac truss roda: beli rub + crna sredina + 3 srafa
    Polygon truss = Geo::sampleBeziers(trussCover(), 12);
    r.add(Geo::earClip(Geo::offset(truss, 0.05f)), Style::plastic({ 0.95f, 0.94f, 0.9f }, Shape::Flat));
    r.add(Geo::earClip(truss), Style::lacquer({ 0.02f, 0.02f, 0.022f }, { NutX + 0.95f, 0 }, { 0.7f, 0.46f }));
    addDisk(r, NutX + 0.45f, 0.0f, 0.04f, CHROME);
    addDisk(r, NutX + 1.38f, 0.3f, 0.04f, CHROME);
    addDisk(r, NutX + 1.38f, -0.3f, 0.04f, CHROME);

    // cevi mehanike (cahura + osovina)
    for (int i = 0; i < StringCount; ++i) {
        addDisk(r, postX(i), postY(i), 0.19f, NICKEL);
        addDisk(r, postX(i), postY(i), 0.10f, NICKEL);
    }
}
