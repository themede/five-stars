// =============================================================================
//  damage_engine.cpp - does a car that has been crashed behave like one?
//
//  Every one of these is a number the compiler cannot check and the eye cannot
//  judge from a screenshot: how deep a 30 km/h hit folds a wing, whether a
//  second hit on the same spot deepens the first, how long a punctured tyre
//  takes to go down, whether a door torn off at speed lands and STAYS landed,
//  and whether a wooden fence loses to a car while a concrete block wins.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\damage_engine.cpp
//       src\damage\Deform.cpp src\damage\Debris.cpp src\damage\VehicleDamage.cpp
//       src\damage\Breakable.cpp src\vehicle\Chassis.cpp src\vehicle\Drivetrain.cpp
//       src\vehicle\Engine.cpp /Fobuild\tobj\ /Fe:build\damage_engine.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include <vector>
#include "../src/damage/VehicleDamage.h"
#include "../src/damage/Breakable.h"
#include "../src/damage/Debris.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-50s got %.4f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-50s %.4f\n", what, got);
}
static void checkRange(double v, double lo, double hi, const char* what) {
    check(v >= lo && v <= hi, what, v);
}

// Kinetic energy a car of `mass` carries at `kmh` - the only currency this
// whole module deals in.
static float crashEnergy(float mass, float kmh) {
    const float v = kmh / 3.6f;
    return 0.5f * mass * v * v;
}

static int countEvents(VehicleDamage& d, DamageEventType t) {
    int n = 0;
    for (size_t i = 0; i < d.events().size(); ++i)
        if (d.events()[i].type == t) ++n;
    return n;
}

// A car in its own frame: the four wheel rest positions the chassis reports.
struct CarUnderTest {
    ChassisSpec spec;
    Vec3 wheel[WheelCount];
    VehicleDamage dmg;

    explicit CarUnderTest(CarKind k = CarKind::Sports) {
        Vehicle v;
        v.init(k);
        spec = v.spec;
        for (int i = 0; i < WheelCount; ++i) wheel[i] = v.wheelRestLocal(i);
        dmg.init(spec, wheel, 0x1234u);
    }
    Vec3 nose() const  { return Vec3(0.0f, -spec.cgHeight + 0.30f * spec.bodyHeight,
                                     0.47f * spec.bodyLength); }
    Vec3 flank() const { return Vec3(-0.46f * spec.bodyWidth,
                                     -spec.cgHeight + 0.48f * spec.bodyHeight, 0.0f); }
};

// ============================ the dent field ================================
static void testDentField() {
    std::printf("\n-- deformation ------------------------------------------------\n");
    DentField f;
    check(f.count() == 0, "a new field is flat", f.total());

    // A park-and-ride nudge leaves a crease you can see, not a crater.
    const uint32_t v0 = f.version();
    f.add(Vec3(0, 0, 2.2f), Vec3(0, 0, -1), crashEnergy(1500.0f, 8.0f), 0.35f, 0.30f);
    checkRange(f.worst(), 0.01, 0.07, "8 km/h nudge: a few cm deep");
    check(f.version() != v0, "the version moved", (double)f.version());

    // The same corner hit again, harder, deepens the same fold - one dent, not
    // two, and the depth goes up rather than doubling the crater count.
    const int after1 = f.count();
    f.add(Vec3(0, 0, 2.24f), Vec3(0, 0, -1), crashEnergy(1500.0f, 30.0f), 0.35f, 0.30f);
    check(f.count() == after1, "a second hit on the same spot merges", (double)f.count());
    checkRange(f.worst(), 0.12, 0.30, "30 km/h: the nose is properly folded");

    // Falloff: at the centre the metal has moved, a metre away it has not.
    const float atCentre = length(f.displace(Vec3(0, 0, 2.2f)));
    const float farAway  = length(f.displace(Vec3(0, 0, 0.5f)));
    check(atCentre > 0.1f, "the metal moved where it was hit", atCentre);
    check(farAway < 0.001f, "and not where it was not", farAway);

    // Even absurd energy cannot push a panel through itself.
    f.add(Vec3(0, 0, 2.2f), Vec3(0, 0, -1), 5.0e6f, 0.35f, 0.30f);
    checkRange(f.worst(), 0.25, 0.3001, "the fold is bounded by the panel");
    check(length(f.displace(Vec3(0, 0, 2.2f))) <= 0.30f * 1.36f,
          "and so is the vertex travel", length(f.displace(Vec3(0, 0, 2.2f))));

    // A dent field that has run out of slots must not run out of sanity.
    DentField g;
    for (int i = 0; i < kMaxDents * 3; ++i) {
        const float t = (float)i * 0.37f;
        g.add(Vec3(std::sin(t) * 0.9f, std::cos(t * 1.7f) * 0.5f, std::sin(t * 2.3f) * 2.0f),
              Vec3(0, -1, 0), 9000.0f, 0.25f, 0.2f);
    }
    check(g.count() <= kMaxDents, "the field never overflows", (double)g.count());
    check(std::isfinite(g.total()) && g.total() > 0.0f, "and stays finite", g.total());
}

// ============================== panels ======================================
static void testPanels() {
    std::printf("\n-- panels -----------------------------------------------------\n");
    CarUnderTest car;
    VehicleDamage& d = car.dmg;

    // A 15 km/h kerb-crawl into a wall: the bumper is hurt, still bolted on.
    d.impact(car.nose(), Vec3(0, 0, -1), crashEnergy(car.spec.mass, 15.0f), 0.40f);
    check(d.panel(PanelFrontBumper).health < 1.0f, "15 km/h hurts the bumper",
          d.panel(PanelFrontBumper).health);
    check(d.panel(PanelFrontBumper).state == PanelState::Attached,
          "... but does not unbolt it", d.panel(PanelFrontBumper).health);
    check(d.panel(PanelRearBumper).health == 1.0f, "and leaves the other end alone",
          d.panel(PanelRearBumper).health);

    // Keep going and it comes off, with an event to spawn it from.
    d.clearEvents();
    for (int i = 0; i < 6; ++i)
        d.impact(car.nose(), Vec3(0, 0, -1), crashEnergy(car.spec.mass, 22.0f), 0.40f);
    check(d.panel(PanelFrontBumper).state == PanelState::Detached,
          "enough hits and it is on the road", d.panel(PanelFrontBumper).health);
    check(countEvents(d, DamageEventType::PanelLost) >= 1, "and the game was told",
          (double)countEvents(d, DamageEventType::PanelLost));

    // A hit on the flank works the door, not the bonnet on the other side.
    CarUnderTest car2;
    VehicleDamage& e = car2.dmg;
    e.impact(car2.flank(), Vec3(1, 0, 0), crashEnergy(1500.0f, 25.0f), 0.40f);
    check(e.panel(PanelDoorL).health < 0.9f, "a side swipe works the near door",
          e.panel(PanelDoorL).health);
    check(e.panel(PanelDoorR).health > 0.99f, "and not the far one",
          e.panel(PanelDoorR).health);

    // A door hanging off a car being driven tears away by itself.
    CarUnderTest car3;
    VehicleDamage& h = car3.dmg;
    h.impact(car3.flank(), Vec3(1, 0, 0), crashEnergy(1500.0f, 34.0f), 0.40f);
    check(h.panel(PanelDoorL).state == PanelState::Hanging, "a hard swipe pops the latch",
          h.panel(PanelDoorL).health);
    float t = 0.0f;
    bool swung = false;
    for (int i = 0; i < 2000 && h.panel(PanelDoorL).state != PanelState::Detached; ++i) {
        h.update(1.0f / 60.0f, Vec3(0.0f, 0.0f, -3.0f), 25.0f);
        if (h.panel(PanelDoorL).hinge > 0.25f) swung = true;
        t += 1.0f / 60.0f;
    }
    check(swung, "it swings open on the way", h.panel(PanelDoorL).hinge);
    check(h.panel(PanelDoorL).state == PanelState::Detached, "and tears off eventually", t);
    checkRange(t, 1.0, 30.0, "in seconds, not minutes or instantly");
}

// ============================== glass =======================================
static void testGlass() {
    std::printf("\n-- glass ------------------------------------------------------\n");
    CarUnderTest car;
    VehicleDamage& d = car.dmg;
    const PaneGeom& w = d.paneGeom(GlassWindscreen);

    d.bullet(w.center, w.normal * -1.0f, 1800.0f);
    check(d.glass(GlassWindscreen).cracks == 1, "one round, one hole",
          (double)d.glass(GlassWindscreen).cracks);
    check(!d.glass(GlassWindscreen).shattered, "laminated glass holds", 0.0);

    d.bullet(w.center + w.u * 0.3f, w.normal * -1.0f, 1800.0f);
    d.bullet(w.center - w.u * 0.3f, w.normal * -1.0f, 1800.0f);
    check(d.glass(GlassWindscreen).shattered, "the third lets the whole pane go", 0.0);
    check(d.glass(GlassRear).shattered == false, "the back window is still in", 0.0);

    // A bent frame bursts a pane nobody shot at.
    CarUnderTest car2;
    VehicleDamage& e = car2.dmg;
    const Vec3 roof(0.0f, -car2.spec.cgHeight + 0.95f * car2.spec.bodyHeight,
                    e.paneGeom(GlassSideL).center.z);
    e.impact(Vec3(e.paneGeom(GlassSideL).center.x - 0.1f, roof.y, roof.z),
             Vec3(1, 0, 0), crashEnergy(1500.0f, 40.0f), 0.35f);
    e.update(1.0f / 60.0f, Vec3(), 0.0f);
    check(e.glass(GlassSideL).shattered, "a folded roof rail bursts the side window", 0.0);
}

// ============================== tyres =======================================
static void testTyres() {
    std::printf("\n-- tyres ------------------------------------------------------\n");
    CarUnderTest car;
    VehicleDamage& d = car.dmg;

    d.bullet(car.wheel[WheelFL], Vec3(0, 0, -1), 1700.0f);
    check(d.tyre(WheelFL).leak > 0.0f, "a round in the tyre starts a leak",
          d.tyre(WheelFL).leak);
    check(d.tyre(WheelFL).inflation > 0.9f, "it does not go down instantly",
          d.tyre(WheelFL).inflation);

    // Driven on, it goes flat in a handful of seconds - long enough to feel it
    // happen, short enough that it is not a slow puncture.
    float t = 0.0f;
    for (int i = 0; i < 6000 && d.tyre(WheelFL).inflation > 0.02f; ++i) {
        d.update(1.0f / 60.0f, Vec3(), 22.0f);
        t += 1.0f / 60.0f;
    }
    checkRange(t, 1.0, 30.0, "and is on the rim within seconds");
    check(d.tyre(WheelFL).burst, "a burst event came out of it", 0.0);
    check(d.tyre(WheelFR).inflation > 0.99f, "the other front is untouched",
          d.tyre(WheelFR).inflation);

    // A kerb strike is a blowout, not a leak.
    CarUnderTest car2;
    car2.dmg.impact(car2.wheel[WheelRR], Vec3(0, 0, -1), 12000.0f, 0.20f);
    check(car2.dmg.tyre(WheelRR).inflation == 0.0f, "a kerb strike bursts it outright",
          car2.dmg.tyre(WheelRR).inflation);
}

// ============================== lamps =======================================
static void testLamps() {
    std::printf("\n-- lamps ------------------------------------------------------\n");
    CarUnderTest car;
    VehicleDamage& d = car.dmg;
    for (int i = 0; i < LampCount; ++i)
        check(!d.lamp(i).broken, "a new car has all four lamps", (double)i);

    // One round, one headlight - and only that one. Shooting a car's lights out
    // has to be worth aiming at, or it is just scenery.
    d.bullet(d.lampGeom(LampHeadL).pos, Vec3(0, 0, -1), 900.0f);
    check(d.lamp(LampHeadL).broken, "a round takes out the lamp it hit", 0.0);
    check(!d.lamp(LampHeadR).broken, "and leaves the one beside it", 0.0);
    check(!d.lamp(LampTailL).broken, "and the ones at the other end", 0.0);

    // A wall is a WIDE contact: the whole nose folds and both lenses go with
    // it. Nothing says so anywhere - the lamps break because the metal they are
    // set into moved, which is the same rule that bursts a window.
    CarUnderTest car2;
    VehicleDamage& e = car2.dmg;
    e.impact(car2.nose(), Vec3(0, 0, -1), crashEnergy(1500.0f, 25.0f), 0.80f);
    check(e.lamp(LampHeadL).broken && e.lamp(LampHeadR).broken,
          "a wall takes both headlights", 0.0);
    check(!e.lamp(LampTailL).broken && !e.lamp(LampTailR).broken,
          "and neither tail light", 0.0);

    // The same energy through a bollard is a narrow crater between the lamps:
    // a deeper dent, and both lenses still in one piece. That is the whole
    // reason the contact width comes from the thing that was hit.
    CarUnderTest car3;
    VehicleDamage& n = car3.dmg;
    n.impact(car3.nose(), Vec3(0, 0, -1), crashEnergy(1500.0f, 25.0f), 0.13f);
    check(!n.lamp(LampHeadL).broken && !n.lamp(LampHeadR).broken,
          "a bollard between them breaks neither", 0.0);
    check(n.dents().worst() > e.dents().worst(),
          "and it digs deeper for the same energy", n.dents().worst() - e.dents().worst());

    // Beams point down and out, or they light the horizon and nothing else.
    for (int i = 0; i < LampCount; ++i) {
        const LampGeom& g = e.lampGeom(i);
        check(std::fabs(length(g.dir) - 1.0f) < 1.0e-3f, "the aim is a unit vector",
              length(g.dir));
        if (g.head) {
            check(g.dir.z > 0.9f && g.dir.y < 0.0f, "a headlight looks forward and down",
                  g.dir.y);
            check(g.outerDeg > 10.0f, "and is a beam, not a glow", g.outerDeg);
            check(g.pos.z > 0.0f, "from the front of the car", g.pos.z);
        } else {
            check(g.pos.z < 0.0f, "a tail light is at the back", g.pos.z);
            check(g.intensity < 30.0f, "and is seen rather than lighting anything",
                  g.intensity);
        }
    }
}

// ============================== corners =====================================
static void testWheelDamage() {
    std::printf("\n-- corners ----------------------------------------------------\n");
    CarUnderTest car;
    VehicleDamage& d = car.dmg;

    // Kerb speed: the tyre suffers, the geometry does not.
    d.impact(car.wheel[WheelFL], Vec3(0, 0, -1), 9000.0f, 0.20f);
    check(d.tyre(WheelFL).camber == 0.0f, "a kerb strike does not bend the corner",
          d.tyre(WheelFL).camber);

    // A proper hit puts it out of true...
    CarUnderTest car2;
    VehicleDamage& e = car2.dmg;
    e.impact(car2.wheel[WheelFL], Vec3(0, 0, -1), 34000.0f, 0.30f);
    check(std::fabs(e.tyre(WheelFL).camber) > 0.02f, "a hard one bends it",
          e.tyre(WheelFL).camber);
    check(!e.tyre(WheelFL).lost, "without tearing it off", 0.0);
    check(e.tyre(WheelFR).camber == 0.0f, "and the far corner is straight",
          e.tyre(WheelFR).camber);

    // ... and a big enough one takes the corner away entirely.
    CarUnderTest car3;
    VehicleDamage& f = car3.dmg;
    f.impact(car3.wheel[WheelRR], Vec3(0, 0, 1), 90000.0f, 0.35f);
    check(f.tyre(WheelRR).lost, "and a huge one takes the wheel with it", 0.0);
    check(countEvents(f, DamageEventType::WheelLost) == 1, "once, with an event",
          (double)countEvents(f, DamageEventType::WheelLost));

    // What that does to the car: a bent corner cannot be driven straight, and
    // the pull is camber thrust, not a fudge.
    std::vector<SolidBox> none;
    float drift[2] = { 0.0f, 0.0f };
    for (int bent = 0; bent < 2; ++bent) {
        Vehicle v;
        v.init(CarKind::Sports);
        v.place(Vec3(0, 0, 0), 0.0f);
        v.setBlocks(&none);
        CarInput in;
        in.gearRequest = 1;
        in.throttle = 1.0f;
        for (int i = 0; i < 60 * 5; ++i) { v.update(1.0f / 60.0f, in); in.gearRequest = kGearKeep; }
        const float x0 = v.position().x;
        if (bent) v.setWheelCamber(WheelFL, 0.30f);
        in.throttle = 0.0f;
        for (int i = 0; i < 60 * 4; ++i) v.update(1.0f / 60.0f, in);
        drift[bent] = v.position().x - x0;
    }
    check(std::fabs(drift[0]) < 0.35f, "a straight car coasts straight", drift[0]);
    check(std::fabs(drift[1]) > 0.8f, "a bent corner drags it off line", drift[1]);

    // A car running on a bare hub is a car that cannot get going.
    Vehicle good, hobbled;
    good.init(CarKind::Sports);    good.place(Vec3(0, 0, 0), 0.0f);    good.setBlocks(&none);
    hobbled.init(CarKind::Sports); hobbled.place(Vec3(0, 0, 0), 0.0f); hobbled.setBlocks(&none);
    hobbled.setWheelLost(WheelRL, true);
    CarInput go;
    go.gearRequest = 1;
    go.throttle = 1.0f;
    for (int i = 0; i < 60 * 6; ++i) {
        good.update(1.0f / 60.0f, go);
        hobbled.update(1.0f / 60.0f, go);
        go.gearRequest = kGearKeep;
    }
    check(hobbled.speedKmh() < good.speedKmh() * 0.85f, "a missing wheel costs it dearly",
          good.speedKmh() - hobbled.speedKmh());
    check(std::isfinite(hobbled.position().x) && std::isfinite(hobbled.speedKmh()),
          "and it is still a car", hobbled.speedKmh());
}

// =========================== the car it makes ===============================
static void testDrivingWithDamage() {
    std::printf("\n-- what it does to the driving --------------------------------\n");
    // A tyre that goes down while the car is rolling has to pull the car toward
    // itself with the wheel dead straight. Nothing applies that pull: it is one
    // corner rolling harder than the other three, and the car turning into it
    // is the only way the model can answer.
    //
    // Measured while COASTING, because that is when a driver notices a flat.
    // Under power a rear drive car is also fighting its own differential, which
    // is a real effect but a different one.
    std::vector<SolidBox> none;
    float drift[2] = { 0.0f, 0.0f };
    float lost[2] = { 0.0f, 0.0f };
    for (int flat = 0; flat < 2; ++flat) {
        Vehicle v;
        v.init(CarKind::Sports);
        v.place(Vec3(0, 0, 0), 0.0f);
        v.setBlocks(&none);

        CarInput in;
        in.gearRequest = 1;
        in.throttle = 1.0f;
        for (int i = 0; i < 60 * 6; ++i) {
            v.update(1.0f / 60.0f, in);
            in.gearRequest = kGearKeep;
        }

        const float x0 = v.position().x, kmh0 = v.speedKmh();
        if (flat) v.setTyreInflation(WheelFL, 0.0f);
        in.throttle = 0.0f;
        for (int i = 0; i < 60 * 5; ++i) v.update(1.0f / 60.0f, in);

        drift[flat] = v.position().x - x0;
        lost[flat] = kmh0 - v.speedKmh();
        check(std::isfinite(v.position().x) && std::isfinite(v.speedKmh()),
              flat ? "the car with a flat is still a car" : "the healthy car runs straight",
              v.speedKmh());
        check(v.tyreInflation(WheelFL) == (flat ? 0.0f : 1.0f), "the tyre is what we asked for",
              v.tyreInflation(WheelFL));
    }
    check(std::fabs(drift[0]) < 0.35f, "a good car coasts straight", drift[0]);
    check(drift[1] < -0.8f, "a flat left front pulls it left", drift[1]);
    check(lost[1] > lost[0] + 1.5f, "and drags the car down faster", lost[1] - lost[0]);
}

// ============================== engine ======================================
static void testEngineAndBlast() {
    std::printf("\n-- engine and explosions --------------------------------------\n");
    CarUnderTest car;
    VehicleDamage& d = car.dmg;
    check(d.powerScale() > 0.99f, "an undamaged car makes all its power", d.powerScale());

    d.impact(car.nose(), Vec3(0, 0, -1), crashEnergy(car.spec.mass, 28.0f), 0.45f);
    check(d.radiator() < 0.9f, "a front hit goes through the radiator", d.radiator());
    check(d.smokeRate() >= 0.0f && d.smokeRate() <= 1.0f, "steam is a fraction",
          d.smokeRate());

    for (int i = 0; i < 8; ++i)
        d.impact(car.nose(), Vec3(0, 0, -1), crashEnergy(car.spec.mass, 40.0f), 0.45f);
    check(d.engineDead(), "enough of them and it stops", d.engineHealth());
    check(d.powerScale() == 0.0f, "a dead engine makes no power", d.powerScale());
    check(d.severity() > 0.5f, "and the car counts as wrecked", d.severity());

    // A grenade at the back of the car: glass out, tyres gone, panels off.
    CarUnderTest car2;
    VehicleDamage& e = car2.dmg;
    e.blast(Vec3(0.0f, 0.0f, -0.4f * car2.spec.bodyLength), 60000.0f, 3.0f);
    int glassOut = 0, panelsOff = 0, flats = 0;
    for (int i = 0; i < GlassCount; ++i) if (e.glass(i).shattered) ++glassOut;
    for (int i = 0; i < PanelCount; ++i)
        if (e.panel(i).state != PanelState::Attached) ++panelsOff;
    for (int i = 0; i < WheelCount; ++i) if (e.tyre(i).inflation < 0.5f) ++flats;
    check(glassOut == GlassCount, "a blast takes every window", (double)glassOut);
    check(panelsOff >= 2, "and most of the panels with it", (double)panelsOff);
    check(flats >= 2, "and the tyres near it", (double)flats);
}

// ============================== debris ======================================
static void testDebris() {
    std::printf("\n-- debris -----------------------------------------------------\n");
    DebrisSystem sys;
    sys.init(0xD00Du, 128);
    sys.setGround(0.0f);

    DebrisPiece door;
    door.pos = Vec3(0, 2.0f, 0);
    door.half = Vec3(0.05f, 0.45f, 0.55f);
    door.mass = 26.0f;
    door.vel = Vec3(1.5f, 0.0f, 0.0f);
    door.angVel = Vec3(0.0f, 2.0f, 4.0f);
    door.kind = DebrisKind::Panel;
    const int id = sys.spawn(door);
    check(id >= 0, "a torn off door becomes a piece", (double)id);

    for (int i = 0; i < 60 * 8; ++i) sys.update(1.0f / 60.0f);
    const DebrisPiece& p = sys.piece(id);
    check(p.resting, "it settles", p.pos.y);
    // Resting on a face means its centre sits one half-extent up, whichever
    // way up it ended: the smallest half extent is the flattest way to lie.
    checkRange(p.pos.y, 0.02, 0.60, "on the ground, not in it or above it");
    check(std::isfinite(p.pos.x) && std::isfinite(p.pos.z), "somewhere sane", p.pos.x);

    // A pane of glass: many small pieces, all of which go away on their own.
    sys.spawnShards(Vec3(0, 1.2f, 3.0f), Vec3(0.5f, 0, 0), Vec3(0, 0.3f, 0),
                    Vec3(0, 0, 1), 3.5f, 40, Vec3(1, 1, 1));
    check(sys.live() > 30, "a windscreen is a cloud of shards", (double)sys.live());
    for (int i = 0; i < 60 * 12; ++i) sys.update(1.0f / 60.0f);
    check(sys.live() <= 1, "which clears itself up", (double)sys.live());

    // The pool must never grow past what it was given, whatever is thrown at it.
    for (int k = 0; k < 40; ++k)
        sys.spawnShards(Vec3(0, 1.0f, 0), Vec3(0.4f, 0, 0), Vec3(0, 0.3f, 0),
                        Vec3(0, 1, 0), 3.0f, 30, Vec3(1, 1, 1));
    check(sys.count() <= 128, "and it is bounded", (double)sys.count());
}

// ============================= barriers =====================================
static int g_sunk = -1;
static void sink(void* user, int idx) { (void)user; g_sunk = idx; }

static void testBreakables() {
    std::printf("\n-- barriers ---------------------------------------------------\n");
    DebrisSystem debris;
    debris.init(0xB0B0u, 256);
    debris.setGround(0.0f);

    BreakableWorld world;
    world.init(&debris, 0x99u);
    world.setSink(&sink, nullptr);

    BreakableSpec fence;
    fence.center = Vec3(0, 0.6f, 5.0f);
    fence.half = Vec3(1.0f, 0.6f, 0.05f);
    fence.material = BreakMaterial::Plank;
    fence.block = 3;
    const int fi = world.add(fence);

    BreakableSpec wall;
    wall.center = Vec3(6, 0.9f, 5.0f);
    wall.half = Vec3(0.9f, 0.9f, 0.4f);
    wall.material = BreakMaterial::Concrete;
    wall.block = 4;
    const int wi = world.add(wall);

    const float carHit = crashEnergy(1500.0f, 30.0f);
    check(!world.at(wi).broken, "concrete starts intact", 0.0);
    check(world.barrierHit(4, wall.center, Vec3(0, 0, -1), Vec3(0, 0, 1), carHit, 1500.0f)
              < 0.0f, "30 km/h loses to a concrete block", 0.0);
    check(world.at(wi).damage() > 0.0f, "though it is marked by it", world.at(wi).damage());

    // The fence gives way, and what it cost to break is what the car pays for
    // it - far less than the hit was worth, which is why you drive through.
    const float paid = world.barrierHit(3, fence.center, Vec3(0, 0, -1), Vec3(0, 0, 1),
                                        carHit, 1500.0f);
    check(paid >= 0.0f, "and flattens a wooden fence", paid);
    checkRange(paid / carHit, 0.05, 0.75, "for a fraction of the energy it arrived with");
    check(world.at(fi).broken, "which is now gone", 0.0);
    check(g_sunk == fi, "the game was told to drop its collision", (double)g_sunk);
    check(debris.live() > 1, "and it came apart into pieces", (double)debris.live());

    // A block that is gone is not hit twice.
    check(world.barrierHit(3, fence.center, Vec3(0, 0, -1), Vec3(0, 0, 1), carHit, 1500.0f)
              < 0.0f, "a broken fence cannot be hit again", 0.0);

    // Rounds chew through timber and barely scratch concrete.
    BreakableWorld w2;
    w2.init(&debris, 0x99u);
    BreakableSpec post = fence;
    post.half = Vec3(0.06f, 0.9f, 0.06f);
    post.block = -1;
    const int pi = w2.add(post);
    int rounds = 0;
    while (!w2.at(pi).broken && rounds < 200) {
        w2.hitPoint(post.center, Vec3(0, 0, 1), 1800.0f);
        ++rounds;
    }
    checkRange(rounds, 1, 20, "a fence post falls to a magazine, not a war");

    for (int i = 0; i < 60 * 10; ++i) debris.update(1.0f / 60.0f);
    bool allDown = true;
    for (int i = 0; i < debris.count(); ++i) {
        const DebrisPiece& p = debris.piece(i);
        if (!p.active) continue;
        if (p.pos.y < -1.0f || !std::isfinite(p.pos.y)) allDown = false;
    }
    check(allDown, "no chunk falls through the world", 0.0);
}

// ======================== collapse / propagation ============================
static void testCollapse() {
    std::printf("\n-- collapse ---------------------------------------------------\n");
    DebrisSystem debris;
    debris.init(0xC011ABu, 256);
    debris.setGround(0.0f);

    // Six fence bays in a line, the way a real fence is built. A car through
    // the middle has to open a hole and pull the neighbours down - not punch
    // one neat gap and leave the rest standing as if they were not attached.
    BreakableWorld fence;
    fence.init(&debris, 0x51u);
    int bay[6];
    for (int i = 0; i < 6; ++i) {
        BreakableSpec s;
        s.center = Vec3((float)i * 2.10f, 0.62f, 0.0f);
        s.half = Vec3(1.00f, 0.62f, 0.06f);
        s.material = BreakMaterial::Plank;
        s.block = i;
        bay[i] = fence.add(s);
    }
    const float carHit = crashEnergy(1500.0f, 30.0f);
    const float paid = fence.barrierHit(2, fence.at(bay[2]).spec.center,
                                        Vec3(0, 0, -1), Vec3(0, 0, 1), carHit, 1500.0f);
    check(paid >= 0.0f && fence.at(bay[2]).broken, "the bay you hit gives way", paid);
    check(fence.at(bay[1]).broken || fence.at(bay[1]).damage() > 0.45f,
          "and the neighbour on the left comes with it", fence.at(bay[1]).damage());
    check(fence.at(bay[3]).broken || fence.at(bay[3]).damage() > 0.45f,
          "and the neighbour on the right", fence.at(bay[3]).damage());
    check(!fence.at(bay[0]).broken, "the far left end is still standing",
          fence.at(bay[0]).damage());
    check(!fence.at(bay[5]).broken, "and so is the far right",
          fence.at(bay[5]).damage());
    check(fence.at(bay[0]).damage() < 0.55f, "the far end is not half gone",
          fence.at(bay[0]).damage());

    // Concrete sitting next to that fence is not part of it.
    BreakableWorld mixed;
    mixed.init(&debris, 0x52u);
    BreakableSpec plank;
    plank.center = Vec3(0, 0.62f, 0);
    plank.half = Vec3(1.00f, 0.62f, 0.06f);
    plank.material = BreakMaterial::Plank;
    plank.block = 1;
    mixed.add(plank);
    BreakableSpec block;
    block.center = Vec3(2.4f, 0.55f, 0);
    block.half = Vec3(0.55f, 0.55f, 0.55f);
    block.material = BreakMaterial::Concrete;
    block.block = 2;
    const int ci = mixed.add(block);
    mixed.barrierHit(1, plank.center, Vec3(0, 0, -1), Vec3(1, 0, 0), carHit, 1500.0f);
    check(!mixed.at(ci).broken, "a concrete block does not fall with the fence",
          mixed.at(ci).damage());
    check(mixed.at(ci).damage() < 0.05f, "and barely notices", mixed.at(ci).damage());

    // A fence hanging by a thread is not a wall. A shove that would bounce
    // off a healthy one finishes it.
    BreakableWorld worn;
    worn.init(&debris, 0x53u);
    BreakableSpec stout = plank;
    stout.block = 7;
    const int wi = worn.add(stout);
    const float hp = worn.at(wi).maxHealth;
    worn.barrierHit(7, stout.center, Vec3(0, 0, -1), Vec3(0, 0, 1), hp * 0.88f, 1500.0f);
    check(!worn.at(wi).broken, "most of a fence still stands", worn.at(wi).damage());
    const float nudge = worn.barrierHit(7, stout.center, Vec3(0, 0, -1), Vec3(0, 0, 1),
                                        hp * 0.08f, 1500.0f);
    check(nudge >= 0.0f && worn.at(wi).broken,
          "but a sliver of it yields to a shove", nudge);

    // Gravity: a post that has been worked over keeps tipping, and past the
    // collapse angle it falls without another hit.
    BreakableWorld posts;
    posts.init(&debris, 0x54u);
    BreakableSpec post;
    post.center = Vec3(0, 0.90f, 0);
    post.half = Vec3(0.06f, 0.90f, 0.06f);
    post.material = BreakMaterial::Wood;
    post.block = 9;
    const int pi = posts.add(post);
    const float pHp = posts.at(pi).maxHealth;
    for (int n = 0; n < 14; ++n)
        posts.barrierHit(9, post.center, Vec3(0, 0, -1), Vec3(0, 0, 1), pHp * 0.05f, 200.0f);
    check(!posts.at(pi).broken, "a worked-over post is still up after the hits",
          posts.at(pi).damage());
    check(posts.at(pi).damage() > 0.55f, "and is badly damaged", posts.at(pi).damage());
    for (int n = 0; n < 60 * 8 && !posts.at(pi).broken; ++n)
        posts.update(1.0f / 60.0f);
    check(posts.at(pi).broken, "then gravity finishes the lean", posts.at(pi).lean);

    // The leftover that throws debris is what THIS hit did not spend, not the
    // barrier's original strength. A finishing blow on a spent fence must not
    // fling timber like a virgin 50 kJ smash.
    DebrisSystem a, b;
    a.init(0xA1u, 64); a.setGround(0.0f);
    b.init(0xB1u, 64); b.setGround(0.0f);
    BreakableWorld fresh, spent;
    fresh.init(&a, 1u);
    spent.init(&b, 1u);
    BreakableSpec slab = plank;
    slab.block = 0;
    fresh.add(slab);
    spent.add(slab);
    spent.barrierHit(0, slab.center, Vec3(0, 0, -1), Vec3(0, 0, 1),
                     spent.at(0).maxHealth * 0.92f, 1500.0f);
    fresh.barrierHit(0, slab.center, Vec3(0, 0, -1), Vec3(0, 0, 1), carHit, 1500.0f);
    spent.barrierHit(0, slab.center, Vec3(0, 0, -1), Vec3(0, 0, 1), carHit, 1500.0f);
    check(fresh.at(0).broken && spent.at(0).broken, "both fences come apart", 0.0);
    float fast = 0.0f, slow = 0.0f;
    for (int i = 0; i < a.count(); ++i)
        if (a.piece(i).active) fast = std::max(fast, length(a.piece(i).vel));
    for (int i = 0; i < b.count(); ++i)
        if (b.piece(i).active) slow = std::max(slow, length(b.piece(i).vel));
    check(fast > slow + 1.0f, "the leftover smash throws pieces harder",
          fast - slow);

    // On the car: a front hit works the bonnet as well as the bumper, because
    // they share an edge. The boot on the other end is not in that structure.
    CarUnderTest car;
    car.dmg.impact(car.nose(), Vec3(0, 0, -1), crashEnergy(1500.0f, 28.0f), 0.40f);
    check(car.dmg.panel(PanelHood).health < 0.97f, "a front hit works the bonnet",
          car.dmg.panel(PanelHood).health);
    check(car.dmg.panel(PanelFrontBumper).health < car.dmg.panel(PanelHood).health,
          "the bumper still takes more of it",
          car.dmg.panel(PanelFrontBumper).health);
    check(car.dmg.panel(PanelRearBumper).health > 0.99f,
          "and the boot stays out of it", car.dmg.panel(PanelRearBumper).health);
    check(car.dmg.panel(PanelTrunk).health > 0.99f, "including the lid",
          car.dmg.panel(PanelTrunk).health);

    // A pop that is only just inside a large radius does not take every window.
    CarUnderTest car2;
    car2.dmg.blast(Vec3(0.0f, 0.0f, 8.0f), 400.0f, 9.0f);
    int glassOut = 0;
    for (int i = 0; i < GlassCount; ++i) if (car2.dmg.glass(i).shattered) ++glassOut;
    check(glassOut == 0, "a distant pop does not take the glass", (double)glassOut);
}

// ======================== debris hitting barriers ===========================
static void testDebrisCascade() {
    std::printf("\n-- debris cascade ---------------------------------------------\n");

    // A door-sized chunk through a fence that is not attached to anything:
    // the only way that fence comes down is if the flying mass pays it.
    DebrisSystem debris;
    debris.init(0xCA5C0u, 128);
    debris.setGround(0.0f);

    BreakableWorld world;
    world.init(&debris, 0xCAu);

    BreakableSpec plank;
    plank.center = Vec3(0.0f, 0.62f, 1.80f);
    plank.half = Vec3(1.00f, 0.62f, 0.06f);
    plank.material = BreakMaterial::Plank;
    plank.block = 1;
    const int fi = world.add(plank);

    DebrisPiece door;
    door.pos = Vec3(0.0f, 0.60f, 0.0f);
    door.half = Vec3(0.08f, 0.42f, 0.55f);
    door.mass = 24.0f;
    door.vel = Vec3(0.0f, 0.0f, 10.0f);
    door.kind = DebrisKind::Panel;
    door.source = -1;
    const int did = debris.spawn(door);
    check(did >= 0, "the door is in the air", (double)did);

    int hits = 0, breaks = 0;
    for (int i = 0; i < 60 * 2; ++i) {
        debris.update(1.0f / 60.0f);
        world.update(1.0f / 60.0f);
        hits += world.lastDebrisStrikes();
        breaks += world.lastDebrisBreaks();
        if (world.at(fi).broken) break;
    }
    check(hits >= 1, "the flying door paid the fence", (double)hits);
    check(breaks >= 1 && world.at(fi).broken, "and flattened it", (double)breaks);

    // The same mass sitting on the ground next to a fence is just a mess,
    // not a second demolition.
    DebrisSystem still;
    still.init(0x510u, 32);
    still.setGround(0.0f);
    BreakableWorld idle;
    idle.init(&still, 0x51u);
    BreakableSpec standing = plank;
    standing.center = Vec3(0.0f, 0.62f, 0.0f);
    standing.block = 2;
    const int si = idle.add(standing);
    DebrisPiece slab = door;
    slab.pos = standing.center + Vec3(0.0f, 0.2f, 0.35f);
    slab.vel = Vec3();
    slab.angVel = Vec3();
    slab.kind = DebrisKind::Chunk;
    const int sid = still.spawn(slab);
    still.piece(sid).resting = true;
    still.piece(sid).vel = Vec3();
    for (int i = 0; i < 60 * 3; ++i) {
        still.update(1.0f / 60.0f);
        idle.update(1.0f / 60.0f);
    }
    check(!idle.at(si).broken && idle.at(si).damage() < 0.02f,
          "resting debris does not grind a fence down", idle.at(si).damage());

    // Glass is a cloud. A pane's worth of it against a post is weather.
    DebrisSystem glass;
    glass.init(0x61A55u, 128);
    glass.setGround(0.0f);
    BreakableWorld postWorld;
    postWorld.init(&glass, 0x61u);
    BreakableSpec post;
    post.center = Vec3(0.0f, 0.90f, 1.20f);
    post.half = Vec3(0.06f, 0.90f, 0.06f);
    post.material = BreakMaterial::Wood;
    post.block = 3;
    const int pi = postWorld.add(post);
    glass.spawnShards(Vec3(0.0f, 0.90f, 0.2f), Vec3(0.4f, 0, 0), Vec3(0, 0.3f, 0),
                      Vec3(0, 0, 1), 6.0f, 40, Vec3(1, 1, 1));
    for (int i = 0; i < 60 * 2; ++i) {
        glass.update(1.0f / 60.0f);
        postWorld.update(1.0f / 60.0f);
    }
    check(!postWorld.at(pi).broken && postWorld.at(pi).damage() < 0.05f,
          "glass shards do not knock a post down", postWorld.at(pi).damage());

    // Concrete wins against timber the same way it wins against a car at
    // parking speed: marked, still there.
    DebrisSystem rock;
    rock.init(0xC0C0u, 32);
    rock.setGround(0.0f);
    BreakableWorld bunker;
    bunker.init(&rock, 0xC1u);
    BreakableSpec block;
    block.center = Vec3(0.0f, 0.55f, 1.80f);
    block.half = Vec3(0.55f, 0.55f, 0.55f);
    block.material = BreakMaterial::Concrete;
    block.block = 4;
    const int ci = bunker.add(block);
    DebrisPiece beam = door;
    beam.pos = Vec3(0.0f, 0.55f, 0.0f);
    beam.vel = Vec3(0.0f, 0.0f, 10.0f);
    beam.source = -1;
    rock.spawn(beam);
    for (int i = 0; i < 60 * 2; ++i) {
        rock.update(1.0f / 60.0f);
        bunker.update(1.0f / 60.0f);
    }
    check(!bunker.at(ci).broken, "concrete does not fall to a flying plank",
          bunker.at(ci).damage());
    check(bunker.at(ci).damage() < 0.05f, "and barely notices", bunker.at(ci).damage());

    // Two bays too far apart to share a post. Smash the first; the second
    // only comes down if the pieces that came off actually hit it.
    DebrisSystem spray;
    spray.init(0x5B4Au, 128);
    spray.setGround(0.0f);
    BreakableWorld line;
    line.init(&spray, 0x5Bu);
    BreakableSpec a = plank;
    a.center = Vec3(0.0f, 0.62f, 0.0f);
    a.block = 8;
    BreakableSpec b = plank;
    b.center = Vec3(0.0f, 0.62f, 2.40f);
    b.block = 9;
    const int ai = line.add(a);
    const int bi = line.add(b);
    const float smash = crashEnergy(1500.0f, 30.0f);
    line.shatter(ai, a.center, Vec3(0, 0, 1), smash);
    check(line.at(ai).broken, "the first bay is gone", 0.0);
    check(!line.at(bi).broken, "the far one is still up the instant after",
          line.at(bi).damage());
    for (int i = 0; i < 60 * 2 && !line.at(bi).broken; ++i) {
        spray.update(1.0f / 60.0f);
        line.update(1.0f / 60.0f);
    }
    check(line.at(bi).broken || line.at(bi).damage() > 0.20f,
          "then its own timber finishes the next bay", line.at(bi).damage());
}

int main() {
    std::printf("=== damage and destruction ===\n");
    testDentField();
    testPanels();
    testGlass();
    testTyres();
    testLamps();
    testWheelDamage();
    testDrivingWithDamage();
    testEngineAndBlast();
    testDebris();
    testBreakables();
    testCollapse();
    testDebrisCascade();
    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
