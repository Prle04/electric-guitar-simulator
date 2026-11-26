#pragma once
#include <vector>
#include "../Utils/Geometry.h"


//Koji materijal ce biti koriscen
enum class Material : int {
    Background = 0, BodyShadow = 1, BoxShadow = 2, BodyTop = 3,
    Plastic = 4, Metal = 5, Rosewood = 6, Pearl = 7, Lacquer = 8,
    Knob = 9, String = 10, Flat = 11
};

//Koji ce se oblik koristiti
namespace Shape {
    const float Flat = 0.0f, Plate = 1.0f, Dome = 2.0f, Cylinder = 3.0f;
}

//Koja boja
struct Color { float r, g, b; };


//Podaci potrebni da se jedna jedinica iscrta
struct DrawItem {
    Material mat = Material::Flat;
    Color color = { 1, 1, 1 };
    float alpha = 1.0f;
    Vec2 localCenter = { 0, 0 };   
    Vec2 localSize = { 1, 1 };     
    Vec2 axis = { 1, 0 };          
    float p[4] = { 0, 0, 0, 0 };   
    bool wire = true;              

    unsigned int vao = 0, vbo = 0;
    int count = 0;
};

//Kako posmatramo korisnicki view
struct View {
    float mirror = 1.0f;   
    float angleDeg = 0.0f;
    float zoom = 1.0f;
    Vec2 pan = { 0, 0 };   
    bool wireframe = false;
};

namespace Style {
    DrawItem flat(Color c, float alpha = 1.0f);
    DrawItem shadow(float alpha);
    DrawItem plastic(Color c, float shape, Vec2 center = { 0, 0 }, Vec2 size = { 1, 1 }, float grain = 0.0f);
    DrawItem metal(Color c, float shape, Vec2 center = { 0, 0 }, Vec2 size = { 1, 1 }, float detail = 0.0f);
    DrawItem lacquer(Color c, Vec2 center, Vec2 size);
}

class Renderer {
public:
    bool init(const char* vertexPath, const char* fragmentPath);
    void destroy();

    int add(const Triangles& tris, const DrawItem& style);
    void update(int index, const Triangles& tris); 

    DrawItem& item(int index) { 
        return items[index];
    }

    void setBodyOutline(const Polygon& outline);
    void setGuitarCenter(Vec2 c) { 
        center = c;
    }

    float inchesPerPixel(const View& view, int fbWidth, int fbHeight) const;
    void render(const View& view, int fbWidth, int fbHeight);

    int triangleCount() const;
    int drawCalls() const { 
        return (int)items.size() + 1;
    }

private:
    float fitScale(float aspect) const;
    void draw(const DrawItem& it, unsigned int primitive);

    unsigned int program = 0;
    unsigned int bgVao = 0, bgVbo = 0;
    std::vector<DrawItem> items;
    Vec2 center = { 0, 0 };

    struct {
        int center, scale, aspect, mirror, angle, zoom, pan, raw;
        int mat, color, alpha, lc, ls, axis, p, px, res, outline, outlineN;
    } u = {};
};
