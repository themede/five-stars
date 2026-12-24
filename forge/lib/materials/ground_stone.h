// Granite underfoot: sawn flags of a plaza, split setts of an old street.
#pragma once
#include "ground_tools.h"

namespace materials { namespace under {

// Granite is grown together from three minerals, and that is how it is drawn:
// every crystal has its own colour, gloss and height. `cell` is their size.
struct Mineral { Vec3 c; float h, r; };
inline Mineral mineral(float x, float y, float L, float cell, int seed) {
    int n = (int)(L/cell), m = (int)(L/(cell*.55f)); float b, b2;
    float wx = .35f*noise2(x/L*m, y/L*m, m, m, seed + 1), wy = .35f*noise2(x/L*m, y/L*m, m, m, seed + 2);
    float id = cell2(x/L*n + wx, y/L*n + wy, n, n, seed, b), id2 = cell2(x/L*m, y/L*m, m, m, seed + 3, b2);
    Mineral o; float t = fr(id*37.f);
    if (id < .56f)      { o.c = Vec3(1.09f, 1.075f, 1.045f)*lerpf(.94f, 1.10f, t); o.h = .15f; o.r = .80f; }   // feldspar
    else if (id < .86f) { o.c = Vec3(.88f, .885f, .895f)*lerpf(.92f, 1.06f, t); o.h = -.20f; o.r = .66f; }     // quartz
    else                { o.c = Vec3(.64f, .64f, .645f)*lerpf(.78f, 1.18f, t); o.h = -.75f; o.r = .72f; }      // mica
    if (id2 > .94f) { o.c = Vec3(.50f, .50f, .51f); o.h = -.8f; o.r = .70f; }                                // fine mica in between
    o.h -= .35f*sst(.10f, 0.f, b);
    return o;
}

// Stones in rows. Every row is cut at its own places, so end joints never line
// up into a pattern the eye can follow from one repeat to the next.
struct Rows {
    std::vector<float> y;                                    // row borders, rows + 1 of them
    std::vector<std::vector<float>> x;                       // borders inside a row, first < L
    float L;
    Rows(float L, int rows, float len, float jitterY, float jitterX, Rng& rng) : L(L) {
        for (int i = 0; i <= rows; ++i) y.push_back(i == 0 ? 0.f : i == rows ? L : L*(i + rng.in(-.5f, .5f)*jitterY)/rows);
        float last = 0;
        for (int i = 0; i < rows; ++i) {
            int n = std::max(2, (int)std::lround(L/len*rng.in(.86f, 1.16f)));
            float at = last + len*rng.in(.30f, .70f); last = at;
            std::vector<float> c;
            for (int k = 0; k < n; ++k) c.push_back(at + L*(k + rng.in(-.5f, .5f)*jitterX)/n);
            for (float& v : c) v = wrapm(v, L);
            std::sort(c.begin(), c.end());
            x.push_back(c);
        }
    }
    // The stone at (px,py): number, middle and half size; dx,dy from its middle.
    // Random numbers per stone, evenly mixed over the tile; look them up by id.
    std::vector<float> deal(float wave, Rng& rng) const {
        std::vector<Seat> at; std::vector<int> id;
        for (int r = 0; r < (int)x.size(); ++r) for (int k = 0; k < (int)x[(size_t)r].size(); ++k) {
            const std::vector<float>& c = x[(size_t)r];
            float a = k ? c[(size_t)k-1] : c.back() - L, b = c[(size_t)k], h = y[(size_t)r+1] - y[(size_t)r];
            at.push_back({ wrapm((a + b)*.5f, L), y[(size_t)r] + h*.5f, (b - a)*h }); id.push_back(r*64 + k);
        }
        std::vector<float> t = under::deal(at, L, wave, rng), out(x.size()*64, .5f);
        for (size_t i = 0; i < t.size(); ++i) out[(size_t)id[i]] = t[i];
        return out;
    }
    struct Hit { int id; float dx, dy, hx, hy; };
    Hit at(float px, float py) const {
        int r = 0; while (r + 2 < (int)y.size() && py >= y[(size_t)r + 1]) ++r;
        const std::vector<float>& c = x[(size_t)r];
        size_t k = 0; while (k < c.size() && c[k] <= px) ++k;
        float a = k ? c[k-1] : c.back() - L, b = k < c.size() ? c[k] : c[0] + L;
        Hit h; h.id = r*64 + (int)(k % c.size());
        h.hx = (b - a)*.5f; h.dx = px - (a + b)*.5f;
        h.hy = (y[(size_t)r + 1] - y[(size_t)r])*.5f; h.dy = py - (y[(size_t)r] + y[(size_t)r + 1])*.5f;
        return h;
    }
};
// Distance inwards from the edge of a rectangle with rounded corners.
inline float inRect(float dx, float dy, float hx, float hy, float corner) {
    float ax = std::fabs(dx) - hx + corner, ay = std::fabs(dy) - hy + corner;
    float out = std::sqrt(sq(std::max(ax, 0.f)) + sq(std::max(ay, 0.f)));
    return corner - (out + std::min(std::max(ax, ay), 0.f));
}

// Sand and street dirt washed into a joint.
inline void jointSand(float u, float v, float L, int seed, Vec3 tone, Swatch::Px& p, float level) {
    int a = (int)(L/.006f), b = (int)(L/.021f);
    float g = noise2(u*a, v*a, a, a, seed + 71), d = noise2(u*b, v*b, b, b, seed + 72);
    p.c = tone*(1 + .30f*g + .22f*d); p.h = level + .0012f*d + .0009f*g; p.r = .95f;
}

inline void paversTile(Swatch& sw, int seed) {
    const float L = sw.Lx, joint = .0045f;                   // half of a 9 mm joint
    Rng rng(seed, 51);
    Rows rows(L, 16, .60f, 0.f, .42f, rng);
    const std::vector<float> tone = rows.deal(1.9f, rng), hue = rows.deal(1.9f, rng);
    const int chipN = (int)(L/.030f), chipF = (int)(L/.011f), grime = (int)(L/.24f), wash = (int)(L/.09f);
    sw.field([&](float x, float y, Swatch::Px& p) {
        float u = x/L, v = y/L;
        Rows::Hit s = rows.at(x, y);
        float a = noise2(u*chipN, v*chipN, chipN, chipN, seed + 3), b = noise2(u*chipF, v*chipF, chipF, chipF, seed + 4);
        float chip = sst(.42f, .95f, a + .35f*b);
        float d = inRect(s.dx, s.dy, s.hx - joint, s.hy - joint, .006f) - .0009f*b - .0075f*chip;
        jointSand(u, v, L, seed, Vec3(.335f, .315f, .285f), p, -.0060f);
        if (d <= -.0015f) return;
        Mineral m = mineral(x, y, L, .0066f, seed + 7);
        float t1 = tone[(size_t)s.id] - .5f, t2 = hue[(size_t)s.id] - .5f, t3 = hf(s.id, 3, seed) - .5f;
        float vein = fbmTile(u, v, wash, 2, seed + 9.f + (float)(s.id % 7)*3.1f), dirt = fbmTile(u, v, grime, 3, seed + 13.f);
        Vec3 c = Vec3(.578f, .574f, .558f)*(1 + .17f*t1 + .10f*vein + .12f*dirt);
        c = mulv(c, Vec3(1.008f + .028f*t2, 1.f, .990f - .036f*t2));  // grey stone leans warm or cool by a hair
        c = mulv(c, m.c);
        float edge = sst(.040f, .002f, d);                   // feet keep the middle clean, dirt stays by the joint
        c = c*(1 - .15f*edge*(.7f + .8f*dirt)) + Vec3(1,1,1)*(.030f*sst(.0085f, .003f, d)*sst(.0005f, .003f, d));
        float round = 1 - sq(1 - sst(-.0015f, .0065f, d));   // the arris is worn round
        float top = .0011f*t3 + .0022f*(hf(s.id, 4, seed) - .5f)*s.dx/s.hx + .0018f*(hf(s.id, 5, seed) - .5f)*s.dy/s.hy;
        float cover = sst(-.0015f, .0006f, d);
        p.c = lerp(p.c, c, cover);
        p.h = lerpf(p.h, top - .0050f*(1 - round) + .00055f*m.h + .0005f*b*edge, cover);
        p.r = lerpf(p.r, m.r + .07f*edge - .05f*t1, cover);
    });
    gum(sw, seed, 1.6f);
    even(sw, 1.1f, .85f, 0.f, .8f);
}

// ------------------------------------------------------------------ setts ---
// Granite blocks split by hand, set in rows in sand, their crowns polished by
// a century of wheels.
inline void settsTile(Swatch& sw, int seed) {
    const float L = sw.Lx;
    Rng rng(seed, 57);
    Rows rows(L, 20, .205f, .16f, .46f, rng);
    const std::vector<float> tone = rows.deal(.8f, rng), quarry = rows.deal(1.1f, rng);
    const int bend = (int)(L/.22f), hew = (int)(L/.034f), rag = (int)(L/.010f), film = (int)(L/.30f);
    sw.field([&](float x, float y, Swatch::Px& p) {
        float u = x/L, v = y/L;
        float wx = .0060f*noise2(u*bend, v*bend, bend, bend, seed + 1), wy = .0075f*noise2(u*bend, v*bend, bend, bend, seed + 2);
        Rows::Hit s = rows.at(wrapm(x + wx, L), wrapm(y + wy, L));
        float a = noise2(u*hew, v*hew, hew, hew, seed + 3), b = noise2(u*rag, v*rag, rag, rag, seed + 4), dirt = fbmTile(u, v, film, 3, seed + 5.f);
        auto R = [&](int k) { return hf(s.id, k, seed) - .5f; };
        float gap = .0062f + .0030f*(R(6) + .5f), d = inRect(s.dx, s.dy, s.hx - gap, s.hy - gap, .020f + .010f*R(7)) - .0032f*a - .0010f*b;
        Vec3 fill = lerp(Vec3(.285f, .262f, .228f), Vec3(.262f, .272f, .185f), .75f*sst(.02f, .30f, dirt));   // sand, moss where it stays damp
        jointSand(u, v, L, seed, fill, p, -.0150f - .0030f*dirt);
        if (d <= 0) return;
        Mineral m = mineral(x, y, L, .0052f, seed + 8);
        float crown = 1 - sq(1 - saturate(d/.042f));         // a cushion: steep at the joint, flat on top
        float X = s.dx/s.hx, Y = s.dy/s.hy;
        float h = -.0165f + .0165f*std::pow(crown, .62f) + .0024f*R(1) + .0030f*R(2)*X + .0024f*R(3)*Y + .0011f*a*(1.2f - crown) + .0003f*b + .00030f*m.h;
        if (h <= p.h) return;
        float shine = sst(.55f, .97f, crown);
        Vec3 c = Vec3(.500f, .498f, .490f)*(1 + .24f*(tone[(size_t)s.id] - .5f) + .10f*dirt);
        float k = quarry[(size_t)s.id];                         // most are grey, some come from a pink or a blue quarry
        c = mulv(c, k < .16f ? Vec3(1.050f, .990f, .950f) : k > .86f ? Vec3(.985f, .997f, 1.000f) : Vec3(1.015f, 1.f, .972f));
        c = mulv(c, lerp(Vec3(1,1,1), m.c, .55f + .35f*shine))*(.84f + .20f*shine);
        float in = sst(0.f, .0035f, d);
        p.c = lerp(p.c, c, in); p.h = h; p.r = lerpf(.90f, m.r - .13f + .05f*dirt, shine*in);
    });
    even(sw, .75f, .85f, .5f, .7f);
}

// ------------------------------------------------------------- hexagons ---
// Pressed asphalt blocks, the walk along a park wall: six sides, fine stone in
// the face, soil and moss in the joints.
inline void hexTile(Swatch& sw, int seed) {
    const float L = sw.Lx; const int nx = 14, ny = 16;       // 14 across is 20 cm a block; the 1 % stretch in y closes the tile
    const float w = L/nx, q = L/ny;
    RoadMix mix; mix.coarse = .10f; mix.mid = .52f; mix.bare = .58f; mix.depth = .0007f; mix.pits = 0; mix.binder = Vec3(.352f, .352f, .352f);
    roadMix(sw, seed, mix);
    std::vector<Seat> seats;
    for (int r = 0; r < ny; ++r) for (int k = 0; k < nx; ++k) seats.push_back({ wrapm((k + (r & 1 ? .5f : 0.f))*w, L), r*q, 1.f });
    Rng rng(seed, 59);
    const std::vector<float> tone = deal(seats, L, 1.0f, rng), hue = deal(seats, L, 1.0f, rng);
    const int hew = (int)(L/.030f), rag = (int)(L/.009f), film = (int)(L/.35f);
    sw.field([&](float x, float y, Swatch::Px& p) {
        float u = x/L, v = y/L, best = 9, bx = 0, by = 0; int id = 0;
        int r0 = (int)std::floor(y/q);
        for (int r = r0 - 1; r <= r0 + 1; ++r) {
            float off = (wrapi(r, 2) ? .5f : 0.f), cx0 = std::floor(x/w - off + .5f);
            for (int k = -1; k <= 1; ++k) {
                float cx = (cx0 + k + off)*w, cy = r*q, dx = x - cx, dy = y - cy, e = std::max(std::fabs(dx), std::fabs(dx)*.5f + std::fabs(dy)*(.75f*w/q));
                if (e < best) { best = e; bx = dx; by = dy; id = wrapi(r, ny)*nx + wrapi((int)cx0 + k, nx); }
            }
        }
        float a = noise2(u*hew, v*hew, hew, hew, seed + 3), b = noise2(u*rag, v*rag, rag, rag, seed + 4), dirt = fbmTile(u, v, film, 3, seed + 5.f);
        auto R = [&](int k) { return hf(id, k, seed) - .5f; };
        float chip = .0060f*sst(.55f, 1.05f, a + .3f*b), d = w*.5f - .0026f - .0010f*R(3) - best - .0006f*b - chip;
        float in = sst(-.0012f, .0008f, d), round = 1 - sq(1 - sst(-.0012f, .0070f, d));
        Swatch::Px j; jointSand(u, v, L, seed, lerp(Vec3(.30f, .275f, .235f), Vec3(.275f, .295f, .185f), .8f*sst(.0f, .30f, dirt + .2f*a)), j, -.0046f);
        Vec3 c = p.c*(1.10f + .17f*(tone[(size_t)id] - .5f) + .10f*dirt)*(1 - .10f*sst(.022f, .002f, d));
        c = mulv(c, Vec3(1.01f + .03f*(hue[(size_t)id] - .5f), 1.f, .985f - .03f*(hue[(size_t)id] - .5f)));
        p.c = lerp(j.c, c, in); p.r = lerpf(j.r, p.r - .02f, in);
        p.h = lerpf(j.h, p.h - .0048f*(1 - round) + .0022f*R(4) + (.0030f*R(5)*bx + .0030f*R(6)*by)/w, in);
    });
    gum(sw, seed, 2.5f);
    even(sw, .9f, .85f, .4f, .7f);
}

} } // namespace materials::under
