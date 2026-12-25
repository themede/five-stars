// =============================================================================
//  wet_people.cpp - do people and the street's water know about each other?
//
//  A shoe in a puddle at a walk, a jog and a sprint; how long clothes take to
//  get wet and to dry; the way round deep water and through a gutter; a car's
//  fan; an awning; a fall. And the other half: on a dry day nobody does
//  anything they did not do before, to the last bit.
//
//  Build (from the repo root, inside a VS x64 developer prompt):
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /I%VULKAN_SDK%\Include tests\wet_people.cpp ^
//       src\game\Crowd.cpp src\touch\BodyContact.cpp src\touch\Brush.cpp src\touch\Fist.cpp src\body\HitReact.cpp src\anim\BodyPlan.cpp src\touch\Underfoot.cpp src\touch\BodyShape.cpp src\body\BodyTypes.cpp src\game\CarContact.cpp src\game\Character.cpp ^
//       src\game\Physique.cpp src\anim\Locomotion.cpp src\anim\Skeleton.cpp ^
//       src\anim\Knockdown.cpp src\anim\Melee.cpp ^
//       src\game\Pedestrian.cpp src\world\Sidewalks.cpp src\world\Roads.cpp ^
//       src\damage\Wound.cpp src\world\Ground.cpp src\world\Water.cpp src\world\StreetWater.cpp ^
//       /Fobuild\tobj\ /Fe:build\wet_people.exe
// =============================================================================
#include <cmath>
#include <cstdio>
#include <cstring>
#include "../src/game/Crowd.h"
#include "../src/world/Roads.h"
#include "../src/world/Sidewalks.h"
#include "../src/world/StreetWater.h"
#include "../src/world/Ground.h"
using namespace pm;

static int g_fail = 0;
static void check(bool ok, const char* what, double got) {
    std::printf("  %s  %-66s %.4f\n", ok ? "ok  " : "FAIL", what, got);
    if (!ok) ++g_fail;
}

// A world whose water is a formula, for the steering; and one with the real field.
struct Pond { float x = 0, z = 0, r = 1.0f, mm = 30.0f; bool gutter = false; int pushes = 0; };
static float pondDepth(void* u, float x, float z) {
    const Pond& p = *(Pond*)u;
    if (p.gutter) return p.mm * saturate((0.45f - std::fabs(z - p.z)) / 0.15f);
    const float d = std::sqrt(sq(x - p.x) + sq(z - p.z));
    return p.mm * saturate((p.r - d) / 0.25f);
}
static float pondPush(void* u, const Vec3&, const Vec3&, const Vec3&, float, WaterHitKind, int) { ++((Pond*)u)->pushes; return 0.0f; }
static RainWorld pondWorld(Pond& p, float rain = 0.0f) {
    RainWorld w;
    w.on = true; w.rainMMH = rain; w.user = &p; w.depthFn = pondDepth; w.pushFn = pondPush;
    return w;
}
static float streetDepth(void* u, float x, float z) { return ((StreetWater*)u)->depthMM(x, z); }
static float streetPush(void* u, const Vec3& a, const Vec3& b, const Vec3& v, float w, WaterHitKind k, int who) { return ((StreetWater*)u)->push(a, b, v, w, k, who); }
static RainWorld streetWorld(StreetWater& s, float rain) {
    RainWorld w;
    w.on = true; w.rainMMH = rain; w.user = &s; w.depthFn = streetDepth; w.pushFn = streetPush; w.hits = &s.hits();
    return w;
}

static void frame(Crowd& c, Character& hero, float dt, const Vec3& heroAt = Vec3(400, 0, 400)) {
    hero.teleport(heroAt);
    c.think(dt, heroAt, 0.3f);
    c.resolve(hero, 0.3f, dt);
    c.animate(dt);
    c.touch(dt);
}

// ------------------------------------------------------------------- a step
static void steps() {
    std::printf("a shoe in a puddle\n");
    float litres[3] = {}, shoe[3] = {}, measured[3] = {}, told[3] = {};
    for (int gait = 0; gait < 3; ++gait) {
        StreetWater s;
        s.init(nullptr, nullptr);
        s.update(1.0f / 60.0f, Vec3(), 0.0f, 15.0f, 0.0f);
        s.setFill(1.0f);
        RainWorld w = streetWorld(s, 0.0f);
        HumanRig rig; rig.build();
        Character c; c.init(Vec3(0, 0, -30), 0.0f); c.applyPhysique(Physique());
        Locomotion l; l.init(&rig); l.reset(c.state());
        Pose pose; pose.init(rig.skel);
        const float dt = 1.0f / 120.0f;
        int n = 0, wetSteps = 0, hits = 0;
        Vec3 last[2], vel[2][8];
        float asked = 0.0f;
        for (int f = 0; f < 120 * 12 && c.state().pos.z < 34.0f; ++f) {
            s.update(dt, c.state().pos, 0.0f, 15.0f, 0.0f);
            w.eye = c.state().pos;
            c.update(Vec3(0, 0, 1), gait, dt);
            l.update(c.state(), dt, pose);
            for (int k = 0; k < 2; ++k) {
                const Vec3 p = pose.worldPos[rig.foot[k]];
                for (int q = 7; q > 0; --q) vel[k][q] = vel[k][q - 1];
                vel[k][0] = (p - last[k]) * (1.0f / dt);
                last[k] = p;
            }
            Locomotion::Footstep st;
            while (l.consumeFootstep(st)) {
                WetBody wet;
                const FootWet r = footInWater(&w, st.pos, 0.0f, c.state().velocity, 7, &wet);
                if (f < 240) continue;                      // up to speed first
                ++n;
                if (r.mm > 5.0f) { ++wetSteps; shoe[gait] += wet.at(WetZone::Shins); }
                // What the ankle really did just before: the mean over 1/30 s,
                // two frames back, clear of the landing itself.
                Vec3 v;
                for (int q = 2; q < 6; ++q) v += vel[st.side][q] * 0.25f;
                measured[gait] += length(v);
                asked += r.speed;
            }
            for (const WaterHit& h : s.hits()) if (h.kind == WaterHitKind::Foot && h.who == 7) ++hits;
        }
        shoe[gait] /= (float)std::max(wetSteps, 1);
        // The litres are compared on the same spots, each time in still water: along
        // the way above every gait meets puddles of its own.
        StreetWater still;
        still.init(nullptr, nullptr);
        still.update(1.0f / 60.0f, Vec3(), 0.0f, 15.0f, 0.0f);
        still.setFill(1.0f);
        RainWorld w1 = streetWorld(still, 0.0f);
        w1.reach = 60.0f;
        litres[gait] = 0.0f;
        const MoveConfig pace;          // twelve seconds of sprinting ended in a jog
        const Vec3 v(0, 0, gait == 0 ? pace.walkSpeed : gait == 1 ? pace.jogSpeed : pace.sprintSpeed);
        int spots = 0;
        for (float x = -40.0f; x < 40.0f; x += 1.7f) {
            const float z = 3.0f * std::sin(x);
            if (still.depthMM(x, z) < 6.0f) continue;
            ++spots;
            litres[gait] += footInWater(&w1, Vec3(x, 0, z), 0.0f, v, 8, nullptr).litres;
        }
        litres[gait] /= (float)std::max(spots, 1);
        measured[gait] /= (float)std::max(n, 1); told[gait] = asked / (float)std::max(n, 1);
        std::printf("      gait %d: %d steps, %d in water, %d splashes, %.3f l each, shoe %.2f m/s told, ankle %.2f measured\n",
                    gait, n, wetSteps, hits, litres[gait], told[gait], measured[gait]);
        check(wetSteps >= 5 && hits >= wetSteps, "every step in a puddle is a splash", hits);
    }
    check(litres[0] > 0.002f && litres[0] < 0.05f, "a walk is a tap, litres", litres[0]);
    check(litres[1] > 2.0f * litres[0], "a jog throws more than twice that", litres[1] / litres[0]);
    check(litres[2] > 1.6f * litres[1] && litres[2] < 1.0f, "a sprint throws more again", litres[2]);
    check(shoe[2] > 2.0f * shoe[0], "and wets the trouser legs faster", shoe[2] / shoe[0]);
    for (int g = 0; g < 3; ++g)
        check(told[g] > 0.5f * measured[g] && told[g] < 1.7f * measured[g], "the speed told is near what the ankle does", told[g] / measured[g]);

    // A dry patch, or no water at all, is no step in water.
    Pond none; none.x = 90.0f;
    RainWorld w = pondWorld(none);
    WetBody b;
    footInWater(&w, Vec3(), 0.0f, Vec3(0, 0, 5), 0, &b);
    check(b.dry() && none.pushes == 0, "on dry ground nothing is pushed", none.pushes);
    none.x = 0.0f; w.on = false;
    footInWater(&w, Vec3(), 0.0f, Vec3(0, 0, 5), 0, &b);
    check(b.dry() && none.pushes == 0, "nor on a dry day", none.pushes);
}

// ---------------------------------------------------------------- the clothes
static float until(WetBody& b, const WetAir& a, WetZone z, float level, float dt = 1.0f / 30.0f) {
    const bool up = b.at(z) < level;
    float t = 0.0f;
    while (t < 4000.0f && (up ? b.at(z) < level : b.at(z) > level)) { b.update(dt, a); t += dt; }
    return t;
}
static void clothes() {
    std::printf("clothes\n");
    WetAir rain, storm, roof, breeze;
    rain.rainMMH = 13.0f; rain.wind = 6.0f;
    storm.rainMMH = 34.0f; storm.wind = 13.0f;
    roof.roof = true;
    breeze.wind = 6.0f; breeze.airC = 22.0f;
    WetBody a, b, c;
    const float hair = until(a, rain, WetZone::Hair, 0.6f);
    a.reset(); const float sh = until(a, rain, WetZone::Shoulders, 0.6f);
    a.reset(); const float tr = until(a, rain, WetZone::Trunk, 0.6f);
    a.reset(); const float st = until(a, storm, WetZone::Shoulders, 0.6f);
    check(hair < sh && sh < tr, "hair, then shoulders, then the shirt", sh / hair);
    check(sh > 30.0f && sh < 180.0f, "shoulders soaked in rain, s", sh);
    check(st > 8.0f && st < 60.0f, "... and in a storm, s", st);
    check(tr > 1.5f * sh, "the shirt takes longer, s", tr);

    for (int i = 0; i < 30 * 600; ++i) b.update(1.0f / 30.0f, storm);
    check(b.overall() > 0.95f, "ten minutes of storm: wet through", b.overall());
    c = b;
    const float inside = until(b, roof, WetZone::Trunk, 0.05f);
    const float outside = until(c, breeze, WetZone::Trunk, 0.05f);
    check(inside > 240.0f && inside < 1200.0f, "dry again under a roof, s", inside);
    check(outside < 0.6f * inside, "sooner in a warm wind, s", outside);
    check(b.at(WetZone::Shoes) > 0.3f, "with the shoes still wet", b.at(WetZone::Shoes));

    WetBody u, r;
    WetAir held = rain; held.held = 1.0f;
    WetAir under = rain; under.roof = true;
    for (int i = 0; i < 30 * 120; ++i) { u.update(1.0f / 30.0f, held); r.update(1.0f / 30.0f, under); }
    check(u.at(WetZone::Shoulders) < 0.12f && u.at(WetZone::Shins) > 0.12f, "an umbrella keeps the top dry, not the shins", u.at(WetZone::Shoulders));
    check(r.dry(), "a roof keeps all of it dry", r.overall());

    // The same at 15 and 144 frames a second.
    WetBody f0, f1;
    for (int i = 0; i < 15 * 60; ++i) f0.update(1.0f / 15.0f, rain);
    for (int i = 0; i < 144 * 60; ++i) f1.update(1.0f / 144.0f, rain);
    check(std::fabs(f0.overall() - f1.overall()) < 0.01f, "no dependence on the frame rate", f0.overall() - f1.overall());
}

// ----------------------------------------------------------------- the ground
static float stopFrom(float traction, float mm, int gait, float* top = nullptr) {
    Character c; c.init(Vec3(), 0.0f); c.applyPhysique(Physique());
    c.setTraction(traction); c.setWade(mm);
    for (int i = 0; i < 60 * 5; ++i) c.update(Vec3(0, 0, 1), gait, 1.0f / 60.0f);
    if (top) *top = c.state().speed;
    const float z = c.state().pos.z;
    for (int i = 0; i < 60 * 4; ++i) c.update(Vec3(), gait, 1.0f / 60.0f);
    return c.state().pos.z - z;
}
static void grip() {
    std::printf("the ground\n");
    Pond p; RainWorld w = pondWorld(p, 34.0f);
    const float t = 1.0f - 0.18f - 0.12f;        // Weather::traction() with film and puddles full
    w.puddleMM = 2.5f;
    check(std::fabs(shoeGrip(t, &w, 2.5f, Surface::Concrete) - t) < 1e-5f, "in an average puddle: what the weather said, once", shoeGrip(t, &w, 2.5f, Surface::Concrete));
    check(shoeGrip(t, &w, 0.0f, Surface::Concrete) > t + 0.1f, "between the puddles: only the film", shoeGrip(t, &w, 0.0f, Surface::Concrete));
    check(shoeGrip(t, &w, 0.0f, Surface::Stone) < shoeGrip(t, &w, 0.0f, Surface::Concrete), "wet stone is worse than wet concrete", shoeGrip(t, &w, 0.0f, Surface::Stone));
    w.on = false;
    check(shoeGrip(0.83f, &w, 30.0f, Surface::Stone) == 0.83f && shoeGrip(1.0f, nullptr, 30.0f, Surface::Metal) == 1.0f, "a dry day comes back untouched", 1);
    w.on = true; w.airC = -4.0f;
    check(shoeGrip(0.5f, &w, 30.0f, Surface::Stone) == 0.5f, "and so does ice", 0.5);

    float top = 0, topDeep = 0, walk = 0, walkDeep = 0;
    const float dry = stopFrom(1.0f, 0.0f, 2, &top), wet = stopFrom(0.77f, 0.0f, 2), deep = stopFrom(0.65f, 45.0f, 2, &topDeep);
    stopFrom(1.0f, 0.0f, 0, &walk); stopFrom(0.65f, 45.0f, 0, &walkDeep);
    check(wet > 1.08f * dry && wet < 1.7f * dry, "a sprint stops longer on wet stone", wet / dry);
    check(topDeep < 0.88f * top && topDeep > 0.6f * top, "a sprint through 45 mm is slower", topDeep / top);
    check(walkDeep < 0.97f * walk && walkDeep > 0.8f * walk, "a walk less so", walkDeep / walk);
    std::printf("      stopping: dry %.2f m, wet %.2f m, deep %.2f m\n", dry, wet, deep);
}

// ---------------------------------------------------------------- the crowd
struct Way { float worst = 0, extra = 0, side = 0; bool there = false; float jerk = 0; };
static Way walkOver(Pond& pond, bool avoid, uint32_t seed, float hz, float offset) {
    HumanRig rig; rig.build();
    Crowd c;
    c.init(&rig, 1, seed, 60.0f);
    RainWorld w = pondWorld(pond);
    if (avoid) c.setRainWorld(&w);
    Character hero; hero.init(Vec3(400, 0, 400), 0);
    Actor& a = c.actor(0);
    a.ctrl.teleport(Vec3(offset, 0, -8.0f)); a.ctrl.setYaw(0.0f); a.ctrl.setVelocity(Vec3());
    a.loco.reset(a.ctrl.state());
    Way r;
    float len = 0.0f, lastSide = 0.0f;
    Vec3 was = a.pos();
    for (int i = 0; i < (int)(hz * 22.0f); ++i) {
        a.goal = Vec3(offset, 0, 9.0f); a.goalTimer = 9.0f; a.idleTimer = 0.0f; a.gait = 0; a.nerve = 0.2f;
        frame(c, hero, 1.0f / hz);
        const Vec3 p = a.pos();
        len += lengthXZ(p - was);
        was = p;
        r.worst = std::max(r.worst, pondDepth(&pond, p.x, p.z));
        r.side = std::max(r.side, std::fabs(p.x - offset));
        r.jerk = std::max(r.jerk, std::fabs(a.rain.side - lastSide) * hz);
        lastSide = a.rain.side;
        if (p.z > 7.5f) { r.there = true; break; }
    }
    r.extra = len / 15.5f - 1.0f;
    return r;
}
static void puddles() {
    std::printf("round deep water\n");
    int dry = 0, wetWithout = 0, n = 0, there = 0;
    float extra = 0, side = 0, jerk = 0;
    for (const float hz : { 30.0f, 60.0f, 144.0f })
        for (uint32_t seed = 1; seed <= 14; ++seed) {
            Pond p; p.r = 0.7f + 0.05f * (float)(seed % 8);
            const float off = ((float)(seed % 7) - 3.0f) * 0.12f;
            const Way with = walkOver(p, true, seed * 77u, hz, off), without = walkOver(p, false, seed * 77u, hz, off);
            ++n;
            there += with.there;
            if (with.worst < 6.0f) ++dry;
            if (without.worst > 20.0f) ++wetWithout;
            extra = std::max(extra, with.extra); side = std::max(side, with.side); jerk = std::max(jerk, with.jerk);
        }
    check(wetWithout == n, "left alone they all walk into it", wetWithout);
    check(there == n, "with eyes open all arrive", there);
    check(dry >= n - 1, "with dry feet", dry);
    check(extra < 0.12f, "the way is no more than this much longer", extra);
    check(side < 2.3f, "and no more than this far aside, m", side);
    check(jerk < 12.0f, "taken as a curve, m/s2", jerk);

    Pond g; g.gutter = true;
    int over = 0; float aside = 0;
    for (uint32_t seed = 1; seed <= 10; ++seed) {
        const Way r = walkOver(g, true, seed * 31u, 60.0f, 0.0f);
        over += r.there; aside = std::max(aside, r.side);
    }
    check(over == 10, "a gutter right across: they step through it", over);
    check(aside < 0.6f, "without looking for a way round, m", aside);
}

static void dryDay() {
    std::printf("a dry day\n");
    HumanRig rig; rig.build();
    Crowd a, b;
    a.init(&rig, 14, 4242u, 14.0f);
    b.init(&rig, 14, 4242u, 14.0f);
    Pond p; RainWorld w = pondWorld(p); w.on = false;
    b.setRainWorld(&w);
    Character ha, hb; ha.init(Vec3(), 0); hb.init(Vec3(), 0);
    bool same = true;
    for (int i = 0; i < 60 * 60 && same; ++i) {
        frame(a, ha, 1.0f / 60.0f, Vec3(2, 0, 2)); frame(b, hb, 1.0f / 60.0f, Vec3(2, 0, 2));
        for (int k = 0; k < 14; ++k) {
            const Actor& x = a.actor(k); const Actor& y = b.actor(k);
            const Vec3 px = x.pos(), py = y.pos();
            same = same && std::memcmp(&px, &py, sizeof px) == 0 && x.health == y.health &&
                   std::memcmp(x.bones.data(), y.bones.data(), x.bones.size() * sizeof(Mat4)) == 0;
        }
    }
    check(same, "a minute of fourteen people is the same to the last bit", same);
    bool dry = true;
    for (int k = 0; k < 14; ++k) dry = dry && b.actor(k).rain.body.dry() && b.actor(k).rain.up == 0.0f;
    check(dry, "nobody is wet and no umbrella is out", dry);
}

static void fan() {
    std::printf("a car through the gutter\n");
    HumanRig rig; rig.build();
    Crowd c; c.init(&rig, 3, 99u, 30.0f);
    StreetWater s; s.init(nullptr, nullptr);
    s.update(1.0f / 60.0f, Vec3(), 0.0f, 15.0f, 0.0f); s.setFill(1.0f);
    RainWorld w = streetWorld(s, 0.0f);
    c.setRainWorld(&w);
    Character hero; hero.init(Vec3(400, 0, 400), 0);
    const float at[3] = { 1.3f, 2.4f, 7.0f };
    for (int k = 0; k < 3; ++k) {
        Actor& a = c.actor(k);
        a.held = false; a.foe = -1; a.nerve = 0.4f; a.goalTimer = 99.0f; a.idleTimer = 0.0f; a.gait = 0;
        a.ctrl.teleport(Vec3(at[k], 0, 6.0f * (float)k - 6.0f)); a.goal = a.pos() + Vec3(0, 0, 14); a.ctrl.setVelocity(Vec3());
    }
    float worst = 0.0f, got[3] = {};
    bool stood = false, moved = false;
    for (int i = 0; i < 60 * 8; ++i) {
        const float dt = 1.0f / 60.0f, t = (float)i * dt;
        s.update(dt, Vec3(), 0.0f, 15.0f, 0.0f);
        const float z = -20.0f + 13.0f * t;
        if (z < 20.0f) s.push(Vec3(0, 0, z - 13.0f * dt), Vec3(0, 0, z), Vec3(0, 0, 13.0f), 0.2f, WaterHitKind::Tyre, 5);
        frame(c, hero, dt);
        c.meetSpray(dt);
        for (int k = 0; k < 3; k += 2) got[k] = std::max(got[k], c.actor(k).rain.body.at(WetZone::Shins));
        if (c.actor(0).rain.cross > 0.5f && c.actor(0).ctrl.state().speed < 0.2f) stood = true;
        if (t > 7.0f && c.actor(0).ctrl.state().speed > 0.6f) moved = true;
        worst = std::max(worst, c.actor(0).rain.body.at(WetZone::Trunk));
    }
    check(got[0] > 0.3f, "the one at the kerb gets it, trousers", got[0]);
    check(worst > 0.08f, "... up to the shirt", worst);
    // The field is not equally deep everywhere, so the distance is asked of one fan.
    std::vector<WaterHit> one(1);
    one[0].vel = Vec3(0, 0, 13); one[0].litres = 1.0f; one[0].kind = WaterHitKind::Tyre;
    w.hits = &one;
    const float near1 = sprayOnto(&w, Vec3(1, 0, 0), 1), far1 = sprayOnto(&w, Vec3(2.5f, 0, 0), 1), along = sprayOnto(&w, Vec3(0, 0, -1), 1);
    check(near1 > 2.0f * far1 && far1 > 0.0f, "further off less", near1 / far1);
    check(along < 0.3f * near1, "behind the wheel next to nothing", along / near1);
    check(got[2] < 0.05f, "seven metres off nothing", got[2]);
    check(c.actor(0).rain.drenched == 1 && c.actor(2).rain.drenched == 0, "and minds it, once", c.actor(0).rain.drenched);
    check(stood && moved, "stops to look after the car, and then goes on", stood + moved);
}

static void awning() {
    std::printf("under an awning\n");
    HumanRig rig; rig.build();
    int went = 0, left = 0, carried = 0, umbrellas = 0;
    float driest = 0.0f;
    for (uint32_t seed = 1; seed <= 6; ++seed) {
        Crowd c; c.init(&rig, 10, seed * 1013u, 20.0f);
        Pond p; p.x = 500.0f;
        RainWorld w = pondWorld(p, 30.0f);
        w.roofFn = [](void*, const Vec3& q) { return q.x > 5.0f && q.x < 9.0f && std::fabs(q.z) < 1.2f; };
        for (int k = 0; k < 4; ++k) { ShelterSpot s; s.pos = Vec3(5.6f + 0.9f * (float)k, 0, 0.4f); s.out = Vec3(0, 0, -1); w.spots.push_back(s); }
        c.setRainWorld(&w);
        Character hero; hero.init(Vec3(400, 0, 400), 0);
        for (int i = 0; i < 10; ++i) c.actor(i).nerve = 0.1f;
        for (int i = 0; i < 60 * 45; ++i) frame(c, hero, 1.0f / 60.0f);
        for (int i = 0; i < 10; ++i) {
            const RainMind& m = c.actor(i).rain;
            if (m.there && m.roof) { ++went; driest = std::max(driest, m.falls); }
            if (m.gear == RainGear::Umbrella) { ++umbrellas; carried += m.up > 0.9f; }
        }
        w.rainMMH = 0.0f; w.on = true;
        for (int i = 0; i < 60 * 8; ++i) frame(c, hero, 1.0f / 60.0f);
        for (int i = 0; i < 10; ++i) left += c.actor(i).rain.spot >= 0;
    }
    check(went >= 8, "people stand there, of 60", went);
    check(driest < 0.05f, "out of the rain", driest);
    check(carried >= umbrellas - 3 && umbrellas > 10, "whoever has an umbrella has it up", carried);
    check(left == 0, "and all go when it stops", left);
}

static void falls() {
    std::printf("down in a puddle\n");
    HumanRig rig; rig.build();
    Crowd c; c.init(&rig, 1, 5u, 30.0f);
    StreetWater s; s.init(nullptr, nullptr);
    s.update(1.0f / 60.0f, Vec3(), 0.0f, 15.0f, 0.0f); s.setFill(1.0f);
    RainWorld w = streetWorld(s, 0.0f);
    c.setRainWorld(&w);
    Character hero; hero.init(Vec3(400, 0, 400), 0);
    Vec3 at; float mm = 0;
    for (float x = -15; x < 15; x += 0.5f) for (float z = -15; z < 15; z += 0.5f) if (s.depthMM(x, z) > mm) { mm = s.depthMM(x, z); at = Vec3(x, 0, z); }
    c.actor(0).ctrl.teleport(at); c.actor(0).held = true;
    for (int i = 0; i < 20; ++i) frame(c, hero, 1.0f / 60.0f);
    c.knockDown(c.actor(0).entity, Vec3(3.5f, 0, 0), 1.2f);
    int body = 0; float litres = 0;
    for (int i = 0; i < 60 * 3; ++i) {
        s.update(1.0f / 60.0f, Vec3(), 0.0f, 15.0f, 0.0f);
        frame(c, hero, 1.0f / 60.0f);
        for (const WaterHit& h : s.hits()) if (h.kind == WaterHitKind::Body) { ++body; litres = std::max(litres, h.litres); }
    }
    check(body >= 1, "the whole body hits the water", body);
    check(litres > 0.05f, "litres", litres);
    check(c.actor(0).rain.body.at(WetZone::Trunk) > 0.5f, "and gets up wet", c.actor(0).rain.body.at(WetZone::Trunk));
}

// The same way round on real pavements: beside a kerb the room to step aside is
// the pavement's, and a rule that keeps people off the road must not keep them
// in the water.
static void buildTown(RoadNet& net) {
    net.buildGrid({ -140.0f, -70.0f, 0.0f, 70.0f, 140.0f },
                  { -152.0f, -90.0f, -26.0f }, 2, 3.5f, 15.0f);
}

static void pavements() {
    std::printf("on the pavements of a town\n");
    RoadNet net; buildTown(net);
    WalkNet walk; walk.build(net);
    double deep[2] = {}, inRoad[2] = {}; int steps[2] = {};
    for (int rain = 0; rain < 2; ++rain)
        for (uint32_t seed = 1; seed <= 3; ++seed) {
            StreetWater water; water.init(&net, nullptr);
            const Vec3 here = net.node(7).pos;
            water.update(1.0f / 60.0f, here, 0.0f, 15.0f, 2.0f); water.setFill(0.6f);
            RainWorld w = streetWorld(water, 8.0f); w.eye = here; w.reach = 47.0f;
            HumanRig rig; rig.build();
            Crowd crowd; crowd.init(&rig, 14, seed * 7919u, 40.0f); crowd.setCity(&walk, &net, nullptr); crowd.populate(here, 45.0f);
            if (rain) crowd.setRainWorld(&w);
            Character hero; hero.init(here + Vec3(0.0f, 0.0f, 60.0f), 0.0f);
            for (int f = 0; f < 60 * 45; ++f) {
                frame(crowd, hero, 1.0f / 60.0f, here + Vec3(0.0f, 0.0f, 60.0f));
                for (int i = 0; i < crowd.count(); ++i) {
                    Actor& a = crowd.actor(i);
                    Locomotion::Footstep st;
                    while (a.loco.consumeFootstep(st)) {
                        if (a.ped.phase != PedPhase::Walk || lengthXZ(st.pos - here) > 47.0f) continue;
                        Vec3 out;
                        ++steps[rain]; deep[rain] += water.depthMM(st.pos.x, st.pos.z) > 6.0f; inRoad[rain] += walk.roadwayDepth(st.pos, out) > 0.05f;
                    }
                }
            }
        }
    const double before = deep[0] / steps[0], after = deep[1] / steps[1];
    check(before > 0.04, "there is water to avoid: share of steps in it, not looking", before);
    check(after < before * 0.90, "and looking", after);
    check(inRoad[1] / steps[1] < inRoad[0] / steps[0] + 0.01, "not by way of the road", inRoad[1] / steps[1]);
}

int main() {
    steps(); clothes(); grip(); puddles(); pavements(); dryDay(); fan(); awning(); falls();
    std::printf(g_fail ? "FAILED (%d failures)\n" : "all good\n", g_fail);
    return g_fail ? 1 : 0;
}
