// NySubwayTunnel.cpp - between the stations: concrete and steel bents, track, the
// third rail under its board, cables, signals, the scissors before each terminal,
// refuges in the walls, a pump room at the bottom of the grade, and a room the
// night gang has made its own and told nobody about.
#include "NySubwayKit.h"
#include <algorithm>
#include <cmath>

namespace pm { namespace nysub {
using namespace nymesh;
namespace {
constexpr float kPiece = 2.5f;                           // from bent to bent
struct Door { int side; float s0, s1, high; };           // an opening in a tunnel's wall, foot at the bed

class Bore {
public:
    Bore(Kit& kit, int line_) : k(kit), ln(line_), sh(line_ == kShuttleLine), deep(line_ == kCrosstown || line_ == kNorthern), w(wayOf(line_)) {}

    // ---- the tunnel between two stations --------------------------------------
    void tube(float s0, float s1, const std::vector<Door>& doors, const char* name) {
        std::vector<float> at;
        const int n = (int)std::ceil((s1 - s0) / kPiece);
        for (int i = 0; i <= n; ++i) at.push_back(lerpf(s0, s1, (float)i / (float)n));
        const size_t bents = at.size();
        for (const Door& d : doors) { at.push_back(d.s0); at.push_back(d.s1); }
        std::sort(at.begin(), at.end());
        auto doorAt = [&](int side, float s) -> const Door* { for (const Door& d : doors) if (d.side == side && s > d.s0 && s < d.s1) return &d; return nullptr; };

        for (size_t i = 0; i + 1 < at.size(); ++i) {
            const float a = at[i], b = at[i + 1], mid = 0.5f * (a + b);
            if (b - a < 0.02f) continue;
            const float ca = middle(ln, a), cb = middle(ln, b), wa = reach(ln, a), wb = reach(ln, b), ya = railY(ln, a), yb = railY(ln, b);
            const float shade = 0.85f + 0.25f * hash01((uint32_t)(int)(mid * 10.0f) * 31u + (sh ? 9u : 0u));
            SimpleMeshData& m = k.mesh(Shell, S::Plaster, w.p(ca, ya, mid));
            for (int e : { -1, 1 }) {
                const Door* d = doorAt(e, mid);
                const float low = d ? d->high - kBed : -0.32f, f = (float)e;
                facing(m, w.across() * -f, w.p(ca + f * wa, ya + low, a), w.p(cb + f * wb, yb + low, b), w.p(cb + f * wb, yb + kClear, b), w.p(ca + f * wa, ya + kClear, a), ink::grime * shade);
            }
            facing(m, Vec3(0, -1, 0), w.p(ca - wa, ya + kClear, a), w.p(ca + wa, ya + kClear, a), w.p(cb + wb, yb + kClear, b), w.p(cb - wb, yb + kClear, b), ink::soot * shade);
            facing(m, Vec3(0, 1, 0), w.p(ca - wa, ya - 0.30f, a), w.p(ca + wa, ya - 0.30f, a), w.p(cb + wb, yb - 0.30f, b), w.p(cb - wb, yb - 0.30f, b), ink::soot * (0.8f * shade));
            if (const Door* d = doorAt(1, mid); !d || d->high < 3.0f) cables(a, b);
        }
        for (size_t i = 0; i < bents; ++i) {
            const float s = lerpf(s0, s1, (float)i / (float)n);
            if (i > 0 && (int)i < n) { if (deep) ring(s, doorAt(-1, s) == nullptr, doorAt(1, s) == nullptr); else bent(s, doorAt(-1, s) == nullptr, doorAt(1, s) == nullptr); }
            // A lamp every twenty metres, first on one wall and then on the other.
            if (i % 8 == 4) lampAt(s + 0.6f, (i / 8) & 1 ? 1 : -1);
            if (!sh && i % 4 == 1 && !atPoints(ln, s, 1.2f) && i > 2 && (int)i < n - 2) column(s);
        }
        solids(s0, s1, doors);
        float lo = 1e9f, hi = -1e9f;
        for (float s : at) { lo = std::min(lo, railY(ln, s)); hi = std::max(hi, railY(ln, s)); }
        if (ln < kEighth) { k.room(w, { -9.2f, s0, 9.2f, s1 }, lo - 0.4f, hi + kClear, 0.05f, 0.92f, name); return; }
        // A tunnel that bears away is a row of rooms, or it would be one as wide as the river.
        const int parts = std::max(1, (int)std::ceil((s1 - s0) / 90.0f));
        for (int i = 0; i < parts; ++i) {
            const float a = lerpf(s0, s1, (float)i / (float)parts), b = lerpf(s0, s1, (float)(i + 1) / (float)parts);
            float left = 1e9f, right = -1e9f, low = 1e9f, high = -1e9f;
            for (int j = 0; j <= 8; ++j) {
                const float s = lerpf(a, b, (float)j / 8.0f), c = middle(ln, s), h = reach(ln, s) + 0.2f, y = railY(ln, s);
                left = std::min(left, c - h); right = std::max(right, c + h); low = std::min(low, y); high = std::max(high, y);
            }
            k.room(w, { left, a, right, b }, low - 0.4f, high + kClear, 0.05f, 0.92f, name);
        }
    }

    // ---- rails, over the whole of a line, stations and all ----------------------
    void track(float s0, float s1) {
        const float half = 0.5f * (s0 + s1);             // the points before it are one terminal's, the rest the other's
        const int n = (int)std::ceil((s1 - s0) / kPiece);
        for (int i = 0; i < n; ++i) {
            const float a = lerpf(s0, s1, (float)i / (float)n), b = lerpf(s0, s1, (float)(i + 1) / (float)n), mid = 0.5f * (a + b);
            if (innerTracks(ln, mid)) {                  // the express: two more, with one third rail between them
                for (float t : { -1.0f, 1.0f }) rails(a, b, [&](float s) { return middle(ln, s) + t * kInner; });
                if (!atPoints(ln, mid, 1.0f, true)) powered(a, b, 0.0f, [&](float s) { return middle(ln, s); });
                else for (int way : { -1, 1 }) rails(a, b, [&](float s) { return middle(ln, s) + trackAt(ln, s, way, way * (s > 0 ? -1 : 1) > 0, true) * kInner; });
            }
            for (int t = -1; t <= 1; t += 2) {
                if (sh && t > 0) break;
                auto centre = [&](float s) { return middle(ln, s) + (sh ? 0.0f : (float)t * spread(ln, s)); };
                rails(a, b, centre);
                thirdRail(a, b, t, centre);
            }
            if (!sh && atPoints(ln, mid, 0.0f))              // the other two ways over the scissors
                for (int way : { -1, 1 }) rails(a, b, [&](float s) { return middle(ln, s) + trackAt(ln, s, way, way * (s > half ? -1 : 1) > 0) * spread(ln, s); });
        }
        // Sleepers: short ones under each track, long ones across the points.
        const int ties = (int)((s1 - s0) / 0.80f);
        for (int i = 0; i < ties; ++i) {
            const float s = s0 + 0.80f * ((float)i + 0.5f), y = railY(ln, s) - 0.14f, c = middle(ln, s), h = spread(ln, s);
            const Vec3 col = Vec3(.15f, .115f, .085f) * (0.7f + 0.5f * hash01((uint32_t)i * 73u));
            if (atPoints(ln, s, 0.5f)) { k.box(Fine, S::Wood, w, c - h - 1.25f, y - 0.16f, s - 0.12f, c + h + 1.25f, y, s + 0.12f, col, Top | S0 | S1); continue; }
            if (innerTracks(ln, s)) {
                const bool cross_ = atPoints(ln, s, 0.5f, true);
                for (float t : { -1.0f, 1.0f }) if (!cross_ || t > 0) k.box(Fine, S::Wood, w, c + (cross_ ? -2.85f : t * kInner - 1.18f), y - 0.16f, s - 0.12f, c + (cross_ ? 2.85f : t * kInner + 1.18f), y, s + 0.12f, col, Top | S0 | S1);
            }
            for (int t = -1; t <= 1; t += 2) {
                const float a = c + (float)t * h;
                k.box(Fine, S::Wood, w, a - 1.22f, y - 0.16f, s - 0.12f, a + 1.22f, y, s + 0.12f, col, Top | S0 | S1);
                if (sh) break;
            }
        }
    }

    // Where the rails end: timber, springs, two red lamps, a heap of ballast.
    void bumper(float s, int way, const std::vector<float>& tracks) {
        const float f = (float)way, y = railY(ln, s);
        for (float a : tracks) {
            k.box(Fine, S::Wood, w, a - 1.0f, y + 0.55f, s, a + 1.0f, y + 1.05f, s + f * 0.35f, Vec3(.42f, .05f, .03f), Whole);
            for (float e : { -0.72f, 0.72f }) {
                k.box(Fine, S::Metal, w, a + e - 0.09f, y - 0.2f, s + f * 0.35f, a + e + 0.09f, y + 1.05f, s + f * 0.60f, ink::rust, Whole);
                bar(k.mesh(Fine, S::Metal, w.p(a, y, s)), w.p(a + e, y + 0.9f, s + f * 0.5f), w.p(a + e, y - 0.15f, s + f * 1.9f), 0.07f, ink::rust);
                rod(k.mesh(Fine, S::Metal, w.p(a, y, s)), w.p(a + e, y + 0.80f, s), w.p(a + e, y + 0.80f, s - f * 0.30f), 0.13f, 0.16f, ink::steel * 0.6f, 10);
                rod(k.glow(Fine, w.p(a, y, s)), w.p(a + e * 0.6f, y + 1.22f, s + f * 0.2f), w.p(a + e * 0.6f, y + 1.22f, s + f * 0.1f), 0.08f, 0.08f, Vec3(1.0f, .05f, .03f), 8);
            }
            k.solid(w, a - 1.0f, y - 0.2f, s, a + 1.0f, y + 1.1f, s + f * 0.6f, Surface::Wood);
        }
    }

    void refuge(const Door& d) {                         // a place to stand while a train goes by
        const float f = (float)d.side, s = 0.5f * (d.s0 + d.s1), in = middle(ln, s) + f * reach(ln, s), y = railY(ln, s) - kBed;
        const float a = in - f * 0.25f, b = in + f * 0.75f;
        Chamber c{ { std::min(a, b), d.s0, std::max(a, b), d.s1 }, y, y + d.high, ink::white * 0.62f, ink::concrete, ink::white * 0.5f };
        c.walls = Round & ~(d.side > 0 ? A0 : A1);
        // The back stands behind the wall's own line; the wall's boxes have the gap.
        chamber(k, w, c);
        const Panel p = panelOn(w, true, b, -d.side, s, y);
        phoneBox(p);
        ball(k.glow(Fine, p.o), p.at(0, 1.95f, 0.08f), Vec3(0.07f, 0.09f, 0.07f), ink::blue, 5, 8);
        k.lamp(p.at(0, 1.95f, 0.45f), ink::blue, 26.0f, 7.0f);
    }

    void signal(const Signal& g) {
        const Vec3 low = lens(g, 0), high = lens(g, 2);
        const Vec3 at = (low + high) * 0.5f + w.along() * ((float)g.way * 0.13f);
        SimpleMeshData& m = k.mesh(Fine, S::Metal, at);
        block(m, at, w.across() * 0.13f, Vec3(0, 0.40f, 0), w.along() * 0.11f, ink::black);
        bar(m, at - Vec3(0, 0.4f, 0), Vec3(at.x, railY(ln, g.s) - 0.3f, at.z), 0.035f, ink::steel * 0.5f);
        for (int i = 0; i < 3; ++i) {                    // hoods
            const Vec3 c = lens(g, i) - w.along() * ((float)g.way * 0.02f);
            facing(k.mesh(Close, S::Metal, at), Vec3(0, 1, 0), c + w.across() * 0.1f + Vec3(0, 0.1f, 0), c - w.across() * 0.1f + Vec3(0, 0.1f, 0), c - w.across() * 0.09f - w.along() * ((float)g.way * 0.14f) + Vec3(0, 0.09f, 0), c + w.across() * 0.09f - w.along() * ((float)g.way * 0.14f) + Vec3(0, 0.09f, 0), ink::dark);
        }
        // The arm beside the rail that stops a train which goes by at red.
        k.box(Fine, S::Metal, w, middle(ln, g.s) + (float)g.way * (spread(ln, g.s) + 0.95f), railY(ln, g.s) - 0.2f, g.s, middle(ln, g.s) + (float)g.way * (spread(ln, g.s) + 1.15f), railY(ln, g.s) + 0.06f, g.s + 0.5f, ink::yellow * 0.7f, Stands);
    }

    void pumpRoom(const Door& d) {
        const float y = railY(ln, d.s0) - kBed;
        const Rect2 r{ -10.0f, d.s0 - 3.6f, -reach(ln, d.s0) - 0.3f, d.s1 + 4.4f };
        Chamber c{ r, y, y + 3.1f, Vec3(.30f, .33f, .30f), ink::concrete * 0.7f, ink::grime };
        c.gaps[1] = { { d.s0, d.s1, y, y + d.high } }; c.bare = A1;
        chamber(k, w, c);
        k.room(w, r, y, y + 3.1f, 0.10f, 0.85f, "Pump room");
        // Two pumps on plinths, each a motor, a casing and a rising main with its valve.
        for (int i = 0; i < 2; ++i) {
            const float s = r.s0 + 2.2f + 3.6f * (float)i, a = r.a0 + 1.7f;
            const Vec3 at = w.p(a, y, s), A = w.across(), up(0, 1, 0), green(.06f, .20f, .13f);
            SimpleMeshData& m = k.mesh(Fine, S::Metal, at);
            k.box(Fine, S::Stone, w, a - 0.9f, y, s - 0.55f, a + 1.3f, y + 0.30f, s + 0.55f, ink::concrete, Stands);
            rod(m, at + up * 0.78f - A * 0.75f, at + up * 0.78f + A * 0.15f, 0.36f, 0.36f, green, 16);
            for (int j = 0; j < 5; ++j) rod(m, at + up * 0.78f + A * (-0.68f + 0.17f * (float)j), at + up * 0.78f + A * (-0.64f + 0.17f * (float)j), 0.40f, 0.40f, green * 0.8f, 16);
            rod(m, at + up * 0.78f + A * 0.15f, at + up * 0.78f + A * 0.45f, 0.07f, 0.07f, ink::rail, 8);
            rod(m, at + up * 0.80f + A * 0.45f, at + up * 0.80f + A * 0.80f, 0.45f, 0.45f, Vec3(.34f, .07f, .04f), 18);
            const Vec3 e = at + A * 0.98f;
            rod(m, at + up * 0.80f + A * 0.80f, e + up * 0.80f, 0.17f, 0.17f, Vec3(.34f, .07f, .04f), 12);
            rod(m, e + up * 0.70f, e + up * 3.1f, 0.16f, 0.16f, ink::steel * 0.7f, 12);
            for (float h : { 1.25f, 2.05f, 2.7f }) rod(m, e + up * h, e + up * (h + 0.06f), 0.24f, 0.24f, ink::steel * 0.5f, 12);
            const Vec3 v = e + up * 1.65f, u = A;        // the valve's wheel
            for (int j = 0; j < 12; ++j) {
                const float t = TWO_PI * (float)j / 12.0f, q = TWO_PI * (float)(j + 1) / 12.0f;
                bar(k.mesh(Close, S::Metal, v), v + u * 0.32f + (up * std::cos(t) + w.along() * std::sin(t)) * 0.22f, v + u * 0.32f + (up * std::cos(q) + w.along() * std::sin(q)) * 0.22f, 0.018f, ink::red);
                if (j % 4 == 0) bar(k.mesh(Close, S::Metal, v), v + u * 0.32f, v + u * 0.32f + (up * std::cos(t) + w.along() * std::sin(t)) * 0.22f, 0.012f, ink::red);
            }
            rod(m, v, v + u * 0.32f, 0.03f, 0.03f, ink::steel, 6);
            k.solid(w, a - 0.9f, y, s - 0.55f, a + 1.3f, y + 1.3f, s + 0.55f, Surface::Metal);
        }
        // The sump under its grating, and the board that counts the hours.
        k.box(Fine, S::Metal, w, r.a1 - 2.1f, y, r.s1 - 1.7f, r.a1 - 0.3f, y + 0.012f, r.s1 - 0.3f, ink::black, Top);
        for (int i = 0; i < 12; ++i) k.box(Close, S::Metal, w, r.a1 - 2.1f + 0.15f * (float)i, y, r.s1 - 1.7f, r.a1 - 2.05f + 0.15f * (float)i, y + 0.03f, r.s1 - 0.3f, ink::rust, Top | A0 | A1);
        const Panel p = panelOn(w, false, r.s1, -1, r.a0 + 1.6f, y);
        board(k.mesh(Fine, S::Metal, p.o), p, -0.7f, 0.9f, 0.7f, 2.1f, 0, 0.16f, Vec3(.20f, .22f, .22f));
        for (int i = 0; i < 3; ++i) { disc(k.mesh(Close, S::Metal, p.o), p, -0.42f + 0.42f * (float)i, 1.78f, 0.13f, 0.165f, ink::white, 14); line(k.mesh(Close, S::Metal, p.o), p, -0.42f + 0.42f * (float)i, 1.78f, -0.46f + 0.44f * (float)i, 1.88f, 0.007f, 0.17f, ink::red); }
        for (int i = 0; i < 6; ++i) board(k.mesh(Close, S::Metal, p.o), p, -0.5f + 0.18f * (float)i, 1.15f, -0.44f + 0.18f * (float)i, 1.40f, 0.16f, 0.22f, i & 1 ? ink::red : ink::black);
        paintWord(k.mesh(Close, S::Metal, p.o), p, "PUMP NO. 9", 0, 2.32f, 0.14f, 0.012f, ink::white);
        k.place(NyUse::Look, w.p(r.a0 + 1.6f, y, r.s1 - 1.0f), 0.0f, "Pump no. 9: eleven thousand hours without a rest");
        const Vec3 l = w.p(0.5f * (r.a0 + r.a1), y + 2.85f, 0.5f * (r.s0 + r.s1));
        lantern(k, l, ink::warm, 0.13f);
        k.lamp(l - Vec3(0, 0.2f, 0), ink::warm, 90.0f, 11.0f);
    }

    // Through a hole in the wall the size of a man: somebody lives here between shifts.
    void nightRoom(const Door& d) {
        const float y = railY(ln, d.s0) - kBed, in = reach(ln, d.s0) + 0.3f;
        const Rect2 r{ in, d.s0 - 2.4f, in + 4.8f, d.s1 + 5.6f };
        Chamber c{ r, y, y + 2.7f, Vec3(.40f, .16f, .11f), Vec3(.26f, .20f, .14f), ink::soot };
        c.gaps[0] = { { d.s0, d.s1, y, y + d.high } }; c.bare = A0; c.skin = S::Brick;
        chamber(k, w, c);
        k.room(w, r, y, y + 2.7f, 0.12f, 0.9f, "The night gang's room");
        auto slab = [&](S s, float a0, float y0, float s0, float a1, float y1, float s1, const Vec3& col, int f = Whole) { k.box(Fine, s, w, a0, y + y0, s0, a1, y + y1, s1, col, f); };
        // A bunk of scaffold boards with a blanket, and one over it with the tools.
        const float b0 = r.s1 - 2.15f, b1 = r.s1 - 0.10f;
        for (float h : { 0.42f, 1.62f }) slab(S::Wood, r.a1 - 0.95f, h - 0.06f, b0, r.a1 - 0.02f, h, b1, ink::wood);
        for (float s : { b0 + 0.05f, b1 - 0.05f }) for (float a : { r.a1 - 0.92f, r.a1 - 0.08f }) bar(k.mesh(Fine, S::Wood, w.p(a, y, s)), w.p(a, y, s), w.p(a, y + 1.95f, s), 0.035f, ink::wood * 0.8f);
        slab(S::Plaster, r.a1 - 0.90f, 0.42f, b0 + 0.1f, r.a1 - 0.06f, 0.55f, b1 - 0.1f, Vec3(.30f, .30f, .27f));
        slab(S::Plaster, r.a1 - 0.93f, 0.40f, b0 + 0.5f, r.a1 - 0.05f, 0.58f, b1 - 0.4f, Vec3(.08f, .16f, .26f));
        slab(S::Plaster, r.a1 - 0.80f, 0.55f, b1 - 0.38f, r.a1 - 0.16f, 0.68f, b1 - 0.1f, ink::white * 0.9f);
        k.solid(w, r.a1 - 0.95f, y, b0, r.a1, y + 0.55f, b1, Surface::Wood);
        // A cable drum for a table: lamp, kettle, cards, half a sandwich.
        const Vec3 t = w.p(r.a0 + 2.3f, y, r.s0 + 3.4f), up(0, 1, 0);
        SimpleMeshData& wood = k.mesh(Fine, S::Wood, t);
        rod(wood, t, t + up * 0.07f, 0.55f, 0.55f, ink::wood, 16); rod(wood, t + up * 0.07f, t + up * 0.68f, 0.26f, 0.26f, ink::wood * 0.7f, 12); rod(wood, t + up * 0.68f, t + up * 0.75f, 0.60f, 0.60f, ink::wood * 1.2f, 16);
        k.out.solid(t + up * 0.37f, Vec3(0.42f, 0.38f, 0.42f), Surface::Wood);
        SimpleMeshData& tin = k.mesh(Close, S::Metal, t);
        lathe(tin, t + Vec3(0.25f, 0.75f, 0.1f), { { 0.10f, 0 }, { 0.11f, 0.05f }, { 0.07f, 0.16f }, { 0.02f, 0.19f }, { 0.0f, 0.22f } }, ink::steel * 0.8f, 12);
        rod(tin, t + Vec3(0.34f, 0.81f, 0.1f), t + Vec3(0.44f, 0.90f, 0.1f), 0.02f, 0.012f, ink::steel * 0.8f, 6);
        for (int i = 0; i < 7; ++i) {
            const float q = 6.0f * hash01((uint32_t)i * 53u);
            block(k.mesh(Close, S::Plaster, t), t + Vec3(-0.30f + 0.35f * hash01((uint32_t)i * 17u), 0.752f + 0.002f * (float)i, -0.30f + 0.25f * hash01((uint32_t)i * 23u)), Vec3(std::cos(q), 0, std::sin(q)) * 0.03f, up * 0.001f, Vec3(-std::sin(q), 0, std::cos(q)) * 0.045f, i & 1 ? ink::white : Vec3(.55f, .12f, .10f));
        }
        const Vec3 lamp = t + Vec3(-0.12f, 0.93f, 0.28f);
        lathe(tin, lamp - up * 0.18f, { { 0.09f, 0 }, { 0.09f, 0.05f }, { 0.04f, 0.08f } }, ink::brass, 10);
        ball(k.glow(Fine, lamp), lamp, Vec3(0.055f, 0.09f, 0.055f), ink::amber, 5, 8);
        k.lamp(lamp + up * 0.6f, ink::amber, 75.0f, 9.0f);
        for (int i = 0; i < 2; ++i) {                    // crates to sit on
            const float a = r.a0 + 1.35f + 1.75f * (float)i, s = r.s0 + 3.1f + 0.5f * (float)i;
            slab(S::Wood, a - 0.20f, 0, s - 0.2f, a + 0.20f, 0.42f, s + 0.2f, Vec3(.40f, .28f, .15f), Stands);
        }
        // Lockers, a helmet, a wall of days crossed off, and a hand-lettered rule.
        for (int i = 0; i < 4; ++i) {
            const Panel p = panelOn(w, false, r.s0, 1, r.a0 + 2.0f + 0.62f * (float)i, y);
            board(k.mesh(Fine, S::Metal, p.o), p, -0.30f, 0.05f, 0.30f, 1.95f, 0, 0.45f, Vec3(.12f, .20f, .19f) * (0.8f + 0.12f * (float)i));
            for (int j = 0; j < 4; ++j) plate(k.mesh(Close, S::Metal, p.o), p, -0.16f, 1.62f + 0.05f * (float)j, 0.16f, 1.64f + 0.05f * (float)j, 0.455f, ink::black);
        }
        k.solid(w, r.a0 + 1.7f, y, r.s0, r.a0 + 4.2f, y + 1.95f, r.s0 + 0.45f, Surface::Metal);
        ball(k.mesh(Close, S::Metal, t), w.p(r.a0 + 2.1f, y + 2.03f, r.s0 + 0.22f), Vec3(0.15f, 0.11f, 0.17f), ink::yellow, 4, 10);
        const Panel p = panelOn(w, true, r.a1, -1, r.s0 + 3.0f, y);
        SimpleMeshData& ink_ = k.mesh(Close, S::Plaster, p.o);
        for (int row = 0; row < 5; ++row) for (int i = 0; i < 11 - row; ++i) {
            const float x = -0.95f + 0.19f * (float)i, q = 1.05f + 0.17f * (float)row;
            for (int j = 0; j < 4; ++j) line(ink_, p, x + 0.03f * (float)j, q, x + 0.03f * (float)j + 0.005f, q + 0.11f, 0.004f, 0.012f, ink::white);
            line(ink_, p, x - 0.015f, q + 0.03f, x + 0.11f, q + 0.08f, 0.004f, 0.014f, ink::white);
        }
        paintWord(ink_, p, "NO WHISTLING", 0, 2.15f, 0.16f, 0.012f, ink::white * 0.9f, 0.45f);
        k.place(NyUse::Look, w.p(r.a1 - 1.0f, y, r.s0 + 3.0f), HALF_PI, "Four hundred nights, crossed off in fives", 1.0f);
        k.place(NyUse::Seat, w.p(r.a1 - 1.25f, y, b0 + 0.8f), -HALF_PI, "bunk", 0.9f);
    }

    Kit& k;
    const int ln;
    const bool sh, deep;
    const Way w;
private:
    void phoneBox(const Panel& p) {
        SimpleMeshData& m = k.mesh(Fine, S::Metal, p.o);
        board(m, p, -0.15f, 1.15f, 0.15f, 1.55f, 0, 0.12f, ink::red * 0.8f);
        plate(k.mesh(Close, S::Metal, p.o), p, -0.12f, 1.38f, 0.12f, 1.51f, 0.125f, ink::white);
        paintWord(k.mesh(Close, S::Metal, p.o), p, "HELP", 0, 1.445f, 0.07f, 0.128f, ink::red);
    }
    // One bent: a flanged post at each wall and a girder across.
    void bent(float s, bool west, bool east) {
        const float c = middle(ln, s), h = reach(ln, s), y = railY(ln, s);
        const Vec3 col = Vec3(.115f, .125f, .12f) * (0.8f + 0.4f * hash01((uint32_t)(int)(s * 4.0f)));
        for (int e : { -1, 1 }) {
            if (e < 0 ? !west : !east) continue;
            const float a = c + (float)e * h;
            k.box(Fine, S::Metal, w, a - (float)e * 0.13f, y - 0.3f, s - 0.07f, a, y + kClear, s + 0.07f, col, e > 0 ? A0 | S0 | S1 : A1 | S0 | S1);
        }
        k.box(Fine, S::Metal, w, c - h, y + kClear - 0.30f, s - 0.09f, c + h, y + kClear, s + 0.09f, col, Low | S0 | S1);
    }
    // Cast iron, bolted together a ring at a time: what holds the river up.
    void ring(float s, bool west, bool east) {
        const float c = middle(ln, s), h = reach(ln, s), y = railY(ln, s), top = y + kClear, r = 1.1f;
        const Vec3 col = Vec3(.135f, .125f, .115f) * (0.85f + 0.3f * hash01((uint32_t)(int)(s * 4.0f) + 5u));
        SimpleMeshData& m = k.mesh(Fine, S::Metal, w.p(c, y, s));
        std::vector<Vec3> at;                            // up one wall, round the shoulder, across
        for (int e : { -1, 1 }) {
            const int n = 4;
            for (int j = 0; j <= n; ++j) {
                const float t = HALF_PI * (float)(e < 0 ? j : n - j) / (float)n;
                at.push_back(w.p(c + (float)e * (h - r + r * std::cos(t)), top - r + r * std::sin(t), s));
            }
        }
        const Vec3 L = w.along() * 0.10f, heart = w.p(c, y + 2.0f, s);
        for (size_t i = 0; i + 1 < at.size(); ++i) {
            const Vec3 p = at[i], q = at[i + 1], in = normalize(heart - (p + q) * 0.5f), d = in * 0.13f;
            facing(m, in, p + d - L, q + d - L, q + d + L, p + d + L, col);
            for (float e : { -1.0f, 1.0f }) facing(m, L * e, p + L * e, q + L * e, q + L * e + d, p + L * e + d, col * 0.8f);
        }
        for (int e : { -1, 1 }) {
            if (e < 0 ? !west : !east) continue;
            const float a = c + (float)e * h;
            k.box(Fine, S::Metal, w, a - (float)e * 0.13f, y - 0.3f, s - 0.10f, a, top - r, s + 0.10f, col, e > 0 ? A0 | S0 | S1 : A1 | S0 | S1);
        }
    }
    void column(float s) {
        if (deep && spread(ln, s) > 3.0f) return;        // the long stair is there
        const float h = spread(ln, s);
        if (innerTracks(ln, s)) for (float e : { -0.5f, 0.5f }) post(s, middle(ln, s) + e * (kInner + h));
        else if (h < 2.9f || !(ln == kEighth)) post(s, middle(ln, s));
    }
    void post(float s, float c) {
        const float y = railY(ln, s), top = y + kClear - 0.28f;
        const Vec3 col(.10f, .125f, .115f);
        for (float e : { -1.0f, 1.0f }) k.box(Fine, S::Metal, w, c - 0.13f, y - 0.3f, s + e * 0.10f, c + 0.13f, top, s + e * 0.13f, col, Round);
        k.box(Fine, S::Metal, w, c - 0.02f, y - 0.3f, s - 0.10f, c + 0.02f, top, s + 0.10f, col, A0 | A1);
        k.box(Fine, S::Stone, w, c - 0.24f, y - 0.3f, s - 0.24f, c + 0.24f, y - 0.08f, s + 0.24f, ink::concrete * 0.6f, Stands);
        k.solid(w, c - 0.13f, y - 0.3f, s - 0.13f, c + 0.13f, top, s + 0.13f, Surface::Metal);
    }
    void cables(float a, float b) {
        const float e = sh ? -1.0f : 1.0f;
        for (int i = 0; i < 4; ++i) {
            const float h = 2.75f + 0.17f * (float)i, d = 0.17f;
            const Vec3 p = w.p(middle(ln, a) + e * (reach(ln, a) - d), railY(ln, a) + h, a), q = w.p(middle(ln, b) + e * (reach(ln, b) - d), railY(ln, b) + h, b), up(0, 0.035f, 0), in = w.across() * (-e * 0.035f);
            SimpleMeshData& m = k.mesh(Fine, S::Metal, p);
            const Vec3 col = i == 2 ? Vec3(.20f, .06f, .04f) : ink::dark * 1.2f;
            facing(m, in - up, p + in, q + in, q - up, p - up, col); facing(m, in + up, p + in, q + in, q + up, p + up, col);
        }
    }
    void lampAt(float s, int side) {
        const float f = (float)side, a = middle(ln, s) + f * (reach(ln, s) - 0.14f), y = railY(ln, s) + 2.45f;
        const Vec3 p = w.p(a, y, s);
        k.box(Fine, S::Metal, w, a, y + 0.12f, s - 0.09f, a + f * 0.14f, y + 0.18f, s + 0.09f, ink::dark, Whole);
        ball(k.glow(Base, p), p, Vec3(0.075f, 0.11f, 0.075f), ink::warm, 5, 8);
        for (int i = 0; i < 4; ++i) { const float t = HALF_PI * (float)i; bar(k.mesh(Close, S::Metal, p), p + Vec3(std::cos(t) * 0.1f, 0.12f, std::sin(t) * 0.1f), p + Vec3(std::cos(t) * 0.05f, -0.14f, std::sin(t) * 0.05f), 0.005f, ink::dark); }
        k.lamp(p - w.across() * (f * 0.4f), ink::warm, 85.0f, 13.0f);
    }

    template <class F> void rails(float a, float b, F&& centre) {
        for (float e : { -0.72f, 0.72f }) {
            const Vec3 p = w.p(centre(a) + e, railY(ln, a), a), q = w.p(centre(b) + e, railY(ln, b), b), X = w.across() * 0.036f, down(0, 0.15f, 0);
            SimpleMeshData& m = k.mesh(Base, S::Metal, p);
            facing(m, Vec3(0, 1, 0), p - X, q - X, q + X, p + X, ink::rail);
            facing(m, X, p + X, q + X, q + X - down, p + X - down, ink::rust); facing(m, -X, p - X, q - X, q - X - down, p - X - down, ink::rust);
        }
    }
    // Beside the track, on the side away from the platforms, under a board.
    template <class F> void thirdRail(float a, float b, int t, F&& centre) {
        const float mid = 0.5f * (a + b), h = spread(ln, mid), turn = ln == kEighth ? 7.0f : 3.3f;
        if (!sh && (atPoints(ln, mid, 1.0f) || (h > turn - 0.4f && h < turn + 0.4f))) return;
        powered(a, b, sh ? 1.42f : (h > turn ? 1.42f : -1.42f) * (float)t, centre);
    }
    template <class F> void powered(float a, float b, float e, F&& centre) {
        const float mid = 0.5f * (a + b);
        const Vec3 p = w.p(centre(a) + e, railY(ln, a) + 0.09f, a), q = w.p(centre(b) + e, railY(ln, b) + 0.09f, b), X = w.across(), Y(0, 1, 0);
        SimpleMeshData& m = k.mesh(Fine, S::Metal, p);
        facing(m, Y, p - X * 0.05f, q - X * 0.05f, q + X * 0.05f, p + X * 0.05f, ink::rail * 0.8f);
        for (float s : { -1.0f, 1.0f }) facing(m, X * s, p + X * (s * 0.05f), q + X * (s * 0.05f), q + X * (s * 0.05f) - Y * 0.14f, p + X * (s * 0.05f) - Y * 0.14f, ink::rust);
        const Vec3 u = Y * 0.17f, o = X * 0.11f, c(.40f, .30f, .12f);        // the board, yellowed
        SimpleMeshData& n = k.mesh(Fine, S::Wood, p);
        facing(n, Y, p + u - o, q + u - o, q + u + o, p + u + o, c);
        for (float s : { -1.0f, 1.0f }) facing(n, X * s, p + u + o * s, q + u + o * s, q + u * 0.8f + o * s, p + u * 0.8f + o * s, c * 0.7f);
        const float at = e + centre(mid), y = railY(ln, mid);
        k.box(Fine, S::Stone, w, at - 0.07f, y - 0.3f, mid - 0.07f, at + 0.07f, y - 0.05f, mid + 0.07f, Vec3(.30f, .20f, .13f), Round);
        k.box(Close, S::Metal, w, at + (e > 0 ? 0.10f : -0.13f), y - 0.3f, mid - 0.03f, at + (e > 0 ? 0.13f : -0.10f), y + 0.25f, mid + 0.03f, ink::rust, Round);
    }

    // The floor in long slabs, a low step between two on a grade; the walls in pieces
    // as long as the curve allows. Never inside what is seen.
    void solids(float s0, float s1, const std::vector<Door>& doors) {
        const float step = 0.5f;
        float from = s0, lo = 1e9f, hi = -1e9f;
        auto grow = [&](float s) { lo = std::min(lo, middle(ln, s) - reach(ln, s)); hi = std::max(hi, middle(ln, s) + reach(ln, s)); };
        grow(s0);
        for (float s = s0; s < s1 - 1e-3f; ) {
            s = std::min(s + step, s1);
            grow(s);
            if (s < s1 - 1e-3f && std::fabs(railY(ln, s) - railY(ln, from)) < 0.185f && s - from < 70.0f) continue;
            const float y = 0.5f * (railY(ln, s) + railY(ln, from)) - kBed;
            k.solid(w, lo - 0.3f, y - 0.4f, from, hi + 0.3f, y, s, Surface::Stone);
            from = s; lo = 1e9f; hi = -1e9f; grow(s);
        }
        for (int e : { -1, 1 }) {
            std::vector<std::pair<float, float>> runs;
            float a = s0;
            std::vector<Door> mine;
            for (const Door& d : doors) if (d.side == e) mine.push_back(d);
            std::sort(mine.begin(), mine.end(), [](const Door& p, const Door& q) { return p.s0 < q.s0; });
            for (const Door& d : mine) { runs.push_back({ a, d.s0 }); a = d.s1; }
            runs.push_back({ a, s1 });
            const float f = (float)e;
            auto face = [&](float s) { return f * middle(ln, s) + reach(ln, s); };
            for (const auto& r : runs) {
                float b = r.first, least = face(b), most = least, low = railY(ln, b), high = low;
                auto put = [&](float end) { k.solid(w, f * most, low - 0.4f, b, f * (most + 0.3f), high + kClear, end, Surface::Concrete); };
                for (float s = b; s < r.second - 1e-3f; ) {
                    const float next = std::min(s + step, r.second), q = face(next), y = railY(ln, next);
                    if (std::max(most, q) - std::min(least, q) > 0.62f) { put(s); b = s; least = most = face(s); low = high = railY(ln, s); }
                    least = std::min(least, q); most = std::max(most, q); low = std::min(low, y); high = std::max(high, y);
                    s = next;
                }
                put(r.second);
            }
        }
    }
};
}

void layLine(Kit& k, int line) {
    static const char* const name[kLines] = { "Subway tunnel", "Shuttle tunnel", "Eighth Avenue tunnel", "Crosstown tube", "Northern tube" };
    Bore b(k, line);
    const std::vector<int> on = onLine(line);
    for (size_t i = 0; i + 1 < on.size(); ++i) {
        const Station &p = stationAt(on[i]), &q = stationAt(on[i + 1]);
        const float s0 = p.mid + p.half + kBoxEnd, s1 = q.mid - q.half - kBoxEnd;
        const bool lived = on[i] == 3;                   // the stretch with rooms off it
        std::vector<Door> doors;
        // Refuges, off the curves where a wall is straight enough to have one.
        int side = 1;
        for (float s = s0 + 18.0f; s < s1 - 18.0f; s += 14.0f) {
            if (std::fabs(middle(line, s - 1) - middle(line, s + 1)) + std::fabs(reach(line, s - 1) - reach(line, s + 1)) > 0.06f || (s > 132 && s < 152 && line != kShuttleLine) || (s > 395 && line != kShuttleLine && s < 412)) continue;
            if (side > 0 && shedOpening(line, s)) side = -1;
            doors.push_back({ side, s, s + 1.1f, 2.15f });
            side = -side;
            s += 24.0f;
        }
        const size_t refuges = doors.size();
        if (lived) { doors.push_back({ 1, 139.0f, 140.2f, 2.05f }); doors.push_back({ -1, 404.0f, 405.4f, 2.2f }); }
        if (line == kEighth && i == 0) doors.push_back({ 1, -804.0f, -792.0f, 4.1f + kBed });         // to the shed
        b.tube(s0, s1, doors, name[line]);
        for (size_t j = 0; j < refuges; ++j) b.refuge(doors[j]);
        if (lived) { b.nightRoom(doors[refuges]); b.pumpRoom(doors[refuges + 1]); }
    }
    const Station &first = stationAt(on.front()), &last = stationAt(on.back());
    if (line == kFifth || line == kEighth) {
        b.track(-943.6f, 943.6f);
        b.bumper(-943.4f, -1, { -kSpread, kSpread });
        b.bumper(943.4f, 1, { -kSpread, kSpread });
        if (line == kEighth) for (int e : { -1, 1 }) b.bumper((float)e * (kInnerEnd - 1.0f), e, { -kInner, kInner });
    } else {
        const float s0 = first.mid - first.half - 1.5f, s1 = last.mid + last.half + 1.5f;
        b.track(s0, s1);
        for (int e : { -1, 1 }) {
            const float s = e < 0 ? s0 + 0.3f : s1 - 0.3f, m = middle(line, s), h = spread(line, s);
            b.bumper(s, e, line == kShuttleLine ? std::vector<float>{ kShuttleTrack } : std::vector<float>{ m - h, m + h });
        }
    }
    for (const Signal& g : signals()) if (g.line == line) b.signal(g);
}

// The same places as thirdRail() and track() put it.
bool live(const Vec3& feet) {
    for (int ln = 0; ln < kLines; ++ln) {
        const LineLook& l = lineOf(ln);
        const Way w = wayOf(ln);
        const float s = dot(feet - w.o, w.along()), a = dot(feet - w.o, w.across());
        if (s < l.s0 || s > l.s1 || std::fabs(a - middle(ln, s)) > spread(ln, s) + 2.0f || feet.y > railY(ln, s) + 0.32f || feet.y < railY(ln, s) - 0.6f) continue;
        const float off = a - middle(ln, s), h = spread(ln, s), turn = ln == kEighth ? 7.0f : 3.3f;
        if (innerTracks(ln, s) && !atPoints(ln, s, 1.0f, true) && std::fabs(off) < 0.17f) return true;
        if (ln == kShuttleLine) { if (std::fabs(off - 1.42f) < 0.17f) return true; continue; }
        if (atPoints(ln, s, 1.0f) || (h > turn - 0.4f && h < turn + 0.4f)) continue;
        for (float t : { -1.0f, 1.0f }) if (std::fabs(off - t * h - (h > turn ? 1.42f : -1.42f) * t) < 0.17f) return true;
    }
    return false;
}

}} // namespace pm::nysub
