// =============================================================================
//  animal_ai.cpp - headless checks for the animals: the rig, the gait and the
//  brain.
//
//  Everything here is a property that cannot be seen in a screenshot and is
//  invisible to the compiler:
//
//    * a planted paw does not slide, at any speed, for any species - measured
//      on the BONE, not on the target the gait wrote, because a leg that
//      cannot reach drags its foot and the target never knows;
//    * the gait a species picks at a given speed is the one the Froude number
//      says it should be, and a rat and a deer change gait at very different
//      speeds for the same reason;
//    * a deer leaves at thirty metres and a pigeon at three;
//    * an animal in front of a car is not in front of it a second later;
//    * a cat hunts a rat and ignores a deer, and nobody wrote either rule;
//    * one frightened bird takes the whole flock with it;
//    * ice on a hill slides a deer and dry hooves hold it, a lip is a fall
//      rather than a teleport, and a dead bird does not hang in the air;
//    * sand is not a hard crust: the pads sit in the sink, and the same
//      Coulomb that ice already proved holds less on sand than on tarmac;
//    * a headwind is work on hooves, and a bird's airspeed is through the
//      wind, not through still air.
//
//  Build (from the repo root, inside a VS x64 developer prompt):
//      cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\animal_ai.cpp ^
//         src\game\Wildlife.cpp src\game\Animal.cpp src\game\AnimalAI.cpp ^
//         src\anim\AnimalGait.cpp src\anim\AnimalRig.cpp src\anim\Skeleton.cpp ^
//         src\audio\Hearing.cpp src\world\Ground.cpp src\world\Water.cpp ^
//         src\world\Roads.cpp src\world\Sidewalks.cpp ^
//         /Fobuild\tobj\ /Fe:build\animal_ai.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include <vector>
#include "../src/game/Wildlife.h"
#include "../src/world/Ground.h"

using namespace pm;

static int g_failures = 0;

static void check(bool ok, const char* what, double got, double want) {
    if (ok) std::printf("  ok    %-52s (%.4f vs %.4f)\n", what, got, want);
    else  { std::printf("  FAIL  %-52s (%.4f vs %.4f)\n", what, got, want); ++g_failures; }
}

static const float kDt = 1.0f / 60.0f;

// ---------------------------------------------------------------------------
//  1. the rigs
// ---------------------------------------------------------------------------
static void testRigs() {
    std::printf("[1] every species builds a rig that stands on the ground\n");
    for (int i = 0; i < (int)Species::Count; ++i) {
        Species s = (Species)i;
        const AnimalSpec& sp = animalSpec(s);
        AnimalRig rig;
        rig.build(sp.body, 1.0f);

        char label[96];
        std::snprintf(label, sizeof(label), "%s: bones", sp.name);
        // 96 is the renderer bone palette; an animal has to fit in one.
        check(rig.skel.count() >= 24 && rig.skel.count() <= 96, label,
              rig.skel.count(), 96.0);

        // The hind toe must be on the ground in bind pose, and the leg must be
        // able to reach it from the hip with something to spare.
        float toeY = rig.skel.bindWorldPos[rig.htoe[0]].y;
        std::snprintf(label, sizeof(label), "%s: hind toe on the ground", sp.name);
        check(std::fabs(toeY) < 0.02f, label, toeY, 0.0);

        // A leg has to be LONGER than the height it stands at, or there is no
        // room in it for a stride - see AnimalRig.h. Ten percent is the least
        // that is worth having.
        std::snprintf(label, sizeof(label), "%s: hind leg is folded, not straight", sp.name);
        check(rig.hindReach > rig.hindDrop * 1.10f, label,
              rig.hindReach / std::max(rig.hindDrop, 1e-3f), 1.10);
        std::snprintf(label, sizeof(label), "%s: hind foot can travel", sp.name);
        check(rig.hindExcursion > rig.hindDrop * 0.25f, label,
              rig.hindExcursion, rig.hindDrop * 0.25);

        if (!sp.body.winged) {
            std::snprintf(label, sizeof(label), "%s: front leg is folded, not straight", sp.name);
            check(rig.frontReach > rig.frontDrop * 1.10f, label,
                  rig.frontReach / std::max(rig.frontDrop, 1e-3f), 1.10);
        }
    }
    std::printf("\n");
}

// ---------------------------------------------------------------------------
//  2. no foot slides, measured on the bone
// ---------------------------------------------------------------------------
struct SlideResult { float worst = 0.0f; int stances = 0; };

static SlideResult runStraight(Species s, int gear, float seconds) {
    AnimalBody b;
    b.build(s, 1.0f, 777u);
    b.place(Vec3(0, 0, 0), 0.0f, 0.0f);

    AnimalDrive d;
    d.desired = Vec3(0, 0, 1);
    d.gear = gear;

    SlideResult r;
    Vec3 lock[LegCount];
    bool locked[LegCount] = { false, false, false, false };

    int steps = (int)(seconds / kDt);
    for (int i = 0; i < steps; ++i) {
        b.move(d, kDt);
        b.animate(kDt, nullptr, 1.0f);
        if (i < 90) continue;                       // let it get up to speed
        for (int leg = 0; leg < LegCount; ++leg) {
            int bone = b.rig.pawBone(leg);
            if (bone < 0) continue;
            Vec3 p = b.pose.worldPos[bone];
            if (b.gait.planted(leg)) {
                if (!locked[leg]) { lock[leg] = p; locked[leg] = true; r.stances++; }
                else r.worst = std::max(r.worst, lengthXZ(p - lock[leg]));
            } else {
                locked[leg] = false;
            }
        }
    }
    return r;
}

static void testFootLock() {
    std::printf("[2] a planted paw stays where it was put\n");
    const Species land[5] = { Species::Dog, Species::Cat, Species::Rat,
                              Species::Goat, Species::Deer };
    for (int i = 0; i < 5; ++i) {
        const AnimalSpec& sp = animalSpec(land[i]);
        for (int gear = 0; gear <= 2; ++gear) {
            SlideResult r = runStraight(land[i], gear, 8.0f);
            char label[96];
            const char* gn = (gear == 0) ? "walking" : (gear == 1 ? "trotting" : "running");
            std::snprintf(label, sizeof(label), "%s %s: stance drift", sp.name, gn);
            // Two centimetres at the reference size, scaled to the animal: the
            // solver leaves a little jitter and a rat is not a horse.
            float tol = 0.02f * std::max(sp.body.shoulderHeight / 0.55f, 0.35f);
            check(r.stances > 4 && r.worst < tol, label, r.worst, tol);
        }
    }
    std::printf("\n");
}

// ---------------------------------------------------------------------------
//  3. the gait a speed asks for
// ---------------------------------------------------------------------------
static Gait gaitAtSpeed(Species s, float speed, float& froude) {
    AnimalBody b;
    b.build(s, 1.0f, 99u);
    b.place(Vec3(0, 0, 0), 0.0f, 0.0f);
    AnimalDrive d;
    d.desired = Vec3(0, 0, 1);
    d.gear = 2;
    // Drive the body at exactly the speed we want to ask about.
    for (int i = 0; i < 240; ++i) {
        b.st.vel = Vec3(0, 0, speed);
        b.st.speed = speed;
        b.st.pos = b.st.pos + b.st.vel * kDt;
        b.animate(kDt, nullptr, 1.0f);
    }
    froude = b.gait.froude();
    return b.gait.gait();
}

static void testGaitChoice() {
    std::printf("[3] gait follows the Froude number, not a species table\n");
    float fr = 0.0f;
    struct Case { Species s; float slow, mid, fast; };
    const Case cases[3] = {
        { Species::Dog,  0.9f, 3.0f,  9.0f },
        { Species::Deer, 0.9f, 3.2f, 11.0f },
        { Species::Rat,  0.2f, 0.9f,  2.8f },
    };
    for (const Case& c : cases) {
        const AnimalSpec& sp = animalSpec(c.s);
        char label[96];
        Gait g = gaitAtSpeed(c.s, c.slow, fr);
        std::snprintf(label, sizeof(label), "%s walks at %.1f m/s", sp.name, c.slow);
        check(g == Gait::Walk, label, (double)(int)g, (double)(int)Gait::Walk);

        g = gaitAtSpeed(c.s, c.mid, fr);
        std::snprintf(label, sizeof(label), "%s trots at %.1f m/s", sp.name, c.mid);
        check(g == Gait::Trot, label, (double)(int)g, (double)(int)Gait::Trot);

        g = gaitAtSpeed(c.s, c.fast, fr);
        std::snprintf(label, sizeof(label), "%s gallops or bounds at %.1f m/s", sp.name, c.fast);
        check(g == Gait::Gallop || g == Gait::Bound || g == Gait::Canter,
              label, (double)(int)g, (double)(int)Gait::Gallop);
    }

    // The same Froude number at two sizes is two very different speeds. This
    // is the whole point of deriving it rather than tabulating it.
    float frRat = 0.0f, frDeer = 0.0f;
    gaitAtSpeed(Species::Rat, 1.2f, frRat);
    gaitAtSpeed(Species::Deer, 1.2f, frDeer);
    check(frRat > frDeer * 3.0f, "1.2 m/s is a sprint for a rat and a walk for a deer",
          frRat / std::max(frDeer, 1e-3f), 3.0);

    // Cadence has to be a plausible number of steps per second, or the stride
    // is wrong even when the feet do not slide.
    AnimalBody dog;
    dog.build(Species::Dog, 1.0f, 3u);
    dog.place(Vec3(), 0.0f, 0.0f);
    AnimalDrive d; d.desired = Vec3(0, 0, 1); d.gear = 1;
    for (int i = 0; i < 300; ++i) { dog.move(d, kDt); dog.animate(kDt, nullptr, 1.0f); }
    check(dog.gait.cadence() > 1.0f && dog.gait.cadence() < 4.5f,
          "a trotting dog takes 1-4.5 cycles a second", dog.gait.cadence(), 2.5);
    std::printf("\n");
}

// ---------------------------------------------------------------------------
//  4. flight initiation distance
// ---------------------------------------------------------------------------
// Walk a person straight at one animal and report the distance at which it
// decided to leave. Returns -1 if it never did.
static float approachTest(Species s, float startDist, float walkSpeed, float seconds) {
    Wildlife w;
    w.init(0xBEEF1234u);
    std::vector<PersonSense> people(1);
    w.setPeople(&people);
    int idx = w.spawn(s, Vec3(0, 0, 0), 30.0f);
    WildAnimal& a = w.at(idx);
    a.mind.traits.boldness = animalSpec(s).boldness;   // the species average, not a die roll

    people[0].pos = Vec3(0, 0, -startDist);
    people[0].vel = Vec3(0, 0, walkSpeed);
    people[0].radius = 0.35f;

    int steps = (int)(seconds / kDt);
    for (int i = 0; i < steps; ++i) {
        // Walk straight at it, the way the field studies that measure flight
        // initiation distance do it - a walker on a fixed line only ever
        // measures how far off that line the animal happened to be standing.
        Vec3 to = w.at(idx).body.pos() - people[0].pos;
        to.y = 0.0f;
        people[0].vel = normalizeSafe(to, Vec3(0, 0, 1)) * walkSpeed;
        people[0].pos = people[0].pos + people[0].vel * kDt;
        w.think(kDt);
        w.resolve(kDt);
        w.animate(kDt);
        const WildAnimal& an = w.at(idx);
        // A committed reaction, not a glance: leaving, going up, or - for a
        // bold dog - standing its ground and saying so. Watching does not
        // count; every animal watches.
        bool reacted = an.mind.act == AnimalAct::Flee || an.mind.act == AnimalAct::Takeoff ||
                       an.mind.act == AnimalAct::Threaten || an.body.st.airborne;
        if (reacted) return lengthXZ(an.body.pos() - people[0].pos);
    }
    return -1.0f;
}

static void testFlightDistance() {
    std::printf("[4] how close you get before it leaves is a species fact\n");
    float deer   = approachTest(Species::Deer,   70.0f, 1.4f, 60.0f);
    float dog    = approachTest(Species::Dog,    40.0f, 1.4f, 60.0f);
    float pigeon = approachTest(Species::Pigeon, 30.0f, 1.4f, 60.0f);

    check(deer > 12.0f, "a deer goes while you are still a long way off", deer, 12.0);
    check(pigeon > 0.5f && pigeon < 9.0f, "a town pigeon lets you get close", pigeon, 4.0);
    check(dog > 0.5f && dog < 12.0f, "a stray dog lets you walk right up to it", dog, 6.0);
    check(deer > dog * 2.0f, "a deer is far warier than a stray dog", deer, dog * 2.0);
    check(deer > pigeon * 3.0f, "... and warier still than a town pigeon", deer, pigeon * 3.0);
    std::printf("\n");
}

// ---------------------------------------------------------------------------
//  5. a car
// ---------------------------------------------------------------------------
static void testCarDodge() {
    std::printf("[5] an animal in front of a car is not there a second later\n");
    for (int k = 0; k < 2; ++k) {
        Species s = (k == 0) ? Species::Dog : Species::Cat;
        Wildlife w;
        w.init(0x7A9u + (uint32_t)k);
        std::vector<VehicleSense> cars(1);
        w.setCars(&cars);
        int idx = w.spawn(s, Vec3(0, 0, 0), 20.0f);

        cars[0].pos = Vec3(-30.0f, 0, 0);
        cars[0].vel = Vec3(14.0f, 0, 0);
        cars[0].fwd = Vec3(1, 0, 0);
        cars[0].halfLength = 2.1f;
        cars[0].halfWidth = 0.9f;

        float closest = 1e9f;
        for (int i = 0; i < (int)(4.0f / kDt); ++i) {
            cars[0].pos = cars[0].pos + cars[0].vel * kDt;
            w.think(kDt);
            w.resolve(kDt);
            w.animate(kDt);
            const WildAnimal& a = w.at(idx);
            Vec3 rel = a.body.pos() - cars[0].pos;
            if (std::fabs(rel.x) < cars[0].halfLength + 0.5f)
                closest = std::min(closest, std::fabs(rel.z));
        }
        char label[96];
        std::snprintf(label, sizeof(label), "%s cleared the car's line", animalSpec(s).name);
        check(closest > cars[0].halfWidth, label, closest, cars[0].halfWidth);
    }
    std::printf("\n");
}

// ---------------------------------------------------------------------------
//  6. who hunts whom, decided by mass alone
// ---------------------------------------------------------------------------
static void testPredatorPrey() {
    std::printf("[6] a cat hunts a rat and ignores a deer - nobody wrote either rule\n");
    check(huntsSpecies(Species::Cat, Species::Rat), "cat hunts rat", 1, 1);
    check(!huntsSpecies(Species::Cat, Species::Deer), "cat does not hunt deer", 0, 0);
    check(huntsSpecies(Species::Dog, Species::Cat), "dog chases cat", 1, 1);
    check(!huntsSpecies(Species::Rat, Species::Cat), "rat does not hunt cat", 0, 0);
    check(threatOf(Species::Dog, Species::Pigeon) > 0.9f, "a pigeon fears a dog",
          threatOf(Species::Dog, Species::Pigeon), 1.0);
    check(threatOf(Species::Pigeon, Species::Dog) < 0.01f, "a dog does not fear a pigeon",
          threatOf(Species::Pigeon, Species::Dog), 0.0);

    // And the chase actually happens.
    Wildlife w;
    w.init(0xCA7u);
    int cat = w.spawn(Species::Cat, Vec3(0, 0, 0), 25.0f);
    int rat = w.spawn(Species::Rat, Vec3(7.0f, 0, 0), 25.0f);
    w.at(cat).mind.hunger = 0.9f;
    w.at(rat).mind.home = Vec3(7.0f, 0, 0);

    bool stalked = false, chased = false;
    float closest = 1e9f;
    for (int i = 0; i < (int)(40.0f / kDt); ++i) {
        w.think(kDt);
        w.resolve(kDt);
        w.animate(kDt);
        stalked |= (w.at(cat).mind.act == AnimalAct::Stalk);
        chased  |= (w.at(cat).mind.act == AnimalAct::Chase);
        closest = std::min(closest, lengthXZ(w.at(cat).body.pos() - w.at(rat).body.pos()));
    }
    check(stalked, "the cat stalked before it ran", stalked ? 1 : 0, 1);
    check(chased, "the cat broke into a chase", chased ? 1 : 0, 1);
    check(closest < 1.0f, "it got within a metre of the rat", closest, 1.0);
    check(w.at(rat).mind.fear > 0.3f, "the rat knew about it", w.at(rat).mind.fear, 0.3);
    std::printf("\n");
}

// ---------------------------------------------------------------------------
//  7. panic is contagious, and birds go up
// ---------------------------------------------------------------------------
static void testFlockPanic() {
    std::printf("[7] one bird going up takes the flock with it\n");
    Wildlife w;
    w.init(0xB12Du);
    for (int i = 0; i < 8; ++i) {
        float a = (float)i * 0.785f;
        w.spawn(Species::Pigeon, Vec3(std::cos(a) * 1.6f, 0, std::sin(a) * 1.6f), 20.0f);
    }
    for (int i = 0; i < (int)(2.0f / kDt); ++i) { w.think(kDt); w.resolve(kDt); w.animate(kDt); }

    // A bang, at one edge of the flock.
    w.startle(w.at(0).body.pos(), 12.0f, 1.0f);

    int upAt2s = 0;
    float maxAlt = 0.0f;
    for (int i = 0; i < (int)(6.0f / kDt); ++i) {
        w.think(kDt); w.resolve(kDt); w.animate(kDt);
        if (i == (int)(2.0f / kDt)) {
            for (int k = 0; k < w.count(); ++k)
                if (w.at(k).body.st.airborne) ++upAt2s;
        }
        for (int k = 0; k < w.count(); ++k)
            maxAlt = std::max(maxAlt, w.at(k).body.pos().y);
    }
    check(upAt2s >= 6, "most of the flock was in the air two seconds later", upAt2s, 6);
    check(maxAlt > 4.0f, "and they actually gained height", maxAlt, 4.0);

    // ... and come back down again.
    float lowest = 1e9f;
    for (int i = 0; i < (int)(80.0f / kDt); ++i) {
        w.think(kDt); w.resolve(kDt); w.animate(kDt);
        for (int k = 0; k < w.count(); ++k)
            lowest = std::min(lowest, w.at(k).body.pos().y);
    }
    check(lowest < 0.4f, "somebody landed again", lowest, 0.4);
    std::printf("\n");
}

// ---------------------------------------------------------------------------
//  8. the scenery, and staying out of it
// ---------------------------------------------------------------------------
static void testBlocks() {
    std::printf("[8] nobody ends up inside a wall\n");
    std::vector<Obstacle> blocks;
    blocks.push_back(Obstacle{ Vec3(0, 1.2f, 0), Vec3(2.0f, 1.2f, 2.0f) });
    blocks.push_back(Obstacle{ Vec3(8.0f, 0.8f, -3.0f), Vec3(1.0f, 0.8f, 1.0f) });

    Wildlife w;
    w.init(0x5701u);
    w.setBlocks(&blocks);
    for (int i = 0; i < 10; ++i) {
        float a = (float)i * 0.63f;
        w.spawn(Species::Dog, Vec3(std::cos(a) * 6.0f, 0, std::sin(a) * 6.0f), 10.0f);
    }

    float worst = 1e9f;
    for (int i = 0; i < (int)(45.0f / kDt); ++i) {
        w.think(kDt); w.resolve(kDt); w.animate(kDt);
        for (int k = 0; k < w.count(); ++k) {
            const WildAnimal& a = w.at(k);
            if (a.body.st.airborne) continue;
            for (const Obstacle& o : blocks) {
                float dx = std::fabs(a.body.pos().x - o.center.x) - o.half.x;
                float dz = std::fabs(a.body.pos().z - o.center.z) - o.half.z;
                worst = std::min(worst, std::max(dx, dz));
            }
        }
    }
    check(worst > -0.02f, "no body was ever inside a block", worst, 0.0);
    std::printf("\n");
}

// ---------------------------------------------------------------------------
//  9. stamina: a chase ends
// ---------------------------------------------------------------------------
static void testStamina() {
    std::printf("[9] running costs something, and resting gets it back\n");
    AnimalBody cat;
    cat.build(Species::Cat, 1.0f, 12u);
    cat.place(Vec3(), 0.0f, 0.0f);

    AnimalDrive run;
    run.desired = Vec3(0, 0, 1);
    run.gear = 2;
    float topEarly = 0.0f;
    for (int i = 0; i < (int)(12.0f / kDt); ++i) {
        cat.move(run, kDt);
        cat.animate(kDt, nullptr, 1.0f);
        if (i < (int)(2.0f / kDt)) topEarly = std::max(topEarly, cat.st.speed);
    }
    float spent = cat.stamina;
    float tiredSpeed = cat.st.speed;
    check(spent < 0.25f, "twelve seconds flat out empties a cat", spent, 0.25);
    check(tiredSpeed < topEarly * 0.75f, "and a tired cat is a slower cat", tiredSpeed, topEarly);

    AnimalDrive stop;
    for (int i = 0; i < (int)(40.0f / kDt); ++i) {
        cat.move(stop, kDt);
        cat.animate(kDt, nullptr, 1.0f);
    }
    check(cat.stamina > 0.75f, "forty seconds of sitting about puts it back",
          cat.stamina, 0.75);
    std::printf("\n");
}

// ---------------------------------------------------------------------------
//  10. a populated world runs, and keeps running
// ---------------------------------------------------------------------------
static void testPopulation() {
    std::printf("[10] a whole population, three minutes of it\n");
    Wildlife w;
    w.init(0xF00Du);
    std::vector<PersonSense> people(3);
    std::vector<VehicleSense> cars(2);
    w.setPeople(&people);
    w.setCars(&cars);
    w.populate(Vec3(0, 0, 0), 60.0f, 26.0f);

    check(w.count() > 15, "the world filled up", w.count(), 15.0);

    people[0].pos = Vec3(0, 0, -20.0f); people[0].vel = Vec3(0, 0, 1.4f);
    people[1].pos = Vec3(15.0f, 0, 5.0f);
    people[2].pos = Vec3(-22.0f, 0, 12.0f); people[2].vel = Vec3(1.0f, 0, 0); people[2].menace = 0.8f;
    cars[0].pos = Vec3(-60.0f, 0, 8.0f); cars[0].vel = Vec3(11.0f, 0, 0); cars[0].fwd = Vec3(1, 0, 0);
    cars[1].pos = Vec3(60.0f, 0, -8.0f); cars[1].vel = Vec3(-9.0f, 0, 0); cars[1].fwd = Vec3(-1, 0, 0);

    int everFled = 0, everFlew = 0, everAte = 0, everRested = 0;
    std::vector<int> fled((size_t)w.count(), 0);
    float farthest = 0.0f;
    bool  finite = true;

    for (int i = 0; i < (int)(180.0f / kDt); ++i) {
        people[0].pos = people[0].pos + people[0].vel * kDt;
        people[2].pos = people[2].pos + people[2].vel * kDt;
        for (int c = 0; c < 2; ++c) {
            cars[(size_t)c].pos = cars[(size_t)c].pos + cars[(size_t)c].vel * kDt;
            if (std::fabs(cars[(size_t)c].pos.x) > 70.0f)
                cars[(size_t)c].vel = cars[(size_t)c].vel * -1.0f,
                cars[(size_t)c].fwd = cars[(size_t)c].fwd * -1.0f;
        }
        if (i == (int)(40.0f / kDt)) w.startle(Vec3(0, 0, 0), 50.0f, 1.0f);

        w.think(kDt); w.resolve(kDt); w.animate(kDt);
        w.stream(people[0].pos, Vec3(0, 0, 1));

        for (int k = 0; k < w.count(); ++k) {
            const WildAnimal& a = w.at(k);
            AnimalAct act = a.mind.act;
            if (act == AnimalAct::Flee || act == AnimalAct::Dodge) fled[(size_t)k] = 1;
            if (a.body.st.airborne) everFlew = 1;
            if (act == AnimalAct::Graze || act == AnimalAct::Forage || act == AnimalAct::Beg) everAte = 1;
            if (act == AnimalAct::Rest) everRested = 1;
            Vec3 p = a.body.pos();
            if (!(std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z))) finite = false;
            farthest = std::max(farthest, lengthXZ(p));
        }
    }
    for (int k = 0; k < (int)fled.size(); ++k) everFled += fled[(size_t)k];

    check(finite, "every position stayed a number", finite ? 1 : 0, 1);
    check(everFled >= 3, "somebody ran from something", everFled, 3.0);
    check(everFlew == 1, "somebody flew", everFlew, 1.0);
    check(everAte == 1, "somebody ate", everAte, 1.0);
    check(farthest < 400.0f, "nobody left the county", farthest, 400.0);
    std::printf("      (fled %d, rested %d, catches %d, flying now %d)\n",
                everFled, everRested, w.catches(), w.flying());
    std::printf("\n");
}

// ---------------------------------------------------------------------------
//  a wall eats a bang
// ---------------------------------------------------------------------------
static void testHearingWall() {
    std::printf("[hearing] a shed wall muffles the bang behind it\n");
    Wildlife w;
    w.init(0x51A1u);
    std::vector<Obstacle> blocks;
    blocks.push_back({ Vec3(0.0f, 1.5f, 0.0f), Vec3(6.0f, 1.5f, 0.30f) });
    w.setBlocks(&blocks);

    const int open = w.spawn(Species::Pigeon, Vec3(0.0f, 0.0f, 8.0f), 12.0f);
    const int hid  = w.spawn(Species::Pigeon, Vec3(0.0f, 0.0f, -8.0f), 12.0f);
    w.startle(Vec3(0.0f, 0.6f, 8.0f), 40.0f, 1.0f);

    check(w.at(open).mind.startle > 0.55f, "the bird next to the bang jumps",
          w.at(open).mind.startle, 0.55);
    check(w.at(hid).mind.startle < w.at(open).mind.startle * 0.45f,
          "the bird behind the wall barely hears it",
          w.at(hid).mind.startle, w.at(open).mind.startle * 0.45);
    check(w.indexOfEntity(w.at(open).body.entity) == open,
          "entity ids map back to the animal",
          (double)w.indexOfEntity(w.at(open).body.entity), (double)open);
    std::printf("\n");
}

// ---------------------------------------------------------------------------
//  health is kilograms, not a shared 100
// ---------------------------------------------------------------------------
static void testMassHealth() {
    std::printf("[health] a pistol round drops a rat and wounds a deer\n");
    Wildlife w;
    w.init(0x9A11u);
    const int rat  = w.spawn(Species::Rat,  Vec3(0, 0, 0), 6.0f);
    const int deer = w.spawn(Species::Deer, Vec3(3, 0, 0), 6.0f);

    check(w.at(rat).body.health < w.at(deer).body.health * 0.45f,
          "the rat has far less health than the deer",
          w.at(rat).body.health, w.at(deer).body.health);
    const bool ratDead = w.applyHitEntity(w.at(rat).body.entity, Vec3(0, 1, 0), 28.0f);
    check(ratDead && !w.at(rat).alive, "28 points drops the rat",
          w.at(rat).body.health, 0.0);
    const bool deerDead = w.applyHit(deer, Vec3(0, 1, 0), 28.0f);
    check(!deerDead && w.at(deer).alive, "the same hit only wounds the deer",
          w.at(deer).body.health, 28.0);
    std::printf("\n");
}

// ---------------------------------------------------------------------------
//  11. the ground is a plane, not a postcard
// ---------------------------------------------------------------------------
static void testGroundPhysics() {
    std::printf("[11] hooves hold what they can, and a lip is a fall\n");
    const Vec3 nHill = normalize(Vec3(0.0f, 1.0f, 0.40f));
    const float dt = kDt;

    auto slide = [&](float traction) {
        AnimalBody deer;
        deer.build(Species::Deer, 1.0f, 3u);
        deer.place(Vec3(), 0.0f, 0.0f);
        deer.setGroundNormal(nHill);
        deer.setTraction(traction);
        AnimalDrive rest;
        for (int i = 0; i < (int)(3.0f / dt); ++i)
            deer.move(rest, dt);
        return deer.st.pos.z;
    };
    const float iceZ = slide(0.30f);
    const float dryZ = slide(1.00f);
    check(iceZ > 2.0f, "ice deer slides down the hill", iceZ, 2.0);
    check(std::fabs(dryZ) < 0.35f, "dry hooves hold the same hill", dryZ, 0.0);

    auto runOn = [&](const Vec3& want) {
        AnimalBody deer;
        deer.build(Species::Deer, 1.0f, 5u);
        deer.place(Vec3(), 0.0f, 0.0f);
        deer.setGroundNormal(nHill);
        deer.setTraction(1.0f);
        AnimalDrive run;
        run.desired = want;
        run.gear = 2;
        for (int i = 0; i < (int)(1.6f / dt); ++i)
            deer.move(run, dt);
        return deer.st.speed;
    };
    const float down = runOn(Vec3(0, 0, 1));
    const float up   = runOn(Vec3(0, 0, -1));
    check(down > up + 0.40f, "downhill is faster than uphill", down - up, 0.40);

    AnimalBody deer;
    deer.build(Species::Deer, 1.0f, 7u);
    deer.place(Vec3(0, 1.60f, 0), 0.0f, 1.60f);
    deer.st.groundY = 0.0f;
    deer.st.pos.y = 1.60f;
    AnimalDrive step;
    step.desired = Vec3(0, 0, 1);
    deer.move(step, dt);
    check(deer.st.airborne && deer.st.pos.y > 1.20f,
          "a lip is a fall, not a teleport", deer.st.pos.y, 1.20);
    float t = 0.0f;
    AnimalDrive air;
    while (deer.st.airborne && t < 2.5f) {
        deer.st.groundY = 0.0f;
        deer.move(air, dt);
        t += dt;
    }
    check(!deer.st.airborne && std::fabs(deer.st.pos.y) < 0.05f,
          "and it lands on the bed it fell toward", deer.st.pos.y, 0.0);

    AnimalBody bird;
    bird.build(Species::Pigeon, 1.0f, 9u);
    bird.place(Vec3(0, 0, 0), 0.0f, 0.0f);
    bird.st.pos.y = 4.0f;
    bird.st.groundY = 0.0f;
    bird.st.airborne = true;
    AnimalDrive dead;
    dead.lying = true;
    float yMin = 4.0f;
    for (int i = 0; i < (int)(3.0f / dt); ++i) {
        bird.move(dead, dt);
        yMin = std::min(yMin, bird.st.pos.y);
    }
    check(yMin < 0.15f, "a dead bird falls, it does not hang", yMin, 0.0);

    const GroundFeel sandFeel = groundFeel(Surface::Sand);
    AnimalBody tarmacDeer, sandDeer;
    tarmacDeer.build(Species::Deer, 1.0f, 11u);
    sandDeer.build(Species::Deer, 1.0f, 11u);
    tarmacDeer.place(Vec3(), 0.0f, 0.0f);
    sandDeer.place(Vec3(), 0.0f, 0.0f);
    sandDeer.setSink(sandFeel.sink);
    AnimalDrive rest;
    for (int i = 0; i < 90; ++i) {
        tarmacDeer.move(rest, dt);
        sandDeer.move(rest, dt);
        tarmacDeer.animate(dt, nullptr, 1.0f);
        sandDeer.animate(dt, nullptr, 1.0f);
    }
    check(std::fabs(sandDeer.st.pos.y + sandFeel.sink) < 0.002f,
          "sand sits the pads in the sink, m",
          sandDeer.st.pos.y, -sandFeel.sink);
    const int toe = sandDeer.rig.htoe[0];
    const float tarmacToe = tarmacDeer.pose.worldPos[toe].y;
    const float sandToe = sandDeer.pose.worldPos[toe].y;
    check(sandToe < tarmacToe - 0.035f,
          "and the planted hoof drops with the body, m",
          tarmacToe - sandToe, sandFeel.sink);

    AnimalBody airDeer;
    airDeer.build(Species::Deer, 1.0f, 13u);
    airDeer.place(Vec3(0, 2.0f, 0), 0.0f, 0.0f);
    airDeer.setSink(sandFeel.sink);
    airDeer.st.pos.y = 2.0f;
    airDeer.st.groundY = 0.0f;
    AnimalDrive fallingDrive;
    airDeer.move(fallingDrive, dt);
    check(airDeer.st.airborne && airDeer.st.pos.y > 1.80f,
          "a fall ignores the dirt until it lands, m",
          airDeer.st.pos.y, 2.0);

    const Vec3 nSteep = normalize(Vec3(0.0f, 1.0f, 0.70f));
    auto slideSteep = [&](float traction) {
        AnimalBody deer;
        deer.build(Species::Deer, 1.0f, 15u);
        deer.place(Vec3(), 0.0f, 0.0f);
        deer.setGroundNormal(nSteep);
        deer.setTraction(traction);
        for (int i = 0; i < (int)(3.0f / dt); ++i)
            deer.move(rest, dt);
        return deer.st.pos.z;
    };
    const float sandZ = slideSteep(combinedTraction(1.0f, sandFeel));
    const float tarmacZ = slideSteep(1.00f);
    check(sandZ > 1.20f, "sand on a steep hill is a slide", sandZ, 1.20);
    check(std::fabs(tarmacZ) < 0.45f, "tarmac holds the same hill", tarmacZ, 0.0);

    Wildlife pack;
    pack.init(0x51A1u);
    Ground dirt;
    pack.setGround(&dirt);
    const int di = pack.spawn(Species::Deer, Vec3(), 6.0f);
    pack.think(dt);
    const GroundFeel dirtFeel = groundFeel(Surface::Dirt);
    check(std::fabs(pack.at(di).body.sink() - dirtFeel.sink) < 1.0e-5f,
          "wildlife reads dirt sink from Ground, m",
          pack.at(di).body.sink(), dirtFeel.sink);
    check(std::fabs(pack.at(di).body.traction() - dirtFeel.traction) < 1.0e-5f,
          "and weather-dry dirt traction, not 1.0",
          pack.at(di).body.traction(), dirtFeel.traction);
    std::printf("\n");
}

static void testWindPhysics() {
    std::printf("[12] the air is not still\n");
    const float dt = kDt;

    auto walkZ = [&](const Vec3& wind) {
        AnimalBody deer;
        deer.build(Species::Deer, 1.0f, 21u);
        deer.place(Vec3(), 0.0f, 0.0f);
        deer.setWind(wind);
        AnimalDrive go;
        go.desired = Vec3(0, 0, 1);
        go.gear = 0;
        for (int i = 0; i < (int)(2.0f / dt); ++i)
            deer.move(go, dt);
        return deer.st.speed;
    };
    const float calm = walkZ(Vec3());
    const float into = walkZ(Vec3(0, 0, -12.0f));
    const float with = walkZ(Vec3(0, 0, 12.0f));
    check(calm > 0.80f, "still air reaches a walk, m/s", calm, 0.80);
    check(into < calm * 0.90f, "into 12 m/s is slower, ratio",
          into / std::max(calm, 1e-3f), 0.90);
    check(with >= into, "and downwind is not the hard way, m/s",
          with - into, 0.0);

    auto flyZ = [&](const Vec3& wind) {
        AnimalBody bird;
        bird.build(Species::Pigeon, 1.0f, 23u);
        bird.place(Vec3(), 0.0f, 0.0f);
        bird.setWind(wind);
        AnimalDrive air;
        air.desired = Vec3(0, 0, 1);
        air.wantAir = true;
        air.gear = 2;
        air.climbWish = 1.0f;
        for (int i = 0; i < (int)(1.50f / dt); ++i)
            bird.move(air, dt);
        return bird.st.pos.z;
    };
    const float flyInto = flyZ(Vec3(0, 0, -12.0f));
    const float flyWith = flyZ(Vec3(0, 0, 12.0f));
    check(flyWith > flyInto + 8.0f, "a tailwind is ground speed, m",
          flyWith - flyInto, 8.0);

    Wildlife pack;
    pack.init(0xA11Du);
    pack.setWind(Vec3(9.0f, 0.0f, 0.0f));
    const int i = pack.spawn(Species::Deer, Vec3(), 6.0f);
    pack.think(dt);
    check(std::fabs(pack.at(i).body.wind().x - 9.0f) < 1e-4f,
          "wildlife hands the air to the body, m/s",
          pack.at(i).body.wind().x, 9.0);
    std::printf("\n");
}

int main() {
    // Unbuffered: if a check ever crashes the harness, the last line printed is
    // the one that did it.
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    std::printf("animals: %d species\n", (int)Species::Count);
    for (int i = 0; i < (int)Species::Count; ++i) {
        const AnimalSpec& sp = animalSpec((Species)i);
        std::printf("  %-8s %-6s %6.2f kg  %.2f m at the shoulder  run %4.1f m/s  "
                    "leaves at %4.1f m\n",
                    sp.name, sp.group, (double)sp.mass, (double)sp.body.shoulderHeight,
                    (double)(sp.flies ? sp.flySpeed : sp.runSpeed), (double)sp.fleeDist);
    }
    std::printf("\n");

    testRigs();
    testFootLock();
    testGaitChoice();
    testFlightDistance();
    testCarDodge();
    testPredatorPrey();
    testFlockPanic();
    testBlocks();
    testStamina();
    testPopulation();
    testHearingWall();
    testMassHealth();
    testGroundPhysics();
    testWindPhysics();

    std::printf("%s (%d failure%s)\n", g_failures ? "FAILED" : "PASSED",
                g_failures, g_failures == 1 ? "" : "s");
    return g_failures ? 1 : 0;
}
