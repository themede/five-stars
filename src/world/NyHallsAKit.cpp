#include "NyHallsAKit.h"
#include <algorithm>

namespace pm { namespace nya {
using namespace nymesh;
namespace { const Vec3 kUp(0, 1, 0); }

void Inside::lamp(const Vec3& q, float power, float range, const Vec3& colour) { s.out.lamps.push_back({ q, colour, power, range, 76, 0 }); }
NyPart& Patches::at(const Vec3& p) {
    const int x = (int)std::floor(p.x / m_size), z = (int)std::floor(p.z / m_size);
    for (Cell& c : m_cells) if (c.x == x && c.z == z) return c.part;
    m_cells.push_back({ x, z, NyPart{} });
    m_cells.back().part.range = m_range;
    return m_cells.back().part;
}
void Patches::into(NyDetail& d) {
    for (Cell& c : m_cells) if (!c.part.empty()) d.parts.push_back(std::move(c.part));
    m_cells.clear();
}
void Inside::glowLamp(const Vec3& q, float power, float range) { s.out.lamps.push_back({ q, Vec3(1.0f, .82f, .60f), power, range, 0, 0 }); }
void Inside::room(const Box3& b, float ambient, float muffle, const char* name) {
    NyRoom r;
    const Vec3 a = p.at(b.u0, b.y0, b.v0), c = p.at(b.u1, b.y1, b.v1);
    r.lo = Vec3(std::min(a.x, c.x), b.y0, std::min(a.z, c.z));
    r.hi = Vec3(std::max(a.x, c.x), b.y1, std::max(a.z, c.z));
    r.ambient = ambient; r.muffle = muffle;
    std::snprintf(r.name, sizeof r.name, "%s", name);
    s.out.rooms.push_back(r);
}
void Inside::place(NyUse use, float u, float y, float v, float turn, const char* name, int id, float radius) {
    NyPlace q;
    const Face f = stand(u, y, v, turn);
    q.use = use; q.pos = f.o; q.radius = radius; q.yaw = std::atan2(f.n.x, f.n.z); q.id = id;
    std::snprintf(q.name, sizeof q.name, "%s", name);
    s.out.places.push_back(q);
}
void Inside::lift(float u, float y, float v, float turn, float u1, float y1, float v1, const char* name) {
    place(NyUse::Lift, u, y, v, turn, name);
    s.out.places.back().to = p.at(u1, y1, v1);
}
Face Inside::stand(float u, float y, float v, float turn) const {
    const Vec3 n = p.in * -std::cos(turn) + p.r * std::sin(turn);
    return { p.at(u, y, v), cross(n, kUp), n, 0 };
}

// ---------------------------------------------------------------- the mass ---
void mass(Site& s, const Box3& whole, const std::vector<Box3>& voids, Surface kind) {
    std::vector<Box3> left{ whole }, next;
    for (const Box3& h : voids) {
        next.clear();
        for (const Box3& a : left) {
            const Box3 c{ std::max(a.u0, h.u0), std::min(a.u1, h.u1), std::max(a.y0, h.y0), std::min(a.y1, h.y1), std::max(a.v0, h.v0), std::min(a.v1, h.v1) };
            if (c.u1 - c.u0 < 1e-3f || c.y1 - c.y0 < 1e-3f || c.v1 - c.v0 < 1e-3f) { next.push_back(a); continue; }
            const Box3 bits[6] = {
                { a.u0, a.u1, a.y0, c.y0, a.v0, a.v1 }, { a.u0, a.u1, c.y1, a.y1, a.v0, a.v1 },     // under and over it
                { a.u0, a.u1, c.y0, c.y1, a.v0, c.v0 }, { a.u0, a.u1, c.y0, c.y1, c.v1, a.v1 },
                { a.u0, c.u0, c.y0, c.y1, c.v0, c.v1 }, { c.u1, a.u1, c.y0, c.y1, c.v0, c.v1 } };
            for (const Box3& b : bits)
                if (b.u1 - b.u0 > 1e-3f && b.y1 - b.y0 > 1e-3f && b.v1 - b.v0 > 1e-3f) next.push_back(b);
        }
        left.swap(next);
    }
    // Two that share a whole side are one.
    auto same = [](float a, float b) { return std::fabs(a - b) < 1e-3f; };
    for (bool again = true; again;) {
        again = false;
        for (size_t i = 0; i < left.size() && !again; ++i)
            for (size_t k = 0; k < left.size() && !again; ++k) {
                if (i == k) continue;
                Box3& a = left[i];
                const Box3& b = left[k];
                const bool u = same(a.u0, b.u0) && same(a.u1, b.u1), y = same(a.y0, b.y0) && same(a.y1, b.y1), v = same(a.v0, b.v0) && same(a.v1, b.v1);
                if (y && v && same(a.u1, b.u0)) a.u1 = b.u1;
                else if (u && v && same(a.y1, b.y0)) a.y1 = b.y1;
                else if (u && y && same(a.v1, b.v0)) a.v1 = b.v1;
                else continue;
                left.erase(left.begin() + (std::ptrdiff_t)k);
                again = true;
            }
    }
    for (const Box3& b : left)
        if (b.u1 - b.u0 > .07f && b.y1 - b.y0 > .07f && b.v1 - b.v0 > .07f) s.solid(b.u0, b.u1, b.y0, b.y1, b.v0, b.v1, kind);
}
void solidOn(Site& s, const Face& f, float x0, float x1, float y0, float y1, float d0, float d1, Surface k) {
    const Vec3 h = f.r * (.5f * (x1 - x0)), g = f.n * (.5f * (d1 - d0));
    s.out.solid(f.at(.5f * (x0 + x1), .5f * (y0 + y1), .5f * (d0 + d1)), Vec3(std::fabs(h.x) + std::fabs(g.x), .5f * (y1 - y0), std::fabs(h.z) + std::fabs(g.z)), k);
}
Box3 boxOf(const Plan& p, const Face& f, float x0, float x1, float y0, float y1, float d0, float d1) {
    const Vec3 a = f.at(x0, y0, d0) - p.o, b = f.at(x1, y1, d1) - p.o;
    const float ua = dot(a, p.r), ub = dot(b, p.r), va = dot(a, p.in), vb = dot(b, p.in);
    return { std::min(ua, ub), std::max(ua, ub), a.y, b.y, std::min(va, vb), std::max(va, vb) };
}

static NyRect ground(const Plan& p, float u0, float u1, float v0, float v1) {
    const Vec3 a = p.at(u0, 0, v0), b = p.at(u1, 0, v1);
    return { std::min(a.x, b.x), std::min(a.z, b.z), std::max(a.x, b.x), std::max(a.z, b.z) };
}
void cutGround(Site& s, float u0, float u1, float v0, float v1) { s.out.cuts.push_back(ground(s.plan, u0, u1, v0, v1)); }
void vaultGround(Site& s, float u0, float u1, float v0, float v1) { s.out.vaults.push_back(ground(s.plan, u0, u1, v0, v1)); }

// ------------------------------------------------------------------- walls ---
void crate(SimpleMeshData& m, const Face& f, float x0, float x1, float y0, float y1, float d0, float d1, const Vec3& col, unsigned skip) {
    bar(m, f, x0, x1, y0, y1, d0, d1, col, skip);
    facing(m, -f.n, f.at(x0, y0, d0), f.at(x1, y0, d0), f.at(x1, y1, d0), f.at(x0, y1, d0), col);
}
void holed(SimpleMeshData& m, const Face& f, float x0, float x1, float y0, float y1, const std::vector<Gap>& gaps, float d, const Vec3& col) {
    if (y1 - y0 < .005f) return;
    std::vector<NyRect> cut;
    for (const Gap& g : gaps) cut.push_back({ g.x0, g.y0, g.x1, g.y1 });
    for (const NyRect& r : nyWithout({ x0, y0, x1, y1 }, cut)) panel(m, f, r.x0, r.x1, r.z0, r.z1, d, col);
}
void reveal(SimpleMeshData& m, const Face& f, const Gap& g, float deep, const Vec3& col, bool sill) {
    facing(m, f.r, f.at(g.x0, g.y0, 0), f.at(g.x0, g.y0, -deep), f.at(g.x0, g.y1, -deep), f.at(g.x0, g.y1, 0), col);
    facing(m, -f.r, f.at(g.x1, g.y0, 0), f.at(g.x1, g.y0, -deep), f.at(g.x1, g.y1, -deep), f.at(g.x1, g.y1, 0), col);
    facing(m, -kUp, f.at(g.x0, g.y1, 0), f.at(g.x1, g.y1, 0), f.at(g.x1, g.y1, -deep), f.at(g.x0, g.y1, -deep), col * .9f);
    if (sill) facing(m, kUp, f.at(g.x0, g.y0, 0), f.at(g.x1, g.y0, 0), f.at(g.x1, g.y0, -deep), f.at(g.x0, g.y0, -deep), col);
}
void casing(SimpleMeshData& m, const Face& f, const Gap& g, float w, float out, const Vec3& col) {
    bar(m, f, g.x0 - w, g.x0, g.y0, g.y1, 0, out, col, kNoFoot | kNoTop);
    bar(m, f, g.x1, g.x1 + w, g.y0, g.y1, 0, out, col, kNoFoot | kNoTop);
    bar(m, f, g.x0 - w, g.x1 + w, g.y1, g.y1 + w, 0, out, col);
    bar(m, f, g.x0 - w - .06f, g.x1 + w + .06f, g.y1 + w, g.y1 + w + .10f, 0, out + .08f, col);
}
Face inner(const Plan& p, const Box3& b, int wall) {
    return wall == 0 ? p.back(b.u0, b.u1, b.v0) : wall == 1 ? p.left(b.u1, b.v0, b.v1) : wall == 2 ? p.front(b.u0, b.u1, b.v1) : p.right(b.u0, b.v0, b.v1);
}
float along(const Box3& b, int wall, float c) { return wall == 0 ? b.u1 - c : wall == 1 ? b.v1 - c : wall == 2 ? c - b.u0 : c - b.v0; }

std::vector<Gap> spans(float x0, float x1, float y, const std::vector<Gap>& gaps) {
    std::vector<NyRect> cut;
    for (const Gap& g : gaps) if (y > g.y0 - .01f && y < g.y1 + .01f) cut.push_back({ g.x0, -1, g.x1, 2 });
    std::vector<Gap> out;
    for (const NyRect& r : nyWithout({ x0, 0, x1, 1 }, cut)) out.push_back({ r.x0, r.x1, 0, 1 });
    return out;
}
void walls(Inside& h, NyPart& q, const Box3& b, const std::vector<Way>& ways, const Dress& k) {
    for (int i = 0; i < 4; ++i) {
        if (!(k.wallsDrawn >> i & 1)) continue;
        const Face f = inner(h.p, b, i);
        std::vector<Gap> g;
        for (const Way& w : ways) if (w.wall == i) { const float a = along(b, i, w.a), c = along(b, i, w.b); g.push_back({ std::min(a, c), std::max(a, c), w.y0, w.y1 }); }
        SimpleMeshData &m = q.of(k.skin), &t = q.of(k.dadoSkin);
        const float yd = b.y0 + k.dado;
        holed(m, f, 0, f.len, yd, b.y1, g, 0, k.wall);
        if (k.dado > 0) {
            holed(t, f, 0, f.len, b.y0, yd, g, .02f, k.dadoCol);
            std::vector<Gap> low;                                  // a door lower than the panelling still parts it
            for (const Gap& e : g) if (e.y0 < yd) low.push_back({ e.x0, e.x1, b.y0, yd });
            for (const Gap& e : spans(0, f.len, yd, low)) {
                const int in0 = e.x0 < .01f ? -1 : 0, in1 = e.x1 > f.len - .01f ? -1 : 0;
                moulding(t, f, e.x0, e.x1, yd - .06f, { { .02f, 0 }, { .07f, .03f }, { .07f, .08f }, { 0, .11f } }, k.dadoCol * 1.15f, in0, in1);
                const int n = std::max(1, (int)std::lround((e.x1 - e.x0) / 1.1f));      // raised panels
                if (e.x1 - e.x0 > .7f && k.dado > .8f)
                    for (int j = 0; j < n; ++j) { const float w = (e.x1 - e.x0) / (float)n, x = e.x0 + w * (float)j; bar(t, f, x + .13f, x + w - .13f, b.y0 + .32f, yd - .18f, .02f, .045f, k.dadoCol * 1.1f); }
            }
        }
        if (k.skirt > 0) for (const Gap& e : spans(0, f.len, b.y0 + .5f * k.skirt, g))
            moulding(t, f, e.x0, e.x1, b.y0, { { .05f, 0 }, { .05f, .75f * k.skirt }, { .02f, k.skirt } }, k.dado > 0 ? k.dadoCol * .8f : k.dadoCol, e.x0 < .01f ? -1 : 0, e.x1 > f.len - .01f ? -1 : 0);
        if (k.crown > 0) for (const Gap& e : spans(0, f.len, b.y1 - .5f * k.crown, g)) {
            const float o = k.crownOut, c = k.crown;
            moulding(m, f, e.x0, e.x1, b.y1 - c, { { 0, 0 }, { .12f * o, .05f * c }, { .15f * o, .35f * c }, { .5f * o, .55f * c }, { .55f * o, .72f * c }, { .95f * o, .8f * c }, { o, c } }, k.trim, e.x0 < .01f ? -1 : 0, e.x1 > f.len - .01f ? -1 : 0);
        }
    }
}
void lining(SimpleMeshData& m, SimpleMeshData& frames, const Face& f, float x0, float x1, float y0, float y1, int floors, const Grid& g, float deep, const Vec3& col, const Vec3& frame) {
    const int n = std::max(1, (int)std::lround((x1 - x0 - g.pier) / g.bay));
    const float step = (x1 - x0 - g.pier) / (float)n, clear = step - g.pier, fh = (y1 - y0) / (float)floors;
    for (int i = 0; i <= n; ++i) {
        const float x = x0 + step * (float)i;
        panel(m, f, x, x + g.pier, y0, y1, 0, col);
        if (i == n) break;
        const float a = x + g.pier, b = a + clear;
        for (int k = 0; k <= floors; ++k) {
            const float lo = k == 0 ? y0 : y0 + (float)k * fh - g.head, hi = k == floors ? y1 : y0 + (float)k * fh + g.sill;
            panel(m, f, a, b, lo, hi, 0, col);
            if (k == floors) break;
            reveal(m, f, { a, b, hi, y0 + (float)(k + 1) * fh - g.head }, deep, col * .92f, true);
            for (int j = 0; j <= g.panes; ++j) { const float c = a + clear * (float)j / (float)g.panes; bar(frames, f, std::max(a, c - .04f), std::min(b, c + .04f), hi, y0 + (float)(k + 1) * fh - g.head, -deep, -deep + .08f, frame, kNoTop | kNoFoot); }
            const float mid = hi + .55f * (y0 + (float)(k + 1) * fh - g.head - hi);
            bar(frames, f, a, b, mid - .03f, mid + .03f, -deep, -deep + .06f, frame, kNoEnds);
        }
    }
}

// ------------------------------------------------------ floors and ceilings ---
void flat(Inside& h, SimpleMeshData& m, float u0, float u1, float v0, float v1, float y, bool up, const Vec3& col) {
    facing(m, kUp * (up ? 1.0f : -1.0f), h.at(u0, y, v0), h.at(u1, y, v0), h.at(u1, y, v1), h.at(u0, y, v1), col);
}
void coffers(Inside& h, NyPart& q, const Box3& b, float y, int nu, int nv, float rib, float deep, const Vec3& col, const Vec3& pan, bool rosette) {
    SimpleMeshData& m = q.of(NySkin::Plaster);
    const float su = (b.u1 - b.u0) / (float)nu, sv = (b.v1 - b.v0) / (float)nv, r = .5f * rib;
    for (int i = 0; i <= nu; ++i) { const float u = b.u0 + su * (float)i; flat(h, m, std::max(b.u0, u - r), std::min(b.u1, u + r), b.v0, b.v1, y, false, col); }
    for (int k = 0; k <= nv; ++k) for (int i = 0; i < nu; ++i) {
        const float v = b.v0 + sv * (float)k, u = b.u0 + su * (float)i;
        flat(h, m, u + r, u + su - r, std::max(b.v0, v - r), std::min(b.v1, v + r), y, false, col);
    }
    for (int i = 0; i < nu; ++i) for (int k = 0; k < nv; ++k) {
        const float u0 = b.u0 + su * (float)i + r, u1 = u0 + su - rib, v0 = b.v0 + sv * (float)k + r, v1 = v0 + sv - rib, e = .22f * std::min(su, sv);
        // One step in, then the pan.
        const int steps = deep < .45f ? 1 : 2;                     // a low one has a single step
        for (int j = 0; j < steps; ++j) {
            const float a = e * .5f * (float)j, y0 = y + deep * (float)j / (float)steps, y1 = y0 + deep / (float)steps;
            const Box3 c{ u0 + a, u1 - a, y0, y1, v0 + a, v1 - a };
            for (int w = 0; w < 4; ++w) { const Face f = inner(h.p, c, w); panel(m, f, 0, f.len, y0, y1, 0, col * (j ? .88f : .95f)); }
            if (j + 1 < steps) {
                const float t = .5f * e;
                flat(h, m, c.u0, c.u1, c.v0, c.v0 + t, y1, false, col); flat(h, m, c.u0, c.u1, c.v1 - t, c.v1, y1, false, col);
                flat(h, m, c.u0, c.u0 + t, c.v0 + t, c.v1 - t, y1, false, col); flat(h, m, c.u1 - t, c.u1, c.v0 + t, c.v1 - t, y1, false, col);
            } else flat(h, m, c.u0, c.u1, c.v0, c.v1, y1, false, pan);
        }
        if (rosette) {
            const Vec3 c = h.at(.5f * (u0 + u1), y + deep, .5f * (v0 + v1));
            for (int j = 0; j < 8; ++j) {
                const float t = TWO_PI * (float)j / 8.0f, z = TWO_PI * ((float)j + .5f) / 8.0f, w = TWO_PI * ((float)j - .5f) / 8.0f;
                auto d = [](float a) { return Vec3(std::sin(a), 0, std::cos(a)); };
                facing(m, -kUp, c - kUp * .1f, c + d(w) * (.5f * e) - kUp * .04f, c + d(t) * e - kUp * .02f, c + d(z) * (.5f * e) - kUp * .04f, kGold);
            }
        }
    }
}

void cove(Inside& h, NyPart& q, const Box3& b, float y, int steps, float in, float up, const Vec3& col, const Vec3& pan, const Vec3& edge) {
    SimpleMeshData &m = q.of(NySkin::Plaster), &e = q.of(NySkin::Metal);
    Box3 c = b;
    for (int i = 0; i < steps; ++i) {
        const Box3 n{ c.u0 + in, c.u1 - in, y, y + up, c.v0 + in, c.v1 - in };
        flat(h, m, c.u0, c.u1, c.v0, n.v0, y, false, col); flat(h, m, c.u0, c.u1, n.v1, c.v1, y, false, col);
        flat(h, m, c.u0, n.u0, n.v0, n.v1, y, false, col); flat(h, m, n.u1, c.u1, n.v0, n.v1, y, false, col);
        for (int w = 0; w < 4; ++w) {
            const Face f = inner(h.p, n, w);
            panel(m, f, 0, f.len, y, y + up, 0, col * .85f);
            bar(e, f, 0, f.len, y - .05f, y + .09f, 0, .05f, edge, 0);
            panel(q.glow, f, .1f, f.len - .1f, y + .12f, y + .20f, .012f, kWarm * .55f);
        }
        c = n;
        y += up;
    }
    flat(h, m, c.u0, c.u1, c.v0, c.v1, y, false, pan);
}
Vec3 inPlan(const Plan& p, const Vec3& q) { return Vec3(dot(q - p.o, p.r), q.y, dot(q - p.o, p.in)); }

// ------------------------------------------------------------------ stairs ---
void flight(Inside& h, SimpleMeshData& m, const Face& f, float wide, float high, int steps, float tread, float base, const Vec3& col, const Vec3& riser) {
    const float w = .5f * wide, rise = high / (float)steps;
    for (int i = 0; i < steps; ++i) {
        const float d0 = tread * (float)i, d1 = d0 + tread, a = rise * (float)i, b = a + rise;
        panel(m, { f.o, -f.r, -f.n, 0 }, -w, w, a, b - .03f, -d0, riser);
        // The tread's nosing stands a little proud of the riser.
        facing(m, -f.n, f.at(-w, b - .03f, d0 - .02f), f.at(w, b - .03f, d0 - .02f), f.at(w, b, d0 - .02f), f.at(-w, b, d0 - .02f), col * .8f);
        facing(m, kUp, f.at(-w, b, d0 - .02f), f.at(w, b, d0 - .02f), f.at(w, b, d1), f.at(-w, b, d1), col);
        for (float e : { -1.0f, 1.0f }) facing(m, f.r * e, f.at(e * w, base, d0), f.at(e * w, base, d1), f.at(e * w, b, d1), f.at(e * w, b, d0), riser * .9f);
        solidOn(h.s, f, -w, w, base, b, d0, d1, Surface::Stone);
    }
}
void railing(Inside& h, const Vec3& a, const Vec3& b, float high, Rail kind, bool solid) {
    const Vec3 way = b - a, level(way.x, 0, way.z);
    const float run = length(level), slope = way.y;
    const Vec3 d = normalizeSafe(level, Vec3(1, 0, 0)), n(d.z, 0, -d.x);
    const int posts = std::max(1, (int)std::lround(run / (kind == Rail::Marble ? 2.6f : 2.0f)));
    NyPart& q = h.thing((a + b) * .5f);
    SimpleMeshData &metal = q.of(NySkin::Metal), &stone = q.of(NySkin::Stone);
    auto on = [&](float t, float y) { return a + way * t + kUp * y; };
    const Vec3 dark = kind == Rail::Cable ? kSteel : kIron * 1.4f, top = kind == Rail::Cable ? kSteel * 1.1f : kBrass;
    if (kind == Rail::Marble) {                                 // slabs pierced with a ring between piers
        for (int i = 0; i <= posts; ++i) { const Vec3 c = on((float)i / (float)posts, 0); block(stone, c + kUp * (.5f * high), d * .16f, kUp * (.5f * high), n * .16f, kMarble); }
        for (int i = 0; i < posts; ++i) {
            const Vec3 e = on((float)i / (float)posts, 0) + d * .16f, g = on((float)(i + 1) / (float)posts, 0) - d * .16f, half = (g - e) * .5f, c = (e + g) * .5f;
            block(stone, c + kUp * .11f, half, kUp * .11f, n * .11f, kMarble * .95f);
            block(stone, c + kUp * (high - .09f), half * 1.02f, kUp * .09f, n * .15f, kMarble * 1.05f);
            for (int j = 0; j < 5; ++j) {                      // balusters: two wedges foot to foot, open where the rails hide it
                const Vec3 x = c + (g - e) * (((float)j + .5f) / 5.0f - .5f) + kUp * (.5f * high);
                for (float z : { -1.0f, 1.0f }) for (int w = 0; w < 4; ++w) {
                    const Vec3 o = w == 0 ? d : w == 1 ? n : w == 2 ? -d : -n, t = cross(kUp, o), far_ = kUp * (z * (.5f * high - .19f));
                    facing(stone, o, x + o * .11f - t * .11f, x + o * .11f + t * .11f, x + far_ + o * .05f + t * .05f, x + far_ + o * .05f - t * .05f, kMarble * .94f);
                }
            }
        }
    } else {
        beam(metal, on(0, high), on(1, high), .032f, top);
        if (kind != Rail::Cable) beam(metal, on(0, .10f), on(1, .10f), .016f, dark);
        for (int i = 0; i <= posts; ++i) { const float t = (float)i / (float)posts; beam(metal, on(t, 0), on(t, high), .024f, dark); }
        for (int i = 0; i < posts; ++i) {
            const float t0 = (float)i / (float)posts, dt = 1.0f / (float)posts;
            if (kind == Rail::Cable) { for (int j = 1; j < 6; ++j) if (i == 0) beam(metal, on(0, high * (float)j / 6.0f), on(1, high * (float)j / 6.0f), .008f, dark); }
            else if (kind == Rail::Iron) {
                for (int j = 1; j < 9; ++j) if (j != 4 && j != 5) for (float e : { -1.0f, 1.0f }) {      // flat bars, on both sides: a round one costs twice that
                    const Vec3 c = on(t0 + dt * (float)j / 9.0f, 0) + n * (.006f * e), w = d * .010f;
                    facing(metal, n * e, c - w + kUp * .10f, c + w + kUp * .10f, c + w + kUp * high, c - w + kUp * high, dark);
                }
                const Vec3 c = on(t0 + .5f * dt, .5f * high);
                for (int j = 0; j < 6; ++j) {                    // a wheel in the middle of each length
                    auto rim = [&](int k) { const float w = TWO_PI * (float)k / 6.0f; return c + d * (.24f * std::cos(w)) + kUp * (.34f * std::sin(w) + slope * .24f * std::cos(w) / std::max(run, .1f)); };
                    beam(metal, rim(j), rim(j + 1), .010f, kBrass);
                }
            } else for (int j = 0; j < 4; ++j) {                 // zigzags one inside the other
                const float x0 = t0 + dt * (float)j / 4.0f, x1 = x0 + dt / 8.0f, x2 = x0 + dt / 4.0f;
                for (float e : { .0f, .22f }) { beam(metal, on(x0, .12f + e), on(x1, high - .30f + e), .012f, e > 0 ? top : dark); beam(metal, on(x1, high - .30f + e), on(x2, .12f + e), .012f, e > 0 ? top : dark); }
            }
        }
    }
    if (!solid) return;
    const int cuts = std::max(1, (int)std::ceil(std::fabs(slope) / .8f));
    for (int i = 0; i < cuts; ++i) {
        const Vec3 e = on((float)i / (float)cuts, 0), g = on((float)(i + 1) / (float)cuts, 0);
        const float lo = std::min(e.y, g.y), hi = std::max(e.y, g.y) + high;
        const Vec3 c = (e + g) * .5f;
        h.s.out.solid(Vec3(c.x, .5f * (lo + hi), c.z), Vec3(.5f * std::fabs(g.x - e.x) + .06f, .5f * (hi - lo), .5f * std::fabs(g.z - e.z) + .06f), kind == Rail::Marble ? Surface::Stone : Surface::Metal);
    }
}

// ------------------------------------------------------------------- doors ---
void openDoors(Site& s, const Face& f, float x0, float x1, float y0, float y1, float d, const Vec3& frame) {
    NyPart& p = s.fine.at(f.at(.5f * (x0 + x1), 0, d));
    SimpleMeshData& m = p.of(NySkin::Metal);
    const float head = std::min(y1, y0 + 2.45f), c = .08f, leaf = .5f * (x1 - x0) - c;
    for (float x : { x0, x1 - c }) crate(m, f, x, x + c, y0, y1, d - .06f, d + .06f, frame, kNoFoot | kNoTop);
    if (y1 > head + .25f) {
        crate(m, f, x0 + c, x1 - c, head, head + .16f, d - .06f, d + .08f, frame, kNoEnds);
        panel(p.glow, f, x0 + c, x1 - c, head + .16f, y1, d, kRoom * 2.6f);
        for (int i = 1; i < 4; ++i) { const float x = lerpf(x0, x1, .25f * (float)i); crate(m, f, x - .025f, x + .025f, head + .16f, y1, d - .03f, d + .03f, frame, kNoFoot | kNoTop); }
    }
    // Leaves: a frame, a kicking plate and a bar to push, stood back against the jambs.
    for (float e : { -1.0f, 1.0f }) {
        const float x = e < 0 ? x0 + c + .03f : x1 - c - .03f, a = std::max(d - .08f - leaf, d - 1.25f), b = d - .08f;
        auto rail = [&](float ya, float yb, float da, float db) { crate(m, f, x - .02f, x + .02f, ya, yb, da, db, frame, 0); };
        rail(y0 + .02f, y0 + .35f, a, b); rail(head - .14f, head - .03f, a, b);
        rail(y0 + .35f, head - .14f, a, a + .09f); rail(y0 + .35f, head - .14f, b - .09f, b);
        rod(m, f.at(x - e * .07f, y0 + 1.05f, a + .12f), f.at(x - e * .07f, y0 + 1.05f, b - .12f), .018f, .018f, kBrass, 6);
    }
}

Box3 lifts(Inside& h, const Face& f, float x0, float step, int count, int open, float y, LiftArt art) {
    const float w = 1.5f, high = 2.45f;
    NyPart& q = h.thing(f.at(x0 + .5f * step * (float)count, 0, 0));
    SimpleMeshData &m = q.of(NySkin::Metal), &wood = q.of(NySkin::Wood);
    const Vec3 frame = art == LiftArt::Fan ? kSteel : art == LiftArt::Sunrise ? kBrass : kBronze;
    for (int i = 0; i < count; ++i) {
        const float a = x0 + step * (float)i, b = a + w, c = .5f * (a + b);
        casing(m, f, { a, b, y, y + high }, .12f, .07f, frame);
        // The floor it is at, on a half dial, and the button.
        for (int k = 0; k < 7; ++k) { const float t = PI * ((float)k + .5f) / 7.0f; const Vec3 v = f.r * std::cos(t) + kUp * std::sin(t), o = f.at(c, y + high + .34f, .05f); block(m, o + v * .26f, v * .05f, cross(v, f.n) * .012f, f.n * .01f, frame); }
        beam(m, f.at(c, y + high + .34f, .07f), f.at(c + (i & 1 ? .14f : -.17f), y + high + .52f, .07f), .010f, kGold);
        bar(m, f, b + .24f, b + .36f, y + 1.05f, y + 1.35f, 0, .025f, frame);
        for (float t : { 1.13f, 1.27f }) rod(q.glow, f.at(b + .30f, y + t, .025f), f.at(b + .30f, y + t, .035f), .028f, .028f, kWarm * .7f, 8);
        if (i == open) continue;
        SimpleMeshData& leaf = art == LiftArt::Fan ? wood : m;
        const Vec3 ground = art == LiftArt::Fan ? Vec3(.20f, .085f, .035f) : art == LiftArt::Sunrise ? Vec3(.22f, .19f, .14f) : kBronze * 1.2f;
        reveal(m, f, { a, b, y, y + high }, .12f, frame * .8f);
        panel(leaf, f, a, b, y, y + high, -.12f, ground);
        bar(m, f, c - .006f, c + .006f, y, y + high, -.12f, -.11f, kBlack, kNoEnds);
        const Vec3 o = f.at(c, y + .10f, -.11f);
        if (art == LiftArt::Sunrise) {                              // rays behind a stepped tower
            for (int k = 0; k < 13; ++k) {
                const float t = PI * (.07f + .86f * (float)k / 12.0f), l = std::min(1.95f, .66f / std::max(.05f, std::fabs(std::cos(t))));
                const Vec3 v = f.r * std::cos(t) + kUp * std::sin(t);
                if (k != 6) block(m, o + v * (.5f * (l + .35f)), v * (.5f * (l - .35f)), cross(v, f.n) * .014f, f.n * .008f, k & 1 ? kGold : kSteel);
            }
            const float hw[5] = { .42f, .32f, .22f, .13f, .05f }, top[5] = { .55f, .95f, 1.45f, 1.75f, 2.15f };
            for (int k = 0; k < 5; ++k) for (float e : { -1.0f, 1.0f }) bar(m, f, e < 0 ? c - hw[k] : c + .008f, e < 0 ? c - .008f : c + hw[k], y + .10f + (k ? top[k - 1] : 0), y + .10f + top[k], -.12f, -.09f, kSteel * (1.0f - .08f * (float)k), 0);
        } else if (art == LiftArt::Fan) {                           // a flower opening upward, in five woods
            static const Vec3 veneer[5] = { { .46f, .28f, .11f }, { .11f, .045f, .02f }, { .58f, .42f, .20f }, { .30f, .12f, .05f }, { .50f, .20f, .07f } };
            for (int r = 0; r < 4; ++r) {
                const float r0 = .16f + .42f * (float)r, r1 = r0 + .40f;
                const int n = 5 + 2 * r;
                for (int k = 0; k < n; ++k) {
                    const float t0 = PI * (.5f + ((float)k - .5f * (float)n) * .115f / (.55f + .30f * (float)r)), t1 = PI * (.5f + ((float)k + 1 - .5f * (float)n) * .115f / (.55f + .30f * (float)r)), tm = .5f * (t0 + t1);
                    auto pt = [&](float rad, float t) { return f.at(clampf(c + rad * .8f * std::cos(t), a + .02f, b - .02f), y + .12f + rad * std::sin(t), -.112f); };
                    const Vec3 leafs[4] = { pt(r0, t0), pt(r0, t1), pt(r1, tm + .4f * (t1 - tm)), pt(r1, tm + .4f * (t0 - tm)) };
                    for (int j = 1; j < 3; ++j)                    // the frame cuts some petals down to nothing
                        if (length(cross(leafs[j] - leafs[0], leafs[j + 1] - leafs[0])) > 1e-4f) tri(wood, f.n, leafs[0], leafs[j], leafs[j + 1], veneer[(k * 2 + r) % 5]);
                }
            }
            for (float e : { -1.0f, 1.0f }) beam(m, f.at(c + e * .04f, y + .05f, -.105f), f.at(c + e * .55f, y + 2.35f, -.105f), .010f, kSteel);
        } else for (int k = 0; k < 10; ++k) bar(m, f, a + .15f * (float)k + .05f, a + .15f * (float)k + .10f, y + .1f, y + high - .1f, -.12f, -.105f, kBronze * 2.0f, 0);
    }
    if (open < 0) return {};
    // The car that is here: panelled, a rail round it, a lit ceiling.
    const float a = x0 + step * (float)open, b = a + w, back = -1.95f;
    const Face car = f.moved(a, 0);
    const Vec3 inside = art == LiftArt::Fan ? Vec3(.34f, .16f, .07f) : art == LiftArt::Sunrise ? kWalnut * 1.8f : Vec3(.40f, .36f, .29f);
    reveal(wood, car, { 0, w, y, y + high }, -back, inside);
    panel(wood, car, 0, w, y, y + high, back, inside * .9f);
    for (int k = 0; k < 3; ++k) bar(wood, car, .08f + .46f * (float)k, .50f + .46f * (float)k, y + 1.12f, y + 2.2f, back, back + .02f, inside * 1.25f);
    rod(m, car.at(.05f, y + .95f, back + .09f), car.at(w - .05f, y + .95f, back + .09f), .022f, .022f, frame, 6);
    facing(q.of(NySkin::Stone), kUp, car.at(0, y + .02f, back), car.at(w, y + .02f, back), car.at(w, y + .02f, .02f), car.at(0, y + .02f, .02f), kBlack * 2.5f);
    facing(q.glow, -kUp, car.at(.25f, y + high - .02f, back + .3f), car.at(w - .25f, y + high - .02f, back + .3f), car.at(w - .25f, y + high - .02f, -.4f), car.at(.25f, y + high - .02f, -.4f), kWarm * .55f);
    for (int k = 0; k < 8; ++k) rod(q.glow, car.at(w - .012f, y + 1.0f + .09f * (float)(k / 2), -.55f - .10f * (float)(k & 1)), car.at(w - .03f, y + 1.0f + .09f * (float)(k / 2), -.55f - .10f * (float)(k & 1)), .025f, .025f, kWarm * .6f, 6);
    return boxOf(h.p, f, a, b, y, y + high + .1f, back, .02f);
}

void shopfront(Inside& h, const Face& f, float x0, float x1, float high, const char* name, const Vec3& frame, const Vec3& board, bool doorLeft) {
    NyPart& q = h.thing(f.at(.5f * (x0 + x1), 0, 0));
    SimpleMeshData &m = q.of(NySkin::Metal), &w = q.of(NySkin::Wood);
    const float dw = 1.35f, sill = .62f, head = high - .85f, a = doorLeft ? x0 + .12f : x1 - .12f - dw, l = doorLeft ? a + dw : x0, r = doorLeft ? x1 : a;
    crate(w, f, x0, x1, head, high, -.12f, .05f, board, kNoTop);
    crate(w, f, x0 - .02f, x1 + .02f, head - .07f, head, -.14f, .10f, frame, 0);
    letters(m, f, .5f * (x0 + x1), head + .26f, std::min(.36f, .36f * (x1 - x0 - .5f) / textWidth(name, .36f)), name, .06f, kGold);
    crate(w, f, l, r, 0, sill, -.12f, .02f, board * .8f);
    crate(w, f, l, r, sill, sill + .05f, -.3f, .06f, frame, 0);
    const int n = std::max(1, (int)std::lround((r - l) / 1.3f));
    for (int i = 0; i <= n; ++i) { const float x = lerpf(l, r, (float)i / (float)n); crate(m, f, x - .03f, x + .03f, sill + .05f, head - .07f, -.08f, 0, frame, kNoTop | kNoFoot); }
    for (float x : { x0, x1 }) crate(w, f, x - .06f, x + .06f, 0, head - .07f, -.12f, .04f, frame, kNoTop | kNoFoot);
    crate(m, f, l, r, head - .55f, head - .51f, -.08f, 0, frame, 0);
    if (r - l > .2f) solidOn(h.s, f, l, r, 0, high, -.12f, .04f, Surface::Glass);
    solidOn(h.s, f, x0, x1, head - .05f, high, -.12f, .05f, Surface::Wood);
}

// ------------------------------------------------------------------ lights ---
void pendant(Inside& h, const Vec3& from, float drop, float r, Light kind, float power) {
    NyPart& q = h.thing(from);
    SimpleMeshData& m = q.of(NySkin::Metal);
    const Vec3 c = from - kUp * drop;
    auto ring = [](float a) { return Vec3(std::sin(a), 0, std::cos(a)); };
    if (kind != Light::Dish) rod(m, c + kUp * (.25f * r), from, .018f, .018f, kIron, 6);
    lathe(m, from - kUp * .16f, { { .05f, 0 }, { .16f, .10f }, { .18f, .15f } }, kBrass, 10);
    float low = r;
    if (kind == Light::Rings) {                                    // two hoops of bare globes
        for (int t = 0; t < 2; ++t) {
            const float rr = r * (t ? .58f : 1.0f), y = t ? .55f * r : 0.0f;
            const int n = t ? 6 : 12;
            lathe(m, c + kUp * y, { { rr - .02f, -.06f }, { rr + .05f, -.05f }, { rr + .05f, .05f }, { rr - .02f, .06f }, { rr - .02f, -.06f } }, kBrass, 14);
            for (int i = 0; i < n; ++i) {
                const Vec3 d = ring(TWO_PI * (float)i / (float)n);
                ball(q.glow, c + d * rr + kUp * (y - .14f), Vec3(.09f, .105f, .09f), kWarm * .8f, 2, 6);
                if (i % 2 == 0) beam(m, c + d * rr + kUp * y, c + kUp * (y + .75f * r), .009f, kBrass);
            }
        }
        lathe(m, c, { { 0, .1f * r }, { .10f, .16f * r }, { .05f, .3f * r }, { .11f, .7f * r }, { .03f, 1.1f * r } }, kBrass, 10);
        low = .3f;
    } else if (kind == Light::Lantern) {
        lathe(q.glow, c, { { .55f * r, -.8f * r }, { r, .6f * r } }, kWarm * .7f, 8);
        lathe(m, c, { { 0, -1.25f * r }, { .2f * r, -1.0f * r }, { .62f * r, -.86f * r }, { .62f * r, -.78f * r } }, kBronze, 8);
        lathe(m, c, { { 1.1f * r, .58f * r }, { 1.1f * r, .72f * r }, { .5f * r, 1.05f * r }, { .1f * r, 1.5f * r } }, kBronze, 8);
        for (int i = 0; i < 8; ++i) { const Vec3 d = ring(TWO_PI * (float)i / 8.0f); beam(m, c + d * (.58f * r) - kUp * (.8f * r), c + d * (1.02f * r) + kUp * (.6f * r), .02f, kBronze); }
        low = 1.4f * r;
    } else if (kind == Light::Tiers) {                             // drums one under the other
        for (int t = 0; t < 3; ++t) {
            const float rr = r * (1.0f - .30f * (float)t), y = .42f * r - .42f * r * (float)t;
            lathe(q.glow, c, { { rr, y - .30f * r }, { rr, y } }, kWarm * (.75f - .08f * (float)t), 16);
            lathe(m, c, { { 0, y - .36f * r }, { rr + .05f, y - .36f * r }, { rr + .05f, y - .29f * r }, { 0, y - .29f * r } }, kSteel, 16);
        }
        lathe(m, c, { { r + .05f, .42f * r }, { r + .05f, .49f * r }, { .4f * r, .62f * r }, { 0, .64f * r } }, kSteel, 16);
        low = r;
    } else if (kind == Light::Sputnik) {
        ball(m, c, Vec3(.14f, .14f, .14f), kBrass, 6, 10);
        for (int i = 0; i < 18; ++i) {                             // evenly over a ball, by the golden angle
            const float y = 1.0f - 2.0f * ((float)i + .5f) / 18.0f, a = 2.39996f * (float)i, k = std::sqrt(1.0f - y * y), l = r * (i % 3 ? 1.0f : .72f);
            const Vec3 d(k * std::sin(a), y, k * std::cos(a));
            rod(m, c, c + d * l, .010f, .010f, kBrass, 5);
            ball(q.glow, c + d * l, Vec3(.07f, .07f, .07f), kWarm * .8f, 4, 6);
        }
    } else if (kind == Light::Dish) {
        lathe(q.glow, c, { { 0, -.32f * r }, { .5f * r, -.26f * r }, { .85f * r, -.10f * r }, { r, .10f * r } }, kWarm * .6f, 16);
        lathe(m, c, { { r, .08f * r }, { r + .04f, .10f * r }, { r + .04f, .16f * r }, { r - .02f, .18f * r } }, kBronze, 16);
        lathe(m, c, { { 0, -.46f * r }, { .07f * r, -.38f * r }, { .12f * r, -.31f * r } }, kBronze, 8);
        for (int i = 0; i < 3; ++i) rod(m, c + ring(TWO_PI * (float)i / 3.0f) * r + kUp * (.12f * r), from - kUp * .1f, .010f, .010f, kBronze, 5);
        low = .55f * r;
    } else {
        ball(q.glow, c, Vec3(r, r, r), kWarm * .75f, 6, 10);
        lathe(m, c, { { .5f * r, .86f * r }, { .42f * r, 1.1f * r }, { 0, 1.3f * r } }, kBronze, 8);
    }
    if (power > 0) h.lamp(c - kUp * (low + .1f), power, clampf(8.0f + power * .045f, 9.0f, 20.0f));
}
void sconce(Inside& h, const Face& f, float x, float y, float z, Light kind) {
    NyPart& q = h.thing(f.at(x, 0, 0));
    SimpleMeshData& m = q.of(NySkin::Metal);
    if (kind == Light::Tiers) {                                     // a fan of lit slats on a steel shield
        for (int i = -2; i <= 2; ++i) { const float hh = z * (1.0f - .22f * (float)std::abs(i)); bar(q.glow, f, x + .12f * z * (float)i - .05f * z, x + .12f * z * (float)i + .05f * z, y, y + hh, .03f, .14f * z, kWarm * .6f); }
        bar(m, f, x - .34f * z, x + .34f * z, y - .12f * z, y, 0, .20f * z, kSteel, 0);
        bar(m, f, x - .2f * z, x + .2f * z, y - .3f * z, y - .12f * z, 0, .12f * z, kSteel, 0);
        return;
    }
    const Vec3 c = f.at(x, y, .28f * z);
    lathe(m, f.at(x, y - .35f * z, .03f), { { 0, 0 }, { .10f * z, .05f }, { .10f * z, .3f * z }, { 0, .35f * z } }, kBronze, 8);
    rod(m, f.at(x, y - .2f * z, .03f), c - kUp * (.2f * z), .025f * z, .025f * z, kBronze, 6);
    ball(q.glow, c, Vec3(.17f * z, .20f * z, .17f * z), kWarm * .75f, 4, 7);
    lathe(m, c, { { .03f, -.30f * z }, { .11f * z, -.17f * z } }, kBronze, 8);
}
void deskLamp(NyPart& q, const Vec3& o, const Vec3& along_, const Vec3& shade) {
    SimpleMeshData& m = q.of(NySkin::Metal);
    const Vec3 n = cross(kUp, along_);
    lathe(m, o, { { .10f, 0 }, { .10f, .025f }, { .015f, .06f }, { .015f, .36f } }, kBrass, 6);
    // A trough of glass, green outside, lit beneath.
    const Vec3 c = o + kUp * .42f;
    for (float e : { -1.0f, 1.0f }) {
        facing(m, n * e + kUp, c - along_ * .19f, c + along_ * .19f, c + along_ * .19f + n * (e * .11f) - kUp * .07f, c - along_ * .19f + n * (e * .11f) - kUp * .07f, shade);
        tri(m, along_ * e, c + along_ * (e * .19f), c + along_ * (e * .19f) + n * .11f - kUp * .07f, c + along_ * (e * .19f) - n * .11f - kUp * .07f, shade);
    }
    facing(q.glow, -kUp, c - along_ * .18f + n * .10f - kUp * .065f, c + along_ * .18f + n * .10f - kUp * .065f, c + along_ * .18f - n * .10f - kUp * .065f, c - along_ * .18f - n * .10f - kUp * .065f, kWarm * .8f);
}

// --------------------------------------------------------------- furniture ---
void chair(NyPart& q, const Face& f, Seat kind, const Vec3& col) {
    SimpleMeshData &w = q.of(NySkin::Wood), &m = q.of(NySkin::Metal), &c = q.of(NySkin::Plaster);
    const Vec3 o = f.o;
    auto at = [&](float x, float y, float d) { return o + f.r * x + kUp * y + f.n * d; };
    if (kind == Seat::Slat) {
        crate(w, f, -.21f, .21f, .43f, .47f, -.20f, .22f, col, 0);
        for (float x : { -.18f, .18f }) { beam(w, at(x, 0, .19f), at(x, .43f, .19f), .02f, col * .85f); beam(w, at(x, 0, -.21f), at(x, .92f, -.25f), .02f, col * .85f); }
        crate(w, f, -.17f, .17f, .80f, .92f, -.265f, -.24f, col, kNoEnds);
        crate(w, f, -.17f, .17f, .60f, .67f, -.25f, -.23f, col, kNoEnds);
    } else if (kind == Seat::Shell) {
        block(c, at(0, .44f, 0), f.r * .23f, kUp * .02f, f.n * .22f, col);
        block(c, at(0, .66f, -.24f), f.r * .23f, kUp * .20f - f.n * .04f, (f.n + kUp * .19f) * .015f, col);
        for (float x : { -1.0f, 1.0f }) for (float d : { -1.0f, 1.0f }) beam(m, at(x * .22f, 0, d * .21f), at(x * .15f, .43f, d * .14f), .011f, kSteel);
    } else if (kind == Seat::Stool) {
        lathe(m, o, { { .20f, 0 }, { .20f, .03f }, { .03f, .06f }, { .03f, .62f } }, kSteel, 7);
        lathe(m, o, { { .16f, .24f }, { .17f, .25f } }, kSteel, 7);
        lathe(c, o, { { .17f, .62f }, { .19f, .70f }, { .15f, .74f }, { 0, .74f } }, col, 9);
    } else {                                                        // a deep one, for a lounge
        const size_t from = c.verts.size();
        crate(c, f, -.40f, .40f, .10f, .36f, -.38f, .40f, col * .85f, 0);
        crate(c, f, -.27f, .27f, .36f, .46f, -.28f, .41f, col * 1.12f);
        for (float e : { -1.0f, 1.0f }) crate(c, f, e < 0 ? -.42f : .27f, e < 0 ? -.27f : .42f, .20f, .60f, -.40f, .38f, col);
        block(c, at(0, .62f, -.36f), f.r * .42f, kUp * .32f - f.n * .05f, f.n * .09f + kUp * .015f, col);
        for (float x : { -.33f, .33f }) for (float d : { -.31f, .33f }) beam(w, at(x, 0, d), at(x, .10f, d), .025f, kWalnut);
        smooth(c, from, .9f);
    }
}
void roundTable(NyPart& q, const Vec3& o, float r, const Vec3& top, bool cloth) {
    if (cloth) {                                                    // linen to the knee, in folds
        SimpleMeshData& c = q.of(NySkin::Plaster);
        const int n = 14;
        for (int i = 0; i < n; ++i) {
            auto rim = [&](int k, float y, float grow) { const float t = TWO_PI * (float)(k % n) / (float)n; return o + Vec3(std::sin(t), 0, std::cos(t)) * (r + grow * (k & 1 ? 1.0f : .25f)) + kUp * y; };
            const Vec3 a = rim(i, .75f, 0), b = rim(i + 1, .75f, 0);
            tri(c, kUp, o + kUp * .75f, a, b, top);
            facing(c, a + b - o * 2.0f - kUp * 1.5f, a, b, rim(i + 1, .28f, .09f), rim(i, .28f, .09f), top * .93f);
        }
        lathe(q.of(NySkin::Ironwork), o, { { .24f, 0 }, { .05f, .05f }, { .05f, .3f } }, kIron, 7);
        return;
    }
    lathe(q.of(NySkin::Ironwork), o, { { .26f * std::min(1.4f, r / .4f), 0 }, { .04f, .06f }, { .04f, .70f } }, kIron, 7);
    lathe(q.of(NySkin::Stone), o, { { r - .03f, .70f }, { r, .74f }, { 0, .74f } }, top, 14);
}
void pew(Inside& h, float u, float y, float v, float turn, float len, const Vec3& wood) {
    const Face f = h.stand(u, y, v, turn);
    SimpleMeshData& w = h.thing(f.o).of(NySkin::Wood);
    const float a = .5f * len;
    for (float e : { -1.0f, 1.0f }) {
        const Face g{ f.o, f.r * e, f.n * e, 0 };
        block(w, g.at(0, .44f, .30f), g.r * a, kUp * .025f + g.n * .0f, g.n * .23f, wood);
        block(w, g.at(0, .80f, .06f), g.r * a, kUp * .36f - g.n * .05f, g.n * .02f + kUp * .003f, wood * 1.05f);
        crate(w, g, -a, a, 0, .42f, .06f, .10f, wood * .7f);
    }
    crate(w, f, -a, a, 1.14f, 1.22f, -.10f, .10f, wood * 1.15f, 0);
    const int n = std::max(1, (int)std::lround(len / 2.2f));
    for (int i = 0; i <= n; ++i) {                                  // arms divide it into seats and close its ends
        const float x = lerpf(-a, a, (float)i / (float)n);
        crate(w, f, x - .03f, x + .03f, 0, .66f, -.54f, .54f, wood * .85f);
        crate(w, f, x - .045f, x + .045f, .66f, .71f, -.56f, .56f, wood * 1.1f, 0);
    }
    solidOn(h.s, f, -a, a, 0, .46f, -.54f, .54f);
    solidOn(h.s, f, -a, a, .46f, 1.22f, -.10f, .10f);
}
void counter(Inside& h, const Face& f, float x0, float x1, float high, float deep, NySkin skin, const Vec3& body, const Vec3& top, int panels) {
    NyPart& q = h.thing(f.at(.5f * (x0 + x1), 0, 0));
    SimpleMeshData& m = q.of(skin);
    crate(m, f, x0, x1, 0, high - .05f, -deep, 0, body, kNoFoot | kNoTop);
    crate(q.of(NySkin::Stone), f, x0 - .05f, x1 + .05f, high - .05f, high, -deep - .03f, .07f, top, 0);
    crate(q.of(NySkin::Enamel), f, x0, x1, 0, .10f, -deep, .015f, kBlack * 1.6f);
    const float w = (x1 - x0) / (float)std::max(1, panels);
    for (int i = 0; i < panels; ++i) bar(m, f, x0 + w * (float)i + .08f, x0 + w * (float)(i + 1) - .08f, .20f, high - .18f, 0, .03f, body * 1.3f);
    solidOn(h.s, f, x0, x1, 0, high, -deep, 0, nyBase(skin) == NySkin::Stone ? Surface::Stone : Surface::Wood);
}
void till(NyPart& q, const Face& f, float x, float y, float d) {
    SimpleMeshData& m = q.of(NySkin::Metal);
    crate(m, f, x - .2f, x + .2f, y, y + .16f, d - .2f, d + .2f, kBronze * 1.6f);
    crate(m, f, x - .16f, x + .16f, y + .16f, y + .42f, d + .02f, d + .16f, kBrass);
    panel(q.glow, f, x - .11f, x + .11f, y + .30f, y + .38f, d + .165f, Vec3(.30f, .34f, .20f));
    for (int i = 0; i < 9; ++i) { const Vec3 c = f.at(x - .10f + .10f * (float)(i % 3), y + .165f, d - .15f + .06f * (float)(i / 3)); rod(m, c, c + kUp * .02f, .018f, .018f, kMarble, 6); }
}
void palm(Inside& h, float u, float y, float v, float high, const Vec3& pot) {
    const Vec3 o = h.at(u, y, v);
    NyPart& q = h.thing(o);
    SimpleMeshData& g = q.of(NySkin::Grass);
    lathe(q.of(NySkin::Stone), o, { { .22f, 0 }, { .20f, .06f }, { .32f, .42f }, { .34f, .52f }, { .28f, .52f }, { 0, .46f } }, pot, 12);
    for (int i = 0; i < 3; ++i) { const float a = 2.1f * (float)i; rod(q.of(NySkin::Wood), o + Vec3(.05f * std::sin(a), .45f, .05f * std::cos(a)), o + Vec3(.12f * std::sin(a), .45f + .35f * high, .12f * std::cos(a)), .022f, .016f, Vec3(.28f, .22f, .12f), 5); }
    for (int i = 0; i < 13; ++i) {                                  // fronds arching over, folded along the rib
        const float a = 2.39996f * (float)i, lift = .55f + .45f * h.s.rnd(), out = .35f + .28f * high * (1.25f - lift) + .2f * h.s.rnd();
        const Vec3 d(std::sin(a), 0, std::cos(a)), sd = cross(kUp, d);
        const Vec3 p0 = o + kUp * (.45f + .30f * high) + d * .05f, p1 = p0 + d * (.5f * out) + kUp * (.55f * high * lift), p2 = p0 + d * out + kUp * (.42f * high * lift);
        const Vec3 col = Vec3(.45f, .75f, .40f) * (.75f + .4f * h.s.rnd());
        const float w = .09f + .03f * high;
        for (float e : { 1.0f, -1.0f }) {
            const Vec3 n0 = (cross(p1 - p0, sd)) * e, n1 = (cross(p2 - p1, sd)) * e;
            facing(g, n0, p0 - sd * .02f, p0 + sd * .02f, p1 + sd * w, p1 - sd * w, col);
            tri(g, n1, p1 - sd * w, p1 + sd * w, p2, col);
        }
    }
}
void books(Inside& h, const Face& f, float x0, float x1, float y0, int shelves, float shelf, float bookWidth, const Vec3& wood) {
    static const Vec3 spine[8] = { { .24f, .05f, .035f }, { .05f, .10f, .07f }, { .06f, .07f, .15f }, { .30f, .21f, .10f }, { .13f, .075f, .04f }, { .42f, .36f, .25f }, { .10f, .10f, .10f }, { .28f, .13f, .05f } };
    const int cases = std::max(1, (int)std::lround((x1 - x0) / 1.6f));
    const float w = (x1 - x0) / (float)cases, high = shelf * (float)shelves + .12f;
    for (int i = 0; i < cases; ++i) {
        const float a = x0 + w * (float)i, b = a + w;
        NyPart& q = h.thing(f.at(.5f * (a + b), 0, 0));
        SimpleMeshData &m = q.of(NySkin::Wood), &c = q.of(NySkin::Plaster);
        panel(m, f, a, b, y0, y0 + high, .03f, wood * .45f);
        bar(m, f, a, a + .06f, y0, y0 + high, .03f, .36f, wood, kNoFoot);
        if (i == cases - 1) bar(m, f, b - .06f, b, y0, y0 + high, .03f, .36f, wood, kNoFoot);
        for (int k = 0; k <= shelves; ++k) bar(m, f, a + .06f, b, y0 + shelf * (float)k + (k ? .08f : 0.0f), y0 + shelf * (float)k + .12f, .03f, .345f, wood, kNoEnds);
        for (int k = 0; k < shelves; ++k) {
            // Sets stand together: a run keeps its binding for some volumes.
            float x = a + .08f;
            int kind = (int)(h.s.rnd() * 8.0f), left = 0;
            float tall = .8f;
            const float y = y0 + shelf * (float)k + .12f;
            while (x < b - .05f) {
                if (left-- <= 0) { kind = (int)(h.s.rnd() * 7.99f); left = 1 + (int)(h.s.rnd() * 4.0f); tall = .62f + .28f * h.s.rnd(); if (h.s.rnd() < .06f) { x += .12f; continue; } }
                const float bw = std::min(b - .02f - x, bookWidth * (.65f + .7f * h.s.rnd()));
                if (bw < .02f) break;
                panel(c, f, x, x + bw - .008f, y, y + (shelf - .06f) * tall, .29f + .03f * h.s.rnd(), spine[kind] * (.8f + .5f * h.s.rnd()));
                x += bw;
            }
        }
    }
}
void stock(Inside& h, const Face& f, float x0, float x1, float y0, int rows, float row, float deep, Goods kind, const Vec3& wood) {
    NyPart& q = h.thing(f.at(.5f * (x0 + x1), 0, 0));
    SimpleMeshData &w = q.of(NySkin::Wood), &c = q.of(NySkin::Plaster), &m = q.of(NySkin::Metal);
    static const Vec3 paint[7] = { { .52f, .08f, .05f }, { .06f, .16f, .36f }, { .60f, .44f, .10f }, { .10f, .28f, .15f }, { .62f, .58f, .48f }, { .36f, .12f, .24f }, { .58f, .28f, .08f } };
    const float high = row * (float)rows;
    panel(w, f, x0, x1, y0, y0 + high, .02f, wood * .55f);
    for (float x : { x0, x1 - .04f }) bar(w, f, x, x + .04f, y0, y0 + high + .05f, .02f, deep, wood);
    for (int k = 0; k <= rows; ++k) bar(w, f, x0 + .04f, x1 - .04f, y0 + row * (float)k, y0 + row * (float)k + .035f, .02f, deep, wood, kNoEnds);
    const float pitch = kind == Goods::Bottles ? .20f : kind == Goods::Hats ? .42f : kind == Goods::Flowers ? .34f : kind == Goods::Boxes ? .34f : kind == Goods::Papers ? .27f : .24f;
    const int n = std::max(1, (int)((x1 - x0 - .12f) / pitch));
    for (int k = 0; k < rows; ++k) for (int i = 0; i < n; ++i) {
        const float x = x0 + .06f + (x1 - x0 - .12f) * ((float)i + .5f) / (float)n, y = y0 + row * (float)k + .035f, d = .58f * deep, z = h.s.rnd();
        const Vec3 col = paint[(i / 3 + k * 2 + (int)(z * 1.4f)) % 7], o = f.at(x, y, d);
        if (z > .94f) continue;                                    // sold
        switch (kind) {
        case Goods::Bottles: { const Vec3 g = i % 5 < 2 ? Vec3(.05f, .12f, .05f) : i % 5 < 4 ? Vec3(.22f, .09f, .02f) : Vec3(.30f, .34f, .34f); lathe(m, o, { { .046f, 0 }, { .046f, .19f }, { .015f, .24f }, { .015f, .31f } }, g, 4); panel(c, f, x - .03f, x + .03f, y + .05f, y + .14f, d + .044f, kLinen * (.7f + .3f * z)); break; }
        case Goods::Boxes: { const float t = row * (.45f + .4f * z); crate(c, f, x - .14f, x + .14f, y, y + t, d - .13f, d + .12f, col); panel(c, f, x - .09f, x + .09f, y + .35f * t, y + .6f * t, d + .124f, kLinen * .8f); break; }
        case Goods::Tins: lathe(m, o, { { .07f, 0 }, { .07f, .15f + .08f * z }, { 0, .16f + .08f * z } }, col, 7); break;
        case Goods::Hats: lathe(c, o, { { .17f, .0f }, { .175f, .015f }, { .095f, .03f }, { .085f, .13f }, { 0, .125f } }, col * .5f, 9); break;
        case Goods::Flowers:
            lathe(m, o, { { .08f, 0 }, { .12f, .24f }, { 0, .23f } }, kSteel * .7f, 6);
            for (int j = 0; j < 4; ++j) { const float a = 2.4f * (float)j, r = .035f + .03f * (float)j; blob(c, o + Vec3(std::sin(a) * r, .33f + .05f * h.s.rnd(), std::cos(a) * r), f.r * .055f, kUp * .045f, f.n * .055f, paint[(i * 2 + k + (j & 1)) % 7], 2, 4); }
            lathe(q.of(NySkin::Grass), o, { { .05f, .2f }, { .14f, .31f }, { 0, .33f } }, Vec3(.5f, .8f, .5f), 6);
            break;
        case Goods::Papers: block(c, f.at(x, y + .15f, d - .05f), f.r * .11f, kUp * .15f - f.n * .05f, f.n * .012f, kLinen * .9f); panel(c, { f.at(x, y + .04f, d), f.r, normalize(f.n + kUp * .33f), 0 }, -.09f, .09f, .10f, .22f, .0f, col); break;
        case Goods::Sweets: lathe(m, o, { { .07f, 0 }, { .085f, .16f }, { .05f, .20f } }, col * 1.1f, 6); lathe(m, o, { { .055f, .20f }, { 0, .25f } }, kBrass, 6); break;
        }
    }
}
void dial(SimpleMeshData& metal, SimpleMeshData& glow, const Vec3& c, const Vec3& r, const Vec3& n, float R, const Vec3& rim) {
    auto d = [&](float t) { return r * std::sin(t) + kUp * std::cos(t); };
    const int seg = 20;
    for (int i = 0; i < seg; ++i) {
        const float a = TWO_PI * (float)i / (float)seg, b = TWO_PI * (float)(i + 1) / (float)seg;
        tri(glow, n, c, c + d(a) * R, c + d(b) * R, Vec3(.46f, .43f, .34f));
        facing(metal, n, c + d(a) * R + n * .04f, c + d(b) * R + n * .04f, c + d(b) * (1.13f * R) + n * .04f, c + d(a) * (1.13f * R) + n * .04f, rim);
        facing(metal, -(d(a) + d(b)), c + d(a) * R, c + d(b) * R, c + d(b) * R + n * .04f, c + d(a) * R + n * .04f, rim);
        facing(metal, d(a) + d(b), c + d(a) * (1.13f * R) - n * .06f, c + d(b) * (1.13f * R) - n * .06f, c + d(b) * (1.13f * R) + n * .04f, c + d(a) * (1.13f * R) + n * .04f, rim);
    }
    for (int i = 0; i < 12; ++i) { const Vec3 v = d(TWO_PI * (float)i / 12.0f); const float l = i % 3 ? .06f : .11f; block(metal, c + v * ((.92f - l) * R) + n * .01f, v * (l * R), cross(v, n) * (.022f * R), n * .004f, kBlack); }
    const float hands[2] = { TWO_PI * 10.15f / 12.0f, TWO_PI * 9.0f / 60.0f };       // the hour of the clock outside
    for (int i = 0; i < 2; ++i) { const Vec3 v = d(hands[i]); const float l = i ? .42f : .28f; block(metal, c + v * ((l - .08f) * R) + n * (.02f + .008f * (float)i), v * (l * R), cross(v, n) * (.03f * R), n * .004f, kBlack); }
}
void stanchions(Inside& h, const std::vector<Vec3>& posts, const Vec3& rope) {
    for (size_t i = 0; i < posts.size(); ++i) {
        const Vec3& o = posts[i];
        NyPart& q = h.thing(o);
        lathe(q.of(NySkin::Bronze), o, { { .15f, 0 }, { .15f, .02f }, { .03f, .06f }, { .022f, .90f }, { .045f, .93f }, { 0, 1.0f } }, kBrass, 7);
        if (!i) continue;
        const Vec3 a = posts[i - 1] + kUp * .88f, b = o + kUp * .88f;
        Vec3 last = a;
        for (int k = 1; k <= 6; ++k) { const float t = (float)k / 6.0f; const Vec3 e = lerp(a, b, t) - kUp * (.9f * t * (1 - t)); beam(q.of(NySkin::Plaster), last, e, .016f, rope); last = e; }
    }
}
void painting(Inside& h, const Face& f, float cx, float y0, float w, float high, Picture kind, const Vec3& frame) {
    NyPart& q = h.thing(f.at(cx, 0, 0));
    SimpleMeshData& c = q.of(NySkin::Plaster);
    auto rnd = [&](float a, float b) { return h.rnd(a, b); };
    const float x0 = cx - .5f * w, x1 = cx + .5f * w, y1 = y0 + high, d = .05f;
    const float t = kind == Picture::Harbour || kind >= Picture::Portrait ? .13f : .035f;
    SimpleMeshData& edge = q.of(t > .1f ? NySkin::Metal : NySkin::Wood);
    bar(edge, f, x0 - t, x1 + t, y0 - t, y0, 0, d + .03f, frame); bar(edge, f, x0 - t, x1 + t, y1, y1 + t, 0, d + .03f, frame);
    bar(edge, f, x0 - t, x0, y0, y1, 0, d + .03f, frame, kNoTop | kNoFoot); bar(edge, f, x1, x1 + t, y0, y1, 0, d + .03f, frame, kNoTop | kNoFoot);
    static const Vec3 hot[6] = { { .60f, .10f, .05f }, { .66f, .34f, .06f }, { .10f, .16f, .38f }, { .07f, .08f, .10f }, { .64f, .60f, .50f }, { .16f, .36f, .30f } };
    const int base = (int)rnd(0, 5.99f);
    auto patch = [&](float a, float b, float lo, float hi, const Vec3& col, float up) { panel(c, f, clampf(a, x0, x1), clampf(b, x0, x1), clampf(lo, y0, y1), clampf(hi, y0, y1), d + up, col); };
    if (kind == Picture::Fields) {                                  // soft slabs of colour on a ground
        patch(x0, x1, y0, y1, hot[base] * .8f, 0);
        float y = y0 + .06f * high;
        for (int i = 0; i < 3; ++i) { const float hh = high * rnd(.16f, .40f); if (y + hh > y1 - .04f * high) break; const Vec3 col = hot[(base + 1 + i * 2) % 6]; for (int k = 0; k < 3; ++k) { const float e = .05f * w + .015f * w * (float)k; patch(x0 + e, x1 - e, y + e * .3f, y + hh - e * .3f, lerp(hot[base] * .8f, col, .55f + .22f * (float)k), .003f + .003f * (float)(k + 3 * i)); } y += hh + .04f * high; }
    } else if (kind == Picture::Bars) {
        patch(x0, x1, y0, y1, kLinen, 0);
        float x = x0;
        for (int i = 0; x < x1; ++i) { const float b = w * rnd(.02f, .16f); if (i & 1) patch(x, x + b, y0, y1, hot[(base + i) % 6], .004f); x += b; }
        patch(x0, x1, y0 + high * .30f, y0 + high * .36f, kBlack, .008f);
        patch(x0 + .55f * w, x1, y0 + high * .70f, y0 + high * .88f, hot[(base + 3) % 6], .010f);
    } else if (kind == Picture::Discs) {
        patch(x0, x1, y0, y1, hot[(base + 4) % 6] * .9f, 0);
        for (int i = 0; i < 5; ++i) {
            const float r = std::min(w, high) * rnd(.10f, .26f);
            const Vec3 o = f.at(rnd(x0 + r, x1 - r), rnd(y0 + r, y1 - r), d + .004f + .003f * (float)i), col = hot[(base + i) % 6];
            for (int k = 0; k < 20; ++k) { const float a = TWO_PI * (float)k / 20.0f, b = TWO_PI * (float)(k + 1) / 20.0f; tri(c, f.n, o, o + (f.r * std::cos(a) + kUp * std::sin(a)) * r, o + (f.r * std::cos(b) + kUp * std::sin(b)) * r, i & 1 && k >= 10 ? col * .5f : col); }
        }
    } else if (kind == Picture::Strokes) {                          // thrown paint: long thin quads over a pale ground
        patch(x0, x1, y0, y1, Vec3(.58f, .54f, .44f), 0);
        for (int i = 0; i < 34; ++i) {
            const Vec3 o = f.at(rnd(x0 + .18f * w, x1 - .18f * w), rnd(y0 + .2f * high, y1 - .2f * high), d + .003f + .0006f * (float)i);
            const float a = rnd(0, PI), l = std::min(w, high) * rnd(.06f, .18f);
            const Vec3 v = f.r * std::cos(a) + kUp * std::sin(a), n = cross(v, f.n) * rnd(.006f, .035f);
            facing(c, f.n, o - v * l - n, o + v * l - n * .4f, o + v * l + n * .4f, o - v * l + n, i % 3 ? kBlack * 1.2f : hot[(base + i) % 6]);
        }
    } else if (kind == Picture::Harbour) {                          // evening over the river, ferries on it
        for (int i = 0; i < 7; ++i) patch(x0, x1, y0 + high * (.40f + .60f * (float)i / 7.0f), y0 + high * (.40f + .60f * (float)(i + 1) / 7.0f), lerp(Vec3(.62f, .36f, .14f), Vec3(.12f, .18f, .30f), (float)i / 6.0f), 0);
        for (int i = 0; i < 4; ++i) patch(x0, x1, y0 + high * .10f * (float)i, y0 + high * .10f * (float)(i + 1), lerp(Vec3(.05f, .09f, .11f), Vec3(.26f, .22f, .16f), (float)i / 3.0f), 0);
        for (int i = 0; i < 22; ++i) { const float a = x0 + w * (float)i / 22.0f, hh = high * (.03f + .22f * rnd(.1f, 1.0f) * std::exp(-9.0f * (((float)i / 22.0f - .6f) * ((float)i / 22.0f - .6f)))); patch(a, a + w / 22.0f, y0 + .40f * high, y0 + .40f * high + hh, Vec3(.10f, .10f, .13f) * rnd(.8f, 1.5f), .004f); }
        for (int i = 0; i < 2; ++i) { const float a = x0 + w * (.18f + .42f * (float)i), l = w * .13f, y = y0 + high * (.24f - .10f * (float)i); patch(a, a + l, y, y + .035f * high, kBlack, .006f); patch(a + .15f * l, a + .8f * l, y + .035f * high, y + .06f * high, kLinen, .006f); patch(a + .42f * l, a + .52f * l, y + .06f * high, y + .10f * high, hot[0], .006f); }
    } else if (kind == Picture::Hills) {                            // a valley and its river, one range behind the other
        for (int i = 0; i < 6; ++i) patch(x0, x1, y0 + high * (.45f + .55f * (float)i / 6.0f), y0 + high * (.45f + .55f * (float)(i + 1) / 6.0f), lerp(Vec3(.62f, .52f, .34f), Vec3(.24f, .34f, .42f), (float)i / 5.0f), 0);
        for (int r = 0; r < 4; ++r) {
            const float lift = .62f - .17f * (float)r, a0 = rnd(0, 6), a1 = rnd(0, 6);
            const Vec3 col = lerp(Vec3(.27f, .33f, .36f), Vec3(.10f, .15f, .06f), (float)r / 3.0f);
            const int n = 18;
            auto top = [&](int i) { const float x = (float)i / (float)n; return y0 + high * clampf(lift + .09f * std::sin(7.0f * x + a0) + .04f * std::sin(17.0f * x + a1), 0.02f, .97f); };
            for (int i = 0; i < n; ++i) { const float xa = x0 + w * (float)i / (float)n, xb = x0 + w * (float)(i + 1) / (float)n, z = d + .003f * (float)(r + 1); facing(c, f.n, f.at(xa, y0, z), f.at(xb, y0, z), f.at(xb, top(i + 1), z), f.at(xa, top(i), z), col * (i & 1 ? 1.0f : .95f)); }
        }
        for (int i = 0; i < 5; ++i) { const float s = 1.0f - .17f * (float)i, x = cx + .12f * w * std::sin(1.4f * (float)i), y = y0 + .055f * high * (float)i; patch(x - .10f * w * s, x + .10f * w * s, y, y + .058f * high, Vec3(.42f, .44f, .40f) * (1.0f - .07f * (float)i), .016f); }
        for (int i = 0; i < 9; ++i) { const float x = rnd(x0 + .05f * w, x1 - .05f * w), y = y0 + rnd(.04f, .22f) * high, s = high * rnd(.05f, .10f); tri(c, f.n, f.at(x - .4f * s, y, d + .019f), f.at(x + .4f * s, y, d + .019f), f.at(x, y + 2 * s, d + .019f), Vec3(.05f, .09f, .04f)); }
    } else if (kind == Picture::Chart) {                            // the island on old paper, streets and soundings
        patch(x0, x1, y0, y1, Vec3(.54f, .46f, .30f), 0);
        patch(x0 + .03f * w, x1 - .03f * w, y0 + .04f * high, y1 - .04f * high, Vec3(.40f, .43f, .36f), .003f);
        const int n = 16;
        auto half = [&](int i) { const float t = (float)i / (float)n; return high * (.02f + .17f * std::sin(PI * std::min(1.0f, .08f + t)) * (1.0f + .25f * std::sin(9.0f * t))); };
        auto mid = [&](int i) { return y0 + high * (.5f + .10f * std::sin(3.0f * (float)i / (float)n)); };
        for (int i = 0; i < n; ++i) { const float xa = x0 + w * (.08f + .84f * (float)i / (float)n), xb = x0 + w * (.08f + .84f * (float)(i + 1) / (float)n); facing(c, f.n, f.at(xa, mid(i) - half(i), d + .006f), f.at(xb, mid(i + 1) - half(i + 1), d + .006f), f.at(xb, mid(i + 1) + half(i + 1), d + .006f), f.at(xa, mid(i) + half(i), d + .006f), Vec3(.58f, .50f, .33f)); if (i) patch(xa - .002f * w, xa + .002f * w, mid(i) - half(i), mid(i) + half(i), Vec3(.24f, .15f, .09f), .009f); }
        for (float e : { -.4f, 0.0f, .4f }) for (int i = 0; i < n; ++i) beam(c, f.at(x0 + w * (.08f + .84f * (float)i / (float)n), mid(i) + e * half(i), d + .008f), f.at(x0 + w * (.08f + .84f * (float)(i + 1) / (float)n), mid(i + 1) + e * half(i + 1), d + .008f), .0015f * w, Vec3(.24f, .15f, .09f));
        const Vec3 o = f.at(x0 + .86f * w, y0 + .24f * high, d + .008f);   // the rose of winds
        for (int k = 0; k < 8; ++k) { const float a = TWO_PI * (float)k / 8.0f; const Vec3 v = f.r * std::cos(a) + kUp * std::sin(a), s = cross(v, f.n); tri(c, f.n, o + s * (.015f * high), o - s * (.015f * high), o + v * (high * (k & 1 ? .08f : .14f)), k & 1 ? Vec3(.40f, .10f, .06f) : Vec3(.10f, .12f, .16f)); }
    } else {                                                        // someone important, dark coat, dark room
        patch(x0, x1, y0, y1, Vec3(.075f, .055f, .035f), 0);
        const float s = std::min(w, high);
        auto oval = [&](float ox, float oy, float rx, float ry, const Vec3& col, float up) { for (int k = 0; k < 16; ++k) { const float a = TWO_PI * (float)k / 16.0f, b = TWO_PI * (float)(k + 1) / 16.0f; tri(c, f.n, f.at(ox, oy, d + up), f.at(clampf(ox + rx * std::cos(a), x0, x1), std::max(y0, oy + ry * std::sin(a)), d + up), f.at(clampf(ox + rx * std::cos(b), x0, x1), std::max(y0, oy + ry * std::sin(b)), d + up), col); } };
        oval(cx, y0 + .16f * high, .40f * s, .40f * s, base & 1 ? Vec3(.03f, .035f, .05f) : Vec3(.14f, .03f, .03f), .004f);
        oval(cx, y0 + .40f * high, .10f * s, .13f * s, kLinen * .8f, .007f);
        oval(cx, y0 + .62f * high, .155f * s, .19f * s, base & 2 ? Vec3(.40f, .36f, .32f) : Vec3(.12f, .06f, .03f), .010f);
        oval(cx + .01f * s, y0 + .585f * high, .125f * s, .165f * s, Vec3(.46f, .27f, .17f), .013f);
    }
}
void sign(Inside& h, const Face& f, float cx, float y, float size, const std::string& t, const Vec3& board, const Vec3& ink, bool lit) {
    NyPart& q = h.thing(f.at(cx, 0, 0));
    const float w = .5f * textWidth(t, size) + .5f * size;
    crate(q.of(NySkin::Metal), f, cx - w, cx + w, y - .4f * size, y + 1.4f * size, 0, .09f, board, 0);
    print(lit ? q.glow : q.of(NySkin::Metal), f, cx - w + .5f * size, y, size, t, .096f, ink);
}

} } // namespace pm::nya
