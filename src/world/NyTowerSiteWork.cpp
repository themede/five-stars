// NyTowerSiteWork.cpp - One Larch Place: ladders, blocks, sacks, sheds; and the six storeys at
// the top that are columns and slabs yet, each with its own trade at it.
#include "NyTowerSite.h"
#include <algorithm>
#include <cstdio>

namespace pm { namespace nytower { namespace wing {
using namespace nymesh;
using namespace towercore;

TowerSpot& hand(Storey& k, const Face& f, float x, float d, FolkAct a, const char* what, bool back) {
    TowerSpot& s = k.spot(f, x, d, a, TowerUse::Work, what, back);
    s.from = 7; s.to = 15.5f;
    return s;
}
Deck deck(Storey& k, const RoomLook& l, const char* name) {
    Deck o;
    const float u[4] = { k.U0, k.cu - kHalfU, k.cu + kHalfU, k.U1 }, v[4] = { k.V0, k.core0, k.core1, k.V1 };
    // Only the walls of the house itself are drawn: bits of the walls each box keeps.
    static const int keep[8] = { 1 | 8, 1 | 4, 1 | 2, 8 | 2, 2 | 8, 4 | 8, 4 | 1, 4 | 2 };
    static const int col[8] = { 0, 1, 2, 0, 2, 0, 1, 2 }, line[8] = { 0, 0, 0, 1, 1, 2, 2, 2 };
    const bool open = k.t.bodies[(size_t)k.plan.body].open;
    for (int i = 0; i < 8; ++i) {
        o.room[i] = k.room(u[col[i]], u[col[i] + 1], v[line[i]], v[line[i] + 1], l, name);
        for (int w = 0; w < 4; ++w) {
            const bool core = (i == 1 && w == 2) || (i == 6 && w == 0) || (i == 3 && w == 1) || (i == 4 && w == 3);
            if (!(keep[i] >> w & 1) || (open && !core)) k.bare(o.room[i], w);
        }
    }
    return o;
}

// -------------------------------------------------------------------- gear ---
void cable(Mesh& m, const Vec3& a, const Vec3& b, float sag, float r, const Vec3& col) {
    Vec3 last = a;
    for (int i = 1; i <= 8; ++i) { const float t = (float)i / 8.0f; const Vec3 p = lerp(a, b, t) - kUp * (4 * sag * t * (1 - t)); beam(m, last, p, r, col); last = p; }
}
void ladder(Storey& k, const Face& f, float high) {
    Mesh& m = k.part(f).of(K::Wood);
    const Vec3 col = k.g.chance(.5f) ? kPly * 1.3f : kSafety;
    const float foot = .26f * high;
    for (float x : { -.24f, .24f }) { beam(m, f.at(x * 1.15f, 0, foot), f.at(x * .8f, high, .04f), .022f, col); beam(m, f.at(x * 1.15f, 0, -foot), f.at(x * .8f, high, -.04f), .018f, col); }
    const int n = std::max(3, (int)(high / .30f));
    for (int i = 1; i <= n; ++i) { const float t = (float)i / (float)(n + 1), d = foot * (1 - t) + .04f * t; crate(m, f, -.24f, .24f, high * t - .012f, high * t + .012f, d - .05f, d + .05f, col * .9f, 0); }
    crate(m, f, -.22f, .22f, high - .01f, high + .02f, -.09f, .09f, kSteel, 0);
    k.solid(f, -.28f, .28f, 0, high, -foot, foot);
}
void trestle(Storey& k, const Face& f, float wide) {
    Mesh& m = k.part(f).of(K::Wood);
    const float a = .5f * wide;
    for (float x : { -a + .3f, a - .3f }) for (float s : { -1.0f, 1.0f }) { beam(m, f.at(x - .12f, 0, s * .30f), f.at(x, .62f, s * .06f), .02f, kPly); beam(m, f.at(x + .12f, 0, s * .30f), f.at(x, .62f, s * .06f), .02f, kPly); }
    crate(m, f, -a, a, .62f, .67f, -.24f, .24f, kPly * 1.2f, 0);
    k.solid(f, -a, a, 0, .67f, -.26f, .26f);
}
void bucket(Storey& k, const Vec3& at_, const Vec3& col, const Vec3& in) {
    Mesh& m = k.w.h.things.at(at_).of(K::Metal);
    lathe(m, at_, { { .11f, 0 }, { .15f, .29f }, { .135f, .29f }, { .13f, .22f } }, col, 10);
    lathe(m, at_ + kUp * .215f, { { .13f, 0 }, { 0, .012f } }, in, 10);
    cable(m, at_ + Vec3(-.145f, .28f, 0), at_ + Vec3(.145f, .28f, 0), .10f, .005f, kSteel);
}
void boards(Storey& k, const Face& f, float wide, float deep, int count, const Vec3& col) {
    Mesh& m = k.part(f).of(K::Plaster);
    for (float x : { -.38f * wide, 0.0f, .38f * wide }) crate(k.part(f).of(K::Softwood), f, x - .05f, x + .05f, 0, .09f, -.5f * deep, .5f * deep, kPly, kNoFoot);
    float y = .09f;
    for (int i = 0; i < count; ++i) { const float s = k.g.in(-.02f, .02f), h = .035f; crate(m, f, -.5f * wide + s, .5f * wide + s, y, y + h - .004f, -.5f * deep - s, .5f * deep - s, col * k.g.in(.90f, 1.06f), kNoFoot); y += h; }
    k.solid(f, -.5f * wide, .5f * wide, 0, y, -.5f * deep, .5f * deep);
}
void leaning(Storey& k, const Face& f, float x, float wide, float high, int count, const Vec3& col, bool doors) {
    NyPart& q = k.part(shifted(f, x));
    Mesh& m = q.of(doors ? K::Wood : K::Plaster);
    for (int i = 0; i < count; ++i) {
        const float d = .06f + .055f * (float)i, s = k.g.in(-.04f, .04f);
        const Vec3 a = f.at(x + s, .5f * high, d + .10f);
        block(m, a, f.r * (.5f * wide), kUp * (.5f * high) - f.n * .10f, f.n * .019f + kUp * .004f, col * k.g.in(.88f, 1.08f));
        if (doors && i + 1 == count) for (float y : { -.24f, .24f }) block(m, a + kUp * (y * high) - f.n * (y * .20f - .022f), f.r * (.33f * wide), kUp * (.17f * high) - f.n * .034f, f.n * .006f, col * .82f);
    }
    k.solid(f, x - .5f * wide, x + .5f * wide, 0, high, 0, .24f + .055f * (float)count);
}
void drumOf(Storey& k, const Face& f, float r, const Vec3& col) {          // a wooden reel lying ready to roll along x
    NyPart& q = k.part(f);
    const float half = .55f * r;
    for (float s : { -1.0f, 1.0f }) annulus(q.of(K::Softwood), f.at(0, r, s * half), f.n, .08f, r, .03f, kPly, 18);
    annulus(q.of(K::Metal), f.at(0, r, 0), f.n, .3f * r, .72f * r, half - .03f, col, 16);
    cable(q.of(K::Metal), f.at(.7f * r, r, 0), f.at(1.5f * r, .02f, .1f), .1f, .014f, col);
    for (float x : { -.8f * r, .8f * r }) crate(q.of(K::Softwood), f, x - .06f, x + .06f, 0, .10f, -half, half, kPly * .8f, kNoFoot);
    k.solid(f, -r, r, 0, 2 * r, -half - .03f, half + .03f);
}
void sacks(Storey& k, const Face& f, float wide, int layers, const Vec3& col) {
    Mesh& m = k.part(f).of(K::Plaster);
    crate(k.part(f).of(K::Softwood), f, -.5f * wide, .5f * wide, 0, .12f, -.42f, .42f, kPly, kNoFoot);
    const int n = std::max(1, (int)(wide / .5f));
    for (int j = 0; j < layers; ++j) for (int i = 0; i < n; ++i) for (float d : { -.21f, .21f })
        blob(m, f.at(lerpf(-.5f * wide, .5f * wide, ((float)i + .5f) / (float)n) + k.g.in(-.02f, .02f), .19f + .125f * (float)j, d), f.r * (.52f * wide / (float)n), kUp * .078f, f.n * .22f, col * k.g.in(.9f, 1.08f), 5, 8);
    k.solid(f, -.5f * wide, .5f * wide, 0, .13f + .125f * (float)layers, -.44f, .44f);
}
void blockPallet(Storey& k, const Face& f, int layers) {
    Mesh& m = k.part(f).of(K::Pavement);
    crate(k.part(f).of(K::Softwood), f, -.55f, .55f, 0, .12f, -.45f, .45f, kPly, kNoFoot);
    for (int j = 0; j < layers; ++j) for (int i = 0; i < 5; ++i) for (int d = 0; d < 2; ++d) {
        if (j + 1 == layers && i + 2 * d > 3) continue;                    // some are gone from the top
        crate(m, f, -.54f + .218f * (float)i, -.332f + .218f * (float)i, .12f + .20f * (float)j, .315f + .20f * (float)j, -.44f + .445f * (float)d, -.005f + .445f * (float)d, kBlock * k.g.in(.88f, 1.10f), kNoFoot);
    }
    k.solid(f, -.55f, .55f, 0, .12f + .2f * (float)layers, -.45f, .45f, Surface::Stone);
}
void blockWall(Storey& k, const Face& f, float wide, float high, bool stepped) {   // seen from both sides, unfinished at the top
    NyPart& q = k.part(f);
    const int rows = std::max(1, (int)(high / .20f)), per = std::max(1, (int)(wide / .40f));
    const float step = wide / (float)per;
    for (int j = 0; j < rows; ++j) {
        const float cut = stepped ? step * (float)std::max(0, j - rows / 2) * .7f : 0;      // racked back where the next man begins
        for (int i = 0; i <= per; ++i) {
            const float a = std::max(-.5f * wide, -.5f * wide + step * ((float)i - (j & 1 ? .5f : 0.0f))), b = std::min(.5f * wide - cut, -.5f * wide + step * ((float)i + (j & 1 ? .5f : 1.0f)));
            if (b - a < .06f) continue;
            crate(q.of(K::Pavement), f, a + .005f, b - .005f, .20f * (float)j, .19f + .20f * (float)j, -.10f, .10f, kBlock * k.g.in(.90f, 1.10f), j ? 0 : kNoFoot);
            if (j + 1 < rows) crate(q.of(K::Plaster), f, a, b, .19f + .20f * (float)j, .20f + .20f * (float)j, -.09f, .09f, Vec3(.5f, .49f, .46f), kNoFoot | kNoTop);
        }
    }
    k.solid(f, -.5f * wide, .5f * wide, 0, .20f * (float)rows, -.10f, .10f, Surface::Stone);
}
void mixer(Storey& k, const Face& f, const Vec3& col) {
    NyPart& q = k.part(f);
    Mesh& m = q.of(K::Metal);
    for (float s : { -1.0f, 1.0f }) { beam(m, f.at(-.45f, .12f, s * .34f), f.at(0, .95f, s * .42f), .03f, col); beam(m, f.at(.45f, .05f, s * .34f), f.at(0, .95f, s * .42f), .03f, col); annulus(m, f.at(-.45f, .20f, s * .40f), f.n, .05f, .20f, .05f, kBlack, 12); }
    const Vec3 ax = normalize(f.r * .55f + kUp * .83f), c = f.at(-.05f, 1.0f, 0);
    rod(m, c - ax * .36f, c - ax * .05f, .20f, .42f, col, 14); rod(m, c - ax * .05f, c + ax * .18f, .42f, .42f, col * .95f, 14); rod(m, c + ax * .18f, c + ax * .52f, .42f, .22f, col, 14);
    annulus(m, c - ax * .02f, ax, .42f, .46f, .03f, kBlack, 16);
    rod(q.of(K::Moulded), c + ax * .50f, c + ax * .525f, .205f, .205f, kBlack, 12);
    crate(m, f, -.62f, -.28f, .40f, .80f, -.22f, .22f, col * .7f, 0);
    annulus(m, f.at(.15f, 1.0f, .52f), f.n, .22f, .26f, .015f, kSteel, 14);
    k.solid(f, -.62f, .50f, 0, 1.5f, -.45f, .50f, Surface::Metal);
}
void barrow(Storey& k, const Face& f) {
    NyPart& q = k.part(f);
    Mesh& m = q.of(K::Metal);
    annulus(m, f.at(0, .19f, .62f), f.r, .05f, .19f, .04f, kBlack, 12);
    for (float s : { -1.0f, 1.0f }) { beam(m, f.at(s * .08f, .19f, .66f), f.at(s * .28f, .52f, -.75f), .018f, kSiteYellow); beam(m, f.at(s * .24f, .42f, -.20f), f.at(s * .24f, 0, -.28f), .018f, kSiteYellow); }
    const Vec3 a[4] = { f.at(-.20f, .34f, -.20f), f.at(.20f, .34f, -.20f), f.at(.16f, .34f, .28f), f.at(-.16f, .34f, .28f) }, b[4] = { f.at(-.32f, .62f, -.38f), f.at(.32f, .62f, -.38f), f.at(.28f, .62f, .58f), f.at(-.28f, .62f, .58f) };
    const Vec3 to[4] = { f.n * -1.0f, f.r, f.n, f.r * -1.0f };
    for (int i = 0; i < 4; ++i) { const int j = (i + 1) & 3; for (float s : { 1.0f, -1.0f }) facing(m, to[i] * s, a[i], a[j], b[j], b[i], kSafety * (s > 0 ? 1.0f : .7f)); }
    facing(m, kUp * -1.0f, a[0], a[1], a[2], a[3], kSafety * .7f);
    facing(q.of(K::Plaster), kUp, lerp(a[0], b[0], .75f), lerp(a[1], b[1], .75f), lerp(a[2], b[2], .75f), lerp(a[3], b[3], .75f), kBlock * 1.2f);
    k.solid(f, -.30f, .30f, 0, .62f, -.75f, .78f, Surface::ThinMetal);
}
void heap(Storey& k, const Vec3& at_, float r, float high, const Vec3& col) {
    Mesh& m = k.w.h.things.at(at_).of(K::Pavement);
    constexpr int kAround = 14, kUpward = 4;
    Vec3 ring_[kUpward + 1][kAround];
    for (int j = 0; j <= kUpward; ++j) for (int i = 0; i < kAround; ++i) {
        const float t = (float)j / (float)kUpward, a = TWO_PI * (float)i / (float)kAround, q = r * (1 - t) * (j ? k.g.in(.9f, 1.1f) : 1.0f);
        ring_[j][i] = at_ + Vec3(std::cos(a) * q, high * t * (2 - t) * .9f + .002f, std::sin(a) * q);
    }
    for (int j = 0; j < kUpward; ++j) for (int i = 0; i < kAround; ++i) { const int n = (i + 1) % kAround; sheet(m, (ring_[j][i] - at_) + kUp * r, ring_[j][i], ring_[j][n], ring_[j + 1][n], ring_[j + 1][i], col * (.92f + .03f * (float)((i * 5 + j) % 5))); }
    const Face f{ at_, k.t.plan.r, k.t.plan.in * -1.0f, 0 };
    k.solid(f, -.6f * r, .6f * r, 0, .7f * high, -.6f * r, .6f * r, Surface::Stone);
}
void scaffold(Storey& k, const Face& f, float wide, float high) {
    NyPart& q = k.part(f);
    Mesh& m = q.of(K::Metal);
    const float a = .5f * wide, d = .42f;
    for (float x : { -a, a }) for (float z : { -d, d }) { rod(m, f.at(x, .12f, z), f.at(x, high + .75f, z), .022f, .022f, kSteel, 6); annulus(m, f.at(x, .07f, z), f.r, .02f, .07f, .02f, kBlack, 9); }
    for (float x : { -a, a }) for (float y = .35f; y < high + .7f; y += .34f) beam(m, f.at(x, y, -d), f.at(x, y, d), .014f, kSteel);
    for (float z : { -d, d }) { beam(m, f.at(-a, .3f, z), f.at(a, high - .1f, z), .014f, kSteel); beam(m, f.at(-a, high + .72f, z), f.at(a, high + .72f, z), .016f, kSiteYellow); }
    crate(q.of(K::Softwood), f, -a, a, high, high + .05f, -d, d, kPly * 1.1f, 0);
    k.solid(f, -a - .03f, a + .03f, 0, high + .75f, -d - .03f, d + .03f, Surface::Metal);
}
void prop(Storey& k, float u, float v, float high) {
    const Vec3 o = k.w.h.at(u, k.y, v);
    Mesh& m = k.w.h.things.at(o).of(K::Metal);
    rod(m, o + kUp * .02f, o + kUp * (.55f * high), .034f, .034f, kRust * 1.6f, 7); rod(m, o + kUp * (.55f * high), o + kUp * high, .026f, .026f, kSteel, 7);
    rod(m, o + kUp * (.53f * high), o + kUp * (.57f * high), .055f, .055f, kSiteYellow, 7);
    for (float y : { 0.0f, high - .02f }) block(m, o + kUp * (y + .01f), k.t.plan.r * .08f, kUp * .01f, k.t.plan.in * .08f, kRust * 1.6f);
    k.w.s.solid(u - .05f, u + .05f, k.y, k.y + high, v - .05f, v + .05f, Surface::Metal);
}
void bulbs(Storey& k, const Vec3& a, const Vec3& b, int lamps) {
    const float len = length(b - a);
    const int n = std::max(1, (int)(len / 2.6f));
    NyPart& q = k.w.h.form(k.t.inPlan((a + b) * .5f).x, k.t.inPlan((a + b) * .5f).z);
    Mesh& m = q.of(K::Metal);
    Vec3 last = a;
    for (int i = 0; i < n; ++i) {
        const float t = ((float)i + .5f) / (float)n;
        const Vec3 p = lerp(a, b, t) - kUp * .10f, e = lerp(a, b, (float)(i + 1) / (float)n);
        beam(m, last, p, .007f, kBlack); beam(m, p, e, .007f, kBlack);
        last = e;
        rod(m, p - kUp * .09f, p, .022f, .022f, kBlack, 6);
        ball(q.glow, p - kUp * .14f, Vec3(.038f, .05f, .038f), kWarm, 4, 7);
        for (int s = 0; s < 4; ++s) { const Vec3 r(std::cos(1.571f * (float)s) * .062f, 0, std::sin(1.571f * (float)s) * .062f); beam(m, p - kUp * .06f + r * .5f, p - kUp * .15f + r, .004f, kSiteYellow); beam(m, p - kUp * .15f + r, p - kUp * .23f, .004f, kSiteYellow); }
    }
    for (int i = 0; i < lamps; ++i) k.w.h.lamp(lerp(a, b, ((float)i + .5f) / (float)lamps) - kUp * .28f, 95, 10, kWarm);
}
void toolbox(Storey& k, const Face& f, const Vec3& col) {
    Mesh& m = k.part(f).of(K::Metal);
    crate(m, f, -.55f, .55f, .05f, .58f, -.30f, .30f, col, 0); crate(m, f, -.57f, .57f, .58f, .64f, -.32f, .32f, col * 1.15f, 0);
    for (float x : { -.4f, .4f }) crate(m, f, x - .05f, x + .05f, .50f, .62f, .30f, .33f, kSteel, 0);
    beam(m, f.at(.05f, .67f, -.1f), f.at(.42f, .67f, .12f), .018f, kPly); crate(m, f, .38f, .46f, .645f, .69f, .04f, .20f, kIron * 2, 0);        // a hammer left on it
    k.solid(f, -.55f, .55f, 0, .64f, -.32f, .32f, Surface::ThinMetal);
}
void planTable(Storey& k, const Face& f, uint32_t seed) {                   // drawings under a brick, more in rolls beside it
    NyPart& q = k.part(f);
    Mesh &w = q.of(K::Wood), &p = q.of(K::Plaster);
    for (float x : { -.75f, .75f }) for (float s : { -1.0f, 1.0f }) beam(w, f.at(x, 0, s * .36f), f.at(x, .86f, s * .10f), .028f, kPly);
    crate(w, f, -1.05f, 1.05f, .86f, .90f, -.48f, .48f, kPly * 1.2f, 0);
    Dice g(seed);
    crate(p, f, -.80f, .30f, .90f, .904f, -.38f, .38f, Vec3(.10f, .20f, .44f), 0);
    const Face t{ f.at(-.25f, .906f, 0), f.r, kUp, 0 };                        // white lines on blue: a plan of the very storey
    auto line = [&](float x0, float z0, float x1, float z1) { beam(p, t.o + f.r * x0 + f.n * z0, t.o + f.r * x1 + f.n * z1, .0025f, kPaper); };
    line(-.46f, -.30f, .46f, -.30f); line(.46f, -.30f, .46f, .30f); line(.46f, .30f, -.46f, .30f); line(-.46f, .30f, -.46f, -.30f);
    line(-.14f, -.07f, .14f, -.07f); line(.14f, -.07f, .14f, .07f); line(.14f, .07f, -.14f, .07f); line(-.14f, .07f, -.14f, -.07f);
    for (int i = 0; i < 7; ++i) { const float x = -.40f + .13f * (float)i; line(x, -.30f, x, -.12f); if (g.chance(.7f)) line(x, .12f, x, .30f); }
    crate(q.of(K::Brick), f, -.72f, -.52f, .905f, .97f, .20f, .30f, Vec3(.42f, .16f, .10f), 0);
    for (int i = 0; i < 4; ++i) rod(p, f.at(.40f + .02f * (float)i, .935f, -.34f + .09f * (float)i), f.at(1.0f, .935f, -.30f + .10f * (float)i), .032f, .032f, i & 1 ? kPaper : Vec3(.16f, .28f, .5f), 8);
    k.solid(f, -1.05f, 1.05f, 0, .92f, -.46f, .46f);
}
void hut(Storey& k, const Face& f, float wide, float deep, const Vec3& col, const char* name) {
    NyPart& q = k.part(f);
    Mesh& m = q.of(K::Metal);
    const float a = .5f * wide, high = 2.42f, t = .06f;
    // Back, ends, roof; in front a wall as far as the door, which is always open: 1.3 m at the right.
    crate(m, f, -a, a, 0, high, -deep, -deep + t, col, kNoFoot); k.solid(f, -a, a, 0, high, -deep, -deep + t, Surface::ThinMetal);
    for (float x : { -a, a - t }) { crate(m, f, x, x + t, 0, high, -deep + t, 0, col, kNoFoot); k.solid(f, x, x + t, 0, high, -deep, 0, Surface::ThinMetal); }
    const float door = a - 1.35f;
    crate(m, f, -a + t, door, 0, .95f, -t, 0, col, kNoFoot); crate(m, f, -a + t, door, 1.9f, high, -t, 0, col, 0); crate(m, f, door, a - t, 2.1f, high, -t, 0, col, 0);
    for (float x = -a + t; x <= door + .01f; x += (door + a - t) / 3.0f) crate(m, f, x - .02f, x + .02f, .95f, 1.9f, -t, 0, kWhitewash, 0);
    k.solid(f, -a, door, 0, high, -t, 0, Surface::ThinMetal);
    crate(m, f, -a - .08f, a + .08f, high, high + .07f, -deep - .08f, .10f, col * .7f, 0);
    for (float x = -a + .25f; x < a; x += .25f) crate(m, f, x - .012f, x + .012f, .02f, high, -deep - .015f, -deep, col * .85f, kNoFoot);
    written(q.of(K::Paper), f, .5f * (door - a), 2.06f, .17f, wide - 1.8f, name, .012f, kPaper);
    ball(q.glow, f.at(0, high - .06f, -.5f * deep), Vec3(.09f, .035f, .09f), kWarm, 3, 8);
    k.w.h.lamp(f.at(0, high - .22f, -.5f * deep), 60, 5);
}
void lavatory(Storey& k, const Face& f, const Vec3& col) {
    NyPart& q = k.part(f);
    Mesh& m = q.of(K::Plaster);
    crate(m, f, -.55f, .55f, .06f, 2.15f, -1.1f, 0, col, 0); crate(m, f, -.60f, .60f, 2.15f, 2.28f, -1.15f, .05f, kPaper, 0); crate(m, f, -.52f, .52f, 0, .06f, -1.05f, -.05f, kBlack, kNoFoot);
    crate(m, f, -.42f, .42f, .10f, 2.02f, 0, .025f, col * 1.2f, 0);
    for (int i = 0; i < 4; ++i) crate(m, f, -.25f, .25f, 1.72f + .05f * (float)i, 1.745f + .05f * (float)i, .025f, .035f, kBlack, 0);
    crate(q.of(K::Enamel), f, .28f, .36f, .98f, 1.10f, .025f, .05f, k.g.chance(.4f) ? kRed : kMint * .8f, 0);
    rod(q.of(K::Metal), f.at(-.42f, 2.28f, -.95f), f.at(-.42f, 2.62f, -.95f), .05f, .05f, kPaper, 8);
    k.solid(f, -.55f, .55f, 0, 2.3f, -1.1f, .03f, Surface::ThinMetal);
}
void generator(Storey& k, const Face& f, const char* ask) {
    NyPart& q = k.part(f);
    Mesh& m = q.of(K::Metal);
    crate(m, f, -1.1f, 1.1f, .22f, 1.35f, -.48f, .48f, kSiteYellow, 0); crate(m, f, -1.15f, 1.15f, 1.35f, 1.42f, -.52f, .52f, kSiteYellow * .8f, 0);
    for (float x : { -.8f, .8f }) crate(m, f, x - .10f, x + .10f, 0, .22f, -.5f, .5f, kBlack, kNoFoot);
    for (int i = 0; i < 9; ++i) crate(m, f, -.98f, -.20f, .42f + .085f * (float)i, .46f + .085f * (float)i, .48f, .50f, kBlack, 0);
    crate(m, f, .10f, .95f, .55f, 1.20f, .48f, .52f, kIron * 3, 0);
    gauge(q, shifted(f, 0, .52f), .32f, 1.02f, 0, .08f); gauge(q, shifted(f, 0, .52f), .55f, 1.02f, 0, .08f);
    for (int i = 0; i < 3; ++i) rod(i ? m : q.glow, f.at(.30f + .16f * (float)i, .74f, .52f), f.at(.30f + .16f * (float)i, .74f, .55f), .035f, .035f, i == 0 ? kNeonGreen * .6f : i == 1 ? kRed : kBlack, 9);
    rod(m, f.at(-.7f, 1.42f, -.2f), f.at(-.7f, 2.0f, -.2f), .05f, .05f, kRust, 8);
    cable(m, f.at(.95f, .5f, .52f), f.at(1.9f, .02f, .7f), .15f, .02f, kBlack);
    k.solid(f, -1.15f, 1.15f, 0, 1.42f, -.52f, .52f, Surface::Metal);
    k.act(f, .5f, 1.05f, TowerAct::Breaker, ask, 20 + k.n, .9f);
}

// ------------------------------------------------------------ and all over it ---
Box3 square(float u0, float u1, float v0, float v1) { Box3 b{}; b.u0 = u0; b.u1 = u1; b.v0 = v0; b.v1 = v1; return b; }
void sawhorses(Storey& k, const Face& f) {                                   // planks across two of them, one half cut, dust below
    Mesh& m = k.part(f).of(K::Wood);
    for (float x : { -.7f, .7f }) { crate(m, f, x - .05f, x + .05f, .66f, .75f, -.42f, .42f, kPly * .9f, 0); for (float d : { -.34f, .34f }) for (float e : { -.16f, .16f }) beam(m, f.at(x + e, 0, d * 1.1f), f.at(x, .70f, d), .024f, kPly * .9f); }
    for (int i = 0; i < 4; ++i) { const float a = 1.05f + k.g.in(0, .3f), d = -.30f + .20f * (float)i; crate(m, f, -a, i == 2 ? .25f : a, .75f, .79f, d - .08f, d + .08f, kPly * k.g.in(1.1f, 1.5f), 0); }
    heap(k, f.at(.25f, 0, .1f), .34f, .07f, kPly * 1.6f);
    k.solid(f, -1.2f, 1.2f, 0, .8f, -.44f, .44f);
}
void skip(Storey& k, const Face& f) {                                        // what is to go down again: a box on wheels, heaped
    Mesh& m = k.part(f).of(K::Metal);
    const Vec3 col = k.g.chance(.5f) ? kSage * 1.3f : kRust * 1.7f;
    for (float x : { -.85f, .83f }) crate(m, f, x, x + .02f, .16f, .95f, -.55f, .55f, col, 0);
    for (float d : { -.55f, .53f }) crate(m, f, -.85f, .85f, .16f, .95f, d, d + .02f, col * .92f, 0);
    crate(m, f, -.85f, .85f, .14f, .18f, -.55f, .55f, col * .8f, 0);
    for (float x : { -.6f, .6f }) for (float d : { -.4f, .4f }) annulus(m, f.at(x, .09f, d), f.n, .02f, .09f, .03f, kBlack, 9);
    blob(k.part(f).of(K::Pavement), f.at(0, .80f, 0), f.r * .80f, kUp * .30f, f.n * .50f, kBlock * 1.2f, 5, 10);
    for (int i = 0; i < 5; ++i) beam(k.part(f).of(K::Softwood), f.at(k.g.in(-.6f, .6f), .85f, k.g.in(-.3f, .3f)), f.at(k.g.in(-.9f, .9f), k.g.in(1.2f, 1.6f), k.g.in(-.6f, .6f)), .022f, kPly * k.g.in(.9f, 1.4f));
    k.solid(f, -.87f, .87f, 0, 1.05f, -.57f, .57f, Surface::Metal);
}
void planks(Storey& k, const Face& f) {
    Mesh& m = k.part(f).of(K::Wood);
    for (int i = 0; i < 11; ++i) { const float a = 1.25f - k.g.in(0, .25f), d = -.36f + .18f * (float)(i % 5) + .05f * (float)(i / 5), y = .05f * (float)(i / 5); crate(m, f, -a, a, y, y + .045f, d - .085f, d + .085f, kPly * k.g.in(.9f, 1.4f), kNoFoot); }
    k.solid(f, -1.25f, 1.25f, 0, .16f, -.46f, .56f);
}
void scatter(Storey& k, const Box3& in, float step, unsigned kinds, const std::vector<Box3>& keep) {
    constexpr float kWay = .82f;
    const std::vector<NewYork::Solid>& all = k.w.s.out.solids;
    auto clear = [&](float u, float v, float a, float b) {
        for (const Box3& q : keep) if (u + a > q.u0 && u - a < q.u1 && v + b > q.v0 && v - b < q.v1) return false;
        for (const NewYork::Solid& q : all) {
            if (q.center.y + q.half.y < k.y + .05f || q.center.y - q.half.y > k.y + 1.9f) continue;
            const Vec3 c = k.t.inPlan(q.center);
            const float hu = std::fabs(k.t.plan.r.x) * q.half.x + std::fabs(k.t.plan.r.z) * q.half.z, hv = std::fabs(k.t.plan.r.z) * q.half.x + std::fabs(k.t.plan.r.x) * q.half.z;
            if (std::fabs(c.x - u) < hu + a + kWay && std::fabs(c.z - v) < hv + b + kWay) return false;
        }
        auto near_ = [&](const Vec3& p) { const Vec3 c = k.t.inPlan(p); return std::fabs(c.x - u) < a + .75f && std::fabs(c.z - v) < b + .75f; };
        for (const TowerSpot& q : k.out.spots) if (near_(q.pos)) return false;
        for (const TowerDo& q : k.out.dos) if (near_(q.pos)) return false;
        return true;
    };
    const int nu = (int)((in.u1 - in.u0) / step), nv = (int)((in.v1 - in.v0) / step);
    for (int j = 0; j <= nv; ++j) for (int i = 0; i <= nu; ++i) {
        const float u = lerpf(in.u0, in.u1, ((float)i + .5f) / (float)(nu + 1)) + k.g.in(-.35f, .35f), v = lerpf(in.v0, in.v1, ((float)j + .5f) / (float)(nv + 1)) + k.g.in(-.35f, .35f);
        const bool turned = k.g.chance(.35f);
        int kind = k.g.n(9);
        while (!(kinds >> kind & 1)) kind = (kind + 1) % 9;
        const float a = turned ? .72f : 1.35f, b = turned ? 1.35f : .72f;
        if (u - a < in.u0 || u + a > in.u1 || v - b < in.v0 || v + b > in.v1 || !clear(u, v, a, b)) continue;
        const Face f = k.at(u, v, turned ? kToRight : kToFront);
        switch (kind) {
        case 0: boards(k, f, 2.4f, 1.2f, 4 + k.g.n(18), k.g.chance(.5f) ? kBoard : kPly * 1.15f); break;
        case 1: blockPallet(k, f, 2 + k.g.n(4)); break;
        case 2: sacks(k, f, 1.6f, 2 + k.g.n(5), kPaper * .8f); break;
        case 3: drumOf(k, f, k.g.in(.34f, .55f), k.g.chance(.5f) ? kRed * .7f : kNavy * 2.4f); break;
        case 4: sawhorses(k, f); break;
        case 5: skip(k, f); break;
        case 6: toolbox(k, f, k.g.chance(.5f) ? kRed : kNavy * 2.4f); break;
        case 7: planks(k, f); break;
        default: barrow(k, f);
        }
    }
}
void stains(Storey& k, const Box3& in, int count) {
    for (int i = 0; i < count; ++i) {
        const float u = k.g.in(in.u0 + 1.4f, in.u1 - 1.4f), v = k.g.in(in.v0 + 1.4f, in.v1 - 1.4f), a = k.g.in(.35f, 1.3f), b = k.g.in(.3f, 1.0f);
        Mesh& m = k.w.h.form(u, v).of(K::Pavement);
        const Vec3 c = k.w.h.at(u, k.y + .006f + .0015f * (float)(i % 4), v), up = kUp, col = i % 3 ? kConcrete * .72f : kConcrete * 1.35f;
        Vec3 last;
        const float first = k.g.in(.7f, 1.0f);
        for (int j = 0; j <= 11; ++j) {                                      // a puddle's outline: never quite round
            const float t = TWO_PI * (float)j / 11.0f, r_ = j == 0 || j == 11 ? first : k.g.in(.7f, 1.0f);
            const Vec3 p = k.w.h.at(u + a * r_ * std::cos(t), c.y, v + b * r_ * std::sin(t));
            if (j) sheet(m, up, c, last, p, c, col);
            last = p;
        }
    }
}

// --------------------------------------------------------------- the frame ---
namespace {
void girder(Storey& k, float u0, float v0, float u1, float v1, float top, float deep, const Vec3& col) {      // an I, its top at `top` above the floor
    beamAlong(k.w, u0, v0, u1, v1, k.y + top, .24f, .035f, K::Metal, col);
    beamAlong(k.w, u0, v0, u1, v1, k.y + top - .035f, .03f, deep - .07f, K::Metal, col * .9f);
    beamAlong(k.w, u0, v0, u1, v1, k.y + top - deep + .035f, .24f, .035f, K::Metal, col);
}
void column(Storey& k, float u, float v, const Vec3& col) {
    const float up = k.top - k.y;
    post(k.w, u, k.y, k.y + up, v, .17f, Post::Steel, col);
    const Face f = k.at(u, v, kToFront);
    Mesh& m = k.part(f).of(K::Metal);
    crate(m, f, -.26f, .26f, 0, .035f, -.26f, .26f, col * .8f, kNoFoot);
    // Spliced a metre over the floor, twelve bolts a side; brackets under what it carries.
    for (float s : { -1.0f, 1.0f }) {
        crate(m, f, -.15f, .15f, .78f, 1.32f, s > 0 ? .17f : -.195f, s > 0 ? .195f : -.17f, col * 1.2f, 0);
        for (int i = 0; i < 8; ++i) ball(m, f.at(i & 1 ? .09f : -.09f, .85f + .13f * (float)(i / 2), s * .20f), Vec3(.020f, .020f, .020f), kSteel, 3, 5);
        crate(m, f, -.14f, .14f, up - .62f, up - .42f, s > 0 ? .17f : -.23f, s > 0 ? .23f : -.17f, col * 1.1f, 0);
    }
    for (float x : { -.22f, .22f }) for (float d : { -.22f, .22f }) ball(m, f.at(x, .045f, d), Vec3(.024f, .02f, .024f), kSteel, 3, 5);
}
// Along the edge: posts, two rails, a board for the toes, a net the colour of oranges.
void edge(Storey& k, float u0, float v0, float u1, float v1) {
    const bool alongU = std::fabs(u1 - u0) > std::fabs(v1 - v0);
    const float len = alongU ? u1 - u0 : v1 - v0;
    if (len < .3f) return;
    const int n = std::max(1, (int)std::lround(len / 2.2f));
    for (int i = 0; i < n; ++i) {
        const float a = (float)i / (float)n, b = (float)(i + 1) / (float)n;
        const Vec3 p = k.w.h.at(lerpf(u0, u1, a), k.y, lerpf(v0, v1, a)), q = k.w.h.at(lerpf(u0, u1, b), k.y, lerpf(v0, v1, b));
        NyPart& s = k.w.h.things.at((p + q) * .5f);
        Mesh &m = s.of(K::Metal), &c = s.of(K::Plaster), &w = s.of(K::Wood);
        rod(m, p, p + kUp * 1.18f, .024f, .024f, kSiteYellow, 6);
        if (i + 1 == n) rod(m, q, q + kUp * 1.18f, .024f, .024f, kSiteYellow, 6);
        beam(w, p + kUp * 1.10f, q + kUp * 1.10f, .028f, kPly * 1.2f); beam(w, p + kUp * .60f, q + kUp * .60f, .022f, kPly * 1.2f);
        const Vec3 x = normalize(q - p), o = cross(x, kUp);
        block(w, (p + q) * .5f + kUp * .09f, x * (.5f * length(q - p)), kUp * .09f, o * .016f, kPly);
        const int across_ = 9;
        for (int j = 0; j <= across_; ++j) { const Vec3 z = lerp(p, q, (float)j / (float)across_) + o * .03f; beam(c, z + kUp * .18f, z + kUp * (1.06f - .03f * std::sin(PI * (float)j / (float)across_)), .004f, kSafety); }
        for (int j = 0; j < 4; ++j) beam(c, p + o * .03f + kUp * (.28f + .22f * (float)j), q + o * .03f + kUp * (.28f + .22f * (float)j), .004f, kSafety);
    }
    if (alongU) k.w.s.solid(u0, u1, k.y, k.y + 1.18f, v0 - .05f, v0 + .05f, Surface::Wood);
    else k.w.s.solid(u0 - .05f, u0 + .05f, k.y, k.y + 1.18f, v0, v1, Surface::Wood);
}
constexpr float kGap = 2.0f;                                                 // of the landing where the hoist stops
// The bare concrete all round, the frame, the rails; and the one place without a rail.
void frame(Storey& k) {
    const TowerBody& b = k.t.bodies[(size_t)k.plan.body];
    const float up = k.top - k.y;
    Mesh &s = k.w.h.form(k.cu, k.V0).of(K::Pavement), &z = k.w.h.form(k.cu, k.V1).of(K::Pavement);
    // The slab goes on as far as the walls will stand, and one sees how thick it is.
    for (float e : { k.y, k.top }) {
        const bool floor_ = e == k.y;
        flat(k.w.h, s, b.u0, b.u1, b.v0, k.V0, e, floor_, kConcrete); flat(k.w.h, z, b.u0, b.u1, k.V1, b.v1, e, floor_, kConcrete);
        flat(k.w.h, s, b.u0, k.U0, k.V0, k.V1, e, floor_, kConcrete); flat(k.w.h, z, k.U1, b.u1, k.V0, k.V1, e, floor_, kConcrete);
    }
    const float y0 = k.y - kTowerSlab, y1 = k.y;
    auto rim = [&](Mesh& m, const Vec3& to, float ua, float va, float ub, float vb) { facing(m, to, k.w.h.at(ua, y0, va), k.w.h.at(ub, y0, vb), k.w.h.at(ub, y1, vb), k.w.h.at(ua, y1, va), kConcrete * .9f); };
    rim(s, k.t.plan.in * -1.0f, b.u0, b.v0, b.u1, b.v0); rim(z, k.t.plan.in, b.u0, b.v1, b.u1, b.v1); rim(s, k.t.plan.r * -1.0f, b.u0, b.v0, b.u0, b.v1); rim(z, k.t.plan.r, b.u1, b.v0, b.u1, b.v1);
    // Columns on a grid, girders both ways under the slab.
    const Vec3 red = k.n & 1 ? kRust * 1.5f : Vec3(.40f, .12f, .06f);
    const int n = std::max(4, (int)std::lround((k.U1 - k.U0) / 8.4f));
    const float rows[4] = { k.V0 + .25f, k.core0 - 5.0f, k.core1 + 5.0f, k.V1 - .25f };
    for (int i = 0; i <= n; ++i) {
        const float u = lerpf(k.U0 + .25f, k.U1 - .25f, (float)i / (float)n);
        for (float v : rows) column(k, u, v, red);
        girder(k, u, k.V0 + .42f, u, rows[1] - .17f, up, .42f, red); girder(k, u, rows[2] + .17f, u, k.V1 - .42f, up, .42f, red);
        if (u < k.cu - kHalfU - .3f || u > k.cu + kHalfU + .3f) girder(k, u, rows[1] + .17f, u, rows[2] - .17f, up, .42f, red);
        else { girder(k, u, rows[1] + .17f, u, k.core0, up, .42f, red); girder(k, u, k.core1, u, rows[2] - .17f, up, .42f, red); }
        if (i < n) { const float e = lerpf(k.U0 + .25f, k.U1 - .25f, (float)(i + 1) / (float)n); for (float v : rows) girder(k, u + .13f, v, e - .13f, v, up, .36f, red); }
    }
    // The hoist climbs outside the right wall, level with the back corridor's end.
    const float h0 = k.core1 + 1.3f, h1 = h0 + kGap;
    edge(k, k.U0, k.V0 - .10f, k.U1, k.V0 - .10f); edge(k, k.U0, k.V1 + .10f, k.U1, k.V1 + .10f); edge(k, k.U0 - .10f, k.V0, k.U0 - .10f, k.V1);
    edge(k, k.U1 + .10f, k.V0, k.U1 + .10f, h0); edge(k, k.U1 + .10f, h1, k.U1 + .10f, k.V1);
    const Face f = k.at(k.U1, .5f * (h0 + h1), kToLeft);                     // the gap behind one's back
    NyPart& q = k.part(f);
    Mesh& m = q.of(K::Metal);
    for (float x : { -.5f * kGap - .07f, .5f * kGap + .07f }) for (int i = 0; i < 9; ++i) crate(m, f, x - .05f, x + .05f, .26f * (float)i, .26f * (float)(i + 1), -.06f, .06f, i & 1 ? kBlack : kSiteYellow, 0);
    crate(m, f, -.5f * kGap - .12f, .5f * kGap + .12f, 2.34f, 2.72f, -.05f, .05f, kSiteYellow, 0);
    written(q.of(K::Moulded), f, 0, 2.44f, .19f, kGap, "HOIST  MIND THE GAP", .06f, kBlack);
    for (int i = 0; i < 7; ++i) block(q.of(K::Moulded), f.at(-.5f * kGap + .15f + .28f * (float)i, .006f, .28f), f.r * .06f + f.n * .10f, kUp * .004f, f.r * .05f - f.n * .03f, i & 1 ? kBlack : kSiteYellow);
    ball(q.glow, f.at(-.5f * kGap - .07f, 2.42f, 0), Vec3(.07f, .08f, .07f), Vec3(1, .22f, .02f), 5, 8);
    // Its mast: two legs and rungs, clear of the slab by the width of a cage.
    for (float x : { -.35f, .35f }) for (float d : { -2.35f, -2.75f }) beam(m, f.at(x, -.55f, d), f.at(x, up + kTowerSlab, d), .035f, kSiteYellow);     // over the edge one sees it going down
    for (float y = -.35f; y < up + .2f; y += .55f) { beam(m, f.at(-.35f, y, -2.35f), f.at(.35f, y + .5f, -2.35f), .018f, kSiteYellow); beam(m, f.at(-.35f, y, -2.75f), f.at(.35f, y, -2.75f), .018f, kSiteYellow); }
    beam(m, f.at(-.9f, up - .1f, -.30f), f.at(-.35f, up - .1f, -2.35f), .03f, kSteel); beam(m, f.at(.9f, up - .1f, -.30f), f.at(.35f, up - .1f, -2.35f), .03f, kSteel);
    k.act(turnedBack(f), .5f * kGap + .5f, -.75f, TowerAct::Hoist, "Ring for the hoist", k.n, 1.0f);
    // Lights on cables, all the way round.
    const float hang = up - .50f;
    const Vec3 c[4] = { k.w.h.at(k.U0 + 3, k.y + hang, k.V0 + 4.5f), k.w.h.at(k.U1 - 3, k.y + hang, k.V0 + 4.5f), k.w.h.at(k.U1 - 3, k.y + hang, k.V1 - 4.5f), k.w.h.at(k.U0 + 3, k.y + hang, k.V1 - 4.5f) };
    for (int i = 0; i < 4; ++i) bulbs(k, c[i], c[(i + 1) & 3], i & 1 ? 3 : 5);
    // The core is raw concrete with the marks of its shuttering on it.
    for (int w : { 0, 2 }) { const Face g = k.at(k.cu, w ? k.core1 : k.core0, w ? kToBack : kToFront); for (float x = -kHalfU + 1.2f; x < kHalfU; x += 2.4f) for (float y : { .6f, 1.5f, 2.4f }) rod(k.part(g).of(K::Pavement), g.at(x, y, 0), g.at(x, y, .008f), .03f, .03f, kSlate, 7); }
}
void steelPile(Storey& k, const Face& f, float len, int wide, int layers) {
    Mesh& m = k.part(f).of(K::Metal);
    for (float x : { -.35f * len, .35f * len }) crate(k.part(f).of(K::Softwood), f, x - .08f, x + .08f, 0, .14f, -.24f * (float)wide, .24f * (float)wide, kPly * .8f, kNoFoot);
    for (int j = 0; j < layers; ++j) for (int i = 0; i < wide - j % 2; ++i) {
        const float d = (-.5f * (float)(wide - 1 - j % 2) + (float)i) * .40f, y = .14f + .32f * (float)j, a = .5f * len - k.g.in(0, .5f);
        const Vec3 col = kRust * k.g.in(1.1f, 1.7f);
        crate(m, f, -a, a, y, y + .03f, d - .15f, d + .15f, col, 0); crate(m, f, -a, a, y + .03f, y + .27f, d - .015f, d + .015f, col * .85f, 0); crate(m, f, -a, a, y + .27f, y + .30f, d - .15f, d + .15f, col, 0);
        written(k.part(f).of(K::Paper), shifted(f, 0, d + .152f), -a + .8f, y + .005f, .02f, .4f, "K 17", 0, kPaper);
    }
    k.solid(f, -.5f * len, .5f * len, 0, .14f + .32f * (float)layers, -.2f * (float)wide, .2f * (float)wide, Surface::Metal);
}
void keg(Storey& k, const Face& f, float x, float d) {                      // of rivets, the lid off
    NyPart& q = k.part(shifted(f, x, d));
    lathe(q.of(K::Softwood), f.at(x, 0, d), { { .17f, 0 }, { .21f, .22f }, { .18f, .46f }, { .16f, .46f }, { .16f, .40f }, { 0, .42f } }, kPly * .9f, 11);
    for (int i = 0; i < 6; ++i) ball(q.of(K::Metal), f.at(x + .09f * std::cos((float)i), .43f, d + .09f * std::sin((float)i)), Vec3(.026f, .02f, .026f), kRust * 1.8f, 3, 5);
    k.solid(f, x - .2f, x + .2f, 0, .46f, d - .2f, d + .2f);
}
// A column being cast: boards clamped round it, the bars standing out at the top.
void shutter(Storey& k, const Face& f, float half, float high, bool boarded) {
    NyPart& q = k.part(f);
    Mesh &w = q.of(K::Wood), &m = q.of(K::Metal);
    for (int i = 0; i < 12; ++i) { const int s = i / 3; const float t = -.7f + .7f * (float)(i % 3), x = (s == 0 ? t : s == 1 ? 1.0f : s == 2 ? -t : -1.0f) * .78f * half, d = (s == 0 ? -1.0f : s == 1 ? t : s == 2 ? 1.0f : -t) * .78f * half; rod(m, f.at(x, .02f, d), f.at(x, high + .7f, d), .013f, .013f, kRust * 1.3f, 5); }
    const float c = .80f * half;
    for (float y = .15f; y < high + .6f; y += boarded ? .6f : .20f) for (int s = 0; s < 4; ++s) { const float x0 = s & 1 ? (s == 1 ? c : -c) : -c, x1 = s & 1 ? x0 : c, d0 = s & 1 ? -c : (s == 0 ? -c : c), d1 = s & 1 ? c : d0; beam(m, f.at(x0, y, d0), f.at(x1, y, d1), .008f, kRust * 1.5f); }
    if (boarded) {
        for (float s : { -1.0f, 1.0f }) { crate(w, f, -half - .02f, half + .02f, 0, high, s > 0 ? half : -half - .025f, s > 0 ? half + .025f : -half, kPly * 1.2f, kNoFoot); crate(w, f, s > 0 ? half : -half - .025f, s > 0 ? half + .025f : -half, 0, high, -half, half, kPly * 1.1f, kNoFoot); }
        for (float y = .3f; y < high; y += .55f) for (float s : { -1.0f, 1.0f }) { crate(w, f, -half - .18f, half + .18f, y, y + .09f, s > 0 ? half + .025f : -half - .10f, s > 0 ? half + .10f : -half - .025f, kPly * .8f, 0); crate(w, f, s > 0 ? half + .025f : -half - .10f, s > 0 ? half + .10f : -half - .025f, y + .09f, y + .18f, -half - .18f, half + .18f, kPly * .8f, 0); }
        for (float s : { -1.0f, 1.0f }) beam(w, f.at(s * (half + .1f), .7f * high, 0), f.at(s * (half + 1.0f), .03f, 0), .035f, kPly);
        k.solid(f, -half - 1.0f, half + 1.0f, 0, .5f, -.06f, .06f);
    }
    k.solid(f, -half - .1f, half + .1f, 0, high + .6f, -half - .1f, half + .1f);
}
void rebarMat(Storey& k, float u0, float u1, float v0, float v1) {           // tied on the floor, low enough to walk over
    Mesh& m = k.w.h.form(.5f * (u0 + u1), .5f * (v0 + v1)).of(K::Metal);
    for (float u = u0; u <= u1; u += .30f) beam(m, k.w.h.at(u, k.y + .035f, v0), k.w.h.at(u, k.y + .035f, v1), .009f, kRust * 1.5f);
    for (float v = v0; v <= v1; v += .30f) beam(m, k.w.h.at(u0, k.y + .055f, v), k.w.h.at(u1, k.y + .055f, v), .009f, kRust * 1.5f);
}
void barBundle(Storey& k, const Face& f, float len) {
    Mesh& m = k.part(f).of(K::Metal);
    for (int i = 0; i < 26; ++i) { const float x = k.g.in(-.2f, .2f), d = -.24f + .06f * (float)(i % 9), y = .12f + .03f * (float)(i / 9); beam(m, f.at(-.5f * len + x, y, d), f.at(.5f * len + x, y + k.g.in(-.01f, .01f), d + k.g.in(-.03f, .03f)), .012f, kRust * k.g.in(1.2f, 1.8f)); }
    for (float x : { -.35f * len, .35f * len }) crate(k.part(f).of(K::Softwood), f, x - .05f, x + .05f, 0, .10f, -.32f, .32f, kPly, kNoFoot);
    k.solid(f, -.5f * len, .5f * len, 0, .24f, -.30f, .30f, Surface::Metal);
}
void sheetPile(Storey& k, const Face& f, float wide, float deep, int count) {   // ribbed iron the next slab is poured on
    Mesh& m = k.part(f).of(K::Metal);
    for (float x : { -.35f * wide, .35f * wide }) crate(k.part(f).of(K::Softwood), f, x - .06f, x + .06f, 0, .10f, -.5f * deep, .5f * deep, kPly, kNoFoot);
    const float y = .10f + .03f * (float)count;
    crate(m, f, -.5f * wide, .5f * wide, .10f, y, -.5f * deep, .5f * deep, kSteel * .85f, 0);
    for (float d = -.5f * deep + .1f; d < .5f * deep - .05f; d += .22f) crate(m, f, -.5f * wide, .5f * wide, y, y + .045f, d, d + .11f, kSteel, 0);
    k.solid(f, -.5f * wide, .5f * wide, 0, y + .04f, -.5f * deep, .5f * deep, Surface::ThinMetal);
}
void welder(Storey& k, const Face& f) {                                      // two bottles on a trolley, hose, mask
    Mesh& m = k.part(f).of(K::Metal);
    for (float x : { -.16f, .16f }) { rod(m, f.at(x, .10f, 0), f.at(x, 1.35f, 0), .115f, .115f, x < 0 ? kRust * 1.3f : kBlack * 2, 10); lathe(m, f.at(x, 1.35f, 0), { { .115f, 0 }, { .04f, .11f }, { .03f, .22f }, { 0, .23f } }, kBrass, 8); }
    crate(m, f, -.32f, .32f, .06f, .10f, -.18f, .20f, kSafety, 0); for (float x : { -.34f, .34f }) annulus(m, f.at(x, .12f, -.12f), f.r, .02f, .12f, .03f, kBlack, 10);
    cable(m, f.at(.16f, 1.5f, .05f), f.at(.9f, .03f, .7f), .3f, .012f, kRed); cable(m, f.at(-.16f, 1.5f, .05f), f.at(.8f, .03f, .8f), .35f, .012f, kNavy * 3);
    k.solid(f, -.36f, .36f, 0, 1.55f, -.2f, .22f, Surface::Metal);
}
void forge(Storey& k, const Face& f) {                                       // where rivets are made hot; tongs, bellows, a tin funnel to catch them in
    NyPart& q = k.part(f);
    Mesh& m = q.of(K::Metal);
    for (int i = 0; i < 3; ++i) { const float a = TWO_PI * (float)i / 3.0f; beam(m, f.at(.34f * std::cos(a), 0, .34f * std::sin(a)), f.at(.22f * std::cos(a), .70f, .22f * std::sin(a)), .02f, kIron * 2); }
    lathe(m, f.at(0, .68f, 0), { { .12f, 0 }, { .36f, .10f }, { .38f, .20f }, { .35f, .20f }, { .33f, .13f } }, kIron * 2, 14);
    for (int i = 0; i < 16; ++i) { const float a = 2.4f * (float)i, r = .07f * std::sqrt((float)i); ball(i % 3 ? q.glow : m, f.at(r * std::cos(a), .84f, r * std::sin(a)), Vec3(.05f, .035f, .05f), i % 3 ? Vec3(1.0f, .22f, .03f) * (i % 2 ? 1.0f : .6f) : kBlack, 3, 5); }
    beam(m, f.at(.1f, .90f, .1f), f.at(.65f, .98f, .35f), .010f, kIron * 3);
    k.w.h.lamp(f.at(0, 1.15f, .1f), 55, 5, Vec3(1.0f, .35f, .10f));
    k.solid(f, -.38f, .38f, 0, .9f, -.38f, .38f, Surface::Metal);
}
void lunchBeam(Storey& k, const Face& f, float len) {                         // a girder on blocks: whoever has sandwiches sits on it
    Mesh& m = k.part(f).of(K::Metal);
    const float a = .5f * len;
    for (float x : { -.7f * a, .7f * a }) crate(k.part(f).of(K::Softwood), f, x - .15f, x + .15f, 0, .14f, -.25f, .25f, kPly, kNoFoot);
    crate(m, f, -a, a, .14f, .17f, -.15f, .15f, kRust * 1.6f, 0); crate(m, f, -a, a, .17f, .42f, -.015f, .015f, kRust * 1.4f, 0); crate(m, f, -a, a, .42f, .45f, -.15f, .15f, kRust * 1.6f, 0);
    k.solid(f, -a, a, 0, .45f, -.15f, .15f, Surface::Metal);
    static const FolkAct acts[4] = { FolkAct::SitEat, FolkAct::SitTalk, FolkAct::SitDrink, FolkAct::SitPaper };
    const int n = (int)(len / .85f);
    for (int i = 0; i < n; ++i) { TowerSpot& s = k.spot(f, lerpf(-a + .4f, a - .4f, (float)i / (float)std::max(1, n - 1)), .02f, acts[(i + k.n) % 4], TowerUse::Lunch, "ironworker"); s.seat = .45f; s.from = 11.8f; s.to = 13; crate(k.part(f).of(K::Moulded), f, lerpf(-a + .4f, a - .4f, (float)i / (float)std::max(1, n - 1)) + .26f, lerpf(-a + .4f, a - .4f, (float)i / (float)std::max(1, n - 1)) + .44f, .45f, .56f, -.08f, .08f, i & 1 ? kNavy * 2 : kSteel, 0); }
}
}

// The crane stands on the ledge where the tower steps back and is tied to each storey it passes.
void mastOutside(Storey& k) {
    if (k.plan.body == 0) return;
    const TowerBody& b = k.t.bodies[(size_t)k.plan.body];
    const float half = .8f, u = k.U0 + 9.0f, v = b.v1 + 1.9f, y0 = 0, y1 = k.top + kTowerSlab - k.y;
    const Face f = k.at(u, v, kToBack);
    Mesh& m = k.part(f).of(K::Metal);
    for (float x : { -half, half }) for (float d : { -half, half }) beam(m, f.at(x, y0, d), f.at(x, y1, d), .07f, kSiteYellow);
    if (b.open) for (float x : { -half, half }) for (float d : { -half, half }) beam(m, f.at(x, -.55f, d), f.at(x, y0, d), .07f, kSiteYellow);
    const int n = 3;
    for (int i = 0; i < n; ++i) {
        const float a = lerpf(y0, y1, (float)i / (float)n), c = lerpf(y0, y1, (float)(i + 1) / (float)n);
        for (float s : { -half, half }) { beam(m, f.at(-half, i & 1 ? c : a, s), f.at(half, i & 1 ? a : c, s), .03f, kSiteYellow); beam(m, f.at(s, i & 1 ? c : a, -half), f.at(s, i & 1 ? a : c, half), .03f, kSiteYellow); beam(m, f.at(-half, a, s), f.at(half, a, s), .03f, kSiteYellow); beam(m, f.at(s, a, -half), f.at(s, a, half), .03f, kSiteYellow); }
    }
    for (float x : { -.18f, .18f }) beam(m, f.at(x, y0, .3f), f.at(x, y1, .3f), .018f, kSteel);
    for (float y = .15f; y < y1; y += .30f) beam(m, f.at(-.18f, y, .3f), f.at(.18f, y, .3f), .011f, kSteel);
    for (float x : { -half, half }) beam(m, f.at(x, .10f, -half), f.at(x * 2.2f, .10f, -1.9f - .1f), .05f, kSteel);
}

void openFloor(Storey& k) {
    RoomLook l = look(kConcrete * 1.05f, Ground::Plain, kConcrete, kConcrete, TowerZone::Staff);
    l.f.dress.skin = K::Pavement; l.f.ceiling = kConcrete * .75f; l.ambient = .55f; l.muffle = .05f;
    static const char* const names[6] = { "Huts", "Steel store", "Shuttering", "Decking", "Riveters", "Top of the frame" };
    const int sort = std::clamp(k.n - (k.t.storeys() - kSiteOpen), 0, 5);
    const Deck o = deck(k, l, names[sort]);
    (void)o;
    Storey::Services s;
    s.look = s.lobby = s.stair = l;
    s.look.ambient = .3f; s.a = "Tools"; s.b = "Paint"; s.metal = kIron * 2;
    s.first = [&k](int room) { storeRoom(k, room, 0, 0); };
    s.second = [&k](int room) { storeRoom(k, room, 2, 3); };
    k.core(s);
    frame(k);
    const float fv = .5f * (k.V0 + k.core0 - 5.0f) + .3f, bv = .5f * (k.V1 + k.core1 + 5.0f) - .3f;     // between the rows of columns
    const float lu = .5f * (k.U0 + k.cu - kHalfU), ru = .5f * (k.U1 + k.cu + kHalfU);
    auto at_ = [&](float u, float v, float turn) { return k.at(u, v, turn); };
    // Everywhere: a box of tools, a fire bucket, somebody who keeps the time.
    toolbox(k, at_(k.cu + 5.9f, k.core0 - 2.2f, kToFront), sort & 1 ? kRed : kNavy * 2.5f);
    for (int i = 0; i < 3; ++i) bucket(k, k.w.h.at(k.cu - 6.2f + .42f * (float)i, k.y, k.core0 - .3f), kRed, kPly * 1.3f);
    switch (sort) {
    case 0: {                                                                 // tea, dry socks, the office
        hut(k, at_(lu, k.V0 + 4.6f, kToBack), 7.0f, 3.0f, Vec3(.10f, .30f, .20f), "CANTEEN");
        { const Face f = at_(lu - .6f, k.V0 + 3.4f, kToBack);
          crate(k.part(f).of(K::Softwood), f, -1.7f, 1.7f, .70f, .74f, -.32f, .32f, kPly * 1.2f, 0); for (float x : { -1.4f, 1.4f }) crate(k.part(f).of(K::Softwood), f, x - .04f, x + .04f, 0, .7f, -.26f, .26f, kPly, kNoFoot);
          k.solid(f, -1.7f, 1.7f, 0, .74f, -.32f, .32f);
          bench(k.w, shifted(f, 0, -.72f), -1.6f, 1.6f, kPly, false);
          for (float x : { -1.1f, .1f, 1.2f }) { mugAt(k.part(f).of(K::Paper), f.at(x, .74f, -.1f), kPaper); TowerSpot& p = k.spot(shifted(f, 0, -.72f), x, 0, x > 0 ? FolkAct::SitDrink : FolkAct::SitEat, TowerUse::Lunch, "ironworker"); p.table = .74f; p.from = 11.5f; p.to = 13; }
          const Face c = at_(lu + 2.6f, k.V0 + 2.4f, kToBack);
          (void)c;
          coffeePot(k, f, 1.4f, .74f, 6); k.act(f, 1.4f, .85f, TowerAct::Coffee, "Pour yourself some of the men's coffee", 6, .8f); }
        hut(k, at_(k.cu + 2.0f, k.V0 + 4.6f, kToBack), 6.0f, 3.0f, kNavy * 2.2f, "FOREMAN");
        planTable(k, at_(k.cu + 1.2f, k.V0 + 2.6f, kToBack), 5); hand(k, at_(k.cu + 1.2f, k.V0 + 2.6f, kToBack), -.3f, .80f, FolkAct::Paper, "foreman");
        k.act(at_(k.cu + 1.2f, k.V0 + 2.6f, kToBack), .5f, .80f, TowerAct::Read, "Read the drawing under the brick", 1110, .9f);
        for (int i = 0; i < 4; ++i) lavatory(k, at_(ru - 2.5f + 1.45f * (float)i, k.V0 + 2.2f, kToBack), i & 1 ? Vec3(.10f, .28f, .46f) : Vec3(.12f, .38f, .28f));
        hut(k, at_(k.cu - 6.0f, k.V1 - 4.7f, kToFront), 8.0f, 3.0f, kSage * 1.4f, "DRYING ROOM");
        for (int i = 0; i < 9; ++i) { const Face f = at_(k.cu - 9.2f + .55f * (float)i, k.V1 - 1.95f, kToFront); blob(k.part(f).of(K::Paper), f.at(0, 1.35f, .02f), f.r * .20f, kUp * .36f, f.n * .07f, i % 3 ? kSafety : kSiteYellow, 5, 8); ball(k.part(f).of(K::Paper), f.at(0, 1.86f, .02f), Vec3(.14f, .09f, .15f), i % 4 ? kSiteYellow : kPaper, 5, 8); }
        lunchBeam(k, at_(ru, bv, kToBack), 5.2f);
        generator(k, at_(lu - 1.0f, bv, kToFront), "Start the site generator");
        boards(k, at_(ru + 1.0f, k.cv - 1.2f, kToFront), 2.4f, 1.2f, 14, kBoard); break; }
    case 1: {                                                                 // everything the crane has brought and nobody has used yet
        for (int i = 0; i < 3; ++i) steelPile(k, at_(lerpf(k.U0 + 7.0f, k.U1 - 7.0f, .5f * (float)i), fv, kToFront), i == 1 ? 6.0f : 7.4f, 4 + i % 2, 3 - i % 2);
        steelPile(k, at_(lu + 2.0f, bv, kToFront), 7.0f, 4, 2);
        for (int i = 0; i < 7; ++i) keg(k, at_(k.cu + .9f * (float)(i % 4), bv + .8f * (float)(i / 4), kToFront), 0, 0);
        sheetPile(k, at_(ru - .5f, bv, kToFront), 4.4f, 1.6f, 16);
        const Face f = at_(lerpf(k.U0 + 7.0f, k.U1 - 7.0f, .5f), fv, kToBack);
        hand(k, f, -1.2f, 1.45f, FolkAct::Paper, "storekeeper"); hand(k, f, 1.6f, 1.45f, FolkAct::OnHips, "ironworker");
        k.act(f, .4f, 1.45f, TowerAct::Read, "Read the chalk marks on the steel", 1111, 1.0f);
        welder(k, at_(lu - 2.0f, k.cv, kToRight));
        for (int i = 0; i < 2; ++i) { const Face t = at_(k.cu + 6.5f + 3.2f * (float)i, bv, kToFront); if (i) break; toolbox(k, t, kSiteYellow); hand(k, t, .2f, .75f, FolkAct::Counter, "slinger"); }
        break; }
    case 2: {                                                                 // boxes for concrete, bars inside
        for (int i = 0; i < 4; ++i) shutter(k, at_(lerpf(k.U0 + 5.0f, k.U1 - 5.0f, (float)i / 3.0f), fv, kToFront), .34f, i == 3 ? 1.9f : 2.05f, i != 1);
        for (int i = 0; i < 3; ++i) { const Face f = at_(lerpf(k.U0 + 5.0f, k.U1 - 5.0f, (float)i / 3.0f), fv, kToBack); hand(k, f, .1f, .95f, i == 1 ? FolkAct::Kneel : FolkAct::Counter, i == 1 ? "steel fixer" : "carpenter"); }
        k.act(at_(lerpf(k.U0 + 5.0f, k.U1 - 5.0f, 1.0f / 3.0f), fv, kToBack), .5f, 1.0f, TowerAct::Rivet, "Tie the bars for a dollar a dozen", 2, 1.0f);
        boards(k, at_(lu, bv, kToFront), 2.4f, 1.25f, 18, kPly * 1.15f); boards(k, at_(lu + 3.4f, bv, kToFront), 2.4f, 1.25f, 9, kPly * 1.15f);
        barBundle(k, at_(k.cu, bv + 1.2f, kToFront), 8.0f); barBundle(k, at_(k.cu + .6f, bv - 1.0f, kToFront), 7.0f);
        { const Face f = at_(ru, bv, kToFront);                                // a bench with a saw in the middle of it
          crate(k.part(f).of(K::Softwood), f, -1.3f, 1.3f, .82f, .88f, -.5f, .5f, kPly * 1.2f, 0); for (float x : { -1.1f, 1.1f }) crate(k.part(f).of(K::Softwood), f, x - .05f, x + .05f, 0, .82f, -.42f, .42f, kPly, kNoFoot);
          annulus(k.part(f).of(K::Brushed), f.at(0, .88f, 0), f.n, .02f, .20f, .004f, kSteel * 1.3f, 24); heap(k, f.at(0, 0, .1f), .45f, .16f, kPly * 1.5f);
          k.solid(f, -1.3f, 1.3f, 0, .9f, -.5f, .5f); hand(k, f, -.4f, .82f, FolkAct::Counter, "carpenter").table = .88f; }
        rebarMat(k, k.U0 + 1.2f, k.cu - kHalfU - 1.0f, k.cv - 2.6f, k.cv + 2.6f);
        barrow(k, at_(ru + 1.5f, k.cv + 1.2f, kToBack)); mixer(k, at_(ru, k.cv - 1.6f, kToFront), kSafety); break; }
    case 3: {                                                                 // the floor of the storey over it: iron sheets, mesh, wet concrete
        rebarMat(k, k.U0 + 1.0f, k.U0 + 14.0f, k.V0 + 1.0f, k.core0 - 6.0f);
        { Mesh& m = k.w.h.form(k.cu, fv).of(K::Pavement); flat(k.w.h, m, k.U0 + 14.6f, k.cu + 6.0f, k.V0 + .7f, k.core0 - 5.6f, k.y + .012f, true, kConcrete * .52f); }          // still wet
        const Face f = at_(k.U0 + 14.3f, fv, kToRight);
        crate(k.part(f).of(K::Softwood), f, -3.0f, 3.0f, 0, .08f, -.04f, .04f, kPly * 1.2f, kNoFoot);
        for (float x : { -1.9f, .2f, 1.9f }) hand(k, f, x, -.7f, x < 0 ? FolkAct::Sweep : x < 1 ? FolkAct::Sweep : FolkAct::OnHips, "concrete finisher", false);
        for (int i = 0; i < 3; ++i) sheetPile(k, at_(ru - 3.2f + 4.4f * (float)(i % 2), i < 2 ? fv - 1.2f : bv, kToFront), 3.2f, 1.4f, 10 + 5 * i);
        // What the crane pours from.
        { const Face b = at_(k.cu + 9.6f, fv + 1.4f, kToFront); Mesh& m = k.part(b).of(K::Metal);
          for (float x : { -.6f, .6f }) for (float d : { -.6f, .6f }) beam(m, b.at(x, 0, d), b.at(x, 1.7f, d), .04f, kSiteYellow);
          lathe(m, b.at(0, .45f, 0), { { .16f, 0 }, { .72f, .95f }, { .72f, 1.35f }, { .67f, 1.35f }, { .67f, .98f } }, kSiteYellow, 14); lathe(m, b.at(0, 1.55f, 0), { { .70f, 0 }, { 0, .02f } }, kConcrete * .6f, 14);
          k.solid(b, -.75f, .75f, 0, 1.8f, -.75f, .75f, Surface::Metal); }
        for (int i = 0; i < 2; ++i) barrow(k, at_(k.cu + 7.5f + .9f * (float)i, k.core0 - 3.0f, kToFront));
        for (int i = 0; i < 12; ++i) prop(k, lu - 4.5f + 2.4f * (float)(i % 4), bv - 2.0f + 2.0f * (float)(i / 4), k.top - k.y);
        sacks(k, at_(k.cu, bv, kToFront), 2.0f, 6, kPaper * .8f); sacks(k, at_(k.cu + 2.8f, bv, kToFront), 2.0f, 3, kPaper * .8f);
        mixer(k, at_(k.cu + 5.4f, bv, kToFront), kSiteYellow); hand(k, at_(k.cu + 5.4f, bv, kToFront), .2f, 1.0f, FolkAct::Counter, "mixer man");
        k.act(at_(k.cu, bv, kToFront), .3f, .95f, TowerAct::Read, "Read how long it must set", 1113, .9f); break; }
    case 4: {                                                                 // four men and a fire: heater, catcher, bucker-up, gun
        for (int i = 0; i < 3; ++i) {
            const Face f = at_(lerpf(k.U0 + 8.0f, k.U1 - 8.0f, .5f * (float)i), fv, kToFront);
            forge(k, f);
            hand(k, f, -.1f, .82f, FolkAct::Counter, "rivet heater"); keg(k, f, -.95f, -.2f);
            // Two beams on trestles with a plate half driven.
            const Face g = shifted(f, 3.4f, 0);
            Mesh& m = k.part(g).of(K::Metal);
            for (float x : { -1.1f, 1.1f }) crate(k.part(g).of(K::Softwood), g, x - .10f, x + .10f, 0, .52f, -.3f, .3f, kPly, kNoFoot);
            crate(m, g, -1.7f, 1.7f, .52f, .56f, -.18f, .18f, kRust * 1.6f, 0); crate(m, g, -1.7f, 1.7f, .56f, .86f, -.02f, .02f, kRust * 1.4f, 0); crate(m, g, -1.7f, 1.7f, .86f, .90f, -.18f, .18f, kRust * 1.6f, 0);
            for (int j = 0; j < 14; ++j) { const Vec3 p = g.at(-.7f + .20f * (float)(j / 2), .905f, j & 1 ? .11f : -.11f); ball(j == 9 ? k.part(g).glow : m, p, Vec3(.025f, .018f, .025f), j == 9 ? Vec3(1, .25f, .03f) : kSteel, 3, 6); }
            k.solid(g, -1.7f, 1.7f, 0, .9f, -.2f, .2f, Surface::Metal);
            hand(k, g, .3f, .72f, FolkAct::Counter, "riveter"); hand(k, g, -.6f, -.72f, FolkAct::Counter, "bucker-up", false);
            if (i == 1) k.act(g, 1.1f, .75f, TowerAct::Rivet, "Drive rivets, paid by the piece", 0, 1.0f);
        }
        const Face c = at_(lu + 1.0f, bv, kToFront);
        Mesh& m = k.part(c).of(K::Metal);                                    // the compressor
        rod(m, c.at(-.9f, .62f, 0), c.at(.7f, .62f, 0), .34f, .34f, kNavy * 2.4f, 14); crate(m, c, -.4f, .3f, .92f, 1.32f, -.22f, .22f, kSlate, 0); for (float x : { -.7f, .5f }) annulus(m, c.at(x, .22f, .36f), c.n, .05f, .22f, .05f, kBlack, 12);
        crate(m, c, -.75f, .55f, .2f, .30f, -.3f, .3f, kIron * 2, 0); gauge(k.part(c), c, .45f, 1.1f, .23f, .09f); k.solid(c, -.95f, .75f, 0, 1.3f, -.42f, .42f, Surface::Metal);
        cable(m, c.at(.75f, .6f, 0), c.at(4.0f, .03f, -1.5f), .2f, .022f, kRed);
        steelPile(k, at_(k.cu + 2.0f, bv, kToFront), 6.0f, 3, 2); lunchBeam(k, at_(ru + .4f, bv, kToFront), 4.4f);
        welder(k, at_(lu - 2.0f, k.cv + .6f, kToRight)); hand(k, at_(lu - 2.0f, k.cv + .6f, kToRight), .9f, 1.2f, FolkAct::Kneel, "welder", false);
        break; }
    default: {                                                                // the top: a winch, a flag, the way across to the crane
        const Face c = at_(k.U0 + 9.0f, k.V1, kToBack);
        const Face in = at_(k.U0 + 9.0f, k.V1 + .05f, kToFront);
        k.act(in, 0, .55f, TowerAct::Crane, "Climb across to the crane", 0, 1.1f);
        written(k.part(in).of(K::Plaster), in, 0, 1.26f, .13f, 2.2f, "CRANE DRIVER ONLY", 0, kRed); crate(k.part(in).of(K::Wood), in, -1.0f, 1.0f, 1.20f, 1.46f, -.05f, -.01f, kSiteYellow, 0);
        hand(k, in, 1.7f, .55f, FolkAct::Call, "banksman");
        (void)c;
        // The winch with its drum of rope, and the leg of the derrick.
        const Face w = at_(k.cu - 4.0f, fv, kToFront);
        Mesh& m = k.part(w).of(K::Metal);
        crate(m, w, -1.0f, 1.0f, 0, .16f, -.6f, .6f, kIron * 2, kNoFoot); annulus(m, w.at(-.2f, .62f, 0), w.r, .05f, .28f, .42f, kPly * .8f, 16); for (float x : { -.66f, .26f }) annulus(m, w.at(x, .62f, 0), w.r, .05f, .44f, .03f, kSafety, 18);
        crate(m, w, .40f, .95f, .16f, .80f, -.35f, .35f, kSafety, 0); beam(m, w.at(.62f, .8f, .3f), w.at(.62f, 1.25f, .45f), .02f, kBlack); k.solid(w, -1.0f, 1.0f, 0, 1.05f, -.6f, .6f, Surface::Metal);
        cable(m, w.at(-.2f, .9f, 0), w.at(-.2f, k.top - k.y - .45f, -3.0f), .02f, .012f, kSteel);
        hand(k, w, .5f, 1.05f, FolkAct::Counter, "winchman");
        lunchBeam(k, at_(k.cu + 7.6f, k.V0 + 1.1f, kToBack), 6.6f);           // with the whole city behind them
        generator(k, at_(lu, bv, kToFront), "Start the generator on the top floor");
        steelPile(k, at_(k.cu + 1.0f, bv, kToFront), 6.0f, 3, 1); for (int i = 0; i < 4; ++i) keg(k, at_(k.cu + 6.5f + .6f * (float)i, bv, kToFront), 0, 0);
        const Face p = at_(ru, bv, kToFront);
        planTable(k, p, 9); hand(k, p, 0, .8f, FolkAct::Paper, "engineer"); k.act(p, .6f, .85f, TowerAct::Read, "Read how high it is going to be", 1115, .9f);
        const Face g = at_(k.U1 - 1.2f, k.V0 + 1.2f, kToFront);                // topped out: a flag and a small tree on a beam
        rod(k.part(g).of(K::Metal), g.at(0, 0, 0), g.at(0, 2.6f, 0), .025f, .018f, kPaper, 7); for (int i = 0; i < 6; ++i) crate(k.part(g).of(K::Plaster), g, .02f, .95f, 1.75f + .12f * (float)i, 1.87f + .12f * (float)i, -.006f, .006f, i & 1 ? kPaper : kSafety, 0);
        k.solid(g, -.04f, .04f, 0, 2.6f, -.04f, .04f, Surface::Metal);
        shrub(k.w, g.at(-1.2f, 0, -.1f), 1.3f, .34f, kPly, kLeafCol); break; }
    }
    // The rest of the deck is where everything else is put down.
    static const unsigned lies[6] = { kPlanks | kDrums | kTools | kSkips, kBoards | kPlanks | kSkips | kDrums, kPlanks | kSaws | kBoards | kSkips, kSacks | kBarrows | kPlanks | kBoards, kPlanks | kDrums | kSkips | kTools, kPlanks | kBoards | kDrums | kSkips };
    std::vector<Box3> keep;
    if (sort == 2) keep.push_back(square(k.U0, k.cu - kHalfU, k.cv - 3.6f, k.cv + 3.6f));                          // nobody puts a barrow on bars or on wet concrete
    if (sort == 3) keep.push_back(square(k.U0, k.cu + 7.0f, k.V0, k.core0 - 4.6f));
    const float out_ = 1.3f, core_ = 2.3f;
    const Box3 parts[4] = { square(k.U0 + out_, k.U1 - out_, k.V0 + out_, k.core0 - core_), square(k.U0 + out_, k.U1 - out_, k.core1 + core_, k.V1 - out_), square(k.U0 + out_, k.cu - kHalfU - core_, k.core0 - core_, k.core1 + core_), square(k.cu + kHalfU + core_, k.U1 - out_, k.core0 - core_, k.core1 + core_) };
    for (int i = 0; i < 4; ++i) { scatter(k, parts[i], 3.7f, lies[sort], keep); if (sort != 3 || i) stains(k, parts[i], i < 2 ? 12 : 5); }
    mastOutside(k);
}

} } } // namespace pm::nytower::wing
