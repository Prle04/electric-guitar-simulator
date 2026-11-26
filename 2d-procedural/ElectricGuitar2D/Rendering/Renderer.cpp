#include "Renderer.h"
#include "../Utils/Util.h"

#include <GL/glew.h>
#include <algorithm>
#include <cmath>
#include <iostream>


namespace {
    const int MAX_OUTLINE = 160;   // mora da odgovara velicini niza uOutline u guitar.frag
    const float VIEW_W = 39.8f, VIEW_H = 14.6f, MARGIN = 1.9f;
}

namespace Style {

    //Kreira flat item za iscrtavanje
    DrawItem flat(Color c, float alpha) {
        DrawItem d;
        d.mat = Material::Flat;
        d.color = c;
        d.alpha = alpha;
        return d;
    }

    //Postavlja senku
    DrawItem shadow(float alpha) {
        DrawItem d = flat({ 0, 0, 0 }, alpha);
        d.wire = false;
        return d;
    }


    //Postavlja plastiku
    DrawItem plastic(Color c, float shape, Vec2 center, Vec2 size, float grain) {
        DrawItem d;
        d.mat = Material::Plastic;
        d.color = c;
        d.localCenter = center;
        d.localSize = size;
        d.p[0] = shape;
        d.p[1] = grain;
        return d;
    }

    //Iscrtavanje metalnog dela
    DrawItem metal(Color c, float shape, Vec2 center, Vec2 size, float detail) {
        DrawItem d;
        d.mat = Material::Metal;
        d.color = c;
        d.localCenter = center;
        d.localSize = size;
        d.p[0] = shape;
        d.p[1] = detail;
        return d;
    }

    //Lakiranje
    DrawItem lacquer(Color c, Vec2 center, Vec2 size) {
        DrawItem d;
        d.mat = Material::Lacquer;
        d.color = c;
        d.localCenter = center;
        d.localSize = size;
        d.p[0] = Shape::Plate;
        return d;
    }
}

bool Renderer::init(const char* vertexPath, const char* fragmentPath) {

    //Ucitavamo sejdere
    program = createShader(vertexPath, fragmentPath);
    if (!program) 
        return false;

    //Dobavljamo i setujemo uniformne promenljive
    auto loc = [this](const char* n) { 
        return glGetUniformLocation(program, n);
    };

    u.center = loc("uCenter");
    u.scale = loc("uScale");
    u.aspect = loc("uAspect");
    u.mirror = loc("uMirror");
    u.angle = loc("uAngle");
    u.zoom = loc("uZoom");
    u.pan = loc("uPan");
    u.raw = loc("uRaw");
    u.mat = loc("uMat");
    u.color = loc("uColor");
    u.alpha = loc("uAlpha");
    u.lc = loc("uLC");
    u.ls = loc("uLS");
    u.axis = loc("uAxis");
    u.p = loc("uP");
    u.px = loc("uPx");
    u.res = loc("uRes");
    u.outline = loc("uOutline");
    u.outlineN = loc("uOutlineN");

    //Pripremamo iscrtavanje velikog trougla kao pozadine
    const float bg[] = { -1, -1, 3, -1, -1, 3 };
    glGenVertexArrays(1, &bgVao);
    glGenBuffers(1, &bgVbo);
    glBindVertexArray(bgVao);
    glBindBuffer(GL_ARRAY_BUFFER, bgVbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(bg), bg, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);
    return true;
}

void Renderer::destroy() {
    for (DrawItem& it : items) {
        glDeleteBuffers(1, &it.vbo);
        glDeleteVertexArrays(1, &it.vao);
    }
    items.clear();
    glDeleteBuffers(1, &bgVbo);
    glDeleteVertexArrays(1, &bgVao);
    if (program) glDeleteProgram(program);
    program = 0;
}

int Renderer::add(const Triangles& tris, const DrawItem& style) {
    DrawItem it = style;
    glGenVertexArrays(1, &it.vao);
    glGenBuffers(1, &it.vbo);
    glBindVertexArray(it.vao);
    glBindBuffer(GL_ARRAY_BUFFER, it.vbo);
    glBufferData(GL_ARRAY_BUFFER, tris.size() * sizeof(float), tris.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);
    it.count = (int)tris.size() / 2;
    items.push_back(it);
    return (int)items.size() - 1;
}

void Renderer::update(int index, const Triangles& tris) {
    DrawItem& it = items[index];
    glBindBuffer(GL_ARRAY_BUFFER, it.vbo);
    glBufferData(GL_ARRAY_BUFFER, tris.size() * sizeof(float), tris.data(), GL_DYNAMIC_DRAW);
    it.count = (int)tris.size() / 2;
}


//Setujemo i saljemo sejderu konturu gitare
void Renderer::setBodyOutline(const Polygon& outline) {
    int n = std::min((int)outline.size(), MAX_OUTLINE);
    if ((int)outline.size() > MAX_OUTLINE)
        std::cerr << "Kontura tela ima vise od " << MAX_OUTLINE << " tacaka, visak se odbacuje.\n";
    std::vector<float> data;
    for (int i = 0; i < n; ++i) {
        data.push_back(outline[i].x);
        data.push_back(outline[i].y);
    }
    glUseProgram(program);
    glUniform2fv(u.outline, n, data.data());
    glUniform1i(u.outlineN, n);
}

//Skaliramo da gitara stane u prozor
float Renderer::fitScale(float aspect) const {
    return std::min(MARGIN * aspect / VIEW_W, MARGIN / VIEW_H);
}


float Renderer::inchesPerPixel(const View& view, int fbWidth, int fbHeight) const {
    if (fbWidth <= 0 || fbHeight <= 0) return 0.03f;
    float aspect = fbWidth / (float)fbHeight;
    return 2.0f / (fbHeight * fitScale(aspect) * view.zoom);
}


void Renderer::draw(const DrawItem& it, unsigned int primitive) {
    glUniform1i(u.mat, (int)it.mat);
    glUniform3f(u.color, it.color.r, it.color.g, it.color.b);
    glUniform1f(u.alpha, it.alpha);
    glUniform2f(u.lc, it.localCenter.x, it.localCenter.y);
    glUniform2f(u.ls, it.localSize.x, it.localSize.y);
    glUniform2f(u.axis, it.axis.x, it.axis.y);
    glUniform4fv(u.p, 1, it.p);
    glBindVertexArray(it.vao);
    glDrawArrays(primitive, 0, it.count);
}


void Renderer::render(const View& view, int W, int H) {
    if (W <= 0 || H <= 0)
        return;  

    float aspect = W / (float)H;

    glViewport(0, 0, W, H);
    glClearColor(0.05f, 0.052f, 0.06f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    //Da bi se omogucilo mesanje boja oblika
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glUseProgram(program);
    glUniform2f(u.center, center.x, center.y);
    glUniform1f(u.scale, fitScale(aspect));
    glUniform1f(u.aspect, aspect);
    glUniform1f(u.mirror, view.mirror);
    glUniform1f(u.angle, view.angleDeg * 3.14159265f / 180.0f);
    glUniform1f(u.zoom, view.zoom);
    glUniform2f(u.pan, view.pan.x, view.pan.y);
    glUniform1f(u.px, inchesPerPixel(view, W, H));
    glUniform2f(u.res, (float)W, (float)H);

    //Iscrtavamo pozadinu
    glUniform1i(u.raw, 1);
    glUniform1i(u.mat, (int)Material::Background);
    glBindVertexArray(bgVao);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glUniform1i(u.raw, 0);
    
    //Iscrtavamo sve delove gitare
    for (const DrawItem& it : items)
        draw(it, GL_TRIANGLES);


    //Wireframe prikaz
    if (view.wireframe) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        for (const DrawItem& it : items) {
            if (!it.wire)
                continue;
            DrawItem line = it;
            line.mat = Material::Flat;
            line.color = { 0.35f, 0.9f, 1.0f };
            line.alpha = 0.55f;
            draw(line, GL_TRIANGLES);
        }
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    }
    glBindVertexArray(0);
}

int Renderer::triangleCount() const {
    int n = 0;
    for (const DrawItem& it : items)
        if (it.mat != Material::BodyShadow && it.mat != Material::BoxShadow)
            n += it.count / 3;
    return n;
}
