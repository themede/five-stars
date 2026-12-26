// QueensAirRides.cpp - everything that moves at Marsh Point: the aeroplanes with
// their wheels, propellers and spoilers, the ground crew that meets each of them,
// passengers on foot, the radar and the windsock.
#include "QueensAir.h"

namespace pm { namespace queenspart {
namespace air { namespace {
const Vec3 kSuit(.66f, .28f, .04f);

Mat4 basis(const Vec3& x, const Vec3& y, const Vec3& z, const Vec3& o) {
    Mat4 m;
    const Vec3 r[4] = { x, y, z, o };
    for (int i = 0; i < 4; ++i) { m.m[i][0] = r[i].x; m.m[i][1] = r[i].y; m.m[i][2] = r[i].z; }
    return m;
}
Mat4 aboutX(float a, const Vec3& o) { return basis(Vec3(1, 0, 0), Vec3(0, std::cos(a), std::sin(a)), Vec3(0, -std::sin(a), std::cos(a)), o); }
Mat4 aboutZ(float a, const Vec3& o) { return basis(Vec3(std::cos(a), std::sin(a), 0), Vec3(-std::sin(a), std::cos(a), 0), Vec3(0, 0, 1), o); }
// How a leg hangs when `f` of it is folded: the nose leg goes forward, the others in under the belly.
Mat4 leg(AirKind k, int i, float f) {
    const float q = f * HALF_PI;
    return i == 0 ? aboutX(-q, hinge(k, 0)) : aboutZ(i == 1 ? q : -q, hinge(k, i));
}
void spoiler(NyPart& p) {                                            // hinged at its front edge
    block(p.of(NySkin::Enamel), Vec3(0, .02f, -.42f), Vec3(1.7f, 0, 0), Vec3(0, .025f, 0), Vec3(0, 0, .42f), kWhite * .75f);
    facing(p.of(NySkin::Metal), -kUp, Vec3(-1.6f, -.012f, -.8f), Vec3(1.6f, -.012f, -.8f), Vec3(1.6f, -.012f, -.05f), Vec3(-1.6f, -.012f, -.05f),
        Vec3(.45f, .06f, .04f));
}
// A traveller without legs, and a leg by itself, hinged at the hip.
void person(NyPart& p, const Vec3& coat, const Vec3& skin, const Vec3& hair, bool bag) {
    SimpleMeshData& m = p.of(NySkin::Plaster);
    lathe(m, Vec3(), { { .15f, .80f }, { .17f, .98f }, { .20f, 1.30f }, { .12f, 1.46f }, { .055f, 1.50f }, { .05f, 1.56f } }, coat, 8);
    ball(m, Vec3(0, 1.64f, .01f), Vec3(.085f, .115f, .10f), skin, 5, 8);
    ball(m, Vec3(0, 1.68f, -.015f), Vec3(.093f, .10f, .10f), hair, 4, 8);
    for (float e : { -1.0f, 1.0f }) { rod(m, Vec3(e * .19f, 1.38f, 0), Vec3(e * .25f, 1.08f, .02f), .055f, .045f, coat, 6);
        rod(m, Vec3(e * .25f, 1.08f, .02f), Vec3(e * .23f, .84f, .10f), .042f, .034f, coat * .95f, 6); }
    if (bag) { block(m, Vec3(.34f, .42f, -.18f), Vec3(.10f, 0, 0), Vec3(0, .28f, 0), Vec3(0, 0, .18f), coat * .45f + Vec3(.03f, .03f, .04f));
        beam(p.of(NySkin::Enamel), Vec3(.34f, .70f, -.18f), Vec3(.24f, .86f, .08f), .012f, kWhite); }
}
void limb(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Plaster);
    rod(m, Vec3(0, .02f, 0), Vec3(0, -.44f, .02f), .085f, .06f, Vec3(.09f, .10f, .13f), 6);
    rod(m, Vec3(0, -.44f, .02f), Vec3(0, -.84f, -.02f), .058f, .045f, Vec3(.09f, .10f, .13f), 6);
    block(m, Vec3(0, -.86f, .04f), Vec3(.045f, 0, 0), Vec3(0, .04f, 0), Vec3(0, 0, .12f), Vec3(.05f, .04f, .035f));
}
void wand(NyPart& p) {                                               // an arm held out to its side, a lit wand in the hand
    rod(p.of(NySkin::Plaster), Vec3(), Vec3(0, .52f, 0), .055f, .04f, kSuit, 6);
    rod(p.glow, Vec3(0, .52f, 0), Vec3(0, .98f, 0), .03f, .03f, Vec3(1.0f, .25f, .05f), 6);
}
void sock(NyPart& p) {                                               // five rings of cloth, streaming along +z
    SimpleMeshData& m = p.of(NySkin::Plaster);
    for (int i = 0; i < 5; ++i) {
        const float r0 = .46f - .05f * (float)i, z = .72f * (float)i, y0 = -.030f * (float)(i * i), y1 = -.030f * (float)((i + 1) * (i + 1));
        const Vec3 c = i & 1 ? kWhite : Vec3(.70f, .22f, .03f);
        spindle(m, Vec3(), { { z, r0, y0 }, { z + .72f, r0 - .05f, y1 } }, 10, [&](float, float) { return c; });
        spindle(m, Vec3(), { { z + .72f, r0 - .06f, y1 }, { z, r0 - .01f, y0 } }, 10, [&](float, float) { return c * .6f; });
    }
}
void antenna(NyPart& p) {                                            // a curved lattice sail on a turntable, its horn out in front
    SimpleMeshData& m = p.of(NySkin::Metal);
    const Vec3 red(.55f, .12f, .05f);
    auto at = [](float u, float v) { return Vec3(4.2f * u, 1.9f + 1.25f * v, -.2f - 1.0f * (1 - u * u) + .25f * v * v); };
    for (int i = 0; i <= 12; ++i) for (int j = 0; j < 4; ++j) { const float u = -1 + (float)i / 6;
        beam(m, at(u, -1 + .5f * (float)j), at(u, -.5f + .5f * (float)j), .035f, red); }
    for (int j = 0; j < 9; ++j) for (int i = 0; i < 12; ++i) { const float v = -1 + .25f * (float)j;
        beam(m, at(-1 + (float)i / 6, v), at(-1 + (float)(i + 1) / 6, v), j % 4 ? .018f : .045f, j % 4 ? kWhite : red); }
    rod(m, Vec3(), Vec3(0, .9f, 0), .55f, .45f, kWhite, 12);
    for (float e : { -1.0f, 1.0f }) { beam(m, Vec3(e * .4f, .8f, 0), at(e * .55f, -.6f), .05f, kWhite);
        beam(m, Vec3(e * .3f, .8f, .2f), Vec3(0, 1.75f, 2.4f), .045f, kWhite); }
    block(m, Vec3(0, 1.85f, 2.4f), Vec3(.22f, 0, 0), Vec3(0, .3f, 0), Vec3(0, 0, .2f), red);
}
float ease(double t, double from, double len) { return smootherstep01((float)((t - from) / len)); }

struct Planes : Ride {
    int frame[kPlanes] = {}, legs[3][3] = {}, prop[3] = {}, flap = 0, flash = 0, tail = 0, walker[4] = {}, limbs = 0, wands = 0;
    int pusher = 0, steps[2] = {}, puller = 0, wagon[2] = {}, radar = 0, wind = 0, beam_ = 0;
    int add(std::vector<NyModel>& all, NyPart p, float range) {
        p.range = range;
        all.push_back({});
        all.back().part = std::move(p);
        m_mine.push_back((int)all.size() - 1);
        return (int)all.size() - 1;
    }
    std::vector<int> m_mine;

    void models(std::vector<NyModel>& all) override {
        auto one = [&](float range, const std::function<void(NyPart&)>& make) { NyPart p; make(p); return add(all, std::move(p), range); };
        for (int i = 0; i < kPlanes; ++i) {
            const AirKind k = plane(0, i).kind;
            frame[i] = one(0, [&](NyPart& p) { airframe(p, k, liveryOf(i)); });
        }
        for (int k = 0; k < 3; ++k) for (int i = 0; i < 3; ++i) legs[k][i] = one(900, [&](NyPart& p) { wheels(p, (AirKind)k, i); });
        const AirKind turns[3] = { AirKind::Prop, AirKind::Light, AirKind::Airship };
        for (int k = 0; k < 3; ++k) prop[k] = one(700, [&](NyPart& p) { propeller(p, turns[k]); });
        flap = one(500, spoiler);
        flash = one(0, [](NyPart& p) { ball(p.glow, Vec3(), Vec3(.13f, .13f, .13f), Vec3(1, 1, 1), 3, 6); });
        tail = one(0, [](NyPart& p) { ball(p.glow, Vec3(), Vec3(.15f, .12f, .15f), Vec3(1, .08f, .05f), 3, 6); });
        static const Vec3 coat[4] = { { .10f, .14f, .24f }, { .46f, .10f, .08f }, { .52f, .46f, .34f }, { .14f, .26f, .20f } },
            skin[4] = { { .52f, .34f, .25f }, { .24f, .14f, .09f }, { .58f, .40f, .30f }, { .38f, .24f, .16f } }, hair[4] = { { .05f, .035f, .03f },
            { .03f, .03f, .03f }, { .32f, .20f, .09f }, { .40f, .39f, .37f } };
        for (int i = 0; i < 4; ++i) walker[i] = one(130, [&](NyPart& p) { person(p, i == 3 ? kSuit : coat[i], skin[i], hair[i], i != 3); });
        limbs = one(110, limb);
        wands = one(180, wand);
        pusher = one(320, tug);
        for (int i = 0; i < 2; ++i) steps[i] = one(320, [&](NyPart& p) { stairsTruck(p, shapeOf(i ? AirKind::Prop : AirKind::Jet).doorY); });
        puller = one(260, tractor);
        for (int i = 0; i < 2; ++i) wagon[i] = one(260, [&](NyPart& p) { cart(p, 771u + 40u * (uint32_t)i); });
        radar = one(700, antenna);
        wind = one(500, sock);
        beam_ = one(0, [](NyPart& p) {                               // the airfield's own beacon, a lamp with two faces
            facing(p.glow, Vec3(0, 0, 1), Vec3(-.32f, -.3f, .3f), Vec3(.32f, -.3f, .3f), Vec3(.32f, .3f, .3f), Vec3(-.32f, .3f, .3f),
                Vec3(1, 1, .92f));
            facing(p.glow, Vec3(0, 0, -1), Vec3(-.32f, -.3f, -.3f), Vec3(.32f, -.3f, -.3f), Vec3(.32f, .3f, -.3f), Vec3(-.32f, .3f, -.3f),
                Vec3(.1f, 1, .35f));
            for (float e : { -1.0f, 1.0f }) facing(p.of(NySkin::Metal), Vec3(e, 0, 0), Vec3(e * .32f, -.3f, -.3f), Vec3(e * .32f, -.3f, .3f),
                Vec3(e * .32f, .3f, .3f), Vec3(e * .32f, .3f, -.3f), kWhite * .6f);
        });
    }

    // Somebody `s` metres along a way, his feet at y; legs swing with the ground covered.
    void walk(std::vector<NyModel>& all, int who, const Vec3& at, float yaw, float s) {
        const Mat4 m = nykit::pose(at, yaw);
        all[(size_t)walker[who]].at.push_back(m);
        for (float e : { -1.0f, 1.0f }) all[(size_t)limbs].at.push_back(aboutX(e * .42f * std::sin(s * 4.4f), Vec3(e * .09f, .86f, 0)) * m);
    }
    // The door its passengers use.
    static float gateOf(int i) { return standOf(i) < 2 ? kWalkX[0] : standOf(i) < 4 ? .5f * (kStandX[2] + kStandX[3]) : kWalkX[1]; }
    // When the train may leave the belt: it crosses the way of ten who walk off and of ten who
    // walk on, by their door and beside the stand, and waits till it can do so between them.
    static float trainGoes(int i, float xs, float stay, float belt, float len, const Run& run, float soonest) {
        static float kept[kLiners] = {};
        if (kept[i] > 0) return kept[i];
        const float gate = gateOf(i), turn = xs + shapeOf(plane(0, i).kind).radius + 7.52f, turnX = kBeltX + (xs < kBeltX ? 3.2f : -3.2f);
        const float whole = 9.3f + std::fabs(turn - gate) + kNoseZ + shapeOf(plane(0, i).kind).nose - shapeOf(plane(0, i).kind).doorZ - 1821.7f + 7,
            on = stay - 24 - whole / 1.35f - 12;
        float walk_[2], train[2];
        int n = 0;
        if ((gate - turnX) * (gate - xs + 5) < 0) { walk_[n] = 7.5f; train[n++] = len - 23.6f - std::fabs(gate - xs + 5); }
        if (gate < xs - 5) { walk_[n] = 9.3f + xs - 5 - gate; train[n++] = len - 23.6f; }
        auto when = [&](float d) { float a = 0, b = run.time(); for (int k = 0; k < 20;
            ++k) (run.at(.5f * (a + b)) < d - belt ? a : b) = .5f * (a + b); return b; };
        for (float t = soonest; ; t += .5f) {
            bool clear = true;
            for (int k = 0; k < n; ++k) {
                const float in = t + when(train[k] - 2) - 1, out = t + when(train[k] + 11.5f) + 1, off = 17 + (whole - walk_[k]) / 1.35f,
                    back = on + walk_[k] / 1.35f;
                clear = clear && (out < off || in > off + 12) && (out < back || in > back + 12);
            }
            if (clear || t > stay) return kept[i] = t;
        }
    }
    void crew(std::vector<NyModel>& all, double seconds, int i) {
        const PlaneAt a = plane(seconds, i);
        const Turn t = turnOf(seconds, i);
        const Shape& s = shapeOf(a.kind);
        const float xs = kStandX[standOf(i)], zs = kNoseZ + s.nose, door = zs - s.doorZ;
        const bool here = t.since > 0 && t.left > 0;

        // The tug: waits by the wall, comes round to the nose, pushes, backs off and goes home the way it came.
        const double pushed = -t.left - pushSeconds(i);              // seconds since the pushing was over
        const float reach = 4.45f;
        Vec3 at(xs + 6.5f, 0, 1824.4f);
        float yaw = 0;
        if (t.left > -pushSeconds(i) - 3 && t.left < 14) {
            const float nose = s.noseLeg + reach;
            const Vec3 hold = Vec3(xs, 0, zs - nose);
            if (t.left > 0) {
                const float u = ease(-t.left, -13, 9);
                at = Vec3(lerpf(at.x, hold.x, smootherstep01(u * 1.25f)), 0, lerpf(at.z, hold.z, u));
                yaw = -.55f * std::sin(PI * u) * (1 - u);
            } else { at = a.pos + heading(a.yaw) * nose; at.y = 0; yaw = a.yaw + PI; }
        } else if (pushed >= 0 && pushed < 60) {
            const Vec3 from(xs - kTugPush + s.noseLeg + reach, 0, kTaxiZ);
            const Way home({ from, Vec3(std::max(xs + 6.5f, from.x + 9.0f), 0, kTaxiZ), Vec3(xs + 6.5f, 0, 1824.4f) }, { 7.5f });
            const Run run(0, 5, 0, .9f, home.len());
            float bend;
            at = home.at(run.at((float)pushed - 3), yaw, bend);
            yaw += PI;
        }
        all[(size_t)pusher].at.push_back(nykit::pose(at, yaw));

        // Somebody with two wands, till the nose stops.
        if (a.phase == AirPhase::TaxiIn || (here && t.since < 6)) {
            const Mat4 m = nykit::pose(Vec3(xs, 0, 1822.4f), 0);
            const float going = 1 - smoothstep01((float)(t.since + 3) / 2), swing = going * std::sin((float)std::fmod(seconds, 60.0) * TWO_PI * .8f),
                up = lerpf(.35f, 1.0f, going);
            all[(size_t)walker[3]].at.push_back(m);
            for (float e : { -1.0f, 1.0f }) {
                all[(size_t)limbs].at.push_back(aboutX(0, Vec3(e * .10f, .86f, 0)) * m);
                all[(size_t)wands].at.push_back(aboutZ(-e * up * (.75f + .45f * swing), Vec3(e * .20f, 1.38f, 0)) * m);
            }
        }
        if (a.kind == AirKind::Business) return;

        // Steps to the door on its left, which is east here.
        const float to = xs + s.radius + 1.02f, away = to + 13.0f, near_ = ease(t.since, 7, 8) * (1 - ease(-t.left, -22, 8));
        all[(size_t)steps[a.kind == AirKind::Prop]].at.push_back(nykit::pose(Vec3(lerpf(away, to, here ? near_ : 0), 0, door), -HALF_PI));

        // Baggage: from beside the stand to the building, to the hold, and back where it waits.
        const float side = xs < kBeltX ? 1.0f : -1.0f, turnX = kBeltX + 3.2f * side;
        const Way round({ Vec3(xs - 12, 0, 1836), Vec3(xs - 12, 0, 1816.4f), Vec3(turnX, 0, 1816.4f), Vec3(turnX, 0, 1819.9f),
            Vec3(xs - 5, 0, 1819.9f), Vec3(xs - 5, 0, 1838.4f), Vec3(xs - 12, 0, 1838.4f), Vec3(xs - 12, 0, 1836) }, { 3, 1.7f, 1.7f, 3, 3, 2 });
        const float lead = 9.0f, belt = 16.6f + std::fabs(turnX - xs + 12) - 1.0f, hold = round.len() - 11.0f;
        const Run a0(0, 5.5f, 0, .8f, belt - lead), a1(0, 5.5f, 0, .8f, hold - belt), a2(0, 3, 0, .8f, round.len() + lead - hold);
        const float t0 = 4, t1 = trainGoes(i, xs, (float)(t.since + t.left), belt, round.len(), a1, t0 + a0.time() + 9),
            t2 = std::max(t1 + a1.time() + 14, (float)(t.since + t.left) - 44);
        const float q = here ? (float)t.since : 0;
        const float d = lead + a0.at(q - t0) + a1.at(q - t1) + a2.at(q - t2);
        for (int j = 0; j < 4; ++j) {
            float y2, bend, e = d - 2.95f * (float)j;
            if (e > round.len()) e -= round.len();
            if (e < 0) e += round.len();
            const Vec3 p = round.at(e, y2, bend);
            all[(size_t)(j == 0 ? puller : wagon[j & 1])].at.push_back(nykit::pose(p, y2));
        }

        // Ten off and ten on, in file, between the gate and the steps.
        if (!here) return;
        const float gate = gateOf(i), foot = to + 4.9f, turn = foot + 1.6f;
        const Way path({ Vec3(gate, 0, kWallZ + .4f), Vec3(gate, 0, 1821.7f), Vec3(turn, 0, 1821.7f), Vec3(turn, 0, door), Vec3(to - .5f, 0, door) },
            { std::min(1.2f, .45f * std::fabs(turn - gate)), std::min(1.2f, .45f * std::fabs(turn - gate)), 1.0f });
        const float whole = path.len(), on = (float)(t.since + t.left) - 24 - whole / 1.35f - 12;
        for (int j = 0; j < 20; ++j) {
            const bool off = j < 10;
            const float w = (float)t.since - (off ? 17.0f : on) - 1.25f * (float)(j % 10) - .12f * std::sin((float)(j * 7)), g = 1.35f * w;
            if (g < 0 || g > whole) continue;
            float y2, bend;
            const float at_ = off ? whole - g : g;
            Vec3 p = path.at(at_, y2, bend);
            const float steps_ = whole - at_;                        // metres from the door; the flight is from 1.1 to 5.4
            p.y = s.doorY * saturate((5.4f - steps_) / 4.3f);
            p += cross(kUp, heading(off ? y2 + PI : y2)) * (.38f * smoothstep01((steps_ - 5.6f) / 2));      // keep to the right
            walk(all, j % 3, p, off ? y2 + PI : y2, g);
        }
    }

    void pose(std::vector<NyModel>& all, double seconds, float) override {
        for (int i : m_mine) all[(size_t)i].at.clear();
        const float blink = (float)std::fmod(seconds, 1.2);
        for (int i = 0; i < kPlanes; ++i) {
            const PlaneAt a = plane(seconds, i);
            if (!a.there) continue;
            const Mat4 m = nykit::pose(a.pos, a.yaw, a.pitch, a.roll);
            const Shape& s = shapeOf(a.kind);
            all[(size_t)frame[i]].at.push_back(m);
            if (i < kLiners) for (int j = 0; j < 3; ++j) all[(size_t)legs[(int)a.kind][j]].at.push_back(leg(a.kind, j, 1 - a.gear) * m);
            Vec3 hub[2];
            const int n = engines(a.kind, hub), which = a.kind == AirKind::Prop ? 0 : a.kind == AirKind::Light ? 1 : 2;
            for (int j = 0; j < n; ++j) all[(size_t)prop[which]].at.push_back(aboutZ(-a.spin + 1.1f * (float)j, hub[j]) * m);
            if (a.kind == AirKind::Jet) for (float e : { -1.0f, 1.0f }) all[(size_t)flap].at.push_back(aboutX(a.brake * .95f,
                Vec3()) * (aboutZ(e * .097f, Vec3(e * 7.6f, 2.84f, -.75f)) * m));
            // White at the wing tips twice, red above and below once.
            if (a.power < .05f) continue;
            const bool ship = a.kind == AirKind::Airship;
            if (blink < .06f || (blink > .18f && blink < .24f)) for (float e : { -1.0f,
                1.0f }) all[(size_t)flash].at.push_back(nykit::pose(Vec3(e * (.5f * s.span + .12f),
                ship ? 0 : s.axle + (a.kind == AirKind::Jet ? .3f : a.kind == AirKind::Prop ? 1.6f : 0), ship ? 0 : -1.4f), 0) * m);
            if (blink > .6f && blink < .72f) {
                all[(size_t)tail].at.push_back(nykit::pose(Vec3(0, s.axle + s.radius + .06f, a.kind == AirKind::Light ? -.6f : 1.0f), 0) * m);
                all[(size_t)tail].at.push_back(nykit::pose(Vec3(0, ship ? -8.95f : s.axle - s.radius - .06f, 2.0f), 0) * m);
            }
        }
        for (int i = 0; i < kLiners; ++i) crew(all, seconds, i);
        all[(size_t)radar].at.push_back(nykit::pose(Vec3(kRadarX, kRadarY, kRadarZ), (float)std::fmod(seconds * TWO_PI / 5.0, TWO_PI)));
        all[(size_t)beam_].at.push_back(nykit::pose(Vec3(kTowerX, kCabY + 6.0f, kTowerZ), (float)std::fmod(seconds * TWO_PI / 6.0, TWO_PI)));
        // The wind is out of the west, and never quite steady.
        const float w = (float)std::fmod(seconds, 200.0) * TWO_PI / 200.0f;
        all[(size_t)wind].at.push_back(nykit::pose(Vec3(kSockX, kSockY, kSockZ), HALF_PI + .20f * std::sin(9 * w) + .09f * std::sin(37 * w),
            -.16f + .10f * std::sin(23 * w) + .04f * std::sin(61 * w)));
    }
    static constexpr float kTugPush = 30.0f;
};
}} // namespace air
std::unique_ptr<Ride> planes() { return std::make_unique<air::Planes>(); }
}} // namespace pm::queenspart
