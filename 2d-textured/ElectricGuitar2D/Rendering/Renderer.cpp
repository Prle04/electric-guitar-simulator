#include "Renderer.h"
#include "../Utils/Util.h"

#include <GL/glew.h>
#include <algorithm>
#include <iostream>

#define STB_IMAGE_IMPLEMENTATION
#include "../Vendor/stb_image.h"

namespace {
    const float VIEW_W = 39.8f, VIEW_H = 14.6f, MARGIN = 1.9f;

    // Svako teme: x, y, u, v
    void setupVertexLayout() {
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
        glEnableVertexAttribArray(1);
    }
}

namespace Style {
    DrawItem flat(Color c, float alpha) {
        DrawItem d; d.color = c; d.alpha = alpha; return d;
    }
    DrawItem shadow(float alpha) {
        DrawItem d = flat({ 0, 0, 0 }, alpha); d.wire = false; return d;
    }
    DrawItem textured(unsigned int texture, float alpha) {
        DrawItem d; d.texture = texture; d.alpha = alpha; return d;
    }
}


bool Renderer::init(const char* vertexPath, const char* fragmentPath) {
    program = createShader(vertexPath, fragmentPath);
    if (!program)
        return false;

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
    u.tex = loc("uTex");
    u.useTex = loc("uUseTex");
    u.color = loc("uColor");
    u.alpha = loc("uAlpha");

    Mesh bg = Geo::rect(-1, -1, 1, 1);
    glGenVertexArrays(1, &bgVao);
    glGenBuffers(1, &bgVbo);
    glBindVertexArray(bgVao);
    glBindBuffer(GL_ARRAY_BUFFER, bgVbo);
    glBufferData(GL_ARRAY_BUFFER, bg.size() * sizeof(float), bg.data(), GL_STATIC_DRAW);
    setupVertexLayout();
    glBindVertexArray(0);
    return true;
}

void Renderer::destroy() {
    for (DrawItem& it : items) {
        glDeleteBuffers(1, &it.vbo);
        glDeleteVertexArrays(1, &it.vao);
    }
    items.clear();
    if (!textures.empty()) glDeleteTextures((int)textures.size(), textures.data());
    textures.clear();
    glDeleteBuffers(1, &bgVbo);
    glDeleteVertexArrays(1, &bgVao);
    if (program) glDeleteProgram(program);
    program = 0;
}

unsigned int Renderer::loadTexture(const char* path, bool repeat, bool mipmaps) {
    int w = 0, h = 0, channels = 0;
    //Ucita red slike i pretvori u niz piksela
    stbi_set_flip_vertically_on_load(1);  
    unsigned char* pixels = stbi_load(path, &w, &h, &channels, 4);
    if (!pixels) {
        std::cerr << "Cannot open texture: " << path << '\n';
        return 0;
    }

    //Napravi teksturu i prekopira piksele
    unsigned int tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);

    if (mipmaps) 
        glGenerateMipmap(GL_TEXTURE_2D);   


    //Podesavanja kada se zumira da ne treperi slika tipa
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, mipmaps ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, repeat ? GL_REPEAT : GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, 0);
    stbi_image_free(pixels);
    textures.push_back(tex);
    std::cout << "Texture loaded: " << path << " (" << w << "x" << h << ")\n";
    return tex;
}

int Renderer::add(const Mesh& mesh, const DrawItem& style) {
    DrawItem it = style;
    glGenVertexArrays(1, &it.vao);
    glGenBuffers(1, &it.vbo);
    glBindVertexArray(it.vao);
    glBindBuffer(GL_ARRAY_BUFFER, it.vbo);
    glBufferData(GL_ARRAY_BUFFER, mesh.size() * sizeof(float), mesh.data(), GL_STATIC_DRAW);
    setupVertexLayout();
    glBindVertexArray(0);
    it.count = (int)mesh.size() / 4;
    items.push_back(it);
    return (int)items.size() - 1;
}

void Renderer::update(int index, const Mesh& mesh) {
    DrawItem& it = items[index];
    glBindBuffer(GL_ARRAY_BUFFER, it.vbo);
    glBufferData(GL_ARRAY_BUFFER, mesh.size() * sizeof(float), mesh.data(), GL_DYNAMIC_DRAW);
    it.count = (int)mesh.size() / 4;
}

float Renderer::fitScale(float aspect) const {
    return std::min(MARGIN * aspect / VIEW_W, MARGIN / VIEW_H);
}

float Renderer::inchesPerPixel(const View& view, int fbWidth, int fbHeight) const {
    if (fbWidth <= 0 || fbHeight <= 0)
        return 0.03f;
    float aspect = fbWidth / (float)fbHeight;
    return 2.0f / (fbHeight * fitScale(aspect) * view.zoom);
}

void Renderer::draw(const DrawItem& it) {
    glUniform1i(u.useTex, it.texture ? 1 : 0);
    glBindTexture(GL_TEXTURE_2D, it.texture);
    glUniform3f(u.color, it.color.r, it.color.g, it.color.b);
    glUniform1f(u.alpha, it.alpha);
    glBindVertexArray(it.vao);
    glDrawArrays(GL_TRIANGLES, 0, it.count);
}

void Renderer::render(const View& view, int W, int H) {
    if (W <= 0 || H <= 0)
        return;   
    float aspect = W / (float)H;

    glViewport(0, 0, W, H);
    glClearColor(0.05f, 0.052f, 0.06f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glUseProgram(program);
    glActiveTexture(GL_TEXTURE0);
    glUniform1i(u.tex, 0);
    glUniform2f(u.center, center.x, center.y);
    glUniform1f(u.scale, fitScale(aspect));
    glUniform1f(u.aspect, aspect);
    glUniform1f(u.mirror, view.mirror);
    glUniform1f(u.angle, view.angleDeg * 3.14159265f / 180.0f);
    glUniform1f(u.zoom, view.zoom);
    glUniform2f(u.pan, view.pan.x, view.pan.y);

    if (background) {
        DrawItem bg = Style::textured(background);
        bg.vao = bgVao; bg.count = 6;
        glUniform1i(u.raw, 1);
        draw(bg);
        glUniform1i(u.raw, 0);
    }

    //Prodje kroz sve iteme i iscrta ih
    for (const DrawItem& it : items) 
        draw(it);

    //Za wireframe prikaz -- opciono
    if (view.wireframe) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        for (const DrawItem& it : items) {
            if (!it.wire) continue;
            DrawItem line = it;
            line.texture = 0;
            line.color = { 0.35f, 0.9f, 1.0f };
            line.alpha = 0.55f;
            draw(line);
        }
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    }
    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0);
}
