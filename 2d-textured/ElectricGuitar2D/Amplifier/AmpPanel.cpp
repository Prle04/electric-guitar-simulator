#include "AmpPanel.h"

bool AmpPanel::init() {
    static const char* vs = R"(#version 330 core
layout(location=0) in vec2 aPos;
layout(location=1) in vec3 aColor;
out vec3 vColor;
void main(){gl_Position=vec4(aPos,0.0,1.0);vColor=aColor;}
)";
    static const char* fs = R"(#version 330 core
in vec3 vColor;out vec4 FragColor;
void main(){FragColor=vec4(vColor,1.0);}
)";

    GLuint a = compile(GL_VERTEX_SHADER, vs), b = compile(GL_FRAGMENT_SHADER, fs);
    if (!a || !b) {
        if (a) glDeleteShader(a);
        if (b) glDeleteShader(b);
        return false;
    }

    program = glCreateProgram();
    glAttachShader(program, a);
    glAttachShader(program, b);
    glLinkProgram(program);

    GLint ok = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    glDeleteShader(a);
    glDeleteShader(b);
    if (!ok) {
        glDeleteProgram(program);
        program = 0;
        return false;
    }

    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);
    return true;
}


void AmpPanel::destroy() {
    if (vbo) glDeleteBuffers(1, &vbo);
    if (vao) glDeleteVertexArrays(1, &vao);
    if (program) glDeleteProgram(program);
    vbo = vao = program = 0;
}


//Pamti ugao i racuna pomeraj
bool AmpPanel::mouseDown(double x, double y) {
    if (!insidePanel(x, y))
        return false;

    for (int i = 0; i < 6; ++i) {
        float cx = knobX(i), cy = knobY();
        if (std::hypot(x - cx, y - cy) < 26.f) {
            active = i;
            lastAngle = std::atan2(y - cy, x - cx);
            return true;
        }
    }

    return true; 
}


bool AmpPanel::mouseUp() {
    if (active < 0)
        return false;

    active = -1;
    return true;
}



//Racuna ugao i pomeraj misa i optimizuje u zavisnosti gde smo uhvatili
bool AmpPanel::mouseMove(double x, double y) {
    if (active < 0)
        return false;

    const double angle = std::atan2(y - knobY(), x - knobX(active));
    double d = angle - lastAngle;

    while (d > 3.141592653589793)
        d -= 6.283185307179586;
    while (d < -3.141592653589793)
        d += 6.283185307179586;

    if (std::hypot(x - knobX(active), y - knobY()) > 7.0)
        values[active] = std::max(0.f, std::min(1.f, values[active] + float(d / 4.71238898038)));

    lastAngle = angle;
    return true;
}


void AmpPanel::render(int width, int height) {
    if (!program || width <= 0 || height <= 0)
        return;

    w = width;
    h = height;

    //Velicina i pozicija za iscrtavanje
    const float scale = std::min(1.f, float(w) / 640.f);
    panelW = std::min(550.f * scale, float(w) - 24.f);
    panelH = 150.f * scale;
    left = float(w) - panelW - 18.f * scale;
    top = float(h) - panelH - 18.f * scale;

    vertices.clear();

    //Iscrtava pozadinu i naslov
    rect(left, top, panelW, panelH, { 0.075f, 0.078f, 0.089f });
    rect(left + 3 * scale, top + 3 * scale, panelW - 6 * scale, panelH - 6 * scale, { 0.16f, 0.16f, 0.17f });
    rect(left + 6 * scale, top + 6 * scale, panelW - 12 * scale, panelH - 12 * scale, { 0.095f, 0.096f, 0.10f });

    label("AMP CONTROLS", left + 18 * scale, top + 14 * scale, 2.2f * scale, { 0.88f, 0.73f, 0.48f });
    rect(left + 16 * scale, top + 36 * scale, panelW - 32 * scale, 1.6f * scale, { 0.57f, 0.43f, 0.22f });


    //Iscrtava svako dugme
    const char* names[6] = { "GAIN", "OVERDRIVE", "BASS", "MIDDLE", "TREBLE", "MASTER" };
    for (int i = 0; i < 6; ++i) {
        float cx = knobX(i), cy = knobY(), r = 22 * scale;

        disk(cx, cy, r + 4 * scale, { 0.34f, 0.28f, 0.18f });
        disk(cx, cy, r, { 0.79f, 0.67f, 0.46f });
        disk(cx, cy, r - 4 * scale, { 0.17f, 0.17f, 0.18f });

        const float theta = float(-2.36 + values[i] * 4.72);
        const float dx = std::sin(theta), dy = -std::cos(theta);
        line(cx + dx * 5 * scale, cy + dy * 5 * scale,
            cx + dx * 17 * scale, cy + dy * 17 * scale,
            3 * scale, { 0.97f, 0.86f, 0.62f });

        const float textW = float(std::string(names[i]).size()) * 6 * 1.45f * scale;
        label(names[i], cx - textW / 2, cy + 32 * scale, 1.45f * scale, { 0.86f, 0.84f, 0.78f });

        std::string val = std::to_string(int(std::round(values[i] * 10)));
        label(val, cx - 3 * 1.55f * scale, cy + 48 * scale, 1.55f * scale, { 0.63f, 0.64f, 0.65f });
    }

    if (vertices.empty())
        return;

    //Pamti se stanje jer je nezavisan pa ne treba da menja stanje gitare
    GLint oldProgram, oldVAO, oldArrayBuffer;
    glGetIntegerv(GL_CURRENT_PROGRAM, &oldProgram);
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &oldVAO);
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &oldArrayBuffer);

    //Iscrta sve i vrati kako je bilo
    GLboolean depth = glIsEnabled(GL_DEPTH_TEST);
    if (depth)
        glDisable(GL_DEPTH_TEST);

    glUseProgram(program);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_DYNAMIC_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, GLsizei(vertices.size() / 5));

    glBindVertexArray(oldVAO);
    glBindBuffer(GL_ARRAY_BUFFER, oldArrayBuffer);
    glUseProgram(oldProgram);

    if (depth)
        glEnable(GL_DEPTH_TEST);
}


bool AmpPanel::insidePanel(double x, double y) const {
    return x >= left && x <= left + panelW && y >= top && y <= top + panelH;
}


float AmpPanel::knobX(int i) const {
    return left + panelW * (float(i) + 0.5f) / 6.f;
}


float AmpPanel::knobY() const {
    return top + panelH * 0.46f;
}


//Kompajlira sejder
GLuint AmpPanel::compile(GLenum t, const char* src) {
    GLuint sh = glCreateShader(t);
    glShaderSource(sh, 1, &src, nullptr);
    glCompileShader(sh);

    GLint ok = GL_FALSE;
    glGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        glDeleteShader(sh);
        return 0;
    }
    return sh;
}



//Pomocni alati za iscrtavanje
void AmpPanel::vertex(float x, float y, RGB c) {
    vertices.insert(vertices.end(), { x / float(w) * 2 - 1, 1 - y / float(h) * 2, c.r, c.g, c.b });
}


void AmpPanel::tri(float x1, float y1, float x2, float y2, float x3, float y3, RGB c) {
    vertex(x1, y1, c);
    vertex(x2, y2, c);
    vertex(x3, y3, c);
}


void AmpPanel::rect(float x, float y, float ww, float hh, RGB c) {
    tri(x, y, x + ww, y, x + ww, y + hh, c);
    tri(x, y, x + ww, y + hh, x, y + hh, c);
}


void AmpPanel::disk(float x, float y, float r, RGB c) {
    for (int i = 0; i < 40; i++) {
        float a = i * 6.2831853f / 40, b = (i + 1) * 6.2831853f / 40;
        tri(x, y,
            x + std::cos(a) * r, y + std::sin(a) * r,
            x + std::cos(b) * r, y + std::sin(b) * r, c);
    }
}


void AmpPanel::line(float x, float y, float xx, float yy, float thick, RGB c) {
    float dx = xx - x, dy = yy - y, len = std::hypot(dx, dy);
    if (len < 0.0001f)
        return;

    float ox = -dy / len * thick / 2, oy = dx / len * thick / 2;
    tri(x + ox, y + oy, xx + ox, yy + oy, xx - ox, yy - oy, c);
    tri(x + ox, y + oy, xx - ox, yy - oy, x - ox, y - oy, c);
}


const char* AmpPanel::glyph(char c) const {
    switch (c) {
    case 'A': return "01110100011000111111100011000110001";
    case 'B': return "11110100011000111110100011000111110";
    case 'C': return "01111100001000010000100001000001111";
    case 'D': return "11110100011000110001100011000111110";
    case 'E': return "11111100001000011110100001000011111";
    case 'F': return "11111100001000011110100001000010000";
    case 'G': return "01111100001000010111100011000101111";
    case 'I': return "11111001000010000100001000010011111";
    case 'L': return "10000100001000010000100001000011111";
    case 'M': return "10001110111010110101100011000110001";
    case 'N': return "10001110011010110011100011000110001";
    case 'O': return "01110100011000110001100011000101110";
    case 'P': return "11110100011000111110100001000010000";
    case 'R': return "11110100011000111110101001001010001";
    case 'S': return "01111100001000001110000010000111110";
    case 'T': return "11111001000010000100001000010000100";
    case 'V': return "10001100011000110001100010101000100";
    case '0': return "01110100011001110101110011000101110";
    case '1': return "00100011000010000100001000010001110";
    case '2': return "01110100010000100010001000100011111";
    case '3': return "11110000010000101110000010000111110";
    case '4': return "00010001100101010010111110001000010";
    case '5': return "11111100001111000001000010000111110";
    case '6': return "00110010001000011110100011000101110";
    case '7': return "11111000010001000100010000100001000";
    case '8': return "01110100011000101110100011000101110";
    case '9': return "01110100011000101111000010001001100";
    default:  return "00000000000000000000000000000000000";
    }
}


void AmpPanel::label(const std::string& s, float x, float y, float sz, RGB c) {
    for (char ch : s) {
        const char* bits = glyph(ch);
        for (int row = 0; row < 7; row++)
            for (int col = 0; col < 5; col++)
                if (bits[row * 5 + col] == '1')
                    rect(x + col * sz, y + row * sz, sz * 0.82f, sz * 0.85f, c);
        x += sz * 6;
    }
}
