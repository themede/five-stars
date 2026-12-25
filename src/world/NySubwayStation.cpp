// NySubwayStation.cpp - a station below its ticket hall: platforms with a painted
// edge, tiled walls with a frieze and the name in mosaic, columns, lights, benches,
// and at the end of each platform a gate and seven steps down to the track.
#include "NySubwayKit.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace pm { namespace nysub {
using namespace nymesh;
namespace {
constexpr float kBay = 4.96f;

class Builder {
public:
    Builder(Kit& kit, int station) : k(kit), id(station), t(stationAt(station)), l(lookOf(station)), w(wayOf(t.line)), marks(marksOf(t)), y(t.platformY()),
        ghost(t.layout == Layout::Ghost), vault(t.layout == Layout::Vault), box(boxOf(station)), hall(hallOf(station)), plats(platformsOf(station)), behind(behindOf(station)) {}

    void run() {
        shell();
        for (size_t i = 0; i < plats.size(); ++i) platform(plats[i], (int)i);
        flights();
        const int bays = (int)std::lround(2.0f * t.half / kBay);
        for (int i = 0; i < bays; ++i) {
            const float s = t.mid - t.half + kBay * ((float)i + 0.5f);
            for (int side : { -1, 1 }) wallBay(side, s, i);
            overhead(s, i);
        }
        for (int i = 0; i <= bays; ++i) joint(t.mid - t.half + kBay * (float)i, i);
        signs();
        if (ghost) { if (id == 3) decay(); else unfinished(); }
        char name[32];
        std::snprintf(name, sizeof name, "%s", t.name);
        k.room(w, box, t.rail - 0.4f, vault ? y + 7.4f : kSlabLow, ghost ? 0.05f : vault ? 0.22f : 0.20f, 0.85f, name);
        k.out.labels.push_back({ t.name, w.p(0, 0, crossing(t)), 2 });
    }

private:
    // ---- walls, roof and the bed of the track ------------------------------------
    void shell() {
        const float bed = t.rail - 0.30f, top = vault ? y + 2.1f : kSlabLow;
        for (int e : { 0, 1 }) {
            Wall q{ true, e ? box.a1 : box.a0 - 0.3f, 0.3f, box.s0, box.s1, bed, top, l.tile, l.tile, e ? 1 : 2, S::Plaster, {} };
            k.wall(w, q);
        }
        k.deck(w, box, bed - 0.3f, bed, {}, ink::soot * 0.9f, ink::soot, Top, S::Stone, false);
        k.solid(w, box.a0 - 0.3f, bed - 0.3f, box.s0, box.a1 + 0.3f, t.rail - kBed, box.s1);
        std::vector<Rect2> holes;
        for (const Flight& f : hall.flights) { const float e = f.top + (float)f.dir * f.hole; holes.push_back({ f.a0, std::min(f.top, e), f.a1, std::max(f.top, e) }); }
        if (vault) layVault(k, id);
        else {
            k.deck(w, box, kSlabLow, kSlabLow + 0.01f, behind.any ? std::vector<Rect2>{} : holes, l.ceiling, l.ceiling, Low, S::Plaster, false);
            // The hall's own floor is the roof where there is a hall.
            const float h0 = hall.any ? hall.s0 : box.s1, h1 = hall.any ? hall.s1 : box.s1;
            if (h0 > box.s0) k.solid(w, box.a0, kSlabLow, box.s0, box.a1, kSlabLow + 0.3f, std::min(h0, box.s1));
            if (h1 < box.s1) k.solid(w, box.a0, kSlabLow, std::max(h1, box.s0), box.a1, kSlabLow + 0.3f, box.s1);
        }
        for (int e : { 0, 1 }) {                         // the end walls, with the tunnel's mouth
            const std::vector<int> on = onLine(t.line);
            const bool closed = id == (e == 0 ? on.front() : on.back());
            const float s = e ? box.s1 : box.s0, c = middle(t.line, s), r = reach(t.line, s);
            Wall q{ false, e ? s : s - 0.3f, 0.3f, box.a0, box.a1, bed, top, l.tile * 0.8f, l.tile * 0.8f, 3, S::Plaster, {} };
            if (!closed) q.gaps.push_back({ std::max(c - r, box.a0), std::min(c + r, box.a1), bed, std::min(t.rail + kClear, top) });
            if (behind.any && (behind.end > 0) == (e == 1)) {
                q.gaps.push_back({ behind.a0, behind.a1, y, std::min(y + 2.75f, top) });
                if (behind.both) q.gaps.push_back({ -behind.a1, -behind.a0, y, std::min(y + 2.75f, top) });
            }
            k.wall(w, q);
            if (closed) continue;
            const Panel p = panelOn(w, false, s, e ? -1 : 1, c, t.rail);          // stripes round the mouth
            for (float x : { -r, r }) if (t.layout != Layout::Island && t.layout != Layout::Express) for (int i = 0; i < 8; ++i) plate(k.mesh(Fine, S::Metal, p.o), p, x > 0 ? x : x - 0.22f, 0.5f * (float)i, x > 0 ? x + 0.22f : x, 0.5f * (float)i + 0.5f, 0.012f, i & 1 ? ink::yellow : ink::black);
        }
    }

    // ---- a platform -----------------------------------------------------------------
    void platform(const Platform& p, int index) {
        const Rect2& r = p.r;
        const int n = (int)std::ceil((r.s1 - r.s0) / kBay);
        for (int i = 0; i < n; ++i) {
            const float s0 = lerpf(r.s0, r.s1, (float)i / (float)n), s1 = lerpf(r.s0, r.s1, (float)(i + 1) / (float)n);
            k.box(Shell, S::Pavement, w, r.a0, y - 0.2f, s0, r.a1, y, s1, l.floor, Top);
            for (int e : { 0, 1 }) {
                if (!(p.edges & (1 << e))) continue;
                const float a = e ? r.a1 : r.a0, in = e ? -1.0f : 1.0f;
                // The lip hangs over; under it the wall stands back, black with brake dust.
                k.box(Shell, S::Stone, w, a, y - 0.22f, s0, a + in * 0.35f, y, s1, ink::concrete, (e ? A1 : A0) | Low);
                k.box(Shell, S::Stone, w, a + in * 0.35f, t.rail - 0.3f, s0, a + in * 0.40f, y - 0.22f, s1, ink::soot, e ? A1 : A0);
                k.box(Base, S::Plaster, w, a + in * 0.03f, y, s0, a + in * 0.62f, y + 0.012f, s1, ghost ? ink::yellow * 0.35f : ink::yellow, Top);
                if (!ghost) for (float s = s0 + 0.12f; s < s1; s += 0.31f) for (float d : { 0.18f, 0.33f, 0.48f }) k.box(Close, S::Plaster, w, a + in * (d - 0.045f), y, s, a + in * (d + 0.045f), y + 0.022f, s + 0.09f, ink::yellow * 1.15f, Top);
            }
            // The floor's own joints: a dark square to every bay, a border along it.
            const float m = 0.5f * (r.a0 + r.a1);
            for (float d : { -0.9f, 0.9f }) k.box(Close, S::Pavement, w, m + d - 0.03f, y, s0, m + d + 0.03f, y + 0.008f, s1, l.floor * 0.55f, Top);
            k.box(Close, S::Pavement, w, r.a0 + 0.7f, y, s0 - 0.03f, r.a1 - 0.7f, y + 0.006f, s0 + 0.03f, l.floor * 0.55f, Top);
        }
        k.solid(w, r.a0, t.rail - 0.6f, r.s0, r.a1, y, r.s1);
        // The two ends: a face, a gate, and in some of them the steps to the track.
        for (int e : { -1, 1 }) {
            if (behind.any && behind.end == e) continue;
            const float s = e > 0 ? r.s1 : r.s0, f = (float)e;
            k.box(Base, S::Stone, w, r.a0, t.rail - 0.3f, s, r.a1, y, s, ink::concrete * 0.8f, e > 0 ? S1 : S0);
            const bool steps = t.layout == Layout::Island || t.layout == Layout::Express || t.layout == Layout::Vault || t.layout == Layout::Single || (index == 1) == (e > 0);
            float a0 = 0.0f, a1 = 0.0f;
            if (steps) {
                if (p.edges == 3) { a0 = 0.5f * (r.a0 + r.a1) - 0.6f; a1 = a0 + 1.2f; }
                else if (p.edges == 1) { a0 = r.a0 + 0.55f; a1 = a0 + 1.15f; }
                else { a1 = r.a1 - 0.55f; a0 = a1 - 1.15f; }
                const Flight down{ a0, a1, s, y, t.rail - kBed, kTread, 0, e, 7 };
                const Steps stone{ ink::concrete, ink::concrete * 0.7f, ink::yellow * 0.8f, S::Stone, false };
                stepsDown(k, w, down, stone, t.rail - 0.6f);
                for (float a : { a0, a1 }) {
                    handrail(k, w, down, a, ink::steel);
                    k.box(Fine, S::Stone, w, a, t.rail - 0.3f, s, a, y - 0.6f, s + f * 1.4f, ink::concrete * 0.7f, A0 | A1);
                }
            }
            auto fence = [&](float from, float to) {
                if (to - from < 0.45f) return;
                railing(k, w.p(from, y, s - f * 0.12f), w.p(to, y, s - f * 0.12f), 1.1f, 0.16f, ink::yellow * 0.8f, true);
            };
            const float lo = r.a0 + (p.edges & 1 ? 0.12f : 0.0f), hi = r.a1 - (p.edges & 2 ? 0.12f : 0.0f);
            if (steps) { fence(lo, a0 - 0.05f); fence(a1 + 0.05f, hi); }
            else fence(lo, hi);
            const Panel q = panelOn(w, false, s - f * 0.17f, -e, steps ? (std::fabs(a0 - lo) > std::fabs(hi - a1) ? 0.5f * (lo + a0) : 0.5f * (hi + a1)) : 0.5f * (lo + hi), y + 0.72f);
            board(k.mesh(Fine, S::Metal, q.o), q, -0.42f, -0.17f, 0.42f, 0.17f, 0, 0.015f, ink::red);
            paintWord(k.mesh(Close, S::Metal, q.o), q, "STAFF ONLY", 0, 0, 0.10f, 0.02f, ink::white);
        }
    }

    bool onFlight(float a0, float s0, float a1, float s1) const {
        if (behind.any) return false;
        for (const Flight& f : hall.flights) if (a0 < f.a1 + 0.1f && a1 > f.a0 - 0.1f && s0 < f.s1() + 0.1f && s1 > f.s0() - 0.1f) return true;
        return false;
    }

    // The stairs that come down through the ceiling, boxed in with tile.
    void flights() {
        if (behind.any) return;
        for (const Flight& f : hall.flights) {
            const Steps look{ ink::concrete * (ghost ? 0.7f : 1.15f), ink::concrete * 0.8f, ghost ? ink::soot : ink::yellow, S::Stone, false };
            stepsDown(k, w, f, look, y);
            const float d = (float)f.dir, rise = (f.yTop - f.yBot) / (float)f.rises;
            for (int e : { 0, 1 }) {
                const float a = e ? f.a1 : f.a0;
                handrail(k, w, f, a + (e ? -0.07f : 0.07f), ink::steel);
                if (std::fabs(std::fabs(a) - t.wall) < 0.05f) continue;
                const Vec3 out = w.across() * (e ? 1.0f : -1.0f);
                for (int i = 1; i < f.rises; ++i) {      // the flank: a strip under each step, and a stepped string
                    const float s = f.top + d * f.run * (float)(i - 1), n = s + d * f.run, h = f.yTop - rise * (float)i;
                    const float at = a + (e ? 0.02f : -0.02f);
                    facing(k.mesh(Base, S::Plaster, w.p(a, h, s)), out, w.p(at, y, s), w.p(at, y, n), w.p(at, h + 0.05f, n), w.p(at, h + 0.05f, s), l.tile * 0.92f);
                    facing(k.mesh(Fine, S::Plaster, w.p(a, h, s)), out, w.p(at + (e ? 0.01f : -0.01f), h - 0.22f, s), w.p(at + (e ? 0.01f : -0.01f), h - 0.22f, n), w.p(at + (e ? 0.01f : -0.01f), h + 0.05f, n), w.p(at + (e ? 0.01f : -0.01f), h + 0.05f, s), l.band);
                }
                const Vec3 p = w.p(a, f.yTop, f.top), q = w.p(a, f.yBot, f.top + d * f.run * (float)(f.rises - 1));
                // A railing down the open side, where the ceiling leaves room for one.
                for (int i = 0; i < 9; ++i) {
                    const Vec3 u = lerp(p, q, (float)i / 9.0f), v = lerp(p, q, (float)(i + 1) / 9.0f);
                    bar(k.mesh(Fine, S::Metal, u), v, v + Vec3(0, 0.95f, 0), 0.02f, l.steel);
                    bar(k.mesh(Fine, S::Metal, u), u + Vec3(0, 0.55f, 0), v + Vec3(0, 0.55f, 0), 0.012f, l.steel);
                }
            }
            // The end wall behind the top step, down to the platform.
            k.box(Base, S::Plaster, w, f.a0 - 0.02f, y, f.top - d * 0.15f, f.a1 + 0.02f, kSlabLow, f.top, l.tile * 0.92f, Round);
            k.solid(w, f.a0, y, f.top - d * 0.15f, f.a1, kHallY - 0.01f, f.top);
            const Panel p = panelOn(w, false, f.top - d * 0.15f, -f.dir, 0.5f * (f.a0 + f.a1), y);
            if (!ghost) poster(k, p.moved(0, 0.85f), id + f.dir + 2);
        }
    }

    // ---- one bay of a wall --------------------------------------------------------
    void wallBay(int side, float s, int i) {
        const float at = side > 0 ? box.a1 : box.a0;
        const Panel p = panelOn(w, true, at, -side, s, y);
        bool platformHere = false;
        for (const Platform& q : plats) platformHere = platformHere || std::fabs((side > 0 ? q.r.a1 : q.r.a0) - at) < 0.05f;
        const bool stair = platformHere && onFlight(at - 0.5f, s - 0.5f * kBay, at + 0.5f, s + 0.5f * kBay);
        const float half = 0.5f * kBay, frieze = vault ? 1.86f : 2.62f, eye = vault ? 1.18f : 1.86f;
        const Vec3 at0 = p.o;
        plate(k.mesh(Base, S::Plaster, at0), p, -half, frieze - 0.17f, half, frieze + 0.17f, 0.012f, l.band);
        plate(k.mesh(Base, S::Stone, at0), p, -half, platformHere ? 0.0f : -1.35f, half, platformHere ? 0.24f : -0.2f, 0.02f, platformHere ? l.base : ink::soot);
        SimpleMeshData& c = k.mesh(Close, S::Plaster, at0);
        for (int j = 0; j < 9; ++j) {                    // lozenges and dots along the frieze
            const float x = -half + kBay * ((float)j + 0.5f) / 9.0f, r = 0.11f;
            if (ghost && hash01((uint32_t)(i * 97 + j * 7 + side)) < 0.35f) continue;
            facing(c, p.n, p.at(x - r, frieze, 0.018f), p.at(x, frieze - r, 0.018f), p.at(x + r, frieze, 0.018f), p.at(x, frieze + r, 0.018f), l.accent);
            plate(c, p, x + 0.245f, frieze - 0.03f, x + 0.305f, frieze + 0.03f, 0.018f, ink::white * (ghost ? 0.5f : 1.0f));
        }
        for (float h : { frieze - 0.205f, frieze + 0.175f }) plate(c, p, -half, h, half, h + 0.03f, 0.016f, l.accent);
        for (float h = platformHere ? 0.62f : 0.3f; h < frieze - 0.3f; h += 0.38f) plate(c, p, -half, h, half, h + 0.007f, 0.004f, l.tile * 0.72f);
        if (ghost) {                                     // where the tiles have come off
            const float x = -1.8f + 3.0f * hash01((uint32_t)(i * 13 + side)), h = 0.5f + 1.2f * hash01((uint32_t)(i * 17 + side)), r = 0.25f + 0.5f * hash01((uint32_t)(i * 19 + side));
            for (int j = 0; j < 5; ++j) { const float d = r * (0.4f + 0.6f * hash01((uint32_t)(i * 5 + j))); plate(k.mesh(Fine, S::Plaster, at0), p, x - d, h + 0.16f * (float)j, x + d * 0.8f, h + 0.16f * (float)j + 0.16f, 0.010f, Vec3(.17f, .14f, .115f)); }
        }
        if (stair) return;
        // What hangs in it: the name in every third, posters and benches between.
        const int turn = (i + (side > 0 ? 1 : 0)) % 6;
        const bool deepWall = platformHere;
        if (turn % 3 == 0) { nameTablet(k, p.moved(0, eye), t.name, l); return; }
        if (ghost) { if (turn == 1) poster(k, p.moved(0.6f, 0.75f), i * 3 + side); return; }
        if (vault) { if (turn & 1) seat(p, i); return; }
        if (turn == 1) { poster(k, p.moved(-1.0f, 0.62f), i + side + id); poster(k, p.moved(1.0f, 0.62f), i * 3 + id + 2); }
        else if (turn == 2) { if (deepWall) { nameBoard(k, p.moved(0, 1.75f), t.name, t.line == kFifth ? 0 : t.shuttle ? 1 : 2, 1.9f); seat(p, i); } else poster(k, p.moved(0, 0.62f), i + 5); }
        else if (turn == 4) { if (deepWall) systemMap(k, p.moved(-0.8f, 0.62f), id); else poster(k, p.moved(-0.8f, 0.62f), i + 1); poster(k, p.moved(0.9f, 0.62f), i + id); }
        else if (deepWall) { phone(k, p.moved(-1.3f, 0)); if (i % 4 == 1) machine(k, p.moved(0.9f, 0), "CANDY", l.steel); else litterBin(k, p.at(0.5f, 0, 0.36f), l.steel); }
    }
    void seat(const Panel& p, int i) { bench(k, p.at(0, 0, 0.27f), p.n, ink::wood * 1.2f, i % 4 == 1); }

    // ---- between two bays: a pilaster, a girder, a column ---------------------------
    void joint(float s, int i) {
        const float top = vault ? 1.7f : kSlabLow - y - 0.02f;
        for (int side : { -1, 1 }) {
            const float at = side > 0 ? box.a1 : box.a0;
            const Panel p = panelOn(w, true, at, -side, clampf(s, box.s0 + 0.2f, box.s1 - 0.2f), y);
            board(k.mesh(Fine, S::Plaster, p.o), p, -0.17f, 0, 0.17f, top, 0, 0.045f, l.band * 0.8f + l.tile * 0.2f);
            plate(k.mesh(Close, S::Plaster, p.o), p, -0.10f, 0.9f, 0.10f, top - 0.6f, 0.05f, l.tile);
        }
        if (vault) return;
        const Vec3 paint_ = ghost ? l.steel * (0.7f + 0.6f * hash01((uint32_t)i * 5u)) : l.steel * 0.75f + l.ceiling * 0.25f;
        for (float a = box.a0; a < box.a1 - 0.1f; ) {    // the girder, broken where a stair comes through
            float b = std::min(a + 6.0f, box.a1);
            if (!onFlight(a, s - 0.2f, b, s + 0.2f)) k.box(Base, S::Metal, w, a, kSlabLow - 0.30f, s - 0.14f, b, kSlabLow, s + 0.14f, paint_, Low | S0 | S1);
            else for (const Flight& f : hall.flights) {
                if (!(s > f.s0() - 0.3f && s < f.s1() + 0.3f)) continue;
                if (f.a0 > a) k.box(Base, S::Metal, w, a, kSlabLow - 0.30f, s - 0.14f, std::min(b, f.a0 - 0.05f), kSlabLow, s + 0.14f, paint_, Low | S0 | S1);
                if (f.a1 < b) k.box(Base, S::Metal, w, std::max(a, f.a1 + 0.05f), kSlabLow - 0.30f, s - 0.14f, b, kSlabLow, s + 0.14f, paint_, Low | S0 | S1);
            }
            a = b;
        }
        if ((id == 2 || t.shuttle) && i % 2) return;     // under the terminal they stand wide apart, and are thicker
        if (t.line == kEighth && spread(t.line, s) > 3.0f) for (float e : { -0.5f, 0.5f }) column(e * (kInner + spread(t.line, s)), t.rail - 0.3f, s, i, true);
        else if ((t.layout == Layout::Side && id != 2) || ghost) column(0.0f, t.rail - 0.3f, s, i, true);
        if (t.layout == Layout::Express) {               // one row down the middle of each island
            for (const Platform& p : plats) if (s > p.r.s0 + 0.6f && s < p.r.s1 - 0.6f) column(0.5f * (p.r.a0 + p.r.a1), y, s, i, false);
            return;
        }
        for (const Platform& p : plats) {
            if (s < p.r.s0 + 0.6f || s > p.r.s1 - 0.6f) continue;
            const float in = t.shuttle || id == 2 ? 1.9f : t.layout == Layout::Island ? 1.1f : 0.95f;
            if (p.edges & 1) column(p.r.a0 + in, y, s, i, false);
            if (p.edges & 2) column(p.r.a1 - in, y, s, i, false);
        }
    }

    void column(float a, float foot, float s, int i, bool track) {
        if (onFlight(a - 0.4f, s - 0.4f, a + 0.4f, s + 0.4f)) return;
        const float top = kSlabLow - 0.30f, h = top - foot;
        const Vec3 at = w.p(a, foot, s);
        if (track || t.layout == Layout::Island || t.layout == Layout::Single || ghost || (t.line == kEighth && id % 2 == 0)) {      // rolled steel, riveted
            const Vec3 col = track ? l.steel * 0.6f : l.steel;
            for (float e : { -1.0f, 1.0f }) k.box(Base, S::Metal, w, a - 0.16f, foot, s + e * 0.13f, a + 0.16f, top, s + e * 0.16f, col, Round);
            k.box(Base, S::Metal, w, a - 0.02f, foot, s - 0.13f, a + 0.02f, top, s + 0.13f, col * 0.8f, A0 | A1);
            k.box(Fine, S::Metal, w, a - 0.24f, top - 0.16f, s - 0.24f, a + 0.24f, top, s + 0.24f, col, Hangs);
            if (!track) {
                for (float e : { -1.0f, 1.0f }) for (float d : { -0.11f, 0.11f }) for (float r = 0.3f; r < h - 0.3f; r += 0.42f) k.box(Close, S::Metal, w, a + d - 0.014f, foot + r, s + e * 0.16f, a + d + 0.014f, foot + r + 0.028f, s + e * 0.168f, col * 1.35f, e > 0 ? S1 : S0);
                if (i % 2 == 0) for (int e : { -1, 1 }) {
                    const Panel p = panelOn(w, false, s + (float)e * 0.17f, e, a, foot + 1.75f);
                    char num[24];
                    if (t.shuttle && id == 7) std::snprintf(num, sizeof num, "3 AV"); else std::snprintf(num, sizeof num, "%d ST", t.street + 10);
                    board(k.mesh(Fine, S::Metal, p.o), p, -0.15f, -0.2f, 0.15f, 0.2f, 0, 0.012f, ink::black);
                    paintWord(k.mesh(Close, S::Metal, p.o), p, num, 0, 0.0f, 0.065f, 0.016f, ink::white);
                }
            }
            k.solid(w, a - 0.16f, foot, s - 0.16f, a + 0.16f, top, s + 0.16f, Surface::Metal);
        } else if (id == 0) {                            // cast iron, fluted, with a capital
            rod(k.mesh(Base, S::Metal, at), at, at + Vec3(0, h, 0), 0.155f, 0.140f, l.steel, 6);        // from afar; inside the other
            lathe(k.mesh(Fine, S::Metal, at), at, { { 0.27f, 0.0f }, { 0.27f, 0.14f }, { 0.20f, 0.20f }, { 0.20f, 1.0f }, { 0.215f, 1.08f }, { 0.165f, 1.14f }, { 0.148f, h - 0.40f }, { 0.20f, h - 0.36f }, { 0.30f, h - 0.08f }, { 0.30f, h } }, l.steel, 8);
            for (int j = 0; j < 12; j += 2) { const float q = TWO_PI * ((float)j + 0.5f) / 12.0f; const Vec3 o(std::sin(q), 0, std::cos(q)); bar(k.mesh(Close, S::Metal, at), at + o * 0.160f + Vec3(0, 1.2f, 0), at + o * 0.142f + Vec3(0, h - 0.5f, 0), 0.012f, l.steel * 1.5f); }
            k.solid(w, a - 0.18f, foot, s - 0.18f, a + 0.18f, top, s + 0.18f, Surface::Metal);
        } else {                                         // square, clad in tile, with a band of the station's colour
            const float r = id == 2 ? 0.36f : 0.27f;
            k.box(Base, S::Plaster, w, a - r, foot, s - r, a + r, top, s + r, l.tile, Round);
            for (float b : { 0.0f, 1.55f, h - 0.30f }) k.box(Fine, S::Plaster, w, a - r - 0.012f, foot + b, s - r - 0.012f, a + r + 0.012f, foot + b + (b == 0.0f ? 0.24f : 0.20f), s + r + 0.012f, b == 0.0f ? l.base : l.band, Whole);
            for (int e : { -1, 1 }) { const Panel p = panelOn(w, true, a + (float)e * (r + 0.013f), e, s, foot + 1.65f); char num[16]; std::snprintf(num, sizeof num, "%d", t.street + 10); tileWord(k.mesh(Close, S::Plaster, p.o), p, num, 0, 0, 0.13f, 0.004f, ink::white); }
            k.solid(w, a - r, foot, s - r, a + r, top, s + r, Surface::Stone);
        }
    }

    // ---- lights --------------------------------------------------------------------
    void overhead(float s, int i) {
        if (vault) return;
        for (size_t j = 0; j < plats.size(); ++j) {
            const Rect2& r = plats[j].r;
            const float a = plats[j].edges == 3 ? 0.5f * (r.a0 + r.a1) : plats[j].edges & 1 ? r.a0 + 1.9f : r.a1 - 1.9f;
            if (onFlight(a - 0.2f, s - 1.0f, a + 0.2f, s + 1.0f)) continue;
            if (ghost) {                                 // the gang's own bulbs, on a wire
                if (i % 4 != 1 || j) continue;
                const Vec3 p = w.p(a, y + 2.6f, s);
                bar(k.mesh(Fine, S::Metal, p), p, Vec3(p.x, kSlabLow, p.z), 0.006f, ink::black);
                ball(k.glow(Base, p), p, Vec3(0.05f, 0.075f, 0.05f), ink::amber, 5, 8);
                k.lamp(p - Vec3(0, 0.1f, 0), ink::amber, 55.0f, 10.0f);
                continue;
            }
            const bool rows = plats[j].edges == 3;
            for (float d : { rows ? -1.1f : 0.0f, 1.1f }) if ((rows || d == 0.0f) && !onFlight(a + d - 0.2f, s - 1.4f, a + d + 0.2f, s + 1.4f)) tubeLight(k, w.p(a + d, kSlabLow - 0.36f, s), w.along(), 1.25f, ink::tube);
            if (i % 2 == 0) k.lamp(w.p(a, kSlabLow - 0.55f, s), Vec3(1.0f, .95f, .84f), rows ? 190.0f : 150.0f, 14.0f);
        }
    }

    void signs() {
        if (ghost) return;
        const float under = vault ? y + 5.4f : kSlabLow, h = vault ? y + 2.6f : y + 2.72f;
        for (size_t j = 0; j < plats.size(); ++j) {
            const Rect2& r = plats[j].r;
            const float a = 0.5f * (r.a0 + r.a1) + (t.layout == Layout::Side ? (plats[j].edges & 1 ? 0.4f : -0.4f) : 0.0f);
            const char* to = t.shuttle ? (id == 6 ? "TO THIRD AVENUE" : "TO TERMINAL") : t.layout == Layout::Island || (t.layout == Layout::Express && id == 9) ? "ALL TRAINS" : (t.layout == Layout::Express ? j == 1 : (plats[j].edges & 1) != 0) ? "UPTOWN" : "DOWNTOWN";
            for (float u : { -0.62f, 0.45f }) {
                const float s = t.mid + u * t.half + 1.2f;
                if (!onFlight(a - 1.2f, s - 0.3f, a + 1.2f, s + 0.3f)) hangingSign(k, panelOn(w, false, s, -1, a, h), to, 1, marks, under);
            }
            if (behind.any) {
                const float s = behind.end > 0 ? r.s1 - 5.0f : r.s0 + 5.0f, b = behind.both && r.a0 < 0 ? -0.5f * (behind.a0 + behind.a1) : 0.5f * (behind.a0 + behind.a1);
                hangingSign(k, panelOn(w, false, s, -behind.end, b, h), id == 6 ? "EXIT" : "EXIT TO STREET", 1, id == 6 ? 1 : 0, under);
            } else for (const Flight& f : hall.flights) {
                const float s = f.foot() + (float)f.dir * 1.6f, b = 0.5f * (f.a0 + f.a1);
                if (b > r.a0 && b < r.a1) hangingSign(k, panelOn(w, false, s, f.dir, b, h), "EXIT", 1, 0, under);
            }
            // Over the island's edges, which way each side goes.
            if (t.layout == Layout::Island) for (int e : { -1, 1 }) for (float u : { -0.3f, 0.75f })
                hangingSign(k, panelOn(w, true, (float)e * (r.a1 - 0.35f), -e, t.mid + u * t.half + 1.0f, h), e > 0 ? "UPTOWN" : "DOWNTOWN", e > 0 ? 0 : 2, 1, under);
            // Between an express and a local: which is on which side.
            if (t.layout == Layout::Express) for (int e : { -1, 1 }) for (float u : { -0.32f, 0.78f }) {
                const bool local = (float)e * (r.a0 + r.a1) > 0;
                hangingSign(k, panelOn(w, true, e > 0 ? r.a1 - 0.35f : r.a0 + 0.35f, -e, t.mid + u * t.half + 1.0f, h), local ? "LOCAL" : "EXPRESS", e > 0 ? 0 : 2, local ? 4 : 8, under);
            }
        }
    }

    // ---- a station the money ran out on: walls without tile, a name half laid ----------
    void unfinished() {
        for (int side : { -1, 1 }) {                     // the mason got as far as the fifth letter
            const Panel p = panelOn(w, true, side > 0 ? box.a1 : box.a0, -side, t.mid + (float)side * 6.0f, y);
            board(k.mesh(Base, S::Plaster, p.o), p, -1.8f, 1.35f, 0.35f, 2.35f, 0, 0.012f, Vec3(.52f, .50f, .44f));
            tileWord(k.mesh(Fine, S::Plaster, p.o), p, "CROSS", -0.75f, 1.85f, 0.40f, 0.020f, Vec3(.05f, .12f, .34f));
            for (int i = 0; i < 3; ++i) line(k.mesh(Close, S::Plaster, p.o), p, 0.35f, 1.65f + 0.2f * (float)i, 1.9f, 1.65f + 0.2f * (float)i, 0.004f, 0.012f, Vec3(.30f, .05f, .04f));        // chalk lines for the rest
        }
        for (int i = 0; i < 9; ++i) {                    // crates of tile, some opened, sacks gone hard
            const Rect2& r = plats[(size_t)(i & 1)].r;
            const float s = lerpf(r.s0 + 5.0f, r.s1 - 5.0f, hash01((uint32_t)i * 59u + 2u)), a = (i & 1) ? r.a1 - 0.8f : r.a0 + 0.8f, h = 0.45f + 0.45f * (float)(i % 3 == 0);
            k.box(Fine, S::Wood, w, a - 0.45f, y, s - 0.6f, a + 0.45f, y + h, s + 0.6f, Vec3(.34f, .25f, .15f) * (0.8f + 0.3f * hash01((uint32_t)i)), Stands);
            for (float d : { -0.4f, 0.4f }) k.box(Close, S::Wood, w, a - 0.47f, y + 0.05f, s + d - 0.04f, a + 0.47f, y + h + 0.012f, s + d + 0.04f, Vec3(.26f, .19f, .11f), Whole);
            k.solid(w, a - 0.45f, y, s - 0.6f, a + 0.45f, y + h, s + 0.6f, Surface::Wood);
        }
        for (int side : { -1, 1 }) {                     // a scaffold nobody came back for
            const Rect2& r = plats[side > 0 ? 1 : 0].r;
            const float s0 = t.mid - (float)side * 14.0f - 3.0f, a = side > 0 ? r.a1 - 0.25f : r.a0 + 0.25f, b = a - (float)side * 1.1f;
            for (int i = 0; i < 4; ++i) for (float q : { a, b }) bar(k.mesh(Fine, S::Metal, w.p(q, y, s0)), w.p(q, y, s0 + 2.0f * (float)i), w.p(q, y + 3.1f, s0 + 2.0f * (float)i), 0.028f, ink::rust * 1.4f);
            for (float h : { 1.9f, 3.0f }) for (float q : { a, b }) bar(k.mesh(Fine, S::Metal, w.p(q, y, s0)), w.p(q, y + h, s0 - 0.3f), w.p(q, y + h, s0 + 6.3f), 0.022f, ink::rust);
            for (int i = 0; i < 3; ++i) k.box(Fine, S::Wood, w, a - (float)side * 0.36f * (float)i, y + 1.93f, s0 - 0.2f, a - (float)side * (0.36f * (float)i + 0.33f), y + 1.98f, s0 + 6.2f, Vec3(.36f, .27f, .17f) * (1.0f - 0.1f * (float)i), Whole);
        }
        k.place(NyUse::Look, w.p(box.a1 - 1.2f, y, t.mid + 6.0f), HALF_PI, "Crosstown, paid for twice and opened never", 1.6f);
    }

    // ---- sixty years without a train ----------------------------------------------------
    void decay() {
        for (int i = 0; i < 7; ++i) {
            const Rect2& r = plats[(size_t)(i & 1)].r;
            const float s = lerpf(r.s0 + 4.0f, r.s1 - 4.0f, hash01((uint32_t)i * 41u + 3u)), a = (i & 1) ? r.a1 - 0.9f : r.a0 + 0.9f;
            if (!onFlight(a - 1.2f, s - 1.2f, a + 1.2f, s + 1.2f)) rubble(k, w.p(a, y, s), 0.75f, (uint32_t)i * 101u);
            k.box(Fine, S::Metal, w, a - 1.1f, y, s + 2.0f, a + 0.6f, y + 0.007f, s + 3.6f, ink::black * 1.4f, Top);       // standing water
        }
        // A ticket kiosk of oak, tipped against the wall, and planks across a doorway.
        const Rect2& e = plats[1].r;
        const float s = t.mid + 16.0f;
        k.box(Fine, S::Wood, w, e.a1 - 1.5f, y, s, e.a1 - 0.1f, y + 2.2f, s + 1.4f, Vec3(.20f, .115f, .06f), Stands);
        k.box(Fine, S::Wood, w, e.a1 - 1.6f, y + 2.2f, s - 0.1f, e.a1, y + 2.32f, s + 1.5f, Vec3(.14f, .08f, .045f), Whole);
        k.solid(w, e.a1 - 1.5f, y, s, e.a1, y + 2.3f, s + 1.4f, Surface::Wood);
        const Panel p = panelOn(w, true, e.a1 - 1.5f, -1, s + 0.7f, y);
        plate(k.mesh(Fine, S::Metal, p.o), p, -0.42f, 1.05f, 0.42f, 1.75f, 0.012f, Vec3(.03f, .035f, .04f));
        for (float x : { -0.28f, 0.0f, 0.28f }) line(k.mesh(Close, S::Metal, p.o), p, x, 1.05f, x, 1.75f, 0.012f, 0.02f, ink::brass * 0.6f);
        paintWord(k.mesh(Close, S::Wood, p.o), p, "TICKETS 5 CENTS", 0, 1.95f, 0.09f, 0.014f, ink::brass);
        const Panel q = panelOn(w, false, box.s1, -1, 5.9f, y);
        plate(k.mesh(Fine, S::Metal, q.o), q, -0.75f, 0, 0.75f, 2.2f, 0.012f, ink::black);
        for (int i = 0; i < 5; ++i) line(k.mesh(Fine, S::Wood, q.o), q, -0.95f, 0.3f + 0.42f * (float)i + 0.15f * hash01((uint32_t)i), 0.95f, 0.3f + 0.42f * (float)i + 0.2f * hash01((uint32_t)i + 9u), 0.10f, 0.03f + 0.004f * (float)i, Vec3(.36f, .25f, .14f) * (0.7f + 0.4f * hash01((uint32_t)i * 3u)));
        const Panel g = panelOn(w, true, -t.wall, 1, t.mid + 9.0f, y);        // someone was here, and signed
        paintWord(k.mesh(Fine, S::Plaster, g.o), g, "MOLE WAS HERE", 0, 1.25f, 0.42f, 0.024f, Vec3(.10f, .34f, .42f), 0.9f);
        k.place(NyUse::Look, w.p(-t.wall + 1.0f, y, t.mid + 9.0f), -HALF_PI, "Cooper Gate, closed when the trains grew longer", 1.4f);
    }

    Kit& k;
    const int id;
    const Station& t;
    const Look& l;
    const Way w;
    const int marks;                                     // the services that stop here
    const float y;                                       // the platforms
    const bool ghost, vault;
    const Rect2 box;
    const Hall hall;
    const std::vector<Platform> plats;
    const Behind behind;
};
}

void layStation(Kit& k, int station) { Builder(k, station).run(); }

// The deep one: a single vault of buff tile from wall to wall in the old builders'
// manner, ribs in green, skylights that never saw the sky, brass chandeliers.
void layVault(Kit& k, int id) {
    const Station& t = stationAt(id);
    const Look& l = lookOf(id);
    const Way w = wayOf(t.line);
    const Rect2 box = boxOf(id);
    const float y = t.platformY();
    const int bays = 21, parts = 20;
    const float len = (box.s1 - box.s0) / (float)bays;
    const Vec3 heart(w.p(0, y + 2.0f, 0));
    auto inward = [&](const Vec3& p) { return Vec3(heart.x, heart.y, p.z) - p; };
    for (int b = 0; b < bays; ++b) {
        const float s0 = box.s0 + len * (float)b, s1 = s0 + len, mid = 0.5f * (s0 + s1);
        const bool light = b % 4 == 2;
        for (int i = 0; i < parts; ++i) {
            const float u0 = (float)i / (float)parts, u1 = (float)(i + 1) / (float)parts;
            const Vec3 a = vaultAt(id, u0, s0), c = vaultAt(id, u1, s1), n = inward(vaultAt(id, 0.5f * (u0 + u1), mid));
            const Vec3 col = l.ceiling * (0.90f + 0.16f * hash01((uint32_t)(b * 41 + i)));
            const bool open = light && i >= parts / 2 - 2 && i < parts / 2 + 2;
            if (open) facing(k.glow(Base, a), n, a, vaultAt(id, u1, s0), c, vaultAt(id, u0, s1), Vec3(.50f, .56f, .46f));
            else facing(k.mesh(Shell, S::Brick, a), n, a, vaultAt(id, u1, s0), c, vaultAt(id, u0, s1), col);
            const Vec3 lift = normalize(n) * 0.02f;
            if (open) {                                  // leading
                for (int j = 0; j <= 3; ++j) { const float s = lerpf(s0, s1, (float)j / 3.0f); bar(k.mesh(Fine, S::Metal, a), vaultAt(id, u0, s) + lift, vaultAt(id, u1, s) + lift, 0.03f, l.steel); }
                bar(k.mesh(Fine, S::Metal, a), vaultAt(id, u0, s0) + lift, vaultAt(id, u0, s1) + lift, 0.03f, l.steel);
            } else for (int j = 0; j < 4; ++j) {         // courses laid aslant, turning at every bay
                const float v0 = (float)j / 4.0f, v1 = v0 + 0.22f, d = ((b + i) & 1) ? 1.0f : -1.0f;
                auto q = [&](float u, float v) { return vaultAt(id, lerpf(u0, u1, u), lerpf(s0, s1, d > 0 ? v : 1.0f - v)) + lift; };
                facing(k.mesh(Close, S::Brick, a), n, q(0.05f, v0), q(0.95f, v0 + 0.12f), q(0.95f, v0 + 0.15f), q(0.05f, v1 - 0.19f), l.ceiling * 0.62f);
            }
            // The rib at the bay's joint: green tile between two cream lines.
            const Vec3 r0 = vaultAt(id, u0, s0), r1 = vaultAt(id, u1, s0), in = normalize(n) * 0.16f, z = w.along() * 0.24f;
            SimpleMeshData& m = k.mesh(Base, S::Plaster, r0);
            facing(m, n, r0 + in - z, r1 + in - z, r1 + in + z, r0 + in + z, l.band);
            for (float e : { -1.0f, 1.0f }) {
                facing(m, w.along() * e, r0 + z * e, r1 + z * e, r1 + z * e + in, r0 + z * e + in, l.accent);
                facing(k.mesh(Fine, S::Plaster, r0), n, r0 + in * 1.06f + z * (e * 0.75f), r1 + in * 1.06f + z * (e * 0.75f), r1 + in * 1.06f + z * (e * 0.9f), r0 + in * 1.06f + z * (e * 0.9f), l.accent);
            }
        }
        if (b % 2 == 0) {                                // a chandelier in every other bay, over each platform
            for (float e : { -1.0f, 1.0f }) {
                const Vec3 c = w.p(e * 5.4f, y + 3.25f, mid);
                const float top = vaultAt(id, 0.5f + e * 0.22f, mid).y;
                SimpleMeshData& m = k.mesh(Fine, S::Metal, c);
                bar(m, c, Vec3(c.x, top, c.z), 0.018f, ink::brass * 0.7f);
                lathe(m, c, { { 0.0f, -0.12f }, { 0.10f, -0.04f }, { 0.05f, 0.06f }, { 0.08f, 0.14f }, { 0.02f, 0.3f } }, ink::brass, 10);
                for (int j = 0; j < 6; ++j) {
                    const float q = TWO_PI * (float)j / 6.0f;
                    const Vec3 o(std::cos(q), 0, std::sin(q)), tip = c + o * 0.52f;
                    bar(m, c, tip - Vec3(0, 0.05f, 0), 0.012f, ink::brass);
                    ball(k.glow(Base, c), tip + Vec3(0, 0.03f, 0), Vec3(0.085f, 0.10f, 0.085f), Vec3(1.0f, .86f, .58f), 4, 7);
                }
                k.lamp(c - Vec3(0, 0.15f, 0), Vec3(1.0f, .84f, .58f), 190.0f, 15.0f);
            }
        }
    }
    // The two ends: tile above the tunnel's mouth, up to the curve, with a clock.
    for (int e : { 0, 1 }) {
        const float s = e ? box.s1 - 0.004f : box.s0 + 0.004f, low = y + 2.1f;
        // Over the mouth it starts above the trains, over the stairs behind it above people.
        const float m = reach(t.line, s);
        const Behind h = behindOf(id);
        const Vec3 lap = w.across() * 0.01f;             // each a little over the next
        std::vector<float> cut{ -t.wall, -h.a1, -h.a0, -m, m, h.a0, h.a1, t.wall };
        for (size_t i = 0; i + 1 < cut.size(); ++i) {
            const float c = std::fabs(0.5f * (cut[i] + cut[i + 1])), from = c < m ? t.rail + kClear : c > h.a0 && c < h.a1 && e ? y + 2.75f : low;
            const int n = std::max(1, (int)std::ceil((cut[i + 1] - cut[i]) / 0.8f));
            for (int j = 0; j < n; ++j) {
                auto up = [&](float a) { return vaultAt(id, std::acos(clampf(-a / t.wall, -1.0f, 1.0f)) / PI, s); };
                const Vec3 a = up(lerpf(cut[i], cut[i + 1], (float)j / (float)n)), b = up(lerpf(cut[i], cut[i + 1], (float)(j + 1) / (float)n));
                facing(k.mesh(Shell, S::Plaster, a), w.along() * (e ? -1.0f : 1.0f), Vec3(a.x, std::min(from - 0.01f, a.y), a.z) - lap, Vec3(b.x, std::min(from - 0.01f, b.y), b.z) + lap, lap + Vec3(b.x, std::max(a.y, b.y) + 0.3f, b.z), Vec3(a.x, std::max(a.y, b.y) + 0.3f, a.z) - lap, l.tile * 0.9f);
            }
            k.solid(w, cut[i], from, e ? box.s1 : box.s0 - 0.3f, cut[i + 1], y + 7.3f, e ? box.s1 + 0.3f : box.s0);
        }
        const Panel p = panelOn(w, false, e ? box.s1 : box.s0, e ? -1 : 1, 0, y + 5.9f);
        nameTablet(k, p.moved(0, -1.7f, 0.01f), t.name, l);
        disc(k.mesh(Fine, S::Plaster, p.o), p, 0, 0, 0.75f, 0.02f, l.band, 24); disc(k.mesh(Fine, S::Plaster, p.o), p, 0, 0, 0.62f, 0.03f, ink::white, 24);
        for (int i = 0; i < 12; ++i) { const float q = TWO_PI * (float)i / 12.0f; line(k.mesh(Close, S::Plaster, p.o), p, 0.48f * std::sin(q), 0.48f * std::cos(q), 0.58f * std::sin(q), 0.58f * std::cos(q), 0.018f, 0.036f, ink::black); }
        line(k.mesh(Fine, S::Plaster, p.o), p, 0, 0, 0.26f, 0.22f, 0.026f, 0.040f, ink::black); line(k.mesh(Fine, S::Plaster, p.o), p, 0, 0, -0.12f, 0.50f, 0.018f, 0.044f, ink::black);
    }
    // Something overhead for whoever jumps, shoots or looks through a camera.
    k.solid(w, box.a0, y + 7.0f, box.s0, box.a1, y + 7.4f, box.s1);
}

}} // namespace pm::nysub
