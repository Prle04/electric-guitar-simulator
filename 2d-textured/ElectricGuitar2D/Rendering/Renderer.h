#pragma once
#include <vector>
#include "../Utils/Geometry.h"

struct Color { float r, g, b; };

//Kreira jedan item koji ce se crtati
struct DrawItem {
    unsigned int texture = 0;     
    Color color = { 1, 1, 1 };     
    float alpha = 1.0f;
    bool wire = true;              

    unsigned int vao = 0, vbo = 0;
    int count = 0;                
};

//Stanje pogleda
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
    DrawItem textured(unsigned int texture, float alpha = 1.0f);
}

class Renderer {
public:
    bool init(const char* vertexPath, const char* fragmentPath);
    void destroy();

  
    unsigned int loadTexture(const char* path, bool repeat = false, bool mipmaps = true);
    void setBackground(unsigned int texture) { background = texture; }

    // Napravi objekat i vraca njegov index
    int add(const Mesh& mesh, const DrawItem& style);

    //Update objekta
    void update(int index, const Mesh& mesh);   

    //Pristup objektu
    DrawItem& item(int index) { return items[index]; }

    void setGuitarCenter(Vec2 c) { center = c; }

    float inchesPerPixel(const View& view, int fbWidth, int fbHeight) const;
    void render(const View& view, int fbWidth, int fbHeight);

private:
    float fitScale(float aspect) const;
    void draw(const DrawItem& it);

    unsigned int program = 0;
    unsigned int bgVao = 0, bgVbo = 0, background = 0;
    std::vector<DrawItem> items;
    std::vector<unsigned int> textures;
    Vec2 center = { 0, 0 };

    struct {
        int center, scale, aspect, mirror, angle, zoom, pan, raw;
        int tex, useTex, color, alpha;
    } u = {};
};
