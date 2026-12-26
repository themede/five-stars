// =============================================================================
//  Crowd.h - other people in the world.
//
//  Every NPC is a full Character + Locomotion, exactly like the player: same
//  momentum model, same gait, same foot IK, same fists. They differ only in who
//  feeds them a movement direction - here it is a small steering brain instead
//  of WASD.
//
//  Nobody here is the same size. Each actor carries its own Physique - a height
//  and a weight - and its own rig built at that height, and every system reads
//  those numbers rather than a constant: how fast they walk, how long a stride
//  is, how much room they take up, who shoulders whom aside, how quickly they
//  go over when they are hit, how far they can reach with a fist and how hard
//  it lands when it gets there.
//
//  Bodies are upright circles in XZ. Collision is positional: everyone gets
//  pushed apart by the overlap, weighted by mass, and the velocity component
//  driving into the contact is cancelled so nobody grinds against a wall.
//  A contact that arrives with speed is not just a slide: the cancelled
//  inward speed (or the closing speed of a tackle) is an impulse, and
//  Knockdown::hit decides whether that is a shove, a stagger or the pavement.
// =============================================================================
#pragma once
#include <vector>
#include <cstdint>
#include "Character.h"
#include "Physique.h"
#include "../anim/Locomotion.h"
#include "../anim/Carriage.h"
#include "../anim/Knockdown.h"
#include "../anim/Melee.h"
#include "../touch/BodyContact.h"
#include "../touch/Brush.h"
#include "../touch/Fist.h"
#include <memory>
#include "../anim/Skeleton.h"
#include "../touch/Underfoot.h"
#include "Pedestrian.h"
#include "WetBody.h"

namespace pm {

class BodyWounds;

// Axis aligned world block. Only blocks that actually sit at body height are
// solid - a high roof is something you walk under, not into.
struct Obstacle {
    static constexpr float kFloorMax = 2.70f;   // the top of anything lower can be stood on: 1.35 of a man of 1.96 m and a bit
    Vec3 center, half;
    bool deck = false;          // a piece of a road in the air: a level box round a slope
    float land = 0.0f;          // how high the street is here: main sets it, on the hills of New York
    bool blocksBody() const {
        float top = center.y + half.y - land, bottom = center.y - half.y - land;
        return top > 0.35f && bottom < 1.20f;
    }
    // The same for a body whose feet are not on the street: what is under a step's
    // height is walked onto, and what hangs over its head is walked under.
    bool blocksBodyAt(float feet, float step) const {
        if (deck) step += 0.8f;
        return center.y + half.y > feet + step && center.y - half.y < feet + 1.75f;
    }
};

// What one punch did. The caller usually wants the entity and whether it
// landed; the rest is there so a HUD or a sound can tell a jab from a hook
// that put somebody on the pavement.
struct PunchHit {
    int   by = -1;             // who threw it, 0 = the player
    int   entity = -1;         // who took it, -1 = nobody was in the way
    bool  guarded = false;
    bool  staggered = false;
    bool  knockedDown = false;
    float damage = 0.0f;
    float took = 0.0f;         // health it really cost them: nothing left, nothing taken
    bool  fatal = false;       // this one took the last of it
    Vec3  where;
};

// The player's body for the fists: entity 0 is not in the crowd. All of it lives
// in main and outlives the crowd.
struct CrowdPlayer {
    const HumanRig* rig = nullptr;
    const Physique* phys = nullptr;
    Pose*      pose = nullptr;
    Melee*     fists = nullptr;
    FistState* aim = nullptr;
    float      yaw = 0.0f;              // refreshed every frame
    bool       hands = false;           // unarmed and free to fight
    bool       present = true;          // a body in the street: not in a car
};

// What a push between two people is worth: docs/touch/bump.md, "Numbers".
struct PushConfig {
    float felt    = 0.40f;      // m/s given to the body: under this it is a shoulder, Brush's
    float legs    = 1.15f;      // whoever runs into you goes on pushing: a bit over the plain share
    float most    = 3.0f;       // m/s, nobody hands over more on foot: a fall, not a flight
    float runs    = 2.4f;       // m/s: a pedestrian this fast runs into people, slower ones go round
    float aside   = 0.70f;      // m/s: pressed on, they step out of his way this fast
    float again   = 0.70f;      // s before they can be run into anew: one meeting is one push
    float player  = 0.70f;      // of his own share the player really loses
    float barge   = 0.62f;      // of his pace the player keeps through whoever he has pushed, from a jog on
    float past    = 0.75f;      // ... and how far aside he sends them, of the way ahead
    float cross   = 0.45f;      // m/s of push they still have something to say about
};

struct Actor {
    Physique   phys;            // how tall, how heavy - the source of the rest
    HumanRig   rig;             // ... and a skeleton built at that height
    Character  ctrl;
    Locomotion loco;
    FigureShape shape;          // muscle and fat; ordinary until somebody rolls one
    Carriage   carriage;        // how that body carries itself
    LocoConfig gaitOwn;         // as rolled at birth, before the carriage
    MoveConfig moveOwn;
    uint32_t   ownWalk = 0;     // habits of their own
    Knockdown  fall;            // owns the body while it is off its feet
    Underfoot  under;           // the feet over whoever lies in the way
    Melee      fists;
    Brush      brush;           // shoulders, arms and head against other people
    FistState  aim;             // what the fists are aimed at, on a living body
    // The part that was hit gives way. By pointer, so that who includes the
    // crowd does not include body/HitReact.h with it.
    // Empty = no reaction; the contact and the count do not need it.
    std::shared_ptr<HitReact> react;
    Pose       pose;
    std::vector<Mat4> bones;

    int   entity = -1;          // id used by the weapon world
    int   meshVariant = 0;
    float radius = 0.30f;

    // steering
    Vec3  goal;
    float goalTimer = 0.0f;
    float idleTimer = 0.0f;
    bool  held = false;         // stands where they are, for staged pictures; hit, they still fight or run
    bool  unaware = false;      // on the phone: does not see anybody coming
    Vec3  heldGo;               // ... or walks this way at this speed, m/s
    int   gait = 1;
    float speedMul = 1.0f;
    // What the legs are actually being asked for, after the avoidance has had
    // its say: a velocity in units of this gait's speed, eased rather than
    // snapped, so a side-step is a curve and not a twitch. Its length is the
    // throttle - it shrinks through a reversal, which is the pivot.
    Vec3  steer;
    float steerPace = 1.45f;    // ... and that speed, m/s
    float passBias = 0.0f;      // which way round the last obstacle, + = right
    // Which side each of the people met lately is being passed on. Decided once
    // per meeting: chosen anew every frame, two shoulders swap sides for ever.
    struct Pass { int who = -1; float side = 0.0f; float t = 0.0f; };
    Pass  passing[6];
    Vec3  aside;                // the step aside being taken, m/s, eased
    float easeOff = 1.0f;       // ... and how far the pace is held back, eased
    Vec3  passAt;               // ... and where that obstacle stands
    // The boxes standing about, by index: see Crowd::avoidance.
    std::vector<int> nearBy;
    const std::vector<Obstacle>* nearFrom = nullptr;
    size_t nearOf = 0;
    Vec3  nearAt;
    float nearReach = 0.0f;
    int   nearAge = 0;
    float stuckT = 0.0f;        // seconds pushing without getting anywhere
    float carHitT = 0.0f;       // seconds before a car can hit them again
    int   hitByRider = -1;      // who was driving whatever hit them THIS frame
                                // (0 = the player): a witness wants a culprit
    float lookClock = 0.0f;     // drives the idle glance round, per person
    bool  lookTraffic = false;  // the head is on the road this frame ...
    float lookYaw = 0.0f;       // ... at this world yaw. The HEAD: a person at
                                // a kerb looks both ways, they do not swivel
                                // on the spot like a lawn sprinkler

    // The town brain. It replaces the wander above whenever the crowd has been
    // given a pavement network to live on: same body, same controller, a
    // different answer to "which way".
    Ped   ped;

    // reactions
    float health = 100.0f;
    float fleeTimer = 0.0f;
    Vec3  fleeFrom;
    Vec3  fleeDir;              // the way out they picked ...
    float fleePick = 0.0f;      // ... and seconds until they look again
    float scareT = 0.0f;        // seconds until a shot they heard sinks in
    Vec3  scareFrom;

    // fighting
    float nerve = 0.5f;         // 0 = runs from everything, 1 = swings at anyone
    int   buddy = -1;           // entity they walk with, -1 = alone
    int   foe = -1;             // entity being fought, -1 = nobody
    float foeTimer = 0.0f;      // how much longer they are interested
    float punchTimer = 0.0f;    // the beat between their punches
    float baseStepSpeed = 2.6f; // what their balance is worth when unhurt
    float pushedT = 0.0f;       // s until the same push counts again
    float upset = 0.0f;         // how hard they were pushed, m/s, until they are steady again
    float huffT = 0.0f;         // s left of standing there and asking what that was ...
    float huff = 0.0f;          // ... 0..1, the arms of it
    Vec3  huffAt;               // ... of whom, world
    int   huffWho = -1;
    Vec3  glanceAt;             // who they just bumped, world
    float glanceT = 0.0f;       // seconds left looking there

    // The rain: how wet they are and what they are doing about it.
    RainMind rain;

    float mass() const { return phys.mass; }
    Vec3 pos() const { return ctrl.state().pos; }
    // Where a punch to the body lands on this person - it follows their size,
    // so a short person is hit in the chest by the same punch that catches a
    // tall one in the ribs.
    float chestHeight() const { return phys.height * 0.72f; }
};

class Crowd {
public:
    // The mesh they are drawn with has finger joints: fists are the drawer's work.
    bool fingers = false;
    // `meshRig` is the rig the body MESH was built around. Each actor builds
    // its own rig at its own height and the mesh is scaled onto it, so one
    // mesh covers every body in the crowd.
    void init(HumanRig* meshRig, int count, uint32_t seed, float areaRadius);

    void setObstacles(const std::vector<Obstacle>* obs) { m_obs = obs; }
    // A world with floors above floors: boxes are walls by the height of the feet
    // beside them, and one lower than `step` is walked onto. 0 is the flat rule.
    void setStep(float step) { m_step = step; }

    // Give the crowd a town to live in. Without it they wander a circle the way
    // they always did - which is still what an empty world wants. With it every
    // one of them becomes a pedestrian: pavements, routes, crossings and gap
    // acceptance (src/game/Pedestrian.h).
    //
    // `walk` is deliberately not const. People write what they are doing onto
    // the crossing they are using, and the drivers read it there - that one
    // handshake is the whole of the traffic's knowledge of the crowd.
    void setCity(WalkNet* walk, const RoadNet* net,
                 const std::vector<VehicleSense>* cars);

    // Every car on the street as a solid (src/game/CarContact.h): the player's,
    // the traffic's, a remote player's, a wreck. setCity() already hands the
    // same list over; this is the door for a world with cars and no pavements.
    // A car is never a ghost again - standing or moving, it pushes bodies out
    // of itself, carries the ones it leans on, and a bumper that arrives with
    // speed goes to the knockdown solver exactly once per hit.
    void setCars(const std::vector<VehicleSense>* cars) { m_city.cars = cars; }

    // The player is inside something - driving, climbing in, riding in a cab.
    // Their body is a seat then, not somebody on the street: a traffic car
    // that T-bones the driver's door has hit the CAR, and it must not also
    // knock the driver over inside it.
    void setPlayerAboard(bool aboard) { m_playerAboard = aboard; }
    // The body the player is drawn with, so that people step over it too; set
    // every frame before resolve(). Null: the player is out of it (swimming, in
    // a car). `raised` is their Underfoot::raised().
    void setPlayerGround(const HumanRig* rig, Pose* pose, float raised) {
        m_playerRig = rig; m_playerPose = pose; m_playerRaised = raised;
    }
    const FloorPeople& floor() const { return m_floor; }
    // Who met whom in the last resolve(). a and b are actor numbers; count() is the player.
    const std::vector<BodyTouch>& touches() const { return m_bodies.touches(); }

    // The same (user, x, z) height the player's gait already reads. Without
    // it every NPC sole sits on one plane, so a beach or a kerb is walked
    // as if it were a floor.
    void setHeightQuery(Locomotion::HeightFn fn, void* user);
    void setLidQuery(Knockdown::HeightFn fn, void* user);

    // The same Ground the player already samples. Height, normal and feel
    // come from it so a beach walk is a beach walk for everybody, not a
    // yard with a different Y.
    void setGround(const Ground* g) { m_ground = g; }
    // What carries people who fall (game/CrowdFall.h), made by the game. After init().
    using FallMaker = std::shared_ptr<FallBody> (*)(void* user, Actor& a);
    void setFallBodies(FallMaker make, void* user);
    // How people get up (body/Rise.h, made by the game). Again whenever a body changes size.
    using RiseMaker = std::shared_ptr<RiseHook> (*)(void* user, const Actor& a);
    void setRise(RiseMaker make, void* user);
    // How a trip or a slip is caught (body/Recover.h). Same rules.
    using StepMaker = std::shared_ptr<StepHook> (*)(void* user, const Actor& a);
    void setSteps(StepMaker make, void* user);
    void setWeatherTraction(float t) { m_weatherT = clampf(t, 0.05f, 1.20f); }
    void setWind(const Vec3& airVel) { m_wind = Vec3(airVel.x, 0.0f, airVel.z); }
    void setRain(float r) { m_rain = saturate(r); }
    // The rain and the street's water, person by person. Null, or `on` false
    // with everybody dry: the crowd is what it was without it, to the last bit.
    // With it setRain() is not read: a roof is over somebody, not over all.
    void setRainWorld(const RainWorld* w) { m_wetWorld = w; }
    // Once a frame, when every wheel and shoe has pushed its water: who was
    // standing in the way of it.
    void meetSpray(float dt);

    // Spread everybody over the pavements around a point, as a starting state.
    void populate(const Vec3& around, float radius);

    // Whoever has been left far behind comes back, out of sight, in front of
    // the player - the same trick the traffic plays with cars and for the same
    // reason: a town is only alive where somebody is looking. Does nothing
    // until the crowd has been given a town.
    void stream(const Vec3& viewPos, const Vec3& viewFwd);

    // 1. steering + controller. Positions are not final yet.
    // `playerDown` is the player on the floor or on the way there - not a
    // stagger. Same rule the crowd already lives by: nobody kicks a body
    // that is already down. `playerVel` is what lets people read where the
    // player is GOING: the avoidance is a prediction, not a force field, and
    // a prediction of somebody sprinting at you needs their speed.
    void think(float dt, const Vec3& playerPos, float playerRadius,
               bool playerDown = false, const Vec3& playerVel = Vec3());

    // 2. push everybody apart, player included, then out of the world blocks.
    // `playerFall` is optional so a headless test can still drive the
    // separation without owning a knockdown solver. When it is given, a
    // wall slam or an NPC sprinting into the player runs the balance race.
    void resolve(Character& player, float playerRadius, float dt,
                 Knockdown* playerFall = nullptr);

    // 3. animate on the corrected positions, so the feet never lag a push.
    void animate(float dt);
    // 3b. shoulders, arms and heads of whoever is close, the player included
    //     (null = nobody), then the matrices to draw with. After everybody's
    //     gait and fists, the player's too.
    void touch(float dt, const BrushBody* player = nullptr);

    // 4. every fist that is live this frame against every body in its way -
    //    the player's fists against the crowd, and the crowd's against the
    //    player. Runs after animate() for the same reason resolve() runs after
    //    think(): a punch is thrown by the pose, so the pose has to exist.
    //    What the player took is already off `playerHealth` when it returns.
    void  resolveFight(Character& player, Knockdown& playerFall, Melee& playerFists,
                       const Physique& playerBody, float& playerHealth,
                       BodyWounds* playerWounds = nullptr);
    // Every blow the last resolveFight() landed, and whose it was: the crowd
    // fights among itself, so a health bar that went down names nobody.
    const std::vector<PunchHit>& punches() const { return m_punches; }

    // Without it nobody can hit the player and the player aims at nothing.
    void setPlayerBody(const CrowdPlayer& p);
    // The button: at whoever stands before the camera, else at the air.
    // A shot at `at` that carries `radius` metres: those near run from it.
    void alarm(const Vec3& at, float radius);
    void playerPunch(bool heavy, const Vec3& look);
    // Every frame before the player's Melee::update.
    void playerAim(float dt);
    // And after it, on the finished pose: what a blow did to them.
    void playerReact(float dt);

    // One strike against the crowd, from whoever threw it. Exposed because the
    // player is not in the crowd and has to come in through the front door.
    PunchHit resolvePunch(int attacker, const Vec3& attackerPos, float attackerMass,
                          const Melee::Strike& s);

    // A round landed on this entity. The knockback and the flee direction are
    // taken from where the shot came from. `impulse` is optional: when it is
    // a real shove (a bullet, not a parked nudge) the feet run the same
    // race a punch already uses.
    void applyHit(int entity, const Vec3& shooterPos, float damage,
                  Vec3 impulse = Vec3());

    // Something big arrived: a car, or someone running flat out. `dv` is the
    // velocity it handed over and `height` is where it caught them - a bumper
    // at the shins puts a body down very differently from a shoulder in the
    // chest, so both matter. Returns true if they actually went down.
    bool knockDown(int entity, const Vec3& dv, float height);

    // How many are on the ground, and how many are still upright but no longer
    // in control of it - readouts, not state.
    int down() const;
    int staggering() const;
    int fighting() const;

    // What the world and the parked cars took out of the player in the last
    // resolve(), m/s, and which way it faced. 0 = he touched nothing.
    float       playerInto() const { return m_playerInto; }
    const Vec3& playerWall() const { return m_playerWall; }

    // Separations applied last resolve() - a debug readout, not state.
    int    contacts() const { return m_contacts; }
    // Of those, how many were against a car; how many cars actually hit
    // somebody hard enough to run the balance race; and how many rolled over
    // somebody already lying in the road. Readouts, all of them.
    int    carContacts() const { return m_carContacts; }
    int    carHits() const { return m_carHits; }
    int    runOvers() const { return m_runOvers; }

    // Nearest person in front, chest-high. Standing still in a street is
    // not staring at the boom: it is looking at whoever is there.
    bool attention(const Vec3& from, float yaw, float maxDist, Vec3& outDir) const;

    int    count() const { return (int)m_actors.size(); }
    Actor& actor(int i) { return m_actors[i]; }
    const Actor& actor(int i) const { return m_actors[i]; }
    Actor* find(int entity);

    float areaRadius = 26.0f;

    PushConfig push;

    // Readouts, not state: how many are in the roadway this instant, and how
    // many are stood at a kerb waiting to be.
    int   inRoadway() const;
    int   waitingToCross() const;

private:
    float rnd01();
    float rndRange(float a, float b);
    Vec3  pickGoal();
    bool  canPlace(const Actor& actor, const Vec3& spot) const;
    // `outTop`: how high above the feet the thing that took the most ends.
    float pushOutOfWorld(Character& c, float r, Vec3* outN = nullptr, float* outTop = nullptr);
    // Who ran into whom this frame, and what it does to both (docs/touch/bump.md).
    void  pushes(Character& player, float playerMass, Knockdown* playerFall);
    bool  runsBlind(const Actor& a) const;
    void  steady(Actor& a);             // on their feet again after a push
    void  pushOutOfRoad(Actor& a);
    void  meetCars(Character& body, float radius, Knockdown* fall,
                   int entity, Actor* actor, float dt, float& hitT);
    void findRoomAtKerb(Actor& a) const;
    Vec3 wayOut(const Actor& a) const;
    Vec3 alongFaces(const Actor& a, Vec3 step, const Vec3& dir) const;
    Vec3  avoidance(Actor& a, int self, const Vec3& want, float pace,
                    const Vec3& playerPos, const Vec3& playerVel,
                    float playerRadius, float& brake, float& passBias,
                    float horizon = 3.2f) const;
    void  startFight(Actor& a, int foe, const Vec3& foePos);
    // The rain, all in one place at the end of Crowd.cpp.
    bool  raining() const { return m_wetWorld && m_wetWorld->on; }
    void  feelRain(Actor& a, float dt);
    bool  rainErrand(Actor& a, float dt, const Vec3& p, Vec3& desired, int& gait, float& stroll);
    void  leaveShelter(Actor& a, float again);
    float roundPuddle(Actor& a, const Vec3& dir, float pace, bool keepKerb, float dt) const;
    void  rainArm(Actor& a, float dt);
    void  plantOnGround(Actor& a);
    bool  shapeOf(int entity, BodyShape& out);
    void  skin(Actor& a);
    void  offended(Actor& a, int attacker, const Vec3& attackerPos, float attackerMass,
                   const PunchHit& h);

    HumanRig* m_rig = nullptr;          // the mesh's rig, not anybody's body
    Locomotion::HeightFn m_heightFn = nullptr;
    void* m_heightUser = nullptr;
    Knockdown::HeightFn m_lidFn = nullptr;
    void* m_lidUser = nullptr;
    const Ground* m_ground = nullptr;
    float m_weatherT = 1.0f;
    float m_rain = 0.0f;
    const RainWorld* m_wetWorld = nullptr;
    Vec3  m_wind;
    std::vector<Actor> m_actors;
    const std::vector<Obstacle>* m_obs = nullptr;
    float m_step = 0.0f;
    PedWorld m_city;
    uint32_t m_rng = 1u;
    int m_contacts = 0;
    int m_carContacts = 0, m_carHits = 0, m_runOvers = 0;
    float m_playerCarHitT = 0.0f;
    float m_playerInto = 0.0f;
    Vec3  m_playerWall;
    bool  m_playerAboard = false;
    FloorPeople m_floor;                 // who is on the ground, this frame
    std::vector<FloorMan> m_floorMen;
    const HumanRig* m_playerRig = nullptr;
    Pose*           m_playerPose = nullptr;
    Pose            m_noPose;            // whoever has none is a cylinder
    BodyParting     m_bodies;
    float           m_playerPushedT = 0.0f;
    struct { bool on; Vec3 at, n; float dv; Vec3 face; } m_playerJolt = {};     // for the player's Brush, in touch()
    std::vector<BrushBody> m_brushBodies;
    float           m_playerRaised = 0.0f;
    Vec3 m_playerPos;
    CrowdPlayer m_hero;
    std::shared_ptr<HitReact> m_heroReact;
    int   m_heroFoe = -1;
    std::vector<PunchHit> m_punches;     // of the last resolveFight
    float m_dt = 1.0f / 60.0f;          // of the last animate, for resolveFight
};

} // namespace pm
