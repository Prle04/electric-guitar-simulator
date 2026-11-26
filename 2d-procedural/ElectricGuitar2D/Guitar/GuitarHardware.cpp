#include "GuitarHardware.h"
#include "GuitarLayout.h"
#include <cmath>

using namespace GuitarLayout;

namespace {
    const Color CHROME = { 1, 1, 1 };
    const Color NICKEL = { 0.95f, 0.93f, 0.88f };
    const Color CREAM = { 0.93f, 0.87f, 0.70f };

    const std::vector<Bezier> PICKGUARD = {
        { { 8.55f, -1.35f }, { 10.5f, -1.35f }, { 12.5f, -1.30f }, { 14.40f, -1.30f } },
        { { 14.40f, -1.30f }, { 14.75f, -1.30f }, { 14.90f, -1.60f }, { 14.85f, -1.95f } },
        { { 14.85f, -1.95f }, { 14.80f, -2.30f }, { 14.55f, -2.45f }, { 14.20f, -2.55f } },
        { { 14.20f, -2.55f }, { 12.30f, -3.20f }, { 10.50f, -3.80f }, { 8.80f, -4.38f } },
        { { 8.80f, -4.38f }, { 8.35f, -4.50f }, { 8.22f, -4.30f }, { 8.22f, -3.95f } },
        { { 8.22f, -3.95f }, { 8.22f, -3.00f }, { 8.22f, -2.20f }, { 8.22f, -1.65f } },
        { { 8.22f, -1.65f }, { 8.22f, -1.45f }, { 8.35f, -1.35f }, { 8.55f, -1.35f } }
    };

    // x, y, ugao pokazivaca
    const float KNOBS[4][3] = {
        { 3.17f, -3.08f, 0.4f }, { 5.68f, -3.29f, 1.3f }, { 4.29f, -4.86f, 2.2f }, { 6.69f, -5.06f, 0.9f }
    };

    void addShadow(Renderer& r, const Polygon& p, float alpha) {
        r.add(Geo::fan(p), Style::shadow(alpha));
    }
    void addMetalDisk(Renderer& r, float x, float y, float rad, const Color& c, float detail) {
        r.add(Geo::fan(Geo::circle(x, y, rad)), Style::metal(c, Shape::Dome, { x, y }, { rad, rad }, detail));
    }
    void addPlasticDisk(Renderer& r, float x, float y, float rad, const Color& c) {
        r.add(Geo::fan(Geo::circle(x, y, rad)), Style::plastic(c, Shape::Dome, { x, y }, { rad, rad }));
    }
}

void GuitarHardware::buildPickguard(Renderer& r) {
    Polygon pg = Geo::sampleBeziers(PICKGUARD, 16);
    r.add(Geo::earClip(Geo::translate(pg, 0.12f, -0.16f)), Style::shadow(0.35f));   // podignut je
    r.add(Geo::earClip(pg), Style::plastic({ 0.80f, 0.74f, 0.58f }, Shape::Flat));    // ivica
    r.add(Geo::earClip(Geo::offset(pg, -0.06f)),
        Style::plastic(CREAM, Shape::Flat, { 11.5f, -2.8f }, { 3.3f, 1.6f }, 1.0f));
}

void GuitarHardware::buildPickups(Renderer& r) {
    for (float x : { BridgePickupX, NeckPickupX }) {
        // okvir (ring)
        addShadow(r, Geo::roundedRect(x + 0.08f, -0.1f, 0.97f, 1.68f, 0.18f), 0.35f);
        r.add(Geo::fan(Geo::roundedRect(x, 0, 0.97f, 1.68f, 0.18f)),
            Style::plastic(CREAM, Shape::Plate, { x, 0 }, { 0.97f, 1.68f }, 1.0f));
        for (float sx : { -0.82f, 0.82f })
            for (float sy : { -1.53f, 1.53f })
                addMetalDisk(r, x + sx, sy, 0.045f, CHROME, 1.0f);

        // metalni poklopac
        addShadow(r, Geo::roundedRect(x + 0.05f, -0.06f, 0.76f, 1.37f, 0.1f), 0.45f);
        r.add(Geo::fan(Geo::roundedRect(x, 0, 0.76f, 1.37f, 0.1f)),
            Style::metal(NICKEL, Shape::Plate, { x, 0 }, { 0.76f, 1.37f }));

        // polovi ispod svake zice
        for (int i = 0; i < StringCount; ++i)
            addMetalDisk(r, x + 0.38f, stringYAt(i, x + 0.38f), 0.085f, NICKEL, 1.0f);
    }
}

void GuitarHardware::buildControls(Renderer& r) {
    // zlatni "top hat" potenciometri
    for (int i = 0; i < 4; ++i) {
        const auto& k = KNOBS[i];
        addShadow(r, Geo::circle(k[0] + 0.13f, k[1] - 0.17f, 0.54f, 40), 0.45f);
        DrawItem knob;
        knob.mat = Material::Knob;
        knob.localCenter = { k[0], k[1] };
        knob.localSize = { 0.52f, 0.52f };
        knob.p[1] = k[2];
        knobItems[i] = r.add(Geo::fan(Geo::circle(k[0], k[1], 0.52f)), knob);
    }

    // prekidac: podloska, matica, vrh
    addPlasticDisk(r, 15.27f, 3.06f, 0.62f, { 0.90f, 0.84f, 0.68f });
    addMetalDisk(r, 15.27f, 3.06f, 0.24f, CHROME, 0.0f);
    addShadow(r, Geo::circle(15.27f, 2.92f, 0.15f, 30), 0.4f);
    DrawItem tip = Style::plastic({ 0.95f,0.92f,0.82f }, Shape::Dome, { 15.2f,3.1f }, { 0.15f,0.15f });
    switchTip = r.add(Geo::fan(Geo::circle(15.2f, 3.1f, 0.15f)), tip);
}

void GuitarHardware::buildTailpiece(Renderer& r) {
    addShadow(r, Geo::roundedRect(TailpieceX + 0.12f, -0.16f, 0.23f, 1.68f, 0.22f), 0.45f);
    r.add(Geo::fan(Geo::roundedRect(TailpieceX, 0, 0.23f, 1.68f, 0.22f)),
        Style::metal(CHROME, Shape::Cylinder, { TailpieceX, 0 }, { 0.23f, 1.68f }));
    for (float s : { 1.0f, -1.0f })
        addMetalDisk(r, TailpieceX, s * 1.44f, 0.2f, CHROME, 1.0f);
}

void GuitarHardware::buildBridge(Renderer& r) {
    const float ang = std::atan(BridgeSlant);
    const Vec2 axis = { std::cos(ang), std::sin(ang) };

    // tockici za visinu (ispod krajeva mosta)
    for (float s : { 1.0f, -1.0f })
        addMetalDisk(r, bridgeXAt(s * 1.47f), s * 1.47f, 0.26f, CHROME, 0.0f);

    addShadow(r, Geo::rotate(Geo::roundedRect(BridgeX + 0.1f, -0.12f, 0.17f, 1.58f, 0.06f), { BridgeX, 0 }, ang), 0.45f);
    DrawItem bar = Style::metal(CHROME, Shape::Plate, { BridgeX, 0 }, { 0.17f, 1.58f });
    bar.axis = axis;
    r.add(Geo::fan(Geo::rotate(Geo::roundedRect(BridgeX, 0, 0.17f, 1.58f, 0.06f), { BridgeX, 0 }, ang)), bar);

    // sedla + srafovi za intonaciju
    for (int i = 0; i < StringCount; ++i) {
        float y = stringYAtBridge(i);
        float x = bridgeXAt(y) + Compensation[i] * 0.6f;
        DrawItem saddle = Style::metal({ 1.05f, 1.05f, 1.07f }, Shape::Plate, { x, y }, { 0.085f, 0.135f });
        saddle.axis = axis;
        r.add(Geo::fan(Geo::rotate(Geo::roundedRect(x, y, 0.085f, 0.135f, 0.03f), { x, y }, ang)), saddle);
        addMetalDisk(r, bridgeXAt(y) + 0.16f, y, 0.04f, CHROME, 1.0f);
    }

    // vrhovi stubova
    for (float s : { 1.0f, -1.0f })
        addMetalDisk(r, bridgeXAt(s * 1.47f), s * 1.47f, 0.1f, CHROME, 1.0f);
}

void GuitarHardware::updateControls(Renderer& r, const std::array<float, 4>& levels, int position, float switchDrag) {
    constexpr float PI = 3.14159265358979323846f;
    for (int i = 0;i < 4;++i) {
        if (knobItems[i] < 0)
            continue;
        // 270 degree sweep, shader's pointer is controlled by p[1].
        r.item(knobItems[i]).p[1] = -0.75f * PI + levels[i] * 1.5f * PI;
    }
    if (switchTip >= 0) {
        float x = 15.27f;
        float y = 3.06f + switchDrag;
        r.update(switchTip, Geo::fan(Geo::circle(x, y, 0.15f, 36)));
        r.item(switchTip).localCenter = { x,y };
    }
}
