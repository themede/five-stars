// =============================================================================
//  Traffic.h - the cars that are not the player's.
//
//  Twenty five cars driving a city cannot each be a full Vehicle: that is four
//  Pacejka tyres, a powertrain and a hundred sub steps a second, for a car the
//  player will look at for four seconds through a windscreen. So a traffic car
//  is a SCALAR ON A LANE - a LaneRef and a distance along it - and everything a
//  driver does is one dimensional:
//
//     how fast do I want to go        desired speed, from the limit and a temper
//     how fast may I go               IDM, against the gap to whatever is ahead
//     what counts as ahead            the car in front, a red light, a wreck,
//                                     the player's car, somebody in the road
//     should I be in another lane     a slow leader, a gap to move into
//     what happens when that fails    the car stops being a scalar on a lane and
//                                     becomes a free body sliding across one
//                                     (locked-wheel Coulomb, the ground it is on)
//
//  That last line is the whole accident model. A crash takes a car OFF the rail:
//  from then on it has a velocity and a yaw rate, it slides to a stop wherever
//  the physics leaves it, and it stays in its lane's queue as something with a
//  speed of zero - so the cars behind queue up and then pull out around it with
//  the overtaking code that was already there. Nothing special is needed to make
//  traffic cope with a pile up.
//
//  The car in front is found through per-lane queues rebuilt every frame, so a
//  follower never searches more than its own lane and the one it is turning
//  into. A car in a junction registers in the lane it came FROM, at a distance
//  past the end of it, which is what makes "the car ahead is in the junction"
//  fall out of the same scan as "the car ahead is in my lane".
//
//  Units are SI. Simulation is in Traffic.cpp and touches nothing but the road
//  network; the meshes and the drawing are in TrafficRender.cpp.
// =============================================================================
#pragma once
#include <cstdint>
#include <functional>
#include <string>
#include <vector>
#include "../core/Math.h"
#include "../world/Roads.h"
#include "../world/Sidewalks.h"
#include "../vehicle/Chassis.h"
#include "DriversWill.h"
#include "CarRain.h"

namespace pm {

class Ground;
class StreetWater;

// `who` of a traffic wheel's WaterHit: this, plus its place in the list this frame.
constexpr int kTrafficWaterId = 1000;

// Something that is not a traffic car but that a traffic car still has to brake
// for: the player's car, a body in the road, a prop. The game fills these in
// once a frame - the traffic module deliberately knows nothing about any of it.
struct TrafficObstacle {
    Vec3  pos;                  // centre, world
    Vec3  vel;
    float radius = 1.0f;        // footprint in the ground plane
    int   id = -1;              // handed back on an impact, so the game knows who
    bool  vehicle = false;      // a car is worth crashing into; a person is not
    // A crate, a door on the asphalt. The car does not go under it: two
    // masses exchange, and the game throws the box with the joules we hand
    // back. Default mass is a person, so an unset field stays the old body.
    bool  movable = false;
    bool  stays = false;        // a vehicle that means to stand where it is: go round it
    bool  behind = false;       // a person who stands behind cones: nobody waits for him
    float mass = 70.0f;
    // A car is not a circle. Set these and it is met as the box it is - the
    // same rectangle test two traffic cars already use on each other. A
    // circle round a car is a metre too wide at the doors and half a metre
    // short at the bumpers, which is exactly where cars touch. `radius`
    // stays the bounding circle for the look-ahead.
    Vec3  fwd = Vec3(0, 0, 1);
    float halfLength = 0.0f;    // 0 = use the circle
    float halfWidth  = 0.0f;
};

// What a traffic car ran into this frame. Energy is in joules, which is the
// currency the damage engine already deals in, so a collision with the player's
// car can be handed straight to it.
struct TrafficImpact {
    int   car = -1;             // the traffic car involved
    int   other = -1;           // the other traffic car, or -1
    int   obstacleId = -1;      // TrafficObstacle::id, or -1
    Vec3  point;
    Vec3  normal;               // out of what was hit, towards `car`
    Vec3  dir;                  // the way the energy travelled
    float speed  = 0.0f;        // closing speed at the contact, m/s
    float energy = 0.0f;        // J
    float mass   = 0.0f;        // effective mass behind it
    // A lean, not a crash: a bumper pressed into a door at a crawl. Nothing is
    // dented, but the two boxes still overlap, and `depth` is how far the
    // OBSTACLE has to move along -normal to stop overlapping. The traffic car
    // has already taken whatever share its rail lets it take.
    bool  soft   = false;
    bool  shared = false;       // soft, and the other one took its part of the speed: `mass` is what is left to answer for
    float depth  = 0.0f;
};

enum class DriveState : int {
    Cruise = 0,      // in its lane, following whatever is in front
    Changing,        // moving over, either to overtake or to get back in
    Wrecked          // off the rail: a free body with a velocity and a spin
};

// Where somebody with a destination goes at the junction ahead (FlowPilot.h). Without one a
// car throws dice there.
struct TrafficOrder {
    bool on = false;
    int  node = -1;                      // the junction it is for
    int  link = -1, dir = 0, turn = -2;  // out of it this way
    int  lane = -1;                      // the lane they would like now, for what comes after; -1: any
    bool over = false;                   // ... although there is nothing to do at the junction: to the kerb
    float stop = -1.0f;                  // metres along the lane where the middle of the car is to stand; -1: nowhere
    int  blink = 0;                      // 1 for the kerb, 2 hazards
    float around = 0.0f, aroundTo = 0.0f;            // beside the lane by so much, past whatever stands as far as there (FlowNarrow.h)
    bool waits = false;                  // ... or lets the others by first
    bool keepOut = false, pushOn = false;            // of a junction that has locked; and on through it (FlowJam.h)
};

struct TrafficCar {
    uint32_t   id = 0;          // its own for as long as it is there: numbers move up, this stays
    TrafficOrder order;
    // Out in the middle of the junction, wheels straight, for a gap to turn left through (cfg.thinks).
    bool       poised = false;
    float      poisedFor = 0.0f;
    float      looked = 0.0f, exitShut = 0.0f;              // past the corner: until the next look, and for how long something has stood there
    bool       exitFull = false;
    float      holdAt = 0.0f;   // metres into the curve where it waits
    bool       missed = false;  // was not in the lane for its turn when it came to it
    bool       holds = false;   // stands inside a junction because he means to: for a gap, for people on the crossing
    bool       wide = false;    // out of its lane round something, or on the way back
    bool       kept = false;    // wrecked, and somebody is seeing to it: not forgotten until then
    DriverWill will;            // what whoever is at the wheel wants (Drivers.h)
    DriverSees sees;            // ... and has to go by
    float      skew = 0.0f;     // still crooked in its lane after a knock, radians
    bool       leans = false;   // off the middle of its lane by its own will, or on the way back to it
    // Of another stock than the seven kinds: what it is there, -1 for none (Traffic::dress).
    int      model = -1, modelLook = 0;
    // ---- where it is on the network ----------------------------------------
    LaneRef  lane;              // the lane it belongs to (the one it is leaving,
                                // while it is changing lanes)
    float    s = 0.0f;          // metres along the current span
    bool     inJunction = false;
    int      node = -1;         // junction it is in, or the one it is aiming at
    bool     claimed = false;   // holds the right of way at an unsignalled node
    bool     entering = false;  // committed to the junction ahead, not in it yet
    LaneRef  nextLane;          // picked on the approach, before the turn
    PathSpan conn;              // the curve through the junction
    float    turnCap = 99.0f;   // what that curve can be taken at, m/s

    // ---- motion -------------------------------------------------------------
    Vec3  pos;                  // centre of mass, world
    float yaw = 0.0f;
    float pitch = 0.0f;         // nose up, radians: a ramp's slope
    float speed = 0.0f;         // along the path, m/s
    float accel = 0.0f;
    float lateral = 0.0f;       // offset from the lane centre, m
    float lateralRate = 0.0f;

    // ---- the manoeuvre ------------------------------------------------------
    DriveState state = DriveState::Cruise;
    int   targetIndex = 0;      // lane index it is moving into
    float changeT = 0.0f;       // 0..1 through the change
    float changeFrom = 0.0f, changeTo = 0.0f;
    float cooldown = 0.0f;      // no second lane change until this runs out
    float patience = 0.0f;      // seconds held up behind somebody slow
    float blinker = 0.0f;       // -1 left, +1 right, 0 off, 2 = hazards
    int   intentTurn = -2;      // -1 left, 0 straight, +1 right, -2 = not yet
    float horn = 0.0f;          // seconds left of a honk
    float blockWait = 0.0f;     // how long a body has been sat in the way
    float clock = 0.0f;         // seconds alive, for the blinker flash
    float scare = 0.0f;         // seconds of extra caution after a near miss
    float claimHold = 0.0f;     // how long this claim has been sat on

    // ---- the driver ---------------------------------------------------------
    float desiredSpeed = 14.0f;
    float temper = 1.0f;        // that, as a share of the limit where they started
    float aggression = 0.5f;    // 0 = timid, 1 = tailgates and takes gaps
    bool  reckless = false;     // runs a yellow it should have stopped for
    float reaction = 0.6f;      // seconds between the road changing and this
                                // driver doing anything about it
    float peopleWait = 0.0f;    // on a green, held by those who walk over
    float peopleGo = 0.0f;      // on his way between them: seconds in which only somebody right before him stops him
    float startWait = 0.0f;     // how long they have been sat at a standstill
                                // with a reason to move

    // ---- the car ------------------------------------------------------------
    CarKind kind = CarKind::Hatchback;
    Vec3  paint = Vec3(0.6f, 0.6f, 0.62f);
    float halfLength = 2.1f, halfWidth = 0.9f;
    float cgHeight = 0.52f;
    float wheelBase = 2.6f;
    float wheelRadius = 0.32f;
    float mass = 1350.0f;
    float wheelSpin = 0.0f;
    float steer = 0.0f;         // front wheel angle, radians, for the render
    float brakeLight = 0.0f;    // 0..1

    // ---- in the rain (TrafficWater.cpp) -------------------------------------
    float track = 1.55f, tyreWidth = 0.21f;
    float toFront = 1.3f;       // centre of mass to the front axle
    Vec3  wheelWas[4];          // where each stood last frame ...
    bool  rolled = false;       // ... if it did
    float wading = 0.0f;        // m/s^2 the water in front of the wheels takes
    float afloat = 0.0f;        // 0..1 of the grip gone to standing water
    float puddleMM = 0.0f;      // the deepest the driver sees ahead, and how far off
    float puddleGap = 0.0f;
    BodyWater wet;              // on the body, for CarRain

    // ---- once it has gone wrong ---------------------------------------------
    Vec3  vel;                  // free body velocity while wrecked
    float yawRate = 0.0f;       // rad/s, + = right. On the rail it is the path's
                                // curvature times the speed, so a car turning a
                                // corner swings its tail at whoever is on the kerb
    float damage = 0.0f;        // 0..1, how hard it was hit
    float wreckAge = 0.0f;      // seconds since the crash
    bool  stray = false;        // parked until somebody drove into it: a wreck with nobody inside and no lane

    Vec3  forward() const { return Vec3(std::sin(yaw), 0.0f, std::cos(yaw)); }
    Vec3  right()   const { return Vec3(std::cos(yaw), 0.0f, -std::sin(yaw)); }
    bool  wrecked() const { return state == DriveState::Wrecked; }
};

struct TrafficSettings {
    int   maxCars   = 26;
    bool  thinks    = false;     // give way to oncoming cars on a left turn, share crossings by the lane, obey orders (stream `flow`)
    float room      = 0.0f;      // metres of lane near the eye for each car, so that one long bridge does not get them all; 0: not asked
    // The ring new cars appear in, and how far away they are taken out again.
    float spawnMin  = 55.0f;
    float spawnMax  = 135.0f;
    float despawn   = 170.0f;   // gone at any angle past this
    float behind    = 90.0f;    // ... or this, once it is out of the view cone
    float viewCos   = 0.40f;    // what counts as "in front of the camera"
    float popDist   = 90.0f;    // a car may appear in view from here out
    // On a highway a driver plans further ahead and moves over more slowly.
    float fastLook  = 170.0f;   // m of road scanned for the car in front
    float fastPlan  = 420.0f;   // m before the exit at which they pick it
    float fastChangeTime = 2.6f;

    // The car following model (IDM).
    float minGap    = 2.4f;     // bumper to bumper at a standstill, m
    float headway   = 1.15f;    // seconds of gap a driver keeps
    float accelMax  = 2.8f;     // m/s^2
    float brakeComf = 4.0f;     // m/s^2, what a driver plans with
    float brakeMax  = 9.5f;     // ... and what they use when surprised

    float changeTime   = 1.5f;  // seconds to move over one lane
    float changeWait   = 3.0f;  // cooldown afterwards
    float crashSpeed   = 2.0f;  // closing speed that turns a bump into a crash
    float wreckLife    = 26.0f; // seconds before a wreck is towed away
    float recklessFrac = 0.12f; // share of drivers who will run a yellow
    float turnLatAccel = 3.2f;  // m/s^2 they are willing to corner at

    // The driver is not a servo. `accelLag` is how fast the right foot itself
    // moves, and react* is the pause between the road in front changing and a
    // stopped driver doing anything about it - the reason a queue at a green
    // pulls away as a wave rather than as a block. Neither of them ever delays
    // the brake: hesitating before a brake is a different sort of realism.
    float accelLag = 5.5f;      // 1/s
    float reactMin = 0.35f;
    float reactMax = 1.05f;

    // A wet road, on top of what the grip already says. Nobody measures grip:
    // they see the shine and the spray, go slower, and leave more room.
    float wetSpeed   = 0.92f;   // of the speed they would like
    float rainSpeed  = 0.92f;   // ... in a downpour, for what they cannot see
    float wetHeadway = 1.45f;   // times the gap
    float wetBrake   = 0.65f;   // times the braking they plan with: earlier, softer
    float deepMM     = 12.0f;   // what is worth slowing down for
};

class Traffic {
public:
    void init(RoadNet* net, uint32_t seed = 0x7A4F1Cu);
    void clear();
    void clearShut();            // whoever is inside a closed road: when the game starts in the middle of a parade

    // Everything that is not traffic but is still in the way. The pointer is
    // kept, not the contents: the game refills the vector each frame.
    void setObstacles(const std::vector<TrafficObstacle>* obs) { m_obs = obs; }

    // Where in the road somebody might be. This is the ONLY thing the traffic
    // is ever told about people on foot, and it is not told that they are
    // people: a crossing in use is a stationary car on the stop line, which is
    // the same object a red light already is (src/world/Sidewalks.h). The
    // pointer is kept, not the contents - the flags on it are live.
    void setCrossings(const std::vector<Crossing>* xs) { m_cross = xs; }

    // How much grip the road is offering, 1 = dry. The weather feeds the same
    // number to the player's car and to the character's feet; here it comes off
    // the speed drivers choose, the gap they keep and the corner they take.
    // A wreck reads it as Coulomb on locked rubber, then the surface
    // multiplies it, so ice is a longer slide rather than the same
    // 7.5 m/s^2 the dry town used to get for free.
    void setGrip(float g) { m_grip = clampf(g, 0.25f, 1.0f); }

    // How wet the road looks and how hard it rains, both 0..1. Zero is the dry
    // town to the last digit.
    void setRain(float wet, float rain) { m_wet = saturate(wet); m_rain = saturate(rain); }
    // After update(): every wheel near the camera goes through the water it has
    // under it, and leaves the drivers what they will meet.
    void wade(StreetWater& w, float dt);
    // The water on the bodies near the eye (TrafficRender.cpp).
    void queueRain(CarRain& layer, const Vec3& eye, const Renderer& r) const;

    // The height field a wreck has left the rail onto. On the lane a car sits
    // on the road; off it the box follows the same ground the feet and the
    // tyres already use, or a slide onto the beach hangs in the air. Optional:
    // a test without one is a flat plane, which is what the town roads are.
    void setGroundFn(float (*fn)(void*, float, float), void* user) {
        m_height = fn; m_heightUser = user;
    }
    // The same Ground the shoes and the hooves already sample. Weather grip
    // is only half a wreck's Coulomb: sand holds less and the box sits in
    // the sink. Optional - a test without one is a flat plane, grip 1.
    void setGround(const Ground* g) { m_ground = g; }

    // `viewPos` / `viewFwd` are the camera's: they decide where cars may appear
    // and, more importantly, where they may disappear.
    void update(float dt, const Vec3& viewPos, const Vec3& viewFwd);

    // Fill the roads before the first frame, so the world does not visibly
    // populate itself while the player watches.
    void prime(const Vec3& viewPos);

    int count() const { return (int)m_cars.size(); }
    // Where this car will be in `t` seconds if it carries on doing what it is
    // doing: along its lane, round its junction curve, out the far side.
    //
    // That is not the same question as its velocity, and the difference is the
    // whole of "a car coming round a corner". A car halfway through a left turn
    // is pointed at a kerb and is going to be on a crossing, so anybody outside
    // this module who reads its heading reads it exactly wrong. The module is
    // the only thing that knows the path, so the module answers it.
    Vec3 predict(int i, float t) const;
    const TrafficCar& car(int i) const { return m_cars[i]; }
    TrafficCar& car(int i) { return m_cars[i]; }

    // Whoever is in this lane as of the last update(), the one it is changing to included: numbers for car().
    const std::vector<int>& inLane(const LaneRef& l) const { static const std::vector<int> none; const size_t i = l.valid() ? (size_t)m_net->laneId(l) : m_laneCars.size(); return i < m_laneCars.size() ? m_laneCars[i] : none; }

    // Readouts, not state.
    int   wrecks() const;
    int   stopped() const;               // how many are held at zero
    float averageSpeed() const;

    // Everything that was hit this frame. Cleared at the top of update(), so
    // the game reads it after update() and before the next one.
    const std::vector<TrafficImpact>& impacts() const { return m_impacts; }

    // The game hit a traffic car from the outside - a round, a blast, a shunt
    // from the player's bumper. Enough energy takes it off the rail.
    void applyHit(int carIndex, const Vec3& point, const Vec3& dir, float energy);

    // From the kerb into the lane and out of it (FlowKerb.h): a car that is there already in every
    // other respect. False: somebody is in its way.
    bool adopt(const LaneRef& lane, float s, float v, const std::function<ChassisSpec(TrafficCar&)>& what);
    void release(uint32_t id);

    // ---- rendering (TrafficRender.cpp) -------------------------------------
    bool createMeshes(Renderer& r);
    void releaseMeshes();
    void setAssetRoot(const std::string& root) { m_assetRoot = root; }
    // How dark it is outside, 0..1, the same number the street lamps come up
    // with. It decides whether the traffic has its lights on, which is the
    // difference between a city at night and a car park.
    void setNight(float lampDim) { m_night = saturate(lampDim); }
    void setSurfaces(const SurfaceTexture* paint, const SurfaceTexture* rubber) {
        m_paintSurf = paint; m_rubberSurf = rubber;
    }
    void draw(Renderer& r, bool shadowPass, const Vec3& viewPos) const;
    // One car from the same lofted meshes the traffic uses. Remote players
    // sit in these: a full Vehicle per peer would be a second handling sim
    // the wire already answered.
    void drawCar(Renderer& r, bool shadowPass, const Vec3& viewPos,
                 CarKind kind, const Vec3& pos, float yaw, float steer,
                 float wheelSpin, const Vec3& paint,
                 float brakeLight = 0.0f, float damage = 0.0f,
                 float clock = 0.0f, float blinker = 0.0f, float pitch = 0.0f,
                 float rightDoor = 0.0f) const;       // radians open; the cab's kind only
    // How far away the last car is drawn.
    float drawFar = 180.0f;
    // A city with cars of its own: picks one for a newcomer and gives its size (the seed, the
    // car to fill in), and draws it (metres from the eye, for a shadow or a prepass).
    std::function<ChassisSpec(uint32_t, TrafficCar&)> dress;
    // A parked car that is about to be hit: from here on it is a body among the others. Of
    // `as` count the kind, model, look, paint, pos and yaw.
    void stray(const TrafficCar& as, const ChassisSpec& sp);
    std::function<void(Renderer&, const TrafficCar&, float, bool)> drawOwn;
    // Headlights and tail lights, for once the sun is down. `dim` is the same
    // 0..1 the street lamps come up with, and the budget is shared with them -
    // only the few nearest cars get a real light, the rest stay emissive.
    void addLights(Renderer& r, float dim, const Vec3& viewPos) const;
    void debugDraw(Renderer& r) const;

    TrafficSettings cfg;

private:
    // What is in front, whatever it is: another car, a light, a wreck, a person.
    struct Ahead {
        float gap = 1e9f;       // bumper to bumper, m
        float speed = 1e9f;     // what it is doing, m/s along my heading
        bool  stuck = false;    // a wreck, or something that will not pull away
        int   who = -1;         // which car, or which obstacle
        bool  valid() const { return gap < 1e8f; }
    };

    float rnd01();
    float rndRange(float a, float b) { return a + (b - a) * rnd01(); }

    int   most(const Vec3& viewPos);                 // cars the roads near by have room for
    Vec3  m_mostAt = Vec3(1e9f, 0, 1e9f);
    int   m_most = 0;
    void  spawn(const Vec3& viewPos, const Vec3& viewFwd);
    void  despawn(const Vec3& viewPos, const Vec3& viewFwd);
    bool  addCar(const LaneRef& lane, float s, bool primed);
    void  removeCar(int i);

    void  index();                       // rebuild the lane queues and the claims
    void  think(int i, float dt);        // one driver's decisions
    void  advance(int i, float dt);      // integrate, and change span at the end
    void  placeOnPath(int i);            // position and yaw from the path
    void  driveWreck(int i, float dt);   // a free body sliding to a stop
    bool  mend(int i);                   // ... and one that can still drive goes back on the rail
    float groundAt(float x, float z) const;
    Vec3  groundNormal(float x, float z) const;
    float changeTime(const TrafficCar& c) const {
        return m_net->fast(c.lane) ? cfg.fastChangeTime : cfg.changeTime;
    }
    void  collide();                     // traffic against traffic, and the world
    void  collideBox(int i, const TrafficObstacle& o);   // ... a car that is not ours
    // Is the junction clear of anything whose path crosses mine? This is what a
    // driver does at the line before pulling out, and it is the only thing
    // standing between a green light and somebody still finishing a left turn.
    bool  junctionClear(int me, int nodeId) const;
    // Somebody comes towards a left turn who would be there before it is over.
    bool  oncoming(int me, int nodeId) const;
    // The lane of a road being turned into, where it is walked over: nobody in it, nor about to be.
    bool shutBeyond(const TrafficCar& c, const LaneRef& exit) const;
    bool  wayOver(const TrafficCar& c, const LaneRef& lane, const Crossing& x, float seconds) const;
    void  takeExit(int me, float toEnd, bool flow, bool fast);
    float poiseAt(const TrafficCar& c, int nodeId) const;
    bool  meets(const TrafficCar& c) const;
    void  corner(TrafficCar& c, bool flow) const;        // the curve is chosen: what may it be taken at
    // Is this lane's own part of a crossing free of people, now and when the car gets there?
    bool  laneOver(const TrafficCar& c, const LaneRef& lane, const Crossing& x) const;
    bool  between(TrafficCar& c, const LaneRef& lane, const Crossing& x, Light light) const;
    void  crash(int i, int other, const Vec3& point, const Vec3& normal,
                float closing, int obstacleId, float otherMass);

    // Where a car sits in the queue of the lane it is registered in: a car in a
    // junction is registered past the end of the lane it came from.
    float queuePos(const TrafficCar& c) const;
    int   queueLane(const TrafficCar& c) const;

    Ahead scanLane(int me, const LaneRef& lane, float from, float window) const;
    Ahead scanAhead(int me) const;                       // along its own path
    void  scanNeighbour(int me, const LaneRef& lane, Ahead& front, Ahead& back) const;
    bool  laneChangeSafe(int me, const LaneRef& target) const;
    Ahead scanObstacles(int me) const;
    float idm(const TrafficCar& c, const Ahead& a, float desired) const;
    float brakePlan() const { return cfg.brakeComf * lerpf(1.0f, cfg.wetBrake, m_wet); }
    float brakeMost(const TrafficCar& c) const;          // ... and what the tyres have

    // The crossing on this approach, if there is one and it is in use. Handed
    // back as a distance to stop at, so the caller can hand it to the IDM the
    // way it hands it a red light.
    const Crossing* crossingOn(int nodeId, int linkId) const;

    RoadNet* m_net = nullptr;
    std::vector<TrafficCar> m_cars;
    std::vector<TrafficImpact> m_impacts;
    const std::vector<TrafficObstacle>* m_obs = nullptr;
    const std::vector<Crossing>* m_cross = nullptr;
    float m_grip = 1.0f;
    float m_wet = 0.0f, m_rain = 0.0f;
    float (*m_height)(void*, float, float) = nullptr;
    void* m_heightUser = nullptr;
    const Ground* m_ground = nullptr;

    // Per lane, the cars registered in it, and per node, whoever holds the right
    // of way inside it. Rebuilt every frame - a car's lane changes constantly and
    // an incremental index would be one more thing to get wrong.
    std::vector<std::vector<int>> m_laneCars;
    std::vector<int> m_nodeClaim;

    uint32_t m_rng = 1u, m_ids = 0u;

    // ---- rendering (TrafficRender.cpp) -------------------------------------
    // One set of meshes per kind of car, built from the same ChassisSpec the
    // player's car is built from. Merge fixed panels and windows by material.
    struct KindMesh {
        GpuMesh body, wheel, chrome, cabin, clear, lamps[4];
        GpuMesh assetWheel[WheelCount];
        Vec3    wheelLocal[WheelCount];
        float   cgHeight = 0.5f;
        float   dualOffset = 0.f;
        bool    useAsset = false;
        bool    useAssetWheels = false;
        // The same car in two pieces, for when its right front door is open.
        GpuMesh openBody, openChrome, openClear, door, doorTrim, doorClear;
        Vec3    doorPin;
        Windscreen screen;
    };
    KindMesh m_mesh[(int)CarKind::Count];
    float    m_night = 0.0f;
    std::string m_assetRoot;
    const SurfaceTexture* m_paintSurf  = nullptr;
    const SurfaceTexture* m_rubberSurf = nullptr;
};

} // namespace pm
