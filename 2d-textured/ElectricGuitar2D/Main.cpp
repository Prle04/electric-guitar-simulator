#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iostream>
#include <array>
#include <thread>
#include <chrono>
#include "Rendering/Renderer.h"
#include "Guitar/Guitar.h"
#include "Guitar/GuitarLayout.h"
#include "Audio/GuitarAudio.h"
#include "Amplifier/AmpPanel.h"

namespace {

    // MIDI note, svaki broj predstavlja jednu notu. Razlika od 12 menja oktavu
    constexpr std::array<int, 6> OpenNotes = { 40,45,50,55,59,64 };
    struct Chord { const char* name; std::array<int, 6> frets; };

    //Svi akordi, -1 znaci da se ta zica ne svira
    constexpr std::array<Chord, 14> Chords = { {
        {"A", {-1,0,2,2,2,0}}, {"Am",{-1,0,2,2,1,0}},
        {"H", {-1,2,4,4,4,2}}, {"Hm",{-1,2,4,4,3,2}},
        {"C", {-1,3,2,0,1,0}}, {"Cm",{-1,3,5,5,4,3}},
        {"D", {-1,-1,0,2,3,2}}, {"Dm",{-1,-1,0,2,3,1}},
        {"E", {0,2,2,1,0,0}}, {"Em",{0,2,2,0,0,0}},
        {"F", {1,3,3,2,1,1}}, {"Fm",{1,3,3,1,1,1}},
        {"G", {3,2,0,0,0,3}}, {"Gm",{3,5,5,3,3,3}}
    } };


    //Na osnovu slova biramo koji ce se akord odsvirati
    int chordIndexFromKey(int key, bool minor) {
        int major = -1;
        switch (key) {
        case GLFW_KEY_A: major = 0; break;
        case GLFW_KEY_B: case GLFW_KEY_H: major = 2; break;
        case GLFW_KEY_C: major = 4; break;
        case GLFW_KEY_D: major = 6; break;
        case GLFW_KEY_E: major = 8; break;
        case GLFW_KEY_F: major = 10; break;
        case GLFW_KEY_G: major = 12; break;
        default: return -1;
        }
        return major + (minor ? 1 : 0);
    }


    struct App {
        View view; //Klasa za tipa zoom, pomeranje...
        Guitar* guitar = nullptr;
        GuitarAudio* audio = nullptr;
        Renderer* renderer = nullptr;
        AmpPanel* amp = nullptr;

        bool panning = false; //Da li korisnik pomera gitaru
        bool picking = false; // Da li korisnik svira 
        bool dirty = true; // Signal da je nastala promena

        //Podesavanaja potenciometara i prekidaca na gitaru
        int draggingKnob = -1;
        bool draggingSwitch = false;
        float switchDrag = 0.f; //Pomeraj
        float switchStartDrag = 0.f; //Pozicija prekidaca
        float switchStartCursorY = 0.f; // koordinata y pre pocetka prevlacenja

        //Ugao prethodnog stanja da bih izracunao promenu
        double previousKnobAngle = 0;

        int hoverKnob = -1; //Sta smo hoverovali tipa neck volume, bridge volume...
        bool hoverSwitch = false; //A ovo za pickup selektor

        // neck vol, bridge vol, neck tone, bridge tone
        std::array<float, 4> knobs{ {1.f,1.f,1.f,1.f} };

        // top neck, middle both, bottom bridge
        int pickupPosition = 1;

        double lastX = 0, lastY = 0; //Koordinate kursora

        //Rythm rezim
        int chord = -1, lastPicked = -1;

        //Solo rezim
        bool solo = false;
        int soloString = -1, soloFret = 0;


        //Nacin na koji sam resio sta se desava kada se pritisne vise akorda da se svira
        std::array<unsigned long long, 7> pressedOrder{};
        unsigned long long keyCounter = 0;

        //Zbog polozaja    
        bool wasVibrating = false;
    };


    //Dajemo pristup prethodno sacuvanog stanja
    App* app(GLFWwindow* w)
    {
        return static_cast<App*>(glfwGetWindowUserPointer(w));
    }

    //Normalizacija da sve prati centar prozora
    Vec2 cursorToView(GLFWwindow* w, double cx, double cy) {
        int ww, wh;
        glfwGetWindowSize(w, &ww, &wh);
        if (ww <= 0 || wh <= 0)
            return { 0,0 };
        float aspect = (float)ww / wh;
        return {
            (float)(cx / ww * 2.0 - 1.0) * aspect, (float)(1.0 - cy / wh * 2.0)
        };
    }


    // Radimo transformacije da bismo odredili tacnu poziciju tacke na gitari jer gitara moze biti zumirana...
    Vec2 cursorToGuitar(GLFWwindow* w, double x, double y) {
        int ww, wh;
        glfwGetWindowSize(w, &ww, &wh);
        if (ww <= 0 || wh <= 0)
            return { 0,0 };
        const View& v = app(w)->view;
        Vec2 p = cursorToView(w, x, y);
        const float aspect = (float)ww / wh;
        const float fit = std::min(1.9f * aspect / 39.8f, 1.9f / 14.6f);
        p.x = (p.x - v.pan.x) / (fit * v.zoom);
        p.y = (p.y - v.pan.y) / (fit * v.zoom);
        const float angle = -v.angleDeg * 3.14159265358979323846f / 180.0f;
        float c = std::cos(angle), s = std::sin(angle);
        float xx = c * p.x - s * p.y, yy = s * p.x + c * p.y;
        return { xx * v.mirror + GuitarLayout::ViewCenterX, yy };
    }


    int findString(Vec2 p) {
        //Proveravamo opseg
        if (p.x< GuitarLayout::saddleX(0) - 0.5f || p.x>GuitarLayout::NutX + 0.1f)
            return -1;

        //Ako je u opsegu trazimo najblizu zicu
        int best = -1;
        float distance = 0.17f;
        for (int i = 0;i < 6;++i) {
            float d = std::fabs(p.y - GuitarLayout::stringYAt(i, p.x));
            if (d < distance) {
                distance = d;
                best = i;
            }
        }
        return best;
    }


    //Slotovi i stanje za akorde
    constexpr std::array<int, 6> OpenFrets = { 0,0,0,0,0,0 };
    int chordSlot(int key) {
        switch (key) {
        case GLFW_KEY_A:return 0;
        case GLFW_KEY_H:case GLFW_KEY_B:return 1;
        case GLFW_KEY_C:return 2;
        case GLFW_KEY_D:return 3;
        case GLFW_KEY_E:return 4;
        case GLFW_KEY_F:return 5;
        case GLFW_KEY_G:return 6;
        default:return -1;
        }
    }


    //Refresuje prikaz stanja na gitari
    void refreshFingering(GLFWwindow* w) {
        App* a = app(w);
        if (a->solo) {
            auto marks = OpenFrets;
            if (a->soloString >= 0)
                marks[a->soloString] = a->soloFret;
            a->guitar->setChordFrets(*a->renderer, marks);
        }
        else {
            a->guitar->setChordFrets(*a->renderer, a->chord < 0 ? OpenFrets : Chords[a->chord].frets);
        }
        a->dirty = true;
    }


    //Odredimo koji akord je trenutno aktivan i ako ima promena pozovemo da se azurira na gitari
    void refreshChord(GLFWwindow* w) {
        App* a = app(w);
        int slot = -1;
        unsigned long long newest = 0;
        for (int i = 0;i < 7;++i)
            if (a->pressedOrder[i] > newest) {
                newest = a->pressedOrder[i];
                slot = i;
            }

        bool minor = glfwGetKey(w, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS ||
            glfwGetKey(w, GLFW_KEY_RIGHT_SHIFT) == GLFW_PRESS;
        int next = slot < 0 ? -1 : slot * 2 + (minor ? 1 : 0);
        if (next != a->chord) { a->chord = next;refreshFingering(w); }
    }


    int fretAt(float x) {
        //Proveravamo granice
        if (x > GuitarLayout::NutX || x < GuitarLayout::fretboardEndX())
            return -1;

        //Ako jeste trazimo prag u kojem se nalazi kursor
        for (int fret = 1;fret <= 22;++fret)
            if (x >= GuitarLayout::fretX(fret))
                return fret;
        return -1;
    }


    void pluck(GLFWwindow* w, int i, int forcedFret = -1) {
        App* a = app(w);

        if (i < 0 || i>5)
            return;
        // 3 stanja:
        // 1. Ako je forcedFret >= 0 onda si u solo rezimu i koristi taj prag
        // 2. Ako je forcedFret = - 1 i nije izabran akord sviraj open chords
        // 3. Ako je forcedFret = -1 i izabran je akord preuzmi sve od tog akorda
        int fret = forcedFret >= 0 ? forcedFret : (a->chord < 0 ? 0 : Chords[a->chord].frets[i]);

        if (fret < 0)
            return;

        //Krece pomeranje zica i ispustanje zvuka 
        a->guitar->pluck(i, glfwGetTime());
        a->audio->pluck(i, OpenNotes[i] + fret);
        //Signal za osvezavanje
        a->dirty = true;
    }


    void soloPick(GLFWwindow* w, Vec2 p, bool allowOpen) {
        App* a = app(w);
        int i = findString(p);
        if (i < 0)
            return;

        int fret = fretAt(p.x);

        //Ako zelimo otvoreni akord da odsviramo onda sviramo levo skroz
        if (fret < 0 && allowOpen && p.x < GuitarLayout::fretboardEndX())
            fret = 0;

        if (fret < 0)
            return;

        //Zastita
        if (a->soloString == i && a->soloFret == fret && a->lastPicked == i)
            return;

        //Azuriranje i sviranje
        a->soloString = i;
        a->soloFret = fret;
        refreshFingering(w);
        pluck(w, i, fret);
        a->lastPicked = i;
    }


    const char* knobName(int i) {
        static const char* names[] = { "Neck Volume","Bridge Volume","Neck Tone","Bridge Tone" };
        return i >= 0 && i < 4 ? names[i] : "";
    }


    void updateTitle(GLFWwindow* w) {
        App* a = app(w);
        char title[640];
        const char* pickup = a->pickupPosition == 0 ? "NECK (gore)" : a->pickupPosition == 1 ? "BOTH (sredina)" : "BRIDGE (dole)";
        const char* focus = a->draggingKnob >= 0 ? knobName(a->draggingKnob) :
            a->draggingSwitch ? "Pickup Selector" :
            a->hoverKnob >= 0 ? knobName(a->hoverKnob) :
            a->hoverSwitch ? "Pickup Selector" : "";
        std::snprintf(title, sizeof(title),
            "Electric Guitar | %s %s | Prekidac: %s | Neck Volume %.0f/10 | Bridge Volume %.0f/10 | Neck Tone %.0f/10 | Bridge Tone %.0f/10 | %s%s",
            a->solo ? "SOLO" : "AKORD", a->solo ? "" : (a->chord < 0 ? "otvorene" : Chords[a->chord].name),
            pickup, a->knobs[0] * 10, a->knobs[1] * 10, a->knobs[2] * 10, a->knobs[3] * 10,
            focus[0] ? "Kontrola: " : "", focus);
        glfwSetWindowTitle(w, title);
    }


    //Setujemo samo stanje nakon izmena i za audio i za vizuelno
    void syncControls(GLFWwindow* w) {
        App* a = app(w);
        a->guitar->setControls(*a->renderer, a->knobs, a->pickupPosition, a->switchDrag);
        a->audio->setControls(a->knobs, a->pickupPosition);
        a->dirty = true;
    }


    //Matematicki racuna da li sam misem pritisnuo na neku civiju
    int hitKnob(Vec2 p) {
        constexpr float xy[4][2] = {
            {3.17f,-3.08f},{5.68f,-3.29f},{4.29f,-4.86f},{6.69f,-5.06f}
        };
        for (int i = 0;i < 4;++i) {
            float dx = p.x - xy[i][0], dy = p.y - xy[i][1];
            if (dx * dx + dy * dy < 0.62f * 0.62f)
                return i;
        }
        return -1;
    }

    //A ovo da li sam pritisnuo na prekidac
    bool hitSwitch(Vec2 p) {
        float dx = p.x - 15.27f, dy = p.y - 3.06f;
        return dx * dx + dy * dy < 0.80f * 0.80f;
    }

    //Zumiranje
    void onScroll(GLFWwindow* w, double, double dy) {
        App* a = app(w);
        double cx, cy;
        glfwGetCursorPos(w, &cx, &cy);
        Vec2 m = cursorToView(w, cx, cy);
        float z0 = a->view.zoom, z1 = std::min(12.0f, std::max(0.6f, z0 * std::exp((float)dy * 0.15f)));
        a->view.pan.x = m.x - (m.x - a->view.pan.x) * z1 / z0;
        a->view.pan.y = m.y - (m.y - a->view.pan.y) * z1 / z0;
        a->view.zoom = z1;a->dirty = true;
    }


    //Dobavlja koordinate na pojacalu
    Vec2 ampCursor(GLFWwindow* w, double x, double y) {
        int ww = 1, wh = 1, fw = 1, fh = 1;
        glfwGetWindowSize(w, &ww, &wh);
        glfwGetFramebufferSize(w, &fw, &fh);
        return { float(x * fw / std::max(1,ww)), float(y * fh / std::max(1,wh)) };
    }


    void onMouseButton(GLFWwindow* w, int button, int action, int) {
        App* a = app(w);
        glfwGetCursorPos(w, &a->lastX, &a->lastY);

        if (button == GLFW_MOUSE_BUTTON_RIGHT) {
            a->panning = action == GLFW_PRESS;
            return;
        }

        if (button == GLFW_MOUSE_BUTTON_LEFT) {

            Vec2 panelPos = ampCursor(w, a->lastX, a->lastY);
            //Proveravamo da li je amplifier ako jeste obradimo ga
            if (action == GLFW_PRESS && a->amp
                && a->amp->mouseDown(panelPos.x, panelPos.y)) {
                a->picking = false;
                a->dirty = true;
                return;
            }
            if (action == GLFW_RELEASE && a->amp && a->amp->mouseUp()) {
                a->picking = false;
                a->dirty = true;
                return;
            }

            if (action == GLFW_PRESS) {

                Vec2 controlPos = cursorToGuitar(w, a->lastX, a->lastY);
                //Proveravamo da li je selektovan potenciometar
                //Ako jeste racunamo indeks i racunamo ugao
                int knob = hitKnob(controlPos);
                if (knob >= 0) {
                    a->draggingKnob = knob;
                    constexpr float xy[4][2] = { {3.17f,-3.08f},{5.68f,-3.29f},{4.29f,-4.86f},{6.69f,-5.06f} };
                    a->previousKnobAngle = std::atan2(controlPos.y - xy[knob][1], controlPos.x - xy[knob][0]);
                    a->picking = false;
                    return;
                }

                //Proveravamo da li je pogodjen prekidac (selektor)
                if (hitSwitch(controlPos)) {
                    a->draggingSwitch = true;
                    a->switchStartCursorY = controlPos.y;
                    a->switchStartDrag = a->switchDrag;
                    syncControls(w);
                    a->picking = false;
                    return;
                }
            }
            //Zavrsavamo sa okretanjem
            else if (a->draggingKnob >= 0) {
                a->draggingKnob = -1;
                a->dirty = true;
                return;
            }
            else if (a->draggingSwitch) {
                //Kada otpustimo stavice ga u jednu od 3 pozicije
                a->pickupPosition = a->switchDrag > 0.185f ? 0 : (a->switchDrag < -0.185f ? 2 : 1);
                a->switchDrag = a->pickupPosition == 0 ? 0.37f : (a->pickupPosition == 2 ? -0.37f : 0.f);
                a->draggingSwitch = false;
                syncControls(w);
                return;
            }

            //Na kraju sviranje
            a->picking = action == GLFW_PRESS;
            a->lastPicked = -1;
            if (a->picking) {
                Vec2 p = cursorToGuitar(w, a->lastX, a->lastY);
                if (a->solo)soloPick(w, p, true);
                else { int i = findString(p);pluck(w, i);a->lastPicked = i; }
            }
            else if (action == GLFW_RELEASE && a->solo) {
                a->soloString = -1;
                a->soloFret = 0;
                refreshFingering(w);
            }
        }
    }


    void onCursor(GLFWwindow* w, double x, double y) {
        App* a = app(w);
        Vec2 panelPos = ampCursor(w, x, y); //Skaliramo na koordinate amp

        //Ako je preko pojacala i ako je izvresn pomeraj setujemo nove vrednosti i zavrsavamo
        if (a->amp && a->amp->mouseMove(panelPos.x, panelPos.y)) {
            a->audio->setAmpControls(a->amp->values);
            a->dirty = true;
            a->lastX = x;
            a->lastY = y;
            return;
        }

        Vec2 current = cursorToGuitar(w, x, y);
        int hovered = hitKnob(current);
        bool overSwitch = hitSwitch(current);
        if (hovered != a->hoverKnob || overSwitch != a->hoverSwitch) {
            a->hoverKnob = hovered;
            a->hoverSwitch = overSwitch;
            a->dirty = true;
        }

        if (a->draggingKnob >= 0) {
            //Centri svih potenciometara
            constexpr float xy[4][2] = {
                {3.17f,-3.08f},{5.68f,-3.29f},
                {4.29f,-4.86f},{6.69f,-5.06f}
            };


            int k = a->draggingKnob;

            //Racunamo ugao od centra do kursora i x-ose
            double angle = std::atan2(current.y - xy[k][1], current.x - xy[k][0]);
            //Racunamo razliku da bismo to iskoristili za promenu
            double delta = angle - a->previousKnobAngle;
            constexpr double pi = 3.14159265358979323846;

            //Normalizacija
            while (delta > pi)
                delta -= 2 * pi;

            while (delta < -pi)
                delta += 2 * pi;

            //Menjamo vrednost
            if (std::hypot(current.x - xy[k][0], current.y - xy[k][1]) > 0.12) {
                a->knobs[k] = std::clamp(a->knobs[k] + (float)(delta / (1.5 * pi)), 0.f, 1.f);
                syncControls(w);
            }
            //Pamtimo zbog sledeceg pomeranja
            a->previousKnobAngle = angle;
        }


        //Racunamo novi vizuelni polozaj prekidaca
        if (a->draggingSwitch) {
            a->switchDrag = std::clamp(a->switchStartDrag + current.y - a->switchStartCursorY, -0.37f, 0.37f);
            syncControls(w);
        }

        //Pomeramo celu gitaru
        if (a->panning) {
            int ww, wh;glfwGetWindowSize(w, &ww, &wh);
            if (wh > 0) {
                a->view.pan.x += (float)((x - a->lastX) * 2.0 / wh);
                a->view.pan.y -= (float)((y - a->lastY) * 2.0 / wh);
                a->dirty = true;
            }
        }

        if (a->picking) {

            //Uzimamo prethodnu i trenutnu poziciju kursora
            Vec2 oldP = cursorToGuitar(w, a->lastX, a->lastY);
            Vec2 newP = cursorToGuitar(w, x, y);

            //Racunamo koliko tacaka cemo proveriti izmedju stare i nove pozicije kursora
            const int samples = std::max(1, (int)(std::fabs(newP.y - oldP.y) / 0.045f));

            for (int k = 1;k <= samples;++k) {

                //Skaliramo izmedju 0 i 1
                float t = (float)k / samples;
                Vec2 p = {
                    oldP.x + (newP.x - oldP.x) * t,
                    oldP.y + (newP.y - oldP.y) * t
                };

                int i = findString(p);

                //Azuriramo solo rezim
                if (a->solo) {

                    if (i < 0)
                        a->lastPicked = -1;
                    else {
                        int f = fretAt(p.x);
                        if (f < 0 && p.x < GuitarLayout::fretboardEndX())
                            f = 0;
                        if (f >= 0 && (i != a->soloString || f != a->soloFret || a->lastPicked < 0))
                            soloPick(w, p, true);
                    }
                }
                //Azuriramo rezim akorda
                else {
                    if (i >= 0 && i != a->lastPicked) {
                        pluck(w, i);
                        a->lastPicked = i;
                    }
                    if (i < 0)
                        a->lastPicked = -1;
                }
            }
        }
        a->lastX = x;
        a->lastY = y;
    }



    void onKey(GLFWwindow* w, int key, int, int action, int) {
        App* a = app(w);View& v = a->view;

        //Menajmo modove pritiskom na tab
        if (key == GLFW_KEY_TAB && action == GLFW_PRESS) {
            a->solo = !a->solo;
            a->picking = false;
            a->lastPicked = -1;
            refreshFingering(w);
            return;
        }

        //Dobijemo slot i onda counterom odredjujemo koji ce se akord svirati.
        if (!a->solo) {
            int slot = chordSlot(key);
            if (slot >= 0) {
                if (action == GLFW_PRESS)a->pressedOrder[slot] = ++a->keyCounter;
                if (action == GLFW_RELEASE)a->pressedOrder[slot] = 0;
                refreshChord(w);
                return;
            }
            if (key == GLFW_KEY_LEFT_SHIFT || key == GLFW_KEY_RIGHT_SHIFT) {
                if (action == GLFW_PRESS || action == GLFW_RELEASE)
                    refreshChord(w);
                return;
            }
        }


        if (action != GLFW_PRESS && action != GLFW_REPEAT)
            return;

        //Sviramo akorde ili solo. pluck nece odsvirati ako je zica -1 zato ovo uvek radi :)
        if (action == GLFW_PRESS && key == GLFW_KEY_SPACE) {
            if (a->solo) {
                if (a->soloString >= 0)
                    pluck(w, a->soloString, a->soloFret);
            }
            else
                for (int i = 0;i < 6;++i)
                    pluck(w, i);
            return;
        }

        switch (key) {
        case GLFW_KEY_ESCAPE:
            glfwSetWindowShouldClose(w, GLFW_TRUE);
            break;
        case GLFW_KEY_M:
            if (action == GLFW_PRESS)
                v.mirror = -v.mirror;
            break;
        case GLFW_KEY_W:
            if (action == GLFW_PRESS)
                v.wireframe = !v.wireframe;
            break;
        case GLFW_KEY_Q:
            v.angleDeg = std::max(-10.0f, v.angleDeg - 1.0f);
            break;
        case GLFW_KEY_T:
            v.angleDeg = std::min(10.0f, v.angleDeg + 1.0f);
            break;
        case GLFW_KEY_R:
            v.zoom = 1;
            v.pan = { 0,0 };
            v.angleDeg = 0;
            break;
        default:return;
        }
        a->dirty = true;
    }


    void onResize(GLFWwindow* w, int, int)
    {
        app(w)->dirty = true;
    }

    void onRefresh(GLFWwindow* w)
    {
        app(w)->dirty = true;
    }


}
int main() {

    if (!glfwInit()) {
        std::cerr << "GLFW initialization failed\n";
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
    glfwWindowHint(GLFW_SAMPLES, 4);

    GLFWwindow* window = glfwCreateWindow(1400, 800, "Electric Guitar 2D", nullptr, nullptr);

    if (!window) {
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    //Sinhronizacija zamena bafera kada se radi osvezenje
    glfwSwapInterval(1);

    //Prikazi i one koje drajver prikazuje
    glewExperimental = GL_TRUE;

    if (glewInit() != GLEW_OK) {
        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }

    //Za glatke ivice
    glEnable(GL_MULTISAMPLE);


    //Ucitavam renderer i cuvam sve podatke potrebne za iscrtavanje
    Renderer renderer;
    if (!renderer.init("Shaders/guitar.vert", "Shaders/guitar.frag")) {
        std::cerr << "Shader files not found. Set working directory to project folder.\n";
        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }

    //Ucitavam teksture i pravim sve sto se crta na gitari
    //Ako neka slika iz Textures foldera fali, nema smisla nastavljati
    Guitar guitar;
    if (!guitar.build(renderer)) {
        std::cerr << "Texture files not found. Set working directory to project folder.\n";
        renderer.destroy();
        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }

    GuitarAudio audio;
    if (!audio.start())
        std::cerr << "Audio initialization failed (Windows audio device unavailable).\n";

    AmpPanel amp;
    if (!amp.init())
        std::cerr << "AMP panel initialization failed.\n";

    App state;
    state.guitar = &guitar;
    state.audio = &audio;
    state.renderer = &renderer;
    state.amp = &amp;

    //Postavljamo pocetne vrednosti
    guitar.setChordFrets(renderer, OpenFrets);
    guitar.setControls(renderer, state.knobs, state.pickupPosition, state.switchDrag);

    audio.setControls(state.knobs, state.pickupPosition);
    audio.setAmpControls(amp.values);

    //Cuvam pointer na state da bi mogao da se koristi
    glfwSetWindowUserPointer(window, &state);

    //Setujemo callback funkcije
    glfwSetScrollCallback(window, onScroll);
    glfwSetMouseButtonCallback(window, onMouseButton);
    glfwSetCursorPosCallback(window, onCursor);
    glfwSetKeyCallback(window, onKey);
    glfwSetFramebufferSizeCallback(window, onResize);
    glfwSetWindowRefreshCallback(window, onRefresh);
    std::cout << "Kontrole: kruzno prevlacenje misem = Volume/Tone; prevuci prekidac gore/sredina/dole = Neck/Both/Bridge\n";
    std::cout << "TAB: chord/solo | Drzi A B/H C D E F G za dur; Shift+slovo za mol | Solo: klik na zicu izmedju pragova | SPACE: sviraj\n";

    while (!glfwWindowShouldClose(window)) {

        //Obradjuje dogadjaje koje je os prijavio glfwu
        glfwPollEvents();


        //Posebno odrzavamo stanje kursora zbog tipa sviranja
        double mouseX = 0.0, mouseY = 0.0;
        glfwGetCursorPos(window, &mouseX, &mouseY);
        if (mouseX != state.lastX || mouseY != state.lastY)
            onCursor(window, mouseX, mouseY);

        //Mora se renderovati i tokom vibracije
        const double t = glfwGetTime();
        bool vibrating = guitar.vibrating(t);


        //state.wasVibrating pamti stanje poslednje iteracije da bi obezbedio vracanje u normalu
        if (state.dirty || vibrating || state.wasVibrating) {
            int width, height;
            glfwGetFramebufferSize(window, &width, &height);
            if (width > 0 && height > 0) {
                guitar.update(renderer, renderer.inchesPerPixel(state.view, width, height), t);
                renderer.render(state.view, width, height);
                amp.render(width, height);
                //Imam 2 buffera jedan za prikaz a drugi za pripremu
                glfwSwapBuffers(window);
                updateTitle(window);
            }
            state.dirty = false;
        }
        state.wasVibrating = vibrating;

        if (!vibrating && !state.picking && !state.panning && state.draggingKnob < 0 && !state.draggingSwitch)
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    amp.destroy();
    renderer.destroy();
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
