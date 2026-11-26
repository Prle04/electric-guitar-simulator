#include "GuitarBody.h"
#include "GuitarLayout.h"

namespace {

    const std::vector<Bezier> BODY_CURVES = {
        { { 15.65f, -1.12f }, { 15.30f, -1.35f }, { 14.95f, -1.75f }, { 14.87f, -2.30f } }, // cutaway
        { { 14.87f, -2.30f }, { 14.82f, -2.75f }, { 15.00f, -3.05f }, { 15.25f, -3.40f } },
        { { 15.25f, -3.40f }, { 15.50f, -3.70f }, { 15.85f, -3.85f }, { 15.88f, -4.10f } }, // vrh roga
        { { 15.88f, -4.10f }, { 15.90f, -4.45f }, { 15.40f, -4.60f }, { 14.60f, -4.62f } },
        { { 14.60f, -4.62f }, { 13.50f, -4.62f }, { 12.80f, -3.60f }, { 11.60f, -3.68f } }, // struk
        { { 11.60f, -3.68f }, {  9.90f, -4.10f }, {  8.90f, -6.68f }, {  5.40f, -6.68f } }, // donji deo
        { {  5.40f, -6.68f }, {  1.20f, -6.68f }, { -0.40f, -3.30f }, { -0.40f,  0.00f } }, // kraj tela
        { { -0.40f,  0.00f }, { -0.40f,  3.30f }, {  1.20f,  6.68f }, {  5.40f,  6.68f } },
        { {  5.40f,  6.68f }, {  8.90f,  6.68f }, {  9.90f,  4.10f }, { 11.60f,  3.68f } }, // struk (bas)
        { { 11.60f,  3.68f }, { 12.70f,  3.55f }, { 13.20f,  4.70f }, { 15.00f,  4.72f } }, // gornji deo
        { { 15.00f,  4.72f }, { 16.30f,  4.75f }, { 17.40f,  3.60f }, { 17.70f,  1.90f } },
        { { 17.70f,  1.90f }, { 17.80f,  1.50f }, { 17.85f,  1.20f }, { 17.85f,  1.10f } }  // spoj sa vratom
    };
}


//Pretvaramo koordinate u niz tacaka
Polygon GuitarBody::outline(int pointsPerCurve) {
    Polygon p = Geo::sampleBeziers(BODY_CURVES, pointsPerCurve);
    p.push_back(BODY_CURVES.back().d);  
    return p;
}

//Pravimo pravougaonik i unutra senku
void GuitarBody::buildShadow(Renderer& r) {
    DrawItem s;
    s.mat = Material::BodyShadow;
    s.alpha = 0.55f;
    s.p[0] = 0.38f; s.p[1] = -0.5f;   
    s.p[2] = 1.3f;                   
    s.wire = false;
    r.add(Geo::fan({ { -3, -9 }, { 21, -9 }, { 21, 9 }, { -3, 9 } }), s);
}


void GuitarBody::buildStrapButtons(Renderer& r) {
    const Color chrome = { 1, 1, 1 };
    r.add(Geo::fan(Geo::circle(-0.5f, 0.0f, 0.21f)), Style::metal(chrome, Shape::Dome, { -0.5f, 0.0f }, { 0.21f, 0.21f }));
    r.add(Geo::fan(Geo::circle(17.62f, 3.2f, 0.2f)), Style::metal(chrome, Shape::Dome, { 17.62f, 3.2f }, { 0.2f, 0.2f }));
}

void GuitarBody::buildTop(Renderer& r) {
    r.setBodyOutline(outline(12));          
    DrawItem top;
    top.mat = Material::BodyTop;
    r.add(Geo::earClip(outline(24)), top); 
}
