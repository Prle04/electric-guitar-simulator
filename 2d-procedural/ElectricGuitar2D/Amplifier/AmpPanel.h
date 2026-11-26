#pragma once
// Standalone OpenGL 3.3 Core amp overlay. No external libraries needed beyond GLEW.
#include <GL/glew.h>
#include <array>
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

class AmpPanel {
public:
    bool init();
    void destroy();
    bool mouseDown(double x, double y);
    bool mouseUp();
    bool mouseMove(double x, double y);
    void render(int width, int height);
    std::array<float, 6> values{ {0.3f,0.0f,0.5f,0.5f,0.5f,0.7f} };
private:
    struct RGB { float r, g, b; };
    GLuint program = 0, vao = 0, vbo = 0;
    int w = 1400, h = 800, active = -1;
    float panelW = 490, panelH = 150, left = 892, top = 632;
    double lastAngle = 0;
    std::vector<float> vertices;
    bool insidePanel(double x, double y)const;
    float knobX(int i)const;
    float knobY()const;
    GLuint compile(GLenum t, const char* src);
    void vertex(float x, float y, RGB c);
    void tri(float x1, float y1, float x2, float y2, float x3, float y3, RGB c);
    void rect(float x, float y, float ww, float hh, RGB c);
    void disk(float x, float y, float r, RGB c);
    void line(float x, float y, float xx, float yy, float thick, RGB c);
    // 5x7 embedded bitmap font, uppercase and digits (no dependency on font files).
    const char* glyph(char c)const;
    void label(const std::string& s, float x, float y, float sz, RGB c);
};