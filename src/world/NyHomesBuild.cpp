// Walls, the holes in them, floors and ceilings.
#include "NyHomesKit.h"
#include <cstdio>

namespace pm {
namespace nyhome {
namespace {
using K = NySkin;
bool some(const Vec3& c) { return c.x + c.y + c.z > 0; }
const Vec3 kIron(.07f, .072f, .078f);

// A piece of one side of a wall, in two colours when it has a dado.
void side(Pen& p, float x0, float x1, float y0, float y1, float z, float to, const Face_& f) {
    if (x1 - x0 < .004f || y1 - y0 < .004f) return;
    const float split = some(f.low) ? clampf(f.lowTo, y0, y1) : y0;
    if (split - y0 > .004f) p.face(p.of(f.skin), x0, x1, y0, split, z, f.low, to);
    if (y1 - split > .004f) p.face(p.of(f.skin), x0, x1, split, y1, z, f.col, to);
}
}

Builder::Builder(HomeKind k, NyDetail& to) : plan(homePlan(k)), out(to), g(0x40AE5u + 101u * (uint32_t)k) {
    fit.range = 60.0f; fine.range = 26.0f;
    fit.clean = fine.clean = true;
}

void Builder::wall(bool alongX, float at, float a, float b, float thick, const Face_& plus, const Face_& minus, std::vector<Gap> gaps, int inside, bool solid) {
    // In the wall's own frame x runs along it and +z is its positive side. Along z that turns x round.
    if (!alongX) { for (Gap& q : gaps) { const float t = q.a; q.a = -q.b; q.b = -t; } const float t = a; a = -b; b = -t; }
    Pen p = alongX ? s(0, 0, at) : s(at, 0, 0, 1), q = alongX ? f(0, 0, at) : f(at, 0, 0, 1);
    std::sort(gaps.begin(), gaps.end(), [](const Gap& l, const Gap& r) { return l.a < r.a; });
    const float h = .5f * thick;
    auto piece = [&](float x0, float x1, float y0, float y1) {
        side(p, x0, x1, y0, y1, h, 1, plus); side(p, x0, x1, y0, y1, -h, -1, minus);
        if (y0 > .01f || x1 - x0 < .03f) return;
        if (some(plus.skirt)) q.slab(K::Wood, x0, x1, 0, .11f, h, h + .014f, plus.skirt, Front | Top | Left | Right);
        if (some(minus.skirt)) q.slab(K::Wood, x0, x1, 0, .11f, -h - .014f, -h, minus.skirt, Back | Top | Left | Right);
    };
    const Face_& ends = some(minus.skirt) ? plus : minus;
    float from = a, run = a;                                       // where the stone begins again; where the solid does
    for (const Gap& w : gaps) {
        piece(from, w.a, 0, high); piece(w.a, w.b, 0, w.y0); piece(w.a, w.b, w.y1, high);
        joinery(p, q, w, h, inside);
        const bool through = w.kind == Hole::Door || w.kind == Hole::Leaf || w.kind == Hole::Arch || w.kind == Hole::Glazed;
        if (through && solid) {
            if (w.a - run > .01f) p.solid(run, w.a, 0, high, -h, h, Surface::Stone);
            if (high - w.y1 > .02f) p.solid(w.a, w.b, w.y1, high, -h, h, Surface::Stone);
            run = w.b;
        }
        from = w.b;
    }
    piece(from, b, 0, high);
    if (solid && b - run > .01f) p.solid(run, b, 0, high, -h, h, Surface::Stone);
    p.sheet(p.of(ends.skin), Vec3(-1, 0, 0), Vec3(a, 0, -h), Vec3(a, 0, h), Vec3(a, high, h), Vec3(a, high, -h), ends.col);
    p.sheet(p.of(ends.skin), Vec3(1, 0, 0), Vec3(b, 0, -h), Vec3(b, 0, h), Vec3(b, high, h), Vec3(b, high, -h), ends.col);
}

void Builder::joinery(Pen p, Pen q, const Gap& w, float h, int inside) {
    const float a = w.a, b = w.b, y0 = w.y0, y1 = w.y1, mid = .5f * (a + b);
    const bool window = w.kind == Hole::Sash || w.kind == Hole::Steel || w.kind == Hole::Port;
    const Vec3 lining = w.kind == Hole::Steel ? Vec3(.30f, .16f, .12f) : w.kind == Hole::Arch ? trim * .95f : trim;
    const K skin = w.kind == Hole::Steel ? K::Brick : K::Wood;
    p.sheet(p.of(skin), Vec3(1, 0, 0), Vec3(a, y0, -h), Vec3(a, y0, h), Vec3(a, y1, h), Vec3(a, y1, -h), lining);
    p.sheet(p.of(skin), Vec3(-1, 0, 0), Vec3(b, y0, -h), Vec3(b, y0, h), Vec3(b, y1, h), Vec3(b, y1, -h), lining);
    p.sheet(p.of(skin), Vec3(0, -1, 0), Vec3(a, y1, -h), Vec3(b, y1, -h), Vec3(b, y1, h), Vec3(a, y1, h), lining * .8f);
    if (window) p.sheet(p.of(skin), Vec3(0, 1, 0), Vec3(a, y0, -h), Vec3(b, y0, -h), Vec3(b, y0, h), Vec3(a, y0, h), lining * 1.05f);
    else q.floor(K::Wood, a, b, -h, h, .002f, ink::walnut);

    auto casing = [&](float s) {                                   // boards round the hole on the side s
        const float z0 = s > 0 ? h : -h - .022f, z1 = z0 + .022f, c = .085f, foot = window ? y0 : 0.0f;
        for (float x : { a - c, b }) q.slab(K::Wood, x, x + c, foot, y1, z0, z1, trim, Left | Right | (s > 0 ? Front : Back));
        q.slab(K::Wood, a - c - .02f, b + c + .02f, y1, y1 + c + .015f, z0, s > 0 ? z1 + .012f : z1, trim * 1.03f, Whole);
        if (window) q.slab(K::Wood, a - c - .02f, b + c + .02f, y0 - .035f, y0, s > 0 ? z0 : z0 - .05f, s > 0 ? z1 + .05f : z1, trim * 1.05f, Whole);
    };
    if (w.kind != Hole::Steel) { if (inside >= 0) casing(1); if (inside <= 0) casing(-1); }
    if (inside && window) {                                        // outside: a stone under it and one over it
        const float z0 = inside > 0 ? -h - .06f : h, z1 = z0 + .06f;
        p.slab(K::Stone, a - .08f, b + .08f, y0 - .09f, y0, z0, z1, ink::stone, Whole);
        if (w.kind != Hole::Port) p.slab(K::Stone, a - .08f, b + .08f, y1, y1 + .16f, inside > 0 ? z0 + .03f : z0, inside > 0 ? z1 : z1 - .03f, ink::stone, Whole);
    }
    const float t = .022f;
    switch (w.kind) {
    case Hole::Sash: {
        const float half = y0 + .5f * (y1 - y0), wide = b - a, zi = .016f * (inside < 0 ? -1.0f : 1.0f);
        const int panes = wide > 1.5f ? 2 : 1;
        for (int k = 0; k < panes; ++k) {
            const float l = a + wide * (float)k / (float)panes, r = l + wide / (float)panes;
            for (int s = 0; s < 2; ++s) {                          // the lower sash stands before the upper one
                const float lo = s ? half - .02f : y0, hi = s ? y1 : half + .02f, z = s ? -zi : zi;
                q.slab(K::Wood, l, r, lo, lo + .045f, z - t * .6f, z + t * .6f, trim, Whole); q.slab(K::Wood, l, r, hi - .04f, hi, z - t * .6f, z + t * .6f, trim, Whole);
                q.slab(K::Wood, l, l + .04f, lo + .045f, hi - .04f, z - t * .6f, z + t * .6f, trim, Left | Right | Front | Back); q.slab(K::Wood, r - .04f, r, lo + .045f, hi - .04f, z - t * .6f, z + t * .6f, trim, Left | Right | Front | Back);
                if (s) q.slab(K::Wood, .5f * (l + r) - .011f, .5f * (l + r) + .011f, lo + .045f, hi - .04f, z - .009f, z + .009f, trim, Left | Right | Front | Back);
            }
        }
        break;
    }
    case Hole::Steel: {
        const int nx = std::max(2, (int)std::lround((b - a) / .62f)), ny = std::max(2, (int)std::lround((y1 - y0) / .55f));
        for (int i = 0; i <= nx; ++i) { const float x = clampf(lerpf(a, b, (float)i / (float)nx), a + .02f, b - .02f), r = i % 2 == 0 ? .020f : .012f; q.slab(K::Metal, x - r, x + r, y0, y1, -.02f, .02f, kIron, Left | Right | Front | Back); }
        for (int j = 0; j <= ny; ++j) { const float y = clampf(lerpf(y0, y1, (float)j / (float)ny), y0 + .02f, y1 - .02f); q.slab(K::Metal, a, b, y - .013f, y + .013f, -.018f, .018f, kIron, Top | Under | Front | Back); }
        // One leaf tips open, on a stay.
        const float z = inside < 0 ? -1.0f : 1.0f; const float x0 = lerpf(a, b, 1.0f / (float)nx), x1 = lerpf(a, b, 2.0f / (float)nx), v0 = lerpf(y0, y1, 1.0f / (float)ny), v1 = lerpf(y0, y1, 2.0f / (float)ny);
        for (float x : { x0 + .02f, x1 - .02f }) bar(q, Vec3(x, v0, -z * .16f), Vec3(x, v1, -z * .02f), .012f, kIron); bar(q, Vec3(x0 + .02f, v0, -z * .16f), Vec3(x1 - .02f, v0, -z * .16f), .012f, kIron);
        break;
    }
    case Hole::Port:
        for (float x : { a, mid - .02f, b - .04f }) q.slab(K::Wood, x, x + .04f, y0, y1, -.02f, .02f, trim, Left | Right | Front | Back);
        for (float y : { y0, y1 - .04f }) q.slab(K::Wood, a + .04f, b - .04f, y, y + .04f, -.02f, .02f, trim, Whole);
        break;
    case Hole::Leaf: case Hole::Glazed: {                          // open outwards, square to the wall
        const float o = inside > 0 ? -1.0f : 1.0f, len = w.kind == Hole::Glazed ? .5f * (b - a) - .02f : b - a - .03f;
        for (int k = 0; k < (w.kind == Hole::Glazed ? 2 : 1); ++k) {
            const float x0 = k ? a - .045f : b, x1 = x0 + .045f; const float z0 = o > 0 ? h + .02f : -h - .02f - len, z1 = z0 + len;
            const Vec3 col = w.kind == Hole::Leaf ? Vec3(.10f, .20f, .16f) : trim;
            for (float y : { .01f, y1 - .14f }) q.slab(K::Wood, x0, x1, y, y + (y < .1f ? .28f : .12f), z0, z1, col, Whole);
            for (float z : { z0, z1 - .10f }) q.slab(K::Wood, x0, x1, .29f, y1 - .14f, z, z + .10f, col, Left | Right | Front | Back);
            if (w.kind == Hole::Leaf) q.slab(K::Wood, x0 + .008f, x1 - .008f, .29f, 1.05f, z0 + .10f, z1 - .10f, col * .85f, Left | Right | Top);
            q.slab(K::Wood, x0 + .008f, x1 - .008f, 1.18f, 1.21f, z0 + .10f, z1 - .10f, col, Whole);
            q.ball(K::Metal, x0 - .02f, 1.0f, o > 0 ? z1 - .05f : z0 + .05f, .022f, .022f, .022f, ink::brass, 3, 6); q.ball(K::Metal, x1 + .02f, 1.0f, o > 0 ? z1 - .05f : z0 + .05f, .022f, .022f, .022f, ink::brass, 3, 6);
            p.solid(x0, x1, 0, y1, z0, z1);
        }
        break;
    }
    default: break;
    }
    // A curtain gathered to each side, in from the wall by a hand's breadth.
    if (some(curtain) && inside && window && w.kind != Hole::Steel) {
        Pen c = q; const float z = inside > 0 ? h + .05f : -h - .05f, d = inside > 0 ? .035f : -.035f, top = y1 + .13f, low = std::max(.08f, y0 - .30f);
        bar(c, Vec3(a - .22f, top, z), Vec3(b + .22f, top, z), .011f, ink::brass, K::Metal, 6);
        for (float s : { -1.0f, 1.0f }) for (int i = 0; i < 5; ++i) {
            const float x0 = (s < 0 ? a - .20f : b + .20f) - s * .062f * (float)i, x1 = x0 - s * .062f, z0 = z + (i % 2 ? d : 0), z1 = z + (i % 2 ? 0 : d);
            c.sheet(c.of(K::Plaster), Vec3(0, 0, inside > 0 ? 1.0f : -1.0f), Vec3(x0, low, z0), Vec3(x1, low, z1), Vec3(x1, top - .015f, z1), Vec3(x0, top - .015f, z0), curtain * (i % 2 ? .78f : 1.0f), true);
        }
    }
}

void Builder::slab(float x0, float x1, float z0, float z1, float y0, float y1, const Vec3& under, const Vec3& over, const Vec3& edge, NySkin skin, bool solid) {
    Pen p = s();
    if (some(under)) p.floor(K::Plaster, x0, x1, z0, z1, y0, under, true);
    if (some(over)) p.floor(K::Stone, x0, x1, z0, z1, y1, over);
    if (some(edge)) p.slab(skin, x0, x1, y0, y1, z0, z1, edge, Left | Right | Front | Back);
    if (solid) p.solid(x0, x1, y0, y1, z0, z1, Surface::Wood);
}

void Builder::floor(float x0, float x1, float z0, float z1, Boards k, const Vec3& a, const Vec3& b) {
    Pen p = f();
    const float w = x1 - x0, d = z1 - z0;
    switch (k) {
    case Boards::Along: case Boards::Across: case Boards::Deck: {
        const bool x = k != Boards::Across;
        const float across = x ? d : w, along = x ? w : d, each = k == Boards::Deck ? .16f : .135f;
        const int n = std::max(1, (int)std::lround(across / each));
        for (int i = 0; i < n; ++i) {
            const float c0 = across * (float)i / (float)n, c1 = across * (float)(i + 1) / (float)n - (k == Boards::Deck ? .012f : 0.0f);
            float at = 0;
            while (at < along - .01f) {
                float to = std::min(along, at + g.in(1.7f, 3.6f)); if (along - to < .5f) to = along;
                const Vec3 col = lerp(a, b, g.f());
                if (x) p.floor(K::Wood, x0 + at, x0 + to, z0 + c0, z0 + c1, 0, col); else p.floor(K::Wood, x0 + c0, x0 + c1, z0 + at, z0 + to, 0, col);
                at = to;
            }
        }
        if (k == Boards::Deck) p.floor(K::Wood, x0, x1, z0, z1, -.012f, a * .35f);
        break;
    }
    case Boards::Herring: {                                        // blocks laid as a zigzag, cut at the border
        p.floor(K::Wood, x0, x1, z0, z1, -.002f, b * .8f);
        const float m = .20f; const Vec3 u(.5f, 0, .5f), v(-.5f, 0, .5f);
        const float X0 = x0 + m, X1 = x1 - m, Z0 = z0 + m, Z1 = z1 - m, s = .55f;
        for (int j = -1; (float)j * s * .5f < Z1 - Z0 + s; ++j) for (int i = 0; (float)i * s < X1 - X0; ++i) for (int e = 0; e < 2; ++e) {
            const Vec3 o(X0 + ((float)i + (e ? 1.0f : 0.0f)) * s, 0, Z0 + (float)j * s * .5f), l = (e ? v : u) * s, t(0, 0, s * .5f - .008f);
            Vec3 c[4] = { o, o + l, o + l + t, o + t }; bool in = true;
            for (Vec3& q : c) { if (q.x < X0 - .001f || q.x > X1 + .001f) in = false; q.z = clampf(q.z, Z0, Z1); }
            if (!in || (c[2].z <= Z0 && c[3].z <= Z0) || (c[0].z >= Z1 && c[1].z >= Z1)) continue;
            p.sheet(p.of(K::Wood), Vec3(0, 1, 0), c[0], c[1], c[2], c[3], lerp(a, b, g.f()));
        }
        break;
    }
    default: {
        const float each = k == Boards::Checks ? .42f : .24f; const int nx = std::max(1, (int)std::lround(w / each)), nz = std::max(1, (int)std::lround(d / each));
        for (int j = 0; j < nz; ++j) for (int i = 0; i < nx; ++i)
            p.floor(K::Stone, x0 + w * (float)i / (float)nx, x0 + w * (float)(i + 1) / (float)nx, z0 + d * (float)j / (float)nz, z0 + d * (float)(j + 1) / (float)nz, 0, k == Boards::Tiles ? ((i % 4 == 0 && j % 4 == 0) ? b : a * g.in(.92f, 1.04f)) : (i + j) % 2 ? a : b);
    } }
}

void Builder::ceilingLamp(float x, float z, float y, Ceil k, float power, float range, const Vec3& col) {
    Pen p = f(x, 0, z);
    float hang = y;
    switch (k) {
    case Ceil::Globe: p.turnedOn(K::Metal, 0, y - .05f, 0, { { .06f, 0 }, { .09f, .05f } }, ink::brass, 10); nymesh::ball(p.glow(), p.f.at(0, y - .15f, 0), Vec3(.13f, .11f, .13f), col, 6, 11); hang = y - .30f; break;
    case Ceil::Bulb: bar(p, Vec3(0, y - .55f, 0), Vec3(0, y, 0), .005f, ink::black, K::Plaster, 4); p.pipe(p.of(K::Metal), Vec3(0, y - .62f, 0), Vec3(0, y - .55f, 0), .018f, .015f, ink::brass, 7); nymesh::ball(p.glow(), p.f.at(0, y - .665f, 0), Vec3(.036f, .046f, .036f), col, 5, 8); hang = y - .75f; break;
    case Ceil::Shade: bar(p, Vec3(0, y - .55f, 0), Vec3(0, y, 0), .006f, ink::black, K::Plaster, 4); p.turnedOn(K::Metal, 0, y - .74f, 0, { { .21f, 0 }, { .17f, .08f }, { .06f, .16f }, { .03f, .20f } }, trim * .9f, 16); p.disc(p.glow(), Vec3(0, y - .72f, 0), Vec3(0, -1, 0), .165f, col, 14); hang = y - .82f; break;
    case Ceil::Tube: p.slab(K::Metal, -.62f, .62f, y - .06f, y, -.06f, .06f, ink::white, Whole); p.slab(p.glow(), -.58f, .58f, y - .095f, y - .06f, -.02f, .02f, col, Whole); hang = y - .2f; break;
    case Ceil::Lantern: p.slab(K::Metal, -.07f, .07f, y - .02f, y, -.07f, .07f, ink::brass, Whole); p.slab(p.glow(), -.05f, .05f, y - .18f, y - .02f, -.05f, .05f, col, Whole); p.slab(K::Metal, -.065f, .065f, y - .20f, y - .18f, -.065f, .065f, ink::brass, Whole); for (float a : { -.06f, .05f }) for (float b : { -.06f, .05f }) p.slab(K::Metal, a, a + .01f, y - .18f, y - .02f, b, b + .01f, ink::brass, Left | Right | Front | Back); hang = y - .28f; break;
    case Ceil::Factory: bar(p, Vec3(0, y - 1.1f, 0), Vec3(0, y, 0), .012f, kIron); p.turnedOn(K::Metal, 0, y - 1.36f, 0, { { .30f, 0 }, { .28f, .05f }, { .10f, .20f }, { .05f, .28f } }, Vec3(.06f, .16f, .11f), 18); p.disc(p.glow(), Vec3(0, y - 1.33f, 0), Vec3(0, -1, 0), .25f, col, 16); hang = y - 1.45f; break;
    }
    f().lamp(x, hang, z, col, power, range);
}

void Builder::rooms(float ambient, float muffle) {
    for (const HomeRoomPlan& r : plan.rooms) {
        if (r.outdoors) continue;
        NyRoom n; n.lo = r.lo; n.hi = r.hi; n.ambient = ambient; n.muffle = muffle; n.home = true;
        std::snprintf(n.name, sizeof n.name, "%s", r.name);
        out.rooms.push_back(n);
    }
}

void Builder::street(const Vec3& at, const char* number, bool awning, const Vec3& awn) {
    // The door looks back along the way one stands before it.
    const float yaw = plan.streetYaw + PI;
    const Frame f0 = Frame::facing(at, Vec3(std::round(std::sin(yaw)), 0, std::round(std::cos(yaw))));
    streetDoor(Pen(fit, out, f0), Vec3(.07f + .10f * g.f(), .05f + .08f * g.f(), .05f + .07f * g.f()), number, awning, awn);
}

void Builder::lifts(const char* up, const char* down) {
    NyPlace p;
    p.use = NyUse::Lift; p.radius = 1.2f;
    p.pos = plan.street; p.to = plan.inside; p.yaw = wrapPi(plan.streetYaw + PI);
    std::snprintf(p.name, sizeof p.name, "%s", up);
    out.places.push_back(p);
    p.pos = plan.inside; p.to = plan.street; p.yaw = wrapPi(plan.spot(HomeSpotKind::Door).yaw + PI);
    std::snprintf(p.name, sizeof p.name, "%s", down);
    out.places.push_back(p);
}

void furnitureLedges(Builder& b, const Vec3& wood) {
    for (const HomeSlot& l : b.plan.slots) if (l.ledge) ledge(Pen(b.fit, b.out, Frame{ l.at, Vec3(1, 0, 0), Vec3(0, 0, 1) }).in(0, 0, 0, l.turn), l.w, l.d, wood);
}

void Builder::finish() {
    std::vector<SimpleMeshData*> all;
    std::vector<int> skins;
    for (NyPart* p : { &shell, &fit, &fine }) {
        for (int s = 0; s < (int)NySkin::Count; ++s) { all.push_back(&p->skin[s]); skins.push_back(s); }
        all.push_back(&p->glow); skins.push_back(-1);
    }
    layered(all, skins);
    for (NyPart* p : { &shell, &fit, &fine }) {
        for (SimpleMeshData& m : p->skin) for (SimpleVertex& v : m.verts) {
            const float t = std::max({ v.col.x, v.col.y, v.col.z });
            if (t > .84f) v.col = v.col * (.84f / t); else if (t < .012f) v.col = v.col + Vec3(.010f, .010f, .010f);
        }
        for (SimpleVertex& v : p->glow.verts) { const float t = std::max({ v.col.x, v.col.y, v.col.z }); if (t > 1.0f) v.col = v.col * (1.0f / t); }
        if (!p->empty()) out.parts.push_back(std::move(*p));
    }
}

} // namespace nyhome

void buildNyHomes(NyDetail& out) {
    using namespace nyhome;
    void (*const make[kHomes])(Builder&) = { buildWalkup, buildRailroad, buildBrownstone, buildLoft, buildHouseboat, buildOverShop, buildPorch, buildPenthouse };
    for (int i = 0; i < kHomes; ++i) { Builder b((HomeKind)i, out); make[i](b); b.finish(); }
}

} // namespace pm
