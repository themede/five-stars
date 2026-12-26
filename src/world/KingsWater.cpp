// The borough's river side: a promenade along the quay, the ferry's landing, a
// market under the bridge's approach; and Gravel Basin, the dock south of them, with
// its cranes, barges, grain silos, gasholders and a yard where boats are mended.
#include "KingsKit.h"

namespace pm {
namespace kingspart {
namespace {
constexpr float kEdge = kings::kBankX;

void bollard(NyDetail& out, NyPart& p, const Vec3& at) {
    lathe(p.of(NySkin::Ironwork), at, { { .24f, 0 }, { .19f, .1f }, { .16f, .42f }, { .27f, .50f }, { .27f, .58f }, { 0, .66f } }, kIron, 9);
    out.solid(at + kUp * .32f, Vec3(.2f, .32f, .2f), Surface::Metal);
}

void promenade(const NewYork& city, NyDetail& out) {
    NyPatches p(80.0f, 190.0f), edge(200.0f, 0.0f);
    uint32_t rng = 0x9A11u;
    auto clear = [&](float x, float z) { return city.decks().ceiling(x, z, -2.0f) > 50.0f; };
    // The coping, block by block, all the way round the dock too.
    auto coping = [&](const Vec3& a, const Vec3& b, const Vec3& in) {
        const int n = std::max(1, (int)(length(b - a) / 4.0f));
        const Vec3 d = (b - a) * (.5f / (float)n);
        for (int i = 0; i < n; ++i) {
            const Vec3 c = lerp(a, b, ((float)i + .5f) / (float)n) + in * .35f;
            block(edge.at(c).of(NySkin::Granite), c + kUp * -.04f, d * .985f, kUp * .12f, in * .42f, kGranite * pick(rng, .86f, 1.08f));
        }
    };
    const float z0 = kings::kDockZ0, z1 = kings::kDockZ1, in = kings::kDockX;
    coping(Vec3(kEdge, 0, -795), Vec3(kEdge, 0, z0), Vec3(1, 0, 0));
    coping(Vec3(kEdge, 0, z0), Vec3(in, 0, z0), Vec3(0, 0, -1));
    coping(Vec3(in, 0, z0), Vec3(in, 0, z1), Vec3(1, 0, 0));
    coping(Vec3(kEdge, 0, z1), Vec3(in, 0, z1), Vec3(0, 0, 1));
    coping(Vec3(kEdge, 0, z1), Vec3(kEdge, 0, 900), Vec3(1, 0, 0));

    // Railings by the lawns, bollards by the stores, nothing where the ferry lands.
    for (float z = 40; z < 449; z += 12.0f) {
        if (std::fabs(z + 6 - 240) < 18) continue;                     // the bridge's towers
        const Vec3 a(kEdge + 1.0f, 0, z), b(kEdge + 1.0f, 0, std::min(z + 11.7f, 449.0f));
        rail(out, p.at(a).of(NySkin::Ironwork), a, b, kIron, 2.0f, 4);
        if (((int)z / 12) % 2 == 0) bench(out, p.at(a), a + Vec3(3.4f, 0, 5), -HALF_PI, kPlank, kIron);
        else if (clear(a.x + 3.0f, z + 5)) lampPost(out, p.at(a), a + Vec3(2.8f, 0, 5), 4.3f, kIron);
    }
    for (float z = -190; z < 890; z += 13.0f) {
        if (z > -46 && z < 452) continue;
        const Vec3 a(kEdge + 1.3f, 0, z);
        bollard(out, p.at(a), a);
        if (((int)(z + 200) / 13) % 3 == 1) lampPost(out, p.at(a), a + Vec3(2.2f, 0, 6), 4.6f, kIron);
        // Rings and timber fenders down the face of the quay.
        for (float k : { -3.0f, 3.0f }) beam(p.at(a).of(NySkin::Planks), Vec3(kEdge - .28f, -2.5f, z + k), Vec3(kEdge - .28f, .2f, z + k), .17f, kTimber);
    }
    // Two rows of planes shade the lawns; a path of brick runs between them.
    for (float z = 52; z < 442; z += 13.0f) {
        if (std::fabs(z - 240) < 36) continue;
        for (float x : { kEdge + 11.0f, kEdge + 66.0f }) if (clear(x, z)) {
            out.trees.push_back({ Vec3(x, 0, z), pick(rng, 9, 12), pick(rng, 2.8f, 3.6f), dice(rng, 1000) });
            out.solid(Vec3(x, 1.5f, z), Vec3(.2f, 1.5f, .2f), Surface::Wood);
        }
    }
    for (float s : { 128.0f, 357.0f }) {                               // the paths cross each lawn
        const float h = s < 200 ? 76.0f : 81.0f;
        mat(edge.at(Vec3(1941, 0, s)).of(NySkin::Brick), 1939.8f, s - h, 1942.2f, s + h, .045f, Vec3(.34f, .22f, .17f));
        mat(edge.at(Vec3(1941, 0, s)).of(NySkin::Brick), 1914.0f, s - 1.2f, 1968.0f, s + 1.2f, .05f, Vec3(.34f, .22f, .17f));
        // Where they meet, something to walk up to: a ship's screw, and an anchor.
        const Vec3 c(1941, 0, s);
        NyPart& q = p.at(c);
        lathe(q.of(NySkin::Granite), c, { { 2.6f, 0 }, { 2.6f, .35f }, { 1.4f, .4f }, { 1.2f, 1.3f }, { 0, 1.31f } }, kGranite, 14);
        out.solid(c + kUp * .7f, Vec3(1.2f, .7f, 1.2f));
        out.solid(c + kUp * .18f, Vec3(2.2f, .18f, 2.2f));
        const Vec3 bronze(.36f, .24f, .10f);
        SimpleMeshData& m = q.of(NySkin::Metal);
        if (s < 200) {
            rod(m, c + Vec3(-.5f, 2.9f, 0), c + Vec3(.6f, 2.9f, 0), .42f, .22f, bronze, 12);
            beam(m, c + kUp * 1.2f, c + kUp * 2.6f, .2f, kIron);
            for (int k = 0; k < 4; ++k) {
                const float a = HALF_PI * (float)k + .4f;
                const Vec3 u(0, std::cos(a), std::sin(a)), v(0, -std::sin(a), std::cos(a)), o = c + kUp * 2.9f;
                const Vec3 t(.30f, 0, 0);
                cloth(m, o + u * .3f - v * .2f - t, o + u * .3f + v * .2f + t, o + u * 1.55f + v * .75f + t * .6f, o + u * 1.6f - v * .55f - t * .6f, bronze);
            }
        } else {
            beam(m, c + kUp * 1.2f, c + kUp * 4.6f, .13f, kIron);
            beam(m, c + Vec3(0, 4.1f, -1.0f), c + Vec3(0, 4.1f, 1.0f), .10f, kIron);
            for (float k : { -1.0f, 1.0f }) for (int i = 0; i < 6; ++i) {
                const float a0 = .22f * (float)i, a1 = .22f * (float)(i + 1);
                beam(m, c + Vec3(0, 3.1f - 1.7f * std::cos(a0), k * 1.7f * std::sin(a0)), c + Vec3(0, 3.1f - 1.7f * std::cos(a1), k * 1.7f * std::sin(a1)), .13f, kIron);
            }
            for (int i = 0; i < 12; ++i) { const float a = TWO_PI * (float)i / 12, b = TWO_PI * (float)(i + 1) / 12; beam(m, c + Vec3(0, 4.9f + .3f * std::cos(a), .3f * std::sin(a)), c + Vec3(0, 4.9f + .3f * std::cos(b), .3f * std::sin(b)), .04f, kIron); }
        }
    }
    out.places.push_back({ NyUse::Look, Vec3(kEdge + 2.2f, 0, 128), 1.4f, -HALF_PI, 0, Vec3(), "The first borough, over the water" });
    edge.into(out);
    p.into(out);
}

// A hall one walks through, from the street to the boats.
void landing(NyDetail& out) {
    NyPart p, fine;
    fine.range = 230.0f;
    SimpleMeshData& b = p.of(NySkin::Brick);
    SimpleMeshData& s = p.of(NySkin::Stone);
    const float x0 = kEdge + 10, x1 = kEdge + 36, half = 19, high = 7.2f;
    const Vec3 brick(.42f, .24f, .17f), c(.5f * (x0 + x1), 0, 0);
    const std::vector<Hole> ends{ { 7.0f, 10.0f, 0, 3.4f }, { 13.5f, 24.5f, 1.1f, 5.2f }, { 28.0f, 31.0f, 0, 3.4f } };
    const std::vector<Hole> sides{ { 4, 8, 1.2f, 5.0f }, { 11, 15, 1.2f, 5.0f }, { 18, 22, 1.2f, 5.0f } };
    wall(out, b, Vec3(x0, 0, -half), Vec3(0, 0, 1), 2 * half, high, .4f, ends, brick, Surface::Stone);
    wall(out, b, Vec3(x1, 0, -half), Vec3(0, 0, 1), 2 * half, high, .4f, ends, brick, Surface::Stone);
    wall(out, b, Vec3(x0, 0, -half), Vec3(1, 0, 0), x1 - x0, high, .4f, sides, brick, Surface::Stone);
    wall(out, b, Vec3(x0, 0, half), Vec3(1, 0, 0), x1 - x0, high, .4f, sides, brick, Surface::Stone);
    mat(s, x0, -half, x1, half, .035f, kLime * .8f);
    for (int i = 0; i < 13; ++i) for (int k = i & 1; k < 19; k += 2) mat(fine.of(NySkin::Granite), x0 + 2.0f * (float)i, -half + 2.0f * (float)k, x0 + 2.0f * (float)(i + 1), -half + 2.0f * (float)(k + 1), .045f, kGranite * .55f);
    facing(p.of(NySkin::Moulded), -kUp, Vec3(x0, high, -half), Vec3(x1, high, -half), Vec3(x1, high, half), Vec3(x0, high, half), kWhite);
    out.solid(c + kUp * (high + .2f), Vec3(.5f * (x1 - x0) + .2f, .2f, half + .2f));
    box(s, c + kUp * (high + .2f), Vec3(.5f * (x1 - x0) + .55f, .2f, half + .55f), kLime);
    hip(p.of(NySkin::Patina), c + kUp * (high + .4f), .5f * (x1 - x0), half, 5.0f, .7f, Vec3(.20f, .33f, .28f));
    // Glass with bars in the big openings, stone round them.
    SimpleMeshData& g = fine.of(NySkin::Metal);
    for (float x : { x0, x1 }) {
        // The panes themselves, dark from the street and pale from within, in a frame with a sill.
        for (float s2 : { -1.0f, 1.0f }) nymesh::glazed(g, p.of(NySkin::SteelPaint), Vec3(x, 3.15f, 0), Vec3(0, 0, 1), Vec3(s2, 0, 0), 5.5f, 2.05f, 10, 3, .055f,
            (x == x0) == (s2 < 0) ? kPane : kPane * 3.0f, kWhite * .5f);
        const Side f(Vec3(x, 0, 0), Vec3(x == x0 ? -1.0f : 1.0f, 0, 0));
        for (float r : { -10.5f, 10.5f }) f.box(s, r, 3.6f, .25f, 1.9f, .2f, .3f, kLime);
        f.box(s, 0, .95f, .24f, 5.8f, .12f, .16f, kLime); f.box(s, 0, 5.35f, .24f, 5.8f, .18f, .16f, kLime);
        text(s, f.p(0, 5.85f, .24f), f.out, 1.0f, "FRONT STREET LANDING", kLime, .05f);
        for (float r : { -13.6f, 13.6f }) { ball(p.glow, f.p(r, 3.3f, .5f), Vec3(.2f, .28f, .2f), kWarm * .8f, 5, 8); out.lamps.push_back({ f.p(r, 3.3f, .9f), kWarm, 130, 12, 66, 24 }); }
    }
    for (float z : { -half, half }) for (float a : { 4.0f, 11.0f, 18.0f }) for (float s2 : { -1.0f, 1.0f })
        nymesh::glazed(g, p.of(NySkin::SteelPaint), Vec3(x0 + a + 2.0f, 3.1f, z), Vec3(1, 0, 0), Vec3(0, 0, s2), 2.0f, 1.9f, 4, 3, .05f, (z < 0) == (s2 < 0) ? kPane : kPane * 3.0f, kWhite * .5f);
    // The clock tower on the river side.
    const Vec3 t(x0 + 3.2f, 0, 0);
    box(b, t + kUp * 13.0f, Vec3(2.8f, 5.6f, 2.8f), brick);
    box(s, t + kUp * 18.8f, Vec3(3.2f, .25f, 3.2f), kLime);
    hip(p.of(NySkin::Patina), t + kUp * 19.0f, 2.8f, 2.8f, 6.5f, .3f, Vec3(.20f, .33f, .28f));
    for (int i = 0; i < 4; ++i) {
        const Side f(t + kUp * 16.2f, heading(HALF_PI * (float)i));
        for (int k = 0; k < 20; ++k) {
            const float a0 = TWO_PI * (float)k / 20, a1 = TWO_PI * (float)(k + 1) / 20;
            tri(p.glow, f.out, f.p(0, 0, 2.86f), f.p(1.5f * std::sin(a0), 1.5f * std::cos(a0), 2.86f), f.p(1.5f * std::sin(a1), 1.5f * std::cos(a1), 2.86f), Vec3(.62f, .58f, .46f));
        }
        for (int k = 0; k < 12; ++k) { const float a = TWO_PI * (float)k / 12; f.box(g, 1.3f * std::sin(a), 1.3f * std::cos(a), 2.88f, .06f, .10f, .02f, kIron); }
        beam(g, f.p(0, 0, 2.92f), f.p(.55f, .65f, 2.92f), .05f, kIron); beam(g, f.p(0, 0, 2.92f), f.p(-.25f, 1.2f, 2.92f), .04f, kIron);
    }
    // Inside: benches back to back, a ticket window, lamps on chains.
    for (float x : { x0 + 8.0f, x0 + 17.0f }) for (float z : { -4.0f, 0.0f, 4.0f }) for (float k : { -1.0f, 1.0f }) bench(out, fine, Vec3(x + k * .5f, 0, z), k * HALF_PI, kPlank, kIron);
    const Side d(Vec3(x0 + 13, 0, half - 2.6f), Vec3(0, 0, -1));
    d.box(fine.of(NySkin::Wood), 0, 1.4f, 0, 3.2f, 1.4f, .10f, Vec3(.26f, .16f, .09f));
    d.box(fine.of(NySkin::Planks), 0, 1.08f, .2f, 3.2f, .04f, .25f, kPlank);
    for (float r : { -1.6f, 1.6f }) d.sheet(g, r - .7f, r + .7f, 1.25f, 2.3f, .11f, kPane * 1.5f);
    text(g, d.p(0, 2.45f, .12f), d.out, .26f, "TICKETS  FERRIES HOURLY", kPaint[2], .008f);
    out.solid(d.p(0, 1.4f, -.8f), Vec3(3.2f, 1.4f, .9f), Surface::Wood);
    for (float x : { x0 + 7.0f, x0 + 19.0f }) for (float z : { -11.0f, 0.0f, 11.0f }) {
        beam(g, Vec3(x, 4.6f, z), Vec3(x, high, z), .015f, kIron);
        ball(p.glow, Vec3(x, 4.3f, z), Vec3(.34f, .30f, .34f), Vec3(.80f, .68f, .48f), 6, 10);
        if (x < x0 + 10 || z == 0) out.lamps.push_back({ Vec3(x, 4.1f, z), kWarm, 170, 14, 66, 30 });
    }
    out.rooms.push_back({ Vec3(x0 + .2f, 0, -half + .2f), Vec3(x1 - .2f, high, half - .2f), .42f, .4f, "Front Street Landing" });
    out.places.push_back({ NyUse::Look, d.p(0, 0, 1.2f), 1.3f, 0, 0, Vec3(), "Ferries to Riverfront Walk" });
    out.parts.push_back(std::move(p));
    out.parts.push_back(std::move(fine));
}

// Under the road where it is high: tents in two rows on the setts, between its columns.
void market(const NewYork& city, NyDetail& out) {
    NyPatches p(70.0f, 170.0f);
    uint32_t rng = 0x3A7Eu;
    for (float x = 2012; x < 2142; x += 6.4f)
        for (float s : { -1.0f, 1.0f }) {
            const Vec3 at(x, 0, kings::kPlazaZ + s * 5.4f);
            bool taken = false;
            for (const Decks::Bent& b : city.decks().bents()) taken = taken || (std::fabs(b.top.x - x) < 3.6f && std::fabs(b.top.z - at.z) < 12.0f);
            if (taken || city.decks().ceiling(at.x, at.z, 1.0f) < 5.6f || rnd(rng) < .12f) continue;
            NyPart& q = p.at(at);
            const Vec3 a = kPaint[dice(rng, 8)], face(0, 0, -s);
            const Side f(at, face);
            for (float r : { -2.4f, 2.4f }) for (float o : { -1.4f, 1.4f }) beam(q.of(NySkin::Ironwork), f.p(r, 0, o), f.p(r, 2.5f, o), .03f, kIron * 2);
            for (int k = 0; k < 6; ++k) for (float o : { -1.0f, 1.0f })
                cloth(q.of(NySkin::Plaster), f.p(-2.6f + .87f * (float)k, 3.2f, 0), f.p(-2.6f + .87f * (float)(k + 1), 3.2f, 0), f.p(-2.6f + .87f * (float)(k + 1), 2.45f, o * 1.8f), f.p(-2.6f + .87f * (float)k, 2.45f, o * 1.8f), k & 1 ? kPaint[5] : a);
            f.box(q.of(NySkin::Planks), 0, .82f, .5f, 2.2f, .04f, .55f, kPlank);
            f.sheet(q.of(NySkin::Plaster), -2.2f, 2.2f, .05f, .8f, 1.06f, a * .8f);
            out.solid(f.p(0, .43f, .5f), Vec3(2.2f, .43f, .55f), Surface::Wood);
            const int kind = dice(rng, 3);
            for (int k = 0; k < 7; ++k) {                              // crates of fruit, bric-a-brac, cloth in bolts
                const Vec3 o = f.p(-1.85f + .62f * (float)k, .87f, .5f), col = kPaint[dice(rng, 8)];
                if (kind == 0) {
                    block(q.of(NySkin::Planks), o + kUp * .06f, Vec3(.27f, 0, 0), kUp * .07f, Vec3(0, 0, .40f), kPlank * 1.2f);
                    for (int i = 0; i < 8; ++i) ball(q.of(NySkin::Plaster), o + Vec3(-.17f + .115f * (float)(i % 4), .17f, -.18f + .3f * (float)(i / 4)), Vec3(.075f, .07f, .075f), col * pick(rng, .85f, 1.1f), 3, 6);
                } else if (kind == 1) lathe(q.of(NySkin::Stone), o, { { .08f, 0 }, { pick(rng, .10f, .2f), .14f }, { .06f, .3f }, { .09f, .36f }, { 0, .36f } }, col, 8);
                else rod(q.of(NySkin::Plaster), o + Vec3(0, .1f, -.42f), o + Vec3(0, .1f, .42f), .1f, .1f, col, 8);
            }
        }
    for (float x = 2018; x < 2140; x += 24) {
        const Vec3 l(x, 5.0f, kings::kPlazaZ);
        const float up = city.decks().ceiling(l.x, l.z, 1.0f);
        if (up > 50 || up < 5.6f) continue;
        beam(p.at(l).of(NySkin::Ironwork), l, Vec3(l.x, up, l.z), .02f, kIron);
        lathe(p.at(l).of(NySkin::Enamel), l - kUp * .1f, { { .38f, 0 }, { .1f, .25f }, { 0, .26f } }, kPaint[3] * .6f, 10);
        ball(p.at(l).glow, l - kUp * .12f, Vec3(.16f, .1f, .16f), kWarm * .85f, 4, 8);
        out.lamps.push_back({ l - kUp * .2f, kWarm, 190, 14, 66, 28 });
    }
    // Iron letters over the way in, at each end.
    p.into(out);
}
}

void waterfront(const NewYork& city, NyDetail& out) {
    promenade(city, out);
    landing(out);
    market(city, out);
}

// =============================== Gravel Basin ================================
namespace {
void barge(NyDetail& out, NyPart& p, const Vec3& c, float hx, float hz, const Vec3& col, int cargo, uint32_t& rng) {
    SimpleMeshData& m = p.of(NySkin::Metal);
    const float top = .75f;
    box(m, c + kUp * -.4f, Vec3(hx, 1.15f, hz), col);
    for (float s : { -1.0f, 1.0f }) {
        const bool lx = hx > hz;
        const Vec3 e = lx ? Vec3(s * hx, 0, 0) : Vec3(0, 0, s * hz), w = lx ? Vec3(0, 0, hz) : Vec3(hx, 0, 0), o = normalize(e);
        facing(m, o - kUp * .4f, c + e + kUp * top - w, c + e + kUp * top + w, c + e * .97f - kUp * 1.5f + w, c + e * .97f - kUp * 1.5f - w, col * .8f);
        box(m, c + (lx ? Vec3(0, top + .12f, s * (hz - .1f)) : Vec3(s * (hx - .1f), top + .12f, 0)), lx ? Vec3(hx, .12f, .1f) : Vec3(.1f, .12f, hz), col * .7f);
        for (float t : { -.8f, .8f }) lathe(m, c + e * .93f + w * t + kUp * top, { { .14f, 0 }, { .14f, .35f }, { .2f, .4f }, { 0, .45f } }, kIron, 7);
    }
    out.solid(c + kUp * -.4f, Vec3(hx, 1.15f, hz), Surface::Metal);
    if (cargo == 0)                                                    // gravel in three heaps
        for (int i = 0; i < 3; ++i) {
            const float t = -.62f + .62f * (float)i;
            const Vec3 q = c + (hx > hz ? Vec3(t * hx, top, 0) : Vec3(0, top, t * hz));
            nymesh::heap(p.of(NySkin::Gravel), q, Vec3(hx > hz ? .30f * hx : hx * .82f, pick(rng, 1.8f, 2.6f), hx > hz ? hz * .82f : .30f * hz), 91u + (uint32_t)dice(rng, 900), kLime * .62f);
            out.solid(q + kUp * .9f, Vec3(hx > hz ? .2f * hx : hx * .55f, .9f, hx > hz ? hz * .55f : .2f * hz));
        }
    else                                                               // crates and drums
        for (int i = 0; i < 10; ++i) {
            const Vec3 q = c + Vec3(pick(rng, -.75f, .75f) * hx, top, pick(rng, -.6f, .6f) * hz);
            if (i & 1) box(p.of(NySkin::Planks), q + kUp * .6f, Vec3(.8f, .6f, .7f), kPlank * pick(rng, .8f, 1.2f));
            else for (int k = 0; k < 3; ++k) lathe(m, q + Vec3(.62f * (float)k, 0, .1f * (float)(k & 1)), { { .29f, 0 }, { .29f, .88f }, { 0, .88f } }, kPaint[(i + k) % 8] * .7f, 9);
        }
}

void gasholder(NyDetail& out, const Vec3& c, float bell) {
    NyPart p;
    SimpleMeshData& m = p.of(NySkin::Metal);
    const float r = 22.0f, high = 33.0f;
    const int n = 18;
    lathe(p.of(NySkin::Brick), c, { { r + 1.2f, 0 }, { r + 1.2f, 1.2f }, { r + .7f, 1.3f } }, Vec3(.34f, .20f, .15f), 32);
    lathe(m, c, { { r - 1, 1.0f }, { r - 1, bell * .5f }, { r - 1.25f, bell * .5f + .1f }, { r - 1.25f, bell }, { r * .6f, bell + 2.1f }, { 0, bell + 2.9f } }, Vec3(.27f, .33f, .31f), 36);
    for (int i = 0; i < n; ++i) {
        const Vec3 a = heading(TWO_PI * (float)i / n) * r, b = heading(TWO_PI * (float)(i + 1) / n) * r, o = normalize(a);
        // A lattice standard, tapering: an iron column of the first storey, lighter over it.
        lathe(m, c + a, { { .55f, 0 }, { .55f, .6f }, { .34f, .9f }, { .30f, 10.6f }, { .5f, 11.0f }, { .5f, 11.4f }, { .27f, 11.6f }, { .25f, 21.6f }, { .42f, 22 }, { .42f, 22.4f }, { .22f, 22.6f }, { .20f, high }, { .4f, high + .2f }, { 0, high + 1.0f } }, kPaint[3] * .55f, 8);
        for (float y : { 11.2f, 22.2f, high - .3f }) {
            beam(m, c + a + kUp * y, c + b + kUp * y, .13f, kPaint[3] * .55f);
            beam(m, c + a + kUp * (y - 1.3f), c + b + kUp * (y - 1.3f), .09f, kPaint[3] * .55f);
            for (int k = 0; k < 4; ++k) beam(m, lerp(a, b, (float)k / 4) + c + kUp * (y - (k & 1 ? 0 : 1.3f)), lerp(a, b, (float)(k + 1) / 4) + c + kUp * (y - (k & 1 ? 1.3f : 0)), .05f, kPaint[3] * .5f);
        }
        rod(m, c + a - o * .9f + kUp * (bell + .1f), c + a - o * .3f + kUp * (bell + .1f), .22f, .22f, kIron, 8);       // the guide wheels
        if (i % 3 == 0) ball(p.glow, c + a + kUp * (high + 1.3f), Vec3(.18f, .18f, .18f), Vec3(.85f, .06f, .03f), 4, 6);
    }
    // A ladder up one side, with hoops.
    for (float s : { -.22f, .22f }) beam(m, c + Vec3(-r - .4f, 0, s + .9f), c + Vec3(-r - .4f, high - 1, s + .9f), .03f, kIron);
    for (float y = .4f; y < high - 1; y += .45f) beam(m, c + Vec3(-r - .4f, y, .68f), c + Vec3(-r - .4f, y, 1.12f), .016f, kIron);
    // Round, for the physics: a cross of three boxes.
    for (const Vec3& h : { Vec3(r + 1, 6, 9.2f), Vec3(9.2f, 6, r + 1), Vec3(16.6f, 6, 16.6f) }) out.solid(c + kUp * 6, h, Surface::Metal);
    out.parts.push_back(std::move(p));
}

void silos(NyDetail& out) {
    // The grain elevator: two rows of seven bins, a head house over them, a gallery to the quay.
    NyPart p;
    SimpleMeshData& s = p.of(NySkin::Plaster);
    const Vec3 c(2094, 0, -231), pale(.52f, .50f, .45f);
    const float r = 4.1f, h = 25.0f;
    for (int i = 0; i < 7; ++i) for (float k : { -1.0f, 1.0f }) {
        lathe(s, c + Vec3(-25.2f + 8.4f * (float)i, 0, k * 4.2f), { { r, 0 }, { r, h } }, pale * (i % 2 ? 1.0f : .95f), 18);
        if (k < 0) for (float y : { 7.0f, 14.0f, 21.0f }) lathe(p.of(NySkin::Metal), c + Vec3(-25.2f + 8.4f * (float)i, 0, k * 4.2f), { { r + .03f, y }, { r + .03f, y + .18f } }, kRust, 18);
    }
    out.solid(c + kUp * 14, Vec3(29.2f, 14, 8.2f));
    box(s, c + kUp * (h + .3f), Vec3(29.6f, .3f, 8.6f), pale * .85f);
    box(s, c + kUp * (h + 3.4f), Vec3(27, 2.8f, 4.6f), pale, &kPitch);
    box(s, c + Vec3(20, h + 9.4f, 0), Vec3(6, 8.8f, 5.2f), pale, &kPitch);
    for (float k : { -1.0f, 1.0f }) {
        const Side f(c, Vec3(0, 0, k));
        for (float x = -25; x < 13; x += 3.2f) f.sheet(p.of(NySkin::Metal), x * 1, x + 1.9f, h + 2.4f, h + 4.6f, 4.64f, kPane);
        for (float y = h + 4; y < h + 17; y += 3.4f) for (float x = -4; x < 4; x += 2.7f) f.sheet(p.of(NySkin::Metal), k * -20 + x, k * -20 + x + 1.6f, y, y + 1.7f, 5.24f, kPane);
        text(p.of(NySkin::Metal), f.p(k * 4, 15.4f, r + 4.35f), f.out, 3.4f, "GRAVEL BASIN GRAIN", Vec3(.16f, .13f, .11f), .02f);
    }
    // The conveyor: a boxed gallery on trestles, west then down to a loading leg over the water.
    const Vec3 a(c.x - 27, h + 2, c.z), b(1986, 15.5f, -266.5f);
    const Vec3 d = normalize(b - a), side = normalize(cross(kUp, d));
    block(p.of(NySkin::Metal), (a + b) * .5f, (b - a) * .5f, cross(d, side) * 1.3f, side * 1.1f, Vec3(.30f, .33f, .33f));
    for (int i = 1; i < 5; ++i) {
        const Vec3 q = lerp(a, b, (float)i / 5);
        for (float k : { -1.0f, 1.0f }) beam(p.of(NySkin::Brushed), Vec3(q.x, 0, q.z) + side * (k * 2.4f), q + side * k - kUp * 1.2f, .16f, kSteel);
        beam(p.of(NySkin::Brushed), lerp(Vec3(q.x, 0, q.z) + side * 2.4f, q + side, .1f), lerp(Vec3(q.x, 0, q.z) - side * 2.4f, q - side, .85f), .08f, kSteel);
        out.solid(Vec3(q.x, 2, q.z), Vec3(1.6f, 2, 1.6f), Surface::Metal);
    }
    rod(p.of(NySkin::Brushed), b, b + Vec3(-1.5f, -8, -11), .6f, .5f, kSteel, 10);
    out.parts.push_back(std::move(p));
}

void craneBases(NyDetail& out) {
    NyPart p;
    SimpleMeshData& m = p.of(NySkin::Metal);
    const Vec3 col = kPaint[2] * .9f;
    for (float x : kDockCraneX) {                                      // a portal wide enough for a railway wagon
        const Vec3 c(x, 0, kDockCraneZ);
        for (float a : { -1.0f, 1.0f }) for (float b : { -1.0f, 1.0f }) {
            const Vec3 f = c + Vec3(a * 4.2f, 0, b * kCraneGauge);
            beam(m, f + kUp * .8f, c + Vec3(a * 2.4f, kCraneY - 1.2f, b * 2.4f), .30f, col);
            box(m, f + kUp * .5f, Vec3(1.1f, .42f, .4f), kIron * 1.5f);
            for (float w : { -.6f, .6f }) rod(m, f + Vec3(w, .3f, -.2f), f + Vec3(w, .3f, .2f), .3f, .3f, kIron, 10);
            out.solid(f + kUp * 1.6f, Vec3(1.1f, 1.6f, .45f), Surface::Metal);
        }
        for (float b : { -1.0f, 1.0f }) { beam(m, c + Vec3(-3.6f, 5, b * 3.9f), c + Vec3(3.6f, 5, b * 3.9f), .18f, col); beam(m, c + Vec3(b * 3.6f, 6, -3.8f), c + Vec3(b * 3.6f, 6, 3.8f), .18f, col); }
        lathe(m, c + kUp * (kCraneY - 1.4f), { { 3.2f, 0 }, { 3.2f, .5f }, { 2.4f, .6f }, { 2.4f, 1.35f } }, col * .9f, 18);
        for (float s : { -.25f, .25f }) beam(m, c + Vec3(4.3f, .8f, s - 4.4f), c + Vec3(2.7f, kCraneY - 1, s - 2.4f), .03f, kIron);
    }
    for (float z : { kDockCraneZ - kCraneGauge, kDockCraneZ + kCraneGauge, kDockCraneZ - .72f, kDockCraneZ + .72f })   // their rails, and the wagons' between
        box(m, Vec3(1988, .05f, z), Vec3(66, .05f, .04f), Vec3(.28f, .25f, .23f));
    for (float x = 1923; x < 2053; x += .75f) box(p.of(NySkin::Planks), Vec3(x, .02f, kDockCraneZ), Vec3(.12f, .03f, 1.25f), kTimber);
    // Two box cars and a flat one on the siding.
    for (int i = 0; i < 3; ++i) {
        const Vec3 c(1972.0f + 13.4f * (float)i, 0, kDockCraneZ);
        const Vec3 rust = i == 1 ? kPaint[0] * .55f : kRust;
        for (float x : { -4.2f, 4.2f }) for (float w : { -.9f, .9f }) for (float s : { -.72f, .72f }) rod(m, c + Vec3(x + w, .5f, s - .06f), c + Vec3(x + w, .5f, s + .06f), .42f, .42f, kIron, 12);
        box(m, c + kUp * 1.05f, Vec3(6.1f, .14f, 1.35f), kIron * 1.6f);
        if (i < 2) {
            box(p.of(NySkin::Wood), c + kUp * 2.55f, Vec3(6.0f, 1.36f, 1.35f), rust, &kPitch);
            for (float s : { -1.0f, 1.0f }) { const Side f(c, Vec3(0, 0, s)); f.box(p.of(NySkin::Wood), 0, 2.5f, 1.40f, 1.1f, 1.2f, .05f, rust * .8f); f.box(m, 0, 3.75f, 1.42f, 2.6f, .05f, .05f, kIron); for (float r = -5.6f; r < 5.7f; r += 1.4f) f.box(m, r, 2.5f, 1.38f, .04f, 1.35f, .03f, rust * .7f); }
            out.solid(c + kUp * 2.0f, Vec3(6.1f, 2.0f, 1.4f), Surface::Metal);
        } else { for (int k = 0; k < 3; ++k) rod(m, c + Vec3(-5.4f, 1.75f + (k == 2 ? .95f : 0), k == 2 ? 0 : -.56f + 1.12f * (float)k), c + Vec3(5.4f, 1.75f + (k == 2 ? .95f : 0), k == 2 ? 0 : -.56f + 1.12f * (float)k), .55f, .55f, Vec3(.34f, .30f, .27f), 14); out.solid(c + kUp * 1.6f, Vec3(6.1f, 1.6f, 1.35f), Surface::Metal); }
    }
    out.parts.push_back(std::move(p));
}

void quays(NyDetail& out) {
    NyPatches p(70.0f, 200.0f);
    uint32_t rng = 0xD0C4u;
    // Bollards round the dock; ladders and fenders down its walls.
    const float z0 = kings::kDockZ0, z1 = kings::kDockZ1, in = kings::kDockX;
    for (float x = kEdge + 8; x < in - 4; x += 15) for (float z : { z0 - 1.3f, z1 + 1.3f }) {
        bollard(out, p.at(Vec3(x, 0, z)), Vec3(x, 0, z));
        const float s = z < -350 ? 1.0f : -1.0f;
        for (float k : { 3.0f, 9.0f }) beam(p.at(Vec3(x, 0, z)).of(NySkin::Planks), Vec3(x + k, -2.5f, z + s * 1.55f), Vec3(x + k, .15f, z + s * 1.55f), .16f, kTimber);
    }
    for (float z = z0 + 10; z < z1; z += 16) bollard(out, p.at(Vec3(in, 0, z)), Vec3(in + 1.3f, 0, z));
    // Masts with floodlights.
    for (const Vec3& at : { Vec3(1930, 0, -246), Vec3(2040, 0, -246), Vec3(2064, 0, -350), Vec3(1940, 0, -452), Vec3(2040, 0, -452), Vec3(1950, 0, -560), Vec3(1950, 0, -630) }) {
        NyPart& q = p.at(at);
        rod(q.of(NySkin::Ironwork), at, at + kUp * 11, .16f, .09f, kIron * 2, 8);
        box(q.of(NySkin::Ironwork), at + kUp * 11, Vec3(.9f, .08f, .3f), kIron * 2);
        for (float s : { -.6f, .6f }) box(q.glow, at + Vec3(s, 10.82f, 0), Vec3(.25f, .1f, .2f), Vec3(.80f, .74f, .60f));
        out.lamps.push_back({ at + kUp * 10.6f, Vec3(1, .88f, .7f), 620, 32, 70, 34 });
        out.solid(at + kUp * 5.5f, Vec3(.18f, 5.5f, .18f), Surface::Metal);
    }
    // South quay: sawn timber in stacks, a scrap heap, a row of tank drums.
    for (int i = 0; i < 9; ++i) {
        const Vec3 at(1922.0f + 12.0f * (float)(i % 5), 0, -466.0f - 13.0f * (float)(i / 5));
        const int layers = 3 + dice(rng, 5);
        NyPart& q = p.at(at);
        for (int k = 0; k < layers; ++k) for (int b = 0; b < 5; ++b)
            box(q.of(NySkin::Planks), at + Vec3(0, .32f + .36f * (float)k, -1.55f + .78f * (float)b), Vec3(3.6f + .25f * (float)((k + b) % 3), .14f, .36f), kPlank * pick(rng, 1.0f, 1.5f));
        for (float s : { -2.4f, 0.0f, 2.4f }) box(q.of(NySkin::Planks), at + Vec3(s, .09f, 0), Vec3(.1f, .09f, 2.0f), kTimber);
        out.solid(at + kUp * (.18f * (float)layers + .1f), Vec3(3.8f, .18f * (float)layers + .1f, 1.95f), Surface::Wood);
    }
    for (int i = 0; i < 5; ++i) {
        const Vec3 at(2020.0f + 9.5f * (float)(i % 3) + 4.0f * (float)(i / 3), 0, -482.0f + 10.0f * (float)(i / 3));
        const float h = pick(rng, 2.2f, 4.0f);
        mound(p.at(at).of(NySkin::Metal), at, Vec3(5.6f, h, 4.6f), 500u + (uint32_t)i, kRust, 12);
        out.solid(at + kUp * (.4f * h), Vec3(3.8f, .4f * h, 3.0f), Surface::Metal);
        for (int k = 0; k < 14; ++k) { const Vec3 c = at + Vec3(pick(rng, -4, 4), pick(rng, .4f, .6f) * h, pick(rng, -3, 3)); beam(p.at(at).of(NySkin::Metal), c, c + Vec3(pick(rng, -2, 2), pick(rng, .4f, 2.0f), pick(rng, -2, 2)), pick(rng, .04f, .12f), kRust * pick(rng, .7f, 1.5f)); }
    }
    for (int i = 0; i < 24; ++i) {
        const Vec3 at(2098.0f + 1.4f * (float)(i % 12), 0, -503.0f + 1.4f * (float)(i / 12));
        rod(p.at(at).of(NySkin::Enamel), at, at + kUp * 1.0f, .32f, .32f, kPaint[(i * 5) % 8] * .7f, 10);
    }
    out.solid(Vec3(2105.7f, .5f, -502.3f), Vec3(8.2f, .5f, 1.1f), Surface::Metal);
    // The chandler's shed at the head of the dock, its doors to the water.
    const Vec3 shed(2126, 0, -468);
    NyPart& q = p.at(shed);
    box(q.of(NySkin::Metal), shed + kUp * 3, Vec3(14, 3, 10), Vec3(.28f, .34f, .33f));
    gable(q, shed + kUp * 6, Vec3(1, 0, 0), 14, 10, 3.2f, .4f, Vec3(.26f, .15f, .11f), NySkin::Metal, Vec3(.28f, .34f, .33f));
    out.solid(shed + kUp * 4, Vec3(14, 4, 10), Surface::Metal);
    const Side f(shed, Vec3(-1, 0, 0));
    f.sheet(q.of(NySkin::Metal), -3, 3, 0, 4.6f, 14.05f, Vec3(.10f, .12f, .12f));
    text(q.of(NySkin::Enamel), f.p(0, 5.0f, 14.06f), f.out, .8f, "CORDAGE", kWhite, .02f);
    // A tall wire fence between the works and the streets, with gates left open.
    auto fence = [&](const Vec3& a, const Vec3& b) {
        const float len = length(b - a);
        const Vec3 d = normalize(b - a);
        for (float s = 0; s < len; s += 5.0f) {
            const Vec3 u = a + d * s, v = a + d * std::min(s + 5.0f, len);
            SimpleMeshData& m = p.at(u).of(NySkin::Metal);
            beam(m, u, u + kUp * 2.5f, .04f, kIron * 2);
            for (float y : { .15f, 2.4f }) beam(m, u + kUp * y, v + kUp * y, .025f, kIron * 2);
            for (float k = .25f; k < 5 && s + k < len; k += .25f) beam(m, u + d * k + kUp * .15f, u + d * k + kUp * 2.4f, .008f, kIron * 2.4f);
        }
        const Vec3 h = (b - a) * .5f;
        out.solid(a + h + kUp * 1.25f, Vec3(std::fabs(h.x) + .05f, 1.25f, std::fabs(h.z) + .05f), Surface::Metal);
    };
    const float xs = kings::kQuayX1 - 3.6f;
    fence(Vec3(xs, 0, -505), Vec3(xs, 0, -372)); fence(Vec3(xs, 0, -364), Vec3(xs, 0, -240)); fence(Vec3(xs, 0, -232), Vec3(xs, 0, -204));
    fence(Vec3(2060, 0, -204), Vec3(xs, 0, -204)); fence(Vec3(1906, 0, -204), Vec3(1974, 0, -204));
    p.into(out);
}

void boatyard(NyDetail& out) {
    NyPatches p(80.0f, 220.0f);
    uint32_t rng = 0xB0A7u;
    // Hulls out of the water on cradles, a third of one only in frame.
    for (int i = 0; i < 4; ++i) {
        const Vec3 c(1922.0f + 22.0f * (float)(i % 2), 0, -548.0f - 48.0f * (float)(i / 2));
        NyPart& q = p.at(c);
        const float L = 9.5f + 2.0f * (float)(i % 3), B = 2.1f, H = 2.6f, base = 1.3f;
        auto v = [&](float t, float u) {                               // t along -1..1, u keel to rail
            const float fat = std::pow(std::max(0.0f, 1 - std::pow(std::fabs(t), t > 0 ? 2.2f : 4.0f)), .8f);
            return c + Vec3(B * fat * std::pow(u, .55f), base + H * u + (t > 0 ? .7f * t * t * u : .2f * t * t), L * t);
        };
        auto mirror = [&](Vec3 a) { a.x = 2 * c.x - a.x; return a; };
        const Vec3 hull = kPaint[(i * 3 + 1) % 8] * .8f;
        for (int k = 0; k < 14; ++k) {
            const float t0 = -1 + 2.0f * (float)k / 14, t1 = -1 + 2.0f * (float)(k + 1) / 14;
            for (int j = 0; j < 5; ++j) {
                const float u0 = (float)j / 5, u1 = (float)(j + 1) / 5;
                const Vec3 a = v(t0, u0), b = v(t1, u0), d = v(t1, u1), e = v(t0, u1);
                if (i == 3) {                                          // only ribs and stringers yet
                    beam(q.of(NySkin::Planks), a, e, .06f, kPlank * 1.4f); beam(q.of(NySkin::Planks), mirror(a), mirror(e), .06f, kPlank * 1.4f);
                    if (j % 2 == 0) { beam(q.of(NySkin::Planks), e, d, .035f, kPlank * 1.5f); beam(q.of(NySkin::Planks), mirror(e), mirror(d), .035f, kPlank * 1.5f); }
                    continue;
                }
                const Vec3 n(1, u1 < .5f ? -1.0f : -.2f, 0), col = u1 < .45f ? kRust * 1.4f : hull;
                if (length(a - e) + length(b - d) < .02f) continue;
                facing(q.of(NySkin::Wood), n, a, b, d, e, col); facing(q.of(NySkin::Wood), Vec3(-n.x, n.y, 0), mirror(a), mirror(b), mirror(d), mirror(e), col);
            }
            if (i != 3) facing(q.of(NySkin::Planks), kUp, v(t0, 1) - kUp * .2f, v(t1, 1) - kUp * .2f, mirror(v(t1, 1)) - kUp * .2f, mirror(v(t0, 1)) - kUp * .2f, kPlank);
        }
        beam(q.of(NySkin::Planks), c + Vec3(0, base - .1f, -L), c + Vec3(0, base - .1f, L * .96f), .13f, kTimber);
        for (float t = -.7f; t < .8f; t += .35f) for (float s : { -1.0f, 1.0f }) {
            beam(q.of(NySkin::Planks), c + Vec3(s * 2.4f, 0, L * t), c + Vec3(s * 1.4f, base + 1.0f, L * t), .09f, kTimber);
            if (s > 0) box(q.of(NySkin::Planks), c + Vec3(0, .5f * base - .1f, L * t), Vec3(.35f, .5f * base - .1f, .2f), kTimber);
        }
        if (i < 2) { box(q.of(NySkin::Wood), c + Vec3(0, base + H + .8f, -1.5f), Vec3(1.1f, 1.0f, 2.0f), kWhite, &kPitch); for (float s : { -1.0f, 1.0f }) { const Side f(c + Vec3(0, 0, -1.5f), Vec3(s, 0, 0)); f.sheet(q.of(NySkin::Metal), -1.6f, 1.6f, base + H + 1.0f, base + H + 1.5f, 1.12f, kPane); } rod(q.of(NySkin::Wood), c + Vec3(0, base + H, 2), c + Vec3(0, base + H + 6, 2), .1f, .05f, kPlank, 7); }
        out.solid(c + kUp * 2.3f, Vec3(1.9f, 2.3f, L * .8f), Surface::Wood);
    }
    // A tin roofed shop with a saw bench out of doors, sheds for paint.
    const Vec3 c(1956, 0, -640);
    NyPart& q = p.at(c);
    for (float x : { -10.0f, 0.0f, 10.0f }) for (float z : { -6.0f, 6.0f }) { beam(q.of(NySkin::Planks), c + Vec3(x, 0, z), c + Vec3(x, 4.4f, z), .14f, kTimber); out.solid(c + Vec3(x, 2.2f, z), Vec3(.16f, 2.2f, .16f), Surface::Wood); }
    gable(q, c + kUp * 4.4f, Vec3(1, 0, 0), 11, 7, 2.2f, .5f, kRust * 1.1f, NySkin::Planks, kPlank);
    for (int i = 0; i < 6; ++i) {
        const Vec3 o = c + Vec3(-8.0f + 3.3f * (float)i, 0, pick(rng, -2.5f, 2.5f));
        box(q.of(NySkin::Planks), o + kUp * .82f, Vec3(1.2f, .05f, .5f), kPlank * 1.2f);
        for (float s : { -1.0f, 1.0f }) for (float t : { -.4f, .4f }) beam(q.of(NySkin::Planks), o + Vec3(s, 0, t), o + Vec3(s, .8f, t), .05f, kPlank);
        out.solid(o + kUp * .45f, Vec3(1.2f, .45f, .5f), Surface::Wood);
        if (i & 1) lathe(q.of(NySkin::Enamel), o + kUp * .87f, { { .12f, 0 }, { .12f, .26f }, { 0, .27f } }, kPaint[i], 8);
        else block(q.of(NySkin::Planks), o + kUp * .95f, Vec3(1.4f, 0, .1f), kUp * .04f, Vec3(-.01f, 0, .14f), kPlank * 1.6f);
    }
    out.lamps.push_back({ c + kUp * 4.2f, kWarm, 170, 13, 66, 28 });
    p.into(out);
}

struct Luffing : Ride {
    size_t first = 0;
    void models(std::vector<NyModel>& all) override {
        first = all.size();
        NyModel top;                                                   // the house, the jib forward along +z
        SimpleMeshData& m = top.part.of(NySkin::Metal);
        const Vec3 col = kPaint[2] * .9f;
        box(m, Vec3(0, 1.7f, -1.4f), Vec3(1.7f, 1.6f, 2.8f), col, &kPitch);
        box(m, Vec3(1.3f, 1.4f, 2.2f), Vec3(.8f, 1.1f, .8f), kPaint[5]);
        for (float s : { -1.0f, 1.0f }) { const Side f(Vec3(1.3f, 0, 2.2f), Vec3(s, 0, 0)); f.sheet(m, -.65f, .65f, 1.3f, 2.3f, .82f, kPane); }
        const Side w(Vec3(1.3f, 0, 2.2f), Vec3(0, 0, 1)); w.sheet(m, -.65f, .65f, .9f, 2.3f, .82f, kPane);
        const Vec3 tip(0, 15.5f, 17.5f), foot(0, 1.2f, 2.0f), mast(0, 9.0f, -1.6f);
        for (float s : { -.9f, .9f }) {
            beam(m, foot + Vec3(s, 0, 0), tip + Vec3(s * .25f, 0, 0), .15f, col);
            beam(m, foot + Vec3(s, 0, 0) + Vec3(0, 1.4f, -.9f), tip + Vec3(s * .25f, .3f, 0), .10f, col);
            beam(m, Vec3(s, 3.2f, -3.6f), mast + Vec3(s * .3f, 0, 0), .13f, col); beam(m, Vec3(s, 3.2f, .8f), mast + Vec3(s * .3f, 0, 0), .13f, col);
            beam(m, mast + Vec3(s * .3f, 0, 0), tip + Vec3(s * .25f, .2f, 0), .03f, kIron);
        }
        for (int i = 0; i < 12; ++i) {
            const float a = (float)i / 12, b = (float)(i + 1) / 12, s = i & 1 ? 1.0f : -1.0f;
            beam(m, lerp(foot, tip, a) + Vec3(s * .9f * (1 - .72f * a), 0, 0), lerp(foot, tip, b) - Vec3(s * .9f * (1 - .72f * b), 0, 0), .06f, col);
        }
        box(m, Vec3(0, 3.7f, -4.4f), Vec3(1.4f, .9f, .7f), kIron * 2);
        rod(m, tip - Vec3(.3f, 0, 0), tip + Vec3(.3f, 0, 0), .5f, .5f, kIron * 2, 12);
        ball(top.part.glow, tip + kUp * .8f, Vec3(.2f, .2f, .2f), Vec3(.85f, .06f, .03f), 4, 6);
        top.at.resize(2);
        all.push_back(std::move(top));
        NyModel rope;                                                  // the falls: one metre, stretched
        beam(rope.part.of(NySkin::Ironwork), Vec3(-.12f, -1, 0), Vec3(-.12f, 0, 0), .025f, kIron * 1.5f);
        beam(rope.part.of(NySkin::Ironwork), Vec3(.12f, -1, 0), Vec3(.12f, 0, 0), .025f, kIron * 1.5f);
        rope.at.resize(2);
        all.push_back(std::move(rope));
        NyModel grab;                                                  // a clamshell
        SimpleMeshData& g = grab.part.of(NySkin::Metal);
        box(g, Vec3(0, -.3f, 0), Vec3(.35f, .3f, .3f), kIron * 2);
        for (float s : { -1.0f, 1.0f }) {
            facing(g, Vec3(s, .4f, 0), Vec3(0, -.6f, -.7f), Vec3(0, -.6f, .7f), Vec3(s * .95f, -1.5f, .7f), Vec3(s * .95f, -1.5f, -.7f), kRust * 1.5f);
            facing(g, Vec3(s, -.8f, 0), Vec3(s * .95f, -1.5f, -.7f), Vec3(s * .95f, -1.5f, .7f), Vec3(0, -2.2f, .7f), Vec3(0, -2.2f, -.7f), kRust * 1.3f);
            for (float z : { -.7f, .7f }) tri(g, Vec3(0, 0, z), Vec3(0, -.6f, z), Vec3(s * .95f, -1.5f, z), Vec3(0, -2.2f, z), kRust * 1.2f);
        }
        grab.at.resize(2);
        all.push_back(std::move(grab));
    }
    void pose(std::vector<NyModel>& all, double seconds, float) override {
        // From the barge to the wagons and back, eighty seconds a turn: down, up, round.
        for (int i = 0; i < 2; ++i) {
            const double cycle = 80.0, at = seconds + 37.0 * i;
            const float t = (float)(at - std::floor(at / cycle) * cycle);
            auto ramp = [&](float a, float b) { return smoothstep01(clampf((t - a) / (b - a), 0.0f, 1.0f)); };
            const float turn = ramp(16, 34) - ramp(56, 74);            // 0 over the water, 1 over the quay
            const float yaw = PI - turn * (i ? -1.9f : 1.9f);
            const float low = 24.0f, up = 6.0f;
            float drop = low - (low - up) * ramp(6, 16) + (15.0f - up) * ramp(34, 44) - (15.0f - up) * ramp(46, 56) + (low - up) * ramp(74, 80);
            const Vec3 c(kDockCraneX[i], kCraneY, kDockCraneZ), tip = c + heading(yaw) * 17.5f + kUp * 15.0f;
            all[first].at[(size_t)i] = nykit::pose(c, yaw);
            Mat4 r = nykit::pose(tip, yaw);
            for (int k = 0; k < 3; ++k) r.m[1][k] *= drop;
            all[first + 1].at[(size_t)i] = r;
            all[first + 2].at[(size_t)i] = nykit::pose(tip - kUp * drop, yaw);
        }
    }
};
}

void dock(const NewYork&, NyDetail& out) {
    uint32_t rng = 0xBA26u;
    NyPart p;
    barge(out, p, Vec3(1950, 0, kings::kDockZ1 - 7.0f), 17, 5.0f, kRust * 1.3f, 0, rng);
    barge(out, p, Vec3(2012, 0, kings::kDockZ1 - 7.0f), 17, 5.0f, kPaint[7] * .6f, 0, rng);
    barge(out, p, Vec3(kings::kDockX - 6.5f, 0, -352), 4.6f, 16, kPaint[1] * .7f, 1, rng);
    barge(out, p, Vec3(1962, 0, kings::kDockZ0 + 6.6f), 15, 4.6f, kIron * 3, 1, rng);
    {   // A tug asleep at the south quay.
        const Vec3 c(2010, 0, kings::kDockZ0 + 5.5f);
        SimpleMeshData& m = p.of(NySkin::Metal);
        const Vec3 hull = kPaint[0] * .75f;
        std::vector<Vec3> o{ c + Vec3(-10, 0, -2.2f), c + Vec3(-8.5f, 0, -3.1f), c + Vec3(5, 0, -3.1f), c + Vec3(9, 0, -1.8f), c + Vec3(10.5f, 0, 0), c + Vec3(9, 0, 1.8f), c + Vec3(5, 0, 3.1f), c + Vec3(-8.5f, 0, 3.1f), c + Vec3(-10, 0, 2.2f) };
        prism(m, o, -1.6f, .9f, hull, &kPlank);
        for (Vec3& v : o) v = c + (v - c) * 1.03f;
        prism(m, o, .55f, .85f, kIron, nullptr);
        box(p.of(NySkin::SignBoard), c + Vec3(-.5f, 2.1f, 0), Vec3(4.6f, 1.2f, 1.9f), kPaint[5], &kPitch);
        box(p.of(NySkin::SignBoard), c + Vec3(2.2f, 4.3f, 0), Vec3(1.5f, 1.1f, 1.5f), kPaint[5], &kPitch);
        for (int i = 0; i < 4; ++i) { const Side f(c + Vec3(2.2f, 0, 0), heading(HALF_PI * (float)i)); f.sheet(m, -1.2f, 1.2f, 4.2f, 5.0f, 1.52f, kPane); }
        lathe(m, c + Vec3(-2.2f, 3.3f, 0), { { .95f, 0 }, { .9f, 2.2f }, { .92f, 2.2f }, { .9f, 3.0f }, { 0, 2.9f } }, kPaint[0], 12);
        for (float x = -7; x < 8; x += 2.5f) for (float s : { -1.0f, 1.0f }) rod(m, c + Vec3(x, .25f, s * 3.15f), c + Vec3(x, .25f, s * 3.4f), .42f, .42f, kIron, 10);
        out.solid(c + kUp * -.3f, Vec3(9.2f, 1.2f, 3.0f), Surface::Metal);
        out.solid(c + Vec3(-.5f, 2.6f, 0), Vec3(4.6f, 1.7f, 1.9f), Surface::Wood);
    }
    out.parts.push_back(std::move(p));
    gasholder(out, Vec3(2112, 0, -300), 25.0f);
    gasholder(out, Vec3(2112, 0, -352), 13.0f);
    silos(out);
    craneBases(out);
    quays(out);
    boatyard(out);
}
std::unique_ptr<Ride> dockCrane() { return std::make_unique<Luffing>(); }
}
} // namespace pm
