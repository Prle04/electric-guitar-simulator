#include "GuitarControls.h"
#include "GuitarLayout.h"
#include <cmath>

using namespace GuitarLayout;


//Na osnovu ugla ili pomeraja odredjujemo temena
namespace {
    Mesh pointerMesh(int knob, float angle) {
        Vec2 c = { KnobX[knob], KnobY[knob] };
        Vec2 d = { std::cos(angle), std::sin(angle) };
        float r0 = 0.36f * KnobRadius, r1 = 0.56f * KnobRadius;
        return Geo::strip({ c.x + d.x * r0, c.y + d.y * r0 }, { c.x + d.x * r1, c.y + d.y * r1 }, 0.03f * KnobRadius);
    }
    Mesh tipMesh(float switchDrag) {
        float y = SwitchY + switchDrag;
        return Geo::rect(SwitchX - SwitchTipHalf, y - SwitchTipHalf, SwitchX + SwitchTipHalf, y + SwitchTipHalf);
    }
}

bool GuitarControls::build(Renderer& r) {
    for (int i = 0; i < 4; ++i)
        pointers[i] = r.add(pointerMesh(i, 0.0f), Style::flat({ 0, 0, 0 }, 0.45f));

    unsigned int tipTexture = r.loadTexture("Textures/switch_tip.png");
    switchTip = r.add(tipMesh(0.0f), Style::textured(tipTexture));
    return tipTexture != 0;
}

//Izracunamo novi ugao i napravimo
void GuitarControls::update(Renderer& r, const std::array<float, 4>& levels, int, float switchDrag) {
    constexpr float PI = 3.14159265358979323846f;
    for (int i = 0; i < 4; ++i) {
        if (pointers[i] < 0) 
            continue;
        r.update(pointers[i], pointerMesh(i, -0.75f * PI + levels[i] * 1.5f * PI));
    }
    if (switchTip >= 0)
        r.update(switchTip, tipMesh(switchDrag));
}
