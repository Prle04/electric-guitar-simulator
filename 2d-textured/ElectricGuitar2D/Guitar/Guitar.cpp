#include "Guitar.h"
#include "GuitarLayout.h"

using namespace GuitarLayout;

bool Guitar::build(Renderer& r) {
    r.setGuitarCenter({ ViewCenterX, 0.0f });

    unsigned int background = r.loadTexture("Textures/background.png");
    unsigned int body = r.loadTexture("Textures/guitar.png");
    r.setBackground(background);

    //Iscrta gitaru
    r.add(Geo::rect(TextureLeft, TextureBottom, TextureRight, TextureTop), Style::textured(body));
    
    //Iscrta pokretne delove
    bool ok = controls.build(r);

    //Zice crtamo posebno jer vibriraju
    ok = strings.build(r) && ok;


    //Tackice pritisnutih pragova
    for (int i = 0; i < 6; ++i) {
        DrawItem dot = Style::flat({ 0.99f, 0.37f, 0.16f }, 0.0f);
        dot.wire = false;
        fretMarkers[i] = r.add(Geo::disk(0.0f, 0.0f, 0.105f), dot);
    }
    return ok && background != 0 && body != 0;
}

void Guitar::update(Renderer& r, float inchesPerPixel, double time) {
    strings.update(r, inchesPerPixel, time);
}


//Narandzaste tackice za obelezavanje
void Guitar::setChordFrets(Renderer& r, const std::array<int, 6>& frets) {
    for (int i = 0; i < 6; ++i) {
        int fret = frets[i];
        DrawItem& dot = r.item(fretMarkers[i]);
        if (fret <= 0 || fret > 22) {
            dot.alpha = 0.0f; 
            continue;
        }
        float x = (fretX(fret - 1) + fretX(fret)) * 0.5f;
        float y = stringYAt(i, x);
        r.update(fretMarkers[i], Geo::disk(x, y, 0.105f));
        dot.alpha = 0.96f;
    }
}
