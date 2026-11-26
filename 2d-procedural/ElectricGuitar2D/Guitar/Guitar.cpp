#include "Guitar.h"
#include "GuitarLayout.h"

void Guitar::build(Renderer& r) {
    r.setGuitarCenter({ GuitarLayout::ViewCenterX, 0.0f });

    // Redosled je redosled crtanja (sto je kasnije, to je iznad).
    body.buildShadow(r);
    neck.buildShadow(r);
    headstock.buildShadow(r);
    body.buildStrapButtons(r);
    headstock.buildTuners(r);
    body.buildTop(r);
    headstock.buildFace(r);
    neck.build(r);
    hardware.buildPickguard(r);
    hardware.buildPickups(r);
    hardware.buildControls(r);
    hardware.buildTailpiece(r);
    hardware.buildBridge(r);
    strings.build(r);


    //Mali krugovi koji govore sta se pritislo
    for (int i = 0;i < 6;++i) {
        DrawItem dot = Style::flat({ 0.99f,0.37f,0.16f });
        dot.alpha = 0.0f;
        dot.wire = false;
        fretMarkers[i] = r.add(Geo::fan(Geo::circle(0.0f, 0.0f, 0.105f, 32)), dot);
    }
}


void Guitar::update(Renderer& r, float inchesPerPixel, double time) {
    strings.update(r, inchesPerPixel, time);
}


//Prikazuje kruzice tamo gde treba gde je pritisnuto
void Guitar::setChordFrets(Renderer& r, const std::array<int, 6>& frets) {
    for (int i = 0;i < 6;++i) {
        int fret = frets[i];
        DrawItem& dot = r.item(fretMarkers[i]);
        if (fret <= 0 || fret > 22) {
            dot.alpha = 0.0f; 
            continue;
        }
        float x = (GuitarLayout::fretX(fret - 1) + GuitarLayout::fretX(fret)) * 0.5f;
        float y = GuitarLayout::stringYAt(i, x);
        r.update(fretMarkers[i], Geo::fan(Geo::circle(x, y, 0.105f, 32)));
        dot.alpha = 0.96f;
    }
}
