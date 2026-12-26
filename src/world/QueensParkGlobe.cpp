// QueensParkGlobe.cpp - what the fair left behind: the steel globe in its basin, the
// avenue of pools that leads to it, the pavilion without a roof and its three towers.
#include "QueensParkKit.h"

namespace pm { namespace queenspart { namespace qpark {
namespace {
// ---- the globe ------------------------------------------------------------------
struct LL { short lon, lat; };
// The coasts, by hand and by eye, a corner every thousand kilometres or so.
const LL kLands[] = {
    { -165, 65 }, { -155, 71 }, { -125, 70 }, { -95, 72 }, { -82, 62 }, { -92, 57 }, { -80, 52 }, { -76, 62 }, { -62, 58 }, { -55, 51 }, { -66, 44 },
        { -75, 37 }, { -81, 26 }, { -84, 30 }, { -97, 27 }, { -96, 19 },
    { -88, 21 }, { -83, 11 }, { -78, 8 }, { -88, 14 }, { -105, 20 }, { -113, 31 }, { -124, 42 }, { -125, 49 }, { -136, 58 }, { -152, 60 }, { 0, 99 },
    { -78, 8 }, { -72, 12 }, { -60, 9 }, { -50, 1 }, { -35, -6 }, { -39, -16 }, { -48, -26 }, { -57, -37 }, { -65, -43 }, { -68, -54 }, { -74, -50 },
        { -72, -32 }, { -71, -18 }, { -81, -5 }, { 0, 99 },
    { -16, 15 }, { -10, 30 }, { -5, 36 }, { 10, 37 }, { 20, 31 }, { 32, 31 }, { 43, 12 }, { 51, 11 }, { 40, -5 }, { 40, -16 }, { 33, -26 },
        { 26, -34 }, { 18, -34 }, { 12, -17 }, { 9, 0 }, { 5, 5 }, { -8, 5 }, { 0, 99 },
    { -9, 38 }, { -9, 43 }, { -1, 45 }, { 2, 51 }, { 8, 55 }, { 6, 62 }, { 15, 69 }, { 28, 71 }, { 45, 67 }, { 70, 73 }, { 105, 77 }, { 140, 73 },
        { 178, 68 }, { 163, 60 }, { 157, 51 }, { 155, 59 }, { 137, 54 }, { 128, 40 },
    { 127, 35 }, { 121, 39 }, { 122, 30 }, { 108, 21 }, { 109, 12 }, { 103, 2 }, { 99, 9 }, { 94, 17 }, { 87, 21 }, { 80, 14 }, { 77, 8 },
        { 72, 20 }, { 60, 25 }, { 44, 13 }, { 35, 29 }, { 36, 36 }, { 27, 37 }, { 23, 37 }, { 14, 45 },
    { 17, 40 }, { 12, 42 }, { 3, 43 }, { -1, 37 }, { 0, 99 },
    { 114, -22 }, { 122, -18 }, { 131, -12 }, { 137, -16 }, { 142, -11 }, { 146, -19 }, { 153, -27 }, { 150, -37 }, { 140, -38 }, { 131, -32 },
        { 116, -35 }, { 0, 99 },
    { -73, 78 }, { -30, 83 }, { -18, 75 }, { -40, 61 }, { -53, 66 }, { 0, 99 }, { -6, 50 }, { 1, 52 }, { -2, 58 }, { -7, 57 }, { 0, 99 },
        { 131, 32 }, { 141, 36 }, { 144, 44 }, { 137, 37 }, { 0, 99 },
    { 44, -24 }, { 50, -15 }, { 47, -25 }, { 0, 99 }, { 109, 1 }, { 117, 6 }, { 116, -4 }, { 0, 99 }, { 95, 5 }, { 105, -4 }, { 103, -5 }, { 0, 99 },
        { 131, -2 }, { 150, -10 }, { 140, -8 }, { 0, 99 }, { 167, -45 }, { 175, -36 }, { 177, -39 }, { 0, 99 } };

// Degrees inland of the nearest coast; less than nothing at sea.
float inland(float lon, float lat) {
    float best = -(lat + 71 + 3 * std::sin(lon * .05f));                        // the ice at the bottom
    const size_t n = sizeof kLands / sizeof *kLands;
    for (size_t a = 0; a < n;) {
        size_t b = a;
        while (kLands[b].lat < 90) ++b;
        bool in = false;
        float edge = 1e9f;
        for (size_t i = a, j = b - 1; i < b; j = i++) {
            const float x0 = kLands[j].lon, y0 = kLands[j].lat, x1 = kLands[i].lon, y1 = kLands[i].lat;
            if ((y0 > lat) != (y1 > lat) && lon < x0 + (x1 - x0) * (lat - y0) / (y1 - y0)) in = !in;
            const float t = clampf(((lon - x0) * (x1 - x0) + (lat - y0) * (y1 - y0)) / (sq(x1 - x0) + sq(y1 - y0)), 0, 1);
            edge = std::min(edge, std::sqrt(sq(lon - x0 - t * (x1 - x0)) + sq(lat - y0 - t * (y1 - y0))));
        }
        best = std::max(best, in ? edge : -edge);
        a = b + 1;
    }
    return best;
}
Vec3 onGlobe(float lon, float lat) {                                            // leaning as the earth does
    const float a = lon * PI / 180, b = lat * PI / 180, k = 23.4f * PI / 180;
    const Vec3 v(std::cos(b) * std::sin(a), std::sin(b), -std::cos(b) * std::cos(a));
    return Vec3(v.x * std::cos(k) + v.y * std::sin(k), v.y * std::cos(k) - v.x * std::sin(k), v.z);
}
}

void globe(Grounds& g) {
    const Vec3 c(kGlobeX, kGlobeY, kGlobeZ), foot(kGlobeX, 0, kGlobeZ);
    Mesh& m = g.far_(foot, S::Metal);
    // Ribs: every fifteen degrees, the equator and the tropics heavier.
    for (int i = 0; i < 24; ++i)
        for (int k = 0; k < 20; ++k) {
            const float a = 15.0f * (float)i, b0 = -80.0f + 8.0f * (float)k;
            beam(m, c + onGlobe(a, b0) * kGlobeR, c + onGlobe(a, b0 + 8) * kGlobeR, i % 6 ? .085f : .14f, kStainless);
        }
    for (int k = -5; k <= 5; ++k)
        for (int i = 0; i < 48; ++i) beam(m, c + onGlobe(7.5f * (float)i, 15.0f * (float)k) * kGlobeR, c + onGlobe(7.5f * (float)i + 7.5f,
            15.0f * (float)k) * kGlobeR, k ? .085f : .17f, kStainless);
    for (float s : { -80.0f, 80.0f }) for (int i = 0; i < 16; ++i) beam(m, c + onGlobe(22.5f * (float)i, s) * kGlobeR,
        c + onGlobe(22.5f * (float)i + 22.5f, s) * kGlobeR, .12f, kStainless);
    // The lands, cut to their coasts cell by cell; two skins, for one sees through to the far side.
    const float step = 3;
    std::vector<float> field((size_t)(121 * 61));
    for (int y = 0; y <= 60; ++y) for (int x = 0; x <= 120; ++x) field[(size_t)(y * 121 + x)] = inland(-180 + step * (float)x, -90 + step * (float)y);
    for (int y = 1; y < 60; ++y)
        for (int x = 0; x < 120; ++x) {
            const float f[4] = { field[(size_t)(y * 121 + x)], field[(size_t)(y * 121 + x + 1)], field[(size_t)(y * 121 + 122 + x)],
                field[(size_t)(y * 121 + 121 + x)] };
            Vec3 q[8];
            int n = 0;
            for (int k = 0; k < 4; ++k) {
                auto at = [&](int j) { return Vec3(-180 + step * (float)(x + (j == 1 || j == 2)), -90 + step * (float)(y + (j > 1)), 0); };
                const int j = (k + 1) % 4;
                if (f[k] > 0) q[n++] = at(k);
                if ((f[k] > 0) != (f[j] > 0)) q[n++] = lerp(at(k), at(j), clampf(f[k] / (f[k] - f[j]), .04f, .96f));
            }
            if (n < 3) continue;
            Vec3 mid;
            for (int k = 0; k < n; ++k) mid += q[k] * (1 / (float)n);
            const Vec3 out = onGlobe(mid.x, mid.y), hills = Vec3(.56f, .59f, .62f) * (.84f + .16f * std::sin(mid.x * .31f) * std::sin(mid.y * .37f));
            for (int side = 0; side < 2; ++side) {
                const float r = kGlobeR + (side ? .10f : .20f);
                auto p = [&](int k) { return c + onGlobe(q[k].x, q[k].y) * r; };
                const Vec3 o = side ? -out : out, col = side ? hills * .62f : hills;
                if (n == 4) facing(m, o, p(0), p(1), p(2), p(3), col);
                else for (int k = 1; k + 1 < n; ++k) tri(m, o, p(0), p(k), p(k + 1), col);
            }
        }
    // Three orbits, held off by wires.
    const Vec3 tilt[3] = { Vec3(.35f, .92f, .15f), Vec3(-.55f, .75f, .38f), Vec3(.12f, .60f, -.79f) };
    for (int k = 0; k < 3; ++k) {
        const Vec3 n = normalize(tilt[k]), x = normalize(cross(n, Vec3(0, 0, 1))), y = cross(n, x);
        const float r = 20.2f + .75f * (float)k;
        for (int i = 0; i < 72; ++i) {
            auto at = [&](int j) { const float a = TWO_PI * (float)j / 72; return c + (x * std::cos(a) + y * std::sin(a)) * r; };
            beam(m, at(i), at(i + 1), .11f, kStainless * 1.15f);
            if (i % 12 == 0) beam(m, at(i), c + normalize(at(i) - c) * kGlobeR, .02f, kStainless);
        }
        ball(m, c + (x * std::cos(1.1f * (float)k + .6f) + y * std::sin(1.1f * (float)k + .6f)) * r, Vec3(.42f, .42f, .42f), kStainless * 1.3f, 5, 8);
    }
    // The stand: three blades of steel that open out of one foot to a cradle.
    for (int k = 0; k < 3; ++k) {
        const Vec3 u = heading(TWO_PI * (float)k / 3 + .5f), w = cross(kUp, u);
        Vec3 last;
        for (int i = 0; i <= 8; ++i) {
            const float t = (float)i / 8, r = 2.2f + 6.1f * t * t;
            const Vec3 p = foot + u * r + kUp * (.3f + 5.6f * std::pow(t, .8f));
            if (i) for (float s : { -1.0f, 1.0f }) beam(m, last + w * (s * (1.1f - .9f * t)), p + w * (s * (.9f * (1 - t) + .1f)), .24f,
                kStainless * .9f);
            last = p;
        }
    }
    hoop(m, foot + kUp * 5.95f, Vec3(8.3f, 0, 0), Vec3(0, 0, 8.3f), .22f, kStainless * .9f, 30);
    Mesh& st = g.far_(foot, S::Stone);
    lathe(st, foot, { { 6.2f, 0 }, { 6.0f, .7f }, { 4.4f, .95f }, { 4.2f, 1.5f }, { 0, 1.5f } }, kConcrete, 24);
    g.d.solid(foot + kUp * .75f, Vec3(4.3f, .75f, 4.3f));
    // The basin: a coping broad enough to sit on, water over tiles, a ring of nozzles.
    const int n = 72;
    for (int i = 0; i < n; ++i) {
        const Vec3 a = onRing(foot, 1, (float)i, (float)n) - foot, b = onRing(foot, 1, (float)i + 1, (float)n) - foot, o = a + b;
        const float in = kBasinR, ex = kBasinR + .75f, y = .55f;
        const Vec3 col = kGranite * (i & 1 ? 1.12f : 1.0f);
        facing(st, kUp, foot + a * in + kUp * y, foot + b * in + kUp * y, foot + b * ex + kUp * y, foot + a * ex + kUp * y, col * 1.15f);
        facing(st, o, foot + a * ex, foot + b * ex, foot + b * ex + kUp * y, foot + a * ex + kUp * y, col);
        facing(st, -o, foot + a * in, foot + b * in, foot + b * in + kUp * y, foot + a * in + kUp * y, col * .8f);
        if (i % 3 == 0) lathe(g.of(foot + a * 20, S::Metal), foot + a * 21.5f, { { .10f, .3f }, { .07f, .62f }, { .04f, .78f }, { 0, .78f } },
            kIron * 2, 6);
    }
    g.disc(foot, 6.0f, 15.0f, kBasinY, Vec3(.05f, .11f, .13f), S::Pavement, NyFinish::Basin);
    g.disc(foot, 15.0f, kBasinR, kBasinY, Vec3(.08f, .16f, .17f), S::Pavement, NyFinish::Basin, 72);
    ringSolid(g.d, foot, kBasinR + .38f, .37f, .55f, 60);
    // Round it: flags, a band of darker stone with the names of who came, lamps under the steel.
    g.disc(foot, kBasinR + .75f, 29.0f, .046f, kFlag, S::Pavement, NyFinish::Flagstone, 72);
    g.disc(foot, 29.0f, 30.2f, .046f, kGranite * .55f, S::Pavement, NyFinish::Flagstone, 72);
    g.disc(foot, 30.2f, 36.0f, .046f, kFlag * .94f, S::Pavement, NyFinish::Flagstone, 72);
    static const char* const lands[12] = { "NORTHERN PINES", "ISLES OF SALT", "TWO RIVERS", "HIGH PLATEAU", "THE ATOLLS", "OLIVE COAST",
        "RED DESERT", "LAKE PEOPLES", "THE STEPPE", "RICE DELTA", "SOUTHERN ICE", "CEDAR HILLS" };
    for (int i = 0; i < 12; ++i) {
        const Vec3 u = heading(TWO_PI * ((float)i + .5f) / 12);
        letters(g.fine(foot + u * 29, S::Plaster), foot + u * 29.35f + kUp * .058f, cross(kUp, u), u, kUp, .5f, lands[i], kGilt);
    }
    for (int i = 0; i < 8; ++i) {
        const Vec3 u = heading(TWO_PI * ((float)i + .5f) / 8), p = foot + u * 11 + kUp * .7f;
        lathe(g.mid.at(p).glow, p, { { .16f, 0 }, { .24f, .1f }, { 0, .12f } }, kCool * .8f, 8);
        CityLamp l;
        l.pos = p + kUp * .3f; l.color = kCool; l.intensity = 520; l.range = 26; l.outerDeg = 80;
        if (i % 2 == 0) g.d.lamps.push_back(l);
        const Vec3 q = foot + u * 33.6f;
        const float yaw = std::fabs(u.x) > std::fabs(u.z) ? (u.x > 0 ? -HALF_PI : HALF_PI) : (u.z > 0 ? PI : 0);
        bench(g.d, g.small.at(q), q, yaw, kOak, kIron);
        if (i % 2) sitter(g, q + kUp * .46f, yaw, 50u + (uint32_t)i * 7u);
        lampPost(g.d, g.posts.at(q), foot + heading(TWO_PI * (float)i / 8 + .12f) * 35.2f, 4.4f, kIron);
    }
    poster(g, foot + Vec3(-9, 0, 34), Vec3(0, 0, 1), "ONE SMALL WORLD", "FROM THE FAIR OF SIXTY YEARS AGO");
    place(g.d, NyUse::Look, foot + Vec3(-9, 0, 35.2f), "One Small World, steel, for the fair", PI);
    g.d.labels.push_back({ "The Globe", foot, 1 });
}

// ---- the avenue -------------------------------------------------------------------
void avenueOfPools(Grounds& g) {
    g.slab(kGlobeX - kAxisHalf, kAxisZ0, kGlobeX + kAxisHalf, kAxisZ1 + 4.6f, .040f, kFlag);
    for (int i = 0; i < kPools; ++i) {
        const Vec3 c(kGlobeX, 0, poolZ(i));
        Mesh& st = g.far_(c, S::Stone);
        Mesh& w = g.far_(c, S::Pavement);
        for (float s : { -1.0f, 1.0f }) {
            box(st, c + Vec3(s * (kPoolX + .3f), .24f, 0), Vec3(.3f, .24f, kPoolZ + .6f), kGranite * 1.1f);
            box(st, c + Vec3(0, .24f, s * (kPoolZ + .3f)), Vec3(kPoolX, .24f, .3f), kGranite * 1.1f);
            g.d.solid(c + Vec3(s * (kPoolX + .3f), .24f, 0), Vec3(.3f, .24f, kPoolZ + .6f));
            g.d.solid(c + Vec3(0, .24f, s * (kPoolZ + .3f)), Vec3(kPoolX, .24f, .3f));
        }
        const size_t first = w.verts.size();
        mat(w, c.x - kPoolX, c.z - kPoolZ, c.x + kPoolX, c.z + kPoolZ, kPoolY, Vec3(.08f, .16f, .17f));
        nyFinish(w, first, NyFinish::Basin);
        for (int k = -2; k <= 2; ++k) lathe(g.fine(c, S::Metal), c + Vec3(0, 0, 3.4f * (float)k), { { .09f, .2f }, { .05f, .46f }, { 0, .46f } },
            kIron * 2, 6);
        // Beds between the pools, clipped box and a colour to each.
        if (i + 1 == kPools) continue;
        const Vec3 b = c + Vec3(0, 0, 13.5f), earth(.13f, .09f, .06f);
        box(st, b + kUp * .2f, Vec3(3.4f, .2f, 1.6f), kConcrete, &earth);
        g.d.solid(b + kUp * .2f, Vec3(3.4f, .2f, 1.6f));
        uint32_t s = seedAt(b.x, b.z);
        const Vec3 bloom[3] = { kRed, kYellow, Vec3(.46f, .18f, .50f) };
        for (int k = 0; k < 60; ++k) {
            const Vec3 o = b + Vec3(pick(s, -3.1f, 3.1f), .4f, pick(s, -1.35f, 1.35f));
            tuft(g.fine(b, S::Grass), o, .26f, .08f, kLeaf, s, 2);
            ball(g.fine(b, S::Plaster), o + kUp * .27f, Vec3(.07f, .05f, .07f), bloom[i] * pick(s, .8f, 1.1f), 3, 5);
        }
    }
    // Flags of nowhere in particular: three stripes, a cross, a disc, a chevron.
    for (int i = 0; i < 24; ++i) {
        const float s = i & 1 ? 1.0f : -1.0f;
        const Vec3 p(kGlobeX + s * 7.6f, 0, 1187.0f + 10.6f * (float)(i / 2));
        Mesh& m = g.of(p, S::Metal);
        lathe(m, p, { { .30f, .04f }, { .30f, .22f }, { .08f, .26f }, { .045f, 11.0f }, { .10f, 11.05f }, { .10f, 11.2f }, { 0, 11.26f } },
            Vec3(.60f, .61f, .62f), 7);
        g.d.solid(p + kUp * 3, Vec3(.1f, 3, .1f), Surface::Metal);
        static const Vec3 dye[7] = { { .56f, .06f, .05f }, { .07f, .20f, .46f }, { .08f, .34f, .16f }, { .66f, .48f, .08f }, { .68f, .67f, .62f },
            { .07f, .07f, .08f }, { .62f, .28f, .06f } };
        uint32_t r = seedAt(p.x, p.z, 9);
        const int a = dice(r, 7), b = (a + 1 + dice(r, 6)) % 7, e = (b + 1 + dice(r, 5)) % 7, kind = dice(r, 4);
        Mesh& f = g.of(p, S::Plaster);
        const float W = 2.5f, H = 1.5f;
        auto at = [&](float x, float y) { return p + Vec3(x * W + .06f, 9.3f + y * H - .22f * x * x, .22f * std::sin(5.2f * x + (float)i) * x); };
        for (int x = 0; x < 9; ++x) for (int y = 0; y < 6; ++y) {
            const float u = ((float)x + .5f) / 9, v = ((float)y + .5f) / 6;
            const int c = kind == 0 ? (y / 2 == 0 ? a : y / 2 == 1 ? b : e) : kind == 1 ? (x == 3 || y == 2 || y == 3 ? b : a) : kind == 2 ? (sq((u - .5f) * W) + sq((v - .5f) * H) < .22f ? b : a) : (u < .45f - .8f * std::fabs(v - .5f) ? b : y < 3 ? a : e);
            cloth(f, at((float)x / 9, (float)y / 6), at((float)(x + 1) / 9, (float)y / 6), at((float)(x + 1) / 9, (float)(y + 1) / 6),
                at((float)x / 9, (float)(y + 1) / 6), dye[c]);
        }
    }
    for (int i = 0; i < 12; ++i) {
        const float s = i & 1 ? 1.0f : -1.0f;
        const Vec3 p(kGlobeX + s * 11.8f, 0, 1194.0f + 21.0f * (float)(i / 2));
        bench(g.d, g.small.at(p), p, -s * HALF_PI, kOak, kIron);
        if (i % 3) sitter(g, p + Vec3(0, .46f, i % 2 ? .4f : -.35f), -s * HALF_PI, 900u + (uint32_t)i * 31u);
        lampPost(g.d, g.posts.at(p), p + Vec3(0, 0, 10.5f), 4.4f, kIron);
    }
    for (float s : { -1.0f, 1.0f }) for (float k : { 17.0f, 23.5f }) for (float z = 1181; z < 1308; z += 8.4f) g.tree(Vec3(kGlobeX + s * k, 0,
        z + (k > 20 ? 4.2f : 0)), 12.5f, 3.4f);
    // The gate, across from the stair of the railway: two fins and a sail of ribs between.
    const Vec3 c(kGlobeX, 0, 1312.0f);
    Mesh& m = g.far_(c, S::Metal);
    Mesh& st = g.far_(c, S::Stone);
    for (float s : { -1.0f, 1.0f }) {
        const Vec3 p = c + Vec3(s * 9.5f, 0, 0);
        prism(st, { p + Vec3(-.45f, 0, -1.6f), p + Vec3(.45f, 0, -1.6f), p + Vec3(.45f, 0, 1.6f), p + Vec3(-.45f, 0, 1.6f) }, 0, 6.2f,
            kConcrete * 1.1f);
        block(st, p + kUp * 7.4f, Vec3(.45f, 0, 0), Vec3(0, 1.2f, .5f), Vec3(0, 0, .9f), kConcrete);
        g.d.solid(p + kUp * 3.1f, Vec3(.45f, 3.1f, 1.6f));
        lathe(g.mid.at(p).glow, p + kUp * 8.6f, { { .3f, 0 }, { .45f, .4f }, { .3f, .8f }, { 0, .9f } }, kWarm * .8f, 8);
        g.d.lamps.push_back({ p + Vec3(-s * 1.2f, 5.5f, 0), kWarm, 260, 18, 78, 30 });
    }
    Vec3 last[2];
    for (int i = 0; i <= 24; ++i) {
        const float t = (float)i / 24, x = lerpf(-9.2f, 9.2f, t), y = 6.0f + 2.6f * std::sin(PI * t);
        const Vec3 a = c + Vec3(x, y, -.9f), b = c + Vec3(x, 5.6f + .7f * std::sin(PI * t), .9f);
        beam(m, a, b, .05f, kYellow);
        if (i) { beam(m, last[0], a, .09f, kStainless); beam(m, last[1], b, .09f, kStainless); }
        last[0] = a; last[1] = b;
    }
    for (float s : { -1.0f, 1.0f }) text(m, c + Vec3(0, 5.15f, s * 1.0f), Vec3(0, 0, s), .86f, "EXPOSITION MEADOWS", kRed, .05f);
    beam(m, c + Vec3(-9, 5.05f, 0), c + Vec3(9, 5.05f, 0), .10f, kStainless);
    poster(g, c + Vec3(6.5f, 0, -4), Vec3(0, 0, 1), "EXPOSITION MEADOWS", "GLOBE  LAKE  PAVILION  MUSEUM");
}

// ---- the pavilion --------------------------------------------------------------------
void pavilion(Grounds& g) {
    const Vec3 c(3203, 0, 1236);
    const float A = 33, B = 26, high = 24;
    const int n = 16;
    auto rim = [&](float a, float k, float y) { return c + Vec3(std::sin(a) * A * k, y, std::cos(a) * B * k); };
    Mesh& st = g.far_(c, S::Stone);
    Mesh& m = g.far_(c, S::Metal);
    const Vec3 worn(.50f, .47f, .41f), stripe[3] = { { .52f, .13f, .08f }, { .60f, .56f, .46f }, { .56f, .40f, .10f } };
    for (int i = 0; i < n; ++i) {
        const float a = TWO_PI * ((float)i + .5f) / n;
        const Vec3 p = rim(a, 1, 0);
        uint32_t s = seedAt(p.x, p.z);
        // Slip-formed, a band where each day's pour stopped, streaked where the crown drips.
        for (int k = 0; k < 6; ++k) lathe(st, p, { { 1.45f, high * (float)k / 6 }, { 1.45f, high * (float)(k + 1) / 6 } },
            worn * pick(s, .82f, 1.06f), 14);
        for (int k = 0; k < 3; ++k) {
            const float t = pick(s, 0, TWO_PI), l = pick(s, 4, 13);
            const Vec3 u = heading(t), w = cross(kUp, u) * pick(s, .10f, .28f), q = p + u * 1.47f;
            facing(st, u, q - w + kUp * (high - l), q + w * .3f + kUp * (high - l), q + w + kUp * high, q - w + kUp * high,
                k ? kRust * .9f : worn * .5f);
        }
        g.d.solid(p + kUp * 4, Vec3(1.25f, 4, 1.25f));
        tuft(g.fine(p, S::Grass), p + heading(a) * 1.7f, .7f, .5f, kReed, s, 12);
    }
    // The crown: a striped ring on the columns, two wheels of cable to a ring in the
    // middle that hangs from them, and what the weather has left of the panels.
    const int seg = 64;
    for (int i = 0; i < seg; ++i) {
        const float a = TWO_PI * (float)i / seg, b = TWO_PI * (float)(i + 1) / seg;
        const Vec3 out = rim(a, 1, 0) + rim(b, 1, 0) - c * 2;
        for (int k = 0; k < 3; ++k) {
            const float y0 = high + .75f * (float)k, y1 = y0 + .75f, k0 = 1.055f + .012f * (float)k;
            const Vec3 col = stripe[k] * (((i * 7 + k * 5) % 11) ? 1.0f : .55f);
            facing(st, out, rim(a, k0, y0), rim(b, k0, y0), rim(b, k0, y1), rim(a, k0, y1), col);
            facing(st, -out, rim(a, .945f, y0), rim(b, .945f, y0), rim(b, .945f, y1), rim(a, .945f, y1), col * .8f);
        }
        facing(st, -kUp, rim(a, .945f, high), rim(b, .945f, high), rim(b, 1.055f, high), rim(a, 1.055f, high), worn * .6f);
        facing(st, kUp, rim(a, .945f, high + 2.25f), rim(b, .945f, high + 2.25f), rim(b, 1.079f, high + 2.25f), rim(a, 1.079f, high + 2.25f),
            worn * .9f);
    }
    const int wires = 48;
    auto top = [&](float a, float k) { return rim(a, k, high + 1.7f - 3.4f * (1 - k) * (.55f + .45f * (1 - k))); };
    auto low = [&](float a, float k) { return rim(a, k, high + .4f - 7.6f * (1 - k) * (1 - .35f * (1 - k))); };
    for (int i = 0; i < wires; ++i) {
        const float a = TWO_PI * (float)i / wires, b = TWO_PI * (float)(i + 1) / wires;
        for (int k = 0; k < 4; ++k) {
            const float r0 = .24f + .18f * (float)k, r1 = r0 + .18f;
            beam(m, top(a, r0), top(a, r1), .03f, kRust);
            beam(m, low(a, r0), low(a, r1), .03f, kRust);
            if (k < 3 && i % 2 == 0) beam(m, top(a, r1), low(a, r1), .025f, kRust);
            uint32_t s = seedAt((float)i, (float)k, 77);
            if (rnd(s) < .075f && k < 3) cloth(g.far_(c, S::Plaster), top(a, r0) + kUp * .1f, top(b, r0) + kUp * .1f, top(b, r1) + kUp * .1f,
                top(a, r1) + kUp * .1f, stripe[dice(s, 3)] * .9f);
        }
        beam(m, top(a, .24f), top(b, .24f), .09f, kRust); beam(m, low(a, .24f), low(b, .24f), .09f, kRust);
        if (i % 3 == 0) beam(m, top(a, .24f), low(a, .24f), .06f, kRust);
    }
    // The floor: the whole state in terrazzo, once walked over by millions. Counties in
    // faded colours, two rivers, roads and towns, and holes where the frost got in.
    static const Vec3 county[6] = { { .52f, .44f, .30f }, { .34f, .42f, .36f }, { .50f, .32f, .26f }, { .42f, .42f, .46f }, { .56f, .50f, .40f },
        { .30f, .38f, .44f } };
    Vec3 seat[26];
    uint32_t s = 0xF1A3u;
    for (Vec3& p : seat) { const float a = pick(s, 0, TWO_PI), r = std::sqrt(rnd(s)) * .95f; p = Vec3(std::sin(a) * A * r, 0, std::cos(a) * B * r); }
    const float cell = 1.5f;
    for (float z = -B; z < B; z += cell)
        for (float x = -A; x < A; x += cell) {
            const Vec3 q(x + .5f * cell, 0, z + .5f * cell), p = c + q;
            if (sq(q.x / (A - 1.8f)) + sq(q.z / (B - 1.8f)) > 1) continue;
            int near_ = 0;
            float d0 = 1e9f, d1 = 1e9f;
            for (int i = 0; i < 26; ++i) { const float d = lengthXZ(seat[i] - q); if (d < d0) { d1 = d0; d0 = d; near_ = i; }
                else d1 = std::min(d1, d); }
            const float hole = std::sin(q.x * .41f + 2 * std::sin(q.z * .23f)) * std::sin(q.z * .37f + 1.4f);
            const float river = std::min(std::fabs(q.z - 6 * std::sin(q.x * .11f) - 3), std::fabs(q.x + 8 - 5 * std::sin(q.z * .16f)));
            const bool lost = hole > .74f || rnd(s) < .025f;
            const Vec3 col = lost ? kConcrete * pick(s, .55f, .75f) : (river < .9f ? Vec3(.16f, .28f, .38f) : d1 - d0 < .8f ? Vec3(.58f, .55f,
                .48f) : county[near_ % 6]) * pick(s, .86f, 1.05f);
            mat(g.of(p, S::Pavement), p.x - .5f * cell, p.z - .5f * cell, p.x + .5f * cell, p.z + .5f * cell, lost ? .030f : .042f, col);
            if (lost || rnd(s) < .05f) tuft(g.fine(p, S::Grass), p + kUp * .03f, lost ? .55f : .25f, .5f, lost ? kReed : kLeaf, s, lost ? 7 : 4);
        }
    static const char* const towns[10] = { "HARROWGATE", "PORT ELLERY", "MILLS CROSSING", "ST ALDOUS", "TWELVE PINES", "LAKE ORRIN", "COLD SPRING",
        "WEXCOMBE", "NEW TARN", "BELLHAVEN" };
    for (int i = 0; i < 10; ++i) {
        const Vec3 p = c + seat[i] * .82f + kUp * .056f;
        Mesh& t = g.fine(p, S::Plaster);
        letters(t, p, Vec3(1, 0, 0), Vec3(0, 0, 1), kUp, .42f, towns[i], Vec3(.09f, .08f, .08f));
        for (int k = 0; k < 8; ++k) tri(t, kUp, p + Vec3(0, 0, .85f), p + heading(TWO_PI * (float)k / 8) * .2f + Vec3(0, 0, .85f),
            p + heading(TWO_PI * (float)(k + 1) / 8) * .2f + Vec3(0, 0, .85f), kRed);
        const Vec3 q = c + seat[(i * 3 + 4) % 10] * .82f, a(p.x, .050f, p.z), b(q.x, .050f, q.z), w = normalizeSafe(cross(kUp, b - a),
            Vec3(1, 0, 0)) * .09f;
        if (lengthXZ(b - a) > 1) facing(g.of(p, S::Plaster), kUp, a - w, b - w, b + w, a + w, Vec3(.45f, .10f, .07f));
    }
    // Shut these forty years. There is a way in, all the same.
    const float x0 = c.x - 41, x1 = c.x + 41, z0 = c.z - 33, z1 = c.z + 33, hole = 3190;
    const Vec3 wire(.17f, .18f, .18f), q[4] = { Vec3(x0, 0, z0), Vec3(x1, 0, z0), Vec3(x1, 0, z1), Vec3(x0, 0, z1) };
    for (int i = 0; i < 4; ++i) {
        const Vec3 a = q[i], b = q[(i + 1) % 4], u = normalize(b - a);
        auto run = [&](const Vec3& p, const Vec3& e) {
            const int k = std::max(1, (int)(length(e - p) / 18));
            for (int j = 0; j < k; ++j) chain(g.small.at(lerp(p, e, ((float)j + .5f) / (float)k)).of(S::Metal), lerp(p, e, (float)j / (float)k),
                lerp(p, e, (float)(j + 1) / (float)k), 2.4f, wire, .6f);
            fenceSolid(g.d, p, e, 2.4f);
        };
        if (i) run(a, b);
        else {
            run(a, Vec3(hole, 0, z0)); run(Vec3(hole + 1.7f, 0, z0), b);
            // the mesh folded back
            chain(g.fine(a, S::Metal), Vec3(hole + 1.8f, 0, z0 + .1f), Vec3(hole + 2.5f, 0, z0 + 1.4f), 2.0f, wire, .5f);
            // a trodden line
            for (int k = 0; k < 7; ++k) mat(g.fine(a, S::Pavement), hole + .2f, z0 - 9 + 3.0f * (float)k, hole + 1.4f, z0 - 6 + 3.0f * (float)k,
                .026f + .001f * (float)(k & 1), Vec3(.34f, .27f, .19f));
        }
        const Side f((a + b) * .5f + u * 6 + cross(kUp, u) * .06f, cross(kUp, u));
        f.box(g.fine(f.at, S::Enamel), 0, 1.6f, 0, .9f, .45f, .012f, kWhite);
        text(g.fine(f.at, S::Enamel), f.p(0, 1.68f, .02f), f.out, .22f, "NO ENTRY", kRed);
        text(g.fine(f.at, S::Ironwork), f.p(0, 1.34f, .02f), f.out, .13f, "FALLING CONCRETE", kIron);
    }
    place(g.d, NyUse::Look, c + Vec3(-3, 0, 2), "The map of the state, in terrazzo", 0);
    g.d.labels.push_back({ "The old pavilion", c, 2 });

    // The towers: drums on twin shafts, a lift that stopped half way up the tallest.
    const float at[3][3] = { { 3257, 1213, 21 }, { 3262, 1233, 62 }, { 3256, 1254, 38 } };
    for (int i = 0; i < 3; ++i) {
        const Vec3 p(at[i][0], 0, at[i][1]);
        const float H = at[i][2], R = 6.6f - .5f * (float)(i % 2);
        Mesh& t = g.far_(p, S::Metal);
        for (float k : { -1.0f, 1.0f }) {
            uint32_t r = seedAt(p.x + k, p.z);
            for (int j = 0; j < 5; ++j) lathe(st, p + Vec3(0, 0, k * 1.9f), { { 1.15f, H * (float)j / 5 }, { 1.15f, H * (float)(j + 1) / 5 } },
                worn * pick(r, .84f, 1.05f), 14);
        }
        g.d.solid(p + kUp * 5, Vec3(1.1f, 5, 3.0f));
        // Two decks: the lower like a saucer, the upper smaller, both with their rail.
        for (int j = 0; j < 2; ++j) {
            const float r = j ? R * .66f : R, y = H + (j ? 3.6f : 0);
            lathe(st, p, { { 1.3f, y - 2.2f }, { r * .9f, y - .3f }, { r, y - .1f }, { r, y + .55f }, { r - .25f, y + .55f }, { r - .25f, y + .05f },
                { 0, y + .06f } }, worn * (j ? 1.05f : .95f), 28);
            lathe(st, p, { { r + .02f, y + .02f }, { r + .02f, y + .36f } }, stripe[(i + j) % 3], 28);
            for (int k = 0; k < 20; ++k) { const Vec3 e = onRing(p, r - .12f, (float)k, 20, y + .55f), f = onRing(p, r - .12f, (float)k + 1, 20,
                y + .55f); beam(t, e, e + kUp * .7f, .03f, kRust); if ((k * 5 + i) % 9) beam(t, e + kUp * .7f, f + kUp * .7f, .035f, kRust); }
            if (!j) lathe(st, p, { { 2.4f, y }, { 2.4f, y + 3.6f } }, worn * .7f, 16);
        }
        lathe(t, p + kUp * (H + 3.6f), { { .25f, 0 }, { .12f, 3 }, { .03f, 9 }, { 0, 9 } }, kRust, 6);
        lathe(g.big.at(p).glow, p + kUp * (H + 12.6f), { { .16f, 0 }, { .16f, .3f }, { 0, .4f } }, Vec3(.85f, .06f, .04f), 6);
        // Guide rails up the outside, crossed; the glass bullet that ran on them.
        const Vec3 o = p + Vec3(-2.3f, 0, 0);
        for (float k : { -.9f, .9f }) for (float e : { -.9f, .9f }) beam(t, o + Vec3(e, 0, k), o + Vec3(e, H - 1.6f, k), .06f, kRust);
        for (float y = 1.8f; y < H - 3; y += 3.6f)
            for (int k = 0; k < 4; ++k) {
                const Vec3 a = onRing(o, 1.273f, (float)k + .5f, 4, y), b = onRing(o, 1.273f, (float)k + 1.5f, 4, y);
                beam(t, a, b, .035f, kRust); beam(t, a, b + kUp * 3.6f, .025f, kRust * .8f);
            }
        g.d.solid(o + kUp * 2, Vec3(1.0f, 2, 1.0f), Surface::Metal);
        if (i < 2) lathe(t, o + kUp * (H * (i ? .56f : .12f)), { { 0, -.3f }, { .6f, 0 }, { .82f, .5f }, { .82f, 2.2f }, { .5f, 2.9f },
            { 0, 3.1f } }, i ? Vec3(.50f, .13f, .08f) : Vec3(.52f, .38f, .10f), 12);
        for (int k = 0; k < 5; ++k) tuft(g.fine(p, S::Grass), onRing(p, 3.6f, (float)k * 1.3f, 5), .8f, .6f, kReed, (uint32_t)(i * 9 + k + 3), 9);
    }
    g.hold(c.x, c.z, 41.5f, 33.5f);
    g.hold(3259, 1233, 7, 27);
}
}}} // namespace pm::queenspart::qpark
