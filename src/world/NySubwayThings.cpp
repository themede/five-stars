// NySubwayThings.cpp - what stands and hangs in a subway station: name tablets of
// mosaic, enamel signs, the system map, posters for things nobody sells, benches,
// lamps, machines. Each is drawn on a Panel or stands at a point.
#include "NySubwayKit.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace pm { namespace nysub {
using namespace nymesh;

// A stepped border of little tiles round a field, the old contractors' trademark.
static void mosaicBorder(SimpleMeshData& m, const Panel& p, float hw, float hh, const Vec3& a, const Vec3& b) {
    const float t = 0.08f;
    auto run = [&](float x0, float y0, float x1, float y1) {
        const float len = std::max(std::fabs(x1 - x0), std::fabs(y1 - y0));
        const int n = std::max(1, (int)(len / (2.0f * t)));
        const float dx = (x1 - x0) / (float)n, dy = (y1 - y0) / (float)n;
        for (int i = 0; i < n; ++i) {
            const float x = x0 + dx * ((float)i + 0.5f), y = y0 + dy * ((float)i + 0.5f);
            plate(m, p, x - 0.36f * t, y - 0.36f * t, x + 0.36f * t, y + 0.36f * t, 0.018f, i & 1 ? a : b);
        }
    };
    for (float s : { -1.0f, 1.0f }) { run(-hw, s * hh, hw, s * hh); run(s * hw, -hh, s * hw, hh); }
}

void nameTablet(Kit& k, const Panel& p, const char* name, const Look& l) {
    const float high = 0.36f, hw = 0.5f * wordWide(name, high) + 0.30f, hh = 0.40f;
    board(k.mesh(Base, S::Plaster, p.o), p, -hw - 0.11f, -hh - 0.11f, hw + 0.11f, hh + 0.11f, 0, 0.008f, l.band);
    SimpleMeshData& m = k.mesh(Fine, S::Plaster, p.o);
    plate(m, p, -hw + 0.03f, -hh + 0.03f, hw - 0.03f, hh - 0.03f, 0.014f, l.accent * 0.42f);
    mosaicBorder(k.mesh(Close, S::Plaster, p.o), p, hw + 0.045f, hh + 0.045f, l.accent, ink::white);
    paintWord(m, p, name, 0, 0, high, 0.016f, ink::white * 0.9f, 0.85f);                 // read from over the tracks; close by, the tiles
    tileWord(k.mesh(Close, S::Plaster, p.o), p, name, 0, 0, high, 0.021f, ink::white);
}

void nameBoard(Kit& k, const Panel& p, const char* name, int service, float wide) {
    const float high = std::min(0.20f, 0.20f * (wide - 0.5f) / std::max(wordWide(name, 0.20f) + 0.1f, 0.1f)), h = 0.22f;
    SimpleMeshData& m = k.mesh(Fine, S::Metal, p.o);
    board(m, p, -0.5f * wide, -h, 0.5f * wide, h, 0, 0.03f, ink::black);
    plate(m, p, -0.5f * wide, h - 0.055f, 0.5f * wide, h - 0.035f, 0.035f, ink::white);
    bullet(m, p, service, -0.5f * wide + 0.24f, -0.03f, 0.13f, 0.036f);
    paintWord(m, p, name, 0.20f, -0.03f, high, 0.037f, ink::white);
}

// Black enamel on two rods, the same on both sides. `way` as in arrow().
void hangingSign(Kit& k, const Panel& p, const char* text, int way, int which, float ceiling) {
    int count = 1;
    for (int i = 0; i < (int)services().size(); ++i) count += (which >> i) & 1;
    const float high = 0.17f, word = wordWide(text, high), marks = 0.34f * (float)count, hw = 0.5f * (word + marks) + 0.16f, h = 0.17f;
    SimpleMeshData& m = k.mesh(Fine, S::Metal, p.o);
    for (int e = 0; e < 2; ++e) {
        const Panel f = e ? Panel{ p.o - p.n * 0.03f, -p.r, -p.n } : Panel{ p.o + p.n * 0.03f, p.r, p.n };
        plate(m, f, -hw, -h, hw, h, 0, ink::black);
        plate(m, f, -hw, h - 0.05f, hw, h - 0.034f, 0.004f, ink::white);
        const int turned = e && (way == 0 || way == 2) ? 2 - way : way;
        float x = turned == 0 ? hw - 0.24f : -hw + 0.24f;
        const float d = turned == 0 ? -0.34f : 0.34f;
        arrow(m, f, x, -0.025f, 0.2f, turned, 0.005f, ink::white); x += d;
        for (int i = 0; i < (int)services().size(); ++i) if (which & (1 << i)) { bullet(m, f, i, x, -0.025f, 0.12f, 0.005f); x += d; }
        paintWord(m, f, text, x + (turned == 0 ? -0.5f * word + 0.18f : 0.5f * word - 0.18f), -0.025f, high, 0.006f, ink::white);
    }
    for (float x : { -hw, hw }) facing(m, p.r * x, p.at(x, -h, -0.03f), p.at(x, h, -0.03f), p.at(x, h, 0.03f), p.at(x, -h, 0.03f), ink::steel);
    facing(m, Vec3(0, -1, 0), p.at(-hw, -h, -0.03f), p.at(hw, -h, -0.03f), p.at(hw, -h, 0.03f), p.at(-hw, -h, 0.03f), ink::steel);
    for (float x : { -0.7f * hw, 0.7f * hw }) bar(m, p.at(x, h), Vec3(p.at(x, 0).x, ceiling, p.at(x, 0).z), 0.012f, ink::dark);
}

// ---- posters: a metre by a metre and a half, eight houses that never were --------
void poster(Kit& k, const Panel& p, int kind) {
    struct Ad { const char *big, *small_; Vec3 ground, inkA, inkB; };
    static const Ad ads[8] = {
        { "DORSEY", "RYE - BAKED AT NIGHT", { .62f, .44f, .16f }, { .30f, .08f, .03f }, { .72f, .66f, .50f } },
        { "GALE", "PIANOS ON EASY TERMS", { .045f, .06f, .12f }, { .70f, .66f, .52f }, { .55f, .40f, .12f } },
        { "SUNNY", "LEMON SODA", { .70f, .58f, .06f }, { .06f, .30f, .12f }, { .72f, .72f, .60f } },
        { "BELLWOOD", "A NEW MUSICAL COMEDY", { .42f, .03f, .06f }, { .72f, .60f, .22f }, { .72f, .70f, .66f } },
        { "PINE", "SOAP - CLEAN ALL OVER", { .10f, .34f, .32f }, { .70f, .72f, .68f }, { .62f, .24f, .22f } },
        { "THE COMET", "LAST EDITION - TWO CENTS LESS", { .62f, .60f, .54f }, { .04f, .04f, .045f }, { .52f, .05f, .04f } },
        { "MOTH", "DANCE HALL - EVERY SATURDAY", { .16f, .05f, .22f }, { .74f, .30f, .40f }, { .70f, .56f, .20f } },
        { "SEA GATE", "THE BEACH FOR ONE FARE", { .16f, .38f, .56f }, { .72f, .68f, .46f }, { .70f, .22f, .10f } } };
    kind &= 7;
    const Ad& a = ads[kind];
    const float hw = 0.5f, h = 1.5f;
    frame(k.mesh(Fine, S::Metal, p.o), p, -hw - 0.05f, -0.05f, hw + 0.05f, h + 0.05f, 0.05f, 0.03f, ink::steel * 0.7f);
    plate(k.mesh(Base, S::Plaster, p.o), p, -hw, 0, hw, h, 0.012f, a.ground);
    SimpleMeshData& m = k.mesh(Close, S::Plaster, p.o);
    const float z = 0.018f, big = std::min(0.24f, 0.24f * 0.86f / wordWide(a.big, 0.24f)), low = std::min(0.075f, 0.075f * 0.9f / wordWide(a.small_, 0.075f));
    paintWord(m, p, a.big, 0, h - 0.20f, big, z + 0.004f, a.inkA, 0.95f);
    paintWord(m, p, a.small_, 0, 0.10f, low, z + 0.004f, a.inkB, 0.7f);
    auto fill = [&](std::initializer_list<Vec3> pts, const Vec3& col, float up) {         // a fan round the first point
        const Vec3* v = pts.begin();
        for (size_t i = 1; i + 1 < pts.size(); ++i) tri(m, p.n, p.at(v[0].x, v[0].y, z + up), p.at(v[i].x, v[i].y, z + up), p.at(v[i + 1].x, v[i + 1].y, z + up), col);
    };
    switch (kind) {
    case 0:                                              // a loaf with three cuts in it
        disc(m, p, -0.14f, 0.66f, 0.22f, z, a.inkA, 16); disc(m, p, 0.14f, 0.66f, 0.22f, z, a.inkA, 16);
        plate(m, p, -0.14f, 0.44f, 0.14f, 0.88f, z, a.inkA);
        for (int i = -1; i <= 1; ++i) line(m, p, 0.14f * (float)i - 0.05f, 0.58f, 0.14f * (float)i + 0.05f, 0.80f, 0.018f, z + 0.004f, a.inkB);
        break;
    case 1:                                              // a keyboard in perspective
        for (int i = 0; i < 9; ++i) {
            const float x0 = -0.42f + 0.093f * (float)i;
            fill({ { x0, 0.30f, 0 }, { x0 + 0.085f, 0.30f, 0 }, { 0.55f * (x0 + 0.085f), 0.92f, 0 }, { 0.55f * x0, 0.92f, 0 } }, a.inkA, 0);
            if (i % 7 != 2 && i % 7 != 6) fill({ { x0 + 0.055f, 0.52f, 0 }, { x0 + 0.115f, 0.52f, 0 }, { 0.6f * (x0 + 0.115f), 0.92f, 0 }, { 0.6f * (x0 + 0.055f), 0.92f, 0 } }, ink::black, 0.004f);
        }
        break;
    case 2:                                              // a bottle before the sun
        disc(m, p, 0, 0.68f, 0.36f, z, a.inkB, 20);
        plate(m, p, -0.11f, 0.30f, 0.11f, 0.74f, z + 0.004f, a.inkA);
        fill({ { -0.11f, 0.74f, 0 }, { 0.11f, 0.74f, 0 }, { 0.045f, 0.90f, 0 }, { -0.045f, 0.90f, 0 } }, a.inkA, 0.004f);
        plate(m, p, -0.045f, 0.90f, 0.045f, 1.06f, z + 0.004f, a.inkA);
        plate(m, p, -0.11f, 0.46f, 0.11f, 0.62f, z + 0.008f, a.ground);
        break;
    case 3:                                              // curtains and a row of legs
        for (int i = 0; i < 6; ++i) {
            const float x = -0.36f + 0.145f * (float)i;
            line(m, p, x, 0.62f, x + 0.02f, 0.92f, 0.035f, z, a.inkA);
            line(m, p, x, 0.64f, x + 0.12f, 0.46f, 0.016f, z, a.inkB); line(m, p, x, 0.64f, x - 0.02f, 0.30f, 0.016f, z, a.inkB);
            disc(m, p, x + 0.02f, 0.98f, 0.035f, z + 0.002f, a.inkB, 8);
        }
        break;
    case 4:                                              // bubbles round a cake of soap
        fill({ { -0.26f, 0.40f, 0 }, { 0.20f, 0.40f, 0 }, { 0.28f, 0.52f, 0 }, { 0.28f, 0.68f, 0 }, { -0.18f, 0.68f, 0 }, { -0.26f, 0.56f, 0 } }, a.inkB, 0);
        for (int i = 0; i < 9; ++i) disc(m, p, -0.36f + 0.72f * hash01((uint32_t)i + 90u), 0.72f + 0.34f * hash01((uint32_t)i + 40u), 0.025f + 0.05f * hash01((uint32_t)i + 7u), z + 0.003f, a.inkA, 10);
        break;
    case 5:                                              // columns of print and a star with a tail
        for (int c = 0; c < 3; ++c) for (int r = 0; r < 9; ++r) plate(m, p, -0.40f + 0.28f * (float)c, 0.26f + 0.042f * (float)r, -0.40f + 0.28f * (float)c + 0.18f + 0.06f * hash01((uint32_t)(c * 9 + r)), 0.28f + 0.042f * (float)r, z, a.inkA * 3.0f);
        for (int i = 0; i < 3; ++i) line(m, p, 0.18f, 0.90f, -0.36f, 0.76f + 0.06f * (float)i, 0.012f, z, a.inkB);
        disc(m, p, 0.20f, 0.92f, 0.10f, z + 0.004f, a.inkB, 5);
        break;
    case 6:                                              // a moth under a lamp
        disc(m, p, 0, 0.66f, 0.38f, z, a.ground * 1.9f, 20);
        for (float e : { -1.0f, 1.0f }) { fill({ { 0, 0.72f, 0 }, { e * 0.34f, 0.94f, 0 }, { e * 0.30f, 0.66f, 0 }, { 0, 0.60f, 0 } }, a.inkA, 0.004f); fill({ { 0, 0.64f, 0 }, { e * 0.24f, 0.62f, 0 }, { e * 0.17f, 0.42f, 0 }, { 0, 0.52f, 0 } }, a.inkB, 0.006f); }
        line(m, p, 0, 0.44f, 0, 0.80f, 0.026f, z + 0.009f, a.inkA * 0.4f);
        break;
    default:                                             // a big wheel by the water
        plate(m, p, -hw, 0.20f, hw, 0.42f, z, a.inkA);
        for (int i = 0; i < 12; ++i) {
            const float t = TWO_PI * (float)i / 12.0f, u = TWO_PI * (float)(i + 1) / 12.0f, r = 0.32f;
            line(m, p, r * std::cos(t), 0.80f + r * std::sin(t), r * std::cos(u), 0.80f + r * std::sin(u), 0.010f, z + 0.004f, a.inkB);
            if (i < 6) line(m, p, r * std::cos(t), 0.80f + r * std::sin(t), -r * std::cos(t), 0.80f - r * std::sin(t), 0.005f, z + 0.004f, a.inkB);
            disc(m, p, r * std::cos(t), 0.76f + r * std::sin(t), 0.032f, z + 0.008f, a.inkA, 6);
        }
        for (float e : { -1.0f, 1.0f }) line(m, p, 0, 0.80f, e * 0.2f, 0.40f, 0.014f, z + 0.004f, a.inkB);
    }
}

// The district from above, true to its own numbers. `here`: the station it hangs in.
void systemMap(Kit& k, const Panel& p, int here) {
    const float hw = 0.75f, h = 1.7f, z = 0.022f;
    frame(k.mesh(Fine, S::Metal, p.o), p, -hw - 0.05f, -0.05f, hw + 0.05f, h + 0.05f, 0.05f, 0.05f, ink::steel);
    plate(k.mesh(Base, S::Plaster, p.o), p, -hw, 0, hw, h, 0.016f, Vec3(.66f, .62f, .50f));
    SimpleMeshData& m = k.mesh(Close, S::Plaster, p.o);
    // Three scales side by side: the island as it is, the river folded, the far shore at half.
    auto X = [&](float x) { return x < 765.0f ? lerpf(-0.71f, 0.10f, (x + 700.0f) / 1465.0f) : x < 2000.0f ? lerpf(0.10f, 0.22f, (x - 765.0f) / 1235.0f) : lerpf(0.22f, 0.71f, (x - 2000.0f) / 1560.0f); };
    auto Y = [&](float s) { return 0.06f + 1.40f * (std::min(s, 1330.0f) + 980.0f) / 2320.0f; };
    plate(m, p, X(765), 0.02f, X(2000), 1.48f, z, Vec3(.30f, .46f, .58f));
    plate(m, p, X(ny::kParkX0), Y(ny::kParkZ0), X(ny::kParkX1), Y(ny::kParkZ1), z, Vec3(.30f, .46f, .20f));
    for (float x : ny::kAvenueX) line(m, p, X(x), Y(-960), X(x), Y(960), 0.0025f, z + 0.003f, Vec3(.45f, .43f, .38f));
    for (int i = 0; i < ny::kStreets; ++i) if (ny::wideStreet(i)) line(m, p, X(-600), Y(ny::streetZ(i)), X(630), Y(ny::streetZ(i)), 0.0018f, z + 0.003f, Vec3(.45f, .43f, .38f));
    line(m, p, X(430), Y(-930), X(430), Y(145), 0.008f, z + 0.006f, Vec3(.50f, .20f, .05f));                    // the elevated
    auto at = [&](const Station& t) { const Vec3 q = wayOf(t.line).p(middle(t.line, t.mid), 0, t.mid); return Vec3(t.kerb > 0 ? X(t.avenue) : X(q.x), Y(q.z), 0); };
    for (int l = kLines - 1; l >= 0; --l) {              // through every stop, straight, as maps have it
        const std::vector<int> on = onLine(l);
        for (size_t i = 0; i + 1 < on.size(); ++i) { const Vec3 a = at(stationAt(on[i])), b = at(stationAt(on[i + 1])); line(m, p, a.x, a.y, b.x, b.y, l == kFifth || l == kEighth ? 0.012f : 0.009f, z + 0.006f + 0.0012f * (float)(kLines - l), lineOf(l).col); }
    }
    for (int i = 0; i < stationCount(); ++i) {
        const Station& t = stationAt(i);
        if (i == 6 || !t.stops() || t.host >= 0) continue;              // nobody put the closed ones on the map
        const Vec3 q = at(t);
        disc(m, p, q.x, q.y, 0.021f, z + 0.014f, ink::black, 10); disc(m, p, q.x, q.y, 0.014f, z + 0.017f, ink::white, 10);
        const float high = t.layout == Layout::Deep ? 0.026f : 0.032f, half = 0.5f * wordWide(t.name, high);
        // Along the crosstown and out in Queens the names go above and below by turns.
        if (t.layout == Layout::Deep) paintWord(m, p, t.name, clampf(q.x, -0.73f + half, 0.73f - half), q.y + ((i & 1) ? 0.042f : -0.042f), high, z + 0.017f, ink::black);
        else paintWord(m, p, t.name, q.x + 0.03f + half, q.y + (t.line == kFifth ? 0.0f : 0.026f), high, z + 0.017f, ink::black);
    }
    const Vec3 me = at(stationAt(here));
    disc(m, p, me.x, me.y, 0.010f, z + 0.021f, ink::red, 8);
    plate(m, p, -hw, 1.50f, hw, h, z, ink::black);
    paintWord(m, p, "THE SUBWAY", -0.33f, 1.60f, 0.11f, z + 0.004f, ink::white);
    for (int i = 0; i < (int)services().size(); ++i) bullet(m, p, i, 0.02f + 0.13f * (float)i, 1.60f, 0.048f, z + 0.004f);
}

// ---- furniture ------------------------------------------------------------------
void bench(Kit& k, const Vec3& at, const Vec3& out, const Vec3& col, bool seat) {
    const Vec3 r = cross(Vec3(0, 1, 0), out), up(0, 1, 0);
    SimpleMeshData& m = k.mesh(Fine, S::Wood, at);
    SimpleMeshData& fine = k.mesh(Close, S::Wood, at);
    block(m, at + up * 0.44f, r * 1.1f, up * 0.025f, out * 0.22f, col);
    block(m, at + up * 0.72f - out * 0.21f, r * 1.1f, up * 0.13f, out * 0.018f, col);
    for (float x : { -1.08f, -0.36f, 0.36f, 1.08f }) {   // the arms that keep one from lying down
        block(m, at + r * x + up * 0.21f, r * 0.03f, up * 0.21f, out * 0.18f, col * 0.75f);
        block(fine, at + r * x + up * 0.62f, r * 0.022f, up * 0.03f, out * 0.21f, col * 0.75f);
        block(fine, at + r * x + up * 0.53f + out * 0.19f, r * 0.022f, up * 0.07f, out * 0.02f, col * 0.75f);
    }
    for (float d : { -0.11f, 0.0f, 0.11f }) block(fine, at + up * 0.468f + out * d, r * 1.09f, up * 0.004f, out * 0.045f, col * 1.25f);
    const Vec3 h(std::fabs(r.x) * 1.1f + std::fabs(out.x) * 0.22f, 0.23f, std::fabs(r.z) * 1.1f + std::fabs(out.z) * 0.22f);
    k.out.solid(at + up * 0.23f, h, Surface::Wood);
    if (seat) k.place(NyUse::Seat, at + out * 0.62f, std::atan2(out.x, out.z), "bench");
}

void litterBin(Kit& k, const Vec3& at, const Vec3& col) {
    SimpleMeshData& m = k.mesh(Fine, S::Metal, at);
    lathe(m, at, { { 0.21f, 0.0f }, { 0.25f, 0.10f }, { 0.27f, 0.80f }, { 0.29f, 0.82f }, { 0.29f, 0.88f }, { 0.24f, 0.88f }, { 0.22f, 0.55f }, { 0.0f, 0.55f } }, col, 10);
    ball(k.mesh(Close, S::Plaster, at), at + Vec3(0.05f, 0.62f, 0.03f), Vec3(0.12f, 0.08f, 0.1f), ink::white * 0.8f, 3, 6);
    k.out.solid(at + Vec3(0, 0.44f, 0), Vec3(0.23f, 0.44f, 0.23f), Surface::Metal);
}

void tubeLight(Kit& k, const Vec3& at, const Vec3& along, float half, const Vec3& col) {
    const Vec3 up(0, 1, 0), side = cross(up, along);
    block(k.mesh(Fine, S::Metal, at), at, along * (half + 0.05f), up * 0.03f, side * 0.10f, ink::steel);
    for (float e : { -0.05f, 0.05f }) block(k.glow(Base, at), at + side * e - up * 0.05f, along * half, up * 0.018f, side * 0.018f, col);
}

void lantern(Kit& k, const Vec3& at, const Vec3& col, float r) {
    lathe(k.mesh(Fine, S::Metal, at), at, { { r * 0.45f, r * 0.80f }, { r * 0.40f, r * 1.15f }, { 0.02f, r * 1.4f } }, ink::dark, 8);
    ball(k.glow(Base, at), at, Vec3(r, r, r), col, 6, 10);
}

void rubble(Kit& k, const Vec3& at, float r, uint32_t seed) {
    for (int i = 0; i < 14; ++i) {
        const float a = TWO_PI * hash01(seed + (uint32_t)i * 13u), d = r * hash01(seed + (uint32_t)i * 29u), s = 0.05f + 0.13f * hash01(seed + (uint32_t)i * 31u) * (1.2f - d / r);
        const Vec3 c = at + Vec3(d * std::cos(a), s * 0.6f, d * std::sin(a));
        const Vec3 x = Vec3(std::cos(a * 3), 0.25f, std::sin(a * 3)), xn = normalize(x), zn = normalize(cross(xn, Vec3(0, 1, 0))), yn = cross(zn, xn);
        block(k.mesh(Fine, i % 3 ? S::Brick : S::Stone, at), c, xn * s, yn * (s * 0.55f), zn * (s * 0.6f), i % 3 ? Vec3(.32f, .14f, .10f) : ink::concrete);
    }
}

void phone(Kit& k, const Panel& p) {
    SimpleMeshData& m = k.mesh(Fine, S::Metal, p.o);
    board(m, p, -0.32f, 1.95f, 0.32f, 2.10f, 0, 0.32f, Vec3(.03f, .10f, .30f));
    for (float x : { -0.32f, 0.30f }) board(m, p, x, 0.75f, x + 0.02f, 1.95f, 0, 0.32f, ink::steel);
    board(m, p, -0.14f, 1.00f, 0.14f, 1.52f, 0, 0.13f, ink::black * 2.0f);
    SimpleMeshData& c = k.mesh(Close, S::Metal, p.o);
    paintWord(c, p, "PHONE", 0, 2.025f, 0.09f, 0.325f, ink::white);
    for (int i = 0; i < 12; ++i) plate(c, p, -0.02f + 0.045f * (float)(i % 3), 1.14f + 0.045f * (float)(i / 3), 0.015f + 0.045f * (float)(i % 3), 1.175f + 0.045f * (float)(i / 3), 0.135f, ink::steel);
    block(c, p.at(-0.09f, 1.28f, 0.16f), p.r * 0.022f, Vec3(0, 0.11f, 0), p.n * 0.022f, ink::black);
    for (float y : { 1.18f, 1.38f }) block(c, p.at(-0.09f, y, 0.15f), p.r * 0.035f, Vec3(0, 0.03f, 0), p.n * 0.035f, ink::black);
    bar(c, p.at(-0.09f, 1.16f, 0.15f), p.at(0.05f, 0.92f, 0.08f), 0.007f, ink::steel);
}

void machine(Kit& k, const Panel& p, const char* text, const Vec3& col) {
    SimpleMeshData& m = k.mesh(Fine, S::Metal, p.o);
    board(m, p, -0.45f, 0.06f, 0.45f, 1.90f, 0, 0.70f, col);
    board(m, p, -0.40f, 0.0f, 0.40f, 0.06f, 0, 0.62f, ink::dark);
    plate(k.glow(Fine, p.o), p, -0.38f, 1.60f, 0.38f, 1.82f, 0.706f, Vec3(.80f, .78f, .62f));
    SimpleMeshData& c = k.mesh(Close, S::Metal, p.o);
    paintWord(c, p, text, 0, 1.71f, std::min(0.13f, 0.13f * 0.68f / wordWide(text, 0.13f)), 0.712f, ink::black);
    plate(c, p, -0.38f, 0.62f, 0.12f, 1.52f, 0.706f, Vec3(.05f, .07f, .09f));
    for (int r = 0; r < 4; ++r) for (int i = 0; i < 5; ++i) {
        const Vec3 pick[4] = { ink::red, ink::yellow, ink::green, Vec3(.60f, .52f, .40f) };
        plate(c, p, -0.35f + 0.092f * (float)i, 0.68f + 0.21f * (float)r, -0.285f + 0.092f * (float)i, 0.81f + 0.21f * (float)r, 0.710f, pick[(i + r * 3) & 3]);
    }
    for (int i = 0; i < 5; ++i) board(c, p, 0.19f, 0.90f + 0.11f * (float)i, 0.35f, 0.96f + 0.11f * (float)i, 0.70f, 0.72f, ink::steel);
    plate(c, p, -0.36f, 0.22f, 0.10f, 0.44f, 0.706f, ink::black);
    const Vec3 a = p.at(-0.45f, 0, 0), b = p.at(0.45f, 1.9f, 0.70f), lo = minV(a, b), hi = maxV(a, b);
    k.out.solid((lo + hi) * 0.5f, (hi - lo) * 0.5f, Surface::Metal);
}

}} // namespace pm::nysub
