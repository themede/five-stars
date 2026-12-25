// =============================================================================
//  street_bodies.cpp - people against cars, and people against each other.
//
//  Two questions, both invisible in a single screenshot and both obvious the
//  moment you play:
//
//  1. Is a car a SOLID to somebody on foot? Standing or moving, for the player
//     and for the crowd alike: nobody may end up inside the bodywork, a creeping
//     bumper walks a person back instead of swallowing them, a hit at speed is
//     ONE hit and not thirty a second, and a body already lying in the road is
//     driven over, not bulldozed down the street in front of the grille.
//
//  2. Do people walk like people? Two walkers meeting head on should both step
//     aside early, once, to agreed sides - not bump, not dance. Two streams
//     crossing should thread through each other. A car parked across the
//     footway is walked round, not leaned on until somebody gives up.
//
//  Build (from the repo root, inside a VS x64 developer prompt):
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\street_bodies.cpp ^
//       src\game\Crowd.cpp src\touch\BodyContact.cpp src\touch\Brush.cpp src\touch\Fist.cpp src\body\HitReact.cpp src\anim\BodyPlan.cpp src\touch\Underfoot.cpp src\touch\BodyShape.cpp src\body\BodyTypes.cpp src\game\CarContact.cpp src\game\Character.cpp ^
//       src\game\Physique.cpp src\anim\Locomotion.cpp src\anim\Skeleton.cpp ^
//       src\anim\Knockdown.cpp src\anim\Melee.cpp src\game\Pedestrian.cpp ^
//       src\world\Sidewalks.cpp src\world\Roads.cpp src\damage\Wound.cpp ^
//       src\world\Ground.cpp src\world\Water.cpp ^
//       /Fobuild\tobj\ /Fe:build\street_bodies.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include <vector>
#include "../src/game/Crowd.h"
#include "../src/game/CarContact.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-58s got %.3f\n", what, got); ++g_fail; }
    else      std::printf("  ok    %-58s %.3f\n", what, got);
}

// A hatchback, parked or driving, as the crowd is handed it.
static VehicleSense car(const Vec3& pos, float yaw, float speed, float yawRate = 0.0f) {
    VehicleSense c;
    c.pos = pos;
    c.fwd = Vec3(std::sin(yaw), 0.0f, std::cos(yaw));
    c.bodyVel = c.fwd * speed;
    c.vel = c.bodyVel;
    c.yawRate = yawRate;
    c.halfLength = 2.1f;
    c.halfWidth = 0.88f;
    c.bumper = 0.52f;
    return c;
}

// Signed clearance between a body and a car's box: negative is inside it.
static float clearance(const VehicleSense& c, const Vec3& p, float radius) {
    const Vec3 f = normalizeSafe(Vec3(c.fwd.x, 0.0f, c.fwd.z), Vec3(0, 0, 1));
    const Vec3 r(f.z, 0.0f, -f.x);
    const Vec3 rel(p.x - c.pos.x, 0.0f, p.z - c.pos.z);
    const float x = dot(rel, r), z = dot(rel, f);
    const float dx = std::fabs(x) - c.halfWidth, dz = std::fabs(z) - c.halfLength;
    float d;
    if (dx > 0.0f && dz > 0.0f) d = std::sqrt(dx * dx + dz * dz);
    else d = std::max(dx, dz);
    return d - radius;
}

static void moveCar(VehicleSense& c, float dt) {
    c.pos += c.bodyVel * dt;
    if (std::fabs(c.yawRate) > 1e-6f) {
        const float yaw = std::atan2(c.fwd.x, c.fwd.z) + c.yawRate * dt;
        c.fwd = Vec3(std::sin(yaw), 0.0f, std::cos(yaw));
        c.bodyVel = c.fwd * lengthXZ(c.bodyVel);
    }
    c.vel = c.bodyVel;
    c.pred1 = c.pos + c.vel;
    c.pred2 = c.pos + c.vel * 2.0f;
}

// A crowd of one or more with nothing to do but stand, well away from the
// wander circle's edge.
static void standStill(Actor& a) {
    a.idleTimer = 1e9f;
    a.goalTimer = 1e9f;
}

// ------------------------------------------------------------------ contact --
static void testContactGeometry() {
    std::printf("\n[the contact itself]\n");

    // A fast car covers more than a body's width in a frame. The centre is
    // already inside, nearer the flank than the bonnet - but it came in
    // through the bonnet, and that is the face it must leave by.
    VehicleSense c = car(Vec3(0, 0, 0), 0.0f, 20.0f);
    CarTouch t;
    const bool hit = carTouch(c, Vec3(0.75f, 0.0f, 1.6f), Vec3(), 0.30f, 0.04f,
                              1.0f / 30.0f, t);
    check(hit, "a body inside the box is a contact", hit ? 1.0 : 0.0);
    check(t.normal.z > 0.99f, "and it leaves by the bonnet it came in through", t.normal.z);
    check(t.arriving > 19.0f, "arriving at the speed of the car", t.arriving);

    // The same point with the car standing still has no history to read, so
    // the nearest face is the honest answer.
    VehicleSense still = car(Vec3(0, 0, 0), 0.0f, 0.0f);
    carTouch(still, Vec3(0.75f, 0.0f, 1.6f), Vec3(), 0.30f, 0.04f, 1.0f / 30.0f, t);
    check(t.normal.x > 0.99f, "a parked car pushes out of the nearer flank", t.normal.x);

    // A car turning on the spot: the centre is still, the tail is not.
    VehicleSense spin = car(Vec3(0, 0, 0), 0.0f, 0.0f, 1.2f);
    const Vec3 tail = carPointVel(spin, Vec3(0.0f, 0.0f, -2.1f));
    check(std::fabs(tail.x + 1.2f * 2.1f) < 1e-3f, "a pivoting car swings its tail at w*L",
          tail.x);

    // Time to contact: walking at a car's flank from four metres at 1.5 m/s.
    const float ttc = carTimeToContact(still, Vec3(4.0f, 0.0f, 0.0f), Vec3(-1.5f, 0, 0),
                                       0.3f, 5.0f);
    check(std::fabs(ttc - (4.0f - 0.88f - 0.3f) / 1.5f) < 0.02f,
          "time to walk into a flank is gap over speed", ttc);
}

// -------------------------------------------------------------- the player --
static void testPlayerIntoParkedCar(HumanRig& rig) {
    std::printf("\n[the player jogs into the side of a parked car]\n");
    std::vector<VehicleSense> cars{ car(Vec3(0, 0, 0), 0.0f, 0.0f) };
    Crowd crowd;
    crowd.init(&rig, 0, 1u, 30.0f);
    crowd.setCars(&cars);

    Character player;
    player.init(Vec3(5.0f, 0.0f, 0.3f), -HALF_PI);
    const float r = 0.33f;
    const float dt = 1.0f / 60.0f;
    float worst = 1e9f;
    for (int i = 0; i < 60 * 4; ++i) {
        player.update(Vec3(-1, 0, 0), 1, dt);
        crowd.resolve(player, r, dt);
        worst = std::min(worst, clearance(cars[0], player.state().pos, r));
    }
    check(worst > -0.02f, "never inside the bodywork (m of overlap)", worst);
    check(player.state().pos.x > 0.88f + r - 0.02f, "stopped at the flank, not through it",
          player.state().pos.x);
    check(std::fabs(player.state().velocity.x) < 0.2f, "and not still pushing into it",
          player.state().velocity.x);
}

static void testRiderIsLeftAlone(HumanRig& rig) {
    std::printf("\n[whoever is sitting in a car is not pushed out of it]\n");
    std::vector<VehicleSense> cars{ car(Vec3(0, 0, 0), 0.0f, 6.0f) };
    cars[0].rider = 0;
    Crowd crowd;
    crowd.init(&rig, 0, 1u, 30.0f);
    crowd.setCars(&cars);
    Character player;
    player.init(Vec3(-0.35f, 0.0f, 0.2f), 0.0f);
    Knockdown fall;
    fall.init(&rig, 3u);
    crowd.resolve(player, 0.33f, 1.0f / 60.0f, &fall);
    check(lengthXZ(player.state().pos - Vec3(-0.35f, 0.0f, 0.2f)) < 1e-4f,
          "the driver stays in the seat", lengthXZ(player.state().pos));
    check(!fall.active(), "and is not run over by their own car", fall.active() ? 1.0 : 0.0);

    // A traffic car T-boning the driver's door hits the CAR. The body in the
    // seat is not somebody on the street, whatever box it is overlapping.
    std::vector<VehicleSense> other{ car(Vec3(1.2f, 0.0f, 0.2f), HALF_PI, -7.0f) };
    crowd.setCars(&other);
    crowd.setPlayerAboard(true);
    crowd.resolve(player, 0.33f, 1.0f / 60.0f, &fall);
    check(lengthXZ(player.state().pos - Vec3(-0.35f, 0.0f, 0.2f)) < 1e-4f,
          "a car in the driver's door does not pull the driver out", lengthXZ(player.state().pos));
    check(!fall.active(), "nor knock them over in the seat", fall.active() ? 1.0 : 0.0);
}

// -------------------------------------------------------------- the crowd --
static void testCreepingCar(HumanRig& rig) {
    std::printf("\n[a queue creeps forward into the player, standing in front]\n");
    {
        // The player does not step aside by themselves, so this is the carry
        // itself: the bumper arrives at a walk and has to take them with it.
        std::vector<VehicleSense> cars{ car(Vec3(0, 0, -3.0f), 0.0f, 1.0f) };
        Crowd crowd;
        crowd.init(&rig, 0, 7u, 60.0f);
        crowd.setCars(&cars);
        Character player;
        player.init(Vec3(0.1f, 0.0f, 0.0f), PI);
        Knockdown fall;
        fall.init(&rig, 5u);
        const float r = 0.33f;
        const float dt = 1.0f / 60.0f;
        float worst = 1e9f;
        for (int i = 0; i < 60 * 4; ++i) {
            moveCar(cars[0], dt);
            player.update(Vec3(), 0, dt);
            crowd.resolve(player, r, dt, &fall);
            worst = std::min(worst, clearance(cars[0], player.state().pos, r));
        }
        check(worst > -0.03f, "the bumper never swallows them (m of overlap)", worst);
        check(player.state().pos.z > cars[0].pos.z + 2.1f, "they are walked back in front of it",
              player.state().pos.z - cars[0].pos.z);
        check(!fall.active(), "a walking-pace nudge is not a knockdown",
              fall.active() ? 1.0 : 0.0);
    }

    std::printf("\n[... and into somebody in the crowd, who sees it coming]\n");
    {
        std::vector<VehicleSense> cars{ car(Vec3(0, 0, -3.0f), 0.0f, 1.0f) };
        Crowd crowd;
        crowd.init(&rig, 1, 7u, 60.0f);
        crowd.setCars(&cars);
        Actor& a = crowd.actor(0);
        a.ctrl.teleport(Vec3(0.1f, 0.0f, 0.0f));
        standStill(a);
        Character player;
        player.init(Vec3(40, 0, 40), 0.0f);
        const float dt = 1.0f / 60.0f;
        float worst = 1e9f;
        const float hp0 = a.health;
        for (int i = 0; i < 60 * 4; ++i) {
            moveCar(cars[0], dt);
            crowd.think(dt, player.state().pos, 0.33f);
            crowd.resolve(player, 0.33f, dt);
            { crowd.animate(dt); crowd.touch(dt); }
            worst = std::min(worst, clearance(cars[0], a.pos(), a.radius));
        }
        const Vec3 rel = a.pos() - cars[0].pos;
        const bool clear = std::fabs(rel.x) > 0.88f + a.radius - 0.05f || rel.z > 2.1f;
        check(worst > -0.03f, "never inside the bodywork (m of overlap)", worst);
        check(clear, "they end up out of its way", rel.x);
        check(hp0 - a.health < 1.0f, "a walking-pace car costs no health", hp0 - a.health);
        check(!a.fall.grounded(), "and puts nobody on the floor",
              a.fall.grounded() ? 1.0 : 0.0);
    }
}

static void testHitAtSpeed(HumanRig& rig) {
    std::printf("\n[a car at 32 km/h into somebody standing in the road]\n");
    std::vector<VehicleSense> cars{ car(Vec3(0, 0, -12.0f), 0.0f, 9.0f) };
    Crowd crowd;
    crowd.init(&rig, 1, 11u, 80.0f);
    crowd.setCars(&cars);
    Actor& a = crowd.actor(0);
    a.ctrl.teleport(Vec3(0.2f, 0.0f, 0.0f));
    standStill(a);

    Character player;
    player.init(Vec3(40, 0, 40), 0.0f);
    const float dt = 1.0f / 60.0f;
    int hits = 0, overs = 0;
    float worstUpright = 1e9f, travel = 0.0f;
    const Vec3 start = a.pos();
    const float hp0 = a.health;
    bool wentDown = false;
    for (int i = 0; i < 60 * 5; ++i) {
        // A driver who has just hit somebody stands on the brake - the traffic
        // does exactly this on its own report of the contact.
        if (hits > 0) {
            const float s = std::max(0.0f, lengthXZ(cars[0].bodyVel) - 7.0f * dt);
            cars[0].bodyVel = cars[0].fwd * s;
        }
        moveCar(cars[0], dt);
        crowd.think(dt, player.state().pos, 0.33f);
        crowd.resolve(player, 0.33f, dt);
        { crowd.animate(dt); crowd.touch(dt); }
        hits += crowd.carHits();
        overs += crowd.runOvers();
        if (!a.fall.active())
            worstUpright = std::min(worstUpright, clearance(cars[0], a.pos(), a.radius));
        if (a.fall.grounded() || a.fall.phase() == FallPhase::Falling) wentDown = true;
        // How far the car carried them, not how far they ran once back up.
        if (a.fall.active()) travel = std::max(travel, lengthXZ(a.pos() - start));
    }
    check(wentDown, "they go down", wentDown ? 1.0 : 0.0);
    check(hits == 1, "and it is ONE hit, not one a frame", (double)hits);
    check(worstUpright > -0.03f, "never inside the car while on their feet", worstUpright);
    check(travel < 9.0f, "thrown, not bulldozed down the street (m)", travel);
    check(hp0 - a.health < 60.0f, "it hurts, but it is not thirty hits' worth",
          hp0 - a.health);
    check(overs <= 2, "the wheels go over them at most front and back", (double)overs);
}

static void testSwingingTail(HumanRig& rig) {
    std::printf("\n[a car pulling round swings its tail into the kerb]\n");
    // Pivoting left (negative yaw rate), so the tail goes right (+x).
    std::vector<VehicleSense> cars{ car(Vec3(0, 0, 0), 0.0f, 0.0f, -1.3f) };
    Crowd crowd;
    crowd.init(&rig, 1, 13u, 60.0f);
    crowd.setCars(&cars);
    Actor& a = crowd.actor(0);
    a.ctrl.teleport(Vec3(1.30f, 0.0f, -1.9f));
    standStill(a);
    Character player;
    player.init(Vec3(40, 0, 40), 0.0f);
    const float dt = 1.0f / 60.0f;
    const Vec3 start = a.pos();
    float worst = 1e9f;
    for (int i = 0; i < 30; ++i) {
        moveCar(cars[0], dt);
        crowd.think(dt, player.state().pos, 0.33f);
        crowd.resolve(player, 0.33f, dt);
        { crowd.animate(dt); crowd.touch(dt); }
        worst = std::min(worst, clearance(cars[0], a.pos(), a.radius));
    }
    check(worst > -0.04f, "the tail does not pass through them", worst);
    check(a.pos().x - start.x > 0.1f, "it shoves them the way the tail is going",
          a.pos().x - start.x);
}

static void testRunOver(HumanRig& rig) {
    std::printf("\n[a car comes down the road at somebody lying in it]\n");
    std::vector<VehicleSense> cars{ car(Vec3(0, 0, -10.0f), 0.0f, 6.0f) };
    Crowd crowd;
    crowd.init(&rig, 1, 17u, 60.0f);
    crowd.setCars(&cars);
    Actor& a = crowd.actor(0);
    a.ctrl.teleport(Vec3(0.0f, 0.0f, 0.0f));
    standStill(a);
    Character player;
    player.init(Vec3(40, 0, 40), 0.0f);
    const float dt = 1.0f / 60.0f;
    // Put them on the floor first and let them settle there.
    a.fall.knock(a.ctrl, Vec3(0.0f, 0.0f, -3.0f), 0.3f);
    for (int i = 0; i < 20; ++i) { crowd.animate(dt); crowd.touch(dt); }
    const Vec3 lying = a.pos();
    int overs = 0;
    for (int i = 0; i < 60 * 3; ++i) {
        moveCar(cars[0], dt);
        crowd.think(dt, player.state().pos, 0.33f);
        crowd.resolve(player, 0.33f, dt);
        { crowd.animate(dt); crowd.touch(dt); }
        overs += crowd.runOvers();
    }
    check(overs >= 1, "the wheels are felt", (double)overs);
    check(lengthXZ(a.pos() - lying) < 3.0f,
          "but the body is not pushed down the road ahead of the car",
          lengthXZ(a.pos() - lying));
}

// --------------------------------------------------------------- steering --
// Readouts from one run: how close anybody came, how often the collision pass
// had to step in, and how much the headings wobbled.
struct Walk {
    float minGap = 1e9f;        // centre distance minus both radii
    int   contacts = 0;
    int   wobbles = 0;          // turn direction reversals at a real turn rate
    float firstDodgeDist = 0.0f;
};

static void testHeadOn(HumanRig& rig) {
    std::printf("\n[two people walking at each other down the same line]\n");
    Crowd crowd;
    crowd.init(&rig, 2, 21u, 200.0f);
    Actor& a = crowd.actor(0);
    Actor& b = crowd.actor(1);
    a.ctrl.teleport(Vec3(0, 0, -12));
    b.ctrl.teleport(Vec3(0, 0, 12));
    a.ctrl.setYaw(0.0f);
    b.ctrl.setYaw(PI);
    a.goal = Vec3(0, 0, 30);  b.goal = Vec3(0, 0, -30);
    a.goalTimer = b.goalTimer = 1e9f;
    a.idleTimer = b.idleTimer = 0.0f;
    a.gait = b.gait = 0;
    a.foe = b.foe = -1;
    a.buddy = b.buddy = -1;
    a.nerve = b.nerve = 0.0f;               // nobody starts a fight over this

    Character player;
    player.init(Vec3(60, 0, 60), 0.0f);
    const float dt = 1.0f / 60.0f;
    Walk w;
    float lastSignA = 0.0f, lastSignB = 0.0f;
    float passAx = 0.0f, passBx = 0.0f;
    bool dodged = false;
    for (int i = 0; i < 60 * 16; ++i) {
        crowd.think(dt, player.state().pos, 0.33f);
        crowd.resolve(player, 0.33f, dt);
        w.contacts += crowd.contacts();
        const float gap = lengthXZ(a.pos() - b.pos()) - a.radius - b.radius;
        if (gap < w.minGap) {
            w.minGap = gap;
            passAx = a.pos().x;
            passBx = b.pos().x;
        }
        if (!dodged && (std::fabs(a.pos().x) > 0.10f || std::fabs(b.pos().x) > 0.10f)) {
            dodged = true;
            w.firstDodgeDist = gap;
        }
        auto wob = [&](const Actor& p, float& last) {
            const float av = p.ctrl.state().angVel;
            if (std::fabs(av) < 0.25f) return;
            const float s = signf(av);
            if (last != 0.0f && s != last) ++w.wobbles;
            last = s;
        };
        wob(a, lastSignA);
        wob(b, lastSignB);
    }
    check(w.contacts == 0, "they never touch", (double)w.contacts);
    check(w.minGap > 0.12f, "and keep some shoulder room (m)", w.minGap);
    check(w.firstDodgeDist > 3.0f, "the side-step starts metres away, not at the bump",
          w.firstDodgeDist);
    check(w.wobbles <= 6, "one swerve out and one back, no dance", (double)w.wobbles);
    // Both kept right, so they passed left shoulder to left shoulder, and
    // carried on: sixteen seconds at a stroll is well past each other.
    check(a.pos().z > 5.0f && b.pos().z < -5.0f, "and both carried on past each other",
          a.pos().z - b.pos().z);
    // A walks +z, so its right is +x; B walks -z, so its right is -x.
    check(passAx > 0.0f && passBx < 0.0f, "each to their own right", passAx - passBx);
}

static void testMakeWay(HumanRig& rig) {
    std::printf("\n[the player walks straight at somebody standing still]\n");
    Crowd crowd;
    crowd.init(&rig, 1, 29u, 200.0f);
    Actor& a = crowd.actor(0);
    a.ctrl.teleport(Vec3(0, 0, 0));
    a.ctrl.setYaw(HALF_PI);                 // looking off to the side
    standStill(a);
    a.nerve = 0.0f;
    const float yaw0 = a.ctrl.state().yaw;

    Character player;
    player.init(Vec3(0.05f, 0.0f, -9.0f), 0.0f);
    const float r = 0.33f;
    const float dt = 1.0f / 60.0f;
    int contacts = 0;
    float minGap = 1e9f, worstTurn = 0.0f;
    for (int i = 0; i < 60 * 12; ++i) {
        player.update(Vec3(0, 0, 1), 0, dt);
        crowd.think(dt, player.state().pos, r, false, player.state().velocity);
        crowd.resolve(player, r, dt);
        { crowd.animate(dt); crowd.touch(dt); }
        contacts += crowd.contacts();
        minGap = std::min(minGap, lengthXZ(player.state().pos - a.pos()) - r - a.radius);
        worstTurn = std::max(worstTurn, std::fabs(wrapPi(a.ctrl.state().yaw - yaw0)));
    }
    check(contacts == 0, "they step out of the way instead of taking a shoulder",
          (double)contacts);
    check(minGap > 0.02f, "and the player walks past clean (m)", minGap);
    check(lengthXZ(a.pos()) < 1.3f, "a half step, not a walk away (m)", lengthXZ(a.pos()));
    check(worstTurn < 0.35f, "sideways, without turning round (rad)", worstTurn);
}

static void testCrossingStreams(HumanRig& rig) {
    std::printf("\n[two streams of six crossing at right angles]\n");
    Crowd crowd;
    crowd.init(&rig, 12, 33u, 200.0f);
    for (int i = 0; i < 12; ++i) {
        Actor& a = crowd.actor(i);
        const bool east = i < 6;
        const float lane = (float)(i % 6) * 1.25f - 3.1f;
        const float back = -14.0f - (float)(i % 3) * 1.7f;
        a.ctrl.teleport(east ? Vec3(back, 0, lane) : Vec3(lane, 0, back));
        a.ctrl.setYaw(east ? HALF_PI : 0.0f);
        a.goal = east ? Vec3(40, 0, lane) : Vec3(lane, 0, 40);
        a.goalTimer = 1e9f;
        a.idleTimer = 0.0f;
        a.gait = 0;
        a.foe = -1;
        a.buddy = -1;
        a.nerve = 0.0f;
    }
    Character player;
    player.init(Vec3(80, 0, -80), 0.0f);
    const float dt = 1.0f / 60.0f;
    int contacts = 0, through = 0;
    for (int i = 0; i < 60 * 30; ++i) {
        crowd.think(dt, player.state().pos, 0.33f);
        crowd.resolve(player, 0.33f, dt);
        contacts += crowd.contacts();
    }
    for (int i = 0; i < 12; ++i) {
        const Vec3 p = crowd.actor(i).pos();
        if ((i < 6 && p.x > 10.0f) || (i >= 6 && p.z > 10.0f)) ++through;
    }
    std::printf("        (body contacts over the whole crossing: %d)\n", contacts);
    check(contacts < 120, "they thread through rather than shoulder through",
          (double)contacts);
    check(through == 12, "and everybody came out the other side", (double)through);
}

static void testCarAcrossThePath(HumanRig& rig) {
    std::printf("\n[a car parked broadside across somebody's way]\n");
    std::vector<VehicleSense> cars{ car(Vec3(0, 0, 0), HALF_PI, 0.0f) };
    Crowd crowd;
    crowd.init(&rig, 1, 41u, 200.0f);
    crowd.setCars(&cars);
    Actor& a = crowd.actor(0);
    a.ctrl.teleport(Vec3(0.3f, 0, -12));
    a.ctrl.setYaw(0.0f);
    a.goal = Vec3(0.3f, 0, 30);
    a.goalTimer = 1e9f;
    a.idleTimer = 0.0f;
    a.gait = 0;
    a.nerve = 0.0f;
    Character player;
    player.init(Vec3(60, 0, 60), 0.0f);
    const float dt = 1.0f / 60.0f;
    int carContacts = 0;
    float worst = 1e9f;
    float passedAt = -1.0f;
    for (int i = 0; i < 60 * 25; ++i) {
        crowd.think(dt, player.state().pos, 0.33f);
        crowd.resolve(player, 0.33f, dt);
        carContacts += crowd.carContacts();
        worst = std::min(worst, clearance(cars[0], a.pos(), a.radius));
        if (passedAt < 0.0f && a.pos().z > 4.0f) passedAt = (float)i * dt;
    }
    check(passedAt > 0.0f && passedAt < 16.0f, "they get past it (s)", passedAt);
    check(carContacts == 0, "without once leaning on the bodywork", (double)carContacts);
    check(worst > 0.10f, "and with room to spare (m)", worst);
}

int main() {
    HumanRig rig;
    rig.build();

    testContactGeometry();
    testPlayerIntoParkedCar(rig);
    testRiderIsLeftAlone(rig);
    testCreepingCar(rig);
    testHitAtSpeed(rig);
    testSwingingTail(rig);
    testRunOver(rig);
    testHeadOn(rig);
    testMakeWay(rig);
    testCrossingStreams(rig);
    testCarAcrossThePath(rig);

    std::printf("\n%s\n", g_fail ? "FAILURES" : "all good");
    return g_fail ? 1 : 0;
}
