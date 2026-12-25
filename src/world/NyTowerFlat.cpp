// See NyTowerFlat.h: a stretch of a storey divided into rooms, the rooms joined, and
// the floor of a room shared out among its furniture.
#include "NyTowerFlat.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace pm { namespace nytower { namespace homes {
using namespace nymesh;
using namespace towercore;

namespace {
float lowOf(const Cell& c, int w) { return w & 1 ? c.v0 : c.u0; }
float highOf(const Cell& c, int w) { return w & 1 ? c.v1 : c.u1; }
float planeOf(const Cell& c, int w) { return w == 0 ? c.v0 : w == 1 ? c.u1 : w == 2 ? c.v1 : c.u0; }

const TowerBody& bodyOf(const Storey& k) { return k.t.bodies[(size_t)std::max(k.plan.body, 0)]; }
// Whether a wall of a box is the house's own, with a whole window in it.
bool lit(const Storey& k, const Cell& c, int w) {
    if (k.plan.body < 0) return false;
    const float edge = w == 0 ? k.V0 : w == 1 ? k.U1 : w == 2 ? k.V1 : k.U0;
    if (std::fabs(planeOf(c, w) - edge) > .05f) return false;
    const TowerBody& b = bodyOf(k);
    for (int i = 0; i < b.panes[w]; ++i) {
        const float m = b.pane(w, i);
        if (m - b.half[w] > lowOf(c, w) + .02f && m + b.half[w] < highOf(c, w) - .02f) return true;
    }
    return false;
}
const char* nameOf(Part p) {
    static const char* const all[] = { "Hall", "Living room", "Dining room", "Kitchen", "Bathroom", "Bedroom", "Children's room", "Study", "Box room", "Workroom" };
    return all[(size_t)p];
}

// How willingly one goes from a room into another. 100: rather not at all.
float dislike(Part from, Part to) {
    if (from == Part::Bath || from == Part::Store) return 100;
    if (from == Part::Hall || from == Part::Work) return to == Part::Bath ? 1.2f : 1.0f;
    if (from == Part::Living || from == Part::Dining) return to == Part::Kitchen || to == Part::Dining || to == Part::Study ? 1.6f : to == Part::Bath ? 9.0f : 3.0f;
    if (from == Part::Study) return 5;
    if (from == Part::Kitchen) return to == Part::Store || to == Part::Dining ? 2.0f : 8.0f;
    return to == Part::Bath || to == Part::Store ? 2.5f : 20.0f;           // off a bedroom: only what is its own
}
struct Side { int wall; float a, b; };                                    // what two cells share, seen from the second
bool shared(const Cell& a, const Cell& b, Side& s) {
    for (int w = 0; w < 4; ++w) {
        const float gap = (planeOf(a, across(w)) - planeOf(b, w)) * (w == 1 || w == 2 ? 1.0f : -1.0f);
        if (gap < -.01f || gap > .75f) continue;
        const float lo = std::max(lowOf(a, w), lowOf(b, w)), hi = std::min(highOf(a, w), highOf(b, w));
        if (hi - lo < 1.02f) continue;
        s = { w, lo, hi };
        return true;
    }
    return false;
}
}

float Frame::pitch() const { return bodyOf(k).pitch[mv ? 2 : 0]; }
Cell Frame::cell(Part p, float x0, float x1, float z0, float z1, const char* name) const {
    Cell c;
    c.part = p; c.name = name;
    c.u0 = std::min(u(x0), u(x1)); c.u1 = std::max(u(x0), u(x1));
    c.v0 = std::min(v(z0), v(z1)); c.v1 = std::max(v(z0), v(z1));
    return c;
}

// ------------------------------------------------------------- the divisions ---
// Bedrooms along the windows, bath and hall behind them, the living room at the other
// side: right through to the corridor where the row is shallow, with a kitchen behind it
// where it is deep.
Flat stripFlat(const Frame& f, float x0, float x1, int beds, bool flip) {
    Flat r;
    const float h = .5f * kPart, D = f.deep(), p = f.pitch(), W = x1 - x0;
    const bool deep = D > 6.5f;
    const float inner = deep ? .38f * D : 1.95f, wz = D - inner - kPart;
    auto put = [&](Part part, float a, float b, float z0, float z1) {
        // a and b count from the side of the bedrooms.
        r.cells.push_back(flip ? f.cell(part, x1 - b, x1 - a, z0, z1) : f.cell(part, x0 + a, x0 + b, z0, z1));
    };
    auto pier = [&](float a) { return flip ? x1 - f.X(x1 - a) : f.X(x0 + a) - x0; };
    const float bath = 2.02f;
    if (beds == 0) {
        const bool niche = W > 5.4f;
        const float hall1 = niche ? bath + kPart + 1.60f : W - h;
        put(Part::Hall, bath + kPart, hall1, wz + kPart, D);
        put(Part::Bath, h, bath, wz + kPart, D);
        put(Part::Living, h, W - h, 0, wz);
        if (niche) { put(Part::Kitchen, hall1 + kPart, W - h, wz + kPart, D); r.open.push_back({ 2, 3 }); }
    } else {
        const float B = pier(2.0f * p * (float)beds);
        const float hall1 = deep ? B + 1.30f : B - h;
        put(Part::Hall, bath + kPart, hall1, wz + kPart, D);
        put(Part::Bath, h, bath, wz + kPart, D);
        for (int i = 0; i < beds; ++i) put(i ? Part::Child : Part::Bedroom, (i ? pier(2.0f * p * (float)i) : 0) + h, pier(2.0f * p * (float)(i + 1)) - h, 0, wz);
        const int living = (int)r.cells.size();
        if (deep) {
            put(Part::Living, B + h, W - h, 0, wz);
            if (W - hall1 > 1.9f) { put(Part::Kitchen, hall1 + kPart, W - h, wz + kPart, D); r.open.push_back({ living, living + 1 }); }
        } else if (W - B > 2.6f * p) {
            const float c = pier(W - p);
            put(Part::Living, B + h, c - h, 0, D);
            put(Part::Kitchen, c + h, W - h, 0, D);
            r.open.push_back({ living, living + 1 });
        } else put(Part::Living, B + h, W - h, 0, D);
    }
    const Cell& hall = r.cells[0];
    r.wall = f.wall(2);
    r.at = .5f * (hall.u0 + hall.u1);
    return r;
}

Flat cornerFlat(const Frame& f, float xf, float ze, int beds) {
    Flat r;
    const float h = .5f * kPart, D = f.deep(), XE = f.end(), z0 = f.hall0(), z1 = f.hall1(), p = f.pitch();
    auto put = [&](Part part, float a, float b, float c, float d) { r.cells.push_back(f.cell(part, a, b, c, d)); return (int)r.cells.size() - 1; };
    float doorLo = z0, doorHi = z1;
    if (D < 6.5f) {
        // The hall runs from the corridor to the end wall and has a window of its own;
        // to one side of it the street, to the other the bedroom and the bath.
        const float zb = std::min(D, f.Z(D) - h), zh = std::min(z1, f.Z(z1) - h), wet = 2.02f;
        put(Part::Hall, 0, XE - kPart, zb + kPart, zh);
        doorLo = std::max(z0, zb + kPart); doorHi = zh;
        const float zc = ze - h - (zh + kPart) > 3.6f ? zh + kPart + 2.25f : ze - h;
        put(Part::Bath, XE - wet, XE, zh + kPart, zc);
        put(Part::Bedroom, 0, XE - wet - kPart, zh + kPart, ze - h);
        if (zc < ze - h - 1.5f) put(Part::Store, XE - wet, XE, zc + kPart, ze - h);
        const float from = beds > 1 ? f.X(p) + h : 0.0f;
        if (beds > 1) put(Part::Child, 0, from - kPart, 0, zb);
        const float cut = xf - from > 3.6f * p || beds > 1 ? f.X(xf - p) : xf;
        const int living = put(Part::Living, from, cut - h, 0, zb);
        if (cut < xf - .5f) r.open.push_back({ living, put(Part::Kitchen, cut + h, xf - h, 0, D) });
    } else {
        // Deep enough for two rows: bedrooms down the end wall, a hall behind them.
        const float xa = f.X(2 * p) - h, zb = f.Z(4.7f) - h, zc = f.Z(9.4f), xm = xa + kPart + 2.30f;
        put(Part::Hall, xm + kPart, XE - kPart, z0, z1);
        const int passage = put(Part::Hall, xa + kPart, xm, zb + kPart + 2.40f, z1);
        r.open.push_back({ 0, passage });
        put(Part::Bath, xa + kPart, xm, zb + kPart, zb + 2.40f);
        put(Part::Bedroom, 0, xa, zb + kPart, zc - h);
        if (ze - zc > 1.8f) put(Part::Child, 0, xa, zc + h, ze - h);
        if (ze - h - z1 - kPart > 1.8f) {
            put(Part::Store, xa + kPart, xm, z1 + kPart, ze - h);
            put(Part::Bath, xm + kPart, XE, z1 + kPart, ze - h);
        }
        if (beds > 2) put(Part::Bedroom, 0, xa, 0, zb);
        const int living = put(Part::Living, beds > 2 ? xa + kPart : 0.0f, xf - h, 0, zb);
        r.open.push_back({ living, put(Part::Kitchen, xm + kPart, xf - h, zb + kPart, D) });
    }
    r.wall = f.wall(1);
    r.at = .5f * (f.v(doorLo) + f.v(doorHi));
    return r;
}

// ------------------------------------------------------------------- joining ---
void joinCells(Storey& k, Flat& f, const LookOf& look_, const DoorSpec& inside) {
    const size_t n = f.cells.size();
    // Nobody sleeps or sits in a room without a window.
    for (Cell& c : f.cells) {
        if (c.part != Part::Living && c.part != Part::Bedroom && c.part != Part::Child) continue;
        bool any = false;
        for (int w = 0; w < 4; ++w) any = any || lit(k, c, w);
        if (!any) c.part = c.part == Part::Living ? Part::Dining : Part::Store;
    }
    auto opens = [&](size_t a, size_t b) {
        for (const auto& o : f.open) if ((o.first == (int)a && o.second == (int)b) || (o.first == (int)b && o.second == (int)a)) return true;
        return false;
    };
    struct Link { size_t a, b; Side s; bool open; };
    std::vector<Link> links;
    std::vector<char> in(n, 0);
    in[0] = 1;
    for (;;) {
        float best = 99;
        Link l{};
        for (size_t a = 0; a < n; ++a) for (size_t b = 0; b < n; ++b) {
            Side s{};
            if (!in[a] || in[b] || !shared(f.cells[a], f.cells[b], s)) continue;
            const bool open = opens(a, b);
            const float bad = open ? .5f : dislike(f.cells[a].part, f.cells[b].part);
            if (bad < best) { best = bad; l = { a, b, s, open }; }
        }
        if (best > 98) break;
        in[l.b] = 1;
        links.push_back(l);
    }
    // An arch that was asked for stands even where the tree did not need it; so does a
    // second way out of a kitchen or a dining room into the hall.
    for (size_t a = 0; a < n; ++a) for (size_t b = a + 1; b < n; ++b) {
        Side s{};
        if (!in[a] || !in[b] || !shared(f.cells[a], f.cells[b], s)) continue;
        bool have = false;
        for (const Link& l : links) have = have || (l.a == a && l.b == b) || (l.a == b && l.b == a);
        if (!have && opens(a, b)) links.push_back({ a, b, s, true });
    }
    for (size_t i = 0; i < n; ++i) {
        Cell& c = f.cells[i];
        if (!in[i]) continue;                                  // no wall to come through: left to the mass of the house
        char text[40];
        std::snprintf(text, sizeof text, "%s%s%s", f.no, *f.no ? " " : "", c.name ? c.name : nameOf(c.part));
        c.room = k.room(c.u0, c.u1, c.v0, c.v1, look_(c), text);
    }
    for (const Link& l : links) {
        Cell &a = f.cells[l.a], &b = f.cells[l.b];
        const float len = l.s.b - l.s.a, mid = .5f * (l.s.a + l.s.b);
        if (l.open) {
            const float wide = std::min(len - .3f, 2.3f);
            k.opening(b.room, l.s.wall, mid - .5f * wide, mid + .5f * wide, 2.35f, inside.casing);
            b.ways.push_back({ l.s.wall, mid, wide, false });
            a.ways.push_back({ across(l.s.wall), mid, wide, false });
            continue;
        }
        DoorSpec d = inside;
        d.wide = b.part == Part::Bath || b.part == Part::Store ? .80f : .88f;
        if (b.part == Part::Bath) d.label = "BATH";
        // In a corner of the room it opens into, the one nearer the middle of the house.
        const float home = l.s.wall & 1 ? k.cv : k.cu, edge = .5f * d.wide + .11f;
        const float at = std::fabs(l.s.a - home) < std::fabs(l.s.b - home) ? l.s.a + edge : l.s.b - edge;
        k.door(b.room, l.s.wall, at, d);
        b.ways.insert(b.ways.begin(), { l.s.wall, at, d.wide, true });
        a.ways.push_back({ across(l.s.wall), at, d.wide, false });
    }
    f.cells.erase(std::remove_if(f.cells.begin(), f.cells.end(), [](const Cell& c) { return c.room < 0; }), f.cells.end());
}

void settle(Storey& k, Flat& f, int hall, const LookOf& look_, const DoorSpec& front, const DoorSpec& inside) {
    joinCells(k, f, look_, inside);
    Cell& h = f.cells[0];
    DoorSpec d = front;
    if (*f.no && !*d.label) d.label = f.no;
    k.door(h.room, f.wall, f.at, d);
    h.ways.insert(h.ways.begin(), { f.wall, f.at, d.wide, true });
    // Outside: the bell in the frame, the number over the door, a mat.
    const int w = across(f.wall);
    const Face o = k.wall(hall, w);
    const float x = k.x(hall, w, f.at);
    NyPart& q = k.part(shifted(o, x));
    Mesh& m = q.of(K::Metal);
    const float side = x + .5f * d.wide + .17f < o.len - .08f ? x + .5f * d.wide + .15f : x - .5f * d.wide - .15f;
    bar(m, o, side - .03f, side + .03f, 1.18f, 1.32f, 0, .02f, kBrass, 0);
    rod(q.of(K::Plaster), o.at(side, 1.25f, .02f), o.at(side, 1.25f, .032f), .012f, .012f, kPaper, 7);
    if (*f.no) written(m, o, x, d.high + .12f, .12f, .4f, f.no, .012f, kBrass);
    crate(q.of(K::Plaster), o, x - .36f, x + .36f, .002f, .018f, .06f, .48f, kCard * .6f, 0);
    char text[56];
    if (*f.no) std::snprintf(text, sizeof text, "Ring at %s", f.no); else std::snprintf(text, sizeof text, "Ring the bell");
    k.act(o, x, .72f, TowerAct::Bell, text, f.id, .85f);
}

Cell rowRoom(Storey& k, const Frame& f, Part p, float x0, float x1, const RoomLook& look_, const char* name, float at, const DoorSpec& d) {
    Cell c = f.cell(p, x0, x1, 0, f.deep(), name);
    c.room = k.room(c.u0, c.u1, c.v0, c.v1, look_, name);
    k.door(c.room, f.wall(2), f.u(at), d);
    c.ways.push_back({ f.wall(2), f.u(at), d.wide, true });
    return c;
}

// ------------------------------------------------------------- where it fits ---
Fit::Fit(Storey& s, int r) : k(s), room(r), b(s.box(r)) { look(); }
Fit::Fit(Storey& s, const Cell& c) : k(s), room(c.room), b(s.box(c.room)) {
    look();
    for (const Cell::Way& w : c.ways) way(w.wall, w.at, w.wide, w.leaf);
}
void Fit::look() {
    if (k.plan.body < 0) return;
    const TowerBody& body = bodyOf(k);
    float most = 0;
    for (int w = 0; w < 4; ++w) {
        const float edge = w == 0 ? k.V0 : w == 1 ? k.U1 : w == 2 ? k.V1 : k.U0, mine = w == 0 ? b.v0 : w == 1 ? b.u1 : w == 2 ? b.v1 : b.u0;
        if (std::fabs(edge - mine) > .05f) continue;
        const float lo = w & 1 ? b.v0 : b.u0, hi = w & 1 ? b.v1 : b.u1;
        float sum = 0;
        for (int i = 0; i < body.panes[w]; ++i) {
            const float m = body.pane(w, i), h = body.half[w];
            if (m - h < lo + .02f || m + h > hi - .02f) continue;
            m_panes.push_back({ w, m - h, m + h });
            sum += 2 * h;
        }
        if (sum > most) { most = sum; m_sun = w; }
    }
}
void Fit::way(int w, float at, float wide, bool leaf) {
    m_ways.push_back({ w, at, wide, leaf });
    const float h = .5f * wide + .06f, d = leaf ? 1.0f : .85f;
    switch (w) {
    case 0:  m_kept.push_back({ at - h, b.v0, at + h, b.v0 + d }); m_goals.push_back(Vec3(at, 0, b.v0 + .40f)); break;
    case 1:  m_kept.push_back({ b.u1 - d, at - h, b.u1, at + h }); m_goals.push_back(Vec3(b.u1 - .40f, 0, at)); break;
    case 2:  m_kept.push_back({ at - h, b.v1 - d, at + h, b.v1 }); m_goals.push_back(Vec3(at, 0, b.v1 - .40f)); break;
    default: m_kept.push_back({ b.u0, at - h, b.u0 + d, at + h }); m_goals.push_back(Vec3(b.u0 + .40f, 0, at)); break;
    }
}
namespace {
bool cuts(const NyRect& a, const NyRect& b) { return a.x0 < b.x1 - .012f && a.x1 > b.x0 + .012f && a.z0 < b.z1 - .012f && a.z1 > b.z0 + .012f; }
}
bool Fit::free(const NyRect& r) const {
    if (r.x0 < b.u0 - .01f || r.x1 > b.u1 + .01f || r.z0 < b.v0 - .01f || r.z1 > b.v1 + .01f) return false;
    for (const NyRect& o : m_solid) if (cuts(r, o)) return false;
    for (const NyRect& o : m_kept) if (cuts(r, o)) return false;
    return true;
}
// Can a body still get from the first door to every other place it has to?
bool Fit::reached(const NyRect* body, const std::vector<Vec3>& more) const {
    if (m_goals.empty() && more.empty()) return true;
    constexpr float cell = .2f, room_ = .34f;
    const int nu = std::max(1, (int)((b.u1 - b.u0) / cell)), nv = std::max(1, (int)((b.v1 - b.v0) / cell));
    auto px = [&](int i) { return b.u0 + cell * ((float)i + .5f); };
    auto pz = [&](int i) { return b.v0 + cell * ((float)i + .5f); };
    auto block_ = [&](std::vector<uint8_t>& on, const NyRect& r) {
        const int i0 = std::max(0, (int)((r.x0 - room_ - b.u0) / cell)), i1 = std::min(nu - 1, (int)((r.x1 + room_ - b.u0) / cell) + 1);
        const int j0 = std::max(0, (int)((r.z0 - room_ - b.v0) / cell)), j1 = std::min(nv - 1, (int)((r.z1 + room_ - b.v0) / cell) + 1);
        for (int j = j0; j <= j1; ++j) for (int i = i0; i <= i1; ++i)
            if (px(i) > r.x0 - room_ && px(i) < r.x1 + room_ && pz(j) > r.z0 - room_ && pz(j) < r.z1 + room_) on[(size_t)(j * nu + i)] = 1;
    };
    // What stands already is kept from one question to the next: 1 a wall or a thing, 2 been there.
    if (m_floor.empty()) {
        m_floor.assign((size_t)(nu * nv), 0);
        for (int j = 0; j < nv; ++j) for (int i = 0; i < nu; ++i)
            if (px(i) < b.u0 + .27f || px(i) > b.u1 - .27f || pz(j) < b.v0 + .27f || pz(j) > b.v1 - .27f) m_floor[(size_t)(j * nu + i)] = 1;
    }
    for (; m_drawn < m_solid.size(); ++m_drawn) block_(m_floor, m_solid[m_drawn]);
    std::vector<uint8_t>& at = m_walk;
    at = m_floor;
    if (body) block_(at, *body);
    auto beside = [&](const Vec3& g, uint8_t what) {
        int best = -1;
        const float near_ = g.y > 0 ? g.y : .36f;                  // a seat may stand off a little from where one walks
        const int far_ = (int)(near_ / cell) + 1;
        float gap = near_ * near_;
        for (int j = std::max(0, (int)((g.z - b.v0) / cell) - far_); j < std::min(nv, (int)((g.z - b.v0) / cell) + far_ + 1); ++j)
            for (int i = std::max(0, (int)((g.x - b.u0) / cell) - far_); i < std::min(nu, (int)((g.x - b.u0) / cell) + far_ + 1); ++i) {
                const float du = px(i) - g.x, dv = pz(j) - g.z, d = du * du + dv * dv;
                if (at[(size_t)(j * nu + i)] == what && d < gap) { gap = d; best = j * nu + i; }
            }
        return best;
    };
    for (const Vec3& g : m_goals) if (beside(g, 0) < 0) return false;             // stood upon: no need to walk
    for (const Vec3& g : more) if (beside(g, 0) < 0) return false;
    const int from = beside(m_goals.empty() ? more[0] : m_goals[0], 0);
    std::vector<int>& open = m_open;
    open.assign(1, from);
    at[(size_t)from] = 2;
    while (!open.empty()) {
        const int c = open.back(), i = c % nu, j = c / nu;
        open.pop_back();
        auto go = [&](int o) { if (at[(size_t)o] == 0) { at[(size_t)o] = 2; open.push_back(o); } };
        if (i > 0) go(c - 1);
        if (i + 1 < nu) go(c + 1);
        if (j > 0) go(c - nu);
        if (j + 1 < nv) go(c + nu);
    }
    for (const Vec3& g : m_goals) if (beside(g, 2) < 0) return false;
    for (const Vec3& g : more) if (beside(g, 2) < 0) return false;
    return true;
}
bool Fit::take(const NyRect& body, const NyRect* front, const std::vector<Vec3>& goals) {
    if (!free(body)) return false;
    if (front) {
        if (front->x0 < b.u0 - .01f || front->x1 > b.u1 + .01f || front->z0 < b.v0 - .01f || front->z1 > b.v1 + .01f) return false;
        for (const NyRect& o : m_solid) if (cuts(*front, o)) return false;
    }
    if (!reached(&body, goals)) return false;
    m_solid.push_back(body);
    if (front) m_kept.push_back(*front);
    m_goals.insert(m_goals.end(), goals.begin(), goals.end());
    return true;
}
bool Fit::reach(const Vec3& at, float within) {
    const Vec3 p = k.t.inPlan(at), g(p.x, within, p.z);
    if (!reached(nullptr, { g })) return false;
    m_goals.push_back(g);
    return true;
}
Fit::Put Fit::floor(float tu, float tv, float turn) {
    Put p;
    std::vector<std::pair<float, std::pair<float, float>>> tries;
    for (float x = b.u0 + .4f; x < b.u1 - .4f; x += .25f) for (float z = b.v0 + .4f; z < b.v1 - .4f; z += .25f)
        if (free({ x - .24f, z - .24f, x + .24f, z + .24f })) tries.push_back({ (x - u(tu)) * (x - u(tu)) + (z - v(tv)) * (z - v(tv)), { x, z } });
    std::sort(tries.begin(), tries.end());
    for (size_t i = 0; i < std::min(tries.size(), (size_t)20); ++i) {
        const Vec3 g(tries[i].second.first, .30f, tries[i].second.second);
        if (!reached(nullptr, { g })) continue;
        m_goals.push_back(g);
        m_kept.push_back({ g.x - .25f, g.z - .25f, g.x + .25f, g.z + .25f });
        p.f = k.at(g.x, g.z, turn); p.ok = true;
        return p;
    }
    return p;
}
Fit::Put Fit::wall(int w, float wide, float deep, float front, float prefer, float high, float sides) {
    Put p;
    const Face f = k.wall(room, w);
    const float h = .5f * wide + std::max(0.0f, sides), lo = h + .02f, hi = f.len - h - .02f;
    if (hi < lo) return p;
    bool outside = false;
    for (const Pane& q : m_panes) outside = outside || q.wall == w;
    const float off = outside ? .17f : 0.0f;                     // clear of the curtains
    const int steps = std::max(1, (int)((hi - lo) / .12f));
    std::vector<std::pair<float, float>> tries;
    for (int i = 0; i <= steps; ++i) { const float x = lerpf(lo, hi, (float)i / (float)steps); tries.push_back({ std::fabs(x - lerpf(lo, hi, prefer)), x }); }
    std::sort(tries.begin(), tries.end());
    auto rect = [&](float x0, float x1, float d0, float d1) {
        const Vec3 a = k.t.inPlan(f.at(x0, 0, d0)), c = k.t.inPlan(f.at(x1, 0, d1));
        return NyRect{ std::min(a.x, c.x), std::min(a.z, c.z), std::max(a.x, c.x), std::max(a.z, c.z) };
    };
    for (const auto& t : tries) for (int way_ = 0; way_ < (sides < 0 ? 2 : 1); ++way_) {
        const float x = t.second;
        if (high > .9f) {
            bool dark = false;
            for (const Pane& q : m_panes) if (q.wall == w) {
                const float a = k.x(room, w, q.a), c = k.x(room, w, q.b);
                dark = dark || (std::min(a, c) < x + .5f * wide - .02f && std::max(a, c) > x - .5f * wide + .02f);
            }
            if (dark) continue;
        }
        const NyRect body = rect(x - .5f * wide, x + .5f * wide, 0, off + deep), clear = rect(x - h, x + h, off + deep, off + deep + front);
        const Vec3 ahead = k.t.inPlan(f.at(x, 0, off + deep + std::min(.42f, .5f * front + .12f)));
        std::vector<Vec3> goals;
        if (front > .55f) goals.push_back(Vec3(ahead.x, 0, ahead.z));
        if (sides < 0) {                                         // a bed: from one of its long sides
            const float e = (way_ == 0) == (x < .5f * f.len) ? 1.0f : -1.0f, in = x + e * (h + .40f);
            if (in < .32f || in > f.len - .32f) continue;
            const Vec3 by = k.t.inPlan(f.at(in, 0, off + 1.15f));
            goals.push_back(Vec3(by.x, 0, by.z));
            const NyRect strip = rect(x + e * h, x + e * (h + .50f), off + .5f, off + deep);
            bool taken = false;
            for (const NyRect& o : m_solid) taken = taken || cuts(strip, o);
            if (taken || !take(body, front > .05f ? &clear : nullptr, goals)) continue;
            m_kept.push_back(strip);
            p.f = shifted(f, x, off); p.f.len = e; p.wall = w; p.ok = true;
            return p;
        }
        if (sides > 0) {
            const NyRect l = rect(x - h, x - .5f * wide, .5f, off + deep), r = rect(x + .5f * wide, x + h, .5f, off + deep);
            bool taken = false;
            for (const NyRect& o : m_solid) taken = taken || cuts(l, o) || cuts(r, o);
            if (taken) continue;
            for (float e : { -1.0f, 1.0f }) { const Vec3 s = k.t.inPlan(f.at(x + e * (.5f * wide + .5f * sides), 0, off + 1.15f)); goals.push_back(Vec3(s.x, 0, s.z)); }
        }
        if (!take(body, front > .05f ? &clear : nullptr, goals)) continue;
        if (sides > 0) { m_kept.push_back(rect(x - h, x - .5f * wide, .5f, off + deep)); m_kept.push_back(rect(x + .5f * wide, x + h, .5f, off + deep)); }
        p.f = shifted(f, x, off); p.f.len = wide; p.wall = w; p.ok = true;
        return p;
    }
    return p;
}
Fit::Put Fit::any(int first, float wide, float deep, float front, float prefer, float high, float sides) {
    static const int order[4] = { 0, 1, 3, 2 };
    for (int i : order) { const Put p = wall((first + i) & 3, wide, deep, front, prefer, high, sides); if (p) return p; }
    return Put();
}
Fit::Put Fit::stand(float hu, float hv, float round, float turn, float tu, float tv) {
    Put p;
    const bool aside = std::fabs(std::sin(turn)) > .7f;
    const float a = aside ? hv : hu, c = aside ? hu : hv, cu = u(tu), cv = v(tv);
    float best = 1e9f;
    std::vector<std::pair<float, std::pair<float, float>>> tries;
    for (float x = b.u0 + a + .1f; x < b.u1 - a - .1f + .001f; x += .2f) for (float z = b.v0 + c + .1f; z < b.v1 - c - .1f + .001f; z += .2f)
        tries.push_back({ (x - cu) * (x - cu) + (z - cv) * (z - cv), { x, z } });
    std::sort(tries.begin(), tries.end());
    int looked = 0;
    for (const auto& t : tries) {
        const float x = t.second.first, z = t.second.second;
        const NyRect ring{ std::max(b.u0, x - a - round), std::max(b.v0, z - c - round), std::min(b.u1, x + a + round), std::min(b.v1, z + c + round) };
        bool taken = false;
        for (const NyRect& o : m_solid) taken = taken || cuts(ring, o);
        if (taken) continue;
        if (++looked > 40 || t.first > best) break;
        if (!take({ x - a, z - c, x + a, z + c }, &ring, {})) continue;
        p.f = k.at(x, z, turn); p.ok = true;
        return p;
    }
    return p;
}

// ------------------------------------------------------------------ corridors ---
void landing(Storey& k, int room, bool back, const LandingLook& l) {
    const Box3 h = k.box(room);
    const float len = h.u1 - h.u0, mid = .5f * (h.v0 + h.v1);
    const int n = std::max(2, (int)std::lround(len / 4.4f));
    for (int i = 0; i < n; ++i) globe(k.w, h.u0 + len * ((float)i + .5f) / (float)n, h.y1, mid, .12f, i % 2 == 0 ? l.power : 0.0f, .18f);
    NyPart& q = k.part(room);
    if (l.carpet) {
        flat(k.w.h, q.of(K::Plaster), h.u0 + .1f, h.u1 - .1f, mid - .52f, mid + .52f, k.y + .006f, true, l.runner);
        for (float e : { -.47f, .47f }) flat(k.w.h, q.of(K::Plaster), h.u0 + .1f, h.u1 - .1f, mid + e - .025f, mid + e + .025f, k.y + .010f, true, l.runner * 1.9f);
    }
    // On the core's side, where its own doors are not.
    const int in = back ? 0 : 2;
    const Face f = k.wall(room, in);
    alarmPoint(k, f, k.x(room, in, back ? k.cu + 5.3f : k.cu - 5.5f));
    NyPart& s = k.part(f);
    const float sx = k.x(room, in, k.cu + (back ? .5f * (kStairB0 + kStairB1) : .5f * (kStairA0 + kStairA1)));
    bar(s.of(K::Metal), f, sx - .24f, sx + .24f, 2.36f, 2.54f, 0, .06f, kPaper, 0);
    letters(s.glow, f, sx, 2.40f, .10f, "EXIT", .066f, kNeonRed * .7f);
    const float bx = k.x(room, in, k.cu + .4f);
    if (bx > .6f && bx < f.len - .6f) {                          // opposite whoever steps out of the lift and turns
        if (l.litter) board(k.w, f, bx, 1.05f, .9f, .7f, false);
        else mirrorOn(k.w, f, bx - .45f, bx + .45f, .95f, 1.95f, l.metal);
    }
    if (l.litter) {
        const float px = k.x(room, in, back ? k.cu + 3.9f : k.cu + 4.4f);
        if (px > .7f && px < f.len - .7f) {
            const Face p = shifted(f, px, 0);
            if (l.litter & 1) pram(k, p, k.g.chance(.5f) ? kNavy * 1.6f : kBottle * 1.5f);
            else if (l.litter & 2) bicycle(k, p, kRed * .8f);
        }
    }
    k.spot(k.at(h.u0 + .3f * len, mid, kToRight), 0, 0, FolkAct::Sweep, TowerUse::Clean, "cleaner");
    k.spot(k.at(h.u0 + .7f * len, mid, kToLeft), 0, 0, FolkAct::Stand, TowerUse::Patrol, "night porter");
}

} } } // namespace pm::nytower::homes
