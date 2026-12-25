// NyWagonLorries.cpp - what carries things about: a box lorry, an articulated one, a
// tanker, a flatbed with its load, a concrete mixer, a tow truck.
#include "NyWagonKit.h"
#include <cmath>

namespace pm {
namespace nywagon {
using namespace nymesh;

namespace {
// The two rails everything stands on, with what hangs between the wheels.
void chassis(Kit& k, float z0, float z1, float y) {
    k.pair(.42f, y, .5f * (z0 + z1), .05f, .11f, .5f * std::fabs(z1 - z0), ink::black);
    if (!k.fine) return;
    for (float z = std::min(z0, z1) + .3f; z < std::max(z0, z1); z += 1.1f) k.box(0, y, z, .40f, .06f, .04f, ink::black);
    k.bar(Vec3(0, y - .10f, z1), Vec3(0, y - .10f, z0), .05f, ink::grey);                   // the shaft
}
void axle(Kit& k, float r, float z, float half) {
    if (!k.fine) return;
    k.bar(Vec3(-half, r, z), Vec3(half, r, z), .07f, ink::black, 8);
    ball(k.metal(), Vec3(0, r, z), Vec3(.19f, .19f, .19f), ink::black, 5, 8);
}
void flaps(Kit& k, float x, float z, float r, float wide) {
    k.pair(x, r * .80f, z, .5f * wide, .55f * r, .010f, ink::rubber);
}
// A guard over the driven wheels: an arc in five flats.
void guard(Kit& k, float x, float wide, float z, float r, float wheelY, const Vec3& col, float from = .12f, float to = .88f) {
    const int n = k.fine ? 7 : 3;
    for (float e : { -1.0f, 1.0f })
        for (int i = 0; i < n; ++i) {
            const float a = PI * lerpf(from, to, (float)i / (float)n), b = PI * lerpf(from, to, (float)(i + 1) / (float)n);
            const Vec3 u(0, std::sin(a), std::cos(a)), v(0, std::sin(b), std::cos(b)), c(e * x, wheelY, z), w(.5f * wide, 0, 0);
            facing(k.metal(), u + v, c + u * r - w, c + v * r - w, c + v * r + w, c + u * r + w, col);
            facing(k.metal(), -(u + v), c + u * (r - .02f) - w, c + v * (r - .02f) - w, c + v * (r - .02f) + w, c + u * (r - .02f) + w, ink::black);
        }
}
void tankAndLocker(Kit& k, float x, float z, float y, const Vec3& col) {
    if (!k.fine) { k.pair(x, y, z, .24f, .24f, .5f, col); return; }
    for (float e : { -1.0f, 1.0f }) {
        rod(k.metal(), Vec3(e * x, y, z - .50f), Vec3(e * x, y, z + .50f), .27f, .27f, e > 0 ? ink::chrome * .8f : col, 16);
        for (float dz : { -.28f, .28f }) k.box(e * x, y, z + dz, .285f, .285f, .02f, ink::dark);
    }
}
void marker(Kit& k, float y, float z) {                       // five little lamps on a roof
    if (k.fine) for (float x : { -.75f, -.18f, 0.0f, .18f, .75f }) k.box(x, y, z, .05f, .022f, .03f, ink::orange);
}
// The sides of a box of boards or ribs, every `step` metres.
void ribs(Kit& k, float x, float y0, float y1, float z0, float z1, float step, const Vec3& col) {
    if (!k.fine) return;
    for (float z = z0; z < z1 + .01f; z += step) k.pair(x + .012f, .5f * (y0 + y1), z, .014f, .5f * (y1 - y0), .022f, col);
}
void bumper(Kit& k, float y, float z, float half, const Vec3& col) {
    k.soft(Vec3(0, y, z), Vec3(half, .13f, .09f), .06f, col);
}
} // namespace

void boxLorry(Maker& m) {
    static const Vec3 paint[] = { ink::white, Vec3(.56f, .50f, .10f), Vec3(.10f, .22f, .30f) }, words[] = { ink::red, ink::navy, ink::white };
    static const char* const name[] = { "HARLOW & SONS", "QUICKCRATE", "BLUE HERON" };
    static const char* const line[] = { "FINE FOODS", "SAME DAY", "MOVING + STORAGE" };
    const Vec3 col = paint[m.look], word = words[m.look];
    m.body([&](Kit& k) {
        chassis(k, 1.6f, -3.7f, .72f);
        const Shell s = cab(k, { 3.86f, 1.62f, .46f, 1.52f, 2.36f, 1.04f, .62f, 1.42f, m.size.front, m.size.wheel, col, col });
        k.grille(.80f, 1.16f, .62f, 3.87f, 4, ink::chrome);
        bumper(k, .56f, 3.84f, 1.06f, ink::chrome * .8f);
        k.mirror(s.width(2.9f, 1.8f), 1.82f, 3.02f, .42f);
        k.rung(1.0f, 1.14f, .42f, 2.08f, ink::dark);
        k.plate(.60f, 3.94f, 1, "8H4 217");
        // The box: straight sides, metal at the corners, a peak over the cab.
        Shell b;
        b.top = { { 1.52f, 3.30f }, { -3.86f, 3.30f } };
        b.bottom = { { 1.52f, .98f }, { -3.86f, .98f } };
        b.wide = 1.18f; b.belt = 2.0f; b.col = col; b.roof = ink::silver; b.crown = .03f;
        b.bands = { { 1.10f, ink::silver } };
        k.shell(b);
        ribs(k, 1.18f, 1.02f, 3.26f, -3.84f, 1.50f, 5.34f, ink::silver);
        k.stripe(b, 0, 1.40f, -3.72f, 1.18f, 1.36f, word);
        k.sides(1.18f, 2.52f, -1.15f, .52f, name[m.look], word, 4.9f);
        k.sides(1.18f, 1.84f, -1.15f, .26f, line[m.look], word);
        k.letters(Vec3(0, 2.72f, 1.535f), Vec3(-1, 0, 0), Vec3(0, 1, 0), .24f, name[m.look], word, 1.9f);
        marker(k, 3.30f, 1.52f);
        // The way in at the back: a frame, a roller door and a tail lift folded under it.
        k.box(0, 2.10f, -3.862f, 1.00f, 1.02f, .006f, ink::black);
        k.box(0, 1.02f, -3.95f, 1.12f, .055f, .10f, ink::dark);
        for (float x : { -1.10f, 1.10f }) k.box(x, 2.12f, -3.88f, .07f, 1.14f, .04f, ink::silver);
        k.box(0, 3.20f, -3.88f, 1.16f, .09f, .04f, ink::silver);
        k.box(0, .66f, -3.90f, 1.08f, .08f, .05f, ink::black);
        k.plate(.80f, -3.96f, -1, "8H4 217");
        if (k.fine) {
            // What is seen when the door is up.
            k.box(0, 2.06f, -3.70f, .98f, .98f, .02f, ink::dark);
            for (int i = 0; i < 5; ++i) k.box(-.72f + .36f * (float)i, 1.32f + ((i & 1) ? .12f : 0), -3.76f, .165f, (i & 1) ? .30f : .20f, .10f, i % 2 ? ink::wood * 1.3f : ink::wood * 1.1f);
        }
        tankAndLocker(k, .82f, .55f, .70f, ink::dark);
        axle(k, m.size.wheel, m.size.rear, .95f);
        axle(k, m.size.wheel, m.size.front, .95f);
        flaps(k, .90f, m.size.rear - .66f, m.size.wheel, .50f);
    });
    WagonPiece& door = m.piece(WagonMove::Shutter, [&](Kit& k) {
        for (int i = 0; i < 9; ++i) {
            const float y = -.11f - .22f * (float)i;
            k.box(0, y, 0, .985f, .104f, .014f, col * .92f);
            k.box(0, y - .11f, 0, .985f, .008f, .008f, ink::dark);
        }
        k.box(0, -1.86f, -.02f, .12f, .03f, .02f, ink::black);
    });
    door.at = { { Vec3(0, 3.10f, -3.90f) } };
    m.wheels({ m.size.front }, 1.10f, .26f, Hub::Lorry, WagonMove::Steer);
    m.wheels({ m.size.rear }, 1.14f, .54f, Hub::Dual, WagonMove::Roll);
    m.lights({ .84f, .98f, 3.875f, .92f, .80f, -3.965f });
}

void artic(Maker& m) {
    static const Vec3 paint[] = { Vec3(.40f, .06f, .05f), Vec3(.06f, .16f, .34f), Vec3(.20f, .21f, .23f) };
    static const Vec3 boxes[] = { ink::white, Vec3(.58f, .60f, .60f), Vec3(.09f, .24f, .20f) }, words[] = { ink::red, ink::navy, ink::cream };
    static const char* const name[] = { "NORTHWAY FREIGHT", "TIDEWATER LINES", "GREENFIELD MARKETS" };
    const Vec3 col = paint[m.look], word = words[m.look];
    // ---- the tractor
    m.body([&](Kit& k) {
        chassis(k, .1f, -3.0f, .82f);
        Shell s = cab(k, { 3.02f, .10f, .50f, 1.86f, 2.92f, 1.18f, 0, 0, m.size.front, m.size.wheel, col, col });
        // The bunk, the wind shield above it.
        Shell w;
        w.top = { { 2.35f, 3.02f }, { 1.70f, 3.58f }, { .60f, 3.75f }, { .14f, 3.75f } };
        w.bottom = { { 2.35f, 2.90f }, { .14f, 2.90f } };
        w.wide = 1.10f; w.belt = 2.95f; w.lean = .14f; w.crown = .05f; w.col = col;
        k.shell(w);
        k.grille(.86f, 1.62f, .72f, 3.03f, 7, ink::chrome);
        bumper(k, .56f, 3.00f, 1.19f, col * .8f);
        k.letters(Vec3(0, 1.72f, 3.04f), Vec3(-1, 0, 0), Vec3(0, 1, 0), .12f, "MERIDIAN", ink::chrome);
        k.mirror(s.width(2.2f, 2.3f), 2.32f, 2.62f, .62f);
        k.plate(.56f, 3.10f, 1, "TR 90 316");
        k.rung(1.02f, 1.20f, .46f, 1.12f, ink::chrome * .7f);
        k.rung(1.02f, 1.20f, .82f, 1.12f, ink::chrome * .7f);
        k.stripe(s, 0, 1.0f, .16f, 1.30f, 1.40f, ink::chrome);
        k.sides(1.16f, 1.10f, .52f, .15f, name[m.look], ink::chrome, .85f);
        tankAndLocker(k, .92f, -.55f, .76f, ink::chrome * .7f);
        // Two upright pipes, the air lines, the plate the trailer rides on.
        k.bars(Vec3(.98f, 1.0f, -.06f), Vec3(.98f, 3.65f, -.06f), .065f, ink::chrome);
        k.box(0, 1.03f, wagon::kPin, .48f, .035f, .52f, ink::black);
        k.box(0, 1.55f, .0f, .95f, .55f, .06f, ink::dark);
        guard(k, .96f, .52f, -1.45f, m.size.wheel + 1.02f, .20f, ink::black, .22f, .78f);
        k.box(0, .74f, -3.0f, 1.05f, .07f, .05f, ink::black);
        axle(k, m.size.wheel, -.90f, .95f);
        axle(k, m.size.wheel, -2.00f, .95f);
        axle(k, m.size.wheel, m.size.front, .95f);
    });
    m.wheels({ m.size.front }, 1.18f, .30f, Hub::Lorry, WagonMove::Steer, false, ink::chrome * .85f);
    m.wheels({ -.90f, -2.00f }, 1.22f, .56f, Hub::Dual, WagonMove::Roll, false, ink::chrome * .85f);
    m.lamps(WagonMove::Head, [&](NyPart& p) {
        lens(p, .96f, .98f, 3.035f, .15f, .10f, 1, ink::lampWhite);
        lens(p, .80f, 3.60f, 1.80f, .06f, .03f, 1, ink::lampAmber);
    });
    for (float e : { -1.0f, 1.0f })
        m.lamps(e < 0 ? WagonMove::Left : WagonMove::Right, [&](NyPart& p) { lensOne(p, Vec3(e * 1.12f, 1.16f, 3.01f), .05f, .06f, Vec3(0, 0, 1), ink::lampAmber); });

    // ---- the trailer, from the pin back
    using namespace wagon;
    const Vec3 box = boxes[m.look];
    m.body([&](Kit& k) {
        Shell b;
        b.top = { { kTrailFore, kTrailHigh }, { -kTrailAft, kTrailHigh } };
        b.bottom = { { kTrailFore, 1.14f }, { -kTrailAft, 1.14f } };
        b.wide = kTrailWide; b.belt = 2.4f; b.col = box; b.roof = ink::silver; b.crown = .03f;
        b.bands = { { 1.27f, ink::silver } };
        k.shell(b);
        ribs(k, kTrailWide, 1.16f, kTrailHigh - .04f, -kTrailAft + .02f, kTrailFore, (kTrailAft + kTrailFore - .02f) / 2.0f, ink::silver);
        if (k.fine) for (float z = -kTrailAft + .6f; z < kTrailFore; z += .62f) k.pair(kTrailWide + .004f, 2.5f, z, .005f, 1.22f, .010f, box * .82f);
        k.sides(kTrailWide, 2.75f, -4.1f, .74f, name[m.look], word, 9.4f);
        k.sides(kTrailWide, 1.72f, -4.1f, .28f, "COAST TO COAST", word);
        // The reefer on the front wall.
        k.soft(Vec3(0, 3.02f, kTrailFore + .16f), Vec3(.88f, .62f, .17f), .08f, ink::white * .9f);
        if (k.fine) for (int i = 0; i < 6; ++i) k.box(0, 2.62f + .15f * (float)i, kTrailFore + .335f, .62f, .03f, .008f, ink::dark);
        // Doors: two leaves, the bars that lock them.
        const float zb = -kTrailAft - .012f;
        k.box(0, 2.50f, zb, 1.20f, 1.28f, .010f, box * .96f);
        k.box(0, 2.50f, zb - .012f, .012f, 1.28f, .004f, ink::black);
        if (k.fine) {
            for (float x : { .28f, .92f }) {
                k.bars(Vec3(x, 1.25f, zb - .035f), Vec3(x, 3.74f, zb - .035f), .018f, ink::chrome);
                k.pair(x, 1.95f, zb - .05f, .10f, .022f, .015f, ink::chrome);
            }
            for (float y : { 1.4f, 2.1f, 2.9f, 3.6f }) k.pair(1.20f, y, zb - .02f, .06f, .05f, .02f, ink::grey);
        }
        k.letters(Vec3(0, 3.30f, zb - .024f), Vec3(1, 0, 0), Vec3(0, 1, 0), .20f, name[m.look], word, 2.2f);
        k.box(0, 1.10f, zb, 1.24f, .07f, .04f, ink::red);
        // Below: rails, legs, the bogie, the bar cars must not go under.
        k.pair(.48f, 1.02f, -4.6f, .05f, .12f, 4.4f, ink::black);
        k.pair(.62f, .72f, -1.75f, .06f, .30f, .06f, ink::grey);
        k.pair(.62f, .40f, -1.75f, .12f, .02f, .12f, ink::grey);
        k.bars(Vec3(.95f, 1.10f, zb + .05f), Vec3(.95f, .60f, zb + .05f), .035f, ink::black);
        k.box(0, .56f, zb + .05f, 1.15f, .05f, .05f, ink::red);
        k.pair(1.20f, .78f, -4.0f, .015f, .20f, 1.7f, box * .85f);
        axle(k, .51f, -kDrag + .58f, .95f);
        axle(k, .51f, -kDrag - .58f, .95f);
        flaps(k, .95f, -kDrag - 1.24f, .51f, .54f);
        k.plate(.86f, zb - .03f, -1, "TL 44 802");
    }, true);
    m.wheels({ -kDrag + .58f, -kDrag - .58f }, 1.24f, .56f, Hub::Dual, WagonMove::Roll, true, ink::silver, .51f);
    const float zl = -kTrailAft - .045f;
    m.lamps(WagonMove::Head, [&](NyPart& p) {
        lens(p, .98f, 1.10f, zl - .01f, .09f, .05f, -1, ink::lampRed * .5f);
        lens(p, .15f, 3.79f, zl + .02f, .05f, .025f, -1, ink::lampRed * .6f);
    }).behind = true;
    m.lamps(WagonMove::Brake, [&](NyPart& p) { lens(p, .74f, 1.10f, zl - .01f, .09f, .05f, -1, ink::lampRed); }).behind = true;
    for (float e : { -1.0f, 1.0f })
        m.lamps(e < 0 ? WagonMove::Left : WagonMove::Right, [&](NyPart& p) {
            lensOne(p, Vec3(e * 1.16f, 1.10f, zl - .01f), .06f, .05f, Vec3(0, 0, -1), ink::lampAmber);
            lensOne(p, Vec3(e * (kTrailWide + .01f), 1.20f, -3.6f), .07f, .03f, Vec3(e, 0, 0), ink::lampAmber);
        }).behind = true;
}

void tanker(Maker& m) {
    static const Vec3 paint[] = { Vec3(.10f, .30f, .18f), ink::red, Vec3(.60f, .61f, .60f) };
    static const char* const name[] = { "ORCHARD FUEL OIL", "HEARTH HEATING", "PUREBROOK MILK" };
    const Vec3 col = paint[m.look], word = m.look == 2 ? ink::navy : ink::white;
    m.body([&](Kit& k) {
        chassis(k, 1.9f, -4.1f, .78f);
        const Shell s = cab(k, { 4.26f, 1.98f, .50f, 1.60f, 2.52f, 1.10f, .74f, 1.52f, m.size.front, m.size.wheel, col, col });
        k.grille(.82f, 1.28f, .56f, 4.27f, 5, ink::chrome);
        bumper(k, .58f, 4.23f, 1.12f, ink::chrome * .8f);
        k.mirror(s.width(3.1f, 1.9f), 1.94f, 3.30f, .46f);
        k.rung(1.0f, 1.16f, .46f, 2.32f, ink::dark);
        k.plate(.62f, 4.33f, 1, "HO 55 118");
        k.sides(s.width(2.6f, 1.05f), 1.02f, 2.52f, .11f, "1267", word);
        // The tank: an ellipse, domed at both ends, in polished bands.
        SimpleMeshData& t = k.metal();
        const int sides = k.fine ? 28 : 12;
        struct Ring3 { float z, s; };
        const Ring3 fineRings[] = { { 1.66f, .0f }, { 1.62f, .55f }, { 1.50f, .86f }, { 1.34f, 1.0f }, { -3.70f, 1.0f }, { -3.86f, .86f }, { -3.98f, .55f }, { -4.02f, .0f } };
        const Ring3 farRings[] = { { 1.66f, .0f }, { 1.45f, 1.0f }, { -3.81f, 1.0f }, { -4.02f, .0f } };
        const Ring3* r = k.fine ? fineRings : farRings;
        const int n = k.fine ? 8 : 4;
        const Vec3 c(0, 1.98f, 0);
        auto on = [&](int i, int j) { const float a = TWO_PI * (float)j / (float)sides; return c + Vec3(std::sin(a) * 1.18f * r[i].s, std::cos(a) * .90f * r[i].s, r[i].z); };
        for (int i = 0; i + 1 < n; ++i)
            for (int j = 0; j < sides; ++j) {
                const Vec3 a = on(i, j), b = on(i, j + 1), d = on(i + 1, j), e = on(i + 1, j + 1);
                const Vec3 out = (a + b + d + e) * .25f - Vec3(0, c.y, .5f * (r[1].z + r[n - 2].z)) * 1.0f;
                const Vec3 flat = Vec3(out.x, out.y, i == 0 || i + 2 == n || r[i].s != r[i + 1].s ? out.z : 0);
                const Vec3 body = a.y + b.y < 2.0f * 1.42f ? col : m.look == 2 ? ink::chrome : ink::white;
                if (r[i].s < .01f) tri(t, flat, a, d, e, body);
                else if (r[i + 1].s < .01f) tri(t, flat, a, b, d, body);
                else facing(t, flat, a, b, e, d, body);
            }
        if (k.fine) for (float z : { 1.30f, .10f, -1.18f, -2.46f, -3.68f })
            for (int j = 0; j < sides; ++j) {
                const float a = TWO_PI * (float)j / (float)sides, b = TWO_PI * (float)(j + 1) / (float)sides;
                const Vec3 u(std::sin(a) * 1.195f, std::cos(a) * .915f, 0), v(std::sin(b) * 1.195f, std::cos(b) * .915f, 0), h(0, 0, .035f);
                facing(t, u + v, c + u + Vec3(0, 0, z) - h, c + v + Vec3(0, 0, z) - h, c + v + Vec3(0, 0, z) + h, c + u + Vec3(0, 0, z) + h, ink::silver);
            }
        k.sides(1.195f, 2.06f, -1.18f, .36f, name[m.look], m.look == 2 ? ink::navy : col, 4.4f);
        // Hatches along the top inside a rail, the walk, the ladder up to it.
        for (float z : { .75f, -.55f, -1.85f, -3.1f }) {
            if (k.fine) { rod(k.metal(), Vec3(0, 2.86f, z), Vec3(0, 2.98f, z), .25f, .22f, ink::silver, 14); k.box(.24f, 2.93f, z, .04f, .03f, .05f, ink::dark); }
            else k.box(0, 2.93f, z, .2f, .06f, .2f, ink::silver);
        }
        k.bars(Vec3(.46f, 3.04f, 1.2f), Vec3(.46f, 3.04f, -3.6f), .018f, ink::silver);
        if (k.fine) for (float z = 1.2f; z > -3.7f; z -= .96f) k.bars(Vec3(.46f, 2.80f, z), Vec3(.46f, 3.04f, z), .016f, ink::silver);
        k.bars(Vec3(.24f, .80f, -4.12f), Vec3(.24f, 2.90f, -4.10f), .018f, ink::silver);
        if (k.fine) for (float y = 1.0f; y < 2.9f; y += .30f) k.bar(Vec3(-.24f, y, -4.12f), Vec3(.24f, y, -4.12f), .015f, ink::silver);
        // Skirt, valves, the hose on its reel by the kerb.
        k.pair(1.12f, .98f, 1.15f, .05f, .20f, .55f, col);
        k.box(0, 1.00f, -3.9f, 1.12f, .10f, .22f, ink::dark);
        k.soft(Vec3(.86f, .86f, .35f), Vec3(.30f, .30f, .42f), .06f, ink::dark);
        if (k.fine) {
            k.turned(Vec3(.95f, .92f, -3.42f), { { .10f, -.22f }, { .30f, -.22f }, { .30f, -.18f }, { .24f, -.16f }, { .24f, .16f }, { .30f, .18f }, { .30f, .22f }, { .10f, .22f } }, ink::black, 18);
            for (int i = 0; i < 3; ++i) rod(k.metal(), Vec3(-.95f + .24f * (float)i, .70f, -.0f), Vec3(-.95f + .24f * (float)i, .95f, 0), .05f, .05f, i == 1 ? ink::yellow : ink::red, 8);
        }
        k.box(0, .66f, -4.22f, 1.12f, .09f, .06f, ink::dark);
        k.plate(.84f, -4.29f, -1, "HO 55 118");
        if (k.fine) for (float x : { -.80f, .80f }) block(k.metal(), Vec3(x, 1.30f, -4.08f), Vec3(.11f, .11f, 0), Vec3(-.11f, .11f, 0), Vec3(0, 0, .008f), ink::orange);
        guard(k, .92f, .54f, m.size.rear, m.size.wheel + .74f, .50f, ink::silver, .20f, .80f);
        axle(k, m.size.wheel, m.size.rear + .60f, .95f);
        axle(k, m.size.wheel, m.size.rear - .60f, .95f);
        axle(k, m.size.wheel, m.size.front, .95f);
    });
    m.wheels({ m.size.front }, 1.15f, .28f, Hub::Lorry, WagonMove::Steer, false, ink::chrome * .8f);
    m.wheels({ m.size.rear + .60f, m.size.rear - .60f }, 1.19f, .54f, Hub::Dual, WagonMove::Roll, false, ink::chrome * .8f);
    m.lights({ .82f, 1.06f, 4.275f, .90f, .70f, -4.285f });
}

void flatbed(Maker& m) {
    static const Vec3 paint[] = { Vec3(.09f, .20f, .38f), ink::orange, Vec3(.12f, .13f, .14f) };
    static const char* const name[] = { "KESTREL STEEL", "BRICKYARD SUPPLY", "ALDER TIMBER" };
    const Vec3 col = paint[m.look];
    m.body([&](Kit& k) {
        chassis(k, 1.9f, -4.3f, .80f);
        const Shell s = cab(k, { 4.36f, 2.06f, .50f, 1.62f, 2.50f, 1.10f, .76f, 1.52f, m.size.front, m.size.wheel, col, col });
        k.grille(.84f, 1.30f, .56f, 4.37f, 5, ink::chrome);
        bumper(k, .58f, 4.33f, 1.12f, ink::dark);
        k.mirror(s.width(3.2f, 1.9f), 1.96f, 3.40f, .46f);
        k.rung(1.0f, 1.16f, .46f, 2.40f, ink::dark);
        k.sides(s.width(2.6f, 1.05f), 1.18f, 2.72f, .10f, name[m.look], ink::white, .95f);
        k.plate(.60f, 4.43f, 1, "FB 73 940");
        marker(k, 2.52f, 3.0f);
        // The deck: planks in a steel frame, a headboard, stakes and straps.
        k.box(0, 1.08f, -1.22f, 1.24f, .07f, 3.12f, ink::dark);
        if (k.fine) for (int i = 0; i < 9; ++i) k.box(-1.06f + .265f * (float)i, 1.155f, -1.22f, .125f, .012f, 3.08f, ink::wood * (i % 3 == 0 ? .85f : i % 3 == 1 ? 1.0f : 1.12f));
        else k.box(0, 1.155f, -1.22f, 1.2f, .012f, 3.08f, ink::wood);
        k.box(0, 1.72f, 1.88f, 1.20f, .58f, .035f, ink::dark);
        if (k.fine) for (float x = -1.0f; x < 1.1f; x += .4f) k.box(x, 1.72f, 1.93f, .03f, .56f, .02f, col);
        const float deck = 1.17f;
        SimpleMeshData& l = k.metal();
        if (m.look == 0) {                                      // steel: girders and a bundle of pipe
            for (int i = 0; i < 3; ++i) {
                const float x = -.80f + .52f * (float)i;
                k.box(x, deck + .12f, -1.2f, .16f, .018f, 2.75f, ink::red * .8f);
                k.box(x, deck + .26f, -1.2f, .015f, .13f, 2.75f, ink::red * .8f);
                k.box(x, deck + .40f, -1.2f, .16f, .018f, 2.75f, ink::red * .8f);
            }
            for (int i = 0; i < 6; ++i) rod(l, Vec3(.62f + .22f * (float)(i % 3 - (i > 2 ? .5f : 0)), deck + .19f + (i > 2 ? .19f : 0), -3.9f), Vec3(.62f + .22f * (float)(i % 3 - (i > 2 ? .5f : 0)), deck + .19f + (i > 2 ? .19f : 0), 1.3f), .105f, .105f, ink::silver, k.fine ? 10 : 5);
            if (k.fine) for (float z : { .6f, -1.2f, -3.0f }) k.box(0, deck + .045f, z, 1.12f, .045f, .05f, ink::wood);
        } else if (m.look == 1) {                               // pallets of brick
            for (int i = 0; i < 6; ++i) {
                const float x = (i & 1) ? .58f : -.58f, z = 1.05f - 1.5f * (float)(i / 2);
                if (i == 5) continue;
                const float h = i == 4 ? .30f : .48f;
                k.box(x, deck + .06f, z, .52f, .05f, .60f, ink::wood);
                k.box(x, deck + .12f + h, z, .48f, h, .56f, Vec3(.42f, .15f, .10f));
                if (k.fine) for (float y = deck + .32f; y < deck + 2 * h; y += .2f) k.box(x, y, z, .484f, .008f, .564f, Vec3(.30f, .11f, .08f));
                if (k.fine) for (float dz : { -.3f, .3f }) k.box(x, deck + .12f + h, z + dz, .488f, h + .006f, .02f, ink::dark);
            }
        } else {                                                // planed timber under straps
            for (int layer = 0; layer < 3; ++layer) {
                const float y = deck + .17f + .27f * (float)layer;
                const int across = k.fine ? 6 : 1;
                for (int i = 0; i < across; ++i) {
                    const float w = 2.1f / (float)across;
                    k.box(-1.05f + w * ((float)i + .5f), y, -1.25f + ((i + layer) % 3 == 0 ? .08f : 0.0f), .5f * w - .008f, .115f, 2.7f, Vec3(.50f, .35f, .17f) * (1.0f - .07f * (float)((i * 3 + layer) % 4)));
                }
                if (k.fine) for (float z : { .8f, -1.2f, -3.2f }) k.box(0, y - .14f, z, 1.04f, .022f, .04f, ink::wood * .8f);
            }
        }
        const float high = m.look == 0 ? deck + .50f : m.look == 1 ? deck + 1.09f : deck + .86f;
        if (k.fine) for (float z : { .35f, -1.3f, -2.9f }) {
            k.box(0, high, z, 1.10f, .008f, .035f, ink::yellow);
            k.bars(Vec3(1.10f, high, z), Vec3(1.25f, 1.06f, z), .014f, ink::yellow);
        }
        k.box(0, .74f, -4.32f, 1.12f, .08f, .05f, ink::black);
        k.plate(.94f, -4.37f, -1, "FB 73 940");
        tankAndLocker(k, .84f, .75f, .74f, ink::dark);
        axle(k, m.size.wheel, m.size.rear + .56f, .95f);
        axle(k, m.size.wheel, m.size.rear - .56f, .95f);
        axle(k, m.size.wheel, m.size.front, .95f);
        flaps(k, .94f, m.size.rear - 1.18f, m.size.wheel, .52f);
    });
    m.wheels({ m.size.front }, 1.16f, .28f, Hub::Lorry, WagonMove::Steer);
    m.wheels({ m.size.rear + .56f, m.size.rear - .56f }, 1.20f, .54f, Hub::Dual, WagonMove::Roll);
    m.lights({ .82f, 1.08f, 4.375f, .92f, .76f, -4.375f });
}

void mixer(Maker& m) {
    static const Vec3 paint[] = { ink::white, ink::yellow, Vec3(.13f, .30f, .28f) }, second[] = { Vec3(.10f, .34f, .20f), ink::dark, ink::cream };
    static const char* const name[] = { "GRANITE BAY", "CONWAY READY MIX", "STONEGATE" };
    const Vec3 col = paint[m.look], two = second[m.look];
    // The drum leans back: its axis from low behind the cab to high over the tail.
    const Vec3 low(0, 1.92f, 1.55f), high(0, 2.62f, -3.05f), axis = normalize(low - high);
    auto drumSkin = [&](Kit& k, bool centred) {
        // A profile along the axis: small end by the cab, a belly, a long cone to the mouth.
        const std::vector<Ring> line{ { 0.0f, -2.32f }, { .42f, -2.32f }, { .50f, -2.30f }, { .56f, -2.05f }, { 1.02f, -.55f }, { 1.12f, .10f }, { 1.12f, .92f }, { .92f, 1.72f }, { .55f, 2.16f }, { 0.0f, 2.24f } };
        const size_t from = k.metal().verts.size();
        const int n = k.fine ? 24 : 9;
        lathe(k.metal(), Vec3(), line, col, n);
        if (k.fine) {
            // Two stripes wound round it, which is how anybody sees that it turns.
            for (int s = 0; s < 2; ++s)
                for (int i = 0; i < 22; ++i) {
                    auto at = [&](int j, float dy) {
                        const float y = -1.95f + 3.5f * (float)j / 22.0f + dy, a = PI * (float)s + 4.4f * (float)j / 22.0f;
                        float r = 1.12f;
                        for (size_t q = 0; q + 1 < line.size(); ++q) if (y >= line[q].y && y <= line[q + 1].y) r = lerpf(line[q].r, line[q + 1].r, (y - line[q].y) / (line[q + 1].y - line[q].y));
                        return Vec3(std::sin(a) * (r + .022f), y, std::cos(a) * (r + .022f));
                    };
                    const Vec3 a = at(i, -.13f), b = at(i + 1, -.13f), c = at(i + 1, .13f), d = at(i, .13f);
                    facing(k.metal(), Vec3(a.x + b.x, 0, a.z + b.z), a, b, c, d, two);
                }
        }
        // Upright to leaning: y becomes the axis.
        const Quat q = fromTo(Vec3(0, 1, 0), axis);
        const Vec3 mid = centred ? Vec3() : (low + high) * .5f;
        for (size_t i = from; i < k.metal().verts.size(); ++i) {
            SimpleVertex& v = k.metal().verts[i];
            v.pos = rotate(q, v.pos) + mid;
            v.nrm = rotate(q, v.nrm);
        }
    };
    m.body([&](Kit& k) {
        chassis(k, 1.9f, -4.0f, .84f);
        const Shell s = cab(k, { 4.44f, 2.18f, .54f, 1.70f, 2.62f, 1.12f, .70f, 1.60f, m.size.front, m.size.wheel, col, two });
        k.grille(.90f, 1.38f, .58f, 4.45f, 5, ink::chrome);
        bumper(k, .62f, 4.41f, 1.14f, ink::dark);
        k.mirror(s.width(3.2f, 2.0f), 2.06f, 3.46f, .48f);
        k.rung(1.0f, 1.16f, .50f, 2.50f, ink::dark);
        k.plate(.64f, 4.51f, 1, "CM 26 605");
        k.sides(s.width(2.7f, 1.2f), 1.24f, 2.86f, .10f, name[m.look], ink::white, .95f);
        // Pedestals the drum rides on, the water tank between, the chute and hopper behind.
        k.box(0, 1.36f, 1.72f, .50f, .46f, .16f, ink::dark);
        k.pair(.55f, 1.42f, -2.75f, .10f, .62f, .13f, ink::dark);
        k.box(0, 1.84f, -2.80f, .66f, .08f, .12f, ink::dark);
        k.soft(Vec3(-.94f, 1.30f, .95f), Vec3(.20f, .32f, .48f), .10f, ink::silver);
        k.pair(1.02f, 1.02f, -1.1f, .22f, .03f, 2.6f, two);
        SimpleMeshData& t = k.metal();
        const Vec3 mouth = high + axis * -.18f;
        for (float e : { -1.0f, 1.0f }) {                       // hopper above the mouth, chute below it
            facing(t, Vec3(e, .3f, 0), mouth + Vec3(e * .30f, .18f, .10f), mouth + Vec3(e * .30f, .18f, -.50f), mouth + Vec3(e * .52f, .84f, -.66f), mouth + Vec3(e * .52f, .84f, .16f), two);
            facing(t, Vec3(-e, -.3f, 0), mouth + Vec3(e * .28f, .18f, .10f), mouth + Vec3(e * .28f, .18f, -.50f), mouth + Vec3(e * .50f, .84f, -.66f), mouth + Vec3(e * .50f, .84f, .16f), ink::grey);
        }
        for (float f : { -1.0f, 1.0f }) {
            const float z0 = f < 0 ? -.50f : .10f, z1 = f < 0 ? -.66f : .16f;
            for (float o : { 1.0f, -1.0f })
                facing(t, Vec3(0, 0, f * o), mouth + Vec3(-.30f, .18f, z0 - f * (o < 0 ? .02f : 0)), mouth + Vec3(.30f, .18f, z0 - f * (o < 0 ? .02f : 0)), mouth + Vec3(.52f, .84f, z1 - f * (o < 0 ? .02f : 0)), mouth + Vec3(-.52f, .84f, z1 - f * (o < 0 ? .02f : 0)), o > 0 ? two : ink::grey);
        }
        const Vec3 c0(0, 2.02f, -3.62f), c1(0, 1.06f, -4.52f);
        const Vec3 run = normalize(c1 - c0), side(1, 0, 0), up = cross(run, side);
        block(t, (c0 + c1) * .5f, side * .27f, up * .022f, run * (.5f * length(c1 - c0)), ink::silver);
        for (float e : { -1.0f, 1.0f }) block(t, (c0 + c1) * .5f + side * (.27f * e) + up * (up.y > 0 ? .10f : -.10f), side * .018f, up * .11f, run * (.5f * length(c1 - c0)), ink::silver);
        k.bars(Vec3(.30f, .92f, -3.95f), Vec3(.16f, 1.72f, -3.92f), .035f, ink::dark);
        if (k.fine) {
            k.bars(Vec3(.72f, .95f, -4.02f), Vec3(.62f, 3.10f, -3.55f), .022f, ink::yellow);
            for (int i = 0; i < 7; ++i) { const float u = (float)i / 7.0f; k.bar(Vec3(.72f - .10f * u, 1.0f + 2.1f * u, -4.01f + .45f * u), Vec3(.46f, 1.0f + 2.1f * u, -4.01f + .45f * u), .016f, ink::yellow); }
        }
        k.box(0, .74f, -4.10f, 1.10f, .09f, .06f, ink::black);
        k.plate(.94f, -4.17f, -1, "CM 26 605");
        guard(k, .92f, .56f, m.size.rear, m.size.wheel + .78f, .50f, two, .20f, .80f);
        for (float z : { m.size.rear + .62f, m.size.rear - .62f, m.size.front }) axle(k, m.size.wheel, z, .95f);
        if (!k.fine) drumSkin(k, false);
    });
    WagonPiece& drum_ = m.piece(WagonMove::Drum, [&](Kit& k) { drumSkin(k, true); }, 420.0f);
    drum_.at = { { (low + high) * .5f } };
    drum_.axis = axis;
    m.wheels({ m.size.front }, 1.17f, .30f, Hub::Lorry, WagonMove::Steer, false, two);
    m.wheels({ m.size.rear + .62f, m.size.rear - .62f }, 1.22f, .56f, Hub::Dual, WagonMove::Roll, false, two);
    m.lights({ .84f, 1.14f, 4.455f, .90f, .76f, -4.165f });
    m.lamps(WagonMove::FlashA, [&](NyPart& p) { lensBox(p, Vec3(0, 2.72f, 2.7f), Vec3(.10f, .07f, .10f), ink::lampAmber); });
}

void tow(Maker& m) {
    static const Vec3 paint[] = { Vec3(.60f, .10f, .06f), ink::navy * 1.6f, ink::yellow };
    static const char* const name[] = { "MACE RECOVERY", "ALL NIGHT TOW", "HUDDERS AUTO" };
    const Vec3 col = paint[m.look], word = m.look == 2 ? ink::navy : ink::white;
    // The boom rises from the deck; the car it carries hangs by its front wheels.
    const Vec3 foot(0, 1.42f, -.62f);
    m.body([&](Kit& k) {
        chassis(k, 1.6f, -3.6f, .74f);
        const Shell s = cab(k, { 3.86f, 1.10f, .48f, 1.52f, 2.36f, 1.06f, .84f, 1.42f, m.size.front, m.size.wheel, col, col, 1 });
        k.grille(.80f, 1.18f, .58f, 3.87f, 4, ink::chrome);
        bumper(k, .56f, 3.84f, 1.10f, ink::chrome * .8f);
        if (k.fine) for (float x : { -.45f, .45f }) k.bar(Vec3(x, .50f, 3.98f), Vec3(x, 1.10f, 3.98f), .035f, ink::black);
        k.mirror(s.width(2.6f, 1.8f), 1.82f, 2.78f, .42f);
        k.rung(1.0f, 1.16f, .44f, 1.95f, ink::dark);
        k.sides(s.width(1.9f, 1.05f), 1.06f, 1.86f, .13f, name[m.look], word, .9f);
        k.stripe(s, 0, 2.05f, 1.14f, .84f, .92f, word);
        // The service body: lockers over the wheels with a well between them.
        for (float e : { -1.0f, 1.0f }) {
            Shell b;
            b.top = { { .98f, 1.44f }, { -3.20f, 1.44f } };
            b.bottom = { { .98f, .62f }, { -3.20f, .62f } };
            b.wide = .30f; b.belt = 1.0f; b.col = col; b.crown = .02f;
            b.arches = { { m.size.rear, m.size.wheel, m.size.wheel + .10f } };
            const size_t from = k.metal().verts.size();
            k.shell(b);
            for (size_t i = from; i < k.metal().verts.size(); ++i) k.metal().verts[i].pos.x += e * .90f;
            if (!k.fine) continue;
            for (float z : { .52f, -.32f, -2.72f }) {
                k.box(e * 1.204f, 1.10f, z, .006f, .26f, .36f, col * .85f);
                k.box(e * 1.214f, 1.10f, z + .22f, .008f, .03f, .06f, ink::chrome);
            }
        }
        k.box(0, 1.06f, -1.10f, .62f, .05f, 2.08f, ink::dark);
        k.box(0, 1.36f, -.62f, .42f, .26f, .34f, ink::dark);       // the winch house
        if (k.fine) for (float x : { -.2f, .2f }) k.turned(Vec3(x, 1.66f, -.30f), { { 0, -.13f }, { .15f, -.13f }, { .15f, -.11f }, { .09f, -.10f }, { .09f, .10f }, { .15f, .11f }, { .15f, .13f }, { 0, .13f } }, ink::grey, 14);
        k.bars(Vec3(.98f, 1.44f, .92f), Vec3(.98f, 2.52f, .92f), .04f, ink::black);
        k.box(0, 2.52f, .92f, 1.02f, .05f, .06f, ink::black);
        k.box(0, .64f, -3.36f, 1.12f, .10f, .16f, ink::dark);
        k.plate(.84f, -3.535f, -1, "TOW 418");
        k.box(0, .46f, -3.62f, .10f, .05f, .34f, ink::black);       // the lift under the tail
        k.box(0, .40f, -3.86f, .84f, .045f, .06f, ink::yellow);
        axle(k, m.size.wheel, m.size.rear, .95f);
        axle(k, m.size.wheel, m.size.front, .95f);
        if (!k.fine) {
            k.box(-.16f, 1.95f, -1.75f, .06f, .10f, 1.2f, col);
            k.box(.16f, 1.95f, -1.75f, .06f, .10f, 1.2f, col);
        }
    });
    WagonPiece& boom = m.piece(WagonMove::Hinge, [&](Kit& k) {
        for (float e : { -1.0f, 1.0f }) {
            block(k.metal(), Vec3(e * .17f, .10f, -1.22f), Vec3(.05f, 0, 0), Vec3(0, .085f, 0), Vec3(0, 0, 1.24f), col);
            k.turned(Vec3(e * .17f, .10f, -2.50f), { { 0, -.05f }, { .12f, -.05f }, { .12f, .05f }, { 0, .05f } }, ink::grey, 12);
        }
        for (float z : { -.5f, -1.3f, -2.1f }) k.box(0, .10f, z, .15f, .05f, .05f, col);
        rod(k.metal(), Vec3(0, -.10f, -.1f), Vec3(0, .06f, -1.1f), .055f, .04f, ink::chrome, 8);
    }, 260.0f);
    boom.at = { { foot + Vec3(0, .25f, 0) } };
    boom.from = .08f; boom.to = .62f;
    // The rope and the car, there while there is a job on the hook.
    WagonPiece& load = m.piece(WagonMove::Aside, [&](Kit& k) {
        static const Vec3 any[] = { Vec3(.14f, .28f, .30f), Vec3(.42f, .40f, .36f), Vec3(.30f, .07f, .07f) };
        saloon(k, any[m.look]);
        // Hung by the front: tipped about its back wheels, its nose towards the lorry.
        const Quat q = Quat::rotX(-.16f);
        const Vec3 c(0, .02f, -1.46f), rear(0, .33f, -1.46f);
        for (SimpleMeshData* d : { &k.metal(), &k.cloth() })
            for (SimpleVertex& v : d->verts) { v.pos = rotate(q, v.pos - rear) + rear + c; v.nrm = rotate(q, v.nrm); }
        for (float x : { -.5f, .5f }) k.bar(Vec3(x * .34f, 3.15f, 1.22f), Vec3(x, .95f, .55f), .014f, ink::silver);
    }, 260.0f);
    load.behind = true;
    m.wheels({ m.size.front }, 1.12f, .27f, Hub::Lorry, WagonMove::Steer, false, ink::white * .9f);
    m.wheels({ m.size.rear }, 1.16f, .52f, Hub::Dual, WagonMove::Roll, false, ink::white * .9f);
    m.lights({ .84f, .98f, 3.875f, .96f, .66f, -3.525f, .12f, .06f });
    m.lamps(WagonMove::FlashA, [&](NyPart& p) { lensBox(p, Vec3(-.45f, 2.44f, 2.0f), Vec3(.30f, .065f, .11f), ink::lampAmber); });
    m.lamps(WagonMove::FlashB, [&](NyPart& p) { lensBox(p, Vec3(.45f, 2.44f, 2.0f), Vec3(.30f, .065f, .11f), ink::lampAmber); });
}

} // namespace nywagon
} // namespace pm
