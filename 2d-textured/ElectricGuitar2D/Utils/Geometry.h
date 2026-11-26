#pragma once
#include <vector>

// Osnovni 2D tipovi i pomocne funkcije za pravljenje mreza.

struct Vec2 {
    float x, y;
};

// Mreza trouglova: za svako teme 4 broja -> x, y, u, v (u,v su koordinate teksture).
using Mesh = std::vector<float>;

namespace Geo {
    // Pravougaonik od (x0,y0) do (x1,y1); tekstura ide od (0,0) dole levo do (1,1) gore desno.
    Mesh rect(float x0, float y0, float x1, float y1);

    // Traka od a do b sirine 2*halfWidth (zica, pokazivac potenciometra, senka zice).
    // u ide od u0 do u1 duz trake, v od 0 do 1 preko trake.
    Mesh strip(Vec2 a, Vec2 b, float halfWidth, float u0 = 0.0f, float u1 = 0.0f);

    // Pun krug (oznaka pritisnutog praga).
    Mesh disk(float cx, float cy, float radius, int segments = 32);

    // Dodaje mrezu src na kraj mreze dst.
    void append(Mesh& dst, const Mesh& src);
}
