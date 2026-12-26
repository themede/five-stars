// QueensAirField.cpp - the open half of Marsh Point: runway and taxiway with their
// paint and lights, the apron and what stands about on it, the fence, the car parks,
// and the marsh the aeroplanes come in over.
#include "QueensAir.h"

namespace pm { namespace queenspart {
void airfield(const Here&, NyDetail& out) {
    using namespace air;
    runway(out); marsh(out); fences(out); apron(out); parking(out);
    terminal(out); tower(out); hangars(out); sheds(out);
    out.labels.push_back({ "Marsh Point Terminal", Vec3(2990, 0, 1790), 2 });
}

namespace air {
namespace {
const Vec3 kTar(.40f, .41f, .43f), kSlab(.50f, .49f, .46f), kPaintWhite(.70f, .70f, .68f), kPaintYellow(.70f, .50f, .05f),
    kPaintRed(.55f, .06f, .04f), kReed(.68f, .55f, .27f), kSedge(.50f, .62f, .26f);
const float kTop = .025f, kMark = .045f;                             // surfaces over the grass, paint over the surfaces
void lay(NyPart& p, float x0, float z0, float x1, float z1, const Vec3& col, float y = kMark) { mat(p.paint, x0, z0, x1, z1, y, marking(col)); }
void line(NyPart& p, const Vec3& a, const Vec3& b, float wide, const Vec3& col, float y = kMark) {
    const Vec3 s = cross(kUp, normalize(b - a)) * (.5f * wide), h = kUp * y;
    facing(p.paint, kUp, a - s + h, b - s + h, b + s + h, a + s + h, marking(col));
}
void along(NyPart& p, const Way& w, float wide, const Vec3& col) {   // a painted line round the bends of a way
    float yaw, bend;
    Vec3 a = w.at(0, yaw, bend);
    for (float s = 0; s < w.len() - .01f;) {
        w.at(s + .01f, yaw, bend);
        s = std::min(w.len(), s + (bend == 0 ? 25.0f : 3.0f));
        const Vec3 b = w.at(s, yaw, bend);
        line(p, a, b, wide, col);
        a = b;
    }
}
void lampOnGround(NyPatches& q, const Vec3& at, const Vec3& light, float high = .30f) {
    NyPart& p = q.at(at);
    rod(p.of(NySkin::Metal), at, at + kUp * high, .05f, .07f, kPaintYellow * .7f, 3);
    rod(p.glow, at + kUp * high, at + kUp * (high + .13f), .085f, .05f, light, 4);
}
void board(NyPatches& q, const Vec3& at, const char* t, const Vec3& plate, const Vec3& ink) {      // read from east and west
    NyPart& p = q.at(at);
    const float half = .5f * textWidth(t, .55f) + .3f;
    block(p.of(NySkin::Metal), at + kUp * .75f, Vec3(.10f, 0, 0), kUp * .45f, Vec3(0, 0, half), plate);
    for (float e : { -.7f * half, .7f * half }) beam(p.of(NySkin::Ironwork), at + Vec3(0, 0, e), at + Vec3(0, .32f, e), .04f, kIron);
    for (float k : { 1.0f, -1.0f }) nykit::text(p.glow, at + Vec3(k * .115f, .48f, 0), Vec3(k, 0, 0), .55f, t, ink * .8f);
}
}

void runway(NyDetail& out) {
    NyPart ground;                                                   // seen from the hills and from the air: always drawn
    SimpleMeshData& tar = ground.of(NySkin::Asphalt);
    const float z0 = kRunwayZ - kRunwayHalf, z1 = kRunwayZ + kRunwayHalf, x0 = kRunwayX0, x1 = kRunwayX1;
    for (float x = x0 - 12; x < x1 + 12; x += 103.4f) mat(tar, x, z0 - 3, x + 103.4f, z1 + 3, kTop, kTar);
    for (float x = 2688; x < 3557; x += 86.9f) mat(tar, x, kTaxiZ - 11, x + 86.9f, kTaxiZ + 11, kTop, kTar);
    for (float x : kLinkX) {
        const float a = kTaxiZ + 11, b = z0 - 3;
        mat(tar, x - 11, a, x + 11, b, kTop, kTar);
        for (float e : { -1.0f, 1.0f }) {                            // corners filled for wheels that cut them
            if (x + e * 24 < 3570) tri(tar, kUp, Vec3(x + e * 11, kTop, b), Vec3(x + e * 24, kTop, b), Vec3(x + e * 11, kTop, b - 13), kTar);
            if (x + e * 20 < 3557 && x + e * 20 > 2688) tri(tar, kUp, Vec3(x + e * 11, kTop, a), Vec3(x + e * 20, kTop, a), Vec3(x + e * 11, kTop,
                a + 9), kTar);
        }
    }
    // Rubber where the wheels come down.
    uint32_t rng = 0x7A31u;
    for (int i = 0; i < 26; ++i) {
        const float x = pick(rng, 3330, 3460), z = kRunwayZ + (i & 1 ? 2.7f : -2.7f) + pick(rng, -1.2f, 1.2f), l = pick(rng, 8, 30);
        lay(ground, x - l, z - .28f, x, z + .28f, Vec3(.035f, .035f, .037f), kTop + .008f + .0004f * (float)i);
    }
    // ---- paint: sides, piano keys, numbers, aiming points, the broken line down the middle
    for (float z : { z0 + .6f, z1 - .6f }) for (float x = x0; x < x1 - 1; x += 101) lay(ground, x, z - .45f, x + 101, z + .45f, kPaintWhite);
    for (float k : { 1.0f, -1.0f }) {                                // from either end inwards
        const float e = k > 0 ? x1 : x0;
        auto X = [&](float d) { return e - k * d; };
        auto bar = [&](float d0, float d1, float a, float b) { lay(ground, std::min(X(d0), X(d1)), kRunwayZ + a, std::max(X(d0), X(d1)),
            kRunwayZ + b, kPaintWhite); };
        lay(ground, std::min(X(0), X(1.2f)), z0 + 1.2f, std::max(X(0), X(1.2f)), z1 - 1.2f, kPaintWhite);
        for (int i = 0; i < 8; ++i) for (float s : { 1.0f, -1.0f }) { const float a = s * (2.0f + 2.05f * (float)i);
            bar(5, 29, std::min(a, a + s * 1.2f), std::max(a, a + s * 1.2f)); }
        flatText(ground.paint, Vec3(X(41), kMark, kRunwayZ), Vec3(-k, 0, 0), 11, .15f, k > 0 ? "27" : "09", marking(kPaintWhite));
        for (int i = 0; i < 3; ++i) for (float s : { 1.0f, -1.0f }) for (int j = 0; j <= 2 - i; ++j) { const float a = s * (6.5f + 2.4f * (float)j);
            bar(90 + 70.0f * (float)i, 108 + 70.0f * (float)i, std::min(a, a + s * 1.5f), std::max(a, a + s * 1.5f)); }
        for (float s : { 1.0f, -1.0f }) bar(134, 158, std::min(s * 5, s * 10.5f), std::max(s * 5, s * 10.5f));
    }
    for (float x = x0 + 62; x < x1 - 80; x += 45) lay(ground, x, kRunwayZ - .35f, x + 27, kRunwayZ + .35f, kPaintWhite);
    const Vec3 ty = kPaintYellow;
    line(ground, Vec3(2700, 0, kTaxiZ), Vec3(3545, 0, kTaxiZ), .22f, ty);
    for (float x : kLinkX) {
        const bool on = x > 3500;
        along(ground, Way({ Vec3(x, 0, kTaxiZ), Vec3(x, 0, kRunwayZ - .4f), Vec3(x - 34 * (on ? 1.0f : -1.0f), 0, kRunwayZ - .4f) }, { 26 }), .22f,
            ty);
        for (int i = 0; i < 4; ++i) {                                // the line nobody crosses without leave: two whole, two broken
            const float z = 1914.0f + .55f * (float)i;
            if (i < 2) lay(ground, x - 11, z, x + 11, z + .25f, ty);
            else for (float a = x - 11; a < x + 10; a += 2) lay(ground, a, z, a + 1, z + .25f, ty);
        }
    }
    line(ground, Vec3(kLinkX[2] - 25, 0, kTaxiZ - 10), Vec3(kLinkX[2] - 25, 0, kTaxiZ + 10), .4f, ty);
    out.parts.push_back(std::move(ground));

    // ---- lights: white along the runway, green where it begins, red where it ends, blue by the taxiway
    NyPatches lights(80, 300), small_(80, 180);
    const Vec3 white(1, .96f, .84f), green(.1f, 1, .4f), red(1, .08f, .05f), blue(.12f, .25f, 1), amber(1, .6f, .12f);
    for (float x = x0 + 15; x < x1; x += 32.7f) for (float z : { z0 - 1.6f, z1 + 1.6f }) lampOnGround(lights, Vec3(x, kTop, z),
        x < x0 + 260 ? amber : white);
    for (int i = 0; i < 10; ++i) { const float z = lerpf(z0 + 1, z1 - 1, (float)i / 9.0f); lampOnGround(lights, Vec3(x1 + 3, kTop, z), green, .2f);
        lampOnGround(lights, Vec3(x0 - 3, kTop, z), red, .2f); }
    for (float x = 2720; x < 3530; x += 27) {
        bool link = false;
        for (float l : kLinkX) link = link || std::fabs(x - l) < 22;
        if (!link) lampOnGround(small_, Vec3(x, 0, kTaxiZ + 12.2f), blue);
        if (x > kApronX1 + 4) lampOnGround(small_, Vec3(x, 0, kTaxiZ - 12.2f), blue);
    }
    for (float l : kLinkX) for (float e : { -12.2f, 12.2f }) for (float z : { 1908.0f, 1915.0f }) lampOnGround(small_, Vec3(l + e, 0, z),
        z > 1910 ? amber : blue);
    // The slope lamps: four boxes beside the touchdown, two white, two red when one is right.
    for (int i = 0; i < 4; ++i) {
        const Vec3 c(3418, .45f, z0 - 9 - 5.0f * (float)i);
        NyPart& p = lights.at(c);
        block(p.of(NySkin::Metal), c, Vec3(.55f, 0, 0), Vec3(0, .18f, 0), Vec3(0, 0, .4f), kPaintYellow * .8f);
        for (float e : { -.3f, .3f }) beam(p.of(NySkin::Ironwork), c + Vec3(e, -.45f, 0), c + Vec3(e, -.15f, 0), .04f, kIron);
        facing(p.glow, Vec3(1, 0, 0), c + Vec3(.56f, -.13f, -.34f), c + Vec3(.56f, -.13f, .34f), c + Vec3(.56f, .13f, .34f),
            c + Vec3(.56f, .13f, -.34f), i < 2 ? red : white);
    }
    const Vec3 black(.03f, .03f, .035f), gold(.62f, .44f, .04f);
    const char* const link[3] = { "C", "B", "A" };
    for (int i = 0; i < 3; ++i) { board(small_, Vec3(kLinkX[i] + 14, 0, 1909), link[i], black, Vec3(1, .75f, .1f));
        board(small_, Vec3(kLinkX[i] - 14, 0, 1913), "09-27", kPaintRed, Vec3(1, 1, 1)); }
    for (float x : { 2780.0f, 3180.0f, 3440.0f }) board(small_, Vec3(x, 0, kTaxiZ + 15), "T", gold, Vec3(.05f, .05f, .05f));
    // Boards that count the runway that is left, in thousands of feet.
    const char* const left[2] = { "1", "2" };
    for (int i = 0; i < 2; ++i) board(small_, Vec3(x0 + 305 * (float)(i + 1), 0, z1 + 14), left[i], black, Vec3(1, 1, 1));
    // The fence that takes the blast: louvres leaning back, behind where they run up.
    NyPatches big(80, 500);
    for (int i = 0; i < 9; ++i) {
        const Vec3 c(3584, 0, kRunwayZ - 24 + 6.0f * (float)i);
        SimpleMeshData& m = big.at(c).of(NySkin::Metal);
        for (int j = 0; j < 4; ++j) { const Vec3 a = c + Vec3(.35f * (float)j, .22f + .32f * (float)j, 0);
            block(m, a, Vec3(.10f, .13f, 0), Vec3(-.013f, .010f, 0), Vec3(0, 0, 2.85f), j & 1 ? kWhite : kPaintRed); }
        for (float e : { -2.8f, 0.0f, 2.8f }) beam(m, c + Vec3(-.05f, 0, e), c + Vec3(1.2f, 1.36f, e), .05f, kSteel);
    }
    // The windsock's mast; the sock itself swings (planes()).
    const Vec3 s(kSockX, 0, kSockZ);
    NyPart& p = big.at(s);
    rod(p.of(NySkin::Enamel), s, s + kUp * (kSockY + .5f), .09f, .06f, kWhite, 8);
    rod(p.of(NySkin::Ironwork), s + kUp * kSockY + Vec3(-.06f, 0, 0), s + kUp * kSockY + Vec3(.05f, 0, 0), .1f, .1f, kIron, 8);
    block(p.glow, s + kUp * (kSockY + .62f), Vec3(.1f, 0, 0), Vec3(0, .1f, 0), Vec3(0, 0, .1f), red);
    for (int i = 0; i < 24; ++i) { const float a = TWO_PI * (float)i / 24, b = TWO_PI * (float)(i + 1) / 24;
        line(p, s + heading(a) * 5.5f, s + heading(b) * 5.5f, .7f, kPaintWhite, .03f); }
    out.solid(s + kUp * 3, Vec3(.1f, 3, .1f), Surface::Metal);
    lights.into(out); small_.into(out); big.into(out);
}

// ================================ the marsh ===================================
void marsh(NyDetail& out) {
    out.parts.emplace_back();
    NyPart& p = out.parts.back();
    SimpleMeshData& g = p.of(NySkin::Grass);
    // Three creeks wander through it; the land between them is four strips.
    auto creek = [](int i, float x) { const float t = (x - 3600) / 600;
        return 1838.0f + 78.0f * (float)i + 17 * std::sin(5.1f * t + 2.1f * (float)i) + 8 * std::sin(13 * t + (float)i); };
    auto wide = [](int i, float x) { const float t = (x - 3600) / 600; return 2.2f + 9.0f * t * t + 1.2f * std::sin(9 * t + 2 * (float)i); };
    auto low = [](float x, float z) { return .02f - .12f * saturate((x - 3600) / 600) + .05f * std::sin(x * .11f + z * .07f); };
    const int n = 40;
    for (int s = 0; s < 4; ++s)
        for (int i = 0; i < n; ++i) {
            const float xa = 3597 + 603.0f * (float)i / (float)n, xb = 3597 + 603.0f * (float)(i + 1) / (float)n;
            auto edge = [&](float x, bool hi) { return hi ? (s < 3 ? creek(s, x) - wide(s,
                x) : 2100 - 40 * sq((x - 3600) / 600) + 5 * std::sin(x * .05f)) : (s ? creek(s - 1, x) + wide(s - 1,
                x) : 1780 + 34 * sq((x - 3600) / 600) + 4 * std::sin(x * .06f)); };
            const float a0 = edge(xa, false), a1 = std::max(a0 + .8f, edge(xa, true)), b0 = edge(xb, false), b1 = std::max(b0 + .8f, edge(xb, true));
            const Vec3 tint = lerp(kReed, kSedge, .5f + .5f * std::sin((float)(i * 3 + s * 5))) * .8f, mud(.16f, .13f, .09f);
            for (int j = 0; j < 3; ++j) {
                auto at = [&](float x, float lo, float hi, int k) { const float z = lerpf(lo, hi, (float)k / 3.0f); return Vec3(x, low(x, z), z); };
                facing(g, kUp, at(xa, a0, a1, j), at(xb, b0, b1, j), at(xb, b0, b1, j + 1), at(xa, a0, a1, j + 1), tint * (.92f + .08f * (float)j));
            }
            for (int k = 0; k < 2; ++k) {                            // banks of mud down into the water
                const float o = k ? 1.0f : -1.0f, za = k ? a1 : a0, zb = k ? b1 : b0;
                facing(p.of(NySkin::Pavement), Vec3(0, 1, o), Vec3(xa, low(xa, za), za), Vec3(xb, low(xb, zb), zb), Vec3(xb, -1.4f, zb + o * 2.4f),
                    Vec3(xa, -1.4f, za + o * 2.4f), mud);
            }
            if (i == n - 1) facing(p.of(NySkin::Pavement), Vec3(1, 1, 0), Vec3(xb, low(xb, b0), b0), Vec3(xb, low(xb, b1), b1),
                Vec3(xb + 3, -1.4f, b1), Vec3(xb + 3, -1.4f, b0), mud);
        }
    // Reeds, thickest by the creeks: a tuft is four blades and a brown head.
    uint32_t rng = 0x3EEDu;
    for (int i = 0; i < 1500; ++i) {
        const float x = pick(rng, 3603, 4190);
        const int s = dice(rng, 3);
        const float o = rnd(rng) < .5f ? -1.0f : 1.0f, z = creek(s, x) + o * (wide(s, x) + .4f + 15 * sq(rnd(rng))), turn = pick(rng, 0, PI);
        const float high = std::fabs(z - kRunwayZ) < 62 ? pick(rng, .6f, 1.15f) : pick(rng, 1.3f, 2.4f);
        if (z < 1782 || z > 2090) continue;
        const Vec3 c(x, low(x, z) - .05f, z), col = lerp(kReed, kSedge, rnd(rng)) * pick(rng, .7f, 1.1f);
        for (int k = 0; k < 2; ++k) {
            const Vec3 r = heading(turn + HALF_PI * (float)k), f = cross(kUp, r), tip = c + kUp * high + r * pick(rng, -.3f, .5f);
            for (float e : { 1.0f, -1.0f }) tri(g, f * e, c - r * .5f, c + r * .5f, tip, col);
        }
    }
    // Lights on trestles, five to a row, a longer row where the pilots level their wings.
    SimpleMeshData &m = p.of(NySkin::Metal), &w = p.of(NySkin::Wood);
    for (int i = 0; i < 19; ++i) {
        const float x = 3622 + 30.0f * (float)i, half = i == 9 ? 11.0f : 2.4f;
        beam(w, Vec3(x, .78f, kRunwayZ - half - .4f), Vec3(x, .78f, kRunwayZ + half + .4f), .09f, kPlank);
        for (float z = -half; z <= half + .1f; z += i == 9 ? 5.5f : 4.8f) rod(w, Vec3(x, -1.8f, kRunwayZ + z), Vec3(x, .8f, kRunwayZ + z), .13f,
            .11f, kPlank * .6f, 6);
        const int k = i == 9 ? 13 : 5;
        for (int j = 0; j < k; ++j) {
            const Vec3 c(x, .9f, kRunwayZ + lerpf(-half, half, (float)j / (float)(k - 1)));
            block(m, c, Vec3(.10f, 0, 0), Vec3(0, .10f, 0), Vec3(0, 0, .12f), kIron);
            block(p.glow, c + Vec3(.13f, .06f, 0), Vec3(.03f, 0, 0), Vec3(0, .11f, 0), Vec3(0, 0, .13f), i < 3 ? Vec3(1, .1f, .06f) : Vec3(1, .97f,
                .88f));
        }
        if (i + 1 < 19) facing(w, kUp, Vec3(x, .70f, kRunwayZ - 3.6f), Vec3(x + 30, .70f, kRunwayZ - 3.6f), Vec3(x + 30, .70f, kRunwayZ - 2.8f),
            Vec3(x, .70f, kRunwayZ - 2.8f), kPlank * .9f);
        beam(w, Vec3(x, .64f, kRunwayZ - 3.7f), Vec3(x, .64f, kRunwayZ - 2.3f), .06f, kPlank * .7f); rod(w, Vec3(x, -1.8f, kRunwayZ - 3.2f),
            Vec3(x, .66f, kRunwayZ - 3.2f), .10f, .09f, kPlank * .6f, 6);
    }
}

// ================================= the fence ===================================
void fences(NyDetail& out) {
    NyPatches q(40, 65);
    auto run = [&](float x0, float z0, float x1, float z1, float high) {
        const Vec3 a(x0, 0, z0), b(x1, 0, z1), d = normalize(b - a);
        const float len = length(b - a);
        const Vec3 n = cross(kUp, d);
        for (float s = 0; s < len; s += 4) {
            const Vec3 p0 = a + d * s, p1 = a + d * std::min(len, s + 4);
            SimpleMeshData& m = q.at(lerp(p0, p1, .5f)).of(NySkin::Metal);
            beam(m, p0, p0 + kUp * high, .032f, kSteel);
            for (float y : { .12f, high - .03f }) beam(m, p0 + kUp * y, p1 + kUp * y, .014f, kSteel * 1.3f);
            for (int k = 1; k < 9; ++k) {                            // the mesh, as few flat wires: the eye fills in the rest
                const Vec3 w0 = k < 5 ? p0 + kUp * (high * .19f * (float)k + .06f) : lerp(p0, p1, .2f * (float)(k - 4)) + kUp * .1f,
                    w1 = k < 5 ? p1 + kUp * (high * .19f * (float)k + .06f) : w0 + kUp * (high - .15f), t = k < 5 ? kUp * .010f : d * .010f;
                for (float e : { 1.0f, -1.0f }) facing(m, n * e, w0 - t, w1 - t, w1 + t, w0 + t, kSteel * 1.3f);
            }
            if (high > 2) beam(m, p0 + kUp * high, p0 + kUp * (high + .3f) + cross(kUp, d) * .22f, .02f, kSteel);
        }
        out.solid((a + b) * .5f + kUp * (.5f * high), Vec3(.5f * (x1 - x0) + .05f, .5f * high, .5f * (z1 - z0) + .05f), Surface::ThinMetal);
    };
    run(2492, 1764, 2695, 1764, 2.3f); run(2705, 1764, 2806, 1764, 2.3f); run(2806, 1764, 2806, 1806, 2.3f); run(2806, 1806, 2900, 1806, 2.3f);
    run(3087.6f, 1785, 3112, 1785, 2.3f); run(3112, 1785, 3112, 1806, 2.3f); run(3112, 1806, 3204, 1806, 2.3f); run(3204, 1764, 3204, 1806, 2.3f);
    run(3204, 1764, 3597, 1764, 2.3f);
    run(2492, 1764, 2492, 1884, 2.3f); run(2492, 1884, 2492, 1998.5f, 1.3f); run(3597, 1764, 3597, 1884, 2.3f); run(3597, 1884, 3597, 1998.5f, 1.3f);
    run(2492, 1998.5f, 3597, 1998.5f, 1.3f);
    // The gate the lorries use: a hut, two arms, both up.
    const Vec3 hut(2692.4f, 0, 1768.6f);
    NyPart& p = q.at(hut);
    SimpleMeshData& m = p.of(NySkin::Metal);
    box(m, hut + kUp * .55f, Vec3(1.1f, .55f, 1.3f), Vec3(.10f, .24f, .30f)); box(m, hut + kUp * 1.65f, Vec3(1.02f, .55f, 1.22f), kPane);
    box(m, hut + kUp * 2.32f, Vec3(1.4f, .12f, 1.6f), kWhite);
    out.solid(hut + kUp * 1.2f, Vec3(1.1f, 1.2f, 1.3f), Surface::Metal);
    for (float e : { -1.0f, 1.0f }) {
        const Vec3 f(2700 + e * 4.4f, 0, 1765.2f);
        box(m, f + kUp * .5f, Vec3(.2f, .5f, .25f), kPaintYellow);
        const Vec3 tip = f + Vec3(-e * .55f, 5.0f, 0);
        for (int i = 0; i < 6; ++i) beam(m, lerp(f + kUp * .95f, tip, (float)i / 6), lerp(f + kUp * .95f, tip, (float)(i + 1) / 6), .05f,
            i & 1 ? kPaintRed : kWhite);
    }
    nykit::text(p.of(NySkin::Metal), Vec3(2692.4f, 2.5f, 1767.0f), Vec3(0, 0, -1), .34f, "GATE 2", kPaintRed, .03f);
    q.into(out);
}

// ================================= the apron ====================================
void apron(NyDetail& out) {
    NyPart g;
    for (float x = kApronX0; x < kApronX1 - 1; x += 90) mat(g.of(NySkin::RoadSlab), x, kApronZ0, x + 90, kApronZ1, kTop, kSlab);
    mat(g.of(NySkin::RoadSlab), 2552, 1811, kApronX0, kApronZ1, kTop, kSlab * .93f);
    // joints between the slabs
    for (float x = 2560; x < kApronX1; x += 15) lay(g, x - .03f, kApronZ0, x + .03f, kApronZ1, Vec3(.12f, .12f, .11f), kTop + .010f);
    for (float z = 1828; z < 1880; z += 15) lay(g, 2552, z - .03f, kApronX1, z + .03f, Vec3(.12f, .12f, .11f), kTop + .012f);
    // The service road by the building, and where people cross it.
    for (float x = 2880; x < 3095; x += 43) for (float z : { 1814.9f, 1821.0f }) lay(g, x, z - .06f, x + 43, z + .06f, kPaintWhite);
    for (float x : { kWalkX[0], .5f * (kStandX[2] + kStandX[3]), kWalkX[1] }) for (float z = 1815.4f; z < 1820.8f; z += 1.1f) lay(g, x - 1.5f, z,
        x + 1.5f, z + .55f, kPaintWhite);
    static const char* const number[kStands] = { "1", "2", "3", "4", "5", "6" };
    for (int i = 0; i < kStands; ++i) {
        const float x = kStandX[i];
        along(g, Way({ Vec3(x - 34, 0, kTaxiZ), Vec3(x, 0, kTaxiZ), Vec3(x, 0, kNoseZ + 8) }, { 22 }), .20f, kPaintYellow);
        for (float d : { 8.6f, 12.4f, 15.0f }) lay(g, x - 1.1f, kNoseZ + d, x + 1.1f, kNoseZ + d + .22f, kPaintYellow);
        flatText(g.paint, Vec3(x + 3.2f, kMark, kNoseZ + 20), Vec3(0, 0, -1), 2.6f, .16f, number[i], marking(kPaintYellow));
        for (float e : { -1.0f, 1.0f }) {                            // red: keep off, a wing comes through here
            const float s = x + e * 16.4f;
            for (float z = 1823; z < 1868; z += 9) lay(g, s - .07f, z, s + .07f, z + 6, kPaintRed);
            line(g, Vec3(x + e * 2.4f, 0, 1823), Vec3(s, 0, 1823), .14f, kPaintRed);
        }
    }
    out.parts.push_back(std::move(g));

    // ---- what is parked and does not leave
    NyPatches big(80, 500), little(60, 210), small_(60, 100);     // airliners; what the club flies; things on the slab
    auto still = [&](const Vec3& at, float yaw, AirKind k, int livery, bool gear) {
        NyPart one;
        airframe(one, k, liveryOf(livery));
        if (gear) for (int j = 0; j < 3; ++j) { NyPart w; wheels(w, k, j); append(one, w, nykit::pose(hinge(k, j), 0)); }
        Vec3 hub[2];
        for (int j = 0, n = engines(k, hub); j < n; ++j) { NyPart w; propeller(w, k); append(one, w, nykit::pose(hub[j], 0)); }
        append((k == AirKind::Light ? little : big).at(at), one, nykit::pose(at, yaw));
        const Shape& s = shapeOf(k);
        const Vec3 f = heading(yaw), r = cross(kUp, f);
        const float l = .5f * (s.nose - s.tail) - .8f, low = k == AirKind::Light ? .5f : s.axle - s.radius, hi = s.axle + .8f * s.radius,
            w = .85f * s.radius;
        out.solid(at + f * (.5f * (s.nose + s.tail)) + kUp * (.5f * (low + hi)), Vec3(std::fabs(f.x) * l + std::fabs(r.x) * w, .5f * (hi - low),
            std::fabs(f.z) * l + std::fabs(r.z) * w), Surface::ThinMetal);
        if (!gear) return;
        out.solid(at + kUp * (.5f * low), Vec3(std::fabs(r.x) * 2.6f + .4f, .5f * low, std::fabs(r.z) * 2.6f + .4f), Surface::Metal);
    };
    still(Vec3(kStandX[0], 0, kNoseZ + 17), PI, AirKind::Jet, 6, true);
    still(Vec3(3150, 0, 1846), PI, AirKind::Business, 7, true);
    for (int i = 0; i < 5; ++i) still(Vec3(3222 + 13.5f * (float)i, 0, 1842 + (i & 1 ? 14.0f : 0.0f)), i % 3 == 2 ? 0 : PI, AirKind::Light,
        i % 2 ? 5 : 7, false);
    for (int i = 0; i < 5; ++i) for (float e : { -4.4f, 4.4f }) {   // ropes to rings in the slab
        const Vec3 c(3222 + 13.5f * (float)i + e, 0, 1842 + (i & 1 ? 14.0f : 0.0f));
        rod(small_.at(c).of(NySkin::Metal), c, c + Vec3(0, 2.05f, 0), .015f, .015f, kPlank, 4);
    }
    // A helicopter on its ring.
    {
        const Vec3 c(3180, 0, 1852);
        NyPart h;
        SimpleMeshData& m = h.of(NySkin::Metal);
        const Vec3 body(.08f, .18f, .34f);
        spindle(m, Vec3(0, 1.75f, 0), { { -7.2f, .10f, .55f }, { -2.4f, .28f, .35f }, { -1.1f, .85f, .10f }, { .9f, .95f, 0 }, { 2.2f, .62f, -.15f },
            { 2.9f, .03f, -.3f } }, 14, [&](float z, float a) { return z > 1.1f && std::cos(a) > -.35f ? Vec3(.045f, .06f,
            .08f) : std::cos(a) < -.3f ? kWhite : body; });
        for (float k : { 1.0f, -1.0f }) {
            facing(m, Vec3(k, .2f, 0), Vec3(k * .97f, 1.75f, -.6f), Vec3(k * .985f, 1.75f, .75f), Vec3(k * .80f, 2.38f, .55f),
                Vec3(k * .80f, 2.38f, -.5f), Vec3(.045f, .06f, .08f));
            rod(m, Vec3(k * 1.15f, .12f, -1.9f), Vec3(k * 1.15f, .12f, 1.9f), .06f, .06f, kIron, 6);
            for (float z : { -.9f, .9f }) beam(m, Vec3(k * .5f, 1.1f, z), Vec3(k * 1.15f, .12f, z), .045f, kIron);
        }
        rod(m, Vec3(0, 2.6f, -.1f), Vec3(0, 3.15f, -.1f), .16f, .10f, kSteel, 8);
        for (int i = 0; i < 4; ++i) { const Vec3 d = heading(.6f + HALF_PI * (float)i), s = cross(kUp, d);
            block(m, Vec3(0, 3.12f, -.1f) + d * 2.7f - kUp * .06f, d * 2.6f - kUp * .10f, kUp * .02f, s * .15f, kIron); }
        block(m, Vec3(.16f, 2.75f, -7.0f), Vec3(.02f, 0, 0), Vec3(0, .85f, .3f), Vec3(0, -.02f, .07f), kWhite);
        block(m, Vec3(0, 2.8f, -6.9f), Vec3(.04f, 0, 0), Vec3(0, .7f, -.45f), Vec3(0, .15f, .3f), body);
        append(little.at(c), h, nykit::pose(c, 2.5f));
        NyPart& f = little.at(c);
        for (int i = 0; i < 28; ++i) line(f, c + heading(TWO_PI * (float)i / 28) * 7, c + heading(TWO_PI * (float)(i + 1) / 28) * 7, .4f,
            kPaintYellow);
        flatText(f.paint, c + Vec3(0, kMark, 3.8f), Vec3(0, 0, -1), 2.4f, .2f, "H", marking(kPaintWhite));
        out.solid(c + kUp * 1.4f, Vec3(1.2f, 1.4f, 1.4f), Surface::ThinMetal);
    }
    // Trolleys, chocks, cones, a rank of empty carts, a fuel lorry with its hose out.
    uint32_t rng = 0xA9207u;
    for (int i = 0; i < 5; ++i) { NyPart one; const Vec3 c(3126 + 3.1f * (float)i, 0, 1818.5f); cart(one, 91u + (uint32_t)i);
        append(small_.at(c), one, nykit::pose(c, HALF_PI)); }
    out.solid(Vec3(3132.2f, .85f, 1818.5f), Vec3(7.6f, .85f, .75f), Surface::Metal);
    { NyPart one; const Vec3 c(3146, 0, 1818.5f); tractor(one); append(small_.at(c), one, nykit::pose(c, HALF_PI)); }
    for (int i = 0; i < kStands; ++i) for (float e : { -1.0f, 1.0f }) for (float z : { 1826.0f, 1850.0f }) {
        const Vec3 c(kStandX[i] + e * 16.4f + pick(rng, -.2f, .2f), kTop, z + pick(rng, -.4f, .4f));
        lathe(small_.at(c).of(NySkin::Plaster), c, { { .19f, 0 }, { .13f, .04f }, { .03f, .63f } }, kPaintRed + Vec3(.1f, .12f, 0), 7);
    }
    {
        const Vec3 c(kStandX[0] + 9, 0, 1846);
        NyPart t;
        SimpleMeshData& m = t.of(NySkin::Metal);
        slabbed(m, { Vec3(0, .45f, 2.2f), Vec3(0, .45f, 4.2f), Vec3(0, 1.4f, 4.3f), Vec3(0, 2.4f, 3.9f), Vec3(0, 2.4f, 2.2f) }, 1.15f, kWhite);
        block(m, Vec3(0, .62f, -.5f), Vec3(.9f, 0, 0), Vec3(0, .1f, 0), Vec3(0, 0, 3.6f), kIron);
        facing(m, Vec3(0, .3f, 1), Vec3(-1, 1.45f, 4.31f), Vec3(1, 1.45f, 4.31f), Vec3(1, 2.25f, 3.98f), Vec3(-1, 2.25f, 3.98f), kPane);
        spindle(m, Vec3(0, 1.65f, 0), { { -4.0f, .7f, 0 }, { -3.8f, .98f, 0 }, { 1.7f, .98f, 0 }, { 1.9f, .7f, 0 } }, 16,
            [](float, float a) { return std::fabs(std::sin(a)) > .95f ? Vec3(.55f, .06f, .04f) : Vec3(.62f, .62f, .60f); });
        for (float e : { -1.0f, 1.0f }) for (float z : { 3.2f, -1.9f, -3.1f }) tyre(t, Vec3(e * .95f, .48f, z), .48f, .16f);
        nykit::text(m, Vec3(1.02f, 1.5f, -1.0f), Vec3(1, 0, 0), .4f, "FLAMMABLE", kPaintRed); nykit::text(m, Vec3(-1.02f, 1.5f, -1.0f),
            Vec3(-1, 0, 0), .4f, "FLAMMABLE", kPaintRed);
        append(big.at(c), t, nykit::pose(c, 0));
        out.solid(c + kUp * 1.3f, Vec3(1.15f, 1.3f, 4.1f), Surface::Metal);
        Vec3 last = c + Vec3(-1, .7f, -.5f);
        for (int i = 1; i <= 8; ++i) { const float u = (float)i / 8; const Vec3 q = Vec3(lerpf(c.x - 1, kStandX[0] + 5.5f, u),
            i == 8 ? 2.2f : .10f + .5f * sq(1 - u) * (i < 3 ? 1.0f : 0.0f), 1845.5f - .9f * std::sin(u * 7));
            rod(small_.at(c).of(NySkin::Ironwork), last, q, .05f, .05f, kIron, 5); last = q; }
    }
    // The covered walks: posts, a curved roof, glass to the shoulder; the road is left open.
    for (float x : kWalkX) {
        NyPart& p = big.at(Vec3(x, 0, 1825));
        SimpleMeshData& m = p.of(NySkin::Metal);
        const float z0 = kWallZ + .02f, z1 = kWalkZ1;
        for (int i = 0; i < 6; ++i) {                                // the roof, in six strips over an arch
            auto at = [&](int k) { const float a = PI * ((float)k / 6 - .5f); return Vec3(x + 1.9f * std::sin(a), 2.75f + .55f * std::cos(a), 0); };
            const Vec3 a = at(i), b = at(i + 1), n = normalize(Vec3(a.x + b.x - 2 * x, 1.6f, 0));
            for (float s : { 1.0f, -1.0f }) facing(m, n * s, a + Vec3(0, s > 0 ? .05f : 0, z0), b + Vec3(0, s > 0 ? .05f : 0, z0),
                b + Vec3(0, s > 0 ? .05f : 0, z1), a + Vec3(0, s > 0 ? .05f : 0, z1), s > 0 ? Vec3(.10f, .30f, .33f) : kWhite);
        }
        for (float z = z0 + .3f; z < z1; z += 4.2f) for (float e : { -1.0f, 1.0f }) rod(m, Vec3(x + e * 1.75f, 0, z), Vec3(x + e * 1.75f, 2.78f, z),
            .05f, .05f, kWhite, 6);
        for (float e : { -1.0f, 1.0f }) {
            for (float s : { 1.0f, -1.0f }) facing(m, Vec3(s, 0, 0), Vec3(x + e * 1.75f + s * .015f, .25f, 1823.2f), Vec3(x + e * 1.75f + s * .015f,
                .25f, z1 - .2f), Vec3(x + e * 1.75f + s * .015f, 1.35f, z1 - .2f), Vec3(x + e * 1.75f + s * .015f, 1.35f, 1823.2f),
                Vec3(.16f, .22f, .24f));
            beam(m, Vec3(x + e * 1.75f, 1.38f, 1823.2f), Vec3(x + e * 1.75f, 1.38f, z1 - .2f), .03f, kWhite);
            if (e * (x - 2990) < 0) continue;                        // the side of the stands it serves stays open
            out.solid(Vec3(x + e * 1.75f, .7f, .5f * (1823.2f + z1)), Vec3(.04f, .7f, .5f * (z1 - 1823.4f)), Surface::Glass);
        }
        for (float z : { 1818.0f, 1826.0f, 1834.0f }) block(p.glow, Vec3(x, 3.22f, z), Vec3(.08f, 0, 0), Vec3(0, .03f, 0), Vec3(0, 0, .9f),
            kCool * .9f);
        out.lamps.push_back({ Vec3(x, 3.0f, 1828), kCool, 150, 13 });
    }
    // Floodlights on masts by the building's wall, clear of everything that flies.
    for (float x : { 2868.0f, 2948.0f, 3026.0f, 3108.0f, 3215.0f }) {
        const Vec3 c(x, 0, 1813.6f);
        NyPart& p = big.at(c);
        SimpleMeshData& m = p.of(NySkin::Metal);
        rod(m, c, c + kUp * 14, .20f, .11f, kSteel * 1.4f, 8);
        beam(m, c + Vec3(-1.5f, 13.9f, 0), c + Vec3(1.5f, 13.9f, 0), .07f, kSteel);
        for (int i = 0; i < 4; ++i) { const Vec3 l = c + Vec3(-1.2f + .8f * (float)i, 14.1f, .22f);
            block(m, l, Vec3(.28f, 0, 0), Vec3(0, .20f, .10f), Vec3(0, -.05f, .10f), kIron);
            facing(p.glow, Vec3(0, -.5f, 1), l + Vec3(-.25f, -.24f, .10f), l + Vec3(.25f, -.24f, .10f), l + Vec3(.25f, .13f, .24f),
            l + Vec3(-.25f, .13f, .24f), Vec3(1, .95f, .82f)); }
        out.solid(c + kUp * 7, Vec3(.2f, 7, .2f), Surface::Metal);
        CityLamp l;
        l.pos = c + Vec3(0, 13.2f, 4); l.color = Vec3(1, .94f, .80f); l.intensity = 900; l.range = 42; l.outerDeg = 72;
        out.lamps.push_back(l);
    }
    place(out, NyUse::Look, Vec3(2700, 0, 1822), "Marsh Point Airfield: runway 09-27, 1010 metres", 0, 0, 2.0f);
    big.into(out); little.into(out); small_.into(out);
}

// ================================ the public side ===============================
void parking(NyDetail& out) {
    NyPart g;
    NyPatches cars(40, 85), small_(80, 120);
    uint32_t rng = 0xCA25u;
    static const Vec3 paint[7] = { { .50f, .51f, .52f }, { .06f, .07f, .09f }, { .40f, .05f, .04f }, { .06f, .13f, .28f }, { .62f, .61f, .57f },
        { .10f, .22f, .17f }, { .36f, .30f, .20f } };
    auto car = [&](const Vec3& c, float yaw, const Vec3& col, bool taxi) {
        NyPart one;
        motorCar(one, col, taxi);
        append(cars.at(c), one, nykit::pose(c, yaw));
        const Vec3 f = heading(yaw);
        out.solid(c + kUp * .72f, Vec3(std::fabs(f.x) * 2.25f + std::fabs(f.z) * .9f, .72f, std::fabs(f.z) * 2.25f + std::fabs(f.x) * .9f),
            Surface::Metal);
    };
    const float lot[2][2] = { { 2809, 2874 }, { 3115, 3201 } };
    for (const auto& l : lot) {
        mat(g.of(NySkin::Asphalt), l[0], 1763, l[1], 1804, kTop, kTar * 1.1f);
        const int n = (int)((l[1] - l[0] - 12) / 2.8f);
        for (float z : { 1769.0f, 1787.0f, 1801.0f })
            for (int i = 0; i <= n; ++i) {
                const float x = l[0] + 10 + 2.8f * (float)i;
                lay(g, x - .06f, z - 2.4f, x + .06f, z + 2.4f, kPaintWhite);
                if (i < n && rnd(rng) < .62f) car(Vec3(x + 1.4f, 0, z + pick(rng, -.25f, .25f)), rnd(rng) < .5f ? 0 : PI, paint[dice(rng, 7)], false);
            }
        for (float x : { l[0] + 20, l[1] - 16 }) { NyPart& p = small_.at(Vec3(x, 0, 1794)); lampPost(out, p, Vec3(x, 0, 1794), 6.2f, kIron,
            Vec3(1, .86f, .62f), 200); }
        for (float z : { 1778.0f, 1794.6f }) for (float x = l[0] + 16; x < l[1] - 12; x += 22) { line(g, Vec3(x, 0, z), Vec3(x + 3, 0, z), .16f,
            kPaintWhite); for (float e : { -.6f, .6f }) line(g, Vec3(x + 2.2f, 0, z + e), Vec3(x + 3, 0, z), .16f, kPaintWhite); }
        // The way in: a ticket post under an arm, and the word for it.
        const Vec3 t(l[0] + 5, 0, 1764.5f);
        NyPart& p = small_.at(t);
        box(p.of(NySkin::Metal), t + kUp * .6f, Vec3(.25f, .6f, .2f), kPaintYellow); beam(p.of(NySkin::Metal), t + kUp * 1.0f,
            t + Vec3(-.5f, 3.8f, 0), .045f, kWhite);
        for (float e : { -.9f, .9f }) beam(p.of(NySkin::Ironwork), t + Vec3(2.2f + e, 0, .4f), t + Vec3(2.2f + e, 2.6f, .4f), .05f, kIron);
        box(p.of(NySkin::Metal), t + Vec3(2.2f, 3.0f, .4f), Vec3(1.3f, .42f, .06f), Vec3(.04f, .14f, .36f));
        nykit::text(p.of(NySkin::Enamel), t + Vec3(2.2f, 2.8f, .33f), Vec3(0, 0, -1), .4f, "PARK", kWhite);
        out.solid(t + kUp * .6f, Vec3(.25f, .6f, .2f), Surface::Metal);
    }
    // The taxi rank: a lane of its own before the canopy, off the road.
    mat(g.of(NySkin::Asphalt), 2880, 1762.4f, 3108, 1766.4f, kTop, kTar);
    for (float x = 2884; x < 3104; x += 11) lay(g, x, 1762.45f, x + 6, 1762.6f, kPaintYellow);
    flatText(g.paint, Vec3(2960, kMark, 1764.4f), Vec3(1, 0, 0), 2.6f, .14f, "TAXI", marking(kPaintYellow));
    for (int i = 0; i < 6; ++i) car(Vec3(2972 + 6.6f * (float)i, 0, 1764.5f), HALF_PI, Vec3(.68f, .46f, .04f), true);
    for (int i = 0; i < 3; ++i) { car(Vec3(2902 + 14.0f * (float)i, 0, 1764.5f), HALF_PI, paint[dice(rng, 7)], false); }
    out.parts.push_back(std::move(g));
    cars.into(out); small_.into(out);
}
}}} // namespace pm::queenspart
