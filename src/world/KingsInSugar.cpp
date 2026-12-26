// KingsInSugar.cpp - the Cooperage sugar works, cold since 1962. Three copper pans and an
// iron filter stand five storeys high in one hall; gratings go round them level over
// level, stairs climb along the wall, and at the top one steps out by the great letters.
// The pigeons never left. Climbers, a film club and somebody's plants came after.
#include "KingsInYards.h"
#include <cmath>

namespace pm { namespace kingsin {
namespace {
const Vec3 kPan(.50f, .235f, .12f), kGrate(.115f, .105f, .09f), kRawSugar(.46f, .31f, .15f);
const Vec3 kClayPot(.46f, .22f, .12f);
const float kLevel[5] = { 4.7f, 8.7f, 12.7f, 16.7f, 20.7f };
const float kIn = 4.3f, kOut = 21.4f, kNear = 2.8f, kFar = 24.2f, kStairA = 8.0f, kStairB = 13.5f;

// A walk of iron plate and bars with a kerb; one looks down through the slits.
void walk(House& w, float u0, float u1, float v0, float v1, float y) {
    Mesh& m = w.h.form(.5f * (u0 + u1), .5f * (v0 + v1)).of(K::Metal);
    const bool along = u1 - u0 > v1 - v0;
    const float a0 = along ? u0 : v0, a1 = along ? u1 : v1;
    const int n = std::max(1, (int)((a1 - a0) / .62f));
    for (int i = 0; i < n; ++i) {
        const float a = lerpf(a0, a1, (float)i / (float)n) + .012f, b = lerpf(a0, a1, (float)(i + 1) / (float)n) - .012f;
        const Vec3 c = kGrate * ((i * 7) % 5 == 0 ? 1.9f : 1.4f + .1f * (float)(i % 3));
        if (along) w.s.box(m, a, b, y - .035f, y, v0 + .05f, v1 - .05f, c);
        else w.s.box(m, u0 + .05f, u1 - .05f, y - .035f, y, a, b, c);
    }
    for (int s = 0; s < 2; ++s) {
        if (along) w.s.box(m, u0, u1, y - .20f, y + .002f, s ? v1 - .06f : v0, s ? v1 : v0 + .06f, kGrate);
        else w.s.box(m, s ? u1 - .06f : u0, s ? u1 : u0 + .06f, y - .20f, y + .002f, v0, v1, kGrate);
    }
    w.s.solid(u0, u1, y - .16f, y, v0, v1, Surface::Metal);
}
void pan(House& w, float u, float v, float r, float y0, float y1, const Vec3& col, bool open) {
    const Vec3 o = w.h.at(u, 0, v);
    NyPart& q = w.h.forms.at(o);
    Mesh& m = q.of(K::Metal);
    const float h = y1 - y0;
    lathe(m, o,
        { { 0, y0 }, { .16f * r, y0 + .04f }, { .30f * r, y0 + .5f }, { .78f * r, y0 + .15f * h }, { r, y0 + .27f * h }, { r, y0 + .62f * h },
            { .93f * r, y0 + .74f * h }, { .62f * r, y0 + .87f * h }, { .30f * r, y0 + .93f * h }, { .24f * r, y1 }, { 0, y1 } },
        col, 26);
    for (float t : { .28f, .45f, .61f })
        lathe(m, o,
            { { r - .02f, y0 + t * h - .06f }, { r + .06f, y0 + t * h - .05f }, { r + .06f, y0 + t * h + .05f }, { r - .02f, y0 + t * h + .06f } },
            col * .6f, 26);
    for (int k = 0; k < 26; ++k) {
        const float a = TWO_PI * (float)k / 26.0f;
        for (float t : { .28f, .61f })
            ball(m, o + Vec3((r + .07f) * std::cos(a), y0 + t * h, (r + .07f) * std::sin(a)), Vec3(.035f, .035f, .035f), col * .75f, 3, 5);
    }
    for (int k = 0; k < 4; ++k) {
        const float a = .5f * PI * ((float)k + .5f);
        const Vec3 p = o + Vec3(.86f * r * std::cos(a), 0, .86f * r * std::sin(a));
        rod(m, p + kUp * kFoot, p + kUp * (y0 + .26f * h), .13f, .11f, kIron * 1.6f, 8);
        lathe(m, p + kUp * kFoot, { { .26f, 0 }, { .26f, .05f }, { .13f, .12f } }, kIron * 1.6f, 8);
        w.s.solid(u + dot(p - o, w.s.plan.r) - .16f, u + dot(p - o, w.s.plan.r) + .16f, kFoot, y0 + .15f * h, v + dot(p - o, w.s.plan.in) - .16f,
            v + dot(p - o, w.s.plan.in) + .16f, Surface::Metal);
    }
    w.s.solid(u - .8f * r, u + .8f * r, y0 + .15f * h, y0 + .85f * h, v - .8f * r, v + .8f * r, Surface::Metal);
    for (int k = 0; k < 3; ++k) {
        const Vec3 n = w.s.plan.in * -1.0f;
        const Face f = facingTo(o + kUp * (y0 + (.34f + .1f * (float)k) * h) + n * (r - .02f) + w.s.plan.r * (.5f * (float)(k - 1)), n);
        if (k == 1 && open) {
            rod(m, f.at(0, 0, -.1f), f.at(0, 0, .12f), .36f, .36f, col * .55f, 16);
            rod(q.glow, f.at(0, 0, .121f), f.at(0, 0, .126f), .30f, .30f, Vec3(.34f, .15f, .03f), 16);
            continue;
        }
        rod(m, f.at(0, 0, -.1f), f.at(0, 0, .10f), .15f, .15f, kBrass, 11);
        rod(q.of(K::Paper), f.at(0, 0, .10f), f.at(0, 0, .104f), .13f, .13f, kPaper, 11);
        beam(m, f.at(0, 0, .108f), f.at(.08f, .06f * (float)(k - 1), .108f), .008f, kBlack);
    }
}
void loaf(NyPart& q, const Vec3& o, float s, bool wrapped) {
    lathe(q.of(K::Plaster), o, { { .16f * s, 0 }, { .15f * s, .06f * s }, { .07f * s, .42f * s }, { .035f * s, .50f * s }, { 0, .52f * s } },
        wrapped ? kNavy * 3.0f : kFoam * 1.2f, 10);
    if (wrapped) lathe(q.of(K::Paper), o, { { .158f * s, .08f * s }, { .125f * s, .22f * s } }, kPaper, 10);
}
}

void sugarWorks(const nya::Plan& plan, NyDetail& out) {
    House w(out, plan, Place::Sugar, 32.0f, 48.0f);
    const float W = plan.w, D = 26.7f, roofY = kLevel[4], topY = 20.3f, a0 = .7f, a1 = 23.3f, b0 = 23.7f, b1 = W - .7f, z0 = .8f, z1 = D - .5f;
    const Vec3 brick(.36f, .175f, .11f), stone = kLimeDark, iron = kIron * 1.6f;
    const int v = w.volume({ .2f, W - .2f, 0, roofY, .3f, D }, K::Brick, brick, 0, false);
    w.base(v, K::Stone, stone * .8f, 1.0f);
    Finish raw = finish(kBrick * .85f, 0, kOak, Ground::Plain, kConcrete * .8f, kConcrete * .8f);
    raw.dress.skin = K::Brick;
    raw.dress.crown = 0;
    raw.dress.skirt = .1f;
    raw.ceiling = kOldWood * 1.2f;
    Finish cabin = finish(kSage * 1.3f, 1.1f, kPine * .8f, Ground::Boards, kOak * 1.2f, kOak);
    cabin.dress.crown = 0;
    Finish pale = finish(kFoam, 1.2f, kSkyBlue, Ground::Checks, kFoam * .9f, kSlate * 2.0f);
    pale.grain = .5f;
    pale.dress.crown = .1f;
    pale.dress.crownOut = .07f;
    const int hall = w.space({ a0, a1, kFoot, topY, z0, z1 }, raw, "The Cooperage sugar works", .24f, .12f);
    const int store = w.space({ b0, b1, kFoot, 4.3f, z0, 12.8f }, raw, "The sack store", .16f, .7f),
              weigh = w.space({ b0, b1, kFoot, 4.3f, 13.2f, z1 }, cabin, "The weigh office", .2f, .6f);
    const int man = w.space({ b0, b1, kLevel[0], 8.3f, z0, 12.8f }, cabin, "The pan boiler's cabin", .2f, .65f),
              white = w.space({ b0, b1, kLevel[0], 8.3f, 13.2f, z1 }, pale, "The museum of sugar", .22f, .6f);
    const int film = w.space({ b0, b1, kLevel[1], 12.3f, z0, z1 }, raw, "The Saturday film club", .12f, .8f);
    const Box3 way{ a0 + .05f, 2.35f, topY, roofY, kStairA - .1f, kStairB };
    w.at(hall).above.push_back(way);
    w.carve(way);
    w.door(hall, 0, 10.6f, 14.2f, 4.0f, stone, .24f);
    w.door(hall, 1, 5.0f, 6.8f, 2.8f, iron);
    w.door(hall, 1, 18.4f, 19.8f, 2.4f, iron);
    w.door(store, 0, 26.0f, 28.4f, 3.0f, stone, .2f);
    for (const auto& d : { std::pair<int, float>{ man, 5.4f }, { white, 18.0f }, { film, 12.2f } })
        w.door(d.first, 3, d.second, d.second + 1.5f, 2.4f, kOxblood * 1.4f);
    for (int k = 0; k < 4; ++k)
        for (int i = 0; i < 4; ++i) {
            const float u = 1.9f + 5.4f * (float)i, y = kLevel[k] + .8f;
            w.glass(hall, 0, u, u + 3.4f, y, y + (k == 3 ? 2.3f : 2.7f), 6, 5, iron);
        }
    w.glass(man, 0, 24.8f, 28.8f, kLevel[0] + .9f, 7.8f, 5, 4, iron);
    w.windows(v, 0, 23.8f, 30.6f, 2, 2.0f, 9.6f, 12.0f, 4, 4, iron, stone);
    w.windows(v, 0, 23.8f, 30.6f, 2, 2.0f, 13.6f, 16.0f, 4, 4, iron, stone);
    w.windows(v, 0, 23.8f, 30.6f, 2, 2.0f, 17.6f, 19.6f, 4, 4, iron, stone);
    w.raise();
    // ---- the front
    const Face f = w.outer(v, 0);
    NyPart& q = w.h.shells.at(f.at(.5f * f.len, 0, 0));
    auto X = [&](float u) { return w.on(v, 0, u); };
    for (int i = 0; i < 5; ++i) pilasterOn(w, f, X(1.0f + 5.4f * (float)i), .46f, 1.0f, 19.9f, .22f, brick * 1.2f);
    for (int k = 0; k < 4; ++k) course(w, f, 0, f.len, kLevel[k] - .05f, .28f, .12f, stone);
    course(w, f, 0, f.len, 19.9f, .5f, .34f, stone);
    archRing(q.of(K::Stone), f, Arch{ X(12.4f), 1.9f, 0, 4.0f, .5f }, .4f, 0, .26f, stone * 1.1f, 12);
    named(q.of(K::Metal), f, X(27.2f), 3.4f, .36f, 5.6f, "WORKS  EST 1871", .05f, stone * 1.5f);
    {
        const Face s = shifted(f, X(12.4f), 0);
        neon(w, s, 0, 4.98f, .5f, "OPEN  CLIMB AT YOUR OWN RISK", .34f, Vec3(1.0f, .35f, .25f));
    }
    lantern(w.s, f, X(9.9f), 3.0f, .6f, kIron);
    lantern(w.s, f, X(14.9f), 3.0f, .6f, kIron);
    // ---- the walks, their rails, the stairs
    for (int k = 0; k < 4; ++k) {
        const float y = kLevel[k];
        const bool back = k % 2 == 0;    // whether the stair from below lands on the far side
        walk(w, a0 + .02f, a1 - .02f, z0 + .02f, kNear, y);
        walk(w, a0 + .02f, a1 - .02f, kFar, z1 - .02f, y);
        walk(w, kOut, a1 - .02f, kNear, kFar, y);
        walk(w, a0 + .02f, kIn, kNear, kStairA, y);
        walk(w, a0 + .02f, kIn, kStairB, kFar, y);
        if (back) walk(w, kIn, kOut, kStairB, kStairB + 1.5f, y);
        auto rail_ = [&](float u0, float p0, float u1, float p1) { railing(w.h, w.h.at(u0, y, p0), w.h.at(u1, y, p1), 1.05f, Rail::Iron); };
        rail_(kIn, kNear - .04f, kOut, kNear - .04f);
        rail_(kIn, kFar + .04f, kOut, kFar + .04f);
        rail_(kIn - .04f, kNear, kIn - .04f, kStairA);
        if (back) {
            rail_(kIn, kStairB + .04f, kOut, kStairB + .04f);
            rail_(kIn, kStairB + 1.46f, kOut, kStairB + 1.46f);
            rail_(kOut + .04f, kNear, kOut + .04f, kStairB);
            rail_(kOut + .04f, kStairB + 1.5f, kOut + .04f, kFar);
            rail_(kIn - .04f, kStairB + 1.5f, kIn - .04f, kFar);
            rail_(a0 + .05f, kStairA - .04f, kIn, kStairA - .04f);
        } else {
            rail_(kOut + .04f, kNear, kOut + .04f, kFar);
            rail_(kIn - .04f, kStairB, kIn - .04f, kFar);
            rail_(a0 + .05f, kStairB + .04f, kIn, kStairB + .04f);
        }
        for (float u : { kIn - .1f, 12.8f, kOut + .1f })
            for (float z : { kNear - .1f, kFar + .1f }) {
                rod(w.h.form(u, z).of(K::Metal), w.h.at(u, k ? kLevel[k - 1] : kFoot, z), w.h.at(u, y - .2f, z), .09f, .09f, iron, 7);
                w.s.solid(u - .09f, u + .09f, k ? kLevel[k - 1] : kFoot, y - .2f, z - .09f, z + .09f, Surface::Metal);
            }
    }
    for (int k = 0; k < 5; ++k) {
        const float y0 = k ? kLevel[k - 1] : kFoot, high = kLevel[k] - y0;
        const bool up = k % 2 == 0;
        const float u = up ? 1.52f : 3.2f;
        const int n = k ? 23 : 26;
        flight(w.h, w.h.form(u, 11).of(K::Metal), w.free(u, up ? kStairA : kStairB, up ? kToBack : kToFront, y0), 1.4f, high, n,
            (kStairB - kStairA) / (float)n, -.14f, kGrate * 2.2f, kGrate * 1.3f);
        for (float s : { -.70f, .70f }) {
            if (u + s < 1.0f) continue;
            railing(w.h, w.h.at(u + s, y0, up ? kStairA : kStairB), w.h.at(u + s, kLevel[k], up ? kStairB : kStairA), 1.0f, Rail::Iron, false);
        }
    }
    // ---- three pans and the filter, and what joined them: goosenecks, a main, valves with wheels
    pan(w, 9.0f, 8.2f, 2.36f, 2.6f, 12.0f, kPan, true);
    pan(w, 16.6f, 8.2f, 2.35f, 2.6f, 12.0f, kPan * .9f, false);
    pan(w, 16.6f, 19.6f, 2.35f, 2.6f, 14.0f, kCopper * 1.15f, true);
    {
        const Vec3 o = w.h.at(9.0f, kFoot, 19.6f);
        NyPart& p = w.h.forms.at(o);
        lathe(p.of(K::Metal), o, { { 2.0f, 0 }, { 2.0f, .3f }, { 1.75f, .45f }, { 1.75f, 15.6f }, { 1.5f, 16.0f }, { 0, 16.2f } }, kRust * 1.5f, 22);
        for (int i = 0; i < 6; ++i)
            lathe(p.of(K::Metal), o,
                { { 1.752f, 2.4f + 2.5f * (float)i }, { 1.86f, 2.42f + 2.5f * (float)i }, { 1.86f, 2.6f + 2.5f * (float)i },
                    { 1.752f, 2.62f + 2.5f * (float)i } },
                kRust * 1.1f, 22);
        w.s.solid(7.4f, 10.6f, kFoot, 15.8f, 18.0f, 21.2f, Surface::Metal);
        for (int i = 0; i < 46; ++i) {
            const float a = 2.4f * (float)i, y = .7f + .31f * (float)i;
            if (y > 15.2f) break;
            const Vec3 n(std::cos(a) * .6f + (i % 2 ? .2f : -.2f), 0, -1.0f);
            const Vec3 d = normalize(n);
            blob(p.of(K::Plaster), o + d * 1.79f + kUp * y, cross(d, kUp) * .11f, kUp * .08f, d * .07f, kCloths[(i * 5) % 6] * 1.4f, 4, 7);
        }
    }
    for (const auto& c : { std::pair<float, float>{ 9.0f, 12.0f }, { 16.6f, 12.0f } }) {
        Mesh& m = w.h.form(c.first, 8.2f).of(K::Metal);
        Vec3 p = w.h.at(c.first, c.second - .1f, 8.2f);
        for (int i = 1; i <= 8; ++i) {
            const float a = PI * (float)i / 8.0f;
            const Vec3 e = w.h.at(c.first, c.second + .9f + 1.1f * std::sin(a), 8.2f + 1.9f * (1 - std::cos(a)));
            rod(m, p, e, .42f - .015f * (float)i, .405f - .015f * (float)i, kPan, 12);
            p = e;
        }
        rod(m, p, w.h.at(c.first, kLevel[1] + .7f, 12.0f), .30f, .30f, kPan, 12);
        rod(m, w.h.at(c.first, kLevel[1] + .7f, 12.0f), w.h.at(c.first, 1.1f, 12.0f), .30f, .30f, kPan * .7f, 12);
    }
    rod(w.h.form(12.8f, 12).of(K::Metal), w.h.at(5.2f, 1.1f, 12.0f), w.h.at(20.6f, 1.1f, 12.0f), .34f, .34f, iron, 12);
    w.s.solid(5.2f, 20.6f, .75f, 1.45f, 11.66f, 12.34f, Surface::Metal);
    for (int i = 0; i < 4; ++i) {
        const float u = 6.8f + 4.0f * (float)i;
        w.s.box(w.h.form(u, 12).of(K::Brick), u - .2f, u + .2f, kFoot, .78f, 11.75f, 12.25f, kBrick);
        const Face k = w.free(u, 11.66f, kToFront, 1.1f);
        Mesh& m = w.h.thing(u, 11.5f).of(K::Metal);
        rod(m, k.at(0, 0, 0), k.at(0, 0, .3f), .05f, .05f, kSteel, 7);
        for (int j = 0; j < 12; ++j) {
            const float a = TWO_PI * (float)j / 12.0f, b = a + TWO_PI / 12.0f;
            beam(m, k.at(.3f * std::cos(a), .3f * std::sin(a), .3f), k.at(.3f * std::cos(b), .3f * std::sin(b), .3f), .022f, kRed);
            if (j % 3 == 0) beam(m, k.at(0, 0, .3f), k.at(.3f * std::cos(a), .3f * std::sin(a), .3f), .016f, kRed);
        }
    }
    // ---- the floor: a hill of raw sugar gone to rock, a belt up to nowhere, mats for who falls
    {
        const float c = 20.0f, d = 14.6f;
        Mesh& m = w.h.form(c, d).of(K::Plaster);
        const int n = 18;
        auto at = [&](int i, int j) {
            const float a = TWO_PI * (float)i / (float)n, t = (float)j / 6.0f, r = (2.3f + .25f * std::sin(3 * a) + .15f * std::sin(7 * a)) * (1 - t);
            return w.h.at(c + r * std::cos(a) * .55f, kFoot + 1.9f * std::sin(.5f * PI * t) * (1 - .12f * (1 + std::sin(5 * a)) * (1 - t)),
                d + r * std::sin(a));
        };
        for (int i = 0; i < n; ++i)
            for (int j = 0; j < 6; ++j) {
                const Vec3 p[4] = { at(i, j), at(i + 1, j), at(i + 1, j + 1), at(i, j + 1) };
                const Vec3 o = p[0] + p[1] - w.h.at(c, 0, d) * 2.0f + kUp;
                const Vec3 col = kRawSugar * (1.0f + .16f * std::sin(5.1f * (float)i + 2.3f * (float)j));
                if (j < 5) facing(m, o, p[0], p[1], p[2], p[3], col);
                else tri(m, o, p[0], p[1], w.h.at(c, kFoot + 1.9f, d), col);
            }
        w.s.solid(c - .9f, c + .9f, kFoot, 1.5f, d - 1.7f, d + 1.7f, Surface::Dirt);
        look(w, w.free(c - 1.25f, d, kToLeft, kFoot), 0, .75f, "Nine tons of raw sugar, hard as a kerb");
    }
    {
        Mesh& m = w.h.form(20, 20).of(K::Metal);
        const Vec3 lo = w.h.at(20.2f, .6f, 16.8f), hi = w.h.at(20.2f, 4.25f, 23.6f);
        for (float s : { -.32f, .32f }) {
            beam(m, lo + plan.r * s, hi + plan.r * s, .06f, iron);
            for (int i = 0; i < 3; ++i) {
                const Vec3 p = lerp(lo, hi, .1f + .38f * (float)i) + plan.r * s;
                beam(m, p, Vec3(p.x, kFoot, p.z), .045f, iron);
            }
        }
        const Vec3 a = normalize(hi - lo), n = normalize(cross(plan.r, a)) * (cross(plan.r, a).y > 0 ? 1.0f : -1.0f);
        block(w.h.form(20, 20).of(K::Moulded), (lo + hi) * .5f + n * .08f, plan.r * .29f, n * .012f, a * (.5f * length(hi - lo)), kRubber * 2.2f);
        for (int i = 0; i < 9; ++i)
            rod(m, lerp(lo, hi, (float)i / 8.0f) - plan.r * .3f, lerp(lo, hi, (float)i / 8.0f) + plan.r * .3f, .06f, .06f, kSteel * .7f, 7);
        w.s.solid(19.8f, 20.6f, kFoot, 2.2f, 17.4f, 23.8f, Surface::Metal);
    }
    for (int i = 0; i < 3; ++i) {
        const float u = 7.0f + 1.7f * (float)i;
        w.s.box(w.h.thing(u, 16.6f).of(K::Moulded), u - .82f, u + .82f, kFoot, kFoot + .16f, 16.0f, 17.7f, i & 1 ? kSkyBlue : kRed);
        w.s.solid(u - .82f, u + .82f, kFoot, kFoot + .16f, 16.0f, 17.7f, Surface::Grass);
    }
    w.person(w.free(8.4f, 16.9f, kToBack, kFoot + .16f), 0, 0, Act::Look, "holds the rope, chews gum, does not blink", true);
    w.person(w.free(6.4f, 15.4f, kToBack, kFoot), 0, 0, Act::Stand, "chalks both hands and one ear", true);
    w.person(w.free(11.4f, 15.2f, kToLeft, kFoot), 0, 0, Act::Stand, "says left foot, no, your other left", true);
    {
        Vec3 p = w.h.at(8.4f, 1.3f, 17.3f);
        for (int i = 1; i < 14; ++i) {
            const Vec3 e = w.h.at(8.4f + .1f * std::sin(.9f * (float)i), 1.3f + 1.08f * (float)i, 17.45f);
            rod(w.h.form(8.4f, 17).of(K::Moulded), p, e, .012f, .012f, kYellow, 5);
            p = e;
        }
    }
    serve(w, w.free(12.6f, 16.9f, kToRight, kFoot), 0, 0, NyUse::Work, kFinds, "Climb for the flag on the filter");
    for (int i = 0; i < 4; ++i) sack(w, w.wallAt(hall, 2, 7.0f + 1.0f * (float)i), 0, .45f, .36f, kLinen, i & 1 ? "RAW" : "FINE");
    sack(w, w.wallAt(hall, 2, 13.4f), 0, .45f, .36f, kLinen);
    bench(w, w.wallAt(hall, 0, 17.4f), -1.4f, 1.4f, kOak, false);
    w.person(w.wallAt(hall, 0, 17.4f), .4f, .24f, Act::Sit, "worked here, comes to sit, will not climb", true);
    wheelchair(w, w.free(16.0f, 3.0f, kToRight, kFoot));
    for (float u : { 6.6f, 12.8f, 19.2f })
        for (float z : { 4.6f, 22.4f }) {
            bulkhead(w, facingTo(w.h.at(u, 0, z < 10 ? kNear : kFar), plan.in * (z < 10 ? 1.0f : -1.0f)), 0, 4.0f, 60);
        }
    for (int k = 1; k < 4; ++k)
        for (float u : { 6.6f, 19.2f })
            for (float z : { 1.4f, 25.6f })
                if ((k + (u > 10) + (z > 10)) % 2) {
                    const float y = kLevel[k] + 2.7f;
                    const Vec3 o = w.h.at(u, y, z);
                    rod(w.h.forms.at(o).of(K::Metal), o + kUp * .1f, w.h.at(u, k < 3 ? kLevel[k + 1] - .16f : topY, z), .012f, .012f, iron, 5);
                    ball(w.h.forms.at(o).glow, o, Vec3(.10f, .13f, .10f), kWarm, 6, 9);
                    w.s.out.lamps.push_back({ o - kUp * .2f, kWarm, 74, 10, 0, 0 });
                }
    // ---- on the way up: plants on the second walk, a drum kit on the third because nobody hears
    for (int i = 0; i < 7; ++i)
        plantIn(w, w.free(5.0f + 2.5f * (float)i, z1 - .45f, kToFront, kLevel[1]), .9f + .3f * (float)(i % 3), kCloths[i % 6]);
    w.person(w.free(9.0f, 25.0f, kToBack, kLevel[1]), 0, 0, Act::Work, "waters a rubber tree over a drop of eight metres", true);
    {
        const Face b = w.free(22.7f, 8.8f, kToLeft, kLevel[1]);
        sofa(w, b, 1.8f, kOxblood * 1.3f);
        sit(w, b, 0, .42f, "A sofa somebody carried up here");
    }
    w.person(w.free(12.8f, 14.2f, kToFront, kLevel[0]), 0, 0, Act::Look, "looks into the first pan, says hello to it", true);
    w.person(w.free(3.0f, 5.0f, kToRight, kLevel[1]), 0, 0, Act::Look, "is counting storeys out loud", true);
    look(w, w.free(11.2f, 14.2f, kToFront, kLevel[0]), 0, 0, "Pan 1: forty tons at a strike");
    look(w, w.free(13.6f, 14.2f, kToBack, kLevel[2]), 0, 0, "Down through four floors of iron");
    drums(w, w.free(22.3f, 20.4f, kToLeft, kLevel[2]), kGold);
    w.person(w.free(22.3f, 22.6f, kToLeft, kLevel[2]), 0, 0, Act::Look, "drums on the rail, waits for the drummer", true);
    w.person(w.free(2.4f, 20.0f, kToRight, kLevel[3]), 0, 0, Act::Stand, "stops to breathe, calls it the view", true);
    w.person(w.free(9.6f, 1.8f, kToFront, kLevel[3]), 0, 0, Act::Look, "draws the bridge through a broken pane", true);
    w.moves(Mv::Flock, w.free(12.8f, 13.0f, kToFront, 17.8f), 5.0f, 10, .35f);
    for (int i = 0; i < 9; ++i) {
        const Vec3 o = w.h.at(5.0f + 1.9f * (float)i, topY - .42f, i & 1 ? 9.0f : 17.0f);
        blob(w.h.forms.at(o).of(K::Plaster), o + kUp * .08f, plan.r * .14f, kUp * .07f, plan.in * .07f, kSteel * (i % 3 ? .7f : 1.3f), 4, 8);
        ball(w.h.forms.at(o).of(K::Plaster), o + kUp * .16f + plan.r * .12f, Vec3(.04f, .045f, .04f), kSlate * 2.0f, 4, 6);
    }
    for (float z : { 4.6f, 9.0f, 13.0f, 17.0f, 21.6f }) {
        beam(w.h.form(12, z).of(K::Metal), w.h.at(z > 7 && z < 14 ? 4.2f : a0, topY - .54f, z), w.h.at(a1, topY - .54f, z), .10f, iron);
        for (int i = 0; i < 9; ++i)
            beam(w.h.form(12, z).of(K::Metal), w.h.at(4.4f + 2.1f * (float)i, topY - .44f, z), w.h.at(4.4f + 2.1f * (float)i, topY, z), .05f, iron);
    }
    // ---- sacks to the ceiling; the office with its scale; the cabin; the loaves in blue paper; the films
    for (int r = 0; r < 3; ++r)
        for (int i = 0; i < 6 - r; ++i)
            for (int s = 0; s < 2; ++s) {
                const Face k = w.wallAt(store, s ? 1 : 2, s ? 5.0f : 27.0f);
                NyPart& p = w.h.things.at(k.o);
                const float x = -2.1f + .82f * ((float)i + .5f * (float)r);
                blob(p.of(K::Linen), k.at(x, .26f + .44f * (float)r, .46f), k.r * .43f, kUp * .27f, k.n * .40f, kLinen * w.g.in(.72f, .95f), 5, 9);
            }
    solidOn(w.s, w.wallAt(store, 1, 5.0f), -2.6f, 2.5f, 0, 1.5f, 0, .88f);
    solidOn(w.s, w.wallAt(store, 2, 27.0f), -2.6f, 2.5f, 0, 1.5f, 0, .88f);
    w.person(w.free(26.6f, 7.4f, kToRight, kFoot), 0, 0, Act::Work, "restacks them, nobody knows why", true);
    barrow(w, w.free(25.4f, 10.4f, kToBack, kFoot), kRust * 1.6f);
    dish(w, 27.0f, 4.3f, 6.6f, 70, iron, .6f);
    {
        const Face k = w.free(28.2f, 17.0f, kToLeft, kFoot);
        NyPart& p = w.thing(k);
        Mesh& m = p.of(K::Metal);
        crate(m, k, -.7f, .7f, .0f, .12f, -.5f, .5f, iron, kNoFoot);
        crate(m, k, -.08f, .08f, .12f, 1.6f, -.60f, -.48f, iron, 0);
        beam(m, k.at(-.65f, 1.6f, -.54f), k.at(.65f, 1.64f, -.54f), .025f, kBrass);
        lathe(m, k.at(.45f, 1.3f, -.54f), { { .07f, 0 }, { .07f, .14f }, { .02f, .18f }, { 0, .32f } }, kBrass, 9);
        solidOn(w.s, k, -.7f, .7f, 0, .16f, -.5f, .5f, Surface::Metal);
        solidOn(w.s, k, -.1f, .1f, 0, 1.6f, -.62f, -.46f, Surface::Metal);
        look(w, k, 0, .85f, "The sack scale: you are 1.6 sacks");
        const Face d = w.free(27.0f, 22.4f, kToFront, kFoot);
        desk(w, d, 1.8f, Desk::Boss, false);
        w.person(d, 0, -1.05f, Act::Sit, "keeps the visitors' book and a kettle", true);
        cabinets(w, w.wallAt(weigh, 1, 20.4f), -.9f, 4, kSage);
        clockOn(w, w.wallAt(weigh, 0, 27.0f), 0, 2.6f, .26f);
        pictures(w, w.wallAt(weigh, 2, 27.0f), -2.0f, 2.0f, 1.5f, 9, 1013);
        globe(w, 27.0f, 4.3f, 19.4f, .2f, 74, .7f);
        hangCoats(w, w.wallAt(weigh, 3, 24.0f), -1.0f, 1.0f, 6);
    }
    {
        const Face k = w.wallAt(man, 1, 5.4f);
        NyPart& p = w.thing(k);
        crate(p.of(K::Softwood), k, -2.4f, 2.4f, .7f, 2.7f, 0, .06f, kPine * .8f, 0);
        for (int i = 0; i < 18; ++i) {
            const Vec3 o = k.at(-2.0f + .8f * (float)(i % 6), 2.35f - .62f * (float)(i / 6), .06f);
            const Face g = facingTo(o, k.n);
            rod(p.of(K::Metal), o, o + k.n * .07f, .24f, .24f, i % 4 ? kBrass : kIron * 2.0f, 13);
            rod(p.of(K::Paper), o + k.n * .07f, o + k.n * .074f, .20f, .20f, kPaper, 13);
            const float a = .7f + .55f * (float)(i * 5 % 9);
            beam(p.of(K::Enamel), g.at(0, 0, .082f), g.at(.16f * std::cos(a), .16f * std::sin(a), .082f), .008f, i % 5 ? kBlack : kRed);
        }
        look(w, k, 0, 1.0f, "Eighteen gauges, all asleep but one");
        bed(w, w.wallAt(man, 2, 28.6f), Bed::Cot, kNavy * 2.0f);
        const Face t = w.free(26.0f, 9.8f, kToRight, kLevel[0]);
        squareTable(w, t, 1.4f, .8f, kOak, 2);
        const Face c = w.free(26.8f, 9.8f, kToLeft, kLevel[0]);
        chair(w.thing(c), c, Seat::Slat, kWalnut * 1.7f);
        w.person(c, 0, 0, Act::Sit, "is ninety, still smells it, still counts", true);
        kitchenRange(w, w.wallAt(man, 2, 25.6f), -.3f, kIron * 2.2f);
        globe(w, 27.0f, 8.3f, 6.4f, .18f, 66, .6f);
    }
    {
        for (int i = 0; i < 3; ++i) {
            const Face k = w.free(27.1f, 15.4f + 3.5f * (float)i, kToLeft, kLevel[0]);
            NyPart& p = w.thing(k);
            crate(p.of(K::Wood), k, -1.0f, 1.0f, 0, .9f, -.45f, .45f, kFoam, kNoFoot);
            solidOn(w.s, k, -1.0f, 1.0f, 0, 1.0f, -.45f, .45f);
            for (int j = 0; j < 8; ++j)
                loaf(p, k.at(-.75f + .5f * (float)(j % 4), .9f, -.2f + .42f * (float)(j / 4)), .7f + .18f * (float)((i + j) % 3), (i + j) % 3 == 0);
            if (i == 1) {
                Mesh& m = p.of(K::Plaster);
                for (int j = 0; j < 40; ++j)
                    crate(m, k, -.2f + .1f * (float)(j % 4), -.12f + .1f * (float)(j % 4), 1.0f + .085f * (float)(j / 4),
                        1.08f + .085f * (float)(j / 4), .30f, .38f, kFoam * (j & 1 ? 1.2f : 1.05f), 0);
            }
            if (i != 1) look(w, k, 0, .85f, i ? "Loaves. One nipped off what one needed" : "A tower of cubes, 1908, do not breathe");
        }
        w.person(w.free(25.4f, 19.6f, kToRight, kLevel[0]), 0, 0, Act::Look, "licked one once, tells nobody", true);
        for (int i = 0; i < 4; ++i) bill(w, shifted(w.wallAt(white, 1, 19.6f), -4.2f + 2.8f * (float)i, 0), 0, 1.4f, 1.3f, 1.8f, 1021u + (uint32_t)i);
        showcase(w, shifted(w.wallAt(white, 2, 27.0f), 0, .055f), -1.4f, 1.4f, 1.1f, .5f, kSkyBlue, Stock::Jars);
        globe(w, 27.0f, 8.3f, 16.8f, .2f, 80, .6f);
        globe(w, 27.0f, 8.3f, 23.0f, .2f, 70, .6f);
    }
    {
        const Face k = w.wallAt(film, 2, 27.1f);
        NyPart& p = w.h.forms.at(k.o);
        crate(p.of(K::SignBoard), k, -2.75f, 2.75f, .55f, 3.35f, .02f, .10f, kBlack, 0);
        panel(p.glow, k, -2.6f, 2.6f, .7f, 3.2f, .106f, Vec3(.30f, .30f, .27f));
        w.moves(Mv::Neon, shifted(k, 0, .13f, 1.95f), 2.5f, 1.2f, 9);
        w.s.out.lamps.push_back({ k.at(0, 1.9f, 2.0f), Vec3(.75f, .82f, 1.0f), 48, 9, 0, 0 });
        static const char* const g[6] = { "has seen it, says the next line early", "has seen it, cries early", "eats something in paper, slowly",
            "whispers who that is", "came for the warm room", "is asleep in the good chair" };
        for (int r = 0; r < 4; ++r)
            for (int i = 0; i < 4; ++i) {
                const Face c = w.free(25.0f + 1.35f * (float)i, 14.6f + 1.5f * (float)r, kToBack, kLevel[1]);
                chair(w.thing(c), c, (r + i) % 3 ? Seat::Slat : Seat::Club, kCloths[(r * 2 + i) % 6]);
                if ((r + i) % 3 == 0) solidOn(w.s, c, -.36f, .36f, 0, .42f, -.36f, .30f);
                if ((r * 3 + i) % 5 < 3) w.person(c, 0, .02f, Act::Sit, g[(r * 4 + i) % 6], true);
                else if (r == 1 && i == 0) sit(w, c, 0, .02f, "Tonight: THE EEL OF CANAL STREET");
            }
        const Face j = w.free(27.1f, 10.0f, kToBack, kLevel[1]);
        squareTable(w, j, 1.0f, .7f, kPine, 0);
        NyPart& t = w.thing(j);
        crate(t.of(K::Metal), j, -.16f, .16f, .76f, 1.12f, -.26f, .20f, kSlate * 1.6f, 0);
        rod(t.of(K::Chrome), j.at(0, .96f, .20f), j.at(0, .96f, .34f), .05f, .06f, kChrome, 9);
        rod(t.glow, j.at(0, .96f, .341f), j.at(0, .96f, .345f), .045f, .045f, kDay, 9);
        for (float d : { -.22f, .16f }) {
            rod(t.of(K::Brushed), j.at(-.05f, 1.32f, d), j.at(.05f, 1.32f, d), .19f, .19f, kSteel, 14);
            w.moves(Mv::Wheel, facingTo(j.at(.06f, 1.32f, d), j.r), .18f, 3.0f);
        }
        w.person(j, .75f, -.2f, Act::Work, "threads it by feel", true);
        for (int i = 0; i < 6; ++i) bill(w, shifted(w.wallAt(film, 1, 13.5f), -10.0f + 4.0f * (float)i, 0), 0, 1.1f, 1.1f, 1.6f, 1031u + (uint32_t)i);
        barFront(w, w.free(27.1f, 3.6f, kToBack, kLevel[1]), -2.0f, 2.0f, kOxblood, kOak, 3, kRed);
        w.person(w.free(27.1f, 2.0f, kToBack, kLevel[1]), 0, 0, Act::Work, "pops corn, pours something brown", true);
        serve(w, w.free(27.1f, 3.6f, kToBack, kLevel[1]), 1.75f, .75f, NyUse::Shop, 5, "Corn and something brown");
        stringLights(w, { 24.0f, 12.0f, 1.2f }, { 30.2f, 12.0f, 6.6f }, .4f, 12);
        w.s.out.lamps.push_back({ w.h.at(27.1f, 11.2f, 4.6f), kWarm, 44, 7, 0, 0 });
    }
    // ---- what people carried up: rugs, trunks, moulds for loaves, the boiler's own chair
    auto rug = [&](float u, float z, float y, float x, float d, const Vec3& a, const Vec3& b) {
        Mesh& m = w.h.form(u, z).of(K::Plaster);
        for (int i = 0; i < 3; ++i)
            w.s.box(m, u - x + .25f * (float)i, u + x - .25f * (float)i, y + .003f * (float)i, y + .010f + .005f * (float)i, z - d + .25f * (float)i,
                z + d - .25f * (float)i, i & 1 ? b : a);
    };
    {
        rug(26.6f, 6.0f, kLevel[0], 1.5f, 2.2f, kOxblood, kMustard);
        const Face d = w.free(26.4f, 2.6f, kToBack, kLevel[0]);
        desk(w, d, 1.8f, Desk::Boss, false);
        w.person(d, 0, -1.25f, Act::Work, "copies the last strike into a clean book", true);
        sofa(w, w.wallAt(man, 0, 29.4f), 1.7f, kLeather * 1.8f);
        lockers(w, w.wallAt(man, 1, 10.4f), -1.0f, 5, kSage * 1.2f, 1.9f);
        hangCoats(w, w.wallAt(man, 3, 8.6f), -.9f, .9f, 5);
        shelving(w, w.wallAt(man, 3, 2.6f), -1.0f, 1.0f, 2.3f, .3f, 6, Stock::Jars, Stock::Books, kPine, K::Softwood, true);
        pictures(w, w.wallAt(man, 2, 27.2f), -.6f, .9f, 1.6f, 4, 1061);
        plantIn(w, w.free(29.8f, 1.6f, kToFront, kLevel[0]), 1.3f, kRed);
    }
    {
        shelving(w, w.wallAt(white, 3, 22.8f), -2.0f, 2.0f, 2.3f, .32f, 6, Stock::Jars, Stock::Cans, kOak * 1.5f);
        const Face k = w.wallAt(white, 0, 27.0f);
        NyPart& p = w.thing(k);
        crate(p.of(K::Wood), k, -2.4f, 2.4f, 0, .5f, .06f, .8f, kSkyBlue * .8f, kNoFoot);
        solidOn(w.s, k, -2.4f, 2.4f, 0, .6f, 0, .8f);
        for (int i = 0; i < 9; ++i)
            lathe(p.of(K::Stone), k.at(-2.1f + .52f * (float)i, .5f, .42f),
                { { .04f, 0 }, { .06f, .02f }, { .19f, .52f }, { .21f, .55f }, { .17f, .53f }, { 0, .1f } }, kClayPot * (i & 1 ? 1.0f : 1.3f), 11);
        look(w, k, 1.6f, 1.25f, "Moulds: a loaf grew in each for a week");
        bench(w, w.wallAt(white, 3, 15.4f), -1.0f, 1.0f, kFoam, false);
    }
    {
        rug(27.1f, 16.8f, kLevel[1], 2.6f, 3.0f, kOxblood, kNavy * 2.0f);
        for (float z : { 9.0f, 21.8f }) sofa(w, w.wallAt(film, 1, z), 1.9f, z < 10 ? kSage : kOxblood);
        shelving(w, w.wallAt(film, 3, 6.0f), -2.6f, 2.6f, 2.2f, .4f, 5, Stock::Cans, Stock::Cans, kIron * 2.0f, K::Ironwork);
        for (int i = 0; i < 6; ++i) {
            const float z = 7.4f + 1.3f * (float)i;
            beam(w.h.form(27, z).of(K::Metal), w.h.at(b0 + .01f, 12.0f, z + 2.4f), w.h.at(b1 - .01f, 12.0f, z + 2.4f), .05f, iron);
        }
        for (float s : { 24.0f, 30.0f })
            curtain(w.h.form(s, 25).of(K::Velvet), w.wallAt(film, 2, s), -.25f, .25f, .05f, 3.5f, .12f, .05f, .16f, kOxblood * 1.3f);
        globe(w, 27.0f, 12.3f, 9.6f, .16f, 30, .8f);
    }
    {
        rug(22.3f, 8.8f, kLevel[1], .8f, 1.3f, kNavy * 2.0f, kMustard);
        squareTable(w, w.free(16.4f, 4.4f, kToRight, kFoot), 1.8f, .9f, kOldWood * 1.6f, 0);
        aBoard(w, w.free(15.6f, 2.0f, kToFront, kFoot), "SOUP AT 1", "AND ROPE", kYellow);
        for (int i = 0; i < 4; ++i)
            crates(w, w.free(1.4f, 20.6f + .8f * (float)i, kToRight, kFoot), 1 + i * 2 % 3, kOldWood * 1.7f, 91u + (uint32_t)i);
        for (int i = 0; i < 3; ++i) {
            const Face k = w.wallAt(hall, 1, 9.6f + 3.0f * (float)i);
            NyPart& p = w.thing(k);
            for (int r = 0; r < 4; ++r)
                crate(p.of(K::Metal), k, -.8f, .8f, .9f + .42f * (float)r, 1.25f + .42f * (float)r, .02f, .16f,
                    (r + i) % 3 ? kIron * 2.2f : kRust * 1.5f, 0);
            for (int j = 0; j < 3; ++j) {
                rod(p.of(K::Bronze), k.at(-.5f + .5f * (float)j, 1.3f, .16f), k.at(-.5f + .5f * (float)j, 1.3f, .2f), .13f, .13f, kBrass, 10);
                beam(p.of(K::Enamel), k.at(-.5f + .5f * (float)j, 2.0f, .17f), k.at(-.45f + .5f * (float)j, 2.25f, .34f), .02f, kRed);
            }
        }
    }
    // ---- the roof: a slab with the stair's opening, a wall round it, the letters, the stack
    {
        Mesh& m = q.of(K::Stone);
        const float x0 = .2f, x1 = W - .2f;
        const Box3& h = way;
        auto lay = [&](float u0, float u1, float p0, float p1) {
            flat(w.h, m, u0, u1, p0, p1, roofY, true, kRoof * 1.5f);
            w.s.solid(u0, u1, topY + .02f, roofY, p0, p1, Surface::Stone);
        };
        lay(h.u1, x1, .3f, D);
        lay(x0, h.u1, .3f, h.v0);
        lay(x0, h.u1, h.v1, D);
        lay(x0, h.u0, h.v0, h.v1);
        auto wall = [&](float u0, float u1, float p0, float p1) {
            w.s.box(q.of(K::Brick), u0, u1, roofY, roofY + 1.0f, p0, p1, brick);
            w.s.box(q.of(K::Stone), u0 - .05f, u1 + .05f, roofY + 1.0f, roofY + 1.12f, p0 - .05f, p1 + .05f, stone);
            w.s.solid(u0, u1, roofY, roofY + 1.12f, p0, p1, Surface::Stone);
        };
        wall(x0, x1, .3f, .7f);
        wall(x0, x1, D - .4f, D);
        wall(x0, x0 + .4f, .7f, D - .4f);
        wall(x1 - .4f, x1, .7f, D - .4f);
        railing(w.h, w.h.at(h.u1 + .05f, roofY, h.v0), w.h.at(h.u1 + .05f, roofY, h.v1), 1.05f, Rail::Iron);
        railing(w.h, w.h.at(h.u0, roofY, h.v0 - .05f), w.h.at(h.u1 + .05f, roofY, h.v0 - .05f), 1.05f, Rail::Iron);
    }
    {
        const Face s = w.free(15.5f, 1.5f, kToFront, roofY);
        NyPart& p = w.h.shell(15.5f, 2);
        const char* t = "SUGAR";
        for (int i = 0; i < 6; ++i) {
            const float x = -10.0f + 4.0f * (float)i;
            beam(p.of(K::Metal), s.at(x, 0, -.3f), s.at(x, 7.3f, -.3f), .09f, iron);
            beam(p.of(K::Metal), s.at(x, 0, -2.0f), s.at(x, 6.2f, -.3f), .06f, iron);
        }
        for (float y : { 3.35f, 5.2f, 7.2f }) beam(p.of(K::Metal), s.at(-10.4f, y, -.3f), s.at(10.4f, y, -.3f), .07f, iron);
        for (int i = 0; i < 5; ++i) {
            const std::string c(1, t[i]);
            named(p.of(K::Enamel), s, -8.0f + 4.0f * (float)i, 3.5f, 3.5f, 3.4f, c, -.02f, kRed);
            written(p.glow, s, -8.0f + 4.0f * (float)i, 3.62f, 3.26f, 3.2f, c, .14f, Vec3(1.0f, .30f, .16f));
        }
        for (int i = 0; i < 6; ++i) w.s.solid(5.4f + 4.0f * (float)i, 5.6f + 4.0f * (float)i, roofY, roofY + 7.0f, 1.7f, 3.6f, Surface::Metal);
        w.s.out.lamps.push_back({ s.at(0, 5.0f, 2.5f), Vec3(1.0f, .32f, .18f), 260, 26, 90, 40 });
    }
    {
        const Vec3 o = w.h.at(26.4f, roofY, 20.6f);
        lathe(q.of(K::Brick), o,
            { { 1.7f, 0 }, { 1.7f, 1.2f }, { 1.35f, 1.4f }, { .95f, 14.0f }, { 1.2f, 14.4f }, { 1.25f, 15.2f }, { .9f, 15.3f }, { .8f, 14.6f } },
            brick * 1.15f, 14);
        for (float y : { 5.0f, 9.0f })
            lathe(q.of(K::Metal), o,
                { { 1.36f - .032f * y, y }, { 1.42f - .032f * y, y + .02f }, { 1.42f - .032f * y, y + .2f }, { 1.34f - .032f * y, y + .22f } }, iron,
                14);
        w.s.solid(25.0f, 27.8f, roofY, roofY + 14.0f, 19.2f, 22.0f, Surface::Stone);
        waterTank(w, 20.6f, roofY, 21.6f, 1.7f, 3.6f);
        static const char* const g[4] = { "says you can see tomorrow from here", "will not look down until asked to",
            "eats a sandwich on the edge of Kings", "waves at a ferry, it waves back" };
        for (int i = 0; i < 4; ++i)
            w.person(w.free(6.0f + 4.0f * (float)i, i & 1 ? 25.4f : 8.4f, i & 1 ? kToBack : kToFront, roofY), 0, 0, i == 2 ? Act::Dance : Act::Look,
                g[i], true);
        for (int i = 0; i < 3; ++i) lounger(w, w.free(8.4f + 1.5f * (float)i, 12.4f, kToFront, roofY), kCloths[i + 1]);
        parasol(w, 13.8f, roofY, 12.6f, 1.2f, kRed, kFoam);
        look(w, w.free(9.6f, 25.6f, kToBack, roofY), 0, 0, "All of Kings, and the towers past it");
        sit(w, w.free(6.8f, 12.44f, kToFront, roofY), 0, 0, "The top of the sugar works");
        {
            const Face b = w.free(6.8f, 12.2f, kToFront, roofY);
            bench(w, b, -.6f, .6f, kOak, false);
        }
        stringLights(w, { 5.0f, roofY + 3.0f, 9.4f }, { 18.4f, roofY + 3.0f, 17.6f }, .7f, 18);
        for (const auto& c : { std::pair<float, float>{ 5.0f, 9.4f }, { 18.4f, 17.6f } }) {
            const Vec3 o2 = w.h.at(c.first, roofY, c.second);
            rod(w.h.forms.at(o2).of(K::Metal), o2, o2 + kUp * 3.05f, .035f, .03f, iron, 6);
        }
        w.s.out.lamps.push_back({ w.h.at(11.6f, roofY + 2.3f, 13.4f), kWarm, 90, 12, 76, 30 });
    }
    // Skylights over the hall, vents that turn, a loft for the pigeons that pay rent, tubs of somebody's tomatoes.
    for (int i = 0; i < 2; ++i) {
        const float u = 9.0f + 7.0f * (float)i, v0 = 19.0f, v1 = 23.6f;
        NyPart& p = w.h.shell(u, 21);
        for (float s : { -1.4f, 1.3f }) w.s.box(p.of(K::Wood), u + s, u + s + .1f, roofY, roofY + .6f, v0, v1, kFoam * .7f);
        for (float z : { v0, v1 - .1f }) w.s.box(p.of(K::Wood), u - 1.3f, u + 1.3f, roofY, roofY + .6f, z, z + .1f, kFoam * .7f);
        for (float s : { -1.0f, 1.0f }) {
            const Vec3 a = w.h.at(u + 1.4f * s, roofY + .6f, v0), b = w.h.at(u + 1.4f * s, roofY + .6f, v1), c = w.h.at(u, roofY + 1.3f, v1),
                       d = w.h.at(u, roofY + 1.3f, v0);
            facing(p.of(K::Metal), plan.r * s + kUp, a, b, c, d, kSlate * 1.8f);
            for (int k = 0; k < 7; ++k) beam(p.of(K::Wood), lerp(a, b, (float)k / 6.0f), lerp(d, c, (float)k / 6.0f), .03f, kFoam * .7f);
        }
        for (float z : { v0, v1 })
            tri(p.of(K::Wood), plan.in * (z < 20 ? -1.0f : 1.0f), w.h.at(u - 1.4f, roofY + .6f, z), w.h.at(u + 1.4f, roofY + .6f, z),
                w.h.at(u, roofY + 1.3f, z), kFoam * .65f);
        w.s.solid(u - 1.4f, u + 1.4f, roofY, roofY + 1.3f, v0, v1, Surface::Metal);
    }
    for (int i = 0; i < 4; ++i) {
        const float u = 21.6f + 1.5f * (float)i, z = 14.2f + .8f * (float)(i % 2);
        const Vec3 o = w.h.at(u, roofY, z);
        lathe(w.h.form(u, z).of(K::Metal), o,
            { { .30f, 0 }, { .24f, .2f }, { .20f, 1.1f }, { .36f, 1.2f }, { .40f, 1.45f }, { .20f, 1.7f }, { 0, 1.75f } },
            kSteel * (.6f + .1f * (float)i), 12);
        w.s.solid(u - .25f, u + .25f, roofY, roofY + 1.7f, z - .25f, z + .25f, Surface::Metal);
    }
    pigeonLoft(w, w.free(26.0f, 11.6f, kToFront, roofY), 2.6f);
    w.person(w.free(25.2f, 10.6f, kToBack, roofY), 0, 0, Act::Work, "knows all sixty by name and by temper", true);
    for (int i = 0; i < 6; ++i) plantIn(w, w.free(5.2f + 2.0f * (float)i, 6.6f, kToFront, roofY), 1.0f + .25f * (float)(i % 3), kCloths[i % 6]);
    walk(w, 4.6f, 25.0f, 17.7f, 18.7f, roofY + .06f);
    w.label("The Cooperage sugar works", 12.8f, 12);
}
}}    // namespace pm::kingsin
