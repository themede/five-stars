// NySubwayHall.cpp - from the pavement to the turnstiles: the street stairs behind
// their railings, the ticket halls under the crossings, and the long ways down to
// the platforms that do not lie straight below.
#include "NySubwayKit.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <string>

namespace pm { namespace nysub {
using namespace nymesh;
namespace {
constexpr float kFenceTop = 2.30f;                       // the fence of the paid part; a beam above it

std::string streetWords(const Station& t) {              // "20TH STREET"
    if (*t.where) return t.where;
    char s[32];
    ny::streetName(t.street, s, sizeof s);
    std::string u = s;
    for (char& c : u) c = (char)std::toupper((unsigned char)c);
    return u;
}

// A stretch of tiled wall `half` to either side of the panel: skirting, joints, frieze.
void tiling(Kit& k, const Panel& p, float half, float frieze, const Look& l, bool poor) {
    plate(k.mesh(Base, S::Stone, p.o), p, -half, 0, half, 0.20f, 0.014f, l.base);
    plate(k.mesh(Base, S::Plaster, p.o), p, -half, frieze - 0.13f, half, frieze + 0.13f, 0.010f, l.band);
    SimpleMeshData& c = k.mesh(Close, S::Plaster, p.o);
    for (float h : { frieze - 0.155f, frieze + 0.13f }) plate(c, p, -half, h, half, h + 0.025f, 0.014f, l.accent);
    for (float h = 0.55f; h < frieze - 0.2f; h += 0.36f) plate(c, p, -half, h, half, h + 0.007f, 0.004f, l.tile * 0.72f);
    const int n = std::max(1, (int)(2.0f * half / 0.62f));
    for (int i = 0; i < n; ++i) {
        const float x = -half + 2.0f * half * ((float)i + 0.5f) / (float)n;
        if (poor && hash01((uint32_t)(i * 31 + (int)(p.o.x * 7.0f + p.o.z * 3.0f))) < 0.4f) continue;
        plate(c, p, x - 0.07f, frieze - 0.07f, x + 0.07f, frieze + 0.07f, 0.014f, i & 1 ? l.accent : l.tile);
    }
}

// The walls, roof and steps of a stair that goes down through solid ground.
// The roof slopes from (from, high) to the end wall at `end`.
void shaft(Kit& k, const Way& w, const Flight& f, float from, float high, float end, const Look& l, const char* name, bool pair = false) {
    const float d = (float)f.dir, low = f.yBot + 2.75f, wide = f.a1 - f.a0;
    const float s0 = std::min(f.top, end), s1 = std::max(f.top, end);
    const Steps stone{ ink::concrete * 1.15f, ink::concrete * 0.8f, ink::yellow, S::Stone, false };
    stepsDown(k, w, f, stone, f.yBot - 0.3f, pair ? railY(kFifth, end) + kClear + 1.2f : 1e9f);
    k.solid(w, f.a0, f.yBot - 0.3f, std::min(f.foot(), end), f.a1, f.yBot, std::max(f.foot(), end));
    k.box(Shell, S::Pavement, w, f.a0, f.yBot - 0.1f, std::min(f.foot(), end), f.a1, f.yBot, std::max(f.foot(), end), l.floor, Top);
    for (int e : { 0, 1 }) {
        Wall q{ true, e ? f.a1 : f.a0 - 0.3f, 0.3f, s0, s1, f.yBot, high, l.tile, l.tile, e ? 1 : 2, S::Plaster, {} };
        k.wall(w, q);
        handrail(k, w, f, e ? f.a1 - 0.08f : f.a0 + 0.08f, ink::steel);
        // A band of colour that goes down with the steps.
        const float run = f.foot() - f.top, a = e ? f.a1 - 0.012f : f.a0 + 0.012f;
        const Vec3 out = w.across() * (e ? -1.0f : 1.0f);
        const int n = 6;
        for (int i = 0; i < n; ++i) {
            const float u = (float)i / (float)n, v = (float)(i + 1) / (float)n, yu = lerpf(f.yTop, f.yBot, u), yv = lerpf(f.yTop, f.yBot, v), su = f.top + run * u, sv = f.top + run * v;
            for (int j = 0; j < 2; ++j) { const float h = j ? 1.45f : 0.12f, t = j ? 0.18f : 0.10f; facing(k.mesh(Base, S::Plaster, w.p(a, yu, su)), out, w.p(a, yu + h, su), w.p(a, yv + h, sv), w.p(a, yv + h + t, sv), w.p(a, yu + h + t, su), j ? l.band : l.base); }
        }
    }
    const float span = end - from;
    facing(k.mesh(Shell, S::Plaster, w.p(f.a0, high, from)), Vec3(0, -1, 0), w.p(f.a0, high, from), w.p(f.a1, high, from), w.p(f.a1, low, end), w.p(f.a0, low, end), l.ceiling);
    const int lamps = std::max(1, (int)(std::fabs(span) / 5.0f));
    for (int i = 0; i < lamps; ++i) {
        const float u = ((float)i + 0.5f) / (float)lamps, s = from + span * u, y = lerpf(high, low, u) - 0.12f, m = 0.5f * (f.a0 + f.a1);
        block(k.glow(Base, w.p(m, y, s)), w.p(m, y, s), w.across() * (0.32f * wide), Vec3(0, 0.03f, 0), w.along() * 0.07f, ink::tube);
        k.lamp(w.p(m, y - 0.25f, s), Vec3(1.0f, .95f, .84f), 110.0f, 11.0f);
    }
    if (wide > 2.8f) {                                   // the half nearer the wall was a moving stair once
        const float edge = f.a0 > 0 ? f.a0 + 1.15f : f.a1 - 1.15f, far_ = f.a0 > 0 ? f.a0 : f.a1;
        const float rise = (f.yTop - f.yBot) / (float)f.rises;
        for (int i = 1; i < f.rises; ++i) {
            const float s = f.top + d * f.run * (float)(i - 1), y = f.yTop - rise * (float)i;
            for (int j = 0; j < 6; ++j) { const float a = lerpf(edge, far_, ((float)j + 0.5f) / 6.0f); k.box(Close, S::Metal, w, a - 0.055f, y, s, a + 0.055f, y + 0.012f, s + d * (f.run - 0.05f), ink::steel * 0.6f, Top); }
        }
        const int n = 6;
        for (int i = 0; i < n; ++i) {                    // the balustrade between them, a rubber rail on it
            const float u = (float)i / (float)n, v = (float)(i + 1) / (float)n, run = f.foot() - f.top;
            const Vec3 p = w.p(edge, lerpf(f.yTop, f.yBot, u), f.top + run * u), q = w.p(edge, lerpf(f.yTop, f.yBot, v), f.top + run * v), up(0, 1, 0), x = w.across() * 0.09f;
            SimpleMeshData& m = k.mesh(Fine, S::Metal, p);
            for (float e : { -1.0f, 1.0f }) facing(m, x * e, p + x * e - up * 0.2f, q + x * e - up * 0.2f, q + x * e + up * 0.86f, p + x * e + up * 0.86f, ink::steel * 1.2f);
            facing(m, up, p - x + up * 0.86f, q - x + up * 0.86f, q + x + up * 0.86f, p + x + up * 0.86f, ink::black);
            const float lo = std::min(p.y, q.y), hi = std::max(p.y, q.y) + 0.9f;
            const Vec3 c = (p + q) * 0.5f;
            k.out.solid(Vec3(c.x, 0.5f * (lo + hi), c.z), Vec3(std::fabs(x.x) + 0.5f * std::fabs(q.x - p.x), 0.5f * (hi - lo), std::fabs(x.z) + 0.5f * std::fabs(q.z - p.z)), Surface::Metal);
        }
        const Panel p = panelOn(w, false, f.top - d * 0.4f, -f.dir, 0.5f * (edge + far_), f.yTop);
        for (float x : { -0.42f, 0.42f }) bar(k.mesh(Fine, S::Metal, p.o), p.at(x, 0), p.at(x, 1.0f), 0.025f, ink::yellow);
        board(k.mesh(Fine, S::Metal, p.o), p, -0.45f, 0.62f, 0.45f, 0.98f, -0.02f, 0.02f, ink::yellow);
        paintWord(k.mesh(Close, S::Metal, p.o), p, "NOT MOVING", 0, 0.85f, 0.085f, 0.026f, ink::black); paintWord(k.mesh(Close, S::Metal, p.o), p, "PLEASE WALK", 0, 0.72f, 0.075f, 0.026f, ink::black);
    }
    k.room(w, { f.a0, s0, f.a1, s1 }, f.yBot, high, 0.18f, 0.85f, name);
}

int marksHere(int station) {                             // every service one can reach from this hall
    int m = marksOf(stationAt(station)) | (station == 2 ? 2 : 0);
    for (int j = kStations; j < stationCount(); ++j) if (stationAt(j).host == station) m |= marksOf(stationAt(j));
    return m;
}

class Hallway {
public:
    Hallway(Kit& kit, int station) : k(kit), id(station), t(stationAt(station)), l(lookOf(station)), w(hallWay(station)), marks(marksHere(station)), h(hallOf(station)), poor(t.layout == Layout::Ghost) {
        for (const Stair& q : allStairs()) if (q.station == id) mine.push_back(q);
    }
    void run() {
        std::vector<Rect2> holes;
        for (const Flight& f : h.flights) {
            const float e = f.top + (float)f.dir * f.hole;
            if (std::min(f.top, e) < h.s1 && std::max(f.top, e) > h.s0) holes.push_back({ f.a0, std::min(f.top, e), f.a1, std::max(f.top, e) });
        }
        const Rect2 all{ -h.half, h.s0, h.half, h.s1 };
        k.deck(w, all, kSlabLow, kHallY, holes, l.floor * 1.05f, l.ceiling * 0.8f, Top);
        for (float a = -h.half + 1.0f; a < h.half; a += 2.05f) for (float s = h.s0; s < h.s1 - 0.1f; s += 3.0f) {      // joints in the terrazzo
            const float e = std::min(s + 3.0f, h.s1);
            bool open = true;
            for (const Rect2& q : holes) open = open && !(a > q.a0 - 0.1f && a < q.a1 + 0.1f && e > q.s0 && s < q.s1);
            if (open) k.box(Close, S::Pavement, w, a - 0.02f, kHallY, s, a + 0.02f, kHallY + 0.006f, e, l.floor * 0.6f, Top);
            if (open && a + 2.05f < h.half) k.box(Close, S::Pavement, w, a, kHallY, s - 0.02f, a + 2.05f, kHallY + 0.005f, s + 0.02f, l.floor * 0.6f, Top);
        }
        k.deck(w, all, kHallTop, kHallTop + 0.3f, {}, l.ceiling, l.ceiling, Low);
        walls();
        for (const Rect2& q : holes) guard(q);
        structure(holes);
        if (h.gate0 > h.s0) gates(h.gate0, -1);
        if (h.gate1 < h.s1) gates(h.gate1, 1);
        signs();
        k.room(w, all, kHallY, kHallTop, poor ? 0.06f : 0.20f, 0.7f, (std::string(t.name) + " hall").c_str());
        if (behindOf(id).any) for (const Flight& f : h.flights) shaft(k, w, f, f.top + (float)f.dir * f.hole, kSlabLow, behindOf(id).end > 0 ? boxOf(id).s1 : boxOf(id).s0, l, "Stairs to the platforms", behindOf(id).both);
    }

private:
    void walls() {
        const float high = kHallTop;
        std::vector<Gap> gap[4];
        for (const Stair& q : mine) {
            const float foot = q.top + (float)q.dir * kFlight, end = foot + (float)q.dir * (kLand - 0.12f);
            gap[q.side > 0 ? 1 : 0].push_back({ std::min(foot, end), std::max(foot, end), kHallY, kHallY + 2.3f });
        }
        for (int e : { 0, 1 }) for (const Gap& g : hallDoors(id, e ? 1 : -1)) gap[e].push_back(g);        // to other lines
        for (int i = 0; i < 4; ++i) {
            const bool along = i < 2, up = (i & 1) != 0;
            Wall q{ along, along ? (up ? h.half : -h.half - 0.3f) : (up ? h.s1 : h.s0 - 0.3f), 0.3f, along ? h.s0 : -h.half, along ? h.s1 : h.half, kHallY, high, l.tile, l.tile, up ? 1 : 2, S::Plaster, gap[i] };
            k.wall(w, q);
            // Tiling and things to look at, bay by bay, between the openings.
            const float u0 = q.u0, u1 = q.u1;
            const int n = std::max(1, (int)std::lround((u1 - u0) / 3.4f));
            for (int b = 0; b < n; ++b) {
                const float a = lerpf(u0, u1, (float)b / (float)n), e = lerpf(u0, u1, (float)(b + 1) / (float)n);
                float lo = a, hi = e;
                for (const Gap& g : gap[i]) { if (g.u0 > lo && g.u0 < hi && g.u1 >= hi) hi = g.u0; else if (g.u1 > lo && g.u1 < hi && g.u0 <= lo) lo = g.u1; else if (g.u0 <= lo && g.u1 >= hi) hi = lo; else if (g.u0 > lo && g.u1 < hi) { if (g.u0 - lo > hi - g.u1) hi = g.u0; else lo = g.u1; } }
                if (hi - lo < 0.4f) continue;
                const Panel p = panelOn(w, along, up ? (along ? h.half : h.s1) : (along ? -h.half : h.s0), up ? -1 : 1, 0.5f * (lo + hi), kHallY);
                tiling(k, p, 0.5f * (hi - lo), 2.36f, l, poor);
                if (hi - lo > 2.4f) furnish(p, hi - lo, along ? 0.5f * (lo + hi) : (up ? 1e3f : -1e3f), i * 7 + b);
            }
        }
    }
    bool paid(float s) const { return s > h.gate0 && s < h.gate1; }

    void furnish(const Panel& p, float room, float s, int n) {
        if (poor) { if (n % 3 == 0) poster(k, p.moved(0, 0.6f), n + 4); else if (n % 3 == 1) rubble(k, p.at(0, 0, 0.7f), 0.5f, (uint32_t)n * 77u); return; }
        const bool in = std::fabs(s) < 1e3f ? paid(s) : false;
        if (in) { if (n % 2 || room < std::min(3.1f, wordWide(t.name, 0.36f) + 0.9f)) { poster(k, p.moved(-0.65f, 0.62f), n + id * 3); poster(k, p.moved(0.65f, 0.62f), n * 3 + id + 1); } else nameTablet(k, p.moved(0, 1.55f), t.name, l); return; }
        switch ((n + id) % 5) {
        case 0: systemMap(k, p.moved(-0.4f, 0.5f), id); k.place(NyUse::Look, p.at(-0.4f, 0, 0.9f), std::atan2(-p.n.x, -p.n.z), "The subway: five lines, and none of them goes where you are going"); break;
        case 1: machine(k, p.moved(-0.55f, 0), "TOKENS", Vec3(.10f, .22f, .34f)); machine(k, p.moved(0.55f, 0), "SODA", Vec3(.40f, .06f, .05f)); break;
        case 2: poster(k, p.moved(-0.65f, 0.62f), n + id); poster(k, p.moved(0.65f, 0.62f), n + id + 3); break;
        case 3: phone(k, p.moved(-0.45f, 0)); phone(k, p.moved(0.45f, 0)); break;
        default: shutter(p);
        }
    }
    // A shop the size of a cupboard, with its iron down.
    void shutter(const Panel& p) {
        static const char* const trade[4] = { "KEYS CUT", "SHOE REPAIR", "CIGARS", "HATS BLOCKED" };
        SimpleMeshData& m = k.mesh(Fine, S::Metal, p.o);
        board(m, p, -1.05f, 0, 1.05f, 2.02f, 0, 0.05f, ink::steel * 0.55f);
        board(m, p, -1.10f, 1.70f, 1.10f, 2.10f, 0, 0.16f, l.steel);
        paintWord(k.mesh(Fine, S::Plaster, p.o), p, trade[id & 3], 0, 1.90f, 0.20f, 0.165f, ink::white);
        for (int i = 0; i < 14; ++i) plate(k.mesh(Close, S::Metal, p.o), p, -1.0f, 0.08f + 0.115f * (float)i, 1.0f, 0.12f + 0.115f * (float)i, 0.055f, ink::steel * 0.8f);
        k.place(NyUse::Look, p.at(0, 0, 0.8f), std::atan2(-p.n.x, -p.n.z), "Back in five minutes, it says, in faded ink");
    }

    // A railing round a stairwell but at its top.
    void guard(const Rect2& q) {
        const Flight* f = nullptr;
        for (const Flight& x : h.flights) if (std::fabs(x.a0 - q.a0) < 0.01f) if (!f || std::fabs(0.5f * (q.s0 + q.s1) - 0.5f * (x.s0() + x.s1())) < std::fabs(0.5f * (q.s0 + q.s1) - 0.5f * (f->s0() + f->s1()))) f = &x;
        const float far_ = f->dir > 0 ? q.s1 : q.s0;
        for (float a : { q.a0 - 0.04f, q.a1 + 0.04f }) if (std::fabs(a) < h.half - 0.1f) railing(k, w.p(a, kHallY, q.s0), w.p(a, kHallY, q.s1), 1.08f, 0.14f, l.steel, true);
        const float s = far_ + (float)f->dir * 0.04f;
        railing(k, w.p(q.a0, kHallY, s), w.p(q.a1, kHallY, s), 1.08f, 0.14f, l.steel, true);
    }

    void structure(const std::vector<Rect2>& holes) {
        const int n = std::max(1, (int)std::lround((h.s1 - h.s0) / 5.6f));
        for (int i = 1; i < n; ++i) {
            const float s = lerpf(h.s0, h.s1, (float)i / (float)n);
            for (float a : { -h.half, -0.5f * h.half, 0.0f, 0.5f * h.half }) k.box(Base, S::Plaster, w, a, kHallTop - 0.22f, s - 0.16f, a + 0.5f * h.half, kHallTop, s + 0.16f, l.ceiling * 0.8f, Low | S0 | S1);
            for (float a : { -5.4f, 5.4f }) {
                bool blocked = std::fabs(s - h.gate0) < 1.2f || std::fabs(s - h.gate1) < 1.2f || (a < 0 && ((s < h.gate0 && s > h.gate0 - 4.2f) || (s > h.gate1 && s < h.gate1 + 4.2f)));     // nor before the booth
                for (const Rect2& q : holes) blocked = blocked || (a > q.a0 - 0.7f && a < q.a1 + 0.7f && s > q.s0 - 1.6f && s < q.s1 + 1.6f);
                for (const Stair& q : mine) blocked = blocked || ((float)q.side * a > 0 && std::fabs(s - (q.top + (float)q.dir * (kFlight + 0.5f * kLand))) < 0.2f && std::fabs(a) > h.half - 2.0f);
                if (blocked) continue;
                k.box(Base, S::Plaster, w, a - 0.24f, kHallY, s - 0.24f, a + 0.24f, kHallTop, s + 0.24f, l.tile, Round);
                for (float b : { 0.0f, 1.5f }) k.box(Fine, S::Plaster, w, a - 0.252f, kHallY + b, s - 0.252f, a + 0.252f, kHallY + b + 0.2f, s + 0.252f, b > 0 ? l.band : l.base, Whole);
                k.solid(w, a - 0.24f, kHallY, s - 0.24f, a + 0.24f, kHallTop, s + 0.24f);
            }
        }
        for (int i = 0; i < n; ++i) {
            const float s = lerpf(h.s0, h.s1, ((float)i + 0.5f) / (float)n);
            for (float a : { -6.6f, 0.0f, 6.6f }) {
                if (poor && (i + (a > 0)) % 3) continue;
                const Vec3 p = w.p(a, kHallTop - 0.10f, s);
                if (poor) { ball(k.glow(Base, p), p - Vec3(0, 0.2f, 0), Vec3(0.05f, 0.075f, 0.05f), ink::amber, 5, 8); k.lamp(p - Vec3(0, 0.3f, 0), ink::amber, 50.0f, 9.0f); continue; }
                tubeLight(k, p, w.across(), 1.2f, ink::tube);
                if ((i + (a != 0.0f)) % 2 == 0) k.lamp(p - Vec3(0, 0.2f, 0), Vec3(1.0f, .95f, .84f), 130.0f, 12.0f);
            }
        }
    }

    // The line one pays to cross: turnstiles in the middle, a gate somebody has left
    // open beside them, iron bars from there to the walls. `out` is the free side.
    void gates(float s, int out) {
        const float f = (float)out, y = kHallY, pitch = 1.24f, cab = 0.14f;
        const int n = 5;
        const float first = -0.5f * pitch * (float)n;
        for (int i = 0; i <= n; ++i) {
            const float a = first + pitch * (float)i;
            k.box(Fine, S::Metal, w, a - cab, y, s - 0.55f, a + cab, y + 0.96f, s + 0.55f, poor ? ink::wood * 0.6f : ink::steel * 1.2f, Stands);
            k.box(Close, S::Metal, w, a - cab, y + 0.96f, s - 0.5f, a + cab, y + 0.99f, s + 0.5f, ink::black, Stands);
            k.solid(w, a - cab, y, s - 0.55f, a + cab, y + 0.98f, s + 0.55f, Surface::Metal);
            if (i == n) break;
            const Vec3 hub = w.p(a + cab + 0.05f, y + 0.84f, s);
            rod(k.mesh(Fine, S::Metal, hub), hub - w.across() * 0.05f, hub + w.across() * 0.05f, 0.08f, 0.06f, ink::steel, 10);
            for (int j = 0; j < 3; ++j) {                // one arm across, two folded down
                const float q = TWO_PI * (float)j / 3.0f;
                const Vec3 d = normalize(w.across() * 1.1f + (Vec3(0, 1, 0) * std::cos(q) + w.along() * std::sin(q)) * 0.75f);
                const Vec3 dir = j == 0 ? w.across() : normalize(d + Vec3(0, -0.9f, 0));
                rod(k.mesh(Fine, S::Metal, hub), hub, hub + dir * (j == 0 ? 0.62f : 0.42f), 0.018f, 0.018f, ink::steel * 1.4f, 6);
            }
            const Panel p = panelOn(w, false, s + f * 0.56f, out, a, y);
            plate(k.glow(Close, p.o), p, -0.05f, 0.70f, 0.05f, 0.80f, 0.004f, poor ? Vec3(.02f, .02f, .02f) : Vec3(.1f, .8f, .25f));
        }
        const float open0 = -first + cab, open1 = open0 + 1.35f;
        auto bars = [&](float a0, float a1) {
            if (a1 - a0 < 0.2f) return;
            const int m = std::max(1, (int)((a1 - a0) / 0.13f));
            for (int i = 0; i <= m; ++i) { const float a = lerpf(a0, a1, (float)i / (float)m); bar(k.mesh(i % 8 ? Close : Fine, S::Metal, w.p(a, y, s)), w.p(a, y, s), w.p(a, y + kFenceTop, s), i % 8 ? 0.011f : 0.03f, l.steel); }
            for (float b : { 0.08f, 1.05f, kFenceTop }) bar(k.mesh(Fine, S::Metal, w.p(a0, y, s)), w.p(a0, y + b, s), w.p(a1, y + b, s), 0.025f, l.steel);
            k.solid(w, a0, y, s - 0.04f, a1, y + kFenceTop, s + 0.04f, Surface::Metal);
        };
        bars(-h.half, first - cab); bars(open1, h.half);
        // The gate leaf, folded back against the bars, and the beam over all of it.
        const Vec3 g = w.p(open1 + 0.05f, y, s + f * 0.1f);
        for (int i = 0; i <= 8; ++i) bar(k.mesh(Close, S::Metal, g), g + w.along() * (f * 0.14f * (float)i), g + w.along() * (f * 0.14f * (float)i) + Vec3(0, 2.1f, 0), 0.012f, ink::red);
        for (float b : { 0.1f, 1.0f, 2.1f }) bar(k.mesh(Fine, S::Metal, g), g + Vec3(0, b, 0), g + w.along() * (f * 1.12f) + Vec3(0, b, 0), 0.022f, ink::red);
        k.solid(w, open1 + 0.01f, y, s + f * 0.06f, open1 + 0.10f, y + 2.1f, s + f * 1.25f, Surface::Metal);
        k.box(Fine, S::Metal, w, -h.half, y + kFenceTop, s - 0.06f, h.half, y + kFenceTop + 0.12f, s + 0.06f, l.steel, Whole);
        const Panel over = panelOn(w, false, s + f * 0.07f, out, 0, y + kFenceTop + 0.06f);
        if (!poor) hangingSign(k, over.moved(0, -0.18f, 0.12f), t.name, 1, marks, kHallTop);
        booth(first - cab - 3.2f, s + f * 0.35f, out);
    }

    // Where change is made: steel below, thick glass above, a dish worn hollow.
    void booth(float a0, float s, int out) {
        const float f = (float)out, a1 = a0 + 2.7f, e = s + f * 1.9f, y = kHallY, s0 = std::min(s, e), s1 = std::max(s, e);
        const Vec3 skin = poor ? ink::wood * 0.7f : l.steel;
        k.box(Fine, poor ? S::Wood : S::Metal, w, a0, y, s0, a1, y + 1.05f, s1, skin, Round);
        k.box(Fine, S::Metal, w, a0 - 0.08f, y + 2.12f, s0 - 0.08f, a1 + 0.08f, y + 2.42f, s1 + 0.08f, skin * 0.8f, Whole);
        k.solid(w, a0, y, s0, a1, y + 2.4f, s1, Surface::Metal);
        for (float a : { a0 + 0.04f, a1 - 0.04f }) for (float q : { s0 + 0.04f, s1 - 0.04f }) bar(k.mesh(Fine, S::Metal, w.p(a, y, q)), w.p(a, y + 1.05f, q), w.p(a, y + 2.12f, q), 0.04f, skin);
        // Nobody in it can be seen for the light on the glass; a stool, a till, a fan.
        k.box(Fine, S::Metal, w, a0 + 0.06f, y + 1.05f, s0 + 0.06f, a1 - 0.06f, y + 2.12f, s1 - 0.06f, poor ? Vec3(.03f, .03f, .03f) : Vec3(.10f, .13f, .14f), Round);
        const Panel p = panelOn(w, false, e, out, 0.5f * (a0 + a1), y);
        SimpleMeshData& m = k.mesh(Close, S::Metal, p.o);
        board(m, p, -1.0f, 1.00f, 1.0f, 1.05f, 0, 0.26f, ink::steel);
        disc(m, p, 0, 1.45f, 0.10f, 0.012f, ink::brass, 12);
        for (float x : { -0.62f, 0.62f }) line(m, p, x, 1.08f, x, 2.10f, 0.02f, 0.008f, skin);
        for (int i = 0; i < 3; ++i) plate(m, p, 0.72f, 1.2f + 0.22f * (float)i, 0.98f, 1.38f + 0.22f * (float)i, 0.006f, i == 1 ? Vec3(.55f, .50f, .20f) : ink::white);
        if (!poor) plate(k.glow(Fine, p.o), p, -1.2f, 2.17f, 1.2f, 2.37f, 0.085f, Vec3(.75f, .70f, .52f));
        paintWord(k.mesh(Fine, S::Metal, p.o), p, poor ? "CLOSED" : "CHANGE - TOKENS", 0, 2.27f, 0.13f, 0.092f, poor ? ink::brass : ink::black);
        k.place(NyUse::Look, p.at(0, 0, 0.8f), std::atan2(-p.n.x, -p.n.z), poor ? "The clerk went home in the thirties" : "No bills over twenty. No questions after ten.");
    }

    void signs() {
        if (poor) return;
        for (const Flight& f : h.flights) {
            const float m = 0.5f * (f.a0 + f.a1), s = f.top - (float)f.dir * 0.25f;
            const char* to = t.shuttle ? "TO TERMINAL" : t.layout == Layout::Island || id == 9 ? "ALL TRAINS" : m > 0 ? "UPTOWN" : "DOWNTOWN";
            hangingSign(k, panelOn(w, false, s, -f.dir, m, kHallY + 2.42f), to, 3, marksOf(t), kHallTop);
        }
        for (const Stair& q : mine) {                    // which corner one comes up at
            const float m = q.top + (float)q.dir * (kFlight + 0.5f * kLand), a = (float)q.side * (h.half - 0.5f);
            const std::string corner = streetWords(t) + (t.shuttle ? (q.side > 0 ? " NORTH" : " SOUTH") : q.dir > 0 ? (q.side > 0 ? " NE" : " NW") : (q.side > 0 ? " SE" : " SW"));
            hangingSign(k, panelOn(w, true, a, -q.side, m, kHallY + 2.45f), corner.c_str(), 1, 0, kHallTop);
        }
        if (id == 2) hangingSign(k, panelOn(w, true, h.half - 0.5f, -1, kShuttleZ - 3.8f, kHallY + 2.45f), "SHUTTLE", 1, 2, kHallTop);
        for (int j = kStations; j < stationCount(); ++j) {                           // and the way to a deep line
            const Station& u = stationAt(j);
            if (u.layout != Layout::Deep || (u.host < 0 ? j : u.host) != id) continue;
            const float s = lineOf(u.line).o.z + middle(u.line, u.mid);
            hangingSign(k, panelOn(w, true, (float)-u.end * (h.half - 0.5f), u.end, s, kHallY + 2.45f), u.line == kCrosstown ? "CROSSTOWN - KINGS" : "NORTHERN - QUEENS", 1, marksOf(u), kHallTop);
        }
    }

    Kit& k;
    const int id;
    const Station& t;
    const Look& l;
    const Way w;
    const Hall h;
    const int marks;
    const bool poor;
    std::vector<Stair> mine;
};
}

void layHall(Kit& k, int station) { if (hallOf(station).any) Hallway(k, station).run(); }

// A stair in the pavement. The hall's own wall is its inner one; the other, the end
// and the cover over the last landing are here, and all that stands round the hole.
void layStair(Kit& k, const Stair& q) {
    const Station& t = stationAt(q.station);
    const Look& l = lookOf(q.station);
    const Way w = hallWay(q.station);
    const bool poor = t.layout == Layout::Ghost;
    const float e = (float)q.side, d = (float)q.dir, in = e * q.a0, out = e * q.a1, lo = std::min(in, out), hi = std::max(in, out);
    const float foot = q.top + d * kFlight, end = foot + d * kLand;
    k.out.cuts.push_back(q.hole);
    const Flight f{ lo, hi, q.top, 0.0f, kHallY, kTread, kFlight, q.dir, kStreetRises };
    const Steps look{ ink::concrete * (poor ? 0.7f : 1.1f), ink::concrete * 0.75f, poor ? ink::soot : ink::yellow, S::Stone, false };
    stepsDown(k, w, f, look, kHallY - 0.3f);
    for (float a : { lo + 0.07f, hi - 0.07f }) handrail(k, w, f, a, ink::steel);

    // The well: outer wall, inner wall above the hall's, the end, the cover.
    Wall outer{ true, e > 0 ? hi : lo - 0.25f, 0.25f, std::min(q.top, end), std::max(q.top, end), kHallY, 0.0f, l.tile, l.tile, e > 0 ? 1 : 2, S::Plaster, {} };
    Wall inner = outer;
    inner.at = e > 0 ? lo - 0.02f : hi; inner.thick = 0.02f; inner.faces = e > 0 ? 2 : 1; inner.solid = false;
    inner.gaps = { { std::min(foot, end - d * 0.12f), std::max(foot, end - d * 0.12f), kHallY, kHallY + 2.3f } };
    for (Wall* v : { &outer, &inner }) {                 // up to the street over the steps, to the ceiling past them
        Wall past = *v;
        v->u0 = std::min(q.top, foot); v->u1 = std::max(q.top, foot);
        past.u0 = std::min(foot, end); past.u1 = std::max(foot, end); past.y1 = kHallTop;
        k.wall(w, *v); k.wall(w, past);
    }
    k.solid(w, in - e * 0.32f, kHallTop, std::min(q.top, foot), in, 0.0f, std::max(q.top, foot));
    Wall last{ false, d > 0 ? end : end - 0.25f, 0.25f, lo - 0.3f, hi, kHallY, kHallTop, l.tile, l.tile, d > 0 ? 1 : 2, S::Plaster, {} };
    k.wall(w, last);
    const Rect2 sill{ e > 0 ? lo - 0.32f : lo, std::min(foot, end), e > 0 ? hi : hi + 0.32f, std::max(foot, end) };     // through the hall's wall
    k.deck(w, sill, kHallY - 0.3f, kHallY, {}, l.floor, l.floor, Top);
    k.deck(w, { lo, std::min(foot, end), hi, std::max(foot, end) }, kHallTop, kHallTop + 0.3f, {}, l.ceiling, l.ceiling, Low);
    const Panel lintel = panelOn(w, false, foot, -q.dir, 0.5f * (lo + hi), kHallTop);
    plate(k.mesh(Base, S::Plaster, lintel.o), lintel, -0.74f, 0, 0.74f, -kHallTop, 0, l.tile);
    plate(k.mesh(Fine, S::Plaster, lintel.o), lintel, -0.74f, 0.05f, 0.74f, 0.35f, 0.012f, l.band);
    tileWord(k.mesh(Fine, S::Plaster, lintel.o), lintel, streetWords(t).c_str(), 0, 0.20f, 0.15f, 0.018f, ink::white);
    for (float a : { lo + 0.012f, hi - 0.012f }) {       // a band down each side with the steps
        const Vec3 o = w.across() * (a < 0.5f * (lo + hi) ? 1.0f : -1.0f);
        facing(k.mesh(Fine, S::Plaster, w.p(a, -1, q.top)), o, w.p(a, 0.0f - 0.45f, q.top + d * 0.8f), w.p(a, kHallY + 1.35f, foot), w.p(a, kHallY + 1.55f, foot), w.p(a, -0.25f, q.top + d * 0.8f), l.band);
    }
    const Vec3 lamp = w.p(0.5f * (lo + hi), kHallTop - 0.08f, foot + d * 0.9f);
    if (poor) { ball(k.glow(Fine, lamp), lamp - Vec3(0, 0.1f, 0), Vec3(0.05f, 0.07f, 0.05f), ink::amber, 5, 8); k.lamp(lamp - Vec3(0, 0.2f, 0), ink::amber, 40.0f, 8.0f); }
    else { tubeLight(k, lamp, w.across(), 0.45f, ink::tube); k.lamp(lamp - Vec3(0, 0.2f, 0), Vec3(1.0f, .95f, .84f), 110.0f, 10.0f); }
    k.room(w, { lo, std::min(foot, end), hi, std::max(foot, end) }, kHallY, kHallTop, 0.35f, 0.5f, "Subway stairs");

    // ---- on the pavement ---------------------------------------------------------------
    const Vec3 paint_ = poor ? ink::rust * 0.7f : Vec3(.025f, .12f, .065f), up(0, 1, 0);
    const float r0 = lo - 0.05f, r1 = hi + 0.05f;
    for (float a : { r0, r1 }) {
        k.box(Base, S::Stone, w, a - 0.05f, 0.0f, q.top, a + 0.05f, 0.15f, foot, ink::concrete * 1.3f, Stands);
        railing(k, w.p(a, 0.12f, q.top), w.p(a, 0.12f, foot + d * 0.05f), 0.98f, 0.13f, paint_, false);
        k.solid(w, a - 0.05f, 0.0f, std::min(q.top, foot), a + 0.05f, 1.1f, std::max(q.top, foot + d * 0.1f), Surface::Metal);
    }
    k.box(Base, S::Stone, w, r0, 0.0f, foot, r1, 0.15f, foot + d * 0.10f, ink::concrete * 1.3f, Stands);
    railing(k, w.p(r0, 0.12f, foot + d * 0.05f), w.p(r1, 0.12f, foot + d * 0.05f), 0.98f, 0.13f, paint_, false);
    k.solid(w, r0, 0.0f, foot, r1, 1.1f, foot + d * 0.10f, Surface::Metal);
    k.box(Close, S::Plaster, w, lo, 0.0f, q.top - d * 0.28f, hi, 0.012f, q.top - d * 0.02f, ink::yellow * (poor ? 0.4f : 1.0f), Top);

    // Two posts at the mouth. Green globes: there is a booth down there; red: only a gate.
    const bool red = q.dir > 0 && (t.corners & 3) != 0;
    for (float a : { r0, r1 }) {
        const Vec3 p = w.p(a, 0, q.top - d * 0.02f);
        lathe(k.mesh(Base, S::Metal, p), p, { { 0.10f, 0.0f }, { 0.10f, 0.24f }, { 0.06f, 0.34f }, { 0.048f, 1.2f }, { 0.048f, 2.5f }, { 0.085f, 2.56f }, { 0.05f, 2.64f } }, paint_, 8);
        if (poor) { if (a < 0.5f * (r0 + r1)) ball(k.mesh(Fine, S::Metal, p), p + up * 2.80f, Vec3(0.17f, 0.17f, 0.17f), Vec3(.10f, .12f, .11f), 5, 10); continue; }
        ball(k.glow(Base, p), p + up * 2.81f, Vec3(0.19f, 0.19f, 0.19f), red ? Vec3(1.0f, .10f, .06f) : Vec3(.12f, .85f, .35f), 7, 12);
        for (float h : { 2.81f }) rod(k.mesh(Close, S::Metal, p), p + up * (h - 0.015f), p + up * (h + 0.015f), 0.196f, 0.196f, paint_, 12);
    }
    if (!poor) k.lamp(w.p(0.5f * (lo + hi), 2.5f, q.top), red ? Vec3(1.0f, .45f, .35f) : Vec3(.55f, 1.0f, .65f), 45.0f, 7.0f);
    const Panel mouth = panelOn(w, false, q.top - d * 0.02f, -q.dir, 0.5f * (lo + hi), 2.24f);
    for (int s = 0; s < 2; ++s) {
        const Panel p = s ? Panel{ mouth.o - mouth.n * 0.05f, -mouth.r, -mouth.n } : mouth;
        SimpleMeshData& m = k.mesh(Base, S::Metal, p.o);
        plate(m, p, -0.72f, -0.15f, 0.72f, 0.17f, 0, poor ? ink::rust : ink::black);
        paintWord(k.mesh(Fine, S::Metal, p.o), p, "SUBWAY", 0, 0, 0.19f, 0.008f, poor ? ink::white * 0.35f : ink::white);
    }
    for (float y : { -0.15f, 0.17f }) facing(k.mesh(Base, S::Metal, mouth.o), up * y, mouth.at(-0.72f, y, 0), mouth.at(0.72f, y, 0), mouth.at(0.72f, y, -0.05f), mouth.at(-0.72f, y, -0.05f), ink::dark);
    // Along the railing, for those who walk past: the station and its lines.
    const Panel side = panelOn(w, true, e > 0 ? r0 - 0.045f : r1 + 0.045f, -q.side, 0.5f * (q.top + foot), 0.74f);
    if (poor) {
        for (int i = 0; i < 9; ++i) {                    // hoarding, one sheet of it gone at the mouth
            const float x = -2.7f + 0.6f * (float)i, tip = 1.25f + 0.25f * hash01((uint32_t)i * 7u);
            board(k.mesh(Base, S::Wood, side.o), side, x, -0.72f, x + 0.56f, tip, 0, 0.02f, Vec3(.32f, .24f, .15f) * (0.7f + 0.5f * hash01((uint32_t)i * 11u)));
        }
        poster(k, side.moved(-1.2f, -0.45f, 0.025f), 6); poster(k, side.moved(0.1f, -0.45f, 0.025f), 6);
        paintWord(k.mesh(Fine, S::Plaster, side.o), side, "CLOSED", 1.65f, 0.15f, 0.30f, 0.03f, ink::red, 0.9f);
        k.box(Fine, S::Metal, w, lo, 0.95f, q.top - d * 0.05f, 0.5f * (lo + hi) - 0.35f, 1.0f, q.top, ink::rust, Whole);
        return;
    }
    const int marks = marksHere(q.station);
    int count = 0;
    for (int i = 0; i < (int)services().size(); ++i) count += (marks >> i) & 1;
    const float wide = wordWide(t.name, 0.19f) + 0.45f + 0.30f * (float)count;
    board(k.mesh(Base, S::Metal, side.o), side, -0.5f * wide, -0.21f, 0.5f * wide, 0.21f, 0, 0.03f, ink::black);
    SimpleMeshData& m = k.mesh(Fine, S::Metal, side.o);
    plate(m, side, -0.5f * wide, 0.155f, 0.5f * wide, 0.175f, 0.035f, ink::white);
    float x = -0.5f * wide + 0.22f;
    for (int i = 0; i < (int)services().size(); ++i) if (marks & (1 << i)) { bullet(m, side, i, x, -0.03f, 0.13f, 0.036f); x += 0.30f; }
    paintWord(m, side, t.name, x - 0.10f + 0.5f * wordWide(t.name, 0.19f), -0.03f, 0.19f, 0.037f, ink::white);
}

// From the hall under 20th Street east, along a passage and down to the shuttle.
void layTransfer(Kit& k) {
    const Way w = wayOf(kShuttleLine);
    const Look& l = lookOf(6);
    const Hall h = hallOf(6);
    const Flight& f = h.flights[0];
    const float s0 = kX + kHallHalf + 0.3f, high = kHallY + 2.5f;
    Chamber c{ { f.a0, s0, f.a1, f.top }, kHallY, high, l.tile, l.floor, l.ceiling };
    c.walls = A0 | A1;
    chamber(k, w, c);
    k.deck(w, { f.a0, s0 - 0.3f, f.a1, s0 }, kHallY - 0.3f, kHallY, {}, l.floor, l.floor, Top);         // the sill of the hall's wall
    for (int e : { 0, 1 }) {
        const Panel p = panelOn(w, true, e ? f.a1 : f.a0, e ? -1 : 1, 0.5f * (s0 + f.top), kHallY);
        tiling(k, p, 0.5f * (f.top - s0), 2.2f, l, false);
        poster(k, p.moved(0.0f, 0.55f), 3 + 4 * e);
    }
    shaft(k, w, f, f.top, high, boxOf(6).s0, l, "Stairs to the shuttle");
    const Vec3 p = w.p(0.5f * (f.a0 + f.a1), high - 0.10f, 0.5f * (s0 + f.top));
    tubeLight(k, p, w.along(), 1.0f, ink::tube);
    k.lamp(p - Vec3(0, 0.2f, 0), Vec3(1.0f, .95f, .84f), 120.0f, 11.0f);
    k.room(w, c.r, kHallY, high, 0.2f, 0.75f, "Passage to the shuttle");
}

}} // namespace pm::nysub
