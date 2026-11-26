#pragma once
#include "../Rendering/Renderer.h"

class GuitarHeadstock {
public:
    void buildShadow(Renderer& r);   // senka glave na pozadini
    void buildTuners(Renderer& r);   // osovine i keystone dugmad (ispod glave)
    void buildFace(Renderer& r);     // crna glava, poklopac truss roda, cevi mehanike
};
