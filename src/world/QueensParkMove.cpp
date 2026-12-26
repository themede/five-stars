// QueensParkMove.cpp - what moves in the park and along the river: the fountains, boats
// and birds, the carousel, kites, a match, dogs. Where each is follows from the time.
#include "QueensParkKit.h"

namespace pm { namespace queenspart {
namespace qpark {
namespace {
float turns(double t, double period, double phase = 0) { const double u = t / period + phase; return (float)(u - std::floor(u)); }
float wave(double t, double period, double phase = 0) { return std::sin(TWO_PI * turns(t, period, phase)); }
// Upright, turned by yaw, its height alone stretched: a jet of water.
Mat4 stretched(const Vec3& p, float yaw, float high) { Mat4 m = nykit::pose(p, yaw); m.m[1][0] *= high; m.m[1][1] *= high; m.m[1][2] *= high;
    return m; }

void plume(NyPart& p, const Vec3& at, float wide) {
    Mesh& m = p.of(S::Plaster);
    lathe(m, at, { { .045f * wide, 0 }, { .06f * wide, .6f }, { .10f * wide, .9f }, { 0, 1 } }, Vec3(.60f, .67f, .70f), 6);
    for (int i = 0; i < 6; ++i) {                                               // and falls back, spreading
        const Vec3 u = heading(TWO_PI * (float)i / 6), w = cross(kUp, u) * (.07f * wide);
        const Vec3 q[4] = { at + kUp * .97f, at + u * (.26f * wide) + kUp * .90f, at + u * (.44f * wide) + kUp * .55f, at + u * (.55f * wide) };
        for (int k = 0; k < 3; ++k) cloth(m, q[k] - w * (.3f * (float)k + .2f), q[k] + w * (.3f * (float)k + .2f),
            q[k + 1] + w * (.3f * (float)k + .5f), q[k + 1] - w * (.3f * (float)k + .5f), Vec3(.62f, .69f, .72f));
    }
    lathe(p.of(S::Plaster), at, { { .55f * wide, 0 }, { .24f * wide, .10f }, { 0, .13f } }, Vec3(.66f, .71f, .73f), 7);
}
NyPart duck(const Vec3& body, const Vec3& head, float s) {
    NyPart p;
    Mesh& m = p.of(S::Plaster);
    ball(m, Vec3(0, .06f, 0) * s, Vec3(.095f, .08f, .19f) * s, body, 4, 7);
    const Vec3 a = Vec3(0, .10f, .13f) * s, b = Vec3(0, s > 1.5f ? .32f : .20f, .16f) * s;
    rod(m, a, b, .042f * s, .028f * s, head, 6);
    ball(m, b + Vec3(0, .02f, .02f) * s, Vec3(.035f, .036f, .046f) * s, head, 4, 6);
    rod(m, b + Vec3(0, .015f, .05f) * s, b + Vec3(0, 0, .11f) * s, .018f * s, .010f * s, Vec3(.62f, .34f, .06f), 5);
    return p;
}
// Somebody running, without the legs; the hips at y = .9.
NyPart torso(const Vec3& shirt, const Vec3& shorts, const Vec3& skin, const Vec3& hair) {
    NyPart q;
    Mesh& m = q.of(S::Plaster);
    lathe(m, Vec3(0, .9f, 0), { { .15f, -.10f }, { .15f, .10f } }, shorts, 8);
    lathe(m, Vec3(0, .9f, .02f), { { .15f, .10f }, { .185f, .42f }, { .15f, .54f }, { .06f, .58f }, { .055f, .65f } }, shirt, 8);
    ball(m, Vec3(0, 1.64f, .04f), Vec3(.082f, .115f, .098f), skin, 5, 7);
    ball(m, Vec3(0, 1.68f, .01f), Vec3(.092f, .098f, .105f), hair, 4, 7);
    for (float s : { -1.0f, 1.0f }) { const Vec3 e(s * .27f, 1.16f, -.08f * s); rod(m, Vec3(s * .19f, 1.41f, .02f), e, .055f, .043f, shirt, 5);
        rod(m, e, e + Vec3(-s * .06f, .06f, .24f), .04f, .032f, skin, 5); }
    return q;
}
NyPart leg(const Vec3& skin, const Vec3& boot) {                                // hung from the hip
    NyPart p;
    Mesh& m = p.of(S::Plaster);
    rod(m, Vec3(), Vec3(0, -.42f, .04f), .085f, .06f, skin, 6);
    rod(m, Vec3(0, -.42f, .04f), Vec3(0, -.83f, -.04f), .058f, .042f, boot, 6);
    block(m, Vec3(0, -.86f, .03f), Vec3(.045f, 0, 0), kUp * .04f, Vec3(0, 0, .13f), Vec3(.06f, .06f, .065f));
    return p;
}
NyPart kite(const Vec3& a, const Vec3& b) {
    NyPart p;
    Mesh& m = p.of(S::Plaster);
    const Vec3 t(0, .9f, 0), l(-.62f, .25f, .05f), r(.62f, .25f, .05f), d(0, -.9f, 0), c(0, .25f, -.06f);
    for (float s : { 1.0f, -1.0f }) { const Vec3 o(0, 0, s); tri(m, o, t, l, c, a); tri(m, o, t, r, c, b); tri(m, o, d, l, c, b);
        tri(m, o, d, r, c, a); }
    Vec3 at = d;
    for (int i = 1; i <= 8; ++i) { const Vec3 q = d + Vec3(.18f * std::sin(.9f * (float)i), -.42f * (float)i, -.10f * (float)i);
        beam(m, at, q, .008f, kWhite); if (i & 1) block(m, q, Vec3(.13f, .02f, 0), kUp * .04f, Vec3(0, 0, .006f), i % 4 == 1 ? a : b); at = q; }
    return p;
}
NyPart plane() {
    NyPart p;
    Mesh& m = p.of(S::Metal);
    ball(m, Vec3(0, 0, .02f), Vec3(.10f, .11f, .62f), kRed, 6, 8);
    block(m, Vec3(0, .10f, .12f), Vec3(.95f, 0, 0), kUp * .014f, Vec3(0, 0, .15f), kWhite);
    for (float s : { -.72f, .72f }) block(m, Vec3(s, .118f, .12f), Vec3(.16f, 0, 0), kUp * .005f, Vec3(0, 0, .15f), kRed);
    block(m, Vec3(0, .05f, -.58f), Vec3(.32f, 0, 0), kUp * .01f, Vec3(0, 0, .09f), kWhite);
    block(m, Vec3(0, .18f, -.60f), Vec3(.01f, 0, 0), kUp * .14f, Vec3(0, 0, .09f), kRed);
    for (float s : { 1.0f, -1.0f }) for (int i = 0; i < 8; ++i) tri(m, Vec3(0, 0, s), Vec3(0, 0, .66f), Vec3(.2f * std::cos(.785f * (float)i),
        .2f * std::sin(.785f * (float)i), .66f), Vec3(.2f * std::cos(.785f * (float)(i + 1)), .2f * std::sin(.785f * (float)(i + 1)), .66f),
        Vec3(.40f, .42f, .44f));
    for (float s : { -.2f, .2f }) { beam(m, Vec3(s * .4f, -.06f, .2f), Vec3(s, -.22f, .2f), .008f, kIron);
        ball(m, Vec3(s, -.24f, .2f), Vec3(.02f, .05f, .05f), kIron, 4, 6); }
    return p;
}
NyPart swanBoat() {                                                             // pedalled by two
    NyPart p;
    Mesh& m = p.of(S::Plaster);
    const Vec3 white(.70f, .70f, .67f);
    ball(m, Vec3(0, .18f, 0), Vec3(.85f, .42f, 1.5f), white, 6, 12);
    for (float s : { -1.0f, 1.0f }) { ball(m, Vec3(s * .72f, .55f, -.25f), Vec3(.20f, .42f, 1.0f), white * .96f, 5, 9);
        append(p, anybody(Pose::Sit, s > 0 ? 9102u : 9205u), nykit::pose(Vec3(s * .3f, .62f, -.15f), 0)); }
    Vec3 at(0, .5f, 1.1f);
    float r = .19f;
    for (int i = 1; i <= 7; ++i) { const float t = (float)i / 7; const Vec3 q(0, .5f + 1.7f * t, 1.1f + .38f * std::sin(PI * 1.35f * t));
        rod(m, at, q, r, r - .012f, white, 8); r -= .012f; at = q; }
    ball(m, at + Vec3(0, .06f, .10f), Vec3(.15f, .15f, .22f), white, 5, 8);
    rod(m, at + Vec3(0, .05f, .26f), at + Vec3(0, -.02f, .52f), .08f, .03f, Vec3(.64f, .30f, .05f), 7);
    for (float s : { -.14f, .14f }) ball(m, at + Vec3(s, .10f, .18f), Vec3(.02f, .03f, .03f), kIron, 3, 5);
    return p;
}
NyPart kayak(const Vec3& hull, uint32_t who) {
    NyPart p;
    Mesh& m = p.of(S::Plaster);
    ball(m, Vec3(0, .06f, 0), Vec3(.31f, .20f, 2.1f), hull, 5, 10);
    append(p, anybody(Pose::Sit, who), nykit::pose(Vec3(0, .14f, -.2f), 0));
    lathe(m, Vec3(0, .15f, -.2f), { { .30f, 0 }, { .30f, .12f }, { .22f, .14f } }, kIron, 10);
    lathe(m, Vec3(0, .28f, -.2f), { { .20f, .02f }, { .215f, .38f }, { .10f, .44f } }, kYellow, 8);    // a life vest
    return p;
}
NyPart dogBody(const Vec3& coat, float s) {
    NyPart p;
    Mesh& m = p.of(S::Plaster);
    ball(m, Vec3(0, .48f, 0) * s, Vec3(.13f, .15f, .36f) * s, coat, 5, 8);
    rod(m, Vec3(0, .52f, .26f) * s, Vec3(0, .70f, .42f) * s, .09f * s, .065f * s, coat, 6);
    ball(m, Vec3(0, .74f, .47f) * s, Vec3(.08f, .08f, .10f) * s, coat, 4, 7);
    rod(m, Vec3(0, .72f, .53f) * s, Vec3(0, .69f, .68f) * s, .05f * s, .03f * s, coat * .7f, 6);
    for (float k : { -.07f, .07f }) tri(m, Vec3(k, 0, -1), Vec3(k * .4f, .80f, .43f) * s, Vec3(k * 1.5f, .78f, .43f) * s,
        Vec3(k * 1.3f, .92f, .41f) * s, coat * .6f);
    rod(m, Vec3(0, .55f, -.33f) * s, Vec3(0, .78f, -.55f) * s, .035f * s, .012f * s, coat, 5);
    return p;
}

struct ParkRide : Ride {
    size_t base = 0;
    int jets, row, spout, boat[3], oar, swanny, drake, hen, chick, swan, platform, coat[3], kites[4], string, aero, swing, shirt[3], shin[2], ball_,
        skater[2], canoe[3], paddle, gull, wing, dog[3], paws[3];
    std::vector<NyModel>* to = nullptr;
    int add(std::vector<NyModel>& all, NyPart&& p, float range) {
        all.emplace_back();
        all.back().part = std::move(p);
        all.back().part.range = range;
        return (int)all.size() - 1;
    }
    void put(int m, const Mat4& at) { (*to)[(size_t)m].at.push_back(at); }

    void models(std::vector<NyModel>& all) override {
        base = all.size();
        { NyPart p; for (int i = 0; i < 8; ++i) plume(p, onRing(Vec3(), 21.5f, (float)i, 8), 1.7f); jets = add(all, std::move(p), 260); }
        { NyPart p; for (int i = 0; i < 6; ++i) plume(p, onRing(Vec3(), 9.5f, (float)i, 6), 1.3f); spout = add(all, std::move(p), 200); }
        { NyPart p; for (int i = -2; i <= 2; ++i) plume(p, Vec3(0, 0, 3.4f * (float)i), 1.1f); row = add(all, std::move(p), 180); }
        const Vec3 hull[3] = { kRed, kParkGreen * 2.2f, Vec3(.60f, .58f, .52f) };
        for (int i = 0; i < 3; ++i) boat[i] = add(all, nypark::rowboat(hull[i], true), 150);
        {
            NyPart p;                                                           // +x from the rowlock, a little inboard
            rod(p.of(S::Wood), Vec3(-.42f, .10f, 0), Vec3(1.25f, -.30f, 0), .022f, .022f, kOak * 1.5f, 6);
            block(p.of(S::Wood), Vec3(1.47f, -.353f, 0), Vec3(.24f, -.0576f, 0), Vec3(.015f, .0625f, 0), Vec3(0, 0, .012f), kOak * 1.5f);
            oar = add(all, std::move(p), 100);
        }
        swanny = add(all, swanBoat(), 170);
        drake = add(all, duck(Vec3(.42f, .40f, .37f), Vec3(.04f, .20f, .11f), 1), 70);
        hen = add(all, duck(Vec3(.27f, .18f, .11f), Vec3(.25f, .17f, .10f), 1), 70);
        chick = add(all, duck(Vec3(.52f, .42f, .12f), Vec3(.50f, .40f, .10f), .5f), 50);
        swan = add(all, duck(Vec3(.70f, .70f, .67f), Vec3(.70f, .70f, .67f), 2.1f), 110);
        {
            NyPart p;                                                           // the carousel's floor and drum
            Mesh& w = p.of(S::Wood);
            Mesh& m = p.of(S::Metal);
            const Vec3 cream(.66f, .60f, .46f);
            for (int i = 0; i < 32; ++i) { const Vec3 a = onRing(Vec3(), kRideR, (float)i, 32), b = onRing(Vec3(), kRideR, (float)i + 1, 32);
                tri(w, kUp, a + kUp * .05f, b + kUp * .05f, kUp * .05f, kOak * (i & 1 ? 1.15f : .9f)); facing(w, a + b, a, b, b + kUp * .05f,
                a + kUp * .05f, kRed); }
            for (int i = 0; i < 12; ++i) {
                const Vec3 a = onRing(Vec3(), 1.7f, (float)i, 12), b = onRing(Vec3(), 1.7f, (float)i + 1, 12), o = a + b;
                facing(w, o, a + kUp * .05f, b + kUp * .05f, b + kUp * 4.4f, a + kUp * 4.4f, i & 1 ? cream : kRed);
                if (i & 1) facing(m, o, lerp(a, b, .15f) * 1.01f + kUp * .8f, lerp(a, b, .85f) * 1.01f + kUp * .8f,
                    lerp(a, b, .85f) * 1.01f + kUp * 2.4f, lerp(a, b, .15f) * 1.01f + kUp * 2.4f, Vec3(.32f, .40f, .44f));
                beam(m, a * 1.02f + kUp * .05f, a * 1.02f + kUp * 4.4f, .04f, kGilt);
            }
            platform = add(all, std::move(p), 200);
        }
        const Vec3 coats[3] = { { .66f, .64f, .58f }, { .15f, .09f, .06f }, { .42f, .27f, .15f } }, tack[3] = { kRed, kGilt, kBlue };
        for (int i = 0; i < 3; ++i) { NyPart h = nypark::horse(coats[i], i ? Vec3(.05f, .04f, .04f) : kGilt, tack[i], true);
            rod(h.of(S::GoldLeaf), Vec3(0, -.4f, .02f), Vec3(0, 3.5f, .02f), .025f, .025f, kGilt, 6); coat[i] = add(all, std::move(h), 90); }
        const Vec3 sail[5] = { kRed, kYellow, kBlue, Vec3(.12f, .46f, .30f), Vec3(.60f, .28f, .50f) };
        for (int i = 0; i < 4; ++i) kites[i] = add(all, kite(sail[i], sail[i + 1]), 260);
        { NyPart p; beam(p.of(S::Moulded), Vec3(), Vec3(0, 0, 1), .009f, kWhite); string = add(all, std::move(p), 110); }
        aero = add(all, plane(), 220);
        {
            NyPart p;                                                           // hung from the bar, a child on it
            for (float x : { -.24f, .24f }) beam(p.of(S::Ironwork), Vec3(x, 0, 0), Vec3(x, -1.92f, 0), .012f, kIron * 2);
            box(p.of(S::Wood), Vec3(0, -1.94f, 0), Vec3(.27f, .025f, .11f), Vec3(.10f, .10f, .11f));
            append(p, anybody(Pose::Sit, 321), nykit::pose(Vec3(0, -1.92f, -.02f), 0, 0, 0, .66f));
            swing = add(all, std::move(p), 90);
        }
        const Vec3 skin(.42f, .26f, .18f), strip[3] = { { .60f, .08f, .06f }, { .10f, .24f, .52f }, { .16f, .44f, .36f } };
        for (int i = 0; i < 3; ++i) shirt[i] = add(all, torso(strip[i], i ? kWhite : kIron * 2, i & 1 ? Vec3(.55f, .37f, .28f) : skin,
            Vec3(.06f, .04f, .03f)), 130);
        for (int i = 0; i < 2; ++i) shin[i] = add(all, leg(i ? Vec3(.55f, .37f, .28f) : skin, i ? kWhite : kRed), 100);
        { NyPart p; ball(p.of(S::Moulded), Vec3(), Vec3(.11f, .11f, .11f), kWhite, 6, 8); for (int i = 0; i < 6;
            ++i) { const Vec3 u = i < 4 ? heading(1.57f * (float)i) : Vec3(0, i == 4 ? 1.0f : -1.0f, 0);
            ball(p.of(S::Plaster), u * .07f, Vec3(.055f, .055f, .055f), kIron, 4, 5); } ball_ = add(all, std::move(p), 90); }
        for (int i = 0; i < 2; ++i) {
            NyPart p;                                                           // across the board, knees to the side
            append(p, anybody(Pose::Hold, 5000u + (uint32_t)i * 37u), nykit::pose(kUp * .10f, HALF_PI));
            block(p.of(S::SignBoard), kUp * .085f, Vec3(.10f, 0, 0), kUp * .008f, Vec3(0, 0, .40f), i ? kRed : kOak);
            for (float z : { -.26f, .26f }) for (float x : { -.07f, .07f }) ball(p.of(S::Enamel), Vec3(x, .035f, z), Vec3(.02f, .035f, .035f), kWhite,
                4, 6);
            skater[i] = add(all, std::move(p), 110);
        }
        const Vec3 can[3] = { kYellow, Vec3(.58f, .22f, .06f), kBlue * 1.6f };
        for (int i = 0; i < 3; ++i) canoe[i] = add(all, kayak(can[i], 730u + (uint32_t)i * 17u), 150);
        { NyPart p; rod(p.of(S::Ironwork), Vec3(-1.05f, 0, 0), Vec3(1.05f, 0, 0), .016f, .016f, kIron, 6);
            for (float s : { -1.0f, 1.0f }) block(p.of(S::Moulded), Vec3(s * 1.2f, 0, 0), Vec3(.2f, 0, 0), kUp * .075f, Vec3(0, 0, .01f), kWhite);
            paddle = add(all, std::move(p), 90); }
        { NyPart p; Mesh& m = p.of(S::Plaster); ball(m, Vec3(), Vec3(.07f, .065f, .22f), kWhite, 4, 7);
            ball(m, Vec3(0, .03f, .22f), Vec3(.045f, .045f, .06f), kWhite, 4, 6); rod(m, Vec3(0, .02f, .26f), Vec3(0, .01f, .34f), .015f, .005f,
            kYellow, 5); for (float s : { 1.0f, -1.0f }) tri(m, kUp * s, Vec3(0, 0, -.16f), Vec3(-.08f, 0, -.34f), Vec3(.08f, 0, -.34f), kWhite);
            gull = add(all, std::move(p), 150); }
        { NyPart p; Mesh& m = p.of(S::Plaster); const Vec3 a(.04f, 0, .09f), b(.04f, 0, -.08f), c(.34f, .06f, -.03f), d(.34f, .06f, .10f),
            e(.68f, 0, -.12f); for (float s : { 1.0f, -1.0f }) { facing(m, kUp * s, a, b, c, d, Vec3(.40f, .42f, .44f));
            tri(m, kUp * s, d, c, e, Vec3(.16f, .17f, .18f)); } wing = add(all, std::move(p), 110); }
        const Vec3 fur[3] = { { .50f, .33f, .16f }, { .07f, .065f, .065f }, { .60f, .56f, .48f } };
        for (int i = 0; i < 3; ++i) {
            const float s = i == 1 ? 1.15f : i == 2 ? .7f : 1.0f;
            dog[i] = add(all, dogBody(fur[i], s), 90);
            NyPart p;                                                           // a pair of legs, hung from the back
            for (float x : { -.08f, .08f }) rod(p.of(S::Plaster), Vec3(x, 0, 0) * s, Vec3(x, -.42f, .03f) * s, .042f * s, .025f * s, fur[i] * .9f, 5);
            paws[i] = add(all, std::move(p), 70);
        }
    }

    // One who runs at `v` metres a second along yaw; the legs keep their own time.
    void runner(int body, int legs, const Vec3& p, float yaw, float v, double t, double phase) {
        const float step = wave(t, .72, phase), reach = std::min(.75f, .14f * v);
        const Mat4 at = nykit::pose(p + kUp * (.035f * step * step), yaw, -.02f * v);
        put(body, at);
        for (float s : { -1.0f, 1.0f }) put(legs, nykit::pose(Vec3(s * .09f, .9f, 0), 0, s * reach * step) * at);
    }

    void pose(std::vector<NyModel>& all, double t, float hour) override {
        to = &all;
        for (int i = jets; i <= paws[2]; ++i) all[(size_t)i].at.clear();
        // ---- water, turned off for the night ----
        if (hour > 6.5f && hour < 23.5f) {
            for (int i = 0; i < 3; ++i) put(jets, stretched(Vec3(kGlobeX, .76f, kGlobeZ), TWO_PI * (float)i / 24, 4.2f + 2.6f * wave(t, 7, i / 3.0)));
            put(spout, stretched(Vec3(kGlobeX, kBasinY, kGlobeZ), 0, 7.5f + 2.0f * wave(t, 11)));
            for (int i = 0; i < kPools; ++i) put(row, stretched(Vec3(kGlobeX, .44f, poolZ(i)), 0, 1.6f + .8f * wave(t, 5, -.2 * i)));
        }
        // ---- the lake ----
        for (int i = 0; i < 3; ++i) {
            const Vec3 c = i < 2 ? Vec3(kHeronX, 0, kHeronZ) : Vec3(3376, 0, 1077);
            const float rx = i < 2 ? 21.0f : 10.0f, rz = i < 2 ? 15.0f : 15.0f, th = TWO_PI * (i < 2 ? turns(t, 118, .5 * i) : 1 - turns(t, 88)),
                d = i < 2 ? 1.0f : -1.0f;
            const Vec3 v(d * rx * std::cos(th), 0, -d * rz * std::sin(th));
            const float s = TWO_PI * turns(t, 2.5, .3 * i);
            const Mat4 at = nykit::pose(c + Vec3(rx * std::sin(th), kLakeY + .03f + .008f * std::sin(s), rz * std::cos(th)), std::atan2(v.x, v.z),
                .012f * std::sin(s));
            put(boat[i], at);
            for (float e : { 0.0f, PI })
                put(oar, nykit::pose(Vec3(e > 0 ? -.60f : .60f, .52f, .32f), e + (e > 0 ? 1.0f : -1.0f) * .55f * std::sin(s), 0,
                    -.16f * std::max(0.0f, std::cos(s))) * at);
        }
        {
            const float th = TWO_PI * turns(t, 80);
            put(swanny, nykit::pose(Vec3(3435 + 5.5f * std::sin(th), kLakeY - .12f, 1080 + 12 * std::cos(th)), std::atan2(5.5f * std::cos(th),
                -12 * std::sin(th))));
        }
        for (int i = 0; i < 7; ++i) {                                           // a mother and four, a pair apart
            const bool brood = i < 5;
            const Vec3 c = brood ? Vec3(3392, kLakeY, 1108) : Vec3(3352, kLakeY, 1052);
            const float th = TWO_PI * turns(t, brood ? 60 : 44, brood ? -.045 * i : .08 * i);
            put(brood ? (i ? chick : hen) : i == 5 ? drake : hen, nykit::pose(c + Vec3(2.6f * std::sin(th), .006f * wave(t, 1.9, .31 * i),
                1.9f * std::cos(th)), th + HALF_PI));
        }
        for (int i = 0; i < 2; ++i) { const float th = TWO_PI * turns(t, 95, .05 * i);
            put(swan, nykit::pose(Vec3(3396 + 5 * std::sin(th), kLakeY, 1053 + 3 * std::cos(th)), std::atan2(5 * std::cos(th), -3 * std::sin(th)))); }
        // ---- the carousel: ninety seconds round, half a minute at rest ----
        {
            const float ride = 90, ease = 10, s = (float)std::fmod(t, 122.0), q = std::min(s, ride), top = 6 * TWO_PI / (ride - ease);
            const float a = q < ease ? .5f * top * q * q / ease : q > ride - ease ? 6 * TWO_PI - .5f * top * sq(ride - q) / ease : top * (q - .5f * ease);
            const Vec3 c(kRideX, 0, kRideZ);
            put(platform, nykit::pose(c + kUp * (kRideY - .01f), a));
            for (int i = 0; i < 14; ++i) {
                const bool outer = i < 9;
                const float at = TWO_PI * (outer ? (float)i / 9 : ((float)i + .5f) / 5) + a,
                    up = (outer ? .20f : .16f) * std::sin(4 * a + PI * (float)i * .8f) + .30f;
                put(coat[i % 3], nykit::pose(c + heading(at) * (outer ? 5.3f : 3.3f) + kUp * (kRideY + up), at + HALF_PI));
            }
        }
        // ---- the meadow: kites on their strings, an aeroplane the size of a cat ----
        for (int i = 0; i < 4; ++i) {
            const Vec3 hand(kKiteX - 24 + 15.0f * (float)i, 1.72f, kKiteZ + (i & 1 ? 8.0f : -9.0f));
            const Vec3 k = hand + Vec3(15 + 3.2f * wave(t, 9.1, .23 * i), 24 + 4.0f * (float)(i % 3) + 1.8f * wave(t, 5.3, .4 * i),
                11 + 3.6f * wave(t, 12.7, .17 * i)), d = k - hand;
            const float len = length(d), flat = lengthXZ(d);
            put(kites[i], nykit::pose(k, std::atan2(-d.x, -d.z) + .25f * wave(t, 3.1, .3 * i), .45f, .22f * wave(t, 2.3, .6 * i)));
            Mat4 m = nykit::pose(hand, std::atan2(d.x, d.z), std::atan2(d.y, flat));
            for (int k_ = 0; k_ < 3; ++k_) m.m[2][k_] *= len;
            put(string, m);
        }
        {
            const float th = TWO_PI * turns(t, 13), r = 26, climb = 3.5f * 2 * std::cos(2 * th) / r;
            put(aero, nykit::pose(Vec3(kKiteX + 2 + r * std::sin(th), 21 + 3.5f * std::sin(2 * th), kKiteZ + r * std::cos(th)), th + HALF_PI,
                std::atan(climb), .55f));
        }
        for (int i = 0; i < 4; ++i) {
            static const float x[4] = { -3.1f, -1.1f, 1.1f, 3.1f }, high[4] = { .60f, .12f, .50f, .34f };
            put(swing, nykit::pose(Vec3(kSwingX + x[i], kSwingY, kSwingZ), 0, high[i] * wave(t, 2.85, .21 * i)));
        }
        // ---- football: everybody drifts to where the ball is, in rounds of his own. Nobody
        // ever stands quite still, so the way he goes is always the way he faces. ----
        auto kick = [](double s) { return Vec3(27 * wave(s, 31) + 6 * wave(s, 11, .3), 0, 14 * wave(s, 23, .2) + 4 * wave(s, 9, .1)); };
        const Vec3 field(kField1X, 0, kFieldZ), at = kick(t);
        put(ball_, nykit::pose(field + at + kUp * (.12f + .30f * sq(wave(t, 2.9))), 0, 3.0f * wave(t, 7)));
        for (int i = 0; i < 9; ++i) {
            const Vec3 home(-26 + 26.0f * (float)(i % 3), 0, -14 + 14.0f * (float)(i / 3));
            const float hand = i % 2 ? 1.0f : -1.0f;
            const double round = 8.6 + .7 * (i % 4);
            auto where = [&](double s) { return home * .72f + kick(s - .5) * .16f + Vec3(5.2f * hand * wave(s, round, .19 * i), 0,
                4.6f * wave(s, round, .19 * i + .25)); };
            const Vec3 p = where(t), v = (where(t + .1) - p) * 10.0f;
            runner(shirt[i & 1], shin[i & 1], field + p, std::atan2(v.x, v.z), length(v), t, .13 * i);
        }
        for (int i = 0; i < 3; ++i) {                                           // and those who run round the lake
            const double u = t / 150 + .31 * i;
            auto where = [&](double s) { const float a = (float)(TWO_PI * (s - std::floor(s)));
                return Vec3(kLakeX, .035f, kLakeZ) + heading(a) * (pathR(a) + .4f - .4f * (float)i); };
            const Vec3 p = where(u), v = where(u + .0008) - p;
            runner(shirt[2], shin[i & 1], p, std::atan2(v.x, v.z), 3.0f, t, .27 * i);
        }
        for (int i = 0; i < 2; ++i) {                                           // to and fro in the half pipe
            const float x = (kPipeFlat + 1.7f) * wave(t, i ? 7.6 : 7.1, .3 * i), y = pipeY(x), g = (pipeY(x + .4f) - pipeY(x - .4f)) / .8f;
            put(skater[i], nykit::pose(Vec3(kPipeX + x, y + .05f, kPipeZ - 6.4f + 3.2f * (float)i), HALF_PI, std::atan(g)));
        }
        // ---- the river: paddlers between two piers, gulls, and the dogs behind their fence ----
        for (int i = 0; i < 3; ++i) {
            const float rx = 13.0f - 3.5f * (float)i, rz = 30.0f - 6.0f * (float)i, th = TWO_PI * turns(t, 74 - 9.0 * i, .29 * i),
                s = wave(t, 1.7, .2 * i);
            const Vec3 c(1872, -.35f, .5f * (kPierZ[0] + kPierZ[1]));
            const Mat4 q = nykit::pose(c + Vec3(rx * std::sin(th), .015f * wave(t, 3.1, .4 * i), rz * std::cos(th)), std::atan2(rx * std::cos(th),
                -rz * std::sin(th)), 0, .05f * s);
            put(canoe[i], q);
            put(paddle, nykit::pose(Vec3(0, .62f, .32f), .28f * wave(t, 1.7, .2 * i + .25), 0, .42f * s) * q);
        }
        for (int i = 0; i < 6; ++i) {
            const Vec3 c(i < 3 ? 1874.0f : 1880.0f, 0, i < 3 ? kPierZ[1] + 8 : kPierZ[3] + 4);
            const float r = 9.0f + 3.0f * (float)(i % 3), th = TWO_PI * turns(t, 11 + 2.3 * (i % 3), .37 * i), flap = .15f + .55f * wave(t, .62,
                .21 * i) * (.5f + .5f * wave(t, 6.1, .3 * i));
            const Mat4 q = nykit::pose(c + Vec3(r * std::sin(th), 8.0f + 1.6f * (float)(i % 3) + 1.1f * wave(t, 8.3, .2 * i), r * std::cos(th)),
                th + HALF_PI, .06f, .35f);
            put(gull, q);
            put(wing, nykit::pose(Vec3(), 0, 0, -flap) * q);
            Mat4 left = nykit::pose(Vec3(), PI, 0, -flap);                      // the same wing turned about: its hollow side is drawn too
            put(wing, left * q);
        }
        for (int i = 0; i < 3; ++i) {
            const float s = i == 1 ? 1.15f : i == 2 ? .7f : 1.0f;
            auto where = [&](double q) { return Vec3(kDogX + 11 * wave(q, 10.4, -.03 * i) + 1.3f * wave(q, 3.4, .3 * i), .02f,
                kDogZ + 12 * wave(q, 10.4, .25 - .03 * i)); };
            const Vec3 p = where(t), v = (where(t + .08) - p) * 12.5f;
            const float run = std::min(1.0f, .13f * length(v)), beat = wave(t, .70, .3 * i);
            const Mat4 q = nykit::pose(p + kUp * (.07f * run * beat * beat), std::atan2(v.x, v.z), .07f * run * beat);
            put(dog[i], q);
            put(paws[i], nykit::pose(Vec3(0, .44f, .22f) * s, 0, .45f * run * beat) * q);
            put(paws[i], nykit::pose(Vec3(0, .44f, -.24f) * s, 0, -.45f * run * beat) * q);
        }
    }
};
}
} // namespace qpark

std::unique_ptr<Ride> parkRides() { return std::make_unique<qpark::ParkRide>(); }
}} // namespace pm::queenspart
