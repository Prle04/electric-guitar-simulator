#include "GuitarNeck.h"
#include "GuitarLayout.h"

using namespace GuitarLayout;

namespace {
    const Color NICKEL = { 0.95f, 0.93f, 0.88f };
    const Color CREAM = { 0.93f, 0.87f, 0.70f };
    const float BINDING = 0.06f;
    const float FRET_HALF = 0.045f;   // pola sirine pragice
    const int INLAY_FRETS[] = { 3, 5, 7, 9, 12, 15, 17, 19, 21 };
}

void GuitarNeck::buildShadow(Renderer& r) {
    DrawItem s;
    s.mat = Material::BoxShadow;
    s.alpha = 0.5f;
    s.localCenter = { 24.52f, -0.45f };   // centar vrata + pomeraj senke
    s.localSize = { 9.6f, 1.1f };
    s.p[0] = 0.3f;                        // zaobljenje
    s.p[1] = 0.7f;                        // mekoca
    s.wire = false;
    r.add(Geo::fan({ { 14, -2.2f }, { 33.5f, -2.2f }, { 33.5f, 2.2f }, { 14, 2.2f } }), s);
}

void GuitarNeck::build(Renderer& r) {
    const float end = fretboardEndX();

    // senka hvataljke na telu (hvataljka je iznad gornje ploce)
    r.add(Geo::fan({ { end + 0.1f, -fretboardHalfWidth(end) - 0.2f },
                     { 17.9f, -fretboardHalfWidth(17.9f) - 0.2f },
                     { 17.9f, fretboardHalfWidth(17.9f) - 0.06f },
                     { end + 0.1f, fretboardHalfWidth(end) - 0.06f } }), Style::shadow(0.3f));

    // krem binding = malo siri trapez ispod hvataljke
    r.add(Geo::fan({ { end - BINDING, -fretboardHalfWidth(end) - BINDING },
                     { NutX, -FretboardHalfAtNut - BINDING },
                     { NutX, FretboardHalfAtNut + BINDING },
                     { end - BINDING, fretboardHalfWidth(end) + BINDING } }),
          Style::plastic(CREAM, Shape::Flat));

    // palisandar
    DrawItem wood;
    wood.mat = Material::Rosewood;
    wood.p[0] = NutX;
    wood.p[1] = FretboardHalfAtNut;
    wood.p[2] = fretboardSlope();
    r.add(Geo::fan({ { end, -fretboardHalfWidth(end) }, { NutX, -FretboardHalfAtNut },
                     { NutX, FretboardHalfAtNut }, { end, fretboardHalfWidth(end) } }), wood);

    // trapezoidni inlay-i (sira strana je ka telu)
    for (int f : INLAY_FRETS) {
        float x0 = fretX(f - 1), x1 = fretX(f);
        float c = (x0 + x1) * 0.5f, len = 0.6f * (x0 - x1), h = fretboardHalfWidth(c);
        DrawItem pearl;
        pearl.mat = Material::Pearl;
        pearl.localCenter = { c, 0 };
        r.add(Geo::fan({ { c - len / 2, -0.5f * h }, { c + len / 2, -0.36f * h },
                         { c + len / 2, 0.36f * h }, { c - len / 2, 0.5f * h } }), pearl);
    }

    // pragovi (valjak po sirini zice)
    for (int f = 1; f <= 22; ++f) {
        float x = fretX(f), h = fretboardHalfWidth(x) + 0.01f;
        r.add(Geo::fan({ { x - FRET_HALF, -h }, { x + FRET_HALF, -h }, { x + FRET_HALF, h }, { x - FRET_HALF, h } }),
              Style::metal(NICKEL, Shape::Cylinder, { x, 0 }, { FRET_HALF, h }));
    }

    // nut
    r.add(Geo::fan({ { NutX, -0.95f }, { NutX + 0.19f, -0.95f }, { NutX + 0.19f, 0.95f }, { NutX, 0.95f } }),
          Style::plastic({ 0.95f, 0.92f, 0.82f }, Shape::Cylinder, { NutX + 0.095f, 0 }, { 0.095f, 0.95f }));
}
