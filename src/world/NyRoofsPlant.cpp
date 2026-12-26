// The roof's own fittings, machines and what people take up there.
#include "NyRoofsItems.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace nyroof {
using namespace nymesh;

// ================================ the roof ===================================
// The parapet boxes of the layout run from 0.26 inside the wall to 0.02 outside
// it and end 0.82 over the roof. The coping caps them and drips a little.
void coping(Pen& p, const Tier& t, const Copes& e, float thick, const Vec3& col, uint32_t seed) {
    // Stones laid end to end, each its own shade and not quite level with the next. They
    // fall towards the roof, so that the rain does not run down the front.
    SimpleMeshData& m = p.of(NySkin::Plaster);
    const Vec3 c = t.mid(), half((t.hi.x - t.lo.x) * .5f, 0, (t.hi.z - t.lo.z) * .5f);
    Dice g(seed * 2654435761u + 77u);
    for (int i = 0; i < 4; ++i) {
        if (e.none[i]) continue;
        const Vec3& n = e.n[i];
        const Frame f(c, n);
        const float deep = std::fabs(dot(half, n)), wide = std::fabs(dot(half, f.r)), o = deep + e.over[i], in = deep - .30f;
        // Front and rear run the whole width; the other two lie between them.
        float a = -wide, b = wide;
        for (int k = 0; k < 4; ++k) {
            const float s = dot(e.n[k], f.r);
            if (std::fabs(s) < .5f) continue;
            const float end = i < 2 ? wide + e.over[k] : wide - .30f;
            (s > 0 ? b : a) = s > 0 ? end : -end;
        }
        const float len = i == 0 && t.hi.y < 30.0f ? 1.20f : 3.40f;    // the front of a low house is what the street sees
        const int stones = std::max(1, (int)std::lround((b - a) / len));
        for (int k = 0; k < stones; ++k) {
            const float x0 = a + (b - a) * (float)k / (float)stones + (k ? .006f : 0.0f), x1 = a + (b - a) * (float)(k + 1) / (float)stones - (k + 1 < stones ? .006f : 0.0f);
            const float y0 = .80f, y1 = .82f + thick + g.in(-.006f, .006f), y2 = y1 - .036f, d = g.in(-.004f, .004f);
            const Vec3 tint = col * g.in(.86f, 1.10f);
            facing(m, kUp, f.at(x0, y1, o + d), f.at(x1, y1, o + d), f.at(x1, y2, in), f.at(x0, y2, in), tint);
            if (e.over[i] > 0) facing(m, n, f.at(x0, y0, o + d), f.at(x1, y0, o + d), f.at(x1, y1, o + d), f.at(x0, y1, o + d), tint);
            facing(m, -n, f.at(x0, y0, in), f.at(x1, y0, in), f.at(x1, y2, in), f.at(x0, y2, in), tint * .9f);
        }
    }
}

void coat(Pen& p, const Plan& r, const Vec3& col) {
    const Frame f(Vec3(0.5f * (r.x0 + r.x1), r.y, 0.5f * (r.z0 + r.z1)), Vec3(0, 0, 1));
    const bool silver = col.y > .35f;                          // the palest coat is aluminium paint
    mat(p.of(silver ? NySkin::SilverRoof : NySkin::Roofing), f, 0, 0.045f, 0, 0.5f * (r.x1 - r.x0), 0.5f * (r.z1 - r.z0), silver ? col * .8f : col);
}

// Tar paper comes in metre-wide rolls; a few of the laps are thick with fresh tar,
// and there is always a square somebody mended.
void seams(Pen& p, const Plan& r, Dice& g, bool alongX) {
    SimpleMeshData& m = p.of(NySkin::Roofing);
    const Frame f(Vec3(0.5f * (r.x0 + r.x1), r.y, 0.5f * (r.z0 + r.z1)), alongX ? Vec3(0, 0, 1) : Vec3(1, 0, 0));
    const float w = 0.5f * (alongX ? r.x1 - r.x0 : r.z1 - r.z0), d = 0.5f * (alongX ? r.z1 - r.z0 : r.x1 - r.x0);
    const int n = std::max(1, std::min(4, (int)(2.0f * d / 6.0f)));
    for (int i = 0; i < n; ++i)
        mat(m, f, 0, 0.062f, -d + 2.0f * d * ((float)i + g.in(.3f, .7f)) / (float)n, w, g.in(.05f, .10f), kTar);
    const float pw = std::min(g.in(.5f, 1.3f), w * .6f), pd = std::min(g.in(.4f, 1.0f), d * .6f);
    mat(m, f, g.in(-1, 1) * (w - pw), 0.075f, g.in(-1, 1) * (d - pd), pw, pd, g.chance(.5f) ? kTar * 0.75f : Vec3(.21f, .21f, .20f));
}

void bulkhead(Pen& p, Plan& r, const Town::Box& cube, int look, Dice& g) {
    const Vec3 c = (cube.lo + cube.hi) * 0.5f, h = (cube.hi - cube.lo) * 0.5f;
    // The door goes where there is the most roof to step out on.
    const Vec3 dirs[4] = { Vec3(1, 0, 0), Vec3(-1, 0, 0), Vec3(0, 0, 1), Vec3(0, 0, -1) };
    const float room[4] = { r.x1 - cube.hi.x, cube.lo.x - r.x0, r.z1 - cube.hi.z, cube.lo.z - r.z0 };
    int door = 0;
    for (int i = 1; i < 4; ++i) if (room[i] > room[door]) door = i;
    const Frame f(Vec3(c.x, cube.lo.y, c.z), dirs[door]);
    const float w = dirs[door].x != 0.0f ? h.z : h.x, d = dirs[door].x != 0.0f ? h.x : h.z, high = 2.0f * h.y;
    {
        const Vec3 a = f.at(-0.7f, 0, d), b = f.at(0.7f, 0, d + 1.3f);
        r.take(std::min(a.x, b.x), std::min(a.z, b.z), std::max(a.x, b.x), std::max(a.z, b.z));
    }
    const Vec3 paint = g.chance(.4f) ? Vec3(.26f, .07f, .05f) : g.chance(.5f) ? Vec3(.09f, .15f, .13f) : Vec3(.24f, .25f, .25f);
    SimpleMeshData& m = p.metal();
    sheet(m, f, 0, 1.06f, d + .04f, .58f, 1.06f, kZinc * .7f);
    sheet(m, f, 0, 1.04f, d + .06f, .46f, 1.00f, paint);
    sheet(p.p.glow, f, 0.0f, 2.36f, d + .05f, .13f, .06f, kWarm);
    // A tin roof that oversails the walls, where something stands on it or by luck.
    if (look != 3 || g.chance(.15f)) crate(p.of(NySkin::Plaster), f, 0, high + .05f, 0, w + .075f, .06f, d + .075f, Vec3(.20f, .20f, .20f));

    if (look == 0) {                                            // the stair comes up under a sloping hood
        const float run = std::min(2.6f, room[door ^ 1] - 0.3f), hw = std::min(w, 1.15f);
        const Vec3 a = f.at(-hw, 0, -d), b = f.at(hw, 0, -d - run);
        const Vec3 past = f.at(-hw, 0, -d - .21f);              // the cube keeps a margin of its own
        if (run > 1.2f && r.open(std::min(past.x, b.x), std::min(past.z, b.z), std::max(past.x, b.x), std::max(past.z, b.z))) {
            r.take(std::min(a.x, b.x), std::min(a.z, b.z), std::max(a.x, b.x), std::max(a.z, b.z));
            const float hi = high - .15f, lo = .55f, z0 = -d, z1 = -d - run;
            SimpleMeshData& wall = p.of(NySkin::Plaster);
            const Vec3 tint(.27f, .25f, .23f);
            for (float s : { -1.0f, 1.0f })
                facing(wall, f.r * s, f.at(s * hw, 0, z0), f.at(s * hw, 0, z1), f.at(s * hw, lo, z1), f.at(s * hw, hi, z0), tint);
            facing(wall, -f.n, f.at(-hw, 0, z1), f.at(hw, 0, z1), f.at(hw, lo, z1), f.at(-hw, lo, z1), tint);
            facing(m, kUp - f.n, f.at(-hw, lo, z1), f.at(hw, lo, z1), f.at(hw, hi, z0), f.at(-hw, hi, z0), kZinc * .8f);
            p.d.solid(f.at(0, 0.6f, 0.5f * (z0 + z1)), f.half(hw, 0.6f, 0.5f * run));
        }
    } else if (look == 1) {                                     // a lift's machine room, reached by a ladder
        const float mw = w * .72f, md = d * .72f, y0 = high + .11f;
        crate(p.of(NySkin::Brick), f, 0, y0 + .8f, 0, mw, .8f, md, Vec3(.36f, .25f, .20f));
        crate(p.of(NySkin::Plaster), f, 0, y0 + 1.66f, 0, mw + .12f, .06f, md + .12f, Vec3(.22f, .22f, .22f));
        for (float s : { -1.0f, 1.0f }) {
            const Frame q(f.at(0, y0, 0), f.r * s);
            sheet(m, q, 0, .95f, mw + .03f, md * .55f, .42f, kLouvre);
            for (int i = 0; i < 3; ++i) sheet(m, q, 0, .65f + .3f * (float)i, mw + .045f, md * .55f, .04f, kZinc);
        }
        ladder(m, f.at(w * .72f, 0, d + .16f), f.at(w * .72f, high + .75f, d + .16f), f.n, kIron);
    } else if (look == 2) {
        skylight(p, Frame(f.at(0, high + .11f, 0), dirs[2]), h.x * .6f, h.z * .6f);
    }
}

// The layout's tank is legs, a floor and a barrel. Iron hoops hold the staves, a
// ladder goes up it and the riser comes down the middle, boxed against the frost.
void tank(Pen& p, const Town::Box& drum, float roofY, Dice& g, bool hoops) {
    const Vec3 c((drum.lo.x + drum.hi.x) * .5f, 0, (drum.lo.z + drum.hi.z) * .5f);
    const float r = (drum.hi.x - drum.lo.x) * .5f / 1.12f, y0 = roofY + 3.5f, y1 = roofY + 6.9f;
    SimpleMeshData& m = p.metal();
    if (hoops)
        for (float t : { .22f, .72f }) {
            const float y = lerpf(y0, y1, t);
            pipe(m, Vec3(c.x, y - .035f, c.z), Vec3(c.x, y + .035f, c.z), r + .035f, r + .035f, kIron, 14);
        }
    const Vec3 dirs[4] = { Vec3(1, 0, 0), Vec3(-1, 0, 0), Vec3(0, 0, 1), Vec3(0, 0, -1) };
    const Frame f(Vec3(c.x, roofY, c.z), dirs[g.n(4)]);
    if (hoops || g.chance(.4f)) ladder(m, f.at(0, .0f, r + .16f), f.at(0, 7.2f, r + .16f), f.n, kIron, .8f);
    pipe(p.of(NySkin::Planks), f.at(0, 0, 0), f.at(0, 3.4f, 0), .26f, .26f, kTimber * .8f, 4);
    if (hoops)                                                  // a strut across each of two sides
        for (float s : { -1.0f, 1.0f }) {
            const Frame q(Vec3(c.x, roofY, c.z), f.r * s);
            cloth(m, q.at(-1.1f, .3f, 1.1f), q.at(1.1f, 3.1f, 1.1f), Vec3(0, .10f, 0), kIron);
        }
}

void chimney(Pen& p, const Frame& f, float w, float d, float high, int pots, const Vec3& brick) {
    crate(p.of(NySkin::Brick), f, 0, .5f * high, 0, w, .5f * high, d, brick, Cheeks | Back);
    crate(p.of(NySkin::Plaster), f, 0, high + .07f, 0, w + .09f, .08f, d + .09f, Vec3(.30f, .28f, .26f));
    const Vec3 clay(.40f, .19f, .11f);
    for (int i = 0; i < pots; ++i) {
        const float x = pots == 1 ? 0.0f : lerpf(-w + .2f, w - .2f, (float)i / (float)(pots - 1));
        const float h = .42f + .16f * (float)((i * 5 + pots) % 3);
        const Vec3 a = f.at(x, high + .13f, 0);
        pipe(p.of(NySkin::Plaster), a, a + Vec3(0, h, 0), .17f, .11f, clay, 4);
        disc(p.of(NySkin::Plaster), a + Vec3(0, h - .01f, 0), kUp, .112f, kTar, 4);
    }
}

// What most houses have: a plain stack, its top black with soot.
void plainChimney(Pen& p, const Frame& f, float w, float high, int pots, const Vec3& brick) {
    const Vec3 soot(.05f, .045f, .04f);
    crate(p.of(NySkin::Brick), f, 0, .5f * high, 0, w, .5f * high, .30f, brick, Stand, &soot);
    for (int i = 0; i < pots; ++i) {
        const Vec3 a = f.at(((float)i - .5f * (float)(pots - 1)) * .5f, high, 0);
        pipe(p.of(NySkin::Plaster), a, a + Vec3(0, .42f + .12f * (float)i, 0), .17f, .11f, Vec3(.40f, .19f, .11f), 4);
    }
}

void skylight(Pen& p, const Frame& f, float w, float d) {
    // A curb, two slopes of wired glass and the bars between the panes.
    crate(p.metal(), f, 0, .17f, 0, w, .17f, d, kZinc * .7f, Cheeks | Back);
    const float top = .34f + .55f * w;
    SimpleMeshData& m = p.metal();
    for (float s : { -1.0f, 1.0f }) {
        const Vec3 out = f.r * s + kUp;
        facing(m, out, f.at(s * w, .34f, -d), f.at(s * w, .34f, d), f.at(0, top, d), f.at(0, top, -d), kGlass);
        tri(m, f.n * s, f.at(-w, .34f, s * d), f.at(w, .34f, s * d), f.at(0, top, s * d), kZinc * .7f);
        const Vec3 lift = normalize(f.r * (s * .55f) + kUp) * .02f;
        const int bars = std::max(1, (int)(d * .9f));
        for (int i = 0; i <= bars; ++i) {
            const float z = lerpf(-d + .03f, d - .03f, (float)i / (float)bars);
            facing(m, out, f.at(s * w, .34f, z - .03f) + lift, f.at(s * w, .34f, z + .03f) + lift,
                   f.at(0, top, z + .03f) + lift, f.at(0, top, z - .03f) + lift, kZinc);
        }
        // The room under it has its lights on.
        facing(p.p.glow, out, f.at(s * w * .86f, .34f + .55f * w * .14f, -d * .86f) + lift * .6f, f.at(s * w * .86f, .34f + .55f * w * .14f, d * .86f) + lift * .6f,
               f.at(s * w * .16f, .34f + .55f * w * .84f, d * .86f) + lift * .6f, f.at(s * w * .16f, .34f + .55f * w * .84f, -d * .86f) + lift * .6f, Vec3(.60f, .46f, .28f));
    }
}

void vent(Pen& p, const Frame& f, int look, float s) {
    SimpleMeshData& m = p.metal();
    if (look == 0) {                                            // a gooseneck
        pipe(m, f.at(0, 0, 0), f.at(0, .85f * s, 0), .14f * s, .14f * s, kZinc, 4);
        pipe(m, f.at(0, .92f * s, -.08f * s), f.at(0, .62f * s, .40f * s), .14f * s, .16f * s, kZinc, 4);
    } else if (look == 1) {                                     // a mushroom
        pipe(m, f.at(0, 0, 0), f.at(0, .5f * s, 0), .15f * s, .15f * s, kZinc * .8f, 4);
        lathe(m, f.at(0, 0, 0), { { .33f * s, .46f * s }, { 0, .78f * s } }, kZinc, 6);
    } else if (look == 2) {                                     // a turbine, forever turning over
        pipe(m, f.at(0, 0, 0), f.at(0, .45f * s, 0), .16f * s, .16f * s, kZinc * .7f, 4);
        ball(m, f.at(0, .68f * s, 0), Vec3(.27f, .25f, .27f) * s, kPale * .9f, 3, 5);
    } else if (look == 3) {                                     // soil stacks: a pair of bare pipes
        pipe(m, f.at(0, 0, 0), f.at(0, .95f * s, 0), .06f, .06f, kIron, 3);
        pipe(m, f.at(.35f, 0, .1f), f.at(.35f, .60f * s, .1f), .05f, .05f, kIron, 3);
    } else {                                                    // ... or only one, fat with tar
        pipe(m, f.at(0, 0, 0), f.at(0, 1.05f * s, 0), .11f, .08f, kIron * 1.4f, 3);
    }
}

// Hoops over the parapet from the top of the fire escape; f stands on the coping.
void parapetLadder(Pen& p, const Frame& f, float down) {
    SimpleMeshData& m = p.metal();
    ladder(m, f.at(0, -down, .16f), f.at(0, 1.0f, .16f), f.n, kIron);
    for (float s : { -.21f, .21f }) {
        cloth(m, f.at(s, 1.0f, .16f), f.at(s, 1.0f, -.75f), Vec3(0, -.045f, 0), kIron);
        cloth(m, f.at(s, 1.0f, -.75f), f.at(s, 1.0f, -.70f), Vec3(0, -1.9f, 0), kIron);
    }
    for (float y = -down + .4f; y < .0f; y += 2.2f) crate(m, f, 0, y, .07f, .23f, .025f, .09f, kIron, Top | Bottom);
}

// ================================== plant ====================================
void condenser(Pen& p, const Frame& f, Dice& g) {
    SimpleMeshData& m = p.metal();
    const float h = g.in(.38f, .55f);
    const Vec3 col = kPale * g.in(.75f, 1.05f);
    crate(m, f, 0, .5f * (.16f + 2 * h), 0, .5f, .08f + h, .44f, col);
    const float top = .16f + 2 * h;
    disc(m, f.at(0, top + .015f, 0), kUp, .34f, kLouvre, 6);
    sheet(m, f, 0, .16f + h, .455f, .42f, h * .78f, kLouvre);
}

void duct(Pen& p, const Frame& f, float len) {
    SimpleMeshData& m = p.metal();
    crate(m, f, 0, .62f, .5f * len, .32f, .26f, .5f * len, kZinc, All & ~Back);
    for (float z = .7f; z < len - .7f; z += 1.6f) crate(m, f, 0, .47f, z, .35f, .46f, .035f, kZinc * .7f, Top | Left | Right);
    // It goes down into the building through a curb.
    crate(m, f, 0, .30f, len - .30f, .40f, .32f, .34f, kZinc * .85f, Cheeks);
}

void airHandler(Pen& p, const Frame& f, float w, Dice& g) {
    SimpleMeshData& m = p.metal();
    const Vec3 col = (g.chance(.5f) ? kPale : Vec3(.40f, .43f, .42f)) * g.in(.8f, 1.0f);
    for (float s : { -.7f, .7f }) crate(m, f, s * w, .15f, 0, .08f, .15f, 1.0f, kIron, Cheeks);
    crate(m, f, 0, 1.15f, 0, w, .85f, .95f, col, All);
    // Access panels with their joints, a filter bank, two fans on the lid.
    const int n = std::max(2, (int)(w / .6f));
    for (int i = 0; i < n; ++i) {
        const float x = lerpf(-w, w, ((float)i + .5f) / (float)n);
        sheet(m, f, x, 1.15f, .965f, w / (float)n - .05f, .72f, i == 0 ? kLouvre : col * .86f);
    }
    for (float s : { -.45f, .45f }) {
        pipe(m, f.at(s * w, 2.0f, 0), f.at(s * w, 2.28f, 0), .48f, .48f, kZinc, 8);
        disc(m, f.at(s * w, 2.24f, 0), kUp, .47f, kLouvre, 8);
    }
    p.solid(f, 0, 1.0f, 0, w, 1.0f, .95f);
}

void coolingTower(Pen& p, const Frame& f, int cells) {
    SimpleMeshData& m = p.metal();
    const float w = 1.5f * (float)cells;
    const Vec3 col(.46f, .47f, .45f);
    for (int i = 0; i <= cells; ++i) crate(m, f, lerpf(-w + .1f, w - .1f, (float)i / (float)cells), .35f, 0, .09f, .35f, 1.4f, kIron, Cheeks | Back);
    crate(m, f, 0, 2.05f, 0, w, 1.35f, 1.45f, col, All);
    for (float s : { -1.0f, 1.0f }) {                          // the wet louvres, front and back
        const Frame q(f.o, f.n * s);
        sheet(m, q, 0, 1.75f, 1.47f, w - .12f, .85f, kLouvre);
        for (int i = 0; i < 4; ++i) sheet(m, q, 0, 1.15f + .42f * (float)i, 1.485f, w - .10f, .06f, col * .9f);
    }
    for (int i = 0; i < cells; ++i) {
        const float x = -w + 1.5f + 3.0f * (float)i;
        pipe(m, f.at(x, 3.40f, 0), f.at(x, 4.05f, 0), 1.18f, 1.05f, col * .85f, 10);
        disc(m, f.at(x, 3.92f, 0), kUp, 1.05f, kLouvre, 10);
        mat(m, f, x, 3.98f, 0, 1.0f, .06f, kZinc);
    }
    ladder(m, f.at(-w * .3f, 0, 1.62f), f.at(-w * .3f, 3.6f, 1.62f), f.n, kIron, .5f);
    p.solid(f, 0, 1.7f, 0, w, 1.7f, 1.45f);
}

// ============================= people's things ===============================
void aerial(Pen& p, const Frame& f, float high, Dice& g) {
    SimpleMeshData& m = p.metal();
    pipe(m, f.at(0, 0, 0), f.at(0, high, 0), .03f, .02f, kZinc, 3);
    const int n = 3 + g.n(2);
    const float y = high - .15f;
    cloth(m, f.at(0, y, -.7f), f.at(0, y, .8f), Vec3(0, -.03f, 0), kZinc);
    for (int i = 0; i < n; ++i) {
        const float z = lerpf(-.65f, .75f, (float)i / (float)(n - 1)), w = lerpf(.62f, .28f, (float)i / (float)(n - 1));
        cloth(m, f.at(-w, y + .02f, z), f.at(w, y + .02f, z), Vec3(0, -.025f, 0), kZinc);
    }
}

void dish(Pen& p, const Frame& f, float r) {
    SimpleMeshData& m = p.metal();
    pipe(m, f.at(0, 0, 0), f.at(0, 1.1f * r + .3f, 0), .05f, .05f, kIron, 4);
    const Vec3 axis = normalize(f.n + kUp * .75f), c = f.at(0, 1.1f * r + .35f, .08f);
    const Vec3 x = f.r, y = cross(axis, x);
    const int n = 8;
    for (int i = 0; i < n; ++i) {
        const float a = TWO_PI * (float)i / (float)n, b = TWO_PI * (float)(i + 1) / (float)n;
        const Vec3 u = c + (x * std::cos(a) + y * std::sin(a)) * r + axis * (.28f * r), v = c + (x * std::cos(b) + y * std::sin(b)) * r + axis * (.28f * r);
        tri(m, axis, c, u, v, kPale);
        tri(m, -axis, c - axis * .02f, u - axis * .005f, v - axis * .005f, kPale * .7f);
    }
    const Vec3 horn = c + axis * (.85f * r);
    cloth(m, c - y * (r * .9f) + axis * (.25f * r), horn, Vec3(0, .04f, 0), kIron);
    pipe(m, horn - axis * .06f, horn + axis * .08f, .06f, .04f, kIron, 4);
}

void solar(Pen& p, const Frame& f, float w, int rows) {
    SimpleMeshData& m = p.metal();
    const Vec3 cell(.018f, .028f, .065f);
    for (int i = 0; i < rows; ++i) {
        const float z = 1.5f * ((float)i - .5f * (float)(rows - 1));
        const Vec3 a = f.at(-w, .22f, z + .48f), b = f.at(w, .22f, z + .48f), c = f.at(w, .72f, z - .42f), d = f.at(-w, .72f, z - .42f);
        const Vec3 out = f.n * .5f + kUp;
        facing(m, out, a, b, c, d, cell);
        facing(m, -out, a, b, c, d, kZinc * .6f);
        const int n = std::max(2, (int)(w * 1.2f));
        for (int k = 0; k <= n; ++k) {                          // the frames between the panels
            const Vec3 q = f.r * (2.0f * w * (float)k / (float)n - (k == n ? .04f : 0.0f)), lift = normalize(out) * .012f;
            facing(m, out, a + q + lift, a + q + f.r * .04f + lift, d + q + f.r * .04f + lift, d + q + lift, kPale);
        }
        for (float s : { -1.0f, 1.0f }) crate(m, f, s * (w - .1f), .34f, z - .38f, .03f, .34f, .03f, kZinc, Cheeks | Back);
        crate(p.of(NySkin::Plaster), f, 0, .10f, z + .42f, w, .11f, .10f, Vec3(.33f, .33f, .32f));
    }
}

void shrub(Pen& p, const Vec3& c, float r, float high, Dice& g) {
    ball(p.of(NySkin::Grass), c + Vec3(0, .5f * high, 0), Vec3(r, .5f * high, r), kGreen * g.in(.75f, 1.05f), 3, 4);
}

void planter(Pen& p, const Frame& f, float w, Dice& g, bool tall) {
    const bool wood = g.chance(.6f);
    const Vec3 soil(.10f, .07f, .05f);
    crate(p.of(wood ? NySkin::Wood : NySkin::Plaster), f, 0, .28f, 0, w, .28f, .35f, wood ? kTimber : Vec3(.40f, .38f, .35f), Stand, &soil);
    if (!tall) {                                                // a clipped hedge
        crate(p.of(NySkin::Grass), f, 0, .56f + .5f * g.in(.35f, .7f), 0, w - .08f, .36f, .25f, kGreen * g.in(.7f, 1.05f));
        return;
    }
    const int n = std::max(1, (int)(w / .9f));
    for (int i = 0; i < n; ++i) {
        const float x = lerpf(-w, w, ((float)i + .5f) / (float)n);
        const float h = g.in(1.5f, 2.3f);                       // little trees in a box
        pipe(p.of(NySkin::Planks), f.at(x, .5f, 0), f.at(x, h, 0), .045f, .03f, kTimber * .7f, 3);
        shrub(p, f.at(x, h - .3f, 0), g.in(.5f, .75f), g.in(1.1f, 1.6f), g);
    }
}

void garden(Pen& p, const Frame& f, float w, float d, Dice& g) {
    SimpleMeshData& wood = p.of(NySkin::Wood);
    // Decking in boards, two tones, with a skirt.
    crate(wood, f, 0, .09f, 0, w, .09f, d, kTimber, Stand);
    const int boards = std::max(3, (int)(w / .7f));
    for (int i = 0; i < boards; i += 2)
        mat(wood, f, lerpf(-w, w, ((float)i + .5f) / (float)boards), .20f, 0, w / (float)boards, d, kTimber * 1.25f);
    planter(p, Frame(f.at(0, .18f, -d + .4f), f.n), w * .92f, g, false);
    planter(p, Frame(f.at(w - .4f, .18f, .35f), f.r), std::max(.5f, d * .55f), g, g.chance(.6f));
    if (g.chance(.5f) && d > 1.5f) {                            // a pergola strung with bulbs
        const float px = w - .95f, pz = d - .35f;
        for (float a : { -1.0f, 1.0f }) for (float b : { -1.0f, 1.0f })
            crate(wood, f, a * px, 1.30f, b * pz * .72f, .05f, 1.12f, .05f, kTimber, Cheeks | Back);
        for (float b : { -1.0f, 1.0f }) crate(wood, f, 0, 2.47f, b * pz * .72f, px + .2f, .06f, .04f, kTimber, All);
        const int slats = std::max(3, (int)(px * 1.5f));
        for (int i = 0; i < slats; ++i) {
            const float x = lerpf(-px, px, (float)i / (float)(slats - 1));
            crate(wood, f, x, 2.545f, 0, .05f, .015f, pz * .72f + .2f, kTimber * 1.1f, Top | Bottom);
            if (i & 1) sheet(p.p.glow, f, x, 2.36f, pz * .72f + .02f, .045f, .05f, kWarm);
        }
    } else {                                                    // or an umbrella
        const Vec3 c = f.at(-w * .25f, .18f, .1f);
        const Vec3 shade = g.chance(.5f) ? Vec3(.52f, .12f, .08f) : g.chance(.5f) ? Vec3(.62f, .58f, .48f) : Vec3(.10f, .28f, .34f);
        pipe(p.metal(), c, c + Vec3(0, 2.3f, 0), .03f, .03f, kPale, 4);
        for (int i = 0; i < 6; ++i) {
            const float a = TWO_PI * (float)i / 6.0f, b = TWO_PI * (float)(i + 1) / 6.0f;
            const Vec3 u = c + Vec3(std::cos(a) * 1.25f, 1.95f, std::sin(a) * 1.25f), v = c + Vec3(std::cos(b) * 1.25f, 1.95f, std::sin(b) * 1.25f);
            const Vec3 tip = c + Vec3(0, 2.42f, 0), out = (u + v) * .5f - c;
            tri(p.of(NySkin::Plaster), Vec3(out.x, 1.0f, out.z), u, v, tip, (i & 1) ? shade : shade * .8f);
            tri(p.of(NySkin::Plaster), Vec3(0, -1, 0), u, v, tip - Vec3(0, .02f, 0), shade * .6f);
        }
        crate(wood, Frame(c, f.n), 0, .72f, 0, .45f, .03f, .45f, kTimber * 1.3f, All);
    }
    for (int i = 0; i < 2; ++i) {                               // two chairs
        const Frame c(f.at(-w * .25f + (i ? .95f : -.95f), .18f, .15f), f.r * (i ? -1.0f : 1.0f));
        crate(wood, c, 0, .22f, 0, .24f, .22f, .24f, kPale);
        crate(wood, c, 0, .70f, -.23f, .24f, .28f, .02f, kPale, Front | Back);
    }
}

void washing(Pen& p, const Frame& f, float w, Dice& g) {
    SimpleMeshData& m = p.metal();
    for (float s : { -1.0f, 1.0f }) {
        pipe(m, f.at(s * w, 0, 0), f.at(s * w, 2.1f, 0), .04f, .035f, kIron, 4);
        cloth(m, f.at(s * w, 2.08f, -.45f), f.at(s * w, 2.08f, .45f), Vec3(0, -.05f, 0), kIron);
    }
    const Vec3 linen[5] = { Vec3(.66f, .66f, .64f), Vec3(.30f, .42f, .58f), Vec3(.62f, .30f, .26f), Vec3(.64f, .60f, .42f), Vec3(.22f, .26f, .32f) };
    for (float z : { -.42f, .42f }) {
        cloth(m, f.at(-w, 2.06f, z), f.at(w, 2.06f, z), Vec3(0, -.012f, 0), kPale);
        for (float x = -w + .25f; x < w - .5f; ) {
            const float c = g.in(.35f, 1.1f), end = std::min(x + c, w - .15f);
            if (g.chance(.75f))
                cloth(p.of(NySkin::Plaster), f.at(x, 2.05f, z), f.at(end, 2.05f, z), Vec3(0, -g.in(.5f, 1.35f), 0) + f.n * g.in(-.12f, .12f), linen[g.n(5)]);
            x = end + g.in(.08f, .4f);
        }
    }
}

// A pigeon loft: boards, a wire flight in front, a lean-to roof and a landing shelf.
void loft(Pen& p, const Frame& f, Dice& g) {
    SimpleMeshData& wood = p.of(NySkin::Wood);
    const Vec3 paint = g.chance(.5f) ? Vec3(.20f, .30f, .34f) : Vec3(.42f, .20f, .13f);
    for (float a : { -1.3f, 1.3f }) for (float b : { -.8f, .8f }) crate(wood, f, a, .22f, b, .06f, .22f, .06f, kTimber, Cheeks | Back);
    crate(wood, f, 0, 1.25f, -.25f, 1.45f, .81f, .70f, paint, All);
    crate(wood, f, 0, 2.12f, -.05f, 1.58f, .05f, 1.0f, kTar * 2.0f, All);
    crate(wood, f, 0, .50f, .72f, 1.45f, .04f, .28f, kTimber, All);
    for (int i = 0; i < 5; ++i) {                               // pigeon holes
        const float x = lerpf(-1.15f, .35f, (float)i / 4.0f);
        sheet(wood, f, x, 1.55f, .465f, .12f, .14f, Vec3(.02f, .02f, .02f));
        crate(wood, f, x, 1.38f, .53f, .15f, .015f, .07f, kTimber * 1.3f, Top | Front | Bottom);
        if (g.chance(.6f)) ball(p.of(NySkin::Plaster), f.at(x + g.in(-.05f, .05f), 1.45f, .54f), Vec3(.055f, .055f, .10f), Vec3(.34f, .35f, .39f) * g.in(.7f, 1.6f), 3, 5);
    }
    sheet(wood, f, 1.0f, 1.22f, .47f, .32f, .72f, paint * .6f);
    p.solid(f, 0, 1.1f, 0, 1.45f, 1.1f, .95f, Surface::Wood);
}

// Two looks: thirteen stripes with a canton, or a plain tricolour of the house.
void flag(SimpleMeshData& m, const Vec3& hoist, const Vec3& fly, float drop, int look) {
    const Vec3 along = fly - hoist, down(0, -drop, 0);
    const Vec3 red(.50f, .03f, .04f), white(.66f, .66f, .64f), blue(.03f, .06f, .24f);
    if (look == 0) {
        const int n = 7;
        for (int i = 0; i < n; ++i) {
            const Vec3 a = hoist + down * ((float)i / (float)n);
            cloth(m, a, a + along, down * (1.0f / (float)n), (i & 1) ? white : red);
        }
        const Vec3 off = normalizeSafe(cross(along, down), Vec3(1, 0, 0)) * .012f;
        for (float s : { -1.0f, 1.0f })
            facing(m, off * s, hoist + off * s, hoist + along * .42f + off * s, hoist + along * .42f + down * .55f + off * s, hoist + down * .55f + off * s, blue);
        return;
    }
    const Vec3 a[3] = { look == 1 ? blue : Vec3(.04f, .22f, .12f), white, look == 1 ? Vec3(.58f, .22f, .03f) : Vec3(.55f, .42f, .06f) };
    for (int i = 0; i < 3; ++i) cloth(m, hoist + along * ((float)i / 3.0f), hoist + along * ((float)(i + 1) / 3.0f), down, a[i]);
}

} // namespace nyroof
} // namespace pm
