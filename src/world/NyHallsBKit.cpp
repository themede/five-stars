// Rooms: walls with doors in them, floors, vaults, stairs and rails. The furniture is
// in NyHallsBThings.cpp, the pictures and coloured windows in NyHallsBPictures.cpp.
#include "NyHallsBKit.h"
#include "../game/Shops.h"
#include <cstring>
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace pm {
namespace nyb {
using namespace nymesh;

namespace {
constexpr float kPiece = 20.0f;          // the longest single face, so that patches stay small
int piecesOf(float run) { return std::max(1, (int)std::ceil(run / kPiece - 0.01f)); }
}

Inner::Inner(const NewYork& city, NySite which, NyDetail& to, float far_, float mid_, float near_) : Site(city, which, to) {
    fine = NyPatches(48, far_);
    mid = NyPatches(16, mid_);
    tiny = NyPatches(16, near_);
    seed ^= 0x9E37u;
}

// ================================= walls =====================================
void Inner::wall(NySkin skin, const Wall& f, float t0, float t1, float y0, float y1, std::vector<Open> holes, float reveal, const Vec3& col, int perHalf) {
    const float u0 = std::min(f.k * t0, f.k * t1), u1 = std::max(f.k * t0, f.k * t1);
    for (Open& o : holes) o.u *= f.k;
    std::sort(holes.begin(), holes.end(), [](const Open& a, const Open& b) { return a.u < b.u; });
    if (holes.empty()) {
        const int n = piecesOf(u1 - u0);
        for (int i = 0; i < n; ++i) {
            const float s = lerpf(u0, u1, (float)i / (float)n), e = lerpf(u0, u1, (float)(i + 1) / (float)n);
            panel(fineAt(f.at(0.5f * (s + e), y0), skin), f, s, e, y0, y1, 0, col);
        }
        return;
    }
    float from = u0;
    for (size_t i = 0; i < holes.size(); ++i) {
        const Open& o = holes[i];
        const float to = i + 1 < holes.size() ? 0.5f * (o.u + o.w + holes[i + 1].u - holes[i + 1].w) : u1;
        pierced(fineAt(f.at(o.u, y0), skin), f, from, to, y0, y1, o, reveal, col, perHalf);
        from = to;
    }
}

void Inner::through(NySkin skin, const Wall& f, float thick, float t0, float t1, float y0, float y1, const std::vector<Open>& holes, const Vec3& col, int perHalf) {
    wall(skin, f, t0, t1, y0, y1, holes, thick, col, perHalf);
    const Wall back(f.at(0, 0, -thick), -f.n, -f.k);
    wall(skin, back, t0, t1, y0, y1, holes, 0, col, perHalf);
}

void Inner::partition(NySkin skin, const Wall& f, float thick, float t0, float t1, float y0, float y1, const std::vector<Open>& holes, const Vec3& front, const Vec3& back, int perHalf) {
    wall(skin, f, t0, t1, y0, y1, holes, thick, front, perHalf);
    wall(skin, Wall(f.at(0, 0, -thick), -f.n, -f.k), t0, t1, y0, y1, holes, 0, back, perHalf);
    std::vector<Open> h = holes;
    for (Open& o : h) o.u *= f.k;
    std::sort(h.begin(), h.end(), [](const Open& a, const Open& b) { return a.u < b.u; });
    float from = std::min(f.k * t0, f.k * t1);
    const float end = std::max(f.k * t0, f.k * t1);
    for (const Open& o : h) {
        if (o.u - o.w > from + .02f) solid(f, from, o.u - o.w, y0, y1, -thick, 0);
        const float head = o.spring + .6f * o.rise();          // an arch is a little lower at its shoulders
        if (head < y1 - .05f) solid(f, o.u - o.w, o.u + o.w, head, y1, -thick, 0);
        if (o.y0 > y0 + .25f) solid(f, o.u - o.w, o.u + o.w, y0, o.y0, -thick, 0);
        from = o.u + o.w;
    }
    if (end > from + .02f) solid(f, from, end, y0, y1, -thick, 0);
}

void Inner::strip(NySkin skin, const Wall& f, float t0, float t1, float y0, float y1, float d, const Vec3& col, const std::vector<Open>& holes, float margin) {
    std::vector<P2> cut;                                  // where nothing goes, in u
    for (const Open& o : holes)
        if (o.y0 < y1 - .01f && o.spring > y0) cut.push_back({ f.k * o.u - o.w - margin, f.k * o.u + o.w + margin });
    std::sort(cut.begin(), cut.end(), [](const P2& a, const P2& b) { return a.x < b.x; });
    float from = std::min(f.k * t0, f.k * t1);
    const float end = std::max(f.k * t0, f.k * t1);
    cut.push_back({ end, end });
    for (const P2& c : cut) {
        const float to = std::min(c.x, end);
        const int n = piecesOf(to - from);
        for (int i = 0; i < n && to - from > .02f; ++i) {
            const float s = lerpf(from, to, (float)i / (float)n), e = lerpf(from, to, (float)(i + 1) / (float)n);
            slab(midAt(f.at(0.5f * (s + e), y0), skin), f, s, e, y0, y1, 0, d, col);
        }
        from = std::max(from, c.y);
    }
}

void Inner::dado(NySkin skin, const Wall& f, float t0, float t1, float y0, float y1, float wide, const Vec3& col, const std::vector<Open>& holes) {
    strip(skin, f, t0, t1, y0, y0 + .18f, .05f, col * .8f, holes, .12f);
    strip(skin, f, t0, t1, y0 + .18f, y1 - .09f, .018f, col, holes, .12f);
    strip(skin, f, t0, t1, y1 - .09f, y1, .07f, col * 1.15f, holes, .12f);
    const float a = std::min(f.k * t0, f.k * t1), b = std::max(f.k * t0, f.k * t1);
    const int n = std::max(1, (int)std::lround((b - a) / wide));
    const float step = (b - a) / (float)n;
    for (int i = 0; i < n; ++i) {
        const float u = a + step * ((float)i + .5f), h = .5f * step - .09f;
        bool clear = true;
        for (const Open& o : holes) clear = clear && (std::fabs(f.k * o.u - u) > o.w + h + .14f || o.y0 > y1);
        if (clear) slab(tinyAt(f.at(u, y0), skin), f, u - h, u + h, y0 + .28f, y1 - .19f, .018f, .042f, col * 1.12f);
    }
}

void Inner::cornice(NySkin skin, float a0, float a1, float w0, float w1, float y, const std::vector<P2>& profile, const Vec3& col) {
    // Walked with the room on the right.
    const std::vector<Vec3> path{ at(a0, w1), at(a1, w1), at(a1, w0), at(a0, w0) };
    sweep(fineAt(at(.5f * (a0 + a1), .5f * (w0 + w1)), skin), path, true, y, profile, col);
}

std::vector<P2> skirting(float h, float d) { return { { d, 0 }, { d, .8f * h }, { .4f * d, h }, { 0, h } }; }

void Inner::doorCase(NySkin skin, const Face& f, const Open& o, float wide, float deep, const Vec3& col) {
    Mesh& m = midAt(f.at(o.u, o.y0), skin);
    surround(m, f, o, 0, wide, 0, deep, col, 6);
    surround(m, f, o, .3f * wide, .55f * wide, deep, deep + .02f, col * 1.15f, 6);
    if (o.point < 0) {
        slab(m, f, o.u - o.w - 1.4f * wide, o.u + o.w + 1.4f * wide, o.spring + wide, o.spring + 1.5f * wide, 0, 1.6f * deep, col);
        slab(m, f, o.u - o.w - 1.7f * wide, o.u + o.w + 1.7f * wide, o.spring + 1.5f * wide, o.spring + 1.75f * wide, 0, 2.4f * deep, col);
    }
}

// ============================ floors and ceilings =============================
void Inner::floor(NySkin skin, float a0, float a1, float w0, float w1, float y, const Vec3& col) {
    const int na = piecesOf(a1 - a0), nw = piecesOf(w1 - w0);
    for (int i = 0; i < na; ++i) for (int k = 0; k < nw; ++k) {
        const float s = lerpf(a0, a1, (float)i / (float)na), e = lerpf(a0, a1, (float)(i + 1) / (float)na), p = lerpf(w0, w1, (float)k / (float)nw), q = lerpf(w0, w1, (float)(k + 1) / (float)nw);
        facing(fineAt(at(.5f * (s + e), .5f * (p + q)), skin), kUpY, at(s, p, y), at(e, p, y), at(e, q, y), at(s, q, y), col);
    }
}
void Inner::ceiling(NySkin skin, float a0, float a1, float w0, float w1, float y, const Vec3& col) {
    const int na = piecesOf(a1 - a0), nw = piecesOf(w1 - w0);
    for (int i = 0; i < na; ++i) for (int k = 0; k < nw; ++k) {
        const float s = lerpf(a0, a1, (float)i / (float)na), e = lerpf(a0, a1, (float)(i + 1) / (float)na), p = lerpf(w0, w1, (float)k / (float)nw), q = lerpf(w0, w1, (float)(k + 1) / (float)nw);
        facing(fineAt(at(.5f * (s + e), .5f * (p + q)), skin), -kUpY, at(s, p, y), at(e, p, y), at(e, q, y), at(s, q, y), col);
    }
}
void Inner::tiles(NySkin skin, float a0, float a1, float w0, float w1, float y, float pitch, const Vec3& c0, const Vec3& c1) {
    const int na = std::max(1, (int)std::lround((a1 - a0) / pitch)), nw = std::max(1, (int)std::lround((w1 - w0) / pitch));
    for (int i = 0; i < na; ++i) for (int k = 0; k < nw; ++k) {
        const float s = lerpf(a0, a1, (float)i / (float)na), e = lerpf(a0, a1, (float)(i + 1) / (float)na), p = lerpf(w0, w1, (float)k / (float)nw), q = lerpf(w0, w1, (float)(k + 1) / (float)nw);
        // No two slabs of a quarry are quite the same.
        const Vec3 col = ((i + k) & 1 ? c1 : c0) * (.94f + .12f * (float)((i * 7 + k * 13) % 8) / 8.0f);
        facing(fineAt(at(.5f * (s + e), .5f * (p + q)), skin), kUpY, at(s, p, y), at(e, p, y), at(e, q, y), at(s, q, y), col);
    }
}
void Inner::boards(float a0, float a1, float w0, float w1, float y, float wide, const Vec3& col, bool along) {
    const float run = along ? w1 - w0 : a1 - a0;
    const int n = std::max(1, (int)std::lround(run / wide)), cuts = piecesOf(along ? a1 - a0 : w1 - w0);
    for (int i = 0; i < n; ++i) for (int c = 0; c < cuts; ++c) {
        const float p = run * (float)i / (float)n, q = run * (float)(i + 1) / (float)n, s = (float)c / (float)cuts, e = (float)(c + 1) / (float)cuts;
        const float A0 = along ? lerpf(a0, a1, s) : a0 + p, A1 = along ? lerpf(a0, a1, e) : a0 + q, W0 = along ? w0 + p : lerpf(w0, w1, s), W1 = along ? w0 + q : lerpf(w0, w1, e);
        facing(fineAt(at(.5f * (A0 + A1), .5f * (W0 + W1)), NySkin::Wood), kUpY, at(A0, W0, y), at(A1, W0, y), at(A1, W1, y), at(A0, W1, y), col * (.82f + .36f * (float)((i * 5 + c * 3) % 7) / 7.0f));
    }
}
void Inner::coffers(NySkin skin, float a0, float a1, float w0, float w1, float y, int na, int nw, float deep, float half, const Vec3& beams, const Vec3& field) {
    ceiling(skin, a0, a1, w0, w1, y, field);
    auto bar3 = [&](float s0, float s1, float p0, float p1, float drop) {        // two sides and an underside
        const Vec3 c = at(.5f * (s0 + s1), .5f * (p0 + p1));
        Mesh& m = fineAt(c, skin);
        const float lo = y - drop;
        facing(m, -kUpY, at(s0, p0, lo), at(s1, p0, lo), at(s1, p1, lo), at(s0, p1, lo), beams);
        if (s1 - s0 > p1 - p0) { facing(m, kSouth, at(s0, p0, lo), at(s1, p0, lo), at(s1, p0, y), at(s0, p0, y), beams * .9f); facing(m, kNorth, at(s0, p1, lo), at(s1, p1, lo), at(s1, p1, y), at(s0, p1, y), beams * .9f); }
        else { facing(m, kWest, at(s0, p0, lo), at(s0, p1, lo), at(s0, p1, y), at(s0, p0, y), beams * .9f); facing(m, kEast, at(s1, p0, lo), at(s1, p1, lo), at(s1, p1, y), at(s1, p0, y), beams * .9f); }
    };
    for (int i = 0; i <= na; ++i) { const float a = lerpf(a0 + half, a1 - half, (float)i / (float)na); for (int c = 0, n = piecesOf(w1 - w0); c < n; ++c) bar3(a - half, a + half, lerpf(w0, w1, (float)c / (float)n), lerpf(w0, w1, (float)(c + 1) / (float)n), deep); }
    for (int i = 0; i <= nw; ++i) { const float w = lerpf(w0 + half, w1 - half, (float)i / (float)nw); for (int c = 0, n = piecesOf(a1 - a0); c < n; ++c) bar3(lerpf(a0, a1, (float)c / (float)n), lerpf(a0, a1, (float)(c + 1) / (float)n), w - half, w + half, deep - .02f); }
}
void Inner::roundHole(NySkin skin, float a0, float a1, float w0, float w1, float y, float r, const Vec3& flat, int sides, bool up) {
    const float ca = .5f * (a0 + a1), cw = .5f * (w0 + w1), ha = .5f * (a1 - a0), hw = .5f * (w1 - w0);
    const Vec3 c = at(ca, cw, y);
    Mesh& m = fineAt(c, skin);
    auto edge = [&](float t) {                                // straight out from the middle to the rectangle
        const float x = std::sin(t), z = std::cos(t), k = std::min(std::fabs(x) > 1e-5f ? ha / std::fabs(x) : 1e9f, std::fabs(z) > 1e-5f ? hw / std::fabs(z) : 1e9f);
        return c + Vec3(x * k, 0, z * k);
    };
    std::vector<float> turns;
    for (int i = 0; i < sides; ++i) turns.push_back(TWO_PI * (float)i / (float)sides);
    const float corner = std::atan2(ha, hw);
    for (float t : { corner, PI - corner, PI + corner, TWO_PI - corner }) turns.push_back(t);
    std::sort(turns.begin(), turns.end());
    turns.push_back(TWO_PI);
    for (size_t i = 0; i + 1 < turns.size(); ++i) {
        if (turns[i + 1] - turns[i] < 1e-3f) continue;
        facing(m, up ? kUpY : -kUpY, c + turned(turns[i]) * r, c + turned(turns[i + 1]) * r, edge(turns[i + 1]), edge(turns[i]), flat);
    }
}
void Inner::domed(NySkin skin, float a0, float a1, float w0, float w1, float y, float r, float rise, float eye, const Vec3& flat, const Vec3& dome, int sides) {
    roundHole(skin, a0, a1, w0, w1, y, r, flat, sides, false);
    const Vec3 c = at(.5f * (a0 + a1), .5f * (w0 + w1), y);
    std::vector<nymesh::Ring> p{ { r, 0 }, { r, .35f } };
    const int n = 5;
    const float top = std::acos(eye / r);
    for (int i = 1; i <= n; ++i) { const float t = top * (float)i / (float)n; p.push_back({ r * std::cos(t), .35f + (rise - .35f) * std::sin(t) / std::sin(top) }); }
    hollow(fineAt(c, skin), c, p, dome, sides);
}
void Inner::carpet(float a0, float a1, float w0, float w1, float y, const Vec3& col, const Vec3& border) {
    floor(NySkin::Plaster, a0, a1, w0, w1, y + .012f, border);
    const float e = std::min(.22f, .12f * std::min(a1 - a0, w1 - w0));
    floor(NySkin::Plaster, a0 + e, a1 - e, w0 + e, w1 - e, y + .024f, col);
    floor(NySkin::Plaster, a0 + 1.5f * e, a1 - 1.5f * e, w0 + 1.5f * e, w1 - 1.5f * e, y + .036f, border * .8f);
    floor(NySkin::Plaster, a0 + 1.8f * e, a1 - 1.8f * e, w0 + 1.8f * e, w1 - 1.8f * e, y + .048f, col * 1.08f);
}

// ================================= vaults =====================================
// A web is a pointed tunnel that runs from the middle to one side of the bay; it
// begins on the diagonals, where its neighbours are just as high.
void Inner::web(NySkin skin, const Vec3& centre, const Vec3& qa, const Vec3& qb, float spring, float rise, float point, const Vec3& col, const Vec3& ribCol, float ribHalf, int parts) {
    const Vec3 flat(1, 0, 1), c = centre * flat, a = qa * flat, b = qb * flat, M = (a + b) * .5f - c, E = (b - a) * .5f, low = c + kUpY * (spring - 3.0f);
    const float r = 1.0f + point, top = std::sqrt(r * r - point * point);
    auto high = [&](float x) { return spring + rise * std::sqrt(std::max(r * r - (x + point) * (x + point), 0.0f)) / top; };
    Mesh& m = fineAt(c + M * .5f, skin);
    Mesh& ribs = midAt(c + M * .5f, skin);
    for (int j = 0; j < parts; ++j) {
        const float x0 = (float)j / (float)parts, x1 = (float)(j + 1) / (float)parts;
        for (float s : { -1.0f, 1.0f }) {
            auto on = [&](float x, float t) { return c + M * t + E * (s * x) + kUpY * high(x); };
            const Vec3 A = on(x0, x0), B = on(x0, 1), C = on(x1, 1), D = on(x1, x1), towards = low - (B + C) * .5f, tint = col * (j & 1 ? .95f : 1.0f);
            if (j + 1 == parts) tri(m, towards, A, B, C, tint); else facing(m, towards, A, B, C, D, tint);
        }
        if (ribHalf <= 0) continue;
        // The rib as an edge of two faces; its back is in the vault.
        const Vec3 side = normalize(Vec3((a - c).z, 0, -(a - c).x)) * ribHalf, p = c + (a - c) * x0 + kUpY * high(x0), q = c + (a - c) * x1 + kUpY * high(x1), drop(0, -1.7f * ribHalf, 0);
        for (float s : { -1.0f, 1.0f }) facing(spring > 12 ? m : ribs, side * s - kUpY * ribHalf, p + side * s, q + side * s, q + drop, p + drop, ribCol * (s > 0 ? 1.0f : .93f));
    }
}
void Inner::vault(NySkin skin, const Vec3 q[4], float spring, float rise, float point, const Vec3& col, const Vec3& ribCol, float ribHalf, int parts) {
    const Vec3 c = (q[0] + q[1] + q[2] + q[3]) * .25f * Vec3(1, 0, 1);
    for (int k = 0; k < 4; ++k) web(skin, c, q[k], q[(k + 1) % 4], spring, rise, point, col, ribCol, ribHalf, parts);
    if (ribHalf > 0) ball(fineAt(c, skin), c + kUpY * (spring + rise - .7f * ribHalf), Vec3(2.6f, 1.6f, 2.6f) * ribHalf, ribCol, 4, 8);
}

// ================================= ways up ====================================
void Inner::flight(const Vec3& foot, const Vec3& dir, float hw, int steps, float rise, float tread, const Vec3& col, NySkin skin, float under) {
    const Face f(foot, -dir);                              // looks down the stair; d is minus the way up
    Mesh& m = fineAt(foot + dir * (.5f * tread * (float)steps), skin);
    for (int i = 0; i < steps; ++i) {
        const float d1 = -tread * (float)i, d0 = d1 - tread, y1 = rise * (float)(i + 1), y0 = y1 - rise;
        const float low = under > 0 ? std::max(0.0f, y0 - under) : 0.0f, next = under > 0 ? std::max(0.0f, y1 - under) : 0.0f;
        panel(m, f, -hw, hw, y0, y1 - .04f, d1, col * .82f);
        facing(m, kUpY, f.at(-hw, y1, d0), f.at(hw, y1, d0), f.at(hw, y1, d1 + .03f), f.at(-hw, y1, d1 + .03f), col);
        panel(m, f, -hw, hw, y1 - .04f, y1, d1 + .03f, col * 1.05f);
        for (float q : { -hw, hw }) facing(m, f.u * q, f.at(q, low, d1), f.at(q, y1, d1), f.at(q, y1, d0), f.at(q, next, d0), col * .9f);
        if (under > 0 && next > 0) facing(m, -kUpY - f.n * .3f, f.at(-hw, low, d1), f.at(hw, low, d1), f.at(hw, next, d0), f.at(-hw, next, d0), col * .75f);
        solid(f, -hw, hw, low, y1, d0, d1);
    }
    if (under > 0) {                                       // the back of the last step
        const float y = rise * (float)steps, d = -tread * (float)steps;
        const Face b(f.at(0, 0, d), -f.n);
        panel(m, b, -hw, hw, std::max(0.0f, y - under), y, 0, col * .8f);
    }
}

void Inner::rail(const Vec3& p, const Vec3& q, float h, Rail kind, bool solidToo) {
    const Vec3 run = q - p, flat(run.x, 0, run.z);
    const float len = length(flat);
    if (len < .05f) return;
    const Vec3 mid = (p + q) * .5f;
    const Vec3 col = kind == Rail::Brass ? kBrass : kind == Rail::Wood ? kWalnut : kIron * 1.4f, top = kind == Rail::Iron ? kIron * 1.4f : col;
    const NySkin skin = kind == Rail::Wood ? NySkin::Wood : NySkin::Metal;
    Mesh& m = midAt(mid, skin);
    Mesh& s = tinyAt(mid, skin);
    const Vec3 up(0, h, 0);
    if (kind == Rail::Wood) block(m, mid + up, run * .5f, normalizeSafe(cross(rightOfDir(normalize(flat)), run), kUpY) * -.04f, rightOfDir(normalize(flat)) * .05f, top);
    else rod(m, p + up, q + up, .03f, .03f, top, 6);
    if (kind != Rail::Brass) beam(m, p + kUpY * .1f, q + kUpY * .1f, .018f, col);
    const int posts = std::max(1, (int)std::lround(len / 2.2f)), bars = kind == Rail::Brass ? 0 : std::max(2, (int)std::lround(len / (float)posts / .16f));
    for (int i = 0; i <= posts; ++i) {
        const Vec3 c = lerp(p, q, (float)i / (float)posts);
        if (kind == Rail::Wood) lathe(m, c, { { .07f, 0 }, { .07f, .12f }, { .04f, .2f }, { .06f, .5f * h }, { .04f, .85f * h }, { .07f, h + .06f }, { 0, h + .12f } }, col, 8);
        else { rod(m, c, c + up, .024f, .024f, col, 6); ball(m, c + up + kUpY * .05f, Vec3(.045f, .045f, .045f), top, 3, 6); }
        if (i == posts) break;
        for (int k = 1; k < bars; ++k) {
            const Vec3 b = lerp(p, q, ((float)i + (float)k / (float)bars) / (float)posts);
            if (kind == Rail::Wood) rod(s, b + kUpY * .1f, b + up, .018f, .012f, col, 4); else beam(s, b + kUpY * .1f, b + up, .008f, col);
        }
        if (kind == Rail::Brass) for (float y : { .33f, .66f }) rod(s, c + up * y, lerp(p, q, (float)(i + 1) / (float)posts) + up * y, .012f, .012f, col, 5);
    }
    if (!solidToo) return;
    const Vec3 lo = minV(p, q), hi = maxV(p, q);
    out.solid(Vec3(.5f * (lo.x + hi.x), .5f * (lo.y + hi.y + h), .5f * (lo.z + hi.z)), Vec3(std::max(.5f * (hi.x - lo.x), .04f), .5f * (hi.y + h - lo.y), std::max(.5f * (hi.z - lo.z), .04f)), Surface::Metal);
}

// ================================ bookkeeping =================================
void Inner::room(const char* what, float a0, float a1, float w0, float w1, float y0, float y1, float ambient, float muffle) {
    NyRoom r;
    r.lo = at(a0, w0, y0); r.hi = at(a1, w1, y1);
    r.ambient = ambient; r.muffle = muffle;
    std::snprintf(r.name, sizeof r.name, "%s", what);
    out.rooms.push_back(r);
}
// What each counter sells, by a word in its name. Food that is carried away is the deli.
static ShopKind shopKindOf(const char* name) {
    static const struct { const char* word; ShopKind kind; } kSells[] = {
        { "museum shop", ShopKind::Books },  { "Books", ShopKind::Books },     { "Candles", ShopKind::Books },
        { "cafe", ShopKind::Coffee },        { "Burnt Bean", ShopKind::Coffee }, { "sweets", ShopKind::Bakery },
        { "bread", ShopKind::Bakery },       { "flowers", ShopKind::Flowers }, { "pans", ShopKind::Hardware },
        { "Kitchen", ShopKind::Diner },      { "oysters", ShopKind::Diner },   { "bar", ShopKind::Bar },
    };
    for (const auto& k : kSells) if (std::strstr(name, k.word)) return k.kind;
    return ShopKind::Deli;
}
void Inner::place(NyUse use, const Vec3& p, const Vec3& looks, const char* what, float radius, int id) {
    NyPlace k;
    k.use = use; k.pos = p; k.radius = radius; k.id = use == NyUse::Shop ? (int)shopKindOf(what) : id;
    k.yaw = std::atan2(looks.x, looks.z);
    std::snprintf(k.name, sizeof k.name, "%s", what);
    out.places.push_back(k);
}
void Inner::lift(const Vec3& p, const Vec3& looks, const Vec3& to, const char* what) {
    place(NyUse::Lift, p, looks, what, .9f);
    out.places.back().to = to;
}

// ================================ free shapes =================================
void bit(Mesh& m, const Face& f, float u, float y, float d, float hu, float hy, float hd, const Vec3& col) {
    block(m, f.at(u, y, d), f.u * hu, kUpY * hy, f.n * hd, col);
}
void ellipse(Mesh& m, const Face& f, float u, float y, float ru, float ry, float d, const Vec3& col, int sides) {
    for (int i = 0; i < sides; ++i) {
        const float s = TWO_PI * (float)i / (float)sides, e = TWO_PI * (float)(i + 1) / (float)sides;
        tri(m, f.n, f.at(u, y, d), f.at(u + std::sin(s) * ru, y + std::cos(s) * ry, d), f.at(u + std::sin(e) * ru, y + std::cos(e) * ry, d), col);
    }
}
void patch(Mesh& m, const Face& f, float d, const std::vector<P2>& c, const Vec3& col) {
    for (size_t i = 1; i + 1 < c.size(); ++i) tri(m, f.n, f.at(c[0].x, c[0].y, d), f.at(c[i].x, c[i].y, d), f.at(c[i + 1].x, c[i + 1].y, d), col);
}
void hollow(Mesh& m, const Vec3& c, const std::vector<Ring>& p, const Vec3& col, int sides, float s0, float s1) {
    for (size_t k = 0; k + 1 < p.size(); ++k)
        for (int i = 0; i < sides; ++i) {
            const Vec3 a = turned(lerpf(s0, s1, (float)i / (float)sides)), b = turned(lerpf(s0, s1, (float)(i + 1) / (float)sides));
            const Vec3 A = c + a * p[k].r + kUpY * p[k].y, B = c + b * p[k].r + kUpY * p[k].y, C = c + b * p[k + 1].r + kUpY * p[k + 1].y, D = c + a * p[k + 1].r + kUpY * p[k + 1].y;
            // Towards the axis where the wall is steep, up or down where it is flat.
            const Vec3 in = (a + b) * -(p[k + 1].y - p[k].y) + kUpY * (2.0f * (p[k + 1].r - p[k].r));
            if (p[k + 1].r < 1e-4f) tri(m, in, A, B, C, col); else if (p[k].r < 1e-4f) tri(m, in, A, C, D, col); else facing(m, in, A, B, C, D, col);
        }
}
void annulus(Mesh& m, const Vec3& c, float r0, float r1, const Vec3& c0, const Vec3& c1, int sides, bool up) {
    for (int i = 0; i < sides; ++i) {
        const Vec3 a = turned(TWO_PI * (float)i / (float)sides), b = turned(TWO_PI * (float)(i + 1) / (float)sides), n(0, up ? 1.0f : -1.0f, 0);
        if (r0 < 1e-3f) tri(m, n, c, c + a * r1, c + b * r1, i & 1 ? c1 : c0);
        else facing(m, n, c + a * r0, c + b * r0, c + b * r1, c + a * r1, i & 1 ? c1 : c0);
    }
}
void bent(Mesh& m, const std::vector<Vec3>& p, float r, const Vec3& col, int sides) {
    for (size_t i = 0; i + 1 < p.size(); ++i) rod(m, p[i], p[i + 1], r, r, col, sides);
}

} // namespace nyb
} // namespace pm
