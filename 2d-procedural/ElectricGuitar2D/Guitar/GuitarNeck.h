#pragma once
#include "../Rendering/Renderer.h"

class GuitarNeck {
public:
    void buildShadow(Renderer& r);   // senka vrata na pozadini
    void build(Renderer& r);         // hvataljka, binding, inlay-i, pragovi, nut
};
