// The ground a landmark stands on and what is put out on it: steps, fences, lawns,
// lamps, seats, stands. Everything here that a body would bump into gets its box.
#include "NyLandmarksBKit.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace nyb {
using namespace nymesh;

namespace {
const Vec3 kUp(0, 1, 0);
const Vec3 kSlat(.30f, .19f, .10f), kLeaf(.10f, .20f, .06f), kSoil(.09f, .06f, .04f);
}

Site::Site(const NewYork& city, NySite which, NyDetail& to)
    : b(city.site(which)), out(to), zc(0.5f * (b.z0 + b.z1)), len(b.x1 - b.x0), half(0.5f * (b.z1 - b.z0)),
      seed(0x51A7u + 7919u * (uint32_t)which) {}

float Site::rnd() {
    seed = seed * 1664525u + 1013904223u;
    return (float)(seed >> 8) / 16777216.0f;
}

void Site::solid(float a0, float a1, float w0, float w1, float y0, float y1, Surface s) {
    out.solid(at(0.5f * (a0 + a1), 0.5f * (w0 + w1), 0.5f * (y0 + y1)), Vec3(0.5f * std::fabs(a1 - a0), 0.5f * (y1 - y0), 0.5f * std::fabs(w1 - w0)), s);
}
void Site::solid(const Face& f, float u0, float u1, float y0, float y1, float d0, float d1, Surface s) {
    const Vec3 p = f.at(u0, y0, d0), q = f.at(u1, y1, d1), lo = minV(p, q), hi = maxV(p, q);
    out.solid((lo + hi) * 0.5f, (hi - lo) * 0.5f, s);
}
void Site::light(const Vec3& p, float intensity, float range, const Vec3& col) { out.lamps.push_back({ p, col, intensity, range, 66, 22 }); }
void Site::tree(const Vec3& p, float height, float radius) { out.trees.push_back({ p, height, radius, (int)(rnd() * 1000.0f) }); }
void Site::name(const char* t, const Vec3& p) { out.labels.push_back({ t, p, 1 }); }
void Site::done() {
    if (!body.empty()) out.parts.push_back(std::move(body));
    fine.into(out);
    mid.into(out);
    tiny.into(out);
}

// ================================= ground ====================================
void Site::paving(float a0, float a1, float w0, float w1, const Vec3& col, float y, NySkin skin) {
    lid(big(skin), rect(at(a0, w0), at(a1, w1)), y, col);
}
void Site::joints(float a0, float a1, float w0, float w1, float pitch, const Vec3& col) {
    for (float a = a0 + pitch; a < a1 - 0.1f; a += pitch) lid(tinyAt(at(a, 0.5f * (w0 + w1)), NySkin::Pavement), rect(at(a - .09f, w0), at(a + .09f, w1)), 0.05f, col);
    for (float w = w0 + pitch; w < w1 - 0.1f; w += pitch)
        for (float a = a0; a < a1; a += 24.0f) lid(tinyAt(at(a, w), NySkin::Pavement), rect(at(a, w - .09f), at(std::min(a + 24.0f, a1), w + .09f)), 0.055f, col);
}
void Site::backing(float a0, float a1, float w0, float w1, float y0, float y1, const std::vector<Vec3>& walls) {
    Mesh& m = big(NySkin::Stone);
    const Vec3 dark(.045f, .040f, .034f), c = at(.5f * (a0 + a1), .5f * (w0 + w1)), h(.5f * (a1 - a0), 0, .5f * (w1 - w0));
    lid(m, rect(at(a0, w0), at(a1, w1)), y0, dark * 1.6f);
    for (const Vec3& n : walls) {                            // each looks along n, into the room
        const float away = n.x != 0 ? h.x : h.z, run = n.x != 0 ? h.z : h.x;
        panel(m, Face(c - n * away, n), -run, run, y0, y1, 0, dark);
    }
}
void Site::lawn(float a0, float a1, float w0, float w1) {
    lid(big(NySkin::Grass), rect(at(a0, w0), at(a1, w1)), 0.10f, Vec3(.8f, .8f, .8f));
    const std::vector<P2> kerb{ { .16f, 0 }, { .16f, .14f }, { 0, .14f }, { 0, .08f } };
    for (float a = a0; a < a1 - 0.01f; a += 50.0f) {       // in lengths, so that each stays inside its patch
        const float e = std::min(a + 50.0f, a1);
        Mesh& m = midAt(at(0.5f * (a + e), 0.5f * (w0 + w1)), NySkin::Stone);
        sweep(m, { at(a, w0), at(e, w0) }, false, 0, kerb, kGranite);
        sweep(m, { at(e, w1), at(a, w1) }, false, 0, kerb, kGranite);
        if (a == a0) sweep(m, { at(a0, w1), at(a0, w0) }, false, 0, kerb, kGranite);
        if (e == a1) sweep(m, { at(a1, w0), at(a1, w1) }, false, 0, kerb, kGranite);
    }
}

void Site::stairs(const Face& f, float u0, float u1, int steps, float rise, float tread, const Vec3& col, NySkin skin, float base) {
    Mesh& m = big(skin);
    const float full = tread * (float)steps;
    for (int i = 1; i <= steps; ++i) {
        const float top = base + rise * (float)i, d1 = full - tread * (float)(i - 1), d0 = d1 - tread;
        panel(m, f, u0, u1, top - rise, top, d1, col * 0.86f);
        facing(m, kUp, f.at(u0, top, d0), f.at(u1, top, d0), f.at(u1, top, d1), f.at(u0, top, d1), col);
        for (float u : { u0, u1 })
            facing(m, f.u * (u - 0.5f * (u0 + u1)), f.at(u, base, d0), f.at(u, base, d1), f.at(u, top, d1), f.at(u, top, d0), col);
        solid(f, u0, u1, base, top, d0, d1);
    }
}

void Site::fence(const Vec3& p, const Vec3& q, float h, bool spears) {
    const Vec3 d = q - p;
    const float run = length(d);
    if (run < 0.3f) return;
    const Vec3 t = d * (1.0f / run);
    const int bays = std::max(1, (int)std::lround(run / 2.8f)), bars = std::max(1, (int)std::lround(run / (float)bays / 0.27f));
    const float bay = run / (float)bays;
    for (int i = 0; i <= bays; ++i) {
        const Vec3 at = p + t * (bay * (float)i);
        Mesh& m = midAt(at, NySkin::Metal);
        box(m, at + kUp * (0.53f * h), Vec3(.045f, .53f * h, .045f), kIron);
        ball(m, at + kUp * (1.09f * h), Vec3(.075f, .085f, .075f), kIron, 2, 4);
        if (i == bays) break;
        for (float y : { 0.14f * h, (spears ? 0.86f : 0.97f) * h }) beam(m, at + kUp * y, at + t * bay + kUp * y, .022f, kIron);
        Mesh& s = tinyAt(at, NySkin::Metal);
        for (int k = 1; k < bars; ++k) {
            const Vec3 b0 = at + t * (bay * (float)k / (float)bars);
            const Vec3 b1 = b0 + kUp * ((spears && (k & 1) ? 1.04f : 0.97f) * h);
            for (int e = 0; e < 3; ++e) {                // three-sided: nobody can count them
                const Vec3 c0 = Vec3(std::sin(2.094f * (float)e), 0, std::cos(2.094f * (float)e)) * .012f, c1 = Vec3(std::sin(2.094f * (float)(e + 1)), 0, std::cos(2.094f * (float)(e + 1))) * .012f;
                facing(s, c0 + c1, b0 + c0, b0 + c1, b1 + c1, b1 + c0, kIron);
            }
        }
    }
    const Vec3 lo = minV(p, q), hi = maxV(p, q);
    out.solid((lo + hi) * 0.5f + kUp * (0.5f * h), Vec3(std::max(.5f * (hi.x - lo.x), .07f), 0.5f * h, std::max(.5f * (hi.z - lo.z), .07f)), Surface::Metal);
}

void Site::hedge(float a0, float a1, float w0, float w1, float h) {
    // Its leaves are NyGreen's. This is the dark inside of it, and what is seen from afar.
    const bool alongA = a1 - a0 > w1 - w0;
    const float run = alongA ? a1 - a0 : w1 - w0;
    const int n = std::max(1, (int)(run / 1.5f));
    const Vec3 mid = at(0.5f * (a0 + a1), 0.5f * (w0 + w1)), along = alongA ? Vec3(0.5f * run, 0, 0) : Vec3(0, 0, 0.5f * run);
    const float wide = alongA ? w1 - w0 : a1 - a0;
    const int rows = std::max(1, (int)std::ceil(wide / 1.5f));            // a whole bed of it is planted in rows
    for (int i = 0; i < rows; ++i) {
        const float half = 0.5f * wide / (float)rows, off = half * (float)(2 * i + 1) - 0.5f * wide;
        const Vec3 to = alongA ? Vec3(0, 0, off) : Vec3(off, 0, 0);
        out.hedges.push_back({ mid + to - along, mid + to + along, half, h });
    }
    constexpr float in = 0.13f;
    for (int i = 0; i < n; ++i) {
        const float s = run / (float)n, c = s * ((float)i + 0.5f), k = 0.9f + 0.2f * rnd();
        const Vec3 p = alongA ? at(a0 + c, 0.5f * (w0 + w1)) : at(0.5f * (a0 + a1), w0 + c);
        const Vec3 half3 = alongA ? Vec3(0.5f * s, 0.5f * (h - in - 0.12f), 0.5f * (w1 - w0) - in) : Vec3(0.5f * (a1 - a0) - in, 0.5f * (h - in - 0.12f), 0.5f * s);
        box(midAt(p, NySkin::Grass), p + kUp * (half3.y + 0.12f), half3, kLeaf * k * 1.8f);
    }
    solid(a0, a1, w0, w1, 0, h, Surface::Foliage);
}

// ================================ furniture ==================================
void Site::bench(const Vec3& p, const Vec3& dir) {
    const Face f(p, dir);
    Mesh& wood = tinyAt(p, NySkin::Wood);
    Mesh& iron = tinyAt(p, NySkin::Metal);
    for (int i = 0; i < 4; ++i) slab(wood, f, -.9f, .9f, .42f, .46f, -.22f + .13f * (float)i, -.12f + .13f * (float)i, kSlat);
    for (int i = 0; i < 3; ++i) {
        const float y = .56f + .13f * (float)i, d = -.27f - .03f * (float)i;
        block(wood, f.at(0, y, d), f.u * .9f, Vec3(0, .048f, 0) - f.n * .012f, f.n * .016f + Vec3(0, .004f, 0), kSlat);
    }
    for (float s : { -.78f, .78f }) {
        for (float d : { -.24f, .24f }) beam(iron, f.at(s, 0, d * 1.15f), f.at(s, .42f, d), .022f, kIron);
        beam(iron, f.at(s, .42f, -.25f), f.at(s, .92f, -.37f), .02f, kIron);
        beam(iron, f.at(s, .64f, -.29f), f.at(s, .64f, .24f), .022f, kIron);
        beam(iron, f.at(s, .42f, .24f), f.at(s, .64f, .24f), .018f, kIron);
    }
    solid(f, -.9f, .9f, 0, .46f, -.28f, .28f, Surface::Wood);
}

void Site::planter(const Vec3& p, float h2, float h, const Vec3& col, bool shrub) {
    Mesh& m = tinyAt(p, NySkin::Stone);
    const std::vector<Vec3> o = rect(p - Vec3(h2, 0, h2), p + Vec3(h2, 0, h2));
    sweep(m, o, true, p.y, { { -.05f, 0 }, { -.05f, .1f * h }, { -.10f, .16f * h }, { 0, .82f * h }, { .05f, .85f * h }, { .05f, h }, { -.12f, h }, { -.12f, .9f * h } }, col);
    lid(m, offset(o, true, -.12f), p.y + .9f * h, kSoil);
    if (shrub) {
        ball(tinyAt(p, NySkin::Grass), p + kUp * (h + .6f * h2), Vec3(.86f, .82f, .86f) * h2, kLeaf * 2.2f, 6, 9);
        for (int i = 0; i < 6; ++i) {
            const float a = TWO_PI * rnd(), k = h2 * (.45f + .3f * rnd());
            ball(tinyAt(p, NySkin::Grass), p + Vec3(std::sin(a) * k, h + .1f * h2 + .5f * h2 * rnd(), std::cos(a) * k), Vec3(.26f, .22f, .26f) * h2, kLeaf * (1.7f + rnd()), 4, 6);
        }
    }
    out.solid(p + kUp * (.5f * h), Vec3(h2, .5f * h, h2), Surface::Stone);
}

void Site::treePit(const Vec3& p, float height, float radius) {
    Mesh& m = tinyAt(p, NySkin::Metal);
    lid(tinyAt(p, NySkin::Stone), rect(p - Vec3(.85f, 0, .85f), p + Vec3(.85f, 0, .85f)), .045f, kSoil);
    for (int i = 0; i < 4; ++i) {                      // the iron grille round the trunk
        const float k = .32f + .15f * (float)i;
        sweep(m, rect(p - Vec3(k, 0, k), p + Vec3(k, 0, k)), true, .065f, { { .03f, 0 }, { -.03f, 0 } }, kIron);
    }
    tree(p, height, radius);
}

void Site::cafeTable(const Vec3& p, const Vec3& cloth, bool parasol) {
    Mesh& m = tinyAt(p, NySkin::Metal);
    lathe(m, p, { { .22f, 0 }, { .22f, .03f }, { .03f, .06f }, { .03f, .70f }, { .36f, .71f }, { .36f, .74f }, { 0, .745f } }, kIron * 1.6f, 12);
    const float turn = TWO_PI * rnd();
    for (int i = 0; i < 3; ++i) {
        const float a = turn + TWO_PI * (float)i / 3.0f;
        const Face f(p + Vec3(std::sin(a), 0, std::cos(a)) * .72f, Vec3(-std::sin(a), 0, -std::cos(a)));
        slab(m, f, -.2f, .2f, .43f, .46f, -.2f, .2f, cloth * .8f);
        slab(m, f, -.19f, .19f, .66f, .84f, -.22f, -.19f, cloth * .8f);
        panel(m, Face(f.o, -f.n), -.19f, .19f, .66f, .84f, .22f, cloth * .8f);
        for (float s : { -.18f, .18f }) {
            beam(m, f.at(s, 0, .2f), f.at(s, .43f, .17f), .011f, kIron);
            beam(m, f.at(s, 0, -.24f), f.at(s, .84f, -.2f), .011f, kIron);
        }
    }
    if (parasol) {
        Mesh& t = midAt(p, NySkin::Plaster);
        rod(midAt(p, NySkin::Wood), p + kUp * .7f, p + kUp * 2.55f, .022f, .022f, kSlat, 6);
        for (int i = 0; i < 8; ++i) {
            const float s = TWO_PI * (float)i / 8.0f, e = TWO_PI * (float)(i + 1) / 8.0f;
            const Vec3 a = p + Vec3(std::sin(s) * 1.35f, 2.08f, std::cos(s) * 1.35f), q = p + Vec3(std::sin(e) * 1.35f, 2.08f, std::cos(e) * 1.35f), top = p + kUp * 2.6f;
            const Vec3 col = i & 1 ? Vec3(.66f, .63f, .55f) : cloth, drop(0, -.16f, 0), n = (a + q) * .5f - p - kUp * 2.08f;
            tri(t, kUp, a, q, top, col);
            tri(t, -kUp, a, q, top, col * .6f);
            facing(t, n, a, q, q + drop, a + drop, col);
            facing(t, -n, a, q, q + drop, a + drop, col * .6f);
        }
    }
    out.solid(p + kUp * .37f, Vec3(.4f, .37f, .4f), Surface::ThinMetal);
}

void Site::lampPost(const Vec3& p, float h, int globes) {
    Mesh& m = midAt(p, NySkin::Metal);
    lathe(m, p, { { .24f, 0 }, { .24f, .12f }, { .17f, .2f }, { .15f, .55f }, { .19f, .62f }, { .08f, .74f }, { .065f, h * .6f }, { .085f, h * .61f }, { .05f, h * .64f }, { .045f, h - .1f }, { .13f, h - .03f }, { 0, h } }, kIron, 8);
    auto globe = [&](const Vec3& q) {
        lathe(m, q - kUp * .1f, { { .04f, 0 }, { .13f, .08f }, { .13f, .12f } }, kIron, 8);
        ball(mid.at(p).glow, q + kUp * .20f, Vec3(.19f, .21f, .19f), kLampWarm, 5, 8);
        lathe(m, q + kUp * .38f, { { .09f, 0 }, { .05f, .06f }, { 0, .15f } }, kIron, 6);
    };
    globe(p + kUp * h);
    for (int i = 0; i + 1 < globes; ++i) {
        const float a = TWO_PI * (float)i / (float)(globes - 1) + .5f * PI;
        const Vec3 d(std::sin(a), 0, std::cos(a)), q = p + d * .55f + kUp * (h - .5f);
        rod(m, p + kUp * (h - .75f), p + d * .4f + kUp * (h - .82f), .03f, .025f, kIron, 6);
        rod(m, p + d * .4f + kUp * (h - .82f), q, .025f, .025f, kIron, 6);
        globe(q);
    }
    light(p + kUp * (h + .2f), 190.0f + 40.0f * (float)globes, 18.0f);
    out.solid(p + kUp * (.5f * h), Vec3(.12f, .5f * h, .12f), Surface::Metal);
}

void Site::wallLantern(const Face& f, float u, float y, float d, float k, bool lit) {
    const Vec3 c = f.at(u, y, d + .42f * k);
    Mesh& m = midAt(c, NySkin::Metal);
    rod(m, f.at(u, y - .5f * k, d), c - kUp * (.36f * k), .03f * k, .03f * k, kIron, 6);
    rod(m, f.at(u, y + .1f * k, d), c - kUp * (.36f * k), .02f * k, .02f * k, kIron, 6);
    lathe(m, c, { { .05f * k, -.4f * k }, { .15f * k, -.3f * k }, { .15f * k, -.26f * k } }, kIron, 6);
    lathe(mid.at(c).glow, c, { { .12f * k, -.26f * k }, { .17f * k, .2f * k } }, kLampWarm, 6);
    lathe(m, c, { { .22f * k, .2f * k }, { .20f * k, .25f * k }, { .07f * k, .42f * k }, { .07f * k, .48f * k }, { 0, .58f * k } }, kIron, 6);
    if (lit) light(c, 170.0f, 15.0f);
}

void Site::bollards(const Vec3& p, const Vec3& q, float pitch) {
    const float run = length(q - p);
    const int n = std::max(1, (int)std::lround(run / pitch));
    for (int i = 0; i <= n; ++i) {
        const Vec3 c = lerp(p, q, (float)i / (float)n);
        lathe(tinyAt(c, NySkin::Ironwork), c, { { .13f, 0 }, { .13f, .08f }, { .085f, .14f }, { .085f, .72f }, { .11f, .76f }, { .11f, .8f }, { 0, .92f } }, kIron, 6);
        out.solid(c + kUp * .45f, Vec3(.1f, .45f, .1f), Surface::Metal);
    }
}

void Site::flag(const Vec3& base, float h, const Vec3& a, const Vec3& c) {
    Mesh& m = midAt(base, NySkin::Metal);
    rod(m, base, base + kUp * h, .07f, .035f, Vec3(.55f, .55f, .53f), 8);
    ball(m, base + kUp * (h + .07f), Vec3(.1f, .1f, .1f), Vec3(.5f, .38f, .12f), 4, 8);
    // Three bands in a light wind: the cloth is a run of leaning strips.
    Mesh& t = midAt(base, NySkin::Plaster);
    const float wide = .30f * h, high = .17f * h, y = h - .02f * h - high;
    const int n = 7;
    auto at3 = [&](int i, float v) {
        const float x = (float)i / (float)n;
        return base + Vec3(x * wide, y + v * high - .18f * high * x, std::sin(x * 6.0f) * .055f * h * x + .02f * h * x);
    };
    for (int i = 0; i < n; ++i)
        for (int k = 0; k < 3; ++k) {
            const float v0 = (float)k / 3.0f, v1 = (float)(k + 1) / 3.0f;
            const Vec3 col = k == 1 ? c : a;
            facing(t, kNorth, at3(i, v0), at3(i + 1, v0), at3(i + 1, v1), at3(i, v1), col);
            facing(t, kSouth, at3(i, v0), at3(i + 1, v0), at3(i + 1, v1), at3(i, v1), col);
        }
}

void Site::awning(const Face& f, float u0, float u1, float y, float drop, float reach, const Vec3& a, const Vec3& c) {
    Mesh& m = midAt(f.at(.5f * (u0 + u1), y), NySkin::Plaster);
    const int n = std::max(2, (int)std::lround((u1 - u0) / .45f));
    for (int i = 0; i < n; ++i) {
        const float s = lerpf(u0, u1, (float)i / (float)n), e = lerpf(u0, u1, (float)(i + 1) / (float)n);
        const Vec3 col = i & 1 ? c : a, p0 = f.at(s, y, .03f), p1 = f.at(e, y, .03f), q0 = f.at(s, y - drop, reach), q1 = f.at(e, y - drop, reach), v(0, -.22f, 0);
        facing(m, kUp, p0, p1, q1, q0, col);
        facing(m, -kUp, p0, p1, q1, q0, col * .55f);
        facing(m, f.n, q0, q1, q1 + v, q0 + v, col);
        facing(m, -f.n, q0, q1, q1 + v, q0 + v, col * .55f);
    }
    Mesh& iron = midAt(f.at(.5f * (u0 + u1), y), NySkin::Metal);
    for (float u : { u0 + .05f, u1 - .05f }) beam(iron, f.at(u, y - drop - .25f, .02f), f.at(u, y - drop, reach - .03f), .014f, kIron);
}

void Site::kiosk(const Vec3& p, const Vec3& dir, const char* sign, const Vec3& col) {
    // A stand 3.2 m wide with a counter open to the front and a hipped copper roof.
    const Face f(p, dir);
    Mesh& wood = midAt(p, NySkin::Wood);
    Mesh& metal = midAt(p, NySkin::Metal);
    Mesh& plain = midAt(p, NySkin::Plaster);
    const std::vector<Vec3> plan{ f.at(-1.6f, 0, 1.0f), f.at(1.6f, 0, 1.0f), f.at(1.6f, 0, -1.0f), f.at(-1.6f, 0, -1.0f) };
    sweep(wood, plan, true, 0, { { .05f, 0 }, { .05f, .16f }, { 0, .2f }, { 0, 1.02f } }, col);
    for (int k = 0; k < 4; ++k) box(wood, plan[(size_t)k] * .97f + Vec3(p.x, 0, p.z) * .03f + kUp * 1.72f, Vec3(.07f, .72f, .07f), col);
    slab(wood, f, -1.68f, 1.68f, 1.02f, 1.08f, -.3f, 1.25f, kSlat);
    // Behind the counter: the back wall with shelves and what is on them.
    const Face rear(p, -f.n);
    panel(wood, rear, -1.6f, 1.6f, 1.02f, 2.42f, 1.0f, col);
    panel(plain, f, -1.55f, 1.55f, 1.02f, 2.42f, -.95f, Vec3(.40f, .34f, .24f));
    for (const Vec3& s : { f.u, -f.u }) {
        const Face side(p, s);
        panel(metal, side, -.93f, .93f, 1.05f, 2.4f, 1.55f, kGlass);
        panel(plain, Face(p, -s), -.93f, .93f, 1.05f, 2.4f, -1.52f, Vec3(.40f, .34f, .24f));
    }
    Mesh& goods = tinyAt(p, NySkin::Plaster);
    for (int row = 0; row < 3; ++row) {
        const float y = 1.25f + .36f * (float)row;
        slab(wood, f, -1.5f, 1.5f, y, y + .03f, -.93f, -.68f, kSlat);
        for (int i = 0; i < 11; ++i) {
            const float u = -1.38f + .276f * (float)i, h = .13f + .12f * rnd();
            slab(goods, f, u - .1f, u + .1f, y + .03f, y + .03f + h, -.9f, -.74f, Vec3(.2f + .5f * rnd(), .15f + .4f * rnd(), .1f + .35f * rnd()));
        }
    }
    sweep(wood, plan, true, 2.42f, { { 0, 0 }, { .10f, .06f }, { .10f, .46f }, { .3f, .56f }, { .3f, .64f } }, col);
    const std::vector<Vec3> eave = offset(plan, true, .3f);
    const Vec3 r0 = f.at(-.75f, 3.55f, 0), r1 = f.at(.75f, 3.55f, 0), e(0, 3.06f, 0);
    facing(metal, f.n + kUp, eave[0] + e, eave[1] + e, r1, r0, kVerdigris);
    facing(metal, kUp - f.n, eave[2] + e, eave[3] + e, r0, r1, kVerdigris);
    tri(metal, f.u + kUp, eave[1] + e, eave[2] + e, r1, kVerdigris);
    tri(metal, kUp - f.u, eave[3] + e, eave[0] + e, r0, kVerdigris);
    beam(metal, r0, r1, .05f, kVerdigris * .8f);
    facing(plain, -kUp, plan[0] + kUp * 2.44f, plan[1] + kUp * 2.44f, plan[2] + kUp * 2.44f, plan[3] + kUp * 2.44f, Vec3(.40f, .34f, .24f));
    const float h = std::min(.30f, .30f * 2.9f / std::max(textWidth(sign, .30f), .1f));
    text(plain, f, 0, 2.70f - .5f * h, h, sign, Vec3(.75f, .70f, .55f), .10f, .14f);
    text(plain, rear, 0, 2.70f - .5f * h, h, sign, Vec3(.75f, .70f, .55f), 1.10f, 1.14f);
    box(mid.at(p).glow, f.at(0, 2.38f, .2f), Vec3(.35f, .03f, .35f), kLampWarm);
    light(f.at(0, 2.45f, 1.35f), 120.0f, 10.0f);
    solid(f, -1.6f, 1.6f, 0, 3.0f, -1.0f, 1.15f, Surface::Wood);
}

void Site::statue(const Vec3& p, const Vec3& dir, float plinth, float h, Pose pose, const Vec3& metal, const char* words) {
    const Face f(p, dir);
    const float k = .26f * h + .12f;
    Mesh& s = midAt(p, NySkin::Stone);
    const std::vector<Vec3> plan{ f.at(-k, 0, k), f.at(k, 0, k), f.at(k, 0, -k), f.at(-k, 0, -k) };
    sweep(s, plan, true, 0, { { .9f, 0 }, { .9f, .18f }, { .55f, .18f }, { .55f, .36f }, { .24f, .36f }, { .24f, .30f * plinth }, { .05f, .36f * plinth }, { 0, .38f * plinth },
                              { 0, .88f * plinth }, { .16f, .93f * plinth }, { .18f, plinth }, { -.08f, plinth + .03f } }, kGranite * 1.2f);
    lid(s, offset(plan, true, -.08f), plinth + .03f, kGranite * 1.2f);
    figure(midAt(p, NySkin::Metal), p + kUp * (plinth + .03f), dir, h, metal, pose);
    if (words) {
        const float size = std::min(.26f, .26f * 1.8f * k / std::max(textWidth(words, .26f), .1f));
        text(tinyAt(p, NySkin::Metal), f, 0, .62f * plinth, size, words, Vec3(.42f, .30f, .12f), k, k + .025f);
    }
    out.solid(p + kUp * (.15f * plinth), Vec3(k + .5f, .15f * plinth, k + .5f), Surface::Stone);
    out.solid(p + kUp * (.5f * (plinth + h)), Vec3(k, .5f * (plinth + h), k), Surface::Stone);
}

void Site::basin(const Vec3& p, float r, int tiers, const Vec3& col) {
    Mesh& m = midAt(p, NySkin::Stone);
    lathe(m, p, { { r + .12f, 0 }, { r + .12f, .10f }, { r, .16f }, { r - .04f, .42f }, { r + .10f, .48f }, { r + .10f, .58f }, { r - .32f, .58f }, { r - .32f, .2f } }, col, 28);
    Mesh& w = midAt(p, NySkin::Metal);
    lathe(w, p, { { r - .31f, .44f }, { 0, .441f } }, kWaterTint, 24);
    Mesh& jet = tinyAt(p, NySkin::Plaster);
    const Vec3 foam(.62f, .70f, .72f);
    float y = .44f, q = r * .13f;
    for (int i = 0; i < tiers; ++i) {
        const float bowl = r * (.48f - .2f * (float)i), up = .95f - .15f * (float)i;
        lathe(m, p + kUp * y, { { q * 1.5f, 0 }, { q * 1.4f, .12f }, { q * .8f, .3f }, { q, .6f * up }, { q * .7f, up }, { bowl * .7f, up + .16f }, { bowl, up + .30f }, { bowl, up + .36f }, { bowl * .9f, up + .36f }, { bowl * .8f, up + .25f } }, col, 18);
        lathe(w, p + kUp * (y + up + .30f), { { bowl * .88f, 0 }, { 0, .001f } }, kWaterTint, 16);
        // What spills over the lip of a bowl falls in threads.
        for (int k = 0; k < 14; ++k) {
            const float a = TWO_PI * ((float)k + .5f * (float)i) / 14.0f;
            const Vec3 d(std::sin(a), 0, std::cos(a)), lip = p + d * bowl + kUp * (y + up + .34f), low = p + d * (bowl + .16f) + kUp * (i ? y + .1f : .44f);
            rod(jet, lip, low, .010f, .022f, foam, 4);
        }
        y += up + .3f;
        q *= .7f;
    }
    if (!tiers)
        for (int k = 0; k < 9; ++k) {                  // a ring of jets that arch inwards, and one tall one
            const float a = TWO_PI * (float)k / 8.0f, high = k == 8 ? 2.6f : 1.3f;
            const Vec3 d = k == 8 ? Vec3(.02f, 0, 0) : Vec3(std::sin(a), 0, std::cos(a)) * (.72f * r);
            Vec3 last = p + d + kUp * .44f;
            for (int j = 1; j <= 5; ++j) {
                const float t = (float)j / 5.0f;
                const Vec3 to = p + d * (1.0f - .62f * t) + kUp * (.44f + high * 4.0f * t * (1 - t) * (k == 8 ? .5f : 1.0f) + (k == 8 ? high * t * (1 - t) * 2.0f : 0.0f));
                rod(jet, last, to, .03f - .003f * (float)j, .027f - .003f * (float)j, foam, 5);
                last = to;
            }
        }
    else rod(jet, p + kUp * y, p + kUp * (y + .6f), .04f, .015f, foam, 6);
    // Two crossed boxes follow a round rim closely enough to sit on.
    out.solid(p + kUp * .29f, Vec3(r, .29f, r * .55f), Surface::Stone);
    out.solid(p + kUp * .29f, Vec3(r * .55f, .29f, r), Surface::Stone);
}

void Site::cycleRack(const Vec3& p, const Vec3& dir, int hoops) {
    const Face f(p, dir);
    Mesh& m = tinyAt(p, NySkin::Metal);
    for (int i = 0; i < hoops; ++i) {
        const Vec3 c = f.at((float)i - .5f * (float)(hoops - 1), 0);
        Vec3 last = c - f.n * .32f;
        for (int k = 0; k <= 6; ++k) {
            const float a = PI * (float)k / 6.0f;
            const Vec3 to = c - f.n * (std::cos(a) * .32f) + kUp * (.55f + std::sin(a) * .28f);
            beam(m, last, to, .022f, Vec3(.35f, .36f, .37f));
            last = to;
        }
        rod(m, last, c + f.n * .32f, .025f, .025f, Vec3(.35f, .36f, .37f), 6);
        // Some have a bicycle on them.
        if (rnd() < .45f) continue;
        const Vec3 side = c + f.u * .12f, frame(.15f + .5f * rnd(), .1f + .3f * rnd(), .1f + .4f * rnd());
        const Face w(side, f.u);
        for (float s : { -.52f, .52f }) {
            ring(m, w, s, .34f, .30f, .34f, -.018f, .018f, kIron * .6f, 11, false);
            const Face back(side, -f.u);
            ring(m, back, -s, .34f, .30f, .34f, -.018f, .018f, kIron * .6f, 11, false);
            for (int k = 0; k < 4; ++k) bar(m, w, s, .34f, s + std::sin((float)k * 1.571f) * .3f, .34f + std::cos((float)k * 1.571f) * .3f, .004f, -.004f, .004f, Vec3(.5f, .5f, .5f));
        }
        const float x[8][4] = { { -.52f, .34f, -.05f, .28f }, { -.52f, .34f, -.18f, .80f }, { -.05f, .28f, -.20f, .92f }, { -.18f, .80f, .38f, .84f }, { -.05f, .28f, .40f, .76f }, { .52f, .34f, .37f, .98f }, { -.30f, .93f, -.08f, .95f }, { .30f, 1.0f, .46f, 1.0f } };
        for (int k = 0; k < 8; ++k) rod(m, w.at(x[k][0], x[k][1]), w.at(x[k][2], x[k][3]), k > 5 ? .035f : .016f, k > 5 ? .02f : .016f, k > 5 ? kIron : frame, 5);
    }
    solid(f, -.5f * (float)hoops, .5f * (float)hoops, 0, .8f, -.32f, .32f, Surface::Metal);
}

} // namespace nyb
} // namespace pm
