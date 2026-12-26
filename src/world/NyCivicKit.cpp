#include "NyCivicKit.h"
#include <algorithm>
#include <cmath>

namespace pm { namespace nyciv {
using namespace nymesh;
namespace {
const float kNone = 1e9f;
// What a wall's plane is, and the range a box takes along that wall.
float plane(const Box3& b, int wall) { return wall == 0 ? b.v0 : wall == 1 ? b.u1 : wall == 2 ? b.v1 : b.u0; }
float lowOf(const Box3& b, int wall) { return wall & 1 ? b.v0 : b.u0; }
float highOf(const Box3& b, int wall) { return wall & 1 ? b.v1 : b.u1; }
float outward(int wall) { return wall == 1 || wall == 2 ? 1.0f : -1.0f; }
bool same(float a, float b) { return std::fabs(a - b) < .012f; }
}

Finish finish(const Vec3& wall, float dado, const Vec3& dadoCol, Ground g, const Vec3& fa, const Vec3& fb) {
    Finish f;
    f.dress.wall = wall;
    f.dress.dado = dado;
    f.dress.dadoCol = dadoCol;
    f.dress.dadoSkin = dadoCol.x > 1.5f * dadoCol.z ? K::Varnished : K::WallPaint;       // oiled panelling, or the same painted over
    f.dress.trim = wall * 1.05f;
    f.dress.skirt = .14f;
    f.dress.crown = .16f;
    f.dress.crownOut = .10f;
    f.ground = g;
    f.fa = fa;
    f.fb = fb;
    if (g == Ground::Boards) f.grain = .18f;
    return f;
}

int Works::volume(const Box3& b, K skin, const Vec3& col, float parapet, bool lid) {
    m_volumes.push_back({ b, skin, col, parapet, skin, col, 0.0f, lid });
    return (int)m_volumes.size() - 1;
}
int Works::space(const Box3& b, const Finish& f, const char* name, float ambient, float muffle) {
    m_spaces.push_back({ b, f, name, ambient, muffle, true, true, {}, {}, {} });
    return (int)m_spaces.size() - 1;
}

Box3 Works::door(int space, int wall, float a, float b, float high, const Vec3& casing, float wide) {
    const Box3& r = m_spaces[(size_t)space].b;
    const float from = plane(r, wall), dir = outward(wall), mid = .5f * (a + b);
    float gap = kNone, floor = r.y0;
    for (const Space& t : m_spaces) {
        if (&t == &m_spaces[(size_t)space] || mid < lowOf(t.b, wall) || mid > highOf(t.b, wall) || r.y0 + 1.0f < t.b.y0 || r.y0 + 1.0f > t.b.y1)
            continue;
        const float d = (plane(t.b, (wall + 2) & 3) - from) * dir;
        if (d > -.01f && d < 3.0f && d < gap) {
            gap = d;
            floor = std::max(r.y0, t.b.y0);
        }
    }
    if (gap == kNone)
        for (const Volume& v : m_volumes)
            if (.5f * (r.u0 + r.u1) > v.b.u0 && .5f * (r.u0 + r.u1) < v.b.u1 && .5f * (r.v0 + r.v1) > v.b.v0 && .5f * (r.v0 + r.v1) < v.b.v1 &&
                    r.y0 + 1 > v.b.y0 && r.y0 + 1 < v.b.y1)
                gap = (plane(v.b, wall) - from) * dir;
    if (gap == kNone) gap = .3f;
    const float lo = std::min(from, from + dir * gap), hi = std::max(from, from + dir * gap);
    Box3 o;
    if (wall & 1)
        o = { lo, hi, floor, floor + high, a, b };
    else
        o = { a, b, floor, floor + high, lo, hi };
    m_openings.push_back({ o, (wall & 1) == 0, casing, wide });
    return o;
}
Box3 Works::hatch(int space, int wall, float a, float b, float y0, float y1, const Vec3& casing, float wide) {
    door(space, wall, a, b, y1 - at(space).b.y0, casing, wide);
    m_openings.back().b.y0 = y0;
    m_openings.back().b.y1 = y1;
    return m_openings.back().b;
}
Box3 Works::leafed(int space, int wall, float a, float b, const Vec3& leaf, bool atB, float high) {
    const Box3 o = door(space, wall, a, b, high, leaf * .8f);
    // Swung right round against the wall beside the opening.
    const Box3& r = m_spaces[(size_t)space].b;
    const Face f = inner(s.plan, r, wall);
    const float x0 = along(r, wall, a), x1 = along(r, wall, b), w = b - a;
    const float near_ = atB ? highOf(r, wall) - b : a - lowOf(r, wall);
    if (near_ < w + .16f) atB = !atB; // no wall there to swing against
    const float xh = along(r, wall, atB ? b : a);
    const float dir = xh < .5f * (x0 + x1) ? -1.0f : 1.0f, p = xh + dir * .12f, q = p + dir * (w - .04f);
    NyPart& t = h.things.at(f.at(xh, 0, 0));
    const float l = std::min(p, q), e = std::max(p, q);
    crate(t.of(K::Wood), f, l, e, o.y0 + .02f, o.y1 - .03f, .06f, .10f, leaf, 0);
    for (int i = 0; i < 2; ++i)
        bar(t.of(K::Wood), f, l + .12f, e - .12f, o.y0 + .18f + .98f * (float)i, o.y0 + .98f + .98f * (float)i, .10f, .112f, leaf * 1.2f, 0);
    ball(t.of(K::Bronze), f.at(q - dir * .07f, o.y0 + 1.02f, .15f), Vec3(.032f, .032f, .032f), kBrass, 4, 7);
    return o;
}
void Works::window(int volume, int wall, float a, float b, float y0, float y1, int cols, int rows, const Vec3& frame, const Vec3& stone) {
    m_panes.push_back({ volume, wall, a, b, y0, y1, cols, rows, frame, stone });
}
void Works::windows(
        int volume, int wall, float a, float b, int n, float wide, float y0, float y1, int cols, int rows, const Vec3& frame, const Vec3& stone) {
    for (int i = 0; i < n; ++i) {
        const float c = lerpf(a, b, ((float)i + .5f) / (float)n);
        window(volume, wall, c - .5f * wide, c + .5f * wide, y0, y1, cols, rows, frame, stone);
    }
}
Box3 Works::liftBank(int space, int wall, float from, float step, int count, int open, LiftArt art) {
    Space& r = at(space);
    const Face f = inner(s.plan, r.b, wall);
    const Box3 car = lifts(h, f, from, step, count, open, r.b.y0, art);
    auto back = [&](float x) { return wall < 2 ? highOf(r.b, wall) - x : lowOf(r.b, wall) + x; };
    for (int i = 0; i < count; ++i) {
        const float x = from + step * (float)i, p = back(x), q = back(x + 1.5f);
        r.more.push_back({ wall, std::min(p, q), std::max(p, q), r.b.y0, r.b.y0 + 2.45f });
    }
    if (open >= 0) m_carved.push_back(car);
    return car;
}

void Works::dogleg(const Box3& w, float y0, float y1, const Vec3& tread, const Vec3& riser, Rail rail) {
    const float half = .5f * (w.u1 - w.u0) - .04f, land = 1.35f, ym = .5f * (y0 + y1), run = w.v1 - w.v0 - 2 * land;
    const int n = (int)std::ceil((ym - y0) / .176f);
    const float um = .5f * (w.u0 + w.u1), step = run / (float)n;
    NyPart& q = h.form(um, .5f * (w.v0 + w.v1));
    Mesh& m = q.of(K::Stone);
    flight(h, m, stand(w.u0 + .5f * half, y0, w.v0 + land, kToBack), half, ym - y0, n, step, 0, tread, riser);
    flight(h, m, stand(w.u1 - .5f * half, ym, w.v1 - land, kToFront), half, y1 - ym, n, step, -(ym - y0), tread, riser);
    s.solid(w.u0, w.u1, y0, ym, w.v1 - land, w.v1);
    flat(h, m, w.u0, w.u1, w.v1 - land, w.v1, ym, true, tread);
    facing(m, s.plan.in * -1.0f, h.at(w.u0, y0, w.v1 - land), h.at(w.u1, y0, w.v1 - land), h.at(w.u1, ym, w.v1 - land), h.at(w.u0, ym, w.v1 - land),
            riser);
    s.solid(w.u0, w.u1, y1 - .2f, y1, w.v0, w.v0 + land);
    flat(h, m, w.u0, w.u1, w.v0, w.v0 + land, y1, true, tread);
    flat(h, m, w.u0, w.u1, w.v0, w.v0 + land, y1 - .2f, false, riser);
    facing(m, s.plan.in, h.at(w.u0, y1 - .2f, w.v0 + land), h.at(w.u1, y1 - .2f, w.v0 + land), h.at(w.u1, y1, w.v0 + land),
            h.at(w.u0, y1, w.v0 + land), riser);
    railing(h, h.at(um, y0 + .15f, w.v0 + land), h.at(um, ym, w.v1 - land), .95f, rail);
    railing(h, h.at(um, ym + .15f, w.v1 - land - .02f), h.at(um, y1, w.v0 + land), .95f, rail);
    railing(h, h.at(w.u0 + .05f, y1, w.v0 + land - .07f), h.at(um, y1, w.v0 + land - .07f), 1.0f, rail);
}

Face Works::outer(int volume, int wall) const {
    const Box3& b = m_volumes[(size_t)volume].b;
    return s.plan.wall(wall, b.u0, b.u1, b.v0, b.v1);
}
float Works::on(int volume, int wall, float c) const {
    const Box3& b = m_volumes[(size_t)volume].b;
    return wall == 0 ? c - b.u0 : wall == 1 ? c - b.v0 : wall == 2 ? b.u1 - c : b.v1 - c;
}

void Works::outside(int k) {
    const Volume& v = m_volumes[(size_t)k];
    if (v.b.y1 < .1f) return;
    for (int i = 0; i < 4; ++i) {
        const Face f = outer(k, i);
        std::vector<Gap> gaps;
        auto gap = [&](float a, float b, float y0, float y1) {
            const float p = on(k, i, a), q = on(k, i, b);
            gaps.push_back({ std::min(p, q), std::max(p, q), y0, y1 });
        };
        for (const Opening& o : m_openings)
            if (same(plane(o.b, i), plane(v.b, i)) && highOf(o.b, i) > lowOf(v.b, i) && lowOf(o.b, i) < highOf(v.b, i))
                gap(lowOf(o.b, i), highOf(o.b, i), o.b.y0 < .2f ? 0.0f : o.b.y0, o.b.y1);
        for (const Pane& p : m_panes)
            if (p.volume == k && p.wall == i) gap(p.a, p.b, p.y0, p.y1);
        for (const Volume& t : m_volumes) { // where another volume leans on this one
            if (&t == &v || !same(plane(t.b, (i + 2) & 3), plane(v.b, i))) continue;
            const float a = std::max(lowOf(t.b, i), lowOf(v.b, i)), b = std::min(highOf(t.b, i), highOf(v.b, i));
            if (b > a) gap(a, b, t.b.y0, t.b.y1);
        }
        const float foot = std::max(v.b.y0, 0.0f), high = foot + v.base;
        if (v.base > 0) holed(s.of(v.baseSkin), f, 0, f.len, foot, high, gaps, 0, v.baseCol);
        holed(s.of(v.skin), f, 0, f.len, high, v.b.y1, gaps, 0, v.col);
        // The step under an opening that starts above the pavement.
        for (const Opening& o : m_openings)
            if (same(plane(o.b, i), plane(v.b, i)) && o.b.y0 > .05f && o.b.y0 < .2f) {
                const float p = on(k, i, lowOf(o.b, i)), q = on(k, i, highOf(o.b, i));
                if (std::max(p, q) > 0 && std::min(p, q) < f.len) panel(s.of(K::Granite), f, std::min(p, q), std::max(p, q), 0, o.b.y0, 0, kGranite);
            }
    }
    if (v.lid) roof(s, v.b.u0, v.b.u1, v.b.v0, v.b.v1, v.b.y1, v.parapet, v.col, v.skin);
}

void Works::pane(const Pane& p) {
    const Volume& v = m_volumes[(size_t)p.volume];
    const Face f = outer(p.volume, p.wall);
    const float q0 = on(p.volume, p.wall, p.a), q1 = on(p.volume, p.wall, p.b), x0 = std::min(q0, q1), x1 = std::max(q0, q1), in = .20f;
    NyPart& q = s.fine.at(f.at(.5f * (x0 + x1), 0, 0));
    Mesh &m = q.of(K::Metal), &st = q.of(K::Stone);
    reveal(s.of(v.skin), f, { x0, x1, p.y0, p.y1 }, in, v.col * .8f, true);
    // A room behind it is lit after dark; otherwise somebody may be in or not.
    bool room = false;
    for (const Space& r : m_spaces) {
        const float d = (plane(v.b, p.wall) - plane(r.b, p.wall)) * outward(p.wall);
        room = room || (d > -.01f && d < 1.2f && .5f * (p.a + p.b) > lowOf(r.b, p.wall) && .5f * (p.a + p.b) < highOf(r.b, p.wall) &&
                               p.y0 > r.b.y0 - .3f && p.y1 < r.b.y1 + .3f);
    }
    if (room || s.rnd() < .35f)
        panel(s.body.glow, f, x0, x1, p.y0, p.y1, -in, kRoom * (room ? 1.3f : .6f + .8f * s.rnd()));
    else
        panel(s.of(K::Metal), f, x0, x1, p.y0, p.y1, -in, kGlassTint * (.85f + .4f * s.rnd()));
    const float t = .045f, d0 = -in + .012f, d1 = -in + .07f;
    for (int i = 0; i <= p.cols; ++i) {
        const float x = lerpf(x0 + t, x1 - t, (float)i / (float)p.cols), e = i == 0 || i == p.cols ? t : .5f * t;
        bar(m, f, x - e, x + e, p.y0, p.y1, d0, d1, p.frame, kNoTop | kNoFoot);
    }
    for (int i = 0; i <= p.rows; ++i) {
        const float y = lerpf(p.y0 + t, p.y1 - t, (float)i / (float)p.rows), e = i == 0 || i == p.rows ? t : .5f * t;
        bar(m, f, x0 + t, x1 - t, y - e, y + e, d0, d1 - .01f, p.frame, kNoEnds);
    }
    bar(st, f, x0 - .12f, x1 + .12f, p.y1, p.y1 + .24f, 0, .05f, p.stone);
    bar(st, f, x0 - .10f, x1 + .10f, p.y0 - .13f, p.y0, 0, .11f, p.stone * 1.05f);
}

void Works::jambs(const Opening& o) {
    const Box3& b = o.b;
    const Plan& p = s.plan;
    NyPart& q = h.form(.5f * (b.u0 + b.u1), .5f * (b.v0 + b.v1));
    Mesh& m = q.of(o.wide > 0 ? K::Wood : K::Plaster);
    const Vec3 col = o.wide > 0 ? o.casing * .9f : o.casing;
    const bool deep = o.alongU ? b.v1 - b.v0 > .01f : b.u1 - b.u0 > .01f;
    if (deep) {
        auto side = [&](const Vec3& out, const Vec3& a, const Vec3& c) {
            facing(m, out, p.at(a.x, b.y0, a.z), p.at(c.x, b.y0, c.z), p.at(c.x, b.y1, c.z), p.at(a.x, b.y1, a.z), col);
        };
        if (o.alongU) {
            side(p.r, { b.u0, 0, b.v0 }, { b.u0, 0, b.v1 });
            side(-p.r, { b.u1, 0, b.v0 }, { b.u1, 0, b.v1 });
        } else {
            side(p.in, { b.u0, 0, b.v0 }, { b.u1, 0, b.v0 });
            side(-p.in, { b.u0, 0, b.v1 }, { b.u1, 0, b.v1 });
        }
        flat(h, m, b.u0, b.u1, b.v0, b.v1, b.y1, false, col);
        flat(h, q.of(K::Stone), b.u0, b.u1, b.v0, b.v1, b.y0, true, kSlate * 1.6f);
    }
    if (o.wide <= 0) return;
    for (const Space& r : m_spaces)
        for (int i = 0; i < 4; ++i) {
            if (((i & 1) == 0) != o.alongU || !same(plane(o.b, (i + 2) & 3), plane(r.b, i))) continue;
            const float c = o.alongU ? .5f * (b.u0 + b.u1) : .5f * (b.v0 + b.v1);
            if (c < lowOf(r.b, i) || c > highOf(r.b, i) || b.y0 + .5f < r.b.y0 || b.y0 + .5f > r.b.y1) continue;
            const Face f = inner(p, r.b, i);
            const float x = along(r.b, i, lowOf(b, i)), y = along(r.b, i, highOf(b, i));
            casing(m, f, { std::min(x, y), std::max(x, y), b.y0, b.y1 }, o.wide, .035f, o.casing);
        }
}

void Works::inside(Space& r) {
    const Box3& b = r.b;
    std::vector<Way> ways = r.more;
    for (const Opening& o : m_openings)
        for (int i = 0; i < 4; ++i)
            if (same(plane(o.b, (i + 2) & 3), plane(b, i)) && highOf(o.b, i) > lowOf(b, i) && lowOf(o.b, i) < highOf(b, i) && o.b.y1 > b.y0 &&
                    o.b.y0 < b.y1)
                ways.push_back({ i, std::max(lowOf(o.b, i), lowOf(b, i)), std::min(highOf(o.b, i), highOf(b, i)), std::max(o.b.y0, b.y0),
                        std::min(o.b.y1, b.y1) });
    NyPart& q = h.form(.5f * (b.u0 + b.u1), .5f * (b.v0 + b.v1));
    for (const Pane& p : m_panes) {
        const Volume& v = m_volumes[(size_t)p.volume];
        const float d = (plane(v.b, p.wall) - plane(b, p.wall)) * outward(p.wall), c = .5f * (p.a + p.b);
        if (d < -.01f || d > 1.2f || c < lowOf(b, p.wall) || c > highOf(b, p.wall) || p.y1 > b.y1 + .05f || p.y0 < b.y0 - .05f) continue;
        ways.push_back({ p.wall, p.a, p.b, p.y0, p.y1 });
        const Face f = inner(s.plan, b, p.wall);
        const float qa = along(b, p.wall, p.a), qb = along(b, p.wall, p.b), x0 = std::min(qa, qb), x1 = std::max(qa, qb), deep = d - .215f;
        if (deep < .02f) continue;
        reveal(q.of(K::Plaster), f, { x0, x1, p.y0, p.y1 }, deep, r.f.dress.wall * .95f, true);
        Mesh& m = h.things.at(f.at(x0, 0, 0)).of(K::Metal);
        for (int i = 0; i <= p.cols; ++i) {
            const float x = lerpf(x0 + .03f, x1 - .03f, (float)i / (float)p.cols);
            panel(m, f, x - .03f, x + .03f, p.y0, p.y1, -deep + .03f, p.frame);
        }
        for (int i = 0; i <= p.rows; ++i) {
            const float y = lerpf(p.y0 + .03f, p.y1 - .03f, (float)i / (float)p.rows);
            panel(m, f, x0, x1, y - .025f, y + .025f, -deep + .025f, p.frame);
        }
    }
    walls(h, q, b, ways, r.f.dress);
    if (r.foot) {
        const Finish& f = r.f;
        const Vec3 fa = f.fa, fb = f.fb;
        if (f.ground == Ground::Boards) {
            const bool longU = b.u1 - b.u0 > b.v1 - b.v0;
            const float across = longU ? b.v1 - b.v0 : b.u1 - b.u0;
            const int n = std::min(90, std::max(1, (int)std::lround(across / f.grain)));
            for (int i = 0; i < n; ++i) {
                const float a = across * (float)i / (float)n, c = across * (float)(i + 1) / (float)n;
                const NyRect one = longU ? NyRect{ b.u0, b.v0 + a, b.u1, b.v0 + c } : NyRect{ b.u0 + a, b.v0, b.u0 + c, b.v1 };
                std::vector<NyRect> cut;
                for (const Box3& o : r.holes) cut.push_back({ o.u0, o.v0, o.u1, o.v1 });
                const Vec3 col = lerp(fa, fb, s.rnd());
                for (const NyRect& e : nyWithout(one, cut)) flat(h, q.of(K::Wood), e.x0, e.x1, e.z0, e.z1, b.y0, true, col);
            }
        } else if (f.ground == Ground::Plain || carpeted(f.ground))
            tiles(h, q.of(floorSkin(f)), b, b.y0, 100.0f, r.holes, [&](int, int, int, int) { return fa; });
        else
            tiles(h, q.of(floorSkin(f)), b, b.y0, f.grain, r.holes, [&](int i, int k, int, int) {
                return f.ground == Ground::Checks ? ((i + k) & 1 ? fb : fa) : fa * (((i * 7 + k * 5) % 9) * .02f + .92f);
            });
    }
    if (r.top) {
        // A low room with a plain floor is an office, a ward or a class: boards hang under the slab.
        const bool boards = b.y1 - b.y0 < 3.7f && (b.u1 - b.u0) * (b.v1 - b.v0) > 16.0f && r.f.ceiling.y > .45f &&
                            (r.f.ground == Ground::Plain || carpeted(r.f.ground) || r.f.ground == Ground::Checks);
        std::vector<NyRect> cut;
        for (const Box3& o : r.above) cut.push_back({ o.u0, o.v0, o.u1, o.v1 });
        for (const NyRect& e : nyWithout({ b.u0, b.v0, b.u1, b.v1 }, cut))
            flat(h, q.of(boards ? K::DropCeiling : K::Plaster), e.x0, e.x1, e.z0, e.z1, b.y1, false, r.f.ceiling);
    }
    h.room(b, r.ambient, r.muffle, r.name.c_str());
}

void Works::raise() {
    std::vector<Box3> voids = m_carved;
    for (const Space& r : m_spaces) voids.push_back(r.b);
    for (const Opening& o : m_openings) voids.push_back(o.b);
    for (const Volume& v : m_volumes) mass(s, v.b, voids, v.skin == K::Metal ? Surface::Metal : Surface::Stone);
    for (int i = 0; i < (int)m_volumes.size(); ++i) outside(i);
    for (const Pane& p : m_panes) pane(p);
    for (Space& r : m_spaces) inside(r);
    for (const Opening& o : m_openings) jambs(o);
}

// ---------------------------------------------------------------- lights ---
void tubes(Works& w, float u, float y, float v, float len, bool alongU, float power) {
    const Vec3 o = w.h.at(u, y, v), a = (alongU ? w.s.plan.r : w.s.plan.in) * (.5f * len), c = cross(kUp, normalize(a));
    NyPart& q = w.h.things.at(o);
    block(q.of(K::Enamel), o - kUp * .05f, a, kUp * .035f, c * .15f, kWhitewash);
    for (float e : { -.07f, .07f }) {
        const Vec3 t = o + c * e - kUp * .108f, k = a * .96f;
        facing(q.glow, -kUp, t - k - c * .02f, t + k - c * .02f, t + k + c * .02f, t - k + c * .02f, kCool * .9f);
        for (float g : { -1.0f, 1.0f })
            facing(q.glow, c * g, t - k + c * (.02f * g), t + k + c * (.02f * g), t + k + c * (.02f * g) + kUp * .022f,
                    t - k + c * (.02f * g) + kUp * .022f, kCool * .8f);
    }
    if (power > 0) w.h.lamp(o - kUp * .3f, power, clampf(8.0f + power * .045f, 9.0f, 18.0f), kCool);
}
void globe(Works& w, float u, float y, float v, float r, float power, float drop) { pendant(w.h, w.h.at(u, y, v), drop, r, Light::Globe, power); }
void dish(Works& w, float u, float y, float v, float power, const Vec3& shade, float drop) {
    const Vec3 o = w.h.at(u, y - drop, v);
    NyPart& q = w.h.things.at(o);
    Mesh& m = q.of(K::Metal);
    rod(m, o, o + kUp * drop, .009f, .009f, kIron, 4);
    lathe(m, o, { { .30f, -.16f }, { .22f, -.05f }, { .06f, .02f }, { 0, .05f } }, shade, 12);
    lathe(m, o, { { .05f, .0f }, { .20f, -.06f }, { .285f, -.16f } }, kWhitewash, 12);
    ball(q.glow, o - kUp * .12f, Vec3(.07f, .08f, .07f), kWarm * .9f, 4, 7);
    if (power > 0) w.h.lamp(o - kUp * .3f, power, clampf(8.0f + power * .045f, 9.0f, 18.0f));
}
void downlight(Works& w, float u, float y, float v, float power, const Vec3& light) {
    const Vec3 o = w.h.at(u, y, v);
    NyPart& q = w.h.things.at(o);
    lathe(q.of(K::Brushed), o, { { .11f, -.004f }, { .15f, -.03f }, { .15f, 0 } }, kSteel, 10);
    for (int i = 0; i < 8; ++i) {
        const float a = TWO_PI * (float)i / 8.0f, b = TWO_PI * (float)(i + 1) / 8.0f;
        const Vec3 c = o - kUp * .015f;
        tri(q.glow, -kUp, c, c + Vec3(std::sin(a), 0, std::cos(a)) * .11f, c + Vec3(std::sin(b), 0, std::cos(b)) * .11f, light * .85f);
    }
    if (power > 0) w.h.lamp(o - kUp * .3f, power, clampf(8.0f + power * .045f, 9.0f, 18.0f), light);
}

// ----------------------------------------------------------------- fronts ---
void course(Works& w, const Face& f, float x0, float x1, float y, float high, float out, const Vec3& col) {
    moulding(w.s.fine.at(f.at(.5f * (x0 + x1), 0, 0)).of(K::Stone), f, x0, x1, y, cornice(high, out), col);
}
void quoins(Works& w, const Face& f, float x, float y0, float y1, float wide, const Vec3& col, bool right) {
    Mesh& m = w.s.fine.at(f.at(x, 0, 0)).of(K::Stone);
    const int n = std::max(1, (int)((y1 - y0) / .42f));
    for (int i = 0; i < n; ++i) {
        const float a = y0 + (y1 - y0) * (float)i / (float)n, t = i & 1 ? wide * .62f : wide;
        bar(m, f, right ? x - t : x, right ? x : x + t, a + .015f, a + (y1 - y0) / (float)n - .015f, 0, .06f, col);
    }
}
void pilasterOn(Works& w, const Face& f, float x, float half, float y0, float y1, float out, const Vec3& col) {
    Mesh& m = w.s.fine.at(f.at(x, 0, 0)).of(K::Stone);
    bar(m, f, x - half, x + half, y0 + .45f, y1 - .45f, 0, out, col, kNoTop | kNoFoot);
    bar(m, f, x - half - .07f, x + half + .07f, y0, y0 + .30f, 0, out + .07f, col, kNoFoot);
    bar(m, f, x - half - .035f, x + half + .035f, y0 + .30f, y0 + .45f, 0, out + .035f, col, kNoFoot);
    bar(m, f, x - half - .04f, x + half + .04f, y1 - .45f, y1 - .30f, 0, out + .04f, col);
    bar(m, f, x - half - .10f, x + half + .10f, y1 - .30f, y1, 0, out + .10f, col);
    for (float e : { -.5f, 0.0f, .5f }) bar(m, f, x + e * half - .035f, x + e * half + .035f, y0 + .6f, y1 - .6f, out, out + .012f, col * 1.08f);
}
float named(Mesh& m, const Face& f, float cx, float y, float size, float most, const std::string& t, float d, const Vec3& col) {
    const float k = std::min(size, size * most / std::max(.01f, nya::textWidth(t, size)));
    letters(m, f, cx, y, k, t, d, col, .15f);
    return k;
}
void written(Mesh& m, const Face& f, float cx, float y, float size, float most, const std::string& t, float d, const Vec3& col) {
    const float k = std::min(size, size * most / std::max(.01f, nya::textWidth(t, size)));
    print(m, f, cx - .5f * nya::textWidth(t, k), y, k, t, d, col);
}

}} // namespace pm::nyciv
