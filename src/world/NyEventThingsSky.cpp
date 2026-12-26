// What goes up, bursts and comes down: fireworks from a barge, confetti, rice; and the
// quiet things of the church, the lawn, the snow and the last evening of the fair.
#include "NyEventThings.h"
#include "NyHarbourKit.h"

namespace pm {
using namespace nykit;
namespace nyevent {
namespace {
const Vec3 kWhite(.70f, .70f, .68f), kBlack(.05f, .05f, .055f), kSteel(.28f, .29f, .31f), kWood(.40f, .28f, .16f), kLeaf(.12f, .34f, .12f), kSnow(.80f, .82f, .85f);

// A shell of sparks of radius one. Late: every spark is a crumb, and they have begun to
// hang down. The caller lets it grow, sink and go out.
void burst(NyPart& p, const Vec3& a, const Vec3& b, bool late, uint32_t seed) {
    p.lit = true;
    const int n = 110;
    for (int i = 0; i < n; ++i) {
        const float y = 1.0f - 2.0f * ((float)i + .5f) / (float)n, r = std::sqrt(1.0f - y * y), t = 2.39996f * (float)i;
        Vec3 d(r * std::sin(t), y, r * std::cos(t));
        const float far_ = pick(seed, .86f, 1.05f);
        const Vec3 tip = d * far_ - kUp * (late ? .16f : 0.0f), tail = d * (far_ * (late ? .93f : .66f)) - kUp * (late ? .11f : 0.0f);
        const Vec3 col = (i % 4 ? a : b) * (late ? .75f : 1.0f);
        rod(p.glow, tail, tip, late ? .004f : .002f, late ? .008f : .016f, col * .95f, 4);
    }
}
// Long arms that droop: gold, and nothing else will do.
void willow(NyPart& p, bool late) {
    p.lit = true;
    uint32_t seed = 61;
    for (int i = 0; i < 46; ++i) {
        const float a = TWO_PI * (float)i / 46 + pick(seed, -.05f, .05f), up = pick(seed, .15f, .95f), out = std::sqrt(1.0f - .8f * up * up);
        Vec3 last;
        const int n = late ? 5 : 3;
        for (int k = 1; k <= n; ++k) {
            const float t = (float)k / (float)n;
            const Vec3 q(out * std::sin(a) * std::sqrt(t), up * t - (late ? 1.25f : .55f) * t * t, out * std::cos(a) * std::sqrt(t));
            if (!late || k > 2) rod(p.glow, last, q, .006f, .006f * (late ? 1.3f : 1.0f), Vec3(1.0f, .66f - .14f * t, .22f) * (late ? .7f : .95f), 4);
            last = q;
        }
    }
}
void confetti(NyPart& p, uint32_t seed, int n, float r) {
    for (int i = 0; i < n; ++i) {
        const Vec3 c(pick(seed, -r, r), pick(seed, -r, r) * .7f, pick(seed, -r, r));
        const Vec3 x = normalize(Vec3(pick(seed, -1, 1), pick(seed, -1, 1), pick(seed, -1, 1)) + Vec3(.01f, 0, 0)), y = normalizeSafe(cross(x, Vec3(pick(seed, -1, 1), .3f, pick(seed, -1, 1))), kUp);
        cloth(p.of(NySkin::Plaster), c - x * .028f - y * .018f, c + x * .028f - y * .018f, c + x * .028f + y * .018f, c - x * .028f + y * .018f, kGay[dice(seed, 8)]);
    }
}

void barge(NyPart& p) {
    // Floats at y = 0, 24 m long along x.
    box(p.of(NySkin::Metal), Vec3(0, .10f, 0), Vec3(12, .75f, 4.5f), Vec3(.16f, .10f, .08f));
    box(p.of(NySkin::Wood), Vec3(0, .88f, 0), Vec3(11.9f, .04f, 4.4f), kWood * .8f);
    for (float x : { -11.0f, 11.0f }) for (float z : { -4.0f, 4.0f }) lathe(p.of(NySkin::Enamel), Vec3(x, .92f, z), { { .16f, 0 }, { .13f, .35f }, { .20f, .42f }, { 0, .45f } }, kBlack * 2.0f, 9);
    railing(p.of(NySkin::Brushed), Vec3(-11.7f, .92f, -4.3f), Vec3(11.7f, .92f, -4.3f), 1.0f, 2.0f, kSteel, 2);
    railing(p.of(NySkin::Brushed), Vec3(-11.7f, .92f, 4.3f), Vec3(11.7f, .92f, 4.3f), 1.0f, 2.0f, kSteel, 2);
    box(p.of(NySkin::Metal), Vec3(9.2f, 2.0f, 0), Vec3(1.3f, 1.1f, 1.6f), Vec3(.36f, .38f, .36f));
    ball(p.glow, Vec3(9.2f, 3.3f, 0), Vec3(.15f, .15f, .15f), Vec3(1.0f, .2f, .1f), 4, 8);
}
void mortars(NyPart& p) {
    box(p.of(NySkin::Wood), Vec3(0, .20f, 0), Vec3(1.5f, .20f, .42f), kWood * .7f);
    for (int i = 0; i < 7; ++i) for (float z : { -.2f, .2f }) {
        const Vec3 c(-1.26f + .42f * (float)i, .1f, z);
        lathe(p.of(NySkin::Enamel), c, { { .12f, 0 }, { .12f, .95f }, { .09f, .95f }, { .09f, .7f }, { 0, .7f } }, i % 2 ? kGay[2] * .6f : kBlack * 2.0f, 10);
    }
}

void flowerArch(NyPart& p) {
    uint32_t rng = 40;
    SimpleMeshData& m = p.of(NySkin::Plaster);
    for (int i = 0; i < 58; ++i) {
        const float t = (float)i / 57, y = t < .28f ? t / .28f * 1.9f : t > .72f ? (1 - t) / .28f * 1.9f : 1.9f + 1.15f * std::sin(PI * (t - .28f) / .44f);
        const float x = t < .28f ? -1.25f : t > .72f ? 1.25f : -1.25f * std::cos(PI * (t - .28f) / .44f);
        const Vec3 c(x + pick(rng, -.06f, .06f), y + .06f, pick(rng, -.08f, .08f));
        ball(m, c, Vec3(.15f, .15f, .15f), kLeaf * pick(rng, .8f, 1.3f), 4, 7);
        ball(m, c + Vec3(pick(rng, -.08f, .08f), .03f, rnd(rng) < .5f ? .13f : -.13f), Vec3(.075f, .075f, .06f), i % 3 ? kWhite : Vec3(.62f, .34f, .38f), 4, 7);
    }
}
void flowerPost(NyPart& p) {
    uint32_t rng = 7;
    SimpleMeshData& m = p.of(NySkin::Plaster);
    lathe(p.of(NySkin::Metal), Vec3(), { { .16f, 0 }, { .14f, .03f }, { .025f, .06f }, { .02f, .92f }, { .10f, .98f }, { 0, .981f } }, Vec3(.58f, .44f, .14f), 10);
    for (int i = 0; i < 9; ++i) { const float a = TWO_PI * (float)i / 9; const Vec3 c(.09f * std::sin(a), 1.05f + pick(rng, -.03f, .06f), .09f * std::cos(a)); ball(m, c, Vec3(.07f, .06f, .07f), i % 3 ? kWhite : Vec3(.62f, .34f, .38f), 4, 6); }
    ball(m, Vec3(0, 1.0f, 0), Vec3(.13f, .06f, .13f), kLeaf, 4, 8);
}

void backstop(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Metal);
    const Vec3 q[4] = { { -4.2f, 0, 1.6f }, { -2.2f, 0, 0 }, { 2.2f, 0, 0 }, { 4.2f, 0, 1.6f } };
    for (int i = 0; i < 4; ++i) rod(m, q[i], q[i] + kUp * 3.6f, .035f, .035f, kSteel * 1.3f, 7);
    for (int i = 0; i < 3; ++i) {
        const Vec3 d = q[i + 1] - q[i];
        const float l = length(d);
        for (float y : { .05f, 1.8f, 3.58f }) beam(m, q[i] + kUp * y, q[i + 1] + kUp * y, .02f, kSteel * 1.3f);
        // Chain link, coarse: a lattice of wires both ways.
        const int n = (int)(l / .35f);
        for (int k = 0; k < n + 10; ++k) {
            const float s0 = ((float)k - 10) * .35f, s1 = s0 + 3.5f;
            const float a0 = clampf(s0, 0, l), a1 = clampf(s1, 0, l);
            if (a1 - a0 < .05f) continue;
            beam(m, q[i] + d * (a0 / l) + kUp * (a0 - s0 + .05f), q[i] + d * (a1 / l) + kUp * (a1 - s0 + .05f), .004f, kSteel * 1.6f);
            beam(m, q[i] + d * (a0 / l) + kUp * (3.55f - (a0 - s0)), q[i] + d * (a1 / l) + kUp * (3.55f - (a1 - s0)), .004f, kSteel * 1.6f);
        }
    }
}
void bleacher(NyPart& p) {
    // Three rows facing +z; whoever sits on row k has the hips at (.42 k + .42) up and -.7 k back.
    for (int k = 0; k < 3; ++k) {
        box(p.of(NySkin::Wood), Vec3(0, .40f + .42f * (float)k, -.7f * (float)k), Vec3(3.0f, .025f, .16f), kWood * 1.2f);
        if (k) box(p.of(NySkin::Wood), Vec3(0, .42f * (float)k - .02f, .36f - .7f * (float)k), Vec3(3.0f, .02f, .16f), kWood);
    }
    for (float x : { -2.7f, 0.0f, 2.7f }) {
        beam(p.of(NySkin::Brushed), Vec3(x, 0, .1f), Vec3(x, 1.22f, -1.4f), .025f, kSteel);
        for (int k = 0; k < 3; ++k) beam(p.of(NySkin::Brushed), Vec3(x, 0, -.7f * (float)k), Vec3(x, .38f + .42f * (float)k, -.7f * (float)k), .025f, kSteel);
    }
}

void sled(NyPart& p) {
    SimpleMeshData& w = p.of(NySkin::Wood);
    for (int i = -2; i <= 2; ++i) block(w, Vec3(.095f * (float)i, .24f, 0), Vec3(.04f, 0, 0), Vec3(0, .012f, 0), Vec3(0, 0, .55f), kGay[0]);
    for (float x : { -.17f, .17f }) {
        beam(p.of(NySkin::Brushed), Vec3(x, .02f, -.5f), Vec3(x, .02f, .45f), .014f, kSteel * 1.5f);
        beam(p.of(NySkin::Brushed), Vec3(x, .02f, .45f), Vec3(x, .24f, .66f), .014f, kSteel * 1.5f);
        for (float z : { -.35f, .3f }) beam(w, Vec3(x, .02f, z), Vec3(x, .23f, z), .016f, kWood);
    }
}

void lantern(NyPart& p) {
    // Paper round a flame, open below, light enough to go up by itself.
    lathe(p.glow, Vec3(), { { .15f, 0 }, { .21f, .16f }, { .23f, .34f }, { .15f, .48f }, { 0, .52f } }, Vec3(1.0f, .55f, .20f) * .8f, 12);
    for (int i = 0; i < 4; ++i) { const float a = TWO_PI * (float)i / 4; beam(p.of(NySkin::Wood), Vec3(.15f * std::sin(a), .0f, .15f * std::cos(a)), Vec3(-.15f * std::sin(a), .0f, -.15f * std::cos(a)), .005f, kWood); }
    p.lit = true;
}
void stage(NyPart& p) {
    box(p.of(NySkin::Wood), Vec3(0, .30f, 0), Vec3(3.6f, .30f, 2.2f), kWood);
    for (int i = 0; i < 12; ++i) facing(p.of(NySkin::Plaster), Vec3(0, 0, 1), Vec3(-3.6f + .6f * (float)i, 0, 2.23f), Vec3(-3.0f + .6f * (float)i, 0, 2.23f), Vec3(-3.0f + .6f * (float)i, .58f, 2.23f), Vec3(-3.6f + .6f * (float)i, .58f, 2.23f), kGay[(i * 3) % 8]);
    for (float x : { -3.4f, 3.4f }) for (float z : { -2.0f, 2.0f }) rod(p.of(NySkin::Brushed), Vec3(x, .6f, z), Vec3(x, 3.7f, z), .05f, .05f, kSteel, 8);
    for (int i = 0; i < 8; ++i) {
        const float x0 = -3.8f + .95f * (float)i;
        cloth(p.of(NySkin::Moulded), Vec3(x0, 4.1f, -2.3f), Vec3(x0 + .95f, 4.1f, -2.3f), Vec3(x0 + .95f, 3.7f, 2.5f), Vec3(x0, 3.7f, 2.5f), i % 2 ? kGay[5] : kWhite);
    }
    for (int i = 0; i < 9; ++i) ball(p.glow, Vec3(-3.4f + .85f * (float)i, 3.58f, 2.45f), Vec3(.07f, .08f, .07f), kGay[(i * 3) % 8] * 1.2f + Vec3(.1f, .1f, .1f), 4, 7);
}
}

void buildSky(std::vector<NyModel>& all) {
    const struct { EventThing t; Vec3 a, b; } bursts[4] = { { EventThing::BurstRed, { 1.0f, .16f, .10f }, { 1.0f, .75f, .60f } }, { EventThing::BurstGold, { 1.0f, .62f, .18f }, { 1.0f, .92f, .70f } },
                                                            { EventThing::BurstGreen, { .20f, 1.0f, .30f }, { .80f, 1.0f, .70f } }, { EventThing::BurstBlue, { .25f, .45f, 1.0f }, { .85f, .60f, 1.0f } } };
    for (int i = 0; i < 4; ++i) {
        burst(slot(all, bursts[i].t, 0), bursts[i].a, bursts[i].b, false, 11u + (uint32_t)i);
        burst(slot(all, (EventThing)((int)bursts[i].t + 1), 0), bursts[i].a, bursts[i].b, true, 11u + (uint32_t)i);
    }
    willow(slot(all, EventThing::WillowEarly, 0), false);
    willow(slot(all, EventThing::WillowLate, 0), true);
    NyPart& trail = slot(all, EventThing::ShellTrail, 0);               // the way up, along +z, a metre long
    trail.lit = true;
    rod(trail.glow, Vec3(0, 0, 0), Vec3(0, 0, 1), .04f, .5f, Vec3(1.0f, .70f, .35f) * .9f, 5);
    barge(slot(all, EventThing::Barge, 700));
    mortars(slot(all, EventThing::MortarRack, 250));
    flowerArch(slot(all, EventThing::FlowerArch, 140));
    flowerPost(slot(all, EventThing::FlowerPost, 80));
    {
        uint32_t seed = 19;
        NyPart& p = slot(all, EventThing::Rice, 50);
        for (int i = 0; i < 60; ++i) box(p.of(NySkin::Moulded), Vec3(pick(seed, -.6f, .6f), pick(seed, -.4f, .4f), pick(seed, -.6f, .6f)), Vec3(.006f, .012f, .006f), kWhite);
    }
    confetti(slot(all, EventThing::ConfettiA, 120), 3, 46, 1.3f);
    confetti(slot(all, EventThing::ConfettiB, 120), 29, 46, 1.3f);
    box(slot(all, EventThing::Base, 90).of(NySkin::Moulded), Vec3(0, .035f, 0), Vec3(.19f, .035f, .19f), kWhite);
    prism(slot(all, EventThing::HomePlate, 90).of(NySkin::Moulded), { { -.21f, 0, .21f }, { -.21f, 0, 0 }, { 0, 0, -.21f }, { .21f, 0, 0 }, { .21f, 0, .21f } }, 0, .05f, kWhite);
    rod(slot(all, EventThing::Bat, 90).of(NySkin::Wood), Vec3(0, -.08f, 0), Vec3(0, .76f, 0), .013f, .033f, kWood * 1.3f, 9);
    ball(slot(all, EventThing::Ball, 120).of(NySkin::Moulded), Vec3(), Vec3(.048f, .048f, .048f), kWhite, 6, 9);
    backstop(slot(all, EventThing::Backstop, 170));
    bleacher(slot(all, EventThing::Bleacher, 160));
    {
        NyPart& p = slot(all, EventThing::ScoreBoard, 170);
        SimpleMeshData& m = p.of(NySkin::Plaster);
        for (float x : { -1.3f, 1.3f }) rod(p.of(NySkin::Brushed), Vec3(x, 0, 0), Vec3(x, 1.4f, 0), .05f, .05f, kSteel, 7);
        box(m, Vec3(0, 2.2f, 0), Vec3(1.7f, .85f, .07f), Vec3(.05f, .16f, .10f));
        text(m, Vec3(0, 2.62f, .075f), Vec3(0, 0, 1), .26f, "HOME AWAY", kWhite);
        text(m, Vec3(-.75f, 1.65f, .075f), Vec3(0, 0, 1), .62f, "7", kWhite);
        text(m, Vec3(.75f, 1.65f, .075f), Vec3(0, 0, 1), .62f, "6", kWhite);
    }
    auto snow = [&](EventThing t, float r) -> SimpleMeshData& { SimpleMeshData& m = slot(all, t, 110).of(NySkin::Plaster); ball(m, Vec3(0, r * .92f, 0), Vec3(r, r * .94f, r), kSnow, 8, 14); return m; };
    snow(EventThing::SnowBig, .50f);
    {
        SimpleMeshData& m = snow(EventThing::SnowMid, .36f);                 // stick arms, three buttons
        for (float s : { -1.0f, 1.0f }) { rod(m, Vec3(s * .30f, .40f, 0), Vec3(s * .78f, .66f, .10f), .016f, .010f, kWood * .6f, 5); rod(m, Vec3(s * .62f, .575f, .067f), Vec3(s * .74f, .50f, .14f), .010f, .006f, kWood * .6f, 5); }
        for (int i = 0; i < 3; ++i) ball(m, Vec3(0, .20f + .14f * (float)i, .345f - .03f * (float)std::abs(i - 1)), Vec3(.025f, .025f, .02f), kBlack, 4, 6);
    }
    {
        SimpleMeshData& m = snow(EventThing::SnowHead, .24f);
        rod(m, Vec3(0, .22f, .22f), Vec3(0, .20f, .46f), .035f, .004f, Vec3(.64f, .26f, .04f), 7);
        for (float s : { -1.0f, 1.0f }) ball(m, Vec3(s * .08f, .29f, .205f), Vec3(.022f, .022f, .015f), kBlack, 4, 6);
        for (int i = -2; i <= 2; ++i) ball(m, Vec3(.035f * (float)i, .125f + .010f * (float)(i * i) * .5f, .215f), Vec3(.013f, .013f, .01f), kBlack, 3, 5);
        lathe(m, Vec3(0, .40f, 0), { { .24f, 0 }, { .24f, .02f }, { .15f, .025f }, { .14f, .24f }, { 0, .241f } }, kBlack, 14);
        lathe(m, Vec3(0, .40f, 0), { { .153f, .028f }, { .150f, .075f } }, kGay[0], 14);
    }
    ball(slot(all, EventThing::Snowball, 80).of(NySkin::Plaster), Vec3(), Vec3(.05f, .05f, .05f), kSnow, 5, 7);
    sled(slot(all, EventThing::Sled, 90));
    lantern(slot(all, EventThing::PaperLantern, 420));
    {
        NyPart& p = slot(all, EventThing::LanternTable, 90);
        box(p.of(NySkin::Wood), Vec3(0, .72f, 0), Vec3(.9f, .025f, .38f), kWood);
        for (float x : { -.8f, .8f }) for (float z : { -.3f, .3f }) beam(p.of(NySkin::Wood), Vec3(x, 0, z), Vec3(x, .70f, z), .025f, kWood * .8f);
        for (int i = 0; i < 4; ++i) for (int k = 0; k < 5; ++k) lathe(p.of(NySkin::Plaster), Vec3(-.62f + .42f * (float)i, .745f + .022f * (float)k, 0), { { .16f, 0 }, { .165f, .02f }, { 0, .021f } }, kGay[(i + k) % 2 ? 1 : 4] * 1.1f, 10);
    }
    stage(slot(all, EventThing::Stage, 220));
    {
        // Low as a blanket and lit like one: every normal nearly up.
        SimpleMeshData& m = slot(all, EventThing::Drift, 130).of(NySkin::Plaster);
        uint32_t rng = 71;
        const int n = 22;
        std::vector<Vec3> rim, mid;
        for (int i = 0; i < n; ++i) { const float a = TWO_PI * (float)i / n, r = 1.0f + .16f * std::sin(3 * a + 1) + pick(rng, -.05f, .05f); rim.push_back(Vec3(r * std::sin(a), 0, r * std::cos(a))); mid.push_back(rim.back() * .62f + kUp * pick(rng, .045f, .060f)); }
        for (int i = 0; i < n; ++i) { const int k = (i + 1) % n; facing(m, kUp, rim[(size_t)i], rim[(size_t)k], mid[(size_t)k], mid[(size_t)i], kSnow); tri(m, kUp, Vec3(0, .07f, 0), mid[(size_t)i], mid[(size_t)k], kSnow); }
        for (SimpleVertex& v : m.verts) v.nrm = normalize(Vec3(v.pos.x * .12f, 1, v.pos.z * .12f));
    }
}
}
} // namespace pm
