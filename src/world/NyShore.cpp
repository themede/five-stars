// NyShore.cpp - Halcyon Shore put together: the ground it stands on, the gate, what is
// seen behind it, and the one mover for all that turns. See NyShore.h.
#include "NyShoreMove.h"
#include "NyFinishUse.h"

namespace pm {
namespace nyshore {
namespace {
// Ground that has its own floor.
std::vector<NyRect> floors() {
    std::vector<NyRect> r;
    for (const Plot* p : { &kSideshow, &kFunhouse, &kAquarium, &kArcade, &kPalace, &kGhost, &kDodgems, &kClams })
        r.push_back({ p->x0 + .1f, p->z0 + .1f, p->x1 - .1f, p->z1 - .1f });
    return r;
}
void bed(Hand& h, float x0, float z0, float x1, float z1, uint32_t& rng) {
    // Planted: a low kerb, soil, grasses that stand the salt and something in flower.
    const Vec3 c = hue::stone * .9f;
    for (float k : { 0.0f, 1.0f }) {
        h.box(S::Stone, .5f * (x0 + x1), .16f, lerpf(z0, z1, k), .5f * (x1 - x0) + .1f, .16f, .1f, c);
        h.box(S::Stone, lerpf(x0, x1, k), .16f, .5f * (z0 + z1), .1f, .16f, .5f * (z1 - z0) - .1f, c);
    }
    h.solid(.5f * (x0 + x1), .16f, .5f * (z0 + z1), .5f * (x1 - x0) + .1f, .16f, .5f * (z1 - z0) + .1f, Surface::Stone);
    h.floor(S::Soil, x0 + .1f, z0 + .1f, x1 - .1f, z1 - .1f, .24f, Vec3(.095f, .068f, .045f));
    const int n = (int)((x1 - x0) * (z1 - z0) * 1.1f);
    for (int i = 0; i < n; ++i) {
        const float x = pick(rng, x0 + .35f, x1 - .35f), z = pick(rng, z0 + .35f, z1 - .35f), r = pick(rng, .2f, .42f);
        h.orb(S::Grass, x, .24f + r * .7f, z, r, r * pick(rng, .8f, 1.3f), r, hue::leaf * pick(rng, .8f, 1.3f), 3, 6);
        if (i % 2)
            for (int k = 0; k < 4; ++k) {
                const float a = pick(rng, 0, TWO_PI), q = r * .8f;
                h.orb(S::Plaster, x + q * std::sin(a), .28f + r * pick(rng, 1.1f, 1.7f), z + q * std::cos(a), .06f, .05f, .06f,
                    paintOf(i / 2 + k % 2), 2, 5);
            }
    }
}
void parkLamp(Hand& h, float x, float z, int k) {
    // Three globes on a twisted post, each post its own colour.
    const Vec3 c = paintOf(k * 3 + 2) * .8f;
    h.turned(S::Metal, x, 0, z,
        { { .24f, 0 }, { .24f, .1f }, { .13f, .3f }, { .15f, .8f }, { .07f, 1.0f }, { .06f, 4.2f }, { .13f, 4.35f }, { .05f, 4.5f }, { .04f, 5.1f },
            { 0, 5.15f } },
        c, 9);
    for (int i = 0; i < 24; ++i) {
        const float a = .8f * (float)i, b = a + .8f;
        h.bar(S::Metal, Vec3(x + .075f * std::sin(a), 1.0f + .13f * (float)i, z + .075f * std::cos(a)),
            Vec3(x + .075f * std::sin(b), 1.13f + .13f * (float)i, z + .075f * std::cos(b)), .014f, hue::cream);
    }
    for (int i = 0; i < 3; ++i) {
        const float a = TWO_PI * (float)i / 3 + .4f, u = std::sin(a) * .62f, v = std::cos(a) * .62f;
        h.bar(S::Metal, Vec3(x, 4.35f, z), Vec3(x + u, 4.05f, z + v), .025f, c);
        h.globe(x + u, 4.3f, z + v, .21f, i ? hue::warm : hue::warm * .95f, 0, 0);
    }
    h.lamp(x + .28f, 3.98f, z, hue::warm, 300, 19);
    h.solid(x, 2.2f, z, .13f, 2.2f, .13f, Surface::Metal);
}
}

void ground(Sheets& s) {
    uint32_t rng = 0x5E1Fu;
    // The park's paving: big squares in two tones, a coloured band down the main walk and along the midway.
    const std::vector<NyRect> skip = floors();
    auto lay = [&](const NyRect& all, S skin, auto&& tone, float y, float tile) {
        for (float x = all.x0; x < all.x1 - .01f; x += tile)
            for (float z = all.z0; z < all.z1 - .01f; z += tile)
                for (const NyRect& r : nyWithout({ x, z, std::min(x + tile, all.x1), std::min(z + tile, all.z1) }, skip))
                    facing(s.wide.at(Vec3(.5f * (r.x0 + r.x1), 0, .5f * (r.z0 + r.z1))).of(skin), kUp, Vec3(r.x0, y, r.z0), Vec3(r.x1, y, r.z0),
                        Vec3(r.x1, y, r.z1), Vec3(r.x0, y, r.z1), tone(x, z));
    };
    const Vec3 a(.46f, .42f, .37f), b(.40f, .37f, .34f);
    lay(
        { kX0, kWalkZ1, kX1, kRowZ0 }, S::Pavement,
        [&](float x, float z) { return (((int)std::floor(x / 6) + (int)std::floor(z / 6)) & 1 ? a : b) * pick(rng, .93f, 1.05f); }, .012f, 6);
    lay(
        { kX0, kRowZ0, kX1, kRowZ1 }, S::Pavement,
        [&](float x, float z) {
            return (z < kRowZ0 + 5.9f || z > kRowZ1 - 6 ? hue::stone
                       : (int)std::floor(x / 5) & 1     ? hue::brick * 1.15f
                                                        : hue::brick) *
                   pick(rng, .92f, 1.06f);
        },
        .012f, 5);
    lay({ kX0, kRowZ1, kX1, -588 }, S::Pavement, [&](float, float) { return Vec3(.34f, .33f, .31f) * pick(rng, .94f, 1.04f); }, .010f, 11);
    Hand w(s, s.wide, Frame(Vec3(kGateX, 0, -730), 0));
    // A wave let into the ground, from the gate to the sea.
    for (int i = 0; i < 60; ++i) {
        const float z0 = -672.5f - 2.1f * (float)i, z1 = z0 - 2.1f;
        auto x = [](float z) { return kGateX + 2.6f * std::sin(z * .16f); };
        Hand q(s, s.mid, Frame(Vec3(0, 0, 0), 0));
        SimpleMeshData& m = s.mid.at(Vec3(kGateX, 0, z0)).of(S::Pavement);
        for (int k = 0; k < 3; ++k) {
            const float o = .55f * (float)k - .8f;
            facing(m, kUp, Vec3(x(z0) + o, .022f, z0), Vec3(x(z0) + o + .5f, .022f, z0), Vec3(x(z1) + o + .5f, .022f, z1), Vec3(x(z1) + o, .022f, z1),
                k == 1 ? hue::cream : hue::teal * 1.2f);
        }
    }
    // Beds, trees, seats and lamps where nobody has to walk.
    struct Bed {
        float x0, z0, x1, z1;
    };
    for (const Bed& q : { Bed{ 2937, -741, 2940, -719 }, Bed{ 2951.6f, -760, 2954.6f, -748 }, Bed{ 2784, -738, 2802, -734 },
             Bed{ 2808, -738, 2826, -734 }, Bed{ 2872, -738, 2892, -734.5f }, Bed{ 2902, -738, 2922, -734.5f }, Bed{ 3032, -765, 3046, -762 },
             Bed{ 3080, -711, 3092, -708 }, Bed{ 3101, -707, 3126, -703.5f } }) {
        const Vec3 m(.5f * (q.x0 + q.x1), 0, .5f * (q.z0 + q.z1));
        Hand h(s, s.fine, Frame(m, 0));
        bed(h, q.x0 - m.x, q.z0 - m.z, q.x1 - m.x, q.z1 - m.z, rng);
        s.out.trees.push_back({ m, pick(rng, 5.5f, 7.5f), 1.9f, dice(rng, 900) });
    }
    int k = 0;
    for (const Vec3& p : { Vec3(2937.5f, 0, -690), Vec3(2954.5f, 0, -700), Vec3(2937.5f, 0, -715), Vec3(2954.5f, 0, -741), Vec3(2937.5f, 0, -745),
             Vec3(2954.5f, 0, -764), Vec3(2937.5f, 0, -796), Vec3(2954.6f, 0, -796), Vec3(2850.4f, 0, -741), Vec3(2809, 0, -726), Vec3(2778, 0, -730),
             Vec3(2846, 0, -728), Vec3(2880, 0, -728), Vec3(2912, 0, -728), Vec3(2988, 0, -761), Vec3(3012, 0, -757), Vec3(3031, 0, -757),
             Vec3(3031, 0, -720), Vec3(3068, 0, -757), Vec3(3067, 0, -720), Vec3(3036, 0, -716), Vec3(2982, 0, -720), Vec3(3096, 0, -718),
             Vec3(3096, 0, -742), Vec3(3094, 0, -767), Vec3(3094, 0, -790), Vec3(3090, 0, -684), Vec3(3110, 0, -684) }) {
        Hand h(s, s.mid, Frame(p, .3f * (float)k));
        parkLamp(h, 0, 0, k++);
    }
    // Surf Row's own: iron double lanterns, benches back to back, a tree between every two.
    for (float x = 2778; x < kX1 - 6; x += 30) {
        Hand h(s, s.mid, Frame(Vec3(x, 0, .5f * (kRowZ0 + kRowZ1)), 0));
        for (float z : { -5.4f, 5.4f }) {
            if (std::fabs(x - kGateX) < 11 && z < 0) continue;
            lampPost(s.out, h.part(), h.f.p(0, 0, z), 4.6f, hue::green * .35f, hue::warm, 240);
            NyPart& p = s.fine.at(h.f.p(4, 0, z));
            bench(s.out, p, h.f.p(5, 0, z), z < 0 ? 0.0f : PI, hue::plank, hue::iron);
            Hand t(s, s.fine, Frame(h.f.p(15, 0, z), 0));
            if (std::fabs(x + 15 - kGateX) > 11 && std::fabs(x + 15 - 3034) > 14) t.tree(0, 0, pick(rng, 6, 8.5f));
            if (x < kX1 - 20) t.bin(-6.2f, 0, hue::green * .5f);
        }
    }
    for (const Vec3& p : { Vec3(2793, 0, -731.5f), Vec3(2817, 0, -731.5f), Vec3(2882, 0, -732), Vec3(2912, 0, -732), Vec3(2938.5f, 0, -716.6f),
             Vec3(3010, 0, -761), Vec3(3056, 0, -761), Vec3(3082, 0, -757), Vec3(3084, 0, -716) }) {
        NyPart& q = s.fine.at(p);
        for (float dx : { -2.6f, 2.6f })
            bench(s.out, q, p + Vec3(dx, 0, 0), p.z > -735 && p.z < -725 ? 0.0f : 0.0f, paintOf((int)p.x) * .9f, hue::iron);
        Hand h(s, s.fine, Frame(p, 0));
        h.bin(0, 0, paintOf((int)p.x + 3));
    }
}

// The way in from Surf Row: two towers of lattice with a turning wheel on each, and
// between them a sleeping moon over a wave, a face as wide as a house.
void gateway(Sheets& s) {
    Hand h(s, s.wide, Frame(Vec3(kGateX, 0, kRowZ0 - .8f), 0));
    for (float k : { -1.0f, 1.0f }) {
        const float x = k * (kGateHalf + 1.7f);
        h.wall(S::Plaster, x, 1.1f, 0, 1.7f, 1.1f, 1.7f, hue::navy * 2.2f, Surface::Stone);
        for (float a : { -1.4f, 1.4f })
            for (float b : { -1.4f, 1.4f }) h.bar(S::Metal, Vec3(x + a, 2.2f, b), Vec3(x + a * .62f, 15.4f, b * .62f), .11f, hue::cream);
        for (int i = 0; i < 6; ++i) {
            const float y0 = 2.2f + 2.2f * (float)i, y1 = y0 + 2.2f, r0 = lerpf(1.4f, .87f, (float)i / 6), r1 = lerpf(1.4f, .87f, (float)(i + 1) / 6);
            for (int q = 0; q < 4; ++q) {
                const Vec3 u[4] = { Vec3(1, 0, 1), Vec3(1, 0, -1), Vec3(-1, 0, -1), Vec3(-1, 0, 1) };
                const Vec3 p = u[q], n = u[(q + 1) % 4], c(x, 0, 0);
                h.bar(S::Metal, c + p * r1 + kUp * y1, c + n * r1 + kUp * y1, .06f, hue::teal);
                h.bar(S::Metal, c + p * r0 + kUp * y0, c + n * r1 + kUp * y1, .045f, hue::pink);
                h.bar(S::Metal, c + n * r0 + kUp * y0, c + p * r1 + kUp * y1, .045f, hue::pink);
                h.string(c + p * r0 + kUp * y0, c + p * r1 + kUp * y1, .37f, q & 1 ? 0 : 2, i * 6);
            }
        }
        h.turned(S::Plaster, x, 15.4f, 0,
            { { 1.3f, 0 }, { 1.45f, .3f }, { 1.2f, .9f }, { 1.25f, 1.3f }, { .8f, 2.1f }, { .2f, 2.9f }, { .08f, 4.4f }, { 0, 4.5f } }, hue::yellow,
            14);
        h.board("OPEN TILL LATE", x, 1.5f, 1.72f, 1.5f, .34f, hue::red, bulbOf(0), 4);
    }
    // The wave the moon lies on: an arch of scales, and the name on it, both ways.
    for (float d : { 1.0f, -1.0f }) {
        Hand g = h.in(0, 0, 0, d > 0 ? 0 : PI);
        const int n = 26;
        auto rim = [&](int i, float r) {
            const float a = PI * (float)i / (float)n;
            return Vec3(-std::cos(a) * (kGateHalf + .1f) * r, 5.4f + std::sin(a) * 2.6f * r, 0);
        };
        for (int i = 0; i < n; ++i) {
            const Vec3 a = rim(i, 1), b = rim(i + 1, 1);
            facing(g.of(S::Plaster), g.f.f, g.f.p(a.x, a.y, .5f), g.f.p(b.x, b.y, .5f), g.f.p(b.x, b.y + 2.7f, .5f), g.f.p(a.x, a.y + 2.7f, .5f),
                i & 1 ? hue::teal : hue::teal * .82f);
            if (d > 0) {
                facing(
                    g.of(S::Plaster), -kUp, g.f.p(a.x, a.y, .5f), g.f.p(b.x, b.y, .5f), g.f.p(b.x, b.y, -.5f), g.f.p(a.x, a.y, -.5f), hue::navy * 2);
                facing(g.of(S::Plaster), kUp, g.f.p(a.x, a.y + 2.7f, .5f), g.f.p(b.x, b.y + 2.7f, .5f), g.f.p(b.x, b.y + 2.7f, -.5f),
                    g.f.p(a.x, a.y + 2.7f, -.5f), hue::cream);
            }
            for (int q = 0; q < 2; ++q) {
                const Vec3 m = (a + b) * .5f;
                g.orb(S::Plaster, m.x, m.y + 2.7f, .5f, .5f, .42f, .16f, hue::cream, 4, 8);
            }
            g.bulb(a.x, a.y - .02f, .56f, i, 0);
            g.bulb(.5f * (a.x + b.x), .5f * (a.y + b.y), .56f, i * 2 + 1, 4);
        }
        // Letters follow the arch.
        const char* name = "HALCYON PARK";
        for (int i = 0; name[i]; ++i) {
            const float t = ((float)i + .5f) / 12.0f, a = PI * lerpf(.10f, .90f, t);
            const char one[2] = { name[i], 0 };
            g.neon(one, std::cos(a) * kGateHalf, 6.0f + std::sin(a) * 2.6f, .56f, 1.45f, i < 7 ? bulbOf(0) : bulbOf(1), .05f);
        }
        // The moon: a crescent round a shut eye and a smile.
        const Vec3 c(0, 12.2f, 0);
        const int k = 30;
        auto p = [&](int i, bool inner) {
            const float a = lerpf(-2.35f, 2.35f, (float)i / (float)k);    // open to the right
            const Vec3 o(-std::cos(a) * 3.4f, std::sin(a) * 3.4f, 0), q(-std::cos(a) * 2.55f + 1.35f, std::sin(a) * 2.75f, 0);
            return c + (inner ? lerp(q, o, std::pow(std::fabs(a) / 2.35f, 3.0f)) : o);
        };
        for (int i = 0; i < k; ++i) {
            const Vec3 a = p(i, false), b = p(i + 1, false), e = p(i + 1, true), f0 = p(i, true);
            if (i == 0)
                nymesh::tri(g.of(S::Metal), g.f.f, g.f.p(a.x, a.y, .34f), g.f.p(b.x, b.y, .34f), g.f.p(e.x, e.y, .34f),
                    hue::cream * 1.03f);    // the horns end in points
            else if (i == k - 1)
                nymesh::tri(g.of(S::Metal), g.f.f, g.f.p(a.x, a.y, .34f), g.f.p(b.x, b.y, .34f), g.f.p(f0.x, f0.y, .34f), hue::cream * 1.03f);
            else {    // each half by itself: near the horns the four corners are no quad
                nymesh::tri(g.of(S::Metal), g.f.f, g.f.p(a.x, a.y, .34f), g.f.p(b.x, b.y, .34f), g.f.p(e.x, e.y, .34f), hue::cream * 1.03f);
                nymesh::tri(g.of(S::Metal), g.f.f, g.f.p(a.x, a.y, .34f), g.f.p(e.x, e.y, .34f), g.f.p(f0.x, f0.y, .34f), hue::cream * 1.03f);
            }
            if (d > 0)
                facing(g.of(S::Metal), g.f.d(.5f * (a.x + b.x) - c.x, .5f * (a.y + b.y) - c.y, 0), g.f.p(a.x, a.y, .34f), g.f.p(b.x, b.y, .34f),
                    g.f.p(b.x, b.y, -.34f), g.f.p(a.x, a.y, -.34f), hue::gold);
            g.bulb(a.x, a.y, .40f, i, 0);
        }
        for (int i = 0; i < 6; ++i) {
            const float a = PI * (float)i / 6, b = PI * (float)(i + 1) / 6;
            g.bar(S::Metal, Vec3(-1.75f - .5f * std::cos(a), 12.9f - .28f * std::sin(a), .37f),
                Vec3(-1.75f - .5f * std::cos(b), 12.9f - .28f * std::sin(b), .37f), .05f, hue::navy);
        }
        for (int i = 0; i < 5; ++i) {
            const float a = .2f + .28f * (float)i, b = a + .28f;
            g.bar(S::Metal, Vec3(-1.2f - .8f * std::cos(a), 11.6f - .5f * std::sin(a), .37f),
                Vec3(-1.2f - .8f * std::cos(b), 11.6f - .5f * std::sin(b), .37f), .06f, hue::red);
        }
        for (int i = 0; i < 5; ++i) {
            const float a = 1.1f * (float)i, r = 1.2f + .45f * (float)(i % 3);
            g.orb(S::Metal, 1.9f + r * std::cos(a), 12.4f + r * std::sin(a), 0, .16f, .16f, .16f, hue::yellow, 3, 6);
            g.bulb(1.9f + r * std::cos(a), 12.4f + r * std::sin(a), .2f, i * 3, 4);
        }
    }
    for (float z : { 2.6f, -2.6f }) h.lamp(0, 5.0f, z, hue::warm, 420, 20);
    // Ticket booths each side of the way.
    for (float k : { -1.0f, 1.0f }) {
        Hand b(s, s.fine, Frame(h.f.p(k * 5.6f, 0, -6.5f), 0));
        b.wall(S::SignBoard, 0, .55f, 0, .95f, .55f, .8f, hue::red);
        for (float x : { -.9f, .9f })
            for (float z : { -.75f, .75f }) b.bar(S::Wood, Vec3(x, 1.1f, z), Vec3(x, 2.5f, z), .05f, hue::cream);
        b.box(S::Brushed, 0, 1.13f, .82f, .7f, .03f, .16f, hue::steel);
        b.hip(S::Metal, 0, 2.5f, 0, .95f, .8f, .7f, .3f, hue::teal);
        b.board("TICKETS", 0, 2.72f, 1.12f, .8f, .2f, hue::navy, bulbOf(0), 1);
        b.globe(0, 2.3f, 0, .09f, hue::warm, 60, 6);
        b.solid(0, 1.5f, 0, .9f, .4f, .75f);
        b.place(NyUse::Look, 0, 0, 1.5f, 1.2f, PI, "Tickets are paid at each ride");
    }
}

// What closes the view: bungalows behind Surf Row, brick slabs past the east end,
// dunes with a sand fence, and the beach going on.
void backdrop(Sheets& s) {
    uint32_t rng = 0xBACCu;
    NyPatches far_(220.0f, 0.0f);
    for (int row = 0; row < 2; ++row)
        for (float x = 2768; x < kX1 - 4; x += 9.4f) {
            const float z = row ? -606.0f : -624.0f;
            if (x > kTerminus.x0 - 8 && x < kTerminus.x1 + 8) continue;
            const Vec3 c = paintOf(dice(rng, 10)) * .5f + hue::white * .5f, at(x + 4, 0, z);
            Hand h(s, far_, Frame(at, PI));
            const float high = pick(rng, 2.9f, 3.4f), deep = pick(rng, 4.4f, 5.4f);
            h.box(S::Wood, 0, .5f * high, 0, 3.6f, .5f * high, deep, c);
            h.gable(S::Metal, 0, high, 0, 3.7f, deep, 1.7f, .3f, hue::pitch * pick(rng, .9f, 2.2f), S::Wood, c * .9f);
            for (float q : { -1.0f, 1.0f }) h.sheet(S::Metal, q * 1.9f - .5f, 1.0f, q * 1.9f + .5f, 2.2f, deep + .02f, hue::pane);
            h.sheet(S::Wood, -.45f, .1f, .45f, 2.1f, deep + .02f, paintOf(dice(rng, 10)));
            s.out.solid(at + kUp * (.5f * high), Vec3(3.6f, .5f * high, deep), Surface::Wood);
        }
    // The slabs: built all at once, forty years after everything else here.
    const Vec3 slab[6] = { Vec3(3352, 0, -742), Vec3(3420, 0, -690), Vec3(3360, 0, -650), Vec3(3490, 0, -752), Vec3(3476, 0, -640),
        Vec3(3548, 0, -700) };
    for (int i = 0; i < 6; ++i) {
        const float high = 38 + 6.0f * (float)((i * 5) % 4), hx = i & 1 ? 8.0f : 24.0f, hz = i & 1 ? 24.0f : 8.0f;
        NyPart& p = far_.at(slab[i]);
        SimpleMeshData& m = p.of(S::Brick);
        for (int k = 0; k < 4; ++k) {
            const Vec3 o = heading(HALF_PI * (float)k), r = cross(kUp, o), a = r * std::fabs(dot(r, Vec3(hx, 0, hz))),
                       f = slab[i] + o * std::fabs(dot(o, Vec3(hx, 0, hz)));
            const size_t first = m.verts.size();
            quad(m, f - a, f + a, f + a + kUp * high, f - a + kUp * high, hue::brick * (.95f + .04f * (float)(i % 3)));
            nyFinish(m, first, NyFinish::Skyline);
            const float cols = std::round(2 * length(a) / 2.9f), rows = std::round(high / 2.8f);
            for (int q = 0; q < 4; ++q) {
                m.verts[first + (size_t)q].uv[0] = q == 1 || q == 2 ? cols : 0;
                m.verts[first + (size_t)q].uv[1] = q < 2 ? rows : 0;
            }
        }
        box(p.of(S::Stone), slab[i] + kUp * (high + .3f), Vec3(hx + .2f, .3f, hz + .2f), hue::stone, &hue::pitch);
        box(p.of(S::Brick), slab[i] + kUp * (high + 2.4f), Vec3(4, 1.8f, 3), hue::brick * .9f);
        s.out.solid(slab[i] + kUp * 3, Vec3(hx, 3, hz), Surface::Stone);
    }
    // Dunes past the last fence, with grass on them; and the sand beyond where the other sheet ends.
    for (int i = 0; i < 46; ++i) {
        const Vec3 c(pick(rng, 3156, 3585), -.35f, pick(rng, -868, -706));
        const float r = pick(rng, 9, 19), high = pick(rng, 1.6f, 4.2f);
        lathe(far_.at(c).of(S::Sand), c,
            { { r, 0 }, { r * .86f, high * .16f }, { r * .62f, high * .55f }, { r * .34f, high * .88f }, { r * .12f, high }, { 0, high * 1.01f } },
            hue::sand * pick(rng, .92f, 1.04f), 14);
        for (int k = 0; k < 26; ++k) {
            const float a = pick(rng, 0, TWO_PI), q = pick(rng, .1f, .7f) * r, y = high * (1 - sq(q / r) * 1.35f) - .4f;
            const Vec3 g = c + heading(a) * q + kUp * y, l = heading(a * 3) * .35f;
            for (float t : { 1.0f, -1.0f })
                tri(far_.at(c).of(S::Grass), cross(kUp, l) * t, g - l, g + l, g + l * .7f + kUp * pick(rng, .5f, .95f), hue::leaf * 1.2f);
        }
        if (c.x < 3260) s.out.solid(c + kUp * (.3f * high), Vec3(r * .55f, .35f * high, r * .55f), Surface::Dirt);
    }
    // Toned at the corners, by where they are: neighbours agree and no sheet shows.
    auto shaded = [&](SimpleMeshData& m, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d) {
        facing(m, kUp, a, b, c, d, hue::sand);
        for (size_t v = m.verts.size() - 4; v < m.verts.size(); ++v) {
            const Vec3& q = m.verts[v].pos;
            const float s = std::sin(std::round(q.x) * 12.9898f + std::round(q.z) * 78.233f) * 43758.547f;
            m.verts[v].col = hue::sand * (sandWet(q.z) * (.955f + .07f * (s - std::floor(s))));
        }
    };
    for (float x = kX1; x < 3590; x += 57.5f)
        for (float zz : { -800.0f, -745.0f })
            shaded(far_.at(Vec3(x, 0, zz)).of(S::Sand), Vec3(x, .01f, zz), Vec3(x + 57.5f, .01f, zz), Vec3(x + 57.5f, .01f, zz + 55), Vec3(x, .01f, zz + 55));
    std::vector<float> z{ -800 };
    for (float a = -812; a > -893; a -= 27) z.push_back(a);
    for (float a = -893; a > -925; a -= 8) z.push_back(a);
    for (float a = -925; a > -1540; a *= 1.08f) z.push_back(a);
    for (size_t k = 0; k + 1 < z.size(); ++k)
        for (float x = 3300; x < 3599; x += 50) {
            shaded(far_.at(Vec3(x, 0, z[k])).of(z[k] < -889 ? S::WetSand : S::Sand), Vec3(x, sandAt(z[k]) + .02f, z[k]), Vec3(x + 50, sandAt(z[k]) + .02f, z[k]),
                Vec3(x + 50, sandAt(z[k + 1]) + .02f, z[k + 1]), Vec3(x, sandAt(z[k + 1]) + .02f, z[k + 1]));
        }
    far_.into(s.out);
    // The park's own fence on the east, and along the back of the shops.
    for (float a = -800; a < kRowZ0 - 1; a += 21) {
        Hand h(s, s.mid, Frame(Vec3(kX1 - .3f, 0, a), 0));
        h.fence(0, 0, 0, std::min(21.0f, kRowZ0 - a), 2.2f, hue::teal, 2);
    }
    // A storm fence of laths on the sand, half buried.
    Hand l(s, s.fine, Frame(Vec3(kX1 + 3, 0, -826), 0));
    for (int i = 0; i < 110; ++i) {
        const float zz = -.55f * (float)i, tip = .9f + .25f * std::sin(i * .7f);
        l.bar(S::Wood, Vec3(.5f * std::sin(i * .21f), -.1f, zz), Vec3(.5f * std::sin(i * .21f) + .06f * std::sin(i * 1.7f), tip, zz + .04f), .022f,
            hue::plank * pick(rng, .7f, 1.0f));
    }
}
}    // namespace nyshore

// ================================= the entry ==================================
using namespace nyshore;
namespace {
std::vector<Bulb>& lit() {
    static std::vector<Bulb> b;
    return b;
}
struct Shore_ : NyShoreMover {
    ShoreScene scene;
    Moves moves{ models, {} };
    void show(const ShoreScene& s) override { scene = s; }
    void update(double seconds, float hour, const Vec3& eye) override {
        for (NyModel& m : models) m.at.clear();
        const float dx = std::max(std::max(kX0 - eye.x, eye.x - kX1), 0.0f), dz = std::max(std::max(-930.0f - eye.z, eye.z + 590.0f), 0.0f);
        if (dx * dx + dz * dz > 900.0f * 900.0f) return;
        const Now now{ seconds, hour, eye, scene, models };
        for (const Moves::Piece& p : moves.pieces)
            if (lengthXZ(p.at - eye) < p.range) p.pose(now);
    }
};
void buildAll(NyDetail& out) {
    bulbs().clear();
    for (auto make : { ground, gateway, backdrop, boardwalk, beachThings, bandShell, playground, cups, dodgems, ghostHotel, flume, littleRailway,
             funhouse, midway, arcade, palace, clamBar, kiosks, sideshow, aquarium, surfRow, terminus }) {
        Sheets s(out);
        make(s);
    }
    lit() = bulbs();
}
}

void buildNyShore(const NewYork&, const RoadNet&, NyDetail& out) {
    buildAll(out);
    out.labels.push_back({ "Halcyon Park", Vec3(3010, 0, -735), 1 });
    out.labels.push_back({ "The Aquarium", kAquarium.mid(), 2 });
    out.labels.push_back({ "Surf Row Terminus", kTerminus.mid(), 2 });
}
std::unique_ptr<NyShoreMover> makeNyShore() {
    if (lit().empty()) {
        NyDetail d;
        buildAll(d);
    }
    auto m = std::make_unique<Shore_>();
    bulbs() = lit();
    for (auto add : { cupMoves, dodgemMoves, ghostMoves, flumeMoves, littleMoves, funMoves, stallMoves, foodMoves, showMoves, playgroundMoves,
             aquariumMoves, streetMoves, beachMoves, lightMoves })
        add(m->moves);
    return m;
}
const char* nyShorePlace(const Vec3& p) {
    if (p.x < kX0 || p.x > kX1 + 12 || p.z > -590 || p.z < -940) return nullptr;
    if (p.z < kWalkZ0) return "Halcyon Beach";
    if (p.z < kWalkZ1) return "The Boardwalk, Halcyon Shore";
    if (p.z > kRowZ0) return kTerminus.has(p.x, p.z) ? "Surf Row Terminus" : "Surf Row";
    if (kAquarium.has(p.x, p.z)) return "The Aquarium";
    return "Halcyon Park";
}
}    // namespace pm
