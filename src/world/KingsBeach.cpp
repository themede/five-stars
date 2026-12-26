// The south end: sand down to the water and under it, a boardwalk along the top of
// the beach, stone groynes, and a pier off the end of the parkway.
#include "KingsKit.h"

namespace pm {
namespace kingspart {
namespace {
constexpr float kDeck = kings::kWalkY;

// The bed as Water::bedHeight has it, a hand under it where it would fight the sea's own.
float sandAt(float z) {
    const float d = kings::kBeachZ - z;
    return d <= 0 ? 0.0f : -11.0f * (1.0f - std::exp(-d / kings::kBeachLen));
}

// How bright the sand is: dry, then dark where the waves reach it, darker under water.
float sandWet(float z) {
    return z > -890 ? 1.0f : z > -902 ? 1.0f - .38f * (-890 - z) / 12.0f : z > -960 ? .62f : std::max(.45f, .62f - .17f * (-960 - z) / 60.0f);
}

void sand(NyDetail& out) {
    NyPatches p(200.0f, 0.0f);
    uint32_t rng = 0x5A4Du;
    const float x0 = kings::kBankX, x1 = 3300.0f;
    // Rows closer together at the water's edge, where the slope and the wet line are.
    std::vector<float> z{ kings::kWalkZ1 + .5f };
    for (float a = -812; a > -893; a -= 9.0f) z.push_back(a);
    for (float a = -893; a > -925; a -= 4.0f) z.push_back(a);
    for (float a = -925; a > -1540; a *= 1.026f) z.push_back(a);
    const int n = 96;
    std::vector<float> tone((size_t)(n + 1) * z.size());
    for (float& t : tone) t = pick(rng, .955f, 1.025f);
    auto xAt = [&](int i) { const float t = (float)i / (float)n; return x0 + (x1 - x0) * t; };
    for (size_t k = 0; k + 1 < z.size(); ++k)
        for (int i = 0; i < n; ++i) {
            const float a = xAt(i), b = xAt(i + 1);
            const float lift = .02f;
            SimpleMeshData& m = p.at(Vec3(a, 0, z[k])).of(z[k] < -889 ? NySkin::WetSand : NySkin::Sand);
            facing(m, kUp, Vec3(a, sandAt(z[k]) + lift, z[k]), Vec3(b, sandAt(z[k]) + lift, z[k]), Vec3(b, sandAt(z[k + 1]) + lift, z[k + 1]),
                   Vec3(a, sandAt(z[k + 1]) + lift, z[k + 1]), kSand);
            // The tone belongs to the corners, or the beach falls into rectangles.
            for (size_t v = m.verts.size() - 4; v < m.verts.size(); ++v) {
                const Vec3& q = m.verts[v].pos;
                const size_t row = k + (std::fabs(q.z - z[k + 1]) < std::fabs(q.z - z[k])), col = (size_t)i + (std::fabs(q.x - b) < std::fabs(q.x - a));
                m.verts[v].col = kSand * (sandWet(q.z) * tone[row * (size_t)(n + 1) + col]);
            }
        }
    p.into(out);
}

void boardwalk(const NewYork& city, NyDetail& out) {
    NyPatches deck(120.0f, 0.0f), fine(80.0f, 180.0f);
    uint32_t rng = 0xB0A2Du;
    const float x0 = kings::kWalkX0, x1 = kings::kWalkX1, z0 = kings::kWalkZ0, z1 = kings::kWalkZ1;
    for (float x = x0; x < x1; x += 46.0f) {
        const float to = std::min(x + 46.0f, x1);
        out.solid(Vec3(.5f * (x + to), .5f * kDeck, .5f * (z0 + z1)), Vec3(.5f * (to - x), .5f * kDeck, .5f * (z1 - z0)), Surface::Wood);
    }
    // Boards: herringbone in two bands with a straight run for bicycles between.
    for (float x = x0; x < x1 - .1f; x += .62f) {
        SimpleMeshData& w = deck.at(Vec3(x, 0, z0)).of(NySkin::Planks);
        auto plank = [&](float za, float zb, float slant) {
            const float a = std::min(x, x1), b = std::min(x + .60f, x1);
            auto cx = [&](float v) { return clampf(v, x0, x1); };
            boards(w, kUp, Vec3(cx(a + slant), kDeck + .012f, za), Vec3(cx(b + slant), kDeck + .012f, za), Vec3(cx(b), kDeck + .012f, zb), Vec3(cx(a), kDeck + .012f, zb), kPlank * pick(rng, .84f, 1.12f));
        };
        plank(z0 + .1f, z0 + 9.0f, 5.0f);
        plank(z0 + 9.05f, z0 + 14.0f, 0.0f);
        plank(z0 + 14.05f, z1 - .1f, -5.0f);
    }
    for (float x = x0; x < x1; x += 6.0f) {                            // fascia, and the piles behind it
        SimpleMeshData& w = deck.at(Vec3(x, 0, z0)).of(NySkin::Wood);
        const float hw = .5f * std::min(6.0f, x1 - x);
        for (float s : { -1.0f, 1.0f }) {
            const float z = s < 0 ? z0 : z1;
            facing(w, Vec3(0, 0, s), Vec3(x, kDeck - .32f, z), Vec3(x + 2 * hw, kDeck - .32f, z), Vec3(x + 2 * hw, kDeck + .012f, z), Vec3(x, kDeck + .012f, z), kTimber * 1.3f);
            facing(w, Vec3(0, 0, s), Vec3(x, 0, z - s * .5f), Vec3(x + 2 * hw, 0, z - s * .5f), Vec3(x + 2 * hw, kDeck - .3f, z - s * .5f), Vec3(x, kDeck - .3f, z - s * .5f), kTimber * .3f);
            box(w, Vec3(x + .2f, .45f, z - s * .2f), Vec3(.14f, .45f, .14f), kTimber);
        }
    }
    facing(deck.at(Vec3(x0, 0, z0)).of(NySkin::Planks), Vec3(-1, 0, 0), Vec3(x0, 0, z0), Vec3(x0, 0, z1), Vec3(x0, kDeck, z1), Vec3(x0, kDeck, z0), kTimber);
    facing(deck.at(Vec3(x1, 0, z0)).of(NySkin::Planks), Vec3(1, 0, 0), Vec3(x1, 0, z0), Vec3(x1, 0, z1), Vec3(x1, kDeck, z1), Vec3(x1, kDeck, z0), kTimber);

    // Ways up from the town and down to the sand; railings between them.
    const std::vector<float> town{ 1960, 2183, 2270, kings::kPierX, 2462, 2560, 2690 }, shore{ 1990, 2110, 2230, 2330, 2414, 2520, 2620, 2725 };
    auto flight = [&](float x, float z, float dir, float wide) {
        NyPart& q = fine.at(Vec3(x, 0, z));
        stairs(out, deck.at(Vec3(x, 0, z)).of(NySkin::Planks), Vec3(x, 0, z - dir * 2.1f), Vec3(0, 0, dir), wide, kDeck, 2.1f, 7, kPlank, 0.0f, Surface::Wood);
        for (float s : { -1.0f, 1.0f }) beam(q.of(NySkin::Enamel), Vec3(x + s * .5f * wide, .95f, z - dir * 2.1f), Vec3(x + s * .5f * wide, kDeck + .95f, z), .03f, kPaint[7]);
        for (float s : { -1.0f, 1.0f }) for (float t : { 0.0f, 1.0f }) beam(q.of(NySkin::Enamel), Vec3(x + s * .5f * wide, kDeck * t, z - dir * 2.1f * (1 - t)), Vec3(x + s * .5f * wide, kDeck * t + .95f, z - dir * 2.1f * (1 - t)), .03f, kPaint[7]);
    };
    for (float x : town) flight(x, z1, -1, x == kings::kPierX ? 14.0f : 5.0f);
    for (float x : shore) flight(x, z0, 1, 3.6f);
    auto rails = [&](const std::vector<float>& gaps, float z, float narrow) {
        float a = x0;
        auto run = [&](float to) {
            for (float x = a; x < to - .2f; x += 9.0f) {
                const float e = std::min(x + 9.0f, to);
                rail(out, fine.at(Vec3(x, 0, z)).of(NySkin::Enamel), Vec3(x, kDeck, z), Vec3(e, kDeck, z), kPaint[7], 2.25f, 3);
            }
        };
        for (float g : gaps) { const float h = std::fabs(g - kings::kPierX) < 1 ? (z < -810 ? kings::kPierHalf : 7.0f) : narrow; run(g - h); a = g + h; }
        run(x1);
    };
    std::vector<float> sea = shore;
    sea.insert(std::lower_bound(sea.begin(), sea.end(), kings::kPierX), kings::kPierX);
    rails(town, z1 - .1f, 2.5f);
    rails(sea, z0 + .1f, 1.8f);
    // Benches looking at the sea, lamps with two globes, drinking fountains, shelters.
    int n = 0;
    for (float x = x0 + 9; x < x1 - 5; x += 13.0f, ++n) {
        if (std::fabs(x - kings::kPierX) < 11) continue;
        const Vec3 b(x, kDeck, z0 + 2.4f), l(x + 6.5f, kDeck, z0 + 14.0f + 6.0f);
        NyPart& q = fine.at(b);
        bench(out, q, b, PI, kPlank * 1.3f, kPaint[7] * .6f);
        if (n % 2 == 0) {
            lathe(q.of(NySkin::Enamel), l, { { .2f, 0 }, { .2f, .15f }, { .1f, .4f }, { .06f, 4.6f }, { .12f, 4.8f }, { 0, 5.0f } }, kPaint[7] * .6f, 8);
            for (float s : { -.7f, .7f }) { beam(q.of(NySkin::Enamel), l + kUp * 4.4f, l + Vec3(s, 4.7f, 0), .035f, kPaint[7] * .6f); ball(q.glow, l + Vec3(s, 5.0f, 0), Vec3(.24f, .24f, .24f), kWarm * .85f, 5, 8); }
            out.solid(l + kUp * 2.4f, Vec3(.12f, 2.4f, .12f), Surface::Metal);
            out.lamps.push_back({ l + kUp * 4.9f, kWarm, 300, 20, 70, 28 });
        }
        if (n % 9 == 4) {                                              // a shelter: back to back seats under a curved roof
            const Vec3 c(x + 3, kDeck, z0 + 6.4f);
            for (float a : { -3.0f, 3.0f }) for (float o : { -1.3f, 1.3f }) { beam(q.of(NySkin::SignBoard), c + Vec3(a, 0, o), c + Vec3(a, 2.7f, o), .06f, kWhite); out.solid(c + Vec3(a, 1.35f, o), Vec3(.07f, 1.35f, .07f), Surface::Wood); }
            for (int k = 0; k < 6; ++k) { const float a0 = PI * (float)k / 6, a1 = PI * (float)(k + 1) / 6; cloth(q.of(NySkin::Enamel), c + Vec3(-3.5f, 2.65f + .75f * std::sin(a0), -1.9f * std::cos(a0)), c + Vec3(3.5f, 2.65f + .75f * std::sin(a0), -1.9f * std::cos(a0)), c + Vec3(3.5f, 2.65f + .75f * std::sin(a1), -1.9f * std::cos(a1)), c + Vec3(-3.5f, 2.65f + .75f * std::sin(a1), -1.9f * std::cos(a1)), kPaint[3] * .8f); }
            for (float o : { -.5f, .5f }) bench(out, q, c + Vec3(0, 0, o), o < 0 ? PI : 0.0f, kPlank * 1.3f, kIron);
        }
        if (n % 7 == 1) { const Vec3 k(x + 4, kDeck, z1 - 3.0f); lathe(q.of(NySkin::Enamel), k, { { .28f, 0 }, { .32f, .9f }, { .24f, 1.0f }, { 0, 1.0f } }, kPaint[3] * .7f, 9); out.solid(k + kUp * .5f, Vec3(.28f, .5f, .28f), Surface::Metal); }
        if (n % 6 == 3) { const Vec3 k(x + 3, kDeck, z0 + 1.0f); beam(q.of(NySkin::Ironwork), k, k + kUp * 1.25f, .06f, kIron * 2); block(q.of(NySkin::Ironwork), k + kUp * 1.45f, Vec3(.10f, 0, 0), kUp * .10f, Vec3(0, 0, .26f), Vec3(.45f, .45f, .45f)); rod(q.of(NySkin::Ironwork), k + Vec3(0, 1.45f, .26f), k + Vec3(0, 1.45f, .34f), .07f, .09f, kIron * 2, 8); }      // a coin telescope
    }
    (void)city;
    deck.into(out);
    fine.into(out);
}

void onTheSand(NyDetail& out) {
    NyPatches p(70.0f, 210.0f);
    uint32_t rng = 0x5EA5u;
    // Umbrellas and towels, thickest by the park; folding chairs; a ball left behind.
    for (int i = 0; i < 260; ++i) {
        const float t = rnd(rng), x = i < 170 ? 1950.0f + 520.0f * t : 2400.0f + 480.0f * t, z = pick(rng, -889, -836);
        if (std::fabs(x - kings::kPierX) < 12) continue;
        const Vec3 at(x, .02f, z);
        NyPart& q = p.at(at);
        const Vec3 a = kPaint[dice(rng, 8)], b = dice(rng, 2) ? kPaint[5] : a * .7f;
        const float yaw = pick(rng, -.5f, .5f);
        const Vec3 f = heading(yaw), r = cross(kUp, f);
        for (int k = 0; k < 3; ++k) facing(q.of(NySkin::Plaster), kUp, at + r * (.8f + .24f * (float)k) - f * .9f + kUp * .025f, at + r * (1.04f + .24f * (float)k) - f * .9f + kUp * .025f, at + r * (1.04f + .24f * (float)k) + f * .9f + kUp * .025f, at + r * (.8f + .24f * (float)k) + f * .9f + kUp * .025f, k & 1 ? kPaint[5] : a);
        if (i % 3 == 2) continue;
        const Vec3 lean = normalize(Vec3(pick(rng, -.16f, .16f), 1, pick(rng, -.16f, .16f))), top = at + lean * 2.15f;
        beam(q.of(NySkin::Enamel), at, top, .018f, kWhite);
        const Vec3 u = normalize(cross(lean, Vec3(0, 0, 1))), v = cross(lean, u);
        for (int k = 0; k < 8; ++k) {
            const float a0 = TWO_PI * (float)k / 8, a1 = TWO_PI * (float)(k + 1) / 8;
            const Vec3 e0 = top - lean * .48f + (u * std::cos(a0) + v * std::sin(a0)) * 1.15f, e1 = top - lean * .48f + (u * std::cos(a1) + v * std::sin(a1)) * 1.15f;
            tri(q.of(NySkin::Plaster), lean + (e0 + e1 - top * 2) * .3f, top, e0, e1, k & 1 ? a : b);
            tri(q.of(NySkin::Plaster), -lean - (e0 + e1 - top * 2) * .3f, top, e0, e1, (k & 1 ? a : b) * .6f);
        }
        if (i % 4 == 0) for (float s : { -.7f, .1f }) {                // a deck chair: a sling on two frames
            const Vec3 c = at - r * 1.0f + r * s;
            cloth(q.of(NySkin::Plaster), c - f * .5f + kUp * .32f - r * .25f, c - f * .5f + kUp * .32f + r * .25f, c + f * .35f + kUp * .95f + r * .25f, c + f * .35f + kUp * .95f - r * .25f, b);
            for (float k : { -.27f, .27f }) { beam(q.of(NySkin::Planks), c + r * k - f * .6f + kUp * .32f, c + r * k + f * .42f + kUp * 1.0f, .018f, kPlank); beam(q.of(NySkin::Planks), c + r * k - f * .5f, c + r * k + f * .1f + kUp * .8f, .018f, kPlank); beam(q.of(NySkin::Planks), c + r * k + f * .5f, c + r * k - f * .5f + kUp * .33f, .018f, kPlank); }
        }
    }
    // Lifeguards' chairs, each with its boat drawn up beside.
    for (float x = 2000; x < 2800; x += 124) {
        if (std::fabs(x - kings::kPierX) < 14) continue;
        const Vec3 c(x, 0, -885);
        NyPart& q = p.at(c);
        SimpleMeshData& w = q.of(NySkin::Wood);
        for (float a : { -1.0f, 1.0f }) for (float b : { -1.0f, 1.0f }) beam(w, c + Vec3(a * 1.0f, 0, b * 1.0f), c + Vec3(a * .55f, 2.5f, b * .5f), .06f, kWhite);
        for (int k = 1; k < 6; ++k) beam(w, c + Vec3(-.9f + .06f * (float)k, .42f * (float)k, 1.0f - .08f * (float)k), c + Vec3(.9f - .06f * (float)k, .42f * (float)k, 1.0f - .08f * (float)k), .03f, kWhite);
        box(w, c + kUp * 2.5f, Vec3(.7f, .05f, .6f), kWhite); box(w, c + Vec3(0, 3.0f, .5f), Vec3(.7f, .5f, .05f), kPaint[0]);
        text(q.of(NySkin::Enamel), c + Vec3(0, 2.85f, .56f), Vec3(0, 0, 1), .26f, "GUARD", kWhite);
        beam(q.of(NySkin::Enamel), c + Vec3(.7f, 2.5f, .5f), c + Vec3(.7f, 5.4f, .5f), .025f, kWhite);
        cloth(q.of(NySkin::Plaster), c + Vec3(.7f, 5.35f, .5f), c + Vec3(.7f, 4.7f, .5f), c + Vec3(1.75f, 4.75f, .7f), c + Vec3(1.75f, 5.3f, .7f), kPaint[(int)(x / 124) % 2 ? 2 : 3]);
        out.solid(c + kUp * 1.3f, Vec3(.8f, 1.3f, .8f), Surface::Wood);
        const Vec3 b = c + Vec3(4.5f, .1f, 0);
        for (int k = 0; k < 10; ++k) for (float s : { -1.0f, 1.0f }) {
            auto v = [&](int i, float u) { const float t = -1 + .2f * (float)i, fat = std::pow(std::max(0.0f, 1 - t * t), .6f); return b + Vec3(s * .75f * fat * u, .12f + (.42f + .22f * t * t) * u, 2.4f * t); };
            for (int j = 0; j < 2; ++j) if (length(v(k, .5f * (float)j) - v(k, .5f * (float)(j + 1))) + length(v(k + 1, .5f * (float)(j + 1)) - v(k + 1, .5f * (float)j)) > .1f)
                cloth(w, v(k, .5f * (float)j), v(k + 1, .5f * (float)j), v(k + 1, .5f * (float)(j + 1)), v(k, .5f * (float)(j + 1)), j ? kPaint[0] : kWhite);
        }
        for (float t : { -.8f, .3f }) box(w, b + Vec3(0, .45f, t), Vec3(.62f, .03f, .14f), kPlank);
        out.solid(b + kUp * .3f, Vec3(.6f, .3f, 2.0f), Surface::Wood);
    }
    // Nets for volleyball.
    for (float x : { 2070.0f, 2570.0f, 2660.0f }) {
        const Vec3 c(x, 0, -858);
        NyPart& q = p.at(c);
        for (float s : { -1.0f, 1.0f }) { beam(q.of(NySkin::Planks), c + Vec3(0, 0, s * 4.8f), c + Vec3(0, 2.5f, s * 4.8f), .06f, kPlank); out.solid(c + Vec3(0, 1.25f, s * 4.8f), Vec3(.08f, 1.25f, .08f), Surface::Wood); }
        for (float y : { 1.45f, 2.4f }) beam(q.of(NySkin::Moulded), c + Vec3(0, y, -4.8f), c + Vec3(0, y, 4.8f), .025f, kWhite);
        for (float z = -4.6f; z < 4.7f; z += .3f) beam(q.of(NySkin::Plaster), c + Vec3(0, 1.45f, z), c + Vec3(0, 2.4f, z), .006f, kIron * 3);
        for (float y = 1.6f; y < 2.4f; y += .2f) beam(q.of(NySkin::Plaster), c + Vec3(0, y, -4.8f), c + Vec3(0, y, 4.8f), .006f, kIron * 3);
        for (float s : { -1.0f, 1.0f }) { mat(q.of(NySkin::Plaster), x - 8, c.z + s * 4.0f - .04f, x + 8, c.z + s * 4.0f + .04f, .045f, kPaint[1]); mat(q.of(NySkin::Plaster), x + s * 8 - .04f, c.z - 4, x + s * 8 + .04f, c.z + 4, .045f, kPaint[1]); }
    }
    // Groynes: tumbled granite from the top of the beach out into the sea.
    NyPatches rock(160.0f, 0.0f);
    for (float x : { kings::kBankX + 1.5f, 2140.0f, 2262.0f, 2508.0f, 2640.0f, 2776.0f }) {
        const bool quay = x < 1910;
        for (float z = quay ? -826.0f : -868.0f; z > (quay ? -1010.0f : -956.0f); z -= 3.1f) {
            const Vec3 c(x + pick(rng, -.7f, .7f), sandAt(z) - .3f, z);
            const float top = .9f + std::min(0.0f, (z + 900.0f) * .012f) - c.y;
            crag(rock.at(c).of(NySkin::Stucco), c, Vec3(pick(rng, 2.0f, 2.8f), top * pick(rng, .8f, 1.12f), pick(rng, 1.9f, 2.6f)), 1u + (uint32_t)dice(rng, 1 << 20), kGranite * pick(rng, .55f, .85f), 7);
            // Smaller ones wedged between them and rolled off to both sides: a row of equal stones is a fence.
            uint32_t own = (uint32_t)(int)std::lround(x * 5.0f) * 2654435761u ^ (uint32_t)(int)std::lround(-z * 10.0f) * 40503u | 1u;
            for (int i = 0; i < (z > -915.0f ? 3 : 1); ++i) {          // further out the water has them
                const float s = i == 0 ? -1.0f : i == 1 ? 1.0f : (dice(own, 2) ? .4f : -.4f), r = pick(own, .55f, 1.15f), up = i == 2 ? .55f * top : 0.0f;
                const Vec3 q(c.x + s * pick(own, 2.0f, 2.9f), sandAt(z) - .25f + up, z + pick(own, .7f, 2.4f));
                const float high = r * pick(own, .65f, .95f), tone = pick(own, .5f, .95f), long_ = pick(own, .8f, 1.25f);
                nymesh::rock(p.at(q).of(NySkin::Stucco), q, Vec3(r * long_, high, r), 1u + (uint32_t)dice(own, 1 << 20), kGranite * tone, 8);
            }
        }
        const float a = quay ? -826.0f : -868.0f, b = quay ? -1010.0f : -956.0f;
        for (float z = a; z > b; z -= 12) out.solid(Vec3(x, -2.2f + std::min(0.0f, (z + 900) * .012f), std::max(z - 6, b)), Vec3(1.7f, 2.8f, 6));
    }
    rock.into(out);
    p.into(out);
}
}

void beach(const NewYork& city, NyDetail& out) {
    sand(out);
    boardwalk(city, out);
    onTheSand(out);
}

void pier(NyDetail& out) {
    NyPatches deck(120.0f, 0.0f), fine(80.0f, 200.0f);
    uint32_t rng = 0x91E2u;
    const float X = kings::kPierX, H = kings::kPierHalf, z1 = kings::kWalkZ0, z0 = kings::kPierZ, wide = 13.0f, head = z0 + 30.0f;
    auto floor = [&](float x0, float x1, float a, float b) {
        out.solid(Vec3(.5f * (x0 + x1), kDeck - .2f, .5f * (a + b)), Vec3(.5f * (x1 - x0), .2f, .5f * (b - a)), Surface::Wood);
        for (float z = a; z < b - .05f; z += .5f)
            boards(deck.at(Vec3(X, 0, z)).of(NySkin::Planks), kUp, Vec3(x0, kDeck + .01f, z), Vec3(x0, kDeck + .01f, std::min(z + .47f, b)), Vec3(x1, kDeck + .01f, std::min(z + .47f, b)), Vec3(x1, kDeck + .01f, z), kPlank * pick(rng, .82f, 1.12f), 3);
        facing(deck.at(Vec3(X, 0, .5f * (a + b))).of(NySkin::Planks), -kUp, Vec3(x0, kDeck - .4f, a), Vec3(x1, kDeck - .4f, a), Vec3(x1, kDeck - .4f, b), Vec3(x0, kDeck - .4f, b), kTimber * .7f);
        for (float s : { -1.0f, 1.0f }) { const float x = s < 0 ? x0 : x1; for (float z = a; z < b; z += 30) facing(deck.at(Vec3(X, 0, z)).of(NySkin::Planks), Vec3(s, 0, 0), Vec3(x, kDeck - .45f, z), Vec3(x, kDeck - .45f, std::min(z + 30, b)), Vec3(x, kDeck + .01f, std::min(z + 30, b)), Vec3(x, kDeck + .01f, z), kTimber * 1.3f); }
        for (float z : { a, b }) facing(deck.at(Vec3(X, 0, z)).of(NySkin::Planks), Vec3(0, 0, z == a ? -1.0f : 1.0f), Vec3(x0, kDeck - .45f, z), Vec3(x1, kDeck - .45f, z), Vec3(x1, kDeck + .01f, z), Vec3(x0, kDeck + .01f, z), kTimber * 1.3f);
    };
    for (float z = head; z < z1; z += 41.0f) floor(X - H, X + H, z, std::min(z + 41.0f, z1));
    floor(X - wide, X + wide, z0, head);
    // Piles in rows, caps across them, braces along the outer lines.
    for (float z = z0 + 1; z < z1 - 2; z += 6.0f) {
        const float w = z < head ? wide - 1 : H - .6f;
        SimpleMeshData& t = deck.at(Vec3(X, 0, z)).of(NySkin::Wood);
        const int n = z < head ? 6 : 3;
        for (int i = 0; i < n; ++i) {
            const float x = X - w + 2 * w * (float)i / (float)(n - 1);
            rod(t, Vec3(x, sandAt(z) - .5f, z), Vec3(x, kDeck - .6f, z), .22f, .19f, kTimber, 7);
            if (i == 0 || i == n - 1) out.solid(Vec3(x, .5f * (sandAt(z) + kDeck) - .3f, z), Vec3(.2f, .5f * (kDeck - sandAt(z)) - .2f, .2f), Surface::Wood);
        }
        box(t, Vec3(X, kDeck - .55f, z), Vec3(w + .4f, .15f, .18f), kTimber * 1.2f);
        beam(t, Vec3(X - w, -.9f, z), Vec3(X + w, kDeck - .8f, z), .08f, kTimber); beam(t, Vec3(X + w, -.9f, z), Vec3(X - w, kDeck - .8f, z), .08f, kTimber);
    }
    auto railRun = [&](const Vec3& a, const Vec3& b) {
        const int n = std::max(1, (int)(length(b - a) / 9.0f));
        for (int i = 0; i < n; ++i) { const Vec3 u = lerp(a, b, (float)i / (float)n), v = lerp(a, b, (float)(i + 1) / (float)n); rail(out, fine.at(u).of(NySkin::SignBoard), u, v, kWhite * .8f, 2.2f, 3); }
    };
    for (float s : { -1.0f, 1.0f }) {
        railRun(Vec3(X + s * (H - .1f), kDeck, head), Vec3(X + s * (H - .1f), kDeck, z1));
        railRun(Vec3(X + s * (wide - .1f), kDeck, z0 + .1f), Vec3(X + s * (wide - .1f), kDeck, head - .1f));
        railRun(Vec3(X + s * H, kDeck, head - .1f), Vec3(X + s * (wide - .1f), kDeck, head - .1f));
    }
    railRun(Vec3(X - wide + .1f, kDeck, z0 + .1f), Vec3(X + wide - .1f, kDeck, z0 + .1f));
    int n = 0;
    for (float z = z1 - 14; z > head + 4; z -= 11.0f, ++n) {
        const float s = n % 2 ? 1.0f : -1.0f;
        const Vec3 b(X + s * (H - .75f), kDeck, z), l(X - s * (H - .45f), kDeck, z);
        NyPart& q = fine.at(b);
        bench(out, q, b, s * HALF_PI, kPlank * 1.2f, kIron);
        if (n % 2 == 0) lampPost(out, q, l, 4.1f, kPaint[7] * .5f);
        if (n % 3 == 1) {                                              // rods leant on the rail, a bucket
            for (int k = 0; k < 2; ++k) beam(q.of(NySkin::Planks), l + Vec3(s * .6f, 0, .8f * (float)k), l + Vec3(-s * 1.4f, 2.6f, .8f * (float)k + .3f), .010f, kPlank);
            lathe(q.of(NySkin::Enamel), l + Vec3(s * .5f, 0, 1.4f), { { .13f, 0 }, { .17f, .3f }, { .15f, .3f }, { .14f, .22f }, { 0, .22f } }, kPaint[1], 9);
        }
    }
    // The pavilion at its end: an octagon with a lantern, open on four sides.
    const Vec3 c(X, kDeck, z0 + 15);
    NyPart& q = deck.at(c);
    const float R = 7.2f;
    auto at = [&](int i, float r, float y) { return c + heading(TWO_PI * ((float)i + .5f) / 8) * r + kUp * y; };
    for (int i = 0; i < 8; ++i) {
        const Vec3 a = at(i, R, 0), b = at(i + 1, R, 0), o = normalize((a + b) * .5f - c);
        beam(q.of(NySkin::SignBoard), a, a + kUp * 3.6f, .13f, kWhite);
        out.solid(a + kUp * 1.8f, Vec3(.15f, 1.8f, .15f), Surface::Wood);
        block(q.of(NySkin::SignBoard), (a + b) * .5f + kUp * 3.75f, (b - a) * .5f, kUp * .22f, o * .08f, kPaint[7]);
        if (i % 2) {                                                   // every other side glazed against the wind
            block(q.of(NySkin::SignBoard), (a + b) * .5f + kUp * .5f, (b - a) * .46f, kUp * .5f, o * .05f, kPaint[7]);
            for (int k = 0; k <= 4; ++k) { const Vec3 e = lerp(a, b, .04f + .23f * (float)k); beam(fine.at(c).of(NySkin::SignBoard), e + kUp, e + kUp * 3.55f, .03f, kWhite); }
            for (int k = -1; k <= 1; ++k) { const Vec3 h = (b - a) * .5f; out.solid((a + b) * .5f + h * (.62f * (float)k) + kUp * .5f, Vec3(.08f + .3f * std::fabs(h.x), .5f, .08f + .3f * std::fabs(h.z)), Surface::Wood); }
        }
        facing(q.of(NySkin::Enamel), kUp + o * .4f, at(i, R + 1.0f, 3.7f), at(i + 1, R + 1.0f, 3.7f), at(i + 1, 2.4f, 6.1f), at(i, 2.4f, 6.1f), kPaint[0] * .75f);
        facing(q.of(NySkin::SignBoard), -kUp, at(i, R + 1.0f, 3.69f), at(i + 1, R + 1.0f, 3.69f), at(i + 1, 2.4f, 6.05f), at(i, 2.4f, 6.05f), kWhite * .7f);
        facing(q.glow, o, at(i, 2.2f, 6.1f), at(i + 1, 2.2f, 6.1f), at(i + 1, 2.2f, 7.4f), at(i, 2.2f, 7.4f), Vec3(.55f, .48f, .34f));
        facing(q.of(NySkin::Enamel), kUp + o * .8f, at(i, 2.7f, 7.4f), at(i + 1, 2.7f, 7.4f), c + kUp * 9.4f + o * .01f, c + kUp * 9.4f, kPaint[0] * .75f);
    }
    rod(q.of(NySkin::Ironwork), c + kUp * 9.3f, c + kUp * 12.5f, .06f, .03f, kIron * 2, 6);
    out.lamps.push_back({ c + kUp * 3.4f, kWarm, 280, 17, 70, 28 });
    for (float s : { -1.0f, 1.0f }) bench(out, fine.at(c), c + Vec3(0, 0, s * .5f), s > 0 ? 0.0f : PI, kPlank * 1.3f, kIron);
    out.places.push_back({ NyUse::Look, Vec3(X, kDeck, z0 + 1.4f), 1.5f, PI, 0, Vec3(), "The Lower Bay, from the end of the pier" });
    // A gate at the landward end.
    const Side g(Vec3(X, kDeck, z1 + .4f), Vec3(0, 0, 1));
    NyPart& e = deck.at(g.at);
    for (float s : { -1.0f, 1.0f }) { g.box(e.of(NySkin::Wood), s * (H + .2f), 2.4f, 0, .35f, 2.4f, .35f, kWhite); hip(e.of(NySkin::Metal), g.p(s * (H + .2f), 4.8f, 0), .35f, .35f, .7f, .15f, kPaint[0]); out.solid(g.p(s * (H + .2f), 2.4f, 0), Vec3(.35f, 2.4f, .35f), Surface::Wood); ball(e.glow, g.p(s * (H + .2f), 5.7f, 0), Vec3(.2f, .2f, .2f), kWarm * .85f, 5, 8); }
    for (int k = 0; k < 10; ++k) { auto o = [&](int i) { const float t = -1 + .2f * (float)i; return g.p(t * H, 4.1f + 1.0f * (1 - t * t), 0); }; beam(e.of(NySkin::SignBoard), o(k), o(k + 1), .10f, kWhite); beam(e.of(NySkin::SignBoard), o(k) - kUp * .75f, o(k + 1) - kUp * .75f, .07f, kWhite); }
    for (float s : { -1.0f, 1.0f }) text(e.of(NySkin::Enamel), Vec3(X, kDeck + 4.42f, g.at.z + s * .12f), Vec3(0, 0, s), .5f, "THE LONG PIER", kPaint[0], .02f);
    deck.into(out);
    fine.into(out);
}
}
} // namespace pm
