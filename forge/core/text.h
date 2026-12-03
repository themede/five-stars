// text.h - two letterings of our own.
//
// Pixel lettering (pixText): 5x7 cells, hard edged, for tiny printed tags and
// stencils where a few texels per stroke is all there is.
// Stroke lettering (textD / textC): polylines on a 4x6 grid with smoothed curves,
// returned as a DISTANCE to the strokes, so one function gives engraving depth,
// antialiased paint, outlines and serifs at any size. From the city props tool
// of 1 December, made thread safe for the parallel bake.
#pragma once
#include "base.h"

// ----------------------------------------------------------- pixel font ---
inline bool glyph(char ch, int x, int y) {
    static const struct { char c; const char* g; } F[] = {
        {'0',"01110100011001110101110011000101110"},{'1',"00100011000010000100001000010001110"},{'2',"01110100010000100110010001000011111"},
        {'3',"11111000100010000010000011000101110"},{'4',"00010001100101010010111110001000010"},{'5',"11111100001111000001000011000101110"},
        {'6',"00110010001000011110100011000101110"},{'7',"11111000010001000100010000100001000"},{'8',"01110100011000101110100011000101110"},
        {'9',"01110100011000101111000010001001100"},{'A',"01110100011000111111100011000110001"},{'B',"11110100011000111110100011000111110"},
        {'D',"11110100011000110001100011000111110"},{'E',"11111100001000011110100001000011111"},{'F',"11111100001000011110100001000010000"},
        {'G',"01110100011000010111100011000101110"},{'L',"10000100001000010000100001000011111"},{'I',"01110001000010000100001000010001110"},{'K',"10001100101010011000101001001010001"},{'M',"10001110111010110101100011000110001"},
        {'N',"10001100011100110101100111000110001"},{'O',"01110100011000110001100011000101110"},{'P',"11110100011000111110100001000010000"},
        {'R',"11110100011000111110101001001010001"},{'S',"01111100001000001110000010000111110"},{'T',"11111001000010000100001000010000100"},
        {'V',"10001100011000110001100010101000100"},{'X',"10001100010101000100010101000110001"},{'-',"00000000000000011111000000000000000"},{'.',"00000000000000000000000000110001100"},
        {'C',"01110100011000010000100001000101110"},{'H',"10001100011000111111100011000110001"},{'J',"00111000100001000010000101001001100"},
        {'Q',"01110100011000110001101011001001101"},{'U',"10001100011000110001100011000101110"},{'W',"10001100011000110101101011101110001"},
        {'Y',"10001100010101000100001000010000100"},{'Z',"11111000010001000100010001000011111"},{'/',"00001000010001000100010001000010000"} };
    if (x < 0 || x > 4 || y < 0 || y > 6) return false;
    for (auto& f : F) if (f.c == ch) return f.g[y*5+x] == '1';
    return false;
}
// 1 inside a lit cell, else 0. x right, y up, origin at the left baseline, size = cap height.
inline float pixText(const char* t, float x, float y, float size) {
    float px = size/7; int gx = (int)std::floor(x/px), gy = 6-(int)std::floor(y/px); if (gy < 0 || gy > 6 || gx < 0) return 0;
    int i = gx/6; if (i >= (int)strlen(t)) return 0; return glyph(t[i], gx%6, gy) ? 1.f : 0.f;
}
inline float pixTextW(const char* t, float size) { return (float)strlen(t)*6*size/7 - size/7; }

// ---------------------------------------------------------- stroke font ---
// Distance in metres to the strokes of one line; x right, y up, origin at the
// left baseline, `size` the cap height. `serif` puts ticks on the free ends.
float textD(const char* t, float x, float y, float size, bool serif = false);
float textWidth(const char* t, float size);
// Coverage 0..1 of a line centred on (0,0); weight = stroke half width / size.
float textC(const char* t, float x, float y, float size, float weight = .10f, float aa = .0012f, bool serif = false);
