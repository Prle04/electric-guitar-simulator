#pragma once
#include "../Rendering/Renderer.h"

class GuitarBody {
public:
    void buildShadow(Renderer& r);        
    void buildStrapButtons(Renderer& r); 
    void buildTop(Renderer& r);           

    static Polygon outline(int pointsPerCurve);
};
