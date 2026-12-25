// CityScreensType.cpp - the skeletons of the letters, and setting them in a line.
#include "CityScreensType.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <unordered_map>

namespace pm {
namespace signtype {
namespace {

// Ten units from the baseline to the top of a capital, seven to the top of an x.
//   m x y   lift the pen and set it down      l x y   a straight line to
//   a cx cy rx ry from to   part of an ellipse, degrees; joined to where the pen is
//   /       lift the pen: the arc after it starts by itself
struct Shape { uint32_t code; float wide; const char* path; };
const Shape kLatin[] = {
    { 'A', 7.0f, "m 0 0 l 3.5 10 l 7 0 m 1.2 3.4 l 5.8 3.4" },
    { 'B', 6.0f, "m 0 0 l 0 10 l 3.2 10 a 3.2 7.7 2.4 2.3 90 -90 l 0 5.4 m 3.2 5.4 a 3.2 2.7 2.8 2.7 90 -90 l 0 0" },
    { 'C', 7.0f, "/ a 4 5 4 5 48 312" },
    { 'D', 7.0f, "m 0 0 l 0 10 l 2.4 10 a 2.4 5 4.6 5 90 -90 l 0 0" },
    { 'E', 5.2f, "m 5.2 10 l 0 10 l 0 0 l 5.2 0 m 0 5 l 4.5 5" },
    { 'F', 5.0f, "m 5 10 l 0 10 l 0 0 m 0 5 l 4.4 5" },
    { 'G', 7.8f, "/ a 4 5 4 5 48 340 l 7.8 4.7 l 4.7 4.7" },
    { 'H', 6.6f, "m 0 0 l 0 10 m 6.6 0 l 6.6 10 m 0 5 l 6.6 5" },
    { 'I', 0.0f, "m 0 0 l 0 10" },
    { 'J', 4.4f, "m 4.4 10 l 4.4 2.5 a 2.2 2.5 2.2 2.5 0 -165" },
    { 'K', 6.3f, "m 0 0 l 0 10 m 6 10 l 0 3.8 m 2.2 6.1 l 6.3 0" },
    { 'L', 5.0f, "m 0 10 l 0 0 l 5 0" },
    { 'M', 8.2f, "m 0 0 l 0 10 l 4.1 2.6 l 8.2 10 l 8.2 0" },
    { 'N', 6.8f, "m 0 0 l 0 10 l 6.8 0 l 6.8 10" },
    { 'O', 8.0f, "/ a 4 5 4 5 0 360" },
    { 'P', 6.0f, "m 0 0 l 0 10 l 3.2 10 a 3.2 7.2 2.8 2.8 90 -90 l 0 4.4" },
    { 'Q', 8.0f, "/ a 4 5 4 5 0 360 m 5 2.6 l 8 -0.8" },
    { 'R', 6.3f, "m 0 0 l 0 10 l 3.2 10 a 3.2 7.3 2.8 2.7 90 -90 l 0 4.6 m 3 4.6 l 6.3 0" },
    { 'S', 6.0f, "/ a 3 7.6 2.7 2.4 38 270 a 3 2.6 3 2.6 90 -145" },
    { 'T', 6.4f, "m 0 10 l 6.4 10 m 3.2 10 l 3.2 0" },
    { 'U', 6.8f, "m 0 10 l 0 3.5 a 3.4 3.5 3.4 3.5 180 360 l 6.8 10" },
    { 'V', 7.0f, "m 0 10 l 3.5 0 l 7 10" },
    { 'W', 10.0f, "m 0 10 l 2.5 0 l 5 8.6 l 7.5 0 l 10 10" },
    { 'X', 6.6f, "m 0 0 l 6.4 10 m 0.2 10 l 6.6 0" },
    { 'Y', 6.8f, "m 0 10 l 3.4 4.6 l 6.8 10 m 3.4 4.6 l 3.4 0" },
    { 'Z', 6.2f, "m 0 10 l 6.2 10 l 0 0 l 6.2 0" },
    { 'a', 5.6f, "/ a 2.8 3.5 2.8 3.5 0 360 m 5.6 7 l 5.6 0" },
    { 'b', 5.6f, "m 0 10 l 0 0 / a 2.8 3.5 2.8 3.5 0 360" },
    { 'c', 5.0f, "/ a 2.9 3.5 2.9 3.5 48 312" },
    { 'd', 5.6f, "/ a 2.8 3.5 2.8 3.5 0 360 m 5.6 10 l 5.6 0" },
    { 'e', 5.8f, "m 0 3.6 l 5.8 3.6 a 2.9 3.5 2.9 3.5 0 312" },
    { 'f', 3.6f, "m 3.8 9.7 a 3.2 8 2 2 80 180 l 1.2 0 m 0 7 l 3.4 7" },
    { 'g', 5.6f, "/ a 2.8 3.5 2.8 3.5 0 360 m 5.6 7 l 5.6 -0.6 a 2.8 -0.6 2.8 2.4 0 -150" },
    { 'h', 5.2f, "m 0 0 l 0 10 m 0 4.2 a 2.6 4.2 2.6 2.8 180 0 l 5.2 0" },
    { 'i', 0.0f, "m 0 0 l 0 7 m 0 9.6" },
    { 'j', 1.4f, "m 1.4 7 l 1.4 -1 a -0.6 -1 2 2 0 -70 m 1.4 9.6" },
    { 'k', 5.0f, "m 0 0 l 0 10 m 4.7 7 l 0 2.6 m 1.8 4.3 l 5 0" },
    { 'l', 0.0f, "m 0 0 l 0 10" },
    { 'm', 8.6f, "m 0 0 l 0 7 m 0 4.6 a 2.15 4.6 2.15 2.4 180 0 l 4.3 0 m 4.3 4.6 a 6.45 4.6 2.15 2.4 180 0 l 8.6 0" },
    { 'n', 5.2f, "m 0 0 l 0 7 m 0 4.2 a 2.6 4.2 2.6 2.8 180 0 l 5.2 0" },
    { 'o', 5.8f, "/ a 2.9 3.5 2.9 3.5 0 360" },
    { 'p', 5.6f, "m 0 7 l 0 -3 / a 2.8 3.5 2.8 3.5 0 360" },
    { 'q', 5.6f, "m 5.6 7 l 5.6 -3 / a 2.8 3.5 2.8 3.5 0 360" },
    { 'r', 3.3f, "m 0 0 l 0 7 m 0 4 a 2.7 4 2.7 3 180 72" },
    { 's', 4.6f, "/ a 2.3 5.3 2 1.7 35 270 a 2.3 1.8 2.3 1.8 90 -145" },
    { 't', 3.6f, "m 1.4 9.4 l 1.4 1.9 a 3.3 1.9 1.9 1.9 180 285 m 0 7 l 3.4 7" },
    { 'u', 5.2f, "m 0 7 l 0 2.8 a 2.6 2.8 2.6 2.8 180 360 m 5.2 7 l 5.2 0" },
    { 'v', 5.4f, "m 0 7 l 2.7 0 l 5.4 7" },
    { 'w', 8.0f, "m 0 7 l 2 0 l 4 6.2 l 6 0 l 8 7" },
    { 'x', 5.0f, "m 0 0 l 4.9 7 m 0.1 7 l 5 0" },
    { 'y', 5.4f, "m 0 7 l 2.7 0.2 m 5.4 7 l 2.5 -0.4 l 1.4 -2.6 l 0.2 -3" },
    { 'z', 4.6f, "m 0 7 l 4.6 7 l 0 0 l 4.6 0" },
    { '0', 6.0f, "/ a 3 5 3 5 0 360" },
    { '1', 2.6f, "m 0 8 l 2.6 10 l 2.6 0" },
    { '2', 5.8f, "/ a 2.9 7.2 2.8 2.8 165 -32 l 0 0 l 5.8 0" },
    { '3', 5.6f, "/ a 2.6 7.6 2.5 2.4 145 -90 a 2.6 2.6 3 2.6 90 -145" },
    { '4', 6.2f, "m 4.6 0 l 4.6 10 l 0 3 l 6.2 3" },
    { '5', 5.8f, "m 5.2 10 l 0.9 10 l 0.5 5.4 a 2.7 3.2 3.1 3.2 134 -145" },
    { '6', 6.0f, "/ a 3 3.2 3 3.2 0 360 m 0.2 4.4 l 4.2 10" },
    { '7', 5.6f, "m 0 10 l 5.6 10 l 1.8 0" },
    { '8', 6.0f, "/ a 3 7.7 2.5 2.3 0 360 / a 3 2.7 3 2.7 0 360" },
    { '9', 6.0f, "/ a 3 6.8 3 3.2 0 360 m 5.8 5.6 l 1.8 0" },
    { '.', 0.0f, "m 0 0.1" }, { ',', 0.6f, "m 0.6 0.3 l 0 -1.7" }, { ':', 0.0f, "m 0 0.4 m 0 6" }, { ';', 0.6f, "m 0.6 0.3 l 0 -1.7 m 0.6 6" },
    { '!', 0.0f, "m 0 10 l 0 3.2 m 0 0.1" }, { '?', 5.0f, "/ a 2.5 7.5 2.5 2.5 160 -40 l 2.5 4.6 l 2.5 3.2 m 2.5 0.1" },
    { '\'', 0.0f, "m 0 10 l 0 7.4" }, { '"', 1.8f, "m 0 10 l 0 7.4 m 1.8 10 l 1.8 7.4" }, { '-', 3.0f, "m 0 4.2 l 3 4.2" },
        { '/', 4.4f, "m 0 -0.6 l 4.4 10.6" },
    { '(', 1.6f, "/ a 4 4.6 4 6 115 245" }, { ')', 1.6f, "/ a -2.4 4.6 4 6 -65 65" }, { '+', 5.0f, "m 2.5 1.6 l 2.5 6.6 m 0 4.1 l 5 4.1" },
        { '=', 4.6f, "m 0 5.4 l 4.6 5.4 m 0 2.8 l 4.6 2.8" },
    { '&', 7.0f, "m 7 0 l 1.8 6.6 a 2.9 8 1.7 2 215 -45 l 0.9 4.1 a 2.4 2.4 2.4 2.4 130 312 l 6.6 4.6" },
    { '%', 7.6f, "m 1.2 0 l 6.4 10 / a 1.6 8 1.6 2 0 360 / a 6 2 1.6 2 0 360" },
        { '$', 6.0f, "/ a 3 7.4 2.7 2.1 38 270 a 3 2.7 3 2.6 90 -145 m 3 11 l 3 -1" },
    { '#', 6.4f, "m 1.6 0 l 2.6 10 m 4 0 l 5 10 m 0.4 6.6 l 6.4 6.6 m 0 3.2 l 6 3.2" },
        { '*', 3.8f, "m 1.9 10 l 1.9 6 m 0.2 9 l 3.6 7 m 0.2 7 l 3.6 9" },
    { '<', 4.0f, "m 4 7 l 0 4.1 l 4 1.2" }, { '>', 4.0f, "m 0 7 l 4 4.1 l 0 1.2" },
    { 0xB7, 0.0f, "m 0 4.6" }, { 0xB0, 2.4f, "/ a 1.2 8.8 1.2 1.2 0 360" }, { 0xD7, 4.0f, "m 0 2.2 l 4 6.2 m 0 6.2 l 4 2.2" },
        { 0x2013, 5.0f, "m 0 4.2 l 5 4.2" },
    { 0xAB, 4.6f, "m 2 6.4 l 0 4 l 2 1.6 m 4.6 6.4 l 2.6 4 l 4.6 1.6" }, { 0xBB, 4.6f, "m 0 6.4 l 2 4 l 0 1.6 m 2.6 6.4 l 4.6 4 l 2.6 1.6" },
    { 0xA3, 5.4f, "/ a 3.4 7.8 2 2.2 20 180 l 1.4 0 m 0 0 l 5.4 0 m 0 4.6 l 4.2 4.6" }, { 0xA1, 0.0f, "m 0 7 m 0 4 l 0 -3" },
        { 0xBF, 5.0f, "/ a 2.5 -0.4 2.5 2.6 20 -220 l 2.5 2.6 l 2.5 3.8 m 2.5 7" },
    { 0x2192, 7.0f, "m 0 4.6 l 7 4.6 m 4 7.6 l 7 4.6 l 4 1.6" },
        { 0x2116, 10.6f, "m 0 0 l 0 10 l 5.6 0 l 5.6 10 / a 8.8 6.6 1.8 2 0 360 m 7.2 2.6 l 10.4 2.6" },
    { 0xDF, 5.0f, "m 0 0 l 0 7.6 a 2.2 7.6 2.2 2.4 180 -80 a 2.4 2.7 2.6 2.7 88 -120" },
        { 0xE6, 9.6f, "/ a 2.7 3.5 2.7 3.5 0 360 m 5.4 0 l 5.4 7 m 4.6 3.6 l 9.6 3.6 a 7.4 3.5 2.2 3.5 0 312" },
    { 0xC6, 9.4f, "m 0 0 l 4.6 10 l 9.4 10 m 4.6 10 l 4.6 0 l 9.4 0 m 4.6 5 l 8.8 5 m 1.4 3.2 l 4.6 3.2" }, { 0x131, 0.0f, "m 0 0 l 0 7" },
};
// Cyrillic and Greek that Latin has no letter for.
const Shape kEast[] = {
    { 0x411, 6.0f, "m 5.4 10 l 0 10 l 0 0 l 3.2 0 a 3.2 2.8 2.8 2.8 -90 90 l 0 5.6" }, { 0x413, 5.0f, "m 5 10 l 0 10 l 0 0" },
    { 0x414, 7.4f, "m 0 -2 l 0 0 l 7.4 0 l 7.4 -2 m 0.9 0 l 2.6 10 l 6.2 10 l 6.2 0" },
        { 0x416, 8.8f, "m 4.4 10 l 4.4 0 m 0.3 10 l 4.4 5 l 0 0 m 8.5 10 l 4.4 5 l 8.8 0" },
    { 0x417, 5.6f, "/ a 2.6 7.6 2.5 2.4 145 -90 a 2.6 2.6 3 2.6 90 -145" }, { 0x418, 6.8f, "m 0 10 l 0 0 l 6.8 10 l 6.8 0" },
        { 0x41B, 6.4f, "m 0 0 l 0.9 0.4 l 2.4 10 l 6.4 10 l 6.4 0" },
    { 0x41F, 6.4f, "m 0 0 l 0 10 l 6.4 10 l 6.4 0" }, { 0x423, 6.4f, "m 0 10 l 3.4 3.4 m 6.4 10 l 2.6 1.4 l 1.6 0.2 l 0.4 0" },
        { 0x424, 8.4f, "m 4.2 10.4 l 4.2 -0.4 / a 4.2 5.2 4.2 3.1 0 360" },
    { 0x426, 7.0f, "m 0 10 l 0 0 l 7 0 l 7 -2 m 6 10 l 6 0" }, { 0x427, 6.0f, "m 0 10 l 0 6.6 a 2.5 6.6 2.5 2.4 180 270 l 6 4.2 m 6 10 l 6 0" },
        { 0x428, 8.4f, "m 0 10 l 0 0 l 8.4 0 l 8.4 10 m 4.2 10 l 4.2 0" },
    { 0x429, 9.4f, "m 0 10 l 0 0 l 9.4 0 l 9.4 -2 m 8.4 10 l 8.4 0 m 4.2 10 l 4.2 0" },
        { 0x42A, 7.4f, "m 0 10 l 1.8 10 l 1.8 0 l 4.6 0 a 4.6 2.8 2.8 2.8 -90 90 l 1.8 5.6" },
    { 0x42B, 7.8f, "m 0 10 l 0 0 l 2.6 0 a 2.6 2.8 2.6 2.8 -90 90 l 0 5.6 m 7.8 10 l 7.8 0" },
        { 0x42C, 5.6f, "m 0 10 l 0 0 l 2.8 0 a 2.8 2.8 2.8 2.8 -90 90 l 0 5.6" },
    { 0x42D, 7.0f, "/ a 3 5 4 5 132 -132 m 2.6 5 l 7 5" }, { 0x42E, 9.2f, "m 0 10 l 0 0 m 0 5 l 2.2 5 / a 5.7 5 3.5 5 0 360" },
        { 0x42F, 6.2f, "m 6.2 0 l 6.2 10 l 3 10 a 3 7.3 2.8 2.7 90 270 l 6.2 4.6 m 3.2 4.6 l 0 0" },
    { 0x404, 7.0f, "/ a 4 5 4 5 48 312 m 0 5 l 4.4 5" },
        { 0x431, 5.8f, "m 5.2 9.9 l 2.8 9.2 a 3.4 5 3.4 4.4 115 180 l 0 3.5 / a 2.9 3.4 2.9 3.4 0 360" },
    { 0x394, 7.4f, "m 0 0 l 3.7 10 l 7.4 0 l 0 0" }, { 0x398, 8.0f, "/ a 4 5 4 5 0 360 m 2.2 5 l 5.8 5" }, { 0x39B, 7.0f, "m 0 0 l 3.5 10 l 7 0" },
    { 0x39E, 6.0f, "m 0 10 l 6 10 m 0.8 5 l 5.2 5 m 0 0 l 6 0" }, { 0x3A3, 5.8f, "m 5.8 10 l 0 10 l 3.4 5 l 0 0 l 5.8 0" },
        { 0x3A8, 7.6f, "m 0 10 l 0 6.6 a 3.8 6.6 3.8 3.4 180 360 l 7.6 10 m 3.8 10 l 3.8 0" },
    { 0x3A9, 7.6f, "m 0 0 l 2.6 0 l 2.6 1.6 a 3.8 6 3.8 4 248 -68 l 5 0 l 7.6 0" },
};
// Letters that look like one there is already. A lower-case Cyrillic letter is mostly a small capital.
struct Twin { uint32_t code, as; };
const Twin kTwins[] = {
    { 0x410, 'A' }, { 0x412, 'B' }, { 0x415, 'E' }, { 0x41A, 'K' }, { 0x41C, 'M' }, { 0x41D, 'H' }, { 0x41E, 'O' }, { 0x420, 'P' }, { 0x421, 'C' },
        { 0x422, 'T' }, { 0x425, 'X' }, { 0x406, 'I' },
    { 0x430, 'a' }, { 0x435, 'e' }, { 0x43E, 'o' }, { 0x440, 'p' }, { 0x441, 'c' }, { 0x443, 'y' }, { 0x445, 'x' }, { 0x456, 'i' },
    { 0x391, 'A' }, { 0x392, 'B' }, { 0x393, 0x413 }, { 0x395, 'E' }, { 0x396, 'Z' }, { 0x397, 'H' }, { 0x399, 'I' }, { 0x39A, 'K' }, { 0x39C, 'M' },
        { 0x39D, 'N' }, { 0x39F, 'O' },
    { 0x3A0, 0x41F }, { 0x3A1, 'P' }, { 0x3A4, 'T' }, { 0x3A5, 'Y' }, { 0x3A6, 0x424 }, { 0x3A7, 'X' }, { 0x2019, '\'' }, { 0x2014, 0x2013 } };

enum Mark : int { None = 0, Acute, Grave, Hat, Caron, Dots, Tilde, Ring, Macron, Breve, Dot, Double, Tail, Hook, Comma, Bar, Slash };
struct Marked { uint32_t code, base; Mark mark; };
const Marked kMarked[] = {
    { 0xC0, 'A', Grave }, { 0xC1, 'A', Acute }, { 0xC2, 'A', Hat }, { 0xC3, 'A', Tilde }, { 0xC4, 'A', Dots }, { 0xC5, 'A', Ring },
        { 0xC7, 'C', Tail }, { 0xC8, 'E', Grave }, { 0xC9, 'E', Acute },
    { 0xCA, 'E', Hat }, { 0xCB, 'E', Dots }, { 0xCD, 'I', Acute }, { 0xCE, 'I', Hat }, { 0xCF, 'I', Dots }, { 0xD1, 'N', Tilde },
        { 0xD2, 'O', Grave }, { 0xD3, 'O', Acute }, { 0xD4, 'O', Hat },
    { 0xD5, 'O', Tilde }, { 0xD6, 'O', Dots }, { 0xD8, 'O', Slash }, { 0xD9, 'U', Grave }, { 0xDA, 'U', Acute }, { 0xDB, 'U', Hat },
        { 0xDC, 'U', Dots }, { 0xDD, 'Y', Acute },
    { 0xE0, 'a', Grave }, { 0xE1, 'a', Acute }, { 0xE2, 'a', Hat }, { 0xE3, 'a', Tilde }, { 0xE4, 'a', Dots }, { 0xE5, 'a', Ring },
        { 0xE7, 'c', Tail }, { 0xE8, 'e', Grave }, { 0xE9, 'e', Acute },
    { 0xEA, 'e', Hat }, { 0xEB, 'e', Dots }, { 0xEC, 0x131, Grave }, { 0xED, 0x131, Acute }, { 0xEE, 0x131, Hat }, { 0xEF, 0x131, Dots },
        { 0xF1, 'n', Tilde }, { 0xF2, 'o', Grave }, { 0xF3, 'o', Acute },
    { 0xF4, 'o', Hat }, { 0xF5, 'o', Tilde }, { 0xF6, 'o', Dots }, { 0xF8, 'o', Slash }, { 0xF9, 'u', Grave }, { 0xFA, 'u', Acute },
        { 0xFB, 'u', Hat }, { 0xFC, 'u', Dots }, { 0xFD, 'y', Acute },
    { 0x102, 'A', Breve }, { 0x103, 'a', Breve }, { 0x104, 'A', Hook }, { 0x105, 'a', Hook }, { 0x106, 'C', Acute }, { 0x107, 'c', Acute },
        { 0x10C, 'C', Caron }, { 0x10D, 'c', Caron }, { 0x10E, 'D', Caron },
    { 0x118, 'E', Hook }, { 0x119, 'e', Hook }, { 0x11A, 'E', Caron }, { 0x11B, 'e', Caron }, { 0x11E, 'G', Breve }, { 0x11F, 'g', Breve },
        { 0x130, 'I', Dot }, { 0x141, 'L', Bar }, { 0x142, 'l', Bar },
    { 0x143, 'N', Acute }, { 0x144, 'n', Acute }, { 0x147, 'N', Caron }, { 0x148, 'n', Caron }, { 0x150, 'O', Double }, { 0x151, 'o', Double },
        { 0x158, 'R', Caron }, { 0x159, 'r', Caron }, { 0x15A, 'S', Acute },
    { 0x15B, 's', Acute }, { 0x15E, 'S', Tail }, { 0x15F, 's', Tail }, { 0x160, 'S', Caron }, { 0x161, 's', Caron }, { 0x163, 't', Comma },
        { 0x218, 'S', Comma }, { 0x219, 's', Comma }, { 0x21A, 'T', Comma }, { 0x21B, 't', Comma },
    { 0x16E, 'U', Ring }, { 0x16F, 'u', Ring }, { 0x170, 'U', Double }, { 0x171, 'u', Double }, { 0x179, 'Z', Acute }, { 0x17A, 'z', Acute },
        { 0x17B, 'Z', Dot }, { 0x17C, 'z', Dot }, { 0x17D, 'Z', Caron }, { 0x17E, 'z', Caron },
    { 0x112, 'E', Macron }, { 0x113, 'e', Macron }, { 0x101, 'a', Macron }, { 0x14D, 'o', Macron }, { 0x401, 'E', Dots }, { 0x451, 'e', Dots },
        { 0x407, 'I', Dots }, { 0x457, 0x131, Dots }, { 0x419, 0x418, Breve }, { 0x490, 0x413, Dot } };
// Round the middle of the letter's top; the last five hang on its foot or cross it.
const char* const kMarks[] = { "", "m -0.5 0.4 l 0.9 2.2", "m 0.5 0.4 l -0.9 2.2", "m -1.5 0.4 l 0 1.9 l 1.5 0.4", "m -1.5 1.9 l 0 0.4 l 1.5 1.9",
    "m -1.5 1.3 m 1.5 1.3", "m -1.8 0.7 l -0.8 1.6 l 0.8 0.8 l 1.8 1.7",
    "/ a 0 1.3 1 1 0 360", "m -1.5 1.2 l 1.5 1.2", "/ a 0 2 1.5 1.5 200 340", "m 0 1.4", "m -1.1 0.4 l -0.1 2.2 m 0.7 0.4 l 1.7 2.2",
    "m 0 0 l 0.9 -1.2 l 0.3 -2.4 l -1 -2.4", "m 0 0 l -0.9 -1.5 l -0.2 -2.5 l 0.9 -2.4", "m 0.1 -1.3 l -0.5 -2.9", "m -1.5 3.8 l 1.7 6.2",
        "m -3.6 -0.8 l 3.6 0.8" };

const Shape kHan[] = {                         // nine wide
    { 0x5927, 9, "m 0 6.5 l 9 6.5 m 4.5 10 l 4.5 6.5 l 0.3 0 m 4.5 6.5 l 9 0" },
    { 0x4E2D, 9, "m 0.5 7.8 l 8.5 7.8 l 8.5 3.2 l 0.5 3.2 l 0.5 7.8 m 4.5 10 l 4.5 0" },
    { 0x5C71, 9, "m 4.5 9.5 l 4.5 1 m 0.5 6.5 l 0.5 1 l 8.5 1 l 8.5 6.5" },
    { 0x65E5, 9, "m 1.5 9.5 l 7.5 9.5 l 7.5 0.5 l 1.5 0.5 l 1.5 9.5 m 1.5 5 l 7.5 5" },
    { 0x6708, 9, "m 2 9.5 l 7.5 9.5 l 7.5 0.4 l 6.2 0.8 m 2 9.5 l 2 4 l 0.6 0 m 2 6.6 l 7.5 6.6 m 2 3.8 l 7.5 3.8" },
    { 0x5929, 9, "m 1 9 l 8 9 m 0 5.6 l 9 5.6 m 4.5 9 l 4.5 5.6 l 0.3 0 m 4.5 5.6 l 9 0" },
    { 0x5E73, 9, "m 0.8 9.2 l 8.2 9.2 m 2.2 8 l 3 5.8 m 6.8 8 l 6 5.8 m 0 4.4 l 9 4.4 m 4.5 9.2 l 4.5 0" },
    { 0x5B89, 9, "m 4.5 10 l 4.5 8.8 m 0.5 6.6 l 0.5 8.4 l 8.5 8.4 l 8.5 6.6 m 4 7 l 2 2.8 l 7.6 0 m 6.8 5 l 5.4 1.8 l 0.8 0 m 0 5 l 9 5" },
    { 0x91D1, 9, "m 4.5 10 l 0 6 m 4.5 10 l 9 6 m 2.6 6 l 6.4 6 m 1.5 3.8 l 7.5 3.8 m 4.5 6 l 4.5 0.2 m 2 2.8 l 3 1.2 m 7 2.8 l 6 1.2 m 0.3 0.2 l 8.7 0.2" },
    { 0x7389, 9, "m 1 9 l 8 9 m 1.3 5 l 7.7 5 m 0.3 0.4 l 8.7 0.4 m 4.5 9 l 4.5 0.4 m 6.2 3.2 l 7.4 1.8" },
    { 0x738B, 9, "m 1 9 l 8 9 m 1.3 5 l 7.7 5 m 0.3 0.4 l 8.7 0.4 m 4.5 9 l 4.5 0.4" },
    { 0x6728, 9, "m 0 6.8 l 9 6.8 m 4.5 10 l 4.5 0 m 4.5 6.8 l 0.3 1.6 m 4.5 6.8 l 8.7 1.6" },
    { 0x672C, 9, "m 0 6.8 l 9 6.8 m 4.5 10 l 4.5 0 m 4.5 6.8 l 0.3 1.6 m 4.5 6.8 l 8.7 1.6 m 2.8 2 l 6.2 2" },
    { 0x6797, 9, "m 0 6.8 l 4.2 6.8 m 2.2 10 l 2.2 0 m 2.2 6.8 l 0 2 m 2.2 6.2 l 4 4.2 m 4.8 6.8 l 9 6.8 m 6.8 10 l 6.8 0 m 6.8 6.8 l 4.4 1.6 m 6.8 6.8 l 9 1.6" },
    { 0x6C34, 9, "m 4.5 10 l 4.5 0.4 l 3.2 1.1 m 0.6 7 l 3.6 7 l 0.4 1.8 m 8 8 l 5.4 5.6 m 4.7 6.2 l 8.8 1.2" },
    { 0x706B, 9, "m 4.5 10 l 4.5 5.5 l 0.4 0 m 4.5 5.5 l 8.8 0 m 1.6 7.6 l 2.4 5.2 m 7.8 7.8 l 6.4 5.4" },
    { 0x5C0F, 9, "m 4.5 10 l 4.5 0.4 l 3.3 1 m 2.2 6.6 l 0.5 2.6 m 6.6 6.6 l 8.6 2.6" },
    { 0x4E0A, 9, "m 4 10 l 4 0.5 m 4 5.6 l 7.6 5.6 m 0 0.5 l 9 0.5" },
    { 0x751F, 9, "m 2.4 9.6 l 0.8 5.8 m 1.8 7.6 l 8 7.6 m 4.6 10 l 4.6 0.4 m 1.6 4.2 l 7.6 4.2 m 0 0.4 l 9 0.4" },
    { 0x725B, 9, "m 2.4 9.6 l 0.8 6 m 1.9 7.8 l 8 7.8 m 0 4.4 l 9 4.4 m 4.6 10 l 4.6 0" },
    { 0x8089, 9, "m 1 0 l 1 8 l 8 8 l 8 0.4 l 6.8 0.8 m 4.5 10 l 4.4 8 l 2.4 5 m 4.4 7 l 6.6 5 m 4.5 4.8 l 2.4 1.6 m 4.5 4 l 6.6 1.8" },
    { 0x7C73, 9, "m 0 5.4 l 9 5.4 m 4.5 10 l 4.5 0 m 1.8 8.8 l 3 6.6 m 7.2 8.8 l 6 6.6 m 4.5 5.4 l 0.4 0.8 m 4.5 5.4 l 8.6 0.8" },
    { 0x8336, 9, "m 0.4 8.8 l 8.6 8.8 m 2.8 10 l 2.8 7.8 m 6.2 10 l 6.2 7.8 m 0.2 4.4 l 4.5 7.6 l 8.8 4.4 m 1.4 3.6 l 7.6 3.6 m 4.5 5.4 l 4.5 0 m 3 2.6 l 1.2 0.6 m 6 2.6 l 7.8 0.6" },
    { 0x82B1, 9, "m 0.4 8.8 l 8.6 8.8 m 2.8 10 l 2.8 7.8 m 6.2 10 l 6.2 7.8 m 3 7.2 l 0.6 4 m 2 5.6 l 2 0 m 8 5.8 l 5 3.6 m 5 7 l 5 0.8 l 5.8 0.2 l 8.4 0.2 l 8.6 1.8" },
    { 0x5E97, 9, "m 4.8 10 l 4.8 8.8 m 9 8.8 l 1.2 8.8 l 1.2 4 l 0.2 0 m 5 7.8 l 5 4.2 m 5 6.2 l 8.2 6.2 m 2.8 4.2 l 8 4.2 l 8 0.4 l 2.8 0.4 l 2.8 4.2" },
    { 0x5305, 9, "m 2.8 10 l 0.4 6.4 m 2.2 8.6 l 8.4 8.6 l 8.2 3.6 l 7 4 m 2 6.6 l 6 6.6 l 6 4.2 l 2 4.2 m 2 6.6 l 2 0.8 l 2.8 0.2 l 8.6 0.2 l 8.8 1.8" },
    { 0x9152, 9, "m 0.4 9 l 1.6 8 m 0 6.2 l 1.2 5.4 m 0 0.6 l 1.6 3.6 m 2.6 9.4 l 9 9.4 m 3 7 l 8.6 7 l 8.6 0 l 3 0 l 3 7 m 4.8 9.4 l 4.8 7 l 4 4.4 m 6.8 9.4 l 6.8 5 l 7.6 4.6 m 3 2.4 l 8.6 2.4" },
    { 0x6771, 9, "m 0.4 8.8 l 8.6 8.8 m 1.6 7.2 l 7.4 7.2 l 7.4 3.6 l 1.6 3.6 l 1.6 7.2 m 1.6 5.4 l 7.4 5.4 m 4.5 10 l 4.5 0 m 4.5 3.6 l 0.4 0.4 m 4.5 3.6 l 8.6 0.4" },
    { 0x897F, 9, "m 0.2 9.4 l 8.8 9.4 m 1 6.8 l 8 6.8 l 8 0.4 l 1 0.4 l 1 6.8 m 3.4 9.4 l 3.4 5.6 l 2.4 3.4 m 5.6 9.4 l 5.6 4 l 7.4 3.8" },
    { 0x5317, 9, "m 3.2 9.8 l 3.2 0.4 m 0.4 6.6 l 3.2 6.6 m 0.2 1.6 l 3.2 3 m 5.6 9.8 l 5.6 0.8 l 6.4 0.2 l 8.6 0.2 l 8.8 2 m 8.4 7 l 5.6 5" },
    { 0x9580, 9, "m 0.6 0 l 0.6 9.6 l 3.8 9.6 l 3.8 6 l 0.6 6 m 0.6 7.8 l 3.8 7.8 m 7.2 0.8 l 8.4 0.4 l 8.4 9.6 l 5.2 9.6 l 5.2 6 l 8.4 6 m 5.2 7.8 l 8.4 7.8" },
    { 0x5149, 9, "m 4.5 10 l 4.5 5.4 m 1.6 8.8 l 2.6 6.4 m 7.6 9 l 6.2 6.4 m 0.2 5.4 l 8.8 5.4 m 3 5.4 l 2.8 2.6 l 0.4 0 m 5.8 5.4 l 5.8 0.8 l 6.4 0.2 l 8.6 0.2 l 8.8 1.8" },
    { 0x660E, 9, "m 0.4 8.4 l 3 8.4 l 3 2.4 l 0.4 2.4 l 0.4 8.4 m 0.4 5.4 l 3 5.4 m 4.8 9.6 l 8.6 9.6 l 8.6 0.4 l 7.6 0.8 m 4.8 9.6 l 4.8 4 l 3.8 0 m 4.8 6.8 l 8.6 6.8 m 4.8 4 l 8.6 4" },
    { 0x7F8E, 9, "m 2.4 10 l 3.2 8.6 m 6.6 10 l 5.8 8.6 m 0.8 8.4 l 8.2 8.4 m 1.4 6.8 l 7.6 6.8 m 0.4 5.2 l 8.6 5.2 m 4.5 8.4 l 4.5 5.2 m 0.4 3.2 l 8.6 3.2 m 4.5 4.4 l 4.3 3.2 l 0.6 0 m 4.5 3.2 l 8.6 0" },
    { 0x65E9, 9, "m 1.8 9.8 l 7.2 9.8 l 7.2 5 l 1.8 5 l 1.8 9.8 m 1.8 7.4 l 7.2 7.4 m 0 2.9 l 9 2.9 m 4.5 5 l 4.5 -0.4" },
    { 0x7530, 9, "m 0.8 8.8 l 8.2 8.8 l 8.2 0.8 l 0.8 0.8 l 0.8 8.8 m 4.5 8.8 l 4.5 0.8 m 0.8 4.8 l 8.2 4.8" },
    { 0x540C, 9, "m 0.8 0 l 0.8 9.4 l 8.2 9.4 l 8.2 0.4 l 7 0.8 m 2.6 7.2 l 6.4 7.2 m 2.6 5.2 l 6.4 5.2 l 6.4 2 l 2.6 2 l 2.6 5.2" },
};

// Hangul: the consonants in a box of ten by ten.
const char* const kJamo[14] = {
    "m 1 9 l 9 9 l 9 0", "m 1 9.5 l 1 1 l 9 1", "m 9 9 l 1 9 l 1 1 l 9 1", "m 1 9 l 9 9 l 9 5 l 1 5 l 1 1 l 9 1", "m 1 9 l 9 9 l 9 1 l 1 1 l 1 9",
        "m 1 9.5 l 1 0.5 l 9 0.5 l 9 9.5 m 1 5.5 l 9 5.5",
    "m 5 9.5 l 5 6 l 1 0.5 m 5 6 l 9 0.5", "/ a 5 5 4.2 4.4 0 360", "m 1 9 l 9 9 m 5 9 l 5 6 l 1 0.5 m 5 6 l 9 0.5",
        "m 3.4 10 l 6.6 10 m 1 7.6 l 9 7.6 m 5 7.6 l 5 5.4 l 1 0 m 5 5.4 l 9 0",
    "m 1 9 l 9 9 l 9 0 m 1 5 l 9 5", "m 9 9 l 1 9 l 1 1 l 9 1 m 1 5 l 8.6 5", "m 1 9 l 9 9 m 3 9 l 3 1 m 7 9 l 7 1 m 1 1 l 9 1",
        "m 3.4 10 l 6.6 10 m 1 7.8 l 9 7.8 / a 5 3 3.4 2.8 0 360" };
enum { G, N, D, R, M, B, S, O, J, C, K, T, P, H };
struct Two { int8_t a, b; };
const Two kFirst[19] = { { G, -1 }, { G, G }, { N, -1 }, { D, -1 }, { D, D }, { R, -1 }, { M, -1 }, { B, -1 }, { B, B }, { S, -1 }, { S, S },
    { O, -1 }, { J, -1 }, { J, J }, { C, -1 }, { K, -1 }, { T, -1 }, { P, -1 }, { H, -1 } };
const Two kLast[28] = { { -1, -1 }, { G, -1 }, { G, G }, { G, S }, { N, -1 }, { N, J }, { N, H }, { D, -1 }, { R, -1 }, { R, G }, { R, M }, { R, B },
    { R, S }, { R, T }, { R, P }, { R, H }, { M, -1 }, { B, -1 }, { B, S },
                        { S, -1 }, { S, S }, { O, -1 }, { J, -1 }, { C, -1 }, { K, -1 }, { T, -1 }, { P, -1 }, { H, -1 } };
// A vowel: uprights with ticks, and a level bar with ticks. a: stems (1 or 2), ticks right, ticks left; b: 0 none, ticks up, ticks down (3: the bare bar).
struct Vowel { int8_t stems, right, left, bar, up, down; };
const Vowel kVowel[21] = { { 1, 1, 0, 0, 0, 0 }, { 2, 1, 0, 0, 0, 0 }, { 1, 2, 0, 0, 0, 0 }, { 2, 2, 0, 0, 0, 0 }, { 1, 0, 1, 0, 0, 0 },
    { 2, 0, 1, 0, 0, 0 }, { 1, 0, 2, 0, 0, 0 }, { 2, 0, 2, 0, 0, 0 },
                           { 0, 0, 0, 1, 1, 0 }, { 1, 1, 0, 1, 1, 0 }, { 2, 1, 0, 1, 1, 0 }, { 1, 0, 0, 1, 1, 0 }, { 0, 0, 0, 1, 2, 0 },
                               { 0, 0, 0, 1, 0, 1 }, { 1, 0, 1, 1, 0, 1 }, { 2, 0, 1, 1, 0, 1 },
                           { 1, 0, 0, 1, 0, 1 }, { 0, 0, 0, 1, 0, 2 }, { 0, 0, 0, 1, 0, 0 }, { 1, 0, 0, 1, 0, 0 }, { 1, 0, 0, 0, 0, 0 } };

// ---- reading a path ---------------------------------------------------------
struct Glyph {
    std::vector<Line> lines;                   // in units
    float wide = 0, heavy = 1.0f;
    bool capital = false;
    float in0[14], in1[14];                    // the space left free at either side, by height from -3 to 11
};
void trace(const char* s, float ox, float oy, float sx, float sy, std::vector<Line>& out) {
    bool open = false;
    auto put = [&](float x, float y) {
        if (!open) { out.push_back({}); open = true; }
        out.back().push_back({ ox + x * sx, oy + y * sy });
    };
    auto num = [&]() { char* e = nullptr; const float v = std::strtof(s, &e); s = e; return v; };
    while (*s) {
        const char c = *s++;
        if (c == ' ') continue;
        if (c == '/') { open = false; continue; }
        if (c == 'm') { open = false; const float x = num(); put(x, num()); continue; }
        if (c == 'l') { const float x = num(); put(x, num()); continue; }
        float v[6];
        for (float& q : v) q = num();
        const int n = std::max(2, (int)std::lround(std::fabs(v[5] - v[4]) / 15.0f));
        for (int i = 0; i <= n; ++i) {
            const float a = (v[4] + (v[5] - v[4]) * (float)i / (float)n) * PI / 180.0f, x = v[0] + v[2] * std::cos(a), y = v[1] + v[3] * std::sin(a);
            if (i == 0 && open && !out.back().empty()) {         // already here: do not double the point
                const Pt& p = out.back().back();
                if (std::fabs(p.x - ox - x * sx) + std::fabs(p.y - oy - y * sy) < 0.02f) continue;
            }
            put(x, y);
        }
    }
}

void profile(Glyph& g) {
    for (int i = 0; i < 14; ++i) { g.in0[i] = 3.0f; g.in1[i] = 3.0f; }
    auto ink = [&](float x, float y) {
        const int b = (int)std::floor(y) + 3;
        for (int i = std::max(0, b - 1); i <= std::min(13, b + 1); ++i) { g.in0[i] = std::min(g.in0[i], x);
            g.in1[i] = std::min(g.in1[i], g.wide - x); }
    };
    for (const Line& l : g.lines)
        for (size_t i = 0; i < l.size(); ++i) {
            ink(l[i].x, l[i].y);
            if (i + 1 < l.size())
                for (int k = 1; k < 10; ++k) ink(lerpf(l[i].x, l[i + 1].x, .1f * (float)k), lerpf(l[i].y, l[i + 1].y, .1f * (float)k));
        }
}

using Case = std::unordered_map<uint32_t, Glyph>;
const Case& typeCase() {
    static const Case all = [] {
        Case c;
        auto cut = [&](const Shape& s, float heavy) {
            Glyph g;
            trace(s.path, 0, 0, 1, 1, g.lines);
            g.wide = s.wide; g.heavy = heavy;
            g.capital = (s.code >= 'A' && s.code <= 'Z') || (s.code >= 0x391 && s.code <= 0x42F) || s.code == 0x404;
            c[s.code] = g;
        };
        for (const Shape& s : kLatin) cut(s, 1);
        for (const Shape& s : kEast) cut(s, 1);
        for (const Shape& s : kHan) cut(s, .62f);
        for (const Twin& t : kTwins) c[t.code] = c[t.as];
        for (uint32_t u = 0x410; u <= 0x42F; ++u) {              // the rest of the small letters
            if (c.count(u + 0x20) || !c.count(u)) continue;
            Glyph g = c[u];
            for (Line& l : g.lines) for (Pt& p : l) { p.x *= .82f; p.y *= .70f; }
            g.wide *= .82f; g.capital = false;
            c[u + 0x20] = g;
        }
        c[0x454] = c['c']; c[0x454].lines.push_back({ { 0, 3.5f }, { 3.4f, 3.5f } });
        for (const Marked& m : kMarked) {
            Glyph g = c[m.base];
            const bool small = !g.capital;
            const float mid = .5f * g.wide, top = small ? 7.4f : 10.3f;
            if (m.mark <= Double) trace(kMarks[m.mark], mid, top, 1, 1, g.lines);
            else if (m.mark == Tail || m.mark == Comma) trace(kMarks[m.mark], mid, 0, 1, 1, g.lines);
            else if (m.mark == Hook) trace(kMarks[m.mark], g.wide, 0, 1, 1, g.lines);
            else if (m.mark == Bar) trace(kMarks[m.mark], 0, small ? .4f : 0, 1, 1, g.lines);
            else trace(kMarks[m.mark], mid, small ? 3.5f : 5.0f, small ? .85f : 1.15f, small ? 5.0f : 7.0f, g.lines);
            c[m.code] = g;
        }
        { Glyph g = c[0x418 + 0x20]; trace(kMarks[Breve], .5f * g.wide, 7.4f, 1, 1, g.lines); c[0x439] = g; }
        for (auto& e : c) profile(e.second);
        return c;
    }();
    return all;
}

// One syllable, put together where the vowel leaves room.
Glyph syllable(uint32_t code) {
    const int n = (int)(code - 0xAC00), a = n / 588, v = (n % 588) / 28, z = n % 28;
    const Vowel& w = kVowel[v];
    Glyph g;
    g.wide = 9.0f; g.heavy = .72f;
    const float foot = z ? 4.2f : 0.0f, head = 10.0f;
    const float right = w.stems ? (w.stems == 2 ? 4.6f : 5.4f) : 9.0f;                     // the first consonant's box
    const float low = w.bar ? foot + (z ? 2.2f : 3.6f) + (w.down ? .4f : 0.0f) + (w.up && !z ? .4f : 0.0f) : foot + .4f;
    auto pair = [&](const Two& t, float x0, float y0, float x1, float y1) {
        const float each = t.b < 0 ? x1 - x0 : .5f * (x1 - x0) - .2f;
        trace(kJamo[t.a], x0, y0, each * .1f, (y1 - y0) * .1f, g.lines);
        if (t.b >= 0) trace(kJamo[t.b], x1 - each, y0, each * .1f, (y1 - y0) * .1f, g.lines);
    };
    pair(kFirst[a], w.stems ? 0.0f : 1.0f, low, w.stems ? right - .6f : 8.0f, head);
    auto stroke = [&](float x0, float y0, float x1, float y1) { g.lines.push_back({ { x0, y0 }, { x1, y1 } }); };
    if (w.bar) {
        const float y = w.down ? low - .9f : foot + (z ? .7f : .8f), x1 = w.stems ? right : 9.0f;
        stroke(0, y, x1, y);
        for (int i = 0; i < w.up; ++i) { const float x = x1 * (w.up == 1 ? .5f : .34f + .32f * (float)i); stroke(x, y, x, low - .1f); }
        for (int i = 0; i < w.down; ++i) { const float x = x1 * (w.down == 1 ? .5f : .34f + .32f * (float)i);
            stroke(x, y, x, foot + (z ? .3f : 0.0f)); }
    }
    if (w.stems) {
        const float s0 = w.stems == 2 ? 6.9f : 7.3f, y0 = z ? foot + .2f : -.2f, mid = .5f * (y0 + head);
        stroke(s0, y0, s0, head);
        if (w.stems == 2) stroke(8.9f, y0, 8.9f, head);
        for (int i = 0; i < w.right; ++i) { const float y = w.right == 1 ? mid : mid + (i ? 1.1f : -1.1f);
            stroke(s0, y, w.stems == 2 ? 8.9f : 9.2f, y); }
        for (int i = 0; i < w.left; ++i) { const float y = w.left == 1 ? mid : mid + (i ? 1.1f : -1.1f); stroke(right - .2f, y, s0, y); }
    }
    if (z) pair(kLast[z], .8f, -.2f, 8.4f, 3.7f);
    profile(g);
    return g;
}

uint32_t next(const char*& s) {
    const uint8_t c = (uint8_t)*s++;
    if (c < 0x80) return c;
    const int more = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : 1;
    uint32_t u = c & (0x3F >> more);
    for (int i = 0; i < more && *s; ++i) u = (u << 6) | ((uint8_t)*s++ & 0x3F);
    return u;
}
void put(std::string& s, uint32_t u) {
    if (u < 0x80) s += (char)u;
    else if (u < 0x800) { s += (char)(0xC0 | (u >> 6)); s += (char)(0x80 | (u & 0x3F)); }
    else { s += (char)(0xE0 | (u >> 12)); s += (char)(0x80 | ((u >> 6) & 0x3F)); s += (char)(0x80 | (u & 0x3F)); }
}
const Glyph* find(uint32_t u, Glyph& spare) {
    if (u >= 0xAC00 && u <= 0xD7A3) { spare = syllable(u); return &spare; }
    const Case& c = typeCase();
    const auto it = c.find(u);
    return it == c.end() ? nullptr : &it->second;
}

// How much closer two letters may stand than their boxes: A and V a lot, H and H not at all.
float kern(const Glyph& a, const Glyph& b) {
    float least = 9.0f, sum = 0;
    int n = 0;
    for (int i = 2; i < 13; ++i) {
        const float free = std::min(a.in1[i], 3.0f) + std::min(b.in0[i], 3.0f);
        if (a.in1[i] >= 3.0f && b.in0[i] >= 3.0f) continue;
        least = std::min(least, free); sum += free; ++n;
    }
    if (!n) return 0;
    // a full stop has two neighbours
    return -std::min(.80f * least + .22f * (sum / (float)n - least), std::min(a.wide, b.wide) < 1 ? 1.0f : 2.4f);
}

template <class F> float walk(const char* s, const Face& f, float high, F&& each) {
    const float u = .1f * high * f.wide, t = f.weight * high;
    float pen = 0;
    Glyph spare[2];
    const Glyph* before = nullptr;
    int at = 0;
    for (; *s; ++at) {
        const uint32_t code = next(s);
        if (code == ' ') { pen += .46f * high * f.wide + f.gap * high; before = nullptr; continue; }
        const Glyph* g = find(code, spare[at & 1]);
        if (!g) continue;
        const bool block = g->heavy < 1.0f;
        if (before) pen += (block ? .12f * high : (.115f + .05f * f.wide) * high) + f.gap * high + kern(*before, *g) * u;
        each(*g, pen + .5f * t, at);
        pen += g->wide * u + t;
        before = g;
    }
    return pen;
}
} // namespace

float Face::strokeWide(const Pt& a, const Pt& b) const {
    const float dx = std::fabs(b.x - a.x - lean * (b.y - a.y)), dy = std::fabs(b.y - a.y), l = std::sqrt(dx * dx + dy * dy);
    return l < 1e-6f ? weight : weight * lerpf(thin, 1.0f, dy / l);
}

const Face& face(Look l) {
    static const Face all[(int)Look::Count] = {
        { .150f, .90f, 1.00f, 0, 0, 0, .50f }, { .225f, .82f, 1.00f, 0, 0, 0, .50f }, { .075f, 1.0f, 1.00f, 0, 0, .06f, .50f },
            { .150f, .85f, .62f, 0, 0, .01f, .52f },
        { .145f, .80f, 1.35f, 0, 0, .10f, .50f }, { .165f, .70f, 1.02f, 0, 1.9f, .06f, .50f }, { .185f, .24f, .98f, 0, 1.7f, .06f, .50f },
            { .125f, .45f, 1.00f, 0, 1.9f, .05f, .50f },
        { .085f, 1.0f, 1.00f, 0, 0, .09f, .34f }, { .110f, 1.0f, .86f, 0, 0, .05f, .68f }, { .105f, .50f, .92f, .30f, 0, -.02f, .50f },
            { .185f, .60f, .95f, .22f, 0, 0, .50f } };
    return all[(int)l];
}

Set compose(const char* s, const Face& f, float high, int steps) {
    Set out;
    const float u = .1f * high * f.wide, v = f.weight * f.thin * high;
    const int skip = steps >= 24 ? 1 : steps >= 12 ? 2 : 3;        // arcs are kept in pieces of 15 degrees
    out.width = walk(s, f, high, [&](const Glyph& g, float x, int at) {
        for (const Line& l : g.lines) {
            Line q;
            for (size_t i = 0; i < l.size(); ++i) {
                // A curve gives up points; the ends and the corners of straight pieces stay.
                if (skip > 1 && i > 0 && i + 1 < l.size() && l.size() > 5 && i % (size_t)skip) {
                    const Pt a{ l[i].x - l[i - 1].x, l[i].y - l[i - 1].y }, b{ l[i + 1].x - l[i].x, l[i + 1].y - l[i].y };
                    const float la = std::hypot(a.x, a.y), lb = std::hypot(b.x, b.y);
                    if ((a.x * b.x + a.y * b.y) > .92f * la * lb && la < 2.6f && lb < 2.6f) continue;
                }
                float y = l[i].y;
                if (g.capital && y > 0 && y < 10 && f.waist != .5f) y = y < 5 ? y * 2 * f.waist : 10 - (10 - y) * 2 * (1 - f.waist);
                const float py = .5f * v + (high - v) * .1f * y;
                q.push_back({ x + l[i].x * u + f.lean * py, py });
            }
            out.lines.push_back(std::move(q));
            out.letter.push_back(at);
            out.heavy.push_back(g.heavy);
        }
    });
    return out;
}
float measure(const char* s, const Face& f, float high) { return walk(s, f, high, [](const Glyph&, float, int) {}); }
float fit(const char* s, const Face& f, float width, float most) { return std::min(most, width / std::max(measure(s, f, 1.0f), .01f)); }
int letters(const char* s) { int n = 0; while (*s) { next(s); ++n; } return n; }
bool knows(const char* s) {
    Glyph spare;
    while (*s) { const uint32_t u = next(s); if (u != ' ' && !find(u, spare)) return false; }
    return true;
}
std::vector<std::string> split(const char* s) {
    std::vector<std::string> out;
    while (*s) { std::string one; put(one, next(s)); out.push_back(one); }
    return out;
}
std::string upper(const char* s) {
    std::string out;
    while (*s) {
        uint32_t u = next(s);
        if (u == 0xDF) { out += "SS"; continue; }
        if ((u >= 'a' && u <= 'z') || (u >= 0xE0 && u <= 0xFE && u != 0xF7) || (u >= 0x430 && u <= 0x44F)) u -= 0x20;
        else if (u >= 0x450 && u <= 0x45F) u -= 0x50;
        else if (u == 0x131) u = 'I';
        else if ((u >= 0x100 && u <= 0x137) || (u >= 0x14A && u <= 0x177) || (u >= 0x218 && u <= 0x21B)) u &= ~1u;
        else if ((u >= 0x139 && u <= 0x148) || (u >= 0x179 && u <= 0x17E)) u -= (u & 1) ? 0 : 1;
        put(out, u);
    }
    return out;
}
std::vector<std::string> wrap(const char* s, const Face& f, float high, float width) {
    std::vector<std::string> out;
    std::string line, word;
    auto end = [&] {
        if (word.empty()) return;
        const std::string longer = line.empty() ? word : line + " " + word;
        if (!line.empty() && measure(longer.c_str(), f, high) > width) { out.push_back(line); line = word; }
        else line = longer;
        word.clear();
    };
    for (; *s; ++s) { if (*s == ' ') end(); else word += *s; }
    end();
    if (!line.empty()) out.push_back(line);
    return out;
}

void outline(const Line& l, const Face& f, float high, std::vector<Quad>& out) {
    if (l.empty()) return;
    if (l.size() == 1) {                                            // a dot is a little square, or a diamond's worth more than the stem
        const float r = .62f * f.weight * high;
        out.push_back({ { { l[0].x - r, l[0].y - r }, { l[0].x + r, l[0].y - r }, { l[0].x + r, l[0].y + r }, { l[0].x - r, l[0].y + r } } });
        return;
    }
    const size_t n = l.size();
    const bool ring = std::fabs(l[0].x - l[n - 1].x) + std::fabs(l[0].y - l[n - 1].y) < .002f * high;
    const float foot = .5f * f.weight * f.thin * high;
    struct Seg { Pt d; float h; };
    std::vector<Seg> seg(n - 1);
    for (size_t i = 0; i + 1 < n; ++i) {
        const float dx = l[i + 1].x - l[i].x, dy = l[i + 1].y - l[i].y, len = std::max(std::hypot(dx, dy), 1e-6f);
        seg[i] = { { dx / len, dy / len }, .5f * high * f.strokeWide(l[i], l[i + 1]) };
    }
    // Where a stroke ends: cut level when it stands on a line, square when it lies.
    auto cut = [&](const Pt& p, const Seg& s, float way, Pt& left, Pt& right) {
        const Pt nrm{ -s.d.y * s.h, s.d.x * s.h };
        left = { p.x + nrm.x, p.y + nrm.y }; right = { p.x - nrm.x, p.y - nrm.y };
        const float up = p.y / high;                                // an end in mid-air leans on another stroke: just square
        if (up > .12f && up < .93f) return;
        if (std::fabs(s.d.y) > (n > 4 ? .75f : .42f)) {
            const float to = p.y + (s.d.y * way > 0 ? foot : -foot);
            for (Pt* q : { &left, &right }) { const float k = (to - q->y) / s.d.y; q->x += s.d.x * k; q->y = to; }
        } else for (Pt* q : { &left, &right }) { q->x += s.d.x * way * foot; q->y += s.d.y * way * foot; }
    };
    auto joint = [&](const Pt& p, const Seg& a, const Seg& b, Pt& la, Pt& ra, Pt& lb, Pt& rb) {
        const float c = a.d.x * b.d.x + a.d.y * b.d.y;
        if (c < -.25f) {                                            // too sharp to mitre: both run past the corner
            cut(p, a, 1, la, ra); cut(p, b, -1, lb, rb);
            return;
        }
        const Pt o{ (-a.d.y * a.h - b.d.y * b.h) / (1 + c), (a.d.x * a.h + b.d.x * b.h) / (1 + c) };
        la = lb = { p.x + o.x, p.y + o.y }; ra = rb = { p.x - o.x, p.y - o.y };
    };
    std::vector<Pt> L0(n - 1), R0(n - 1), L1(n - 1), R1(n - 1);
    for (size_t i = 0; i + 1 < n; ++i) {
        if (i + 2 < n) joint(l[i + 1], seg[i], seg[i + 1], L1[i], R1[i], L0[i + 1], R0[i + 1]);
        else if (ring) joint(l[0], seg[i], seg[0], L1[i], R1[i], L0[0], R0[0]);
        else cut(l[n - 1], seg[i], 1, L1[i], R1[i]);
        if (i == 0 && !ring) cut(l[0], seg[0], -1, L0[0], R0[0]);
    }
    for (size_t i = 0; i + 1 < n; ++i) out.push_back({ { R0[i], R1[i], L1[i], L0[i] } });
    if (f.serif > 0 && !ring)
        for (int e = 0; e < 2; ++e) {
            const Seg& s = e ? seg[n - 2] : seg[0];
            const Pt& p = e ? l[n - 1] : l[0];
            const float up = p.y / high;                            // feet belong on a line, not where a stroke joins another
            if (std::fabs(s.d.y) < .75f || s.h < .2f * f.weight * high || (up > .12f && up < .64f)) continue;
            const float w = .5f * f.serif * f.weight * high + .012f * high, h = std::max(foot, .022f * high);
            const float y = p.y + (p.y > .3f * high ? foot - h : h - foot);
            out.push_back({ { { p.x - w, y - h }, { p.x + w, y - h }, { p.x + w, y + h }, { p.x - w, y + h } } });
        }
}

void outline(const Set& s, const Face& f, float high, std::vector<Quad>& out) {
    for (size_t i = 0; i < s.lines.size(); ++i) {
        Face g = f;
        g.weight *= s.heavy[i];
        if (s.heavy[i] < 1.0f) g.serif = 0;
        outline(s.lines[i], g, high, out);
    }
}

} // namespace signtype
} // namespace pm
