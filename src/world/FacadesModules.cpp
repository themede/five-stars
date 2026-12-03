// =============================================================================
//  FacadesModules.cpp - the parts that go into and round an opening: windows,
//  sills, lintels, arches, shutters, air conditioners, doors. The rest of the
//  library is FacadesModules2.cpp.
// =============================================================================
#include "FacadesMesh.h"

namespace pm {
namespace facademesh {

constexpr float kReveal = 0.19f;       // wall plane to the window's outer frame
const FMat kTrim = FMat::Trim;

// The returns of an opening, shaded towards the frame.
void reveal(B& b, bool top, FMat mat, FTint tint, float deep) {
    b.use(mat, tint); b.grain = Vec3(0, 0, 0);
    const A z0 = C(0), z1 = C(-deep);
    b.face(P3{ L(), L(), z0 }, P3{ L(), L(), z1 }, P3{ L(), R(), z1 }, P3{ L(), R(), z0 }, Vec3(1, 0, 0), 1, .62f, .55f, .9f);
    b.face(P3{ R(), L(), z0 }, P3{ R(), L(), z1 }, P3{ R(), R(), z1 }, P3{ R(), R(), z0 }, Vec3(-1, 0, 0), 1, .62f, .55f, .9f);
    if (top) b.face(P3{ L(), R(), z0 }, P3{ R(), R(), z0 }, P3{ R(), R(), z1 }, P3{ L(), R(), z1 }, Vec3(0, -1, 0), .8f, .8f, .5f, .5f);
}

// One sash: four members, glass, muntins. y0/y1 anchored, z is its back.
static void sash(B& b, A x0, A x1, A y0, A y1, float z, float st, float rb, float rt,
                 int cols, int rows, uint8_t gf, float ex) {
    const float d = 0.040f, bv = 0.005f;
    const A zb = C(z), zf = C(z + d);
    b.use(FMat::WoodPaint, FTint::Frame);
    b.grain = gy;
    b.box(x0, x0 + st, y0, y1, zb, zf, bv, b.lod == 2 ? PZ : (PZ | PX | NX));
    b.box(x1 - st, x1, y0, y1, zb, zf, bv, b.lod == 2 ? PZ : (PZ | PX | NX));
    b.grain = gx;
    b.box(x0 + st, x1 - st, y0, y0 + rb, zb, zf, bv, b.lod == 2 ? PZ : (PZ | PY | NY));
    b.box(x0 + st, x1 - st, y1 - rt, y1, zb, zf, bv, b.lod == 2 ? PZ : (PZ | PY | NY));
    const A gx0 = x0 + st, gx1 = x1 - st, gy0 = y0 + rb, gy1 = y1 - rt;
    auto mid = [](A a, A c, float t) { return A{ a.a + (c.a - a.a) * t, a.o + (c.o - a.o) * t }; };
    if (b.lod < 2) {
        const float mw = 0.011f;
        b.grain = gy;
        for (int i = 1; i < cols; ++i) {
            const A x = mid(gx0, gx1, (float)i / cols);
            b.box(x - mw, x + mw, gy0, gy1, C(z + .006f), C(z + d - .004f), .004f, PZ | PX | NX);
        }
        b.grain = gx;
        for (int i = 1; i < rows; ++i) {
            const A y = mid(gy0, gy1, (float)i / rows);
            b.box(gx0, gx1, y - mw, y + mw, C(z + .006f), C(z + d - .005f), .004f, PZ | PY | NY);
        }
        for (int j = 0; j < rows; ++j) for (int i = 0; i < cols; ++i)
            b.glass(mid(gx0, gx1, (float)i / cols), mid(gx0, gx1, (float)(i + 1) / cols),
                    mid(gy0, gy1, (float)j / rows), mid(gy0, gy1, (float)(j + 1) / rows),
                    C(z + .018f), gf, rnd(i + j * 7, (int)(ex * 97) + 300) * 2 - 1);
    } else {
        b.glass(gx0, gx1, gy0, gy1, C(z + .018f), gf, ex);
    }
}

static void doubleHung(B& b, int cols, int rows, int colsLow, int rowsLow, uint8_t gf = FF_Curtain) {
    b.nom = Vec3(0.55f, 0.95f, 1);
    reveal(b, true, FMat::Wall, FTint::Wall, kReveal);
    const float fw = 0.052f, r = kReveal;
    b.use(FMat::WoodPaint, FTint::Frame);
    if (b.lod < 2) {                      // blind stop and brick mould
        b.grain = gy;
        b.box(L(), L(fw), L(), R(), C(-r - .10f), C(-r + .050f), .006f, PZ | PX);
        b.box(R(-fw), R(), L(), R(), C(-r - .10f), C(-r + .050f), .006f, PZ | NX);
        b.box(L(), L(.024f), L(), R(), C(-r), C(-r + .085f), .010f, PZ | PX);
        b.box(R(-.024f), R(), L(), R(), C(-r), C(-r + .085f), .010f, PZ | NX);
        b.grain = gx;
        b.box(L(fw), R(-fw), R(-fw), R(), C(-r - .10f), C(-r + .050f), .006f, PZ | NY);
        b.box(L(.024f), R(-.024f), R(-.024f), R(), C(-r), C(-r + .085f), .010f, PZ | NY);
        b.box(L(0), R(0), L(0), L(.045f), C(-r - .10f), C(-r + .075f), .010f, PZ | PY);
    } else {
        b.grain = gy;
        b.box(L(), L(fw), L(), R(), C(-r), C(-r + .050f), 0, PZ);
        b.box(R(-fw), R(), L(), R(), C(-r), C(-r + .050f), 0, PZ);
        b.grain = gx;
        b.box(L(fw), R(-fw), R(-fw), R(), C(-r), C(-r + .050f), 0, PZ);
        b.box(L(fw), R(-fw), L(), L(.05f), C(-r), C(-r + .050f), 0, PZ);
    }
    const A x0 = L(fw), x1 = R(-fw);
    sash(b, x0, x1, C(-.018f), R(-fw), -r - .012f, .046f, .036f, .050f, cols, rows, gf, .37f);
    sash(b, x0, x1, L(.045f), C(.018f), -r - .056f, .046f, .078f, .036f, colsLow, rowsLow, gf, -.53f);
    if (b.lod == 0) {                     // the latch and two lifts
        b.use(FMat::Metal, FTint::Brass); b.grain = gx;
        b.box(C(-.03f), C(.03f), C(.018f), C(.032f), C(-r - .05f), C(-r - .02f), .003f);
        for (float x : { -.18f, .18f })
            b.box(C(x - .02f), C(x + .02f), L(.085f), L(.10f), C(-r - .020f), C(-r - .004f), .003f);
    }
}

// A stone-mullioned institutional window, steel lights.
static void winCross(B& b) {
    b.nom = Vec3(.9f, 1.2f, 1);
    reveal(b, true, kTrim, FTint::Trim, kReveal);
    const float r = kReveal;
    b.use(FMat::Metal, FTint::Frame);
    b.grain = gy;
    b.box(L(), L(.05f), L(), R(), C(-r - .04f), C(-r + .03f), .006f, PZ | PX);
    b.box(R(-.05f), R(), L(), R(), C(-r - .04f), C(-r + .03f), .006f, PZ | NX);
    b.grain = gx;
    b.box(L(.05f), R(-.05f), R(-.05f), R(), C(-r - .04f), C(-r + .03f), .006f, PZ | NY);
    b.box(L(.05f), R(-.05f), L(), L(.06f), C(-r - .04f), C(-r + .04f), .006f, PZ | PY);
    b.box(L(.05f), R(-.05f), F(.36f, -.028f), F(.36f, .028f), C(-r - .04f), C(-r + .03f), .006f, PZ | PY | NY);
    b.grain = gy;
    for (float a : { -.34f, .34f })
        b.box(F(a, -.022f), F(a, .022f), L(.06f), R(-.05f), C(-r - .04f), C(-r + .025f), .005f, b.lod == 2 ? PZ : (PZ | PX | NX));
    if (b.lod < 2) {
        b.grain = gx;
        for (float a : { -.40f, -.02f, .70f })
            b.box(L(.05f), R(-.05f), F(a, -.011f), F(a, .011f), C(-r - .03f), C(-r + .010f), .003f, PZ | PY | NY);
    }
    for (int i = 0; i < 3; ++i) {
        const A x0 = i == 0 ? L(.05f) : F(-.34f + .68f * (i - 1), .022f);
        const A x1 = i == 2 ? R(-.05f) : F(-.34f + .68f * i, -.022f);
        b.glass(x0, x1, L(.06f), F(.36f, -.028f), C(-r - .01f), FF_Curtain, rnd(i, 1) * 2 - 1);
        b.glass(x0, x1, F(.36f, .028f), R(-.05f), C(-r - .01f), FF_Curtain, rnd(i, 2) * 2 - 1);
    }
}
static void winSmall(B& b) {              // basement and bathroom lights
    b.nom = Vec3(.35f, .3f, 1);
    const float r = .12f;
    reveal(b, true, FMat::Side, FTint::Side, r);
    b.use(FMat::WoodPaint, FTint::Frame);
    b.grain = gy;
    b.box(L(), L(.045f), L(), R(), C(-r - .04f), C(-r + .03f), .005f, PZ | PX);
    b.box(R(-.045f), R(), L(), R(), C(-r - .04f), C(-r + .03f), .005f, PZ | NX);
    b.grain = gx;
    b.box(L(.045f), R(-.045f), L(), L(.05f), C(-r - .04f), C(-r + .03f), .005f, PZ | PY);
    b.box(L(.045f), R(-.045f), R(-.045f), R(), C(-r - .04f), C(-r + .03f), .005f, PZ | NY);
    b.grain = gy;
    b.box(C(-.015f), C(.015f), L(.05f), R(-.045f), C(-r - .04f), C(-r + .02f), .004f, PZ | PX | NX);
    b.glass(L(.045f), R(-.045f), L(.05f), R(-.045f), C(-r - .015f), FF_Through | FF_Curtain, .3f);
    b.use(FMat::Side, FTint::Side);
    b.grain = gx;
    b.face(P3{ L(), L(), C(0) }, P3{ R(), L(), C(0) }, P3{ R(), L(), C(-r) }, P3{ L(), L(), C(-r) }, gy, 1, 1, .6f, .6f);
}

// ------------------------------------------------------------------ stone ---
static void sill(B& b, bool corbels) {
    b.nom = Vec3(0.55f, 1, 1);
    b.use(kTrim, FTint::Trim); b.grain = gx;
    b.face(P3{ L(), C(0), C(0) }, P3{ R(), C(0), C(0) }, P3{ R(), C(.028f), C(-kReveal) }, P3{ L(), C(.028f), C(-kReveal) },
           normalize(Vec3(0, 1, .14f)), 1, 1, .6f, .6f);
    b.wx0 = 0.0f;
    if (b.lod == 0)
        b.profX({ { 0, .0f }, { .052f, -.010f }, { .062f, -.014f }, { .068f, -.024f }, { .068f, -.092f }, { .062f, -.104f },
                  { .050f, -.108f }, { .040f, -.108f }, { .036f, -.100f }, { .028f, -.108f }, { 0, -.110f } },
                L(-.085f), R(.085f), C(0), C(0));
    else
        b.profX({ { 0, .0f }, { .066f, -.012f }, { .066f, -.104f }, { 0, -.108f } }, L(-.085f), R(.085f), C(0), C(0), 0, 0, 0.99f);
    if (corbels && b.lod < 2)
        for (int s = -1; s <= 1; s += 2) {
            const A x = s < 0 ? L(.03f) : R(-.03f);
            b.profX({ { 0, 0 }, { .056f, 0 }, { .056f, -.030f }, { .050f, -.050f }, { .034f, -.078f }, { .020f, -.112f }, { .014f, -.140f }, { 0, -.150f } },
                    x - .055f, x + .055f, C(-.108f), C(0));
        }
    b.wx0 = -1;
}

std::vector<PP> consoleProfile(float h, float d) {      // an S bracket
    std::vector<PP> p;
    p.push_back({ 0, 0 }); p.push_back({ d, 0 });
    p.push_back({ d, -h * .07f });
    const int n = 12;
    for (int i = 0; i <= n; ++i) {
        const float t = (float)i / n;
        const float z = d * (0.16f + 0.80f * (0.5f + 0.5f * std::cos(PI * std::min(1.0f, t * 1.08f))) + 0.055f * std::sin(TWO_PI * t));
        p.push_back({ z, -h * (.09f + .86f * t) });
    }
    p.push_back({ d * .10f, -h * .985f }); p.push_back({ 0, -h });
    return p;
}
static std::vector<PP> console(const B& b, float h, float d) {
    if (b.lod == 0) return consoleProfile(h, d);
    return { { 0, 0 }, { d, 0 }, { d, -h * .22f }, { d * .5f, -h * .5f }, { d * .22f, -h * .85f }, { 0, -h } };
}

static void lintelSlab(B& b) {
    b.nom = Vec3(0.55f, 1, 1); b.use(kTrim, FTint::Trim); b.grain = gx;
    b.box(L(-.13f), R(.13f), C(0), C(.235f), C(0), C(.028f), .012f, NOBACK);
    if (b.lod < 2)
        b.profX({ { 0, .062f }, { .062f, .052f }, { .066f, .030f }, { .052f, .022f }, { .040f, .0f }, { 0, 0 } },
                L(-.13f), R(.13f), C(.215f), C(0), 1, 1);
}
static void lintelHood(B& b) {
    b.nom = Vec3(0.55f, 1, 1); b.use(kTrim, FTint::Trim); b.grain = gx;
    b.box(L(-.10f), R(.10f), C(0), C(.20f), C(0), C(.030f), .008f, NOBACK);
    const std::vector<PP> crown = b.lod == 2
        ? std::vector<PP>{ { 0, .15f }, { .17f, .12f }, { .17f, .07f }, { .03f, 0 } }
        : std::vector<PP>{ { 0, .165f }, { .150f, .140f }, { .168f, .134f }, { .172f, .112f }, { .160f, .104f }, { .146f, .098f },
                           { .140f, .060f }, { .126f, .056f }, { .100f, .050f }, { .078f, .036f }, { .064f, .016f }, { .050f, .010f }, { .030f, 0 } };
    b.wx0 = 0; b.profX(crown, L(-.12f), R(.12f), C(.20f), C(0), 1, 1); b.wx0 = -1;
    if (b.lod < 2) {
        const std::vector<PP> con = console(b, .30f, .125f);
        for (int s = -1; s <= 1; s += 2) {
            const A x = s < 0 ? L(-.055f) : R(.055f);
            b.profX(con, x - .060f, x + .060f, C(.215f), C(0), 0, 0, .7f);
        }
        b.box(C(-.10f), C(.10f), C(.055f), C(.145f), C(.030f), C(.044f), .008f, NOBACK);
    }
}
static void lintelPediment(B& b) {
    b.nom = Vec3(0.55f, 1, 1); b.use(kTrim, FTint::Trim); b.grain = gx;
    b.box(L(-.08f), R(.08f), C(0), C(.17f), C(0), C(.028f), .008f, NOBACK);
    b.profX({ { 0, .085f }, { .15f, .075f }, { .155f, .045f }, { .120f, .035f }, { .085f, .02f }, { .03f, 0 } }, L(-.12f), R(.12f), C(.17f), C(0), 1, 1);
    const float rise = .30f, y0 = .255f;
    for (int s = -1; s <= 1; s += 2) {                  // raking cornice
        const float sx = (float)s;
        const A e = s < 0 ? L(-.28f) : R(.28f);
        auto P = [&](bool out, float y, float z) { return out ? P3{ e, C(y0 + y), C(z) } : P3{ C(0), C(y0 + rise + y), C(z) }; };
        b.poly(P(true, .10f, 0), P(false, .10f, 0), P(false, .10f, .17f), P(true, .10f, .17f), Vec3(0.42f * sx, .9f, 0));
        b.poly(P(true, .05f, .17f), P(false, .05f, .17f), P(false, .10f, .17f), P(true, .10f, .17f), Vec3(0, 0, 1));
        b.poly(P(true, .05f, .17f), P(false, .05f, .17f), P(false, 0.0f, .10f), P(true, 0.0f, .10f), Vec3(0, -.5f, .8f));
        b.poly(P(true, 0, .10f), P(false, 0, .10f), P(false, -.02f, .03f), P(true, -.02f, .03f), Vec3(0, -1, .1f));
        b.poly(P(true, 0, 0), P(true, 0, .10f), P(true, .10f, .17f), P(true, .10f, 0), Vec3(sx, 0, 0));
        b.face(P3{ C(0), C(y0), C(.03f) }, P3{ e, C(y0), C(.03f) }, P3{ C(0), C(y0 + rise), C(.03f) }, P3{ C(0), C(y0 + rise), C(.03f) }, Vec3(0, 0, 1), .75f, .6f, .6f, .6f);
    }
    if (b.lod < 2) {
        const std::vector<PP> con = console(b, .26f, .11f);
        for (int s = -1; s <= 1; s += 2) {
            const A x = s < 0 ? L(-.05f) : R(.05f);
            b.profX(con, x - .055f, x + .055f, C(.18f), C(0), 0, 0, .7f);
        }
    }
}
// A splayed flat arch of rubbed brick with a stone key.
static void lintelJack(B& b) {
    b.nom = Vec3(0.55f, 1, 1);
    const int n = b.lod == 2 ? 1 : 15;
    const float h = .25f, sp = .13f, g = b.lod == 0 ? .0035f : .002f, pz = .010f;
    for (int i = 0; i < n; ++i) {
        const bool key = n > 1 && i == n / 2;
        b.use(key ? kTrim : FMat::Brownstone, key ? FTint::Trim : FTint::Wall);
        b.extra = rnd(i, 5) * 2 - 1; b.ao = key ? 1.0f : .86f + .14f * rnd(i, 9);
        auto X = [&](float t, float y, float in) { const float a = -1 + 2 * t; return A{ a, a * sp * (y / h) + in }; };
        float t0 = (float)i / n, t1 = (float)(i + 1) / n;
        const float z = key ? pz + .020f : pz, y1 = key ? h + .03f : h, y0 = key ? -.012f : 0.0f;
        if (key) { t0 -= .012f; t1 += .012f; }
        const P3 p{ X(t0, y0, g), C(y0), C(z) }, c{ X(t1, y0, -g), C(y0), C(z) }, d{ X(t1, y1, -g), C(y1), C(z) }, e{ X(t0, y1, g), C(y1), C(z) };
        b.face(p, c, d, e, Vec3(0, 0, 1));
        if (b.lod < 2) {
            auto bk = [](P3 q) { q.z.o = -.004f; return q; };
            b.poly(p, e, bk(e), bk(p), Vec3(-1, 0, 0)); b.poly(c, d, bk(d), bk(c), Vec3(1, 0, 0));
            b.poly(e, d, bk(d), bk(e), Vec3(0, 1, 0)); b.poly(p, c, bk(c), bk(p), Vec3(0, -1, 0));
        }
    }
    b.extra = 0; b.ao = 1;
    if (b.lod < 2) {                      // the bed it is set in
        b.use(FMat::Cement, FTint::Grey);
        b.face(P3{ L(), C(0), C(.002f) }, P3{ R(), C(0), C(.002f) }, P3{ R(sp), C(h), C(.002f) }, P3{ L(-sp), C(h), C(.002f) }, Vec3(0, 0, 1), .7f, .7f, .7f, .7f);
    }
}
// An arch over a rectangular hole: the spandrels that make the hole round, its
// soffit, and a ring of voussoirs. half.x == half.y == the half width. k is the
// rise in half widths; the crown touches y = 0, the hole's own top.
static void arch(B& b, float k, int n, bool ring, bool stone, bool fill) {
    b.nom = Vec3(0.55f, 0.55f, 1);
    const float rr = (1 + k * k) / (2 * k), th = std::asin(std::min(1.0f, 1 / rr)), tm = k >= .999f ? HALF_PI : th;
    if (b.lod == 2) n = std::max(6, n / 2);
    auto pt = [&](float t, float out, float z) {
        const float an = -tm + 2 * tm * t, s = std::sin(an), c = std::cos(an);
        return P3{ A{ rr * s, out * s }, A{ rr * c - rr, out * c }, C(z) };
    };
    auto nr = [&](float t) { const float an = -tm + 2 * tm * t; return Vec3(std::sin(an), std::cos(an), 0); };
    if (fill) {
        for (int i = 0; i < n; ++i) {
            const float t0 = (float)i / n, t1 = (float)(i + 1) / n;
            b.use(FMat::Wall, FTint::Wall, FF_Ashlar); b.grain = Vec3(0, 0, 0);
            const P3 p = pt(t0, 0, 0), c = pt(t1, 0, 0);
            P3 p1 = p, c1 = c; p1.y = C(0); c1.y = C(0);
            b.face(p, c, c1, p1, Vec3(0, 0, 1));
            b.use(stone ? kTrim : FMat::Wall, stone ? FTint::Trim : FTint::Wall);
            const uint32_t q0 = b.vertT(pt(t0, 0, 0), -nr(t0), gz, .85f), q1 = b.vertT(pt(t1, 0, 0), -nr(t1), gz, .85f),
                           q2 = b.vertT(pt(t1, 0, -kReveal), -nr(t1), gz, .5f), q3 = b.vertT(pt(t0, 0, -kReveal), -nr(t0), gz, .5f);
            b.quad(q0, q1, q2, q3);
        }
    }
    if (!ring) return;
    const float wd = stone ? .20f : .215f, pz = stone ? .030f : .008f, g = stone ? .003f : .0035f;
    for (int i = 0; i < n; ++i) {
        const bool key = (n & 1) && i == n / 2;
        const bool st = stone || key;
        b.use(st ? kTrim : FMat::Brownstone, st ? FTint::Trim : FTint::Wall);
        b.extra = rnd(i, 15) * 2 - 1; b.ao = st ? 1.0f : .84f + .16f * rnd(i, 19); b.grain = Vec3(0, 0, 0);
        const float dt = g / (2 * tm * rr * .55f);
        float t0 = (float)i / n + dt, t1 = (float)(i + 1) / n - dt;
        if (key) { t0 -= dt * 3; t1 += dt * 3; }
        const float in = key ? -.02f : 0.0f, z = key ? pz + .022f : pz, o = key ? wd + .05f : wd;
        const P3 p = pt(t0, in, z), c = pt(t1, in, z), d = pt(t1, o, z), e = pt(t0, o, z);
        b.face(p, c, d, e, Vec3(0, 0, 1));
        if (b.lod < 2) {
            auto bk = [](P3 q) { q.z.o = -.004f; return q; };
            const Vec3 nm = nr(.5f * (t0 + t1)), tg(nm.y, -nm.x, 0);
            b.poly(p, e, bk(e), bk(p), -tg); b.poly(c, d, bk(d), bk(c), tg);
            b.poly(e, d, bk(d), bk(e), nm); b.poly(p, c, bk(c), bk(p), -nm);
        }
    }
    b.extra = 0; b.ao = 1;
}

// ----------------------------------------------------------- window extras ---
static void shutters(B& b) {
    b.nom = Vec3(0.55f, 0.95f, 1);
    for (int s = -1; s <= 1; s += 2) {
        const float f = (float)s;
        auto X = [&](float a, float o) { return A{ f * a, f * o }; };
        auto bx = [&](float a0, float o0, float a1, float o1, A y0, A y1, float z0, float z1, float bv, int mk) {
            const A p = X(a0, o0), q = X(a1, o1);
            if (s > 0) b.box(p, q, y0, y1, C(z0), C(z1), bv, mk); else b.box(q, p, y0, y1, C(z0), C(z1), bv, mk);
        };
        const float st = .055f;
        b.use(FMat::WoodPaint, FTint::Door);
        b.grain = gy;
        bx(1, .03f, 1, .03f + st, L(), R(), .012f, .046f, .005f, NOBACK);
        bx(1.9f, -.02f - st, 1.9f, -.02f, L(), R(), .012f, .046f, .005f, NOBACK);
        b.grain = gx;
        bx(1, .03f + st, 1.9f, -.02f - st, L(), L(.09f), .012f, .046f, .005f, NOBACK);
        bx(1, .03f + st, 1.9f, -.02f - st, R(-.07f), R(), .012f, .046f, .005f, NOBACK);
        bx(1, .03f + st, 1.9f, -.02f - st, C(-.035f), C(.035f), .012f, .046f, .005f, NOBACK);
        const int n = b.lod == 0 ? 15 : b.lod == 1 ? 8 : 0;
        for (int h = 0; h < 2; ++h) for (int i = 0; i < n; ++i) {         // louvres
            const float t0 = (float)i / n, t1 = (float)(i + 1) / n;
            auto Y = [&](float t) { return h ? A{ t, .035f * (1 - t) - .07f * t } : A{ -1 + t, .09f * (1 - t) - .035f * t }; };
            const P3 p0{ X(1, .03f + st), Y(t0), C(.040f) }, p1{ X(1.9f, -.02f - st), Y(t0), C(.040f) };
            const P3 p2{ X(1.9f, -.02f - st), Y(t1), C(.018f) }, p3{ X(1, .03f + st), Y(t1), C(.018f) };
            b.poly(p0, p1, p2, p3, Vec3(0, .5f, 1));
            if (b.lod == 0) {
                P3 q0 = p0, q1 = p1;
                q0.z.o = .030f; q1.z.o = .030f; q0.y.o -= .010f; q1.y.o -= .010f;
                b.poly(p0, p1, q1, q0, Vec3(0, -.8f, .4f));
            }
        }
        if (n == 0)
            b.face(P3{ X(1, .03f), L(), C(.03f) }, P3{ X(1.9f, -.02f), L(), C(.03f) }, P3{ X(1.9f, -.02f), R(), C(.03f) }, P3{ X(1, .03f), R(), C(.03f) }, Vec3(0, 0, 1), .8f, .8f, .8f, .8f);
        if (b.lod == 0) {
            b.use(FMat::Iron, FTint::Black);
            for (float y : { -.7f, .7f }) bx(1, -.005f, 1, .09f, F(y, -.012f), F(y, .012f), .040f, .054f, .003f, NOBACK);
            bx(1.9f, -.10f, 1.9f, .03f, L(.02f), L(.04f), .02f, .065f, .004f, NOBACK);
        }
    }
}
static void airCon(B& b) {                // origin: the middle of the opening's bottom edge
    b.nom = Vec3(0.55f, 1, 1); b.use(FMat::Metal, FTint::Galvanised); b.grain = gx;
    const float w = .31f, y0 = .05f, y1 = .46f, z1 = .21f, z0 = -kReveal - .02f;
    b.wx0 = 0; b.box(C(-w), C(w), C(y0), C(y1), C(z0), C(z1), .014f, ALL); b.wx0 = -1;
    if (b.lod < 2) {
        const int n = b.lod == 0 ? 13 : 6;
        b.use(FMat::Metal, FTint::Tar);
        b.box(C(-w + .03f), C(w - .03f), C(y0 + .04f), C(y1 - .04f), C(z1 - .01f), C(z1 + .002f), 0, PZ);
        b.use(FMat::Metal, FTint::Galvanised);
        for (int i = 0; i < n; ++i) {
            const float y = y0 + .055f + (y1 - y0 - .11f) * (i + .5f) / n;
            b.box(C(-w + .035f), C(w - .035f), C(y - .006f), C(y + .006f), C(z1), C(z1 + .014f), .003f, NOBACK);
        }
        b.use(FMat::Metal, FTint::Tar);
        for (int s = -1; s <= 1; s += 2) for (int i = 0; i < (b.lod == 0 ? 6 : 0); ++i) {
            const float y = y0 + .12f + .035f * i, x = s * (w + .001f);
            b.face(P3{ C(x), C(y), C(.00f) }, P3{ C(x), C(y), C(.16f) }, P3{ C(x), C(y + .012f), C(.16f) }, P3{ C(x), C(y + .012f), C(0) }, Vec3((float)s, 0, 0));
        }
        b.use(FMat::Iron, FTint::Black);
        for (int s = -1; s <= 1; s += 2) {
            const float x = s * .22f;
            b.box(C(x - .012f), C(x + .012f), C(y0 - .03f), C(y0), C(-.02f), C(z1 - .02f), .003f);
            b.bar(P3{ C(x), C(y0 - .02f), C(z1 - .04f) }, P3{ C(x), C(-.20f), C(.004f) }, .009f, 6);
        }
    }
    b.use(FMat::Metal, FTint::White);     // the concertina either side
    for (int s = -1; s <= 1; s += 2) {
        const A e = s < 0 ? L(.05f) : R(-.05f), i = C(s * w);
        if (s < 0) b.box(e, i, C(y0), C(y1), C(z0), C(z0 + .03f), .004f, NOBACK);
        else       b.box(i, e, C(y0), C(y1), C(z0), C(z0 + .03f), .004f, NOBACK);
    }
    b.use(FMat::WoodPaint, FTint::Frame);
    b.box(L(.05f), R(-.05f), C(y1), C(y1 + .05f), C(z0), C(z0 + .05f), .005f, NOBACK);
}
static void grille(B& b) {
    b.nom = Vec3(0.55f, 0.95f, 1); b.use(FMat::Iron, FTint::Black); b.grain = gy;
    const int n = 8;
    for (int i = 0; i < n; ++i) {
        const float a = -1 + 2 * (i + .5f) / n;
        b.bar(P3{ F(a), L(.03f), C(.02f) }, P3{ F(a), R(-.03f), C(.02f) }, .009f, 8);
    }
    for (float y : { -.78f, 0.0f, .78f }) {
        if (b.lod == 2 && y == 0.0f) continue;
        b.box(L(-.04f), R(.04f), F(y, -.014f), F(y, .014f), C(.006f), C(.018f), .002f);
    }
    if (b.lod == 0)
        for (int i = 0; i < n - 1; ++i) {
            const float a = -1 + 2 * (i + 1.0f) / n;
            for (int k = 0; k < 10; ++k) {
                const float t0 = TWO_PI * k / 10, t1 = TWO_PI * (k + 1) / 10, r = .045f;
                b.bar(P3{ F(a, r * std::cos(t0)), C(.35f + r * std::sin(t0)), C(.02f) }, P3{ F(a, r * std::cos(t1)), C(.35f + r * std::sin(t1)), C(.02f) }, .006f, 5);
            }
        }
}
static void flowerBox(B& b) {
    b.nom = Vec3(0.5f, 1, 1); b.use(FMat::WoodPaint, FTint::Door); b.grain = gx;
    b.box(L(), R(), C(-.02f), C(.17f), C(.075f), C(.28f), .008f, ALL);
    b.box(L(-.02f), R(.02f), C(.15f), C(.18f), C(.06f), C(.295f), .006f, ALL);
    if (b.lod == 2) {
        b.use(FMat::Canvas, FTint::Leaf);
        b.box(L(.02f), R(-.02f), C(.18f), C(.30f), C(.08f), C(.27f), 0);
        return;
    }
    b.use(FMat::Canvas, FTint::Soil);
    b.face(P3{ L(), C(.172f), C(.075f) }, P3{ R(), C(.172f), C(.075f) }, P3{ R(), C(.172f), C(.28f) }, P3{ L(), C(.172f), C(.28f) }, gy);
    const int n = b.lod == 0 ? 150 : 60;
    for (int i = 0; i < n; ++i) {
        const float a = rnd(i, 1) * 1.96f - .98f, z = .10f + .16f * rnd(i, 2), yaw = TWO_PI * rnd(i, 3), tall = .10f + .16f * rnd(i, 4);
        const float lean = .05f + .13f * rnd(i, 5), w = .016f + .014f * rnd(i, 6), c = std::cos(yaw), s = std::sin(yaw);
        const bool trail = rnd(i, 9) > .75f, fl = rnd(i, 8) > .86f;
        b.use(FMat::Canvas, fl ? FTint::Accent : FTint::Leaf, FF_NoWeather);
        b.extra = rnd(i, 7) * 2 - 1; b.ao = .7f + .3f * rnd(i, 11);
        const float top = trail ? -.10f - .10f * rnd(i, 12) : tall, zz = trail ? .29f : z;
        const P3 r0{ F(a, -s * w), C(.16f), C(zz + c * w * .5f) }, r1{ F(a, s * w), C(.16f), C(zz - c * w * .5f) };
        const P3 m0{ F(a, c * lean * .6f - s * w * 1.6f), C(.17f + top * .6f), C(zz + s * lean * .6f + c * w) };
        const P3 m1{ F(a, c * lean * .6f + s * w * 1.6f), C(.17f + top * .6f), C(zz + s * lean * .6f - c * w) };
        const P3 t{ F(a, c * lean), C(.17f + top), C(zz + s * lean) };
        for (int sd = 0; sd < 2; ++sd) {
            const Vec3 n2 = normalize(Vec3(-c * .5f, .7f, -s * .5f + .35f)) * (sd ? -1.0f : 1.0f);
            b.poly(r0, r1, m1, m0, n2); b.poly(m0, m1, t, t, n2);
        }
    }
    b.extra = 0; b.ao = 1;
}
static void ironFence(B& b, A x0, A x1, float y0, float y1, float z, int n) {
    b.use(FMat::Iron, FTint::Black); b.grain = gx;
    b.box(x0, x1, C(y1 - .02f), C(y1), C(z - .018f), C(z + .018f), .004f);
    b.box(x0, x1, C(y0), C(y0 + .018f), C(z - .016f), C(z + .016f), .004f);
    b.grain = gy;
    if (b.lod == 2) n = n / 2;
    for (int i = 0; i < n; ++i) {
        const float t = (i + .5f) / n;
        const A x{ x0.a + (x1.a - x0.a) * t, x0.o + (x1.o - x0.o) * t };
        b.box(x - .0075f, x + .0075f, C(y0), C(y1 - .02f), C(z - .0075f), C(z + .0075f), .002f, PX | NX | PZ | NZ);
    }
}
static void balconyRail(B& b) {
    b.nom = Vec3(0.75f, 1, 1);
    const float d = .27f, h = .86f;
    b.use(kTrim, FTint::Trim); b.grain = gx;
    b.wx0 = 0; b.box(L(-.06f), R(.06f), C(-.10f), C(0), C(0), C(d + .05f), .012f, NOBACK); b.wx0 = -1;
    if (b.lod < 2)
        for (int s = -1; s <= 1; s += 2) {
            const A x = s < 0 ? L(.08f) : R(-.08f);
            b.profX(console(b, .28f, .22f), x - .05f, x + .05f, C(-.10f), C(0), 0, 0, .7f);
        }
    ironFence(b, L(), R(), .06f, h, d, 15);
    b.grain = gz; b.use(FMat::Iron, FTint::Black);
    for (int s = -1; s <= 1; s += 2) {
        const A x = s < 0 ? L() : R();
        b.box(x - .018f, x + .018f, C(h - .02f), C(h), C(0), C(d), .004f);
        b.box(x - .014f, x + .014f, C(.06f), C(.08f), C(0), C(d), .004f);
        b.box(x - .016f, x + .016f, C(0), C(h + .05f), C(d - .016f), C(d + .016f), .004f);
        if (b.lod < 2)
            for (int i = 0; i < 2; ++i)
                b.box(x - .007f, x + .007f, C(.07f), C(h - .02f), C(.08f + .09f * i), C(.094f + .09f * i), .002f);
    }
    if (b.lod == 0)
        for (int k = -2; k <= 2; ++k) for (int j = 0; j < 12; ++j) {
            const float a0 = TWO_PI * j / 12, a1 = TWO_PI * (j + 1) / 12, r = .07f;
            b.bar(P3{ F(k * .4f, r * std::cos(a0)), C(h * .55f + r * std::sin(a0)), C(d + .010f) }, P3{ F(k * .4f, r * std::cos(a1)), C(h * .55f + r * std::sin(a1)), C(d + .010f) }, .006f, 5);
        }
}

// ------------------------------------------------------------------ doors ---
static void doorFrame(B& b, float transom) {
    const float r = .26f;
    reveal(b, true, kTrim, FTint::Trim, r);
    b.use(FMat::WoodPaint, FTint::Frame);
    b.grain = gy;
    b.box(L(), L(.07f), L(), R(), C(-r - .06f), C(-r + .05f), .008f, PZ | PX);
    b.box(R(-.07f), R(), L(), R(), C(-r - .06f), C(-r + .05f), .008f, PZ | NX);
    b.grain = gx;
    b.box(L(.07f), R(-.07f), R(-.07f), R(), C(-r - .06f), C(-r + .05f), .008f, PZ | NY);
    b.box(L(.07f), R(-.07f), R(-transom - .08f), R(-transom), C(-r - .06f), C(-r + .065f), .010f, PZ | NY | PY);
    b.glass(L(.07f), R(-.07f), R(-transom), R(-.07f), C(-r - .02f), FF_Through | FF_Curtain, .2f);
    if (b.lod < 2) {
        b.grain = gy;
        for (float a : { -.33f, .33f })
            b.box(F(a, -.012f), F(a, .012f), R(-transom), R(-.07f), C(-r - .02f), C(-r + .012f), .004f, PZ | PX | NX);
    }
    b.use(FMat::Granite, FTint::Steps); b.grain = gx;
    b.box(L(), R(), L(), L(.035f), C(-r - .06f), C(.02f), .008f, PZ | PY);       // threshold
}
static void doorLeaf(B& b, A x0, A x1, A y0, A y1, float z) {
    const float st = .105f, d = .045f;
    const int mk = PZ | PX | NX;
    b.use(FMat::WoodPaint, FTint::Door);
    b.grain = gy;
    b.box(x0, x0 + st, y0, y1, C(z), C(z + d), .004f, mk);
    b.box(x1 - st, x1, y0, y1, C(z), C(z + d), .004f, mk);
    b.grain = gx;
    const A ix0 = x0 + st, ix1 = x1 - st;
    b.box(ix0, ix1, y0, y0 + .20f, C(z), C(z + d), .004f, PZ | PY);
    b.box(ix0, ix1, y1 - .12f, y1, C(z), C(z + d), .004f, PZ | NY);
    b.box(ix0, ix1, y0 + .82f, y0 + .98f, C(z), C(z + d), .004f, PZ | PY | NY);
    b.grain = gy;
    b.panel(ix0, ix1, y0 + .20f, y0 + .82f, C(z + d - .004f));
    b.glass(ix0, ix1, y0 + .98f, y1 - .12f, C(z + d * .5f), FF_Through | FF_Curtain, .1f);
    if (b.lod < 2) {
        b.box(ix0, ix0 + .014f, y0 + .98f, y1 - .12f, C(z + .01f), C(z + d - .004f), .004f, PZ | PX);
        b.box(ix1 - .014f, ix1, y0 + .98f, y1 - .12f, C(z + .01f), C(z + d - .004f), .004f, PZ | NX);
    }
}
void knob(B& b, A x, A y, float z) {
    if (b.lod == 2) return;
    b.use(FMat::Metal, FTint::Brass); b.grain = gx;
    b.box(x - .022f, x + .022f, y - .07f, y + .07f, C(z), C(z + .006f), .003f, NOBACK);
    b.bar(P3{ x, y, C(z) }, P3{ x, y, C(z + .045f) }, .010f, 10);
    b.lathe(x, C(z + .058f), { { y - .028f, .002f }, { y - .020f, .022f }, { y, .029f }, { y + .020f, .022f }, { y + .028f, .002f } }, 14);
}
static void door(B& b, bool pair) {
    b.nom = Vec3(0.60f, 1.2f, 1);
    const float tr = .36f, z = -.26f - .055f, d = .045f, st = .11f;
    doorFrame(b, tr);
    const A y0 = L(.035f), y1 = R(-tr - .08f);
    if (pair) {
        doorLeaf(b, L(.07f), C(-.004f), y0, y1, z);
        doorLeaf(b, C(.004f), R(-.07f), y0, y1, z);
        knob(b, C(.055f), y0 + 1.02f, z + d);
        knob(b, C(-.055f), y0 + 1.02f, z + d);
        return;
    }
    const A x0 = L(.07f), x1 = R(-.07f);
    b.use(FMat::WoodPaint, FTint::Door); b.grain = gy;
    b.box(x0, x0 + st, y0, y1, C(z), C(z + d), .004f, PZ | PX | NX);
    b.box(x1 - st, x1, y0, y1, C(z), C(z + d), .004f, PZ | PX | NX);
    b.box(C(-.055f), C(.055f), y0, y1, C(z), C(z + d), .004f, PZ | PX | NX);
    for (int s = 0; s < 2; ++s) {
        const A p = s ? C(.055f) : x0 + st, c = s ? x1 - st : C(-.055f);
        b.grain = gx;
        b.box(p, c, y0, y0 + .20f, C(z), C(z + d), .004f, PZ | PY);
        b.box(p, c, y0 + .80f, y0 + .95f, C(z), C(z + d), .004f, PZ | PY | NY);
        b.box(p, c, y0 + 1.55f, y0 + 1.66f, C(z), C(z + d), .004f, PZ | PY | NY);
        b.box(p, c, y1 - .12f, y1, C(z), C(z + d), .004f, PZ | NY);
        b.grain = gy;
        b.panel(p, c, y0 + .20f, y0 + .80f, C(z + d - .003f), .014f, .016f, .034f);
        b.panel(p, c, y0 + .95f, y0 + 1.55f, C(z + d - .003f), .014f, .016f, .034f);
        b.panel(p, c, y0 + 1.66f, y1 - .12f, C(z + d - .003f), .014f, .016f, .030f);
    }
    knob(b, x0 + .055f, y0 + 1.0f, z + d);
    if (b.lod == 0) {
        b.use(FMat::Metal, FTint::Brass); b.grain = gx;
        b.box(C(-.11f), C(.11f), y0 + .855f, y0 + .90f, C(z + d), C(z + d + .006f), .003f, NOBACK);
        b.box(x0 + .02f, x1 - .02f, y0 + .01f, y0 + .17f, C(z + d), C(z + d + .003f), .001f, NOBACK);
    }
}
static void backDoor(B& b) {              // a steel service door
    b.nom = Vec3(0.48f, 1.05f, 1);
    reveal(b, true, FMat::Side, FTint::Side, .12f);
    b.use(FMat::Metal, FTint::Door); b.grain = gy;
    b.box(L(), L(.05f), L(), R(), C(-.14f), C(-.08f), .006f, PZ | PX);
    b.box(R(-.05f), R(), L(), R(), C(-.14f), C(-.08f), .006f, PZ | NX);
    b.grain = gx; b.box(L(.05f), R(-.05f), R(-.05f), R(), C(-.14f), C(-.08f), .006f, PZ | NY);
    b.grain = gy; b.box(L(.05f), R(-.05f), L(.01f), R(-.05f), C(-.14f), C(-.10f), .004f, PZ);
    if (b.lod < 2) {
        b.use(FMat::Metal, FTint::Galvanised);
        b.box(L(.05f), R(-.05f), L(.01f), L(.28f), C(-.10f), C(-.097f), .001f, NOBACK);
        b.box(R(-.18f), R(-.10f), C(-.05f), C(.10f), C(-.10f), C(-.09f), .003f, NOBACK);
        b.bar(P3{ R(-.14f), C(-.01f), C(-.09f) }, P3{ R(-.14f), C(-.01f), C(-.05f) }, .010f, 8);
        b.bar(P3{ R(-.14f), C(-.01f), C(-.05f) }, P3{ R(-.26f), C(-.01f), C(-.05f) }, .009f, 8);
    }
}
static void surroundPilaster(B& b) {      // half = the opening's
    b.nom = Vec3(0.60f, 1.2f, 1); b.use(kTrim, FTint::Trim);
    const float w = .24f, d = .07f;
    for (int s = -1; s <= 1; s += 2) {
        auto bx = [&](float o0, float o1, A y0, A y1, float z, float bv) {
            if (s > 0) b.box(R(o0), R(o1), y0, y1, C(0), C(z), bv, NOBACK);
            else       b.box(L(-o1), L(-o0), y0, y1, C(0), C(z), bv, NOBACK);
        };
        b.grain = gy;
        bx(.02f, .02f + w, L(.22f), R(), d, .010f); bx(0, .04f + w, L(), L(.20f), d + .03f, .012f);
        bx(.005f, .035f + w, L(.20f), L(.25f), d + .018f, .010f); bx(.005f, .035f + w, R(-.10f), R(-.06f), d + .018f, .008f);
        bx(0, .04f + w, R(-.06f), R(), d + .032f, .008f);
        if (b.lod < 2) {
            const A x0 = s > 0 ? R(.07f) : L(-.02f - w + .05f), x1 = s > 0 ? R(.02f + w - .05f) : L(-.07f);
            b.panel(x0, x1, L(.36f), R(-.22f), C(d + .0005f), .014f, .014f, .03f);
        }
    }
    b.grain = gx;
    b.box(L(-.28f), R(.28f), R(), R(.13f), C(0), C(d + .01f), .008f, NOBACK);
    b.box(L(-.26f), R(.26f), R(.13f), R(.36f), C(0), C(d - .015f), .006f, NOBACK);
    b.wx0 = 0;
    b.profX({ { 0, .20f }, { .26f, .175f }, { .285f, .165f }, { .29f, .135f }, { .27f, .12f }, { .25f, .115f }, { .245f, .075f }, { .20f, .065f },
              { .16f, .05f }, { .13f, .02f }, { .10f, .0f }, { d - .015f, 0 } }, L(-.26f), R(.26f), R(.36f), C(0), 1, 1);
    b.wx0 = -1;
    if (b.lod < 2)
        for (int i = 0; i < 13; ++i) {
            const float a = (-1 + 2 * (i + .5f) / 13) * 1.15f;
            b.box(F(a, -.035f), F(a, .035f), R(.36f), R(.425f), C(.05f), C(.155f), .006f, NOBACK);
        }
}
static void surroundHood(B& b) {
    b.nom = Vec3(0.60f, 1.2f, 1); b.use(kTrim, FTint::Trim); b.grain = gy;
    for (int s = -1; s <= 1; s += 2) {
        const A x0 = s > 0 ? R() : L(-.17f), x1 = s > 0 ? R(.17f) : L();
        b.box(x0, x1, L(), R(.04f), C(0), C(.045f), .010f, NOBACK);
        if (b.lod < 2) b.panel(x0 + .04f, x1 - .04f, L(.20f), R(-.45f), C(.0455f), .012f, .012f, .025f);
        b.profX(console(b, .58f, .28f), x0 + .015f, x1 - .015f, R(.26f), C(.02f), 0, 0, .7f);
    }
    b.grain = gx;
    b.box(L(-.18f), R(.18f), R(), R(.26f), C(0), C(.03f), .008f, NOBACK);
    b.wx0 = 0;
    b.profX({ { 0, .24f }, { .27f, .20f }, { .315f, .185f }, { .325f, .155f }, { .30f, .14f }, { .28f, .13f }, { .275f, .085f }, { .24f, .075f },
              { .18f, .055f }, { .10f, .02f }, { .03f, 0 } }, L(-.20f), R(.20f), R(.26f), C(0), 1, 1);
    b.wx0 = -1;
}

bool buildOpeningModule(FModule mod, B& b) {
    switch (mod) {
    case FModule::Win11:            doubleHung(b, 1, 1, 1, 1); return true;
    case FModule::Win22:            doubleHung(b, 2, 1, 2, 1); return true;
    case FModule::Win66:            doubleHung(b, 3, 2, 3, 2); return true;
    case FModule::WinCross:         winCross(b); return true;
    case FModule::WinSmall:         winSmall(b); return true;
    case FModule::WinArch:          doubleHung(b, 2, 3, 2, 2, FF_Through); return true;
    case FModule::Sill:             sill(b, false); return true;
    case FModule::SillCorbel:       sill(b, true); return true;
    case FModule::LintelSlab:       lintelSlab(b); return true;
    case FModule::LintelHood:       lintelHood(b); return true;
    case FModule::LintelPediment:   lintelPediment(b); return true;
    case FModule::LintelJack:       lintelJack(b); return true;
    case FModule::LintelArch:       arch(b, 0.24f, 19, true, false, true); return true;
    case FModule::ArchBrick:        arch(b, 1.0f, 33, true, false, true); return true;
    case FModule::ArchFill:         arch(b, 1.0f, 23, true, true, true); return true;
    case FModule::Shutters:         shutters(b); return true;
    case FModule::AirCon:           airCon(b); return true;
    case FModule::Grille:           grille(b); return true;
    case FModule::FlowerBox:        flowerBox(b); return true;
    case FModule::BalconyRail:      balconyRail(b); return true;
    case FModule::Door:             door(b, false); return true;
    case FModule::DoorPair:         door(b, true); return true;
    case FModule::SurroundPilaster: surroundPilaster(b); return true;
    case FModule::SurroundHood:     surroundHood(b); return true;
    case FModule::BackDoor:         backDoor(b); return true;
    default:                        return false;
    }
}

} // namespace facademesh
} // namespace pm
