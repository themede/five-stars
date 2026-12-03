// font.h - a stroke lettering of our own: signs, stencils, engraved inscriptions.
// Glyphs are polylines on a 4x6 grid; a stroke that starts with ~ is a curve.
#pragma once
#include "core.h"

struct Seg { float x0, y0, x1, y1; bool e0, e1; };          // e: a free end of the stroke
struct Glyph { float w = 4; std::vector<Seg> s; };
static std::map<char, Glyph> FONT;
inline void fontInit() {
    if (!FONT.empty()) return;
    static const struct { char c; float w; const char* d; } D[] = {
        {'A',4,"0,0 2,6 4,0|.75,2 3.25,2"},{'B',4,"0,0 0,6|~0,6 2.3,6 3.8,6 3.8,3.2 2.3,3.2 0,3.2|~0,3.2 2.5,3.2 4,3.2 4,0 2.5,0 0,0"},
        {'C',4,"~3.9,4.6 3.6,6 2.1,6 0,6 0,3 0,0 2.1,0 3.6,0 3.9,1.4"},{'D',4,"0,0 0,6|~0,6 1.8,6 4,6 4,3 4,0 1.8,0 0,0"},
        {'E',3.6f,"3.6,6 0,6 0,0 3.6,0|0,3.1 2.9,3.1"},{'F',3.5f,"3.5,6 0,6 0,0|0,3.1 2.9,3.1"},
        {'G',4,"~3.9,4.6 3.6,6 2.1,6 0,6 0,3 0,0 2.1,0 3.4,0 4,.9|4,.9 4,2.8 2.3,2.8"},{'H',4,"0,0 0,6|4,0 4,6|0,3.1 4,3.1"},
        {'I',0,"0,0 0,6"},{'J',3,"~3,6 3,2 3,0 1.5,0 0,0 0,1.6"},{'K',4,"0,0 0,6|3.8,6 0,2.3|1.35,3.6 4,0"},{'L',3.4f,"0,6 0,0 3.4,0"},
        {'M',4.8f,"0,0 0,6 2.4,1.6 4.8,6 4.8,0"},{'N',4,"0,0 0,6 4,0 4,6"},{'O',4.2f,"~2.1,6 4.2,6 4.2,3 4.2,0 2.1,0 0,0 0,3 0,6 2.1,6"},
        {'P',4,"0,0 0,6|~0,6 2.3,6 4,6 4,2.8 2.3,2.8 0,2.8"},{'Q',4.2f,"~2.1,6 4.2,6 4.2,3 4.2,0 2.1,0 0,0 0,3 0,6 2.1,6|2.5,1.6 4.3,-.4"},
        {'R',4,"0,0 0,6|~0,6 2.3,6 4,6 4,2.9 2.3,2.9 0,2.9|2.1,2.9 4,0"},{'S',4,"~3.8,4.8 3.5,6 2,6 .1,6 .1,3.3 2,3.1 3.9,2.9 3.9,0 2,0 .3,0 .1,1.3"},
        {'T',4,"0,6 4,6|2,6 2,0"},{'U',4,"~0,6 0,2.4 0,0 2,0 4,0 4,2.4 4,6"},{'V',4.2f,"0,6 2.1,0 4.2,6"},{'W',5.4f,"0,6 1.3,0 2.7,5 4.1,0 5.4,6"},
        {'X',4,"0,0 4,6|0,6 4,0"},{'Y',4.2f,"0,6 2.1,3 4.2,6|2.1,3 2.1,0"},{'Z',4,"0,6 4,6 0,0 4,0"},
        {'0',4,"~2,6 4,6 4,3 4,0 2,0 0,0 0,3 0,6 2,6"},{'1',2,".3,4.7 1.6,6 1.6,0"},{'2',4,"~.1,4.6 .3,6 2,6 3.9,6 3.9,3.8 2.6,2.6 0,0|0,0 4,0"},
        {'3',4,"~.2,5.1 .8,6 2,6 3.8,6 3.8,3.2 1.5,3.2|~1.5,3.2 4,3.2 4,0 2,0 .6,0 0,1.1"},{'4',4.2f,"3.1,0 3.1,6 0,1.8 4.2,1.8"},
        {'5',4,"3.6,6 .5,6 .3,3.3|~.3,3.3 1,3.8 2,3.8 4,3.8 4,0 2,0 .6,0 0,1.1"},{'6',4,"~3.6,5.2 3,6 2,6 0,6 0,3 0,0 2,0 4,0 4,3.6 2,3.6 .2,3.6 .05,2.2"},
        {'7',4,"0,6 4,6 1.4,0"},{'8',4,"~2,3.2 .2,3.2 .2,6 2,6 3.8,6 3.8,3.2 2,3.2|~2,3.2 0,3.2 0,0 2,0 4,0 4,3.2 2,3.2"},
        {'9',4,"~.4,.8 1,0 2,0 4,0 4,3 4,6 2,6 0,6 0,2.4 2,2.4 3.8,2.4 3.95,3.8"},
        {'-',3,".2,3 2.8,3"},{'.',0,"0,0 0,.1"},{'!',0,"0,6 0,2|0,0 0,.1"},{'/',3,"0,0 3,6"},{':',0,"0,1 0,1.1|0,4 0,4.1"},{'\'',0,"0,6 0,4.8"},
        {'&',4.2f,"~4.2,2 3,0 1.5,0 0,0 0,2.4 2.6,3.8 2.8,6 1.6,6 .6,6 .6,4.2 4.2,0"},{'+',4,"0,3 4,3|2,1 2,5"},{'>',4,"0,3 4,3|2.4,4.8 4,3 2.4,1.2"},{'<',4,"4,3 0,3|1.6,4.8 0,3 1.6,1.2"},
        {'*',3,"1.5,1.6 1.5,4.4|.3,2.3 2.7,3.7|.3,3.7 2.7,2.3"},{' ',2.4f,""} };
    for (auto& g : D) {
        Glyph& G2 = FONT[g.c]; G2.w = g.w; std::string d = g.d; size_t p = 0;
        while (p < d.size()) {
            size_t e = d.find('|', p); if (e == std::string::npos) e = d.size(); std::string s = d.substr(p, e-p); p = e+1;
            bool cur = !s.empty() && s[0] == '~'; if (cur) s = s.substr(1);
            std::vector<std::pair<float,float>> q; size_t k = 0;
            while (k < s.size()) { size_t sp = s.find(' ', k); if (sp == std::string::npos) sp = s.size(); float x = 0, y = 0; sscanf(s.substr(k, sp-k).c_str(), "%f,%f", &x, &y); q.push_back({x,y}); k = sp+1; }
            bool closed = q.size() > 2 && std::fabs(q[0].first-q.back().first) < 1e-4f && std::fabs(q[0].second-q.back().second) < 1e-4f;
            if (cur) for (int it = 0; it < 3; ++it) { std::vector<std::pair<float,float>> r; r.push_back(q[0]); for (size_t i = 0; i+1 < q.size(); ++i) { auto a = q[i], b = q[i+1]; if (i > 0) r.push_back({a.first*.75f+b.first*.25f,a.second*.75f+b.second*.25f}); if (i+2 < q.size()) r.push_back({a.first*.25f+b.first*.75f,a.second*.25f+b.second*.75f}); } r.push_back(q.back()); q = r; }
            for (size_t i = 0; i+1 < q.size(); ++i) G2.s.push_back({q[i].first,q[i].second,q[i+1].first,q[i+1].second,!closed && i == 0,!closed && i+2 == q.size()});
        }
    }
}
// distance to the strokes of one line of text; x right, y up, origin at the left
// baseline, `size` the cap height. `serif` puts ticks on the free ends.
inline float textD(const char* t, float x, float y, float size, bool serif = false) {
    float k = size/6; x /= k; y /= k; if (y < -2 || y > 8) return 1e3f; float pen = 0, best = 1e3f;
    for (; *t; ++t) {
        auto it = FONT.find(*t); if (it == FONT.end()) { pen += 3; continue; } const Glyph& g = it->second;
        if (x > pen-2 && x < pen+g.w+2) for (const Seg& s : g.s) {
            float px = x-pen-s.x0, py = y-s.y0, dx = s.x1-s.x0, dy = s.y1-s.y0, l2 = dx*dx+dy*dy; float u = l2 > 0 ? saturate((px*dx+py*dy)/l2) : 0;
            best = std::min(best, std::sqrt(sq(px-dx*u)+sq(py-dy*u)));
            if (serif) for (int e = 0; e < 2; ++e) if (e ? s.e1 : s.e0) { float ex = x-pen-(e ? s.x1 : s.x0), ey = y-(e ? s.y1 : s.y0); if (std::fabs(dy) > std::fabs(dx)*.4f) best = std::min(best, std::sqrt(sq(std::max(0.f,std::fabs(ex)-.75f))+ey*ey)+.12f); else best = std::min(best, std::sqrt(sq(std::max(0.f,std::fabs(ey)-.55f))+ex*ex)+.12f); }
        }
        pen += g.w+1.7f; if (pen > x+3) break;
    }
    return best*k;
}
inline float textW(const char* t, float size) { float pen = 0; for (; *t; ++t) { auto it = FONT.find(*t); pen += (it == FONT.end() ? 1.3f : it->second.w)+1.7f; } return (pen-1.7f)*size/6; }
// coverage of a centred line
inline float textC(const char* t, float x, float y, float size, float weight = .10f, float aa = .0012f, bool serif = false) {
    float d = textD(t, x+textW(t,size)*.5f, y+size*.5f, size, serif); float w = size*weight; return 1 - sst(w-aa, w+aa, d);
}
