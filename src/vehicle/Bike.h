// =============================================================================
//  Bike.h - a motorcycle: two wheels in line, and somebody balancing on them.
//
//  The rider session sits a person on RiderPoints, the game asks the same
//  questions it asks of a Vehicle. Once it is Down, BikeWreck.h has it.
//
//  Why not Chassis: every axle there is a left and a right wheel, and a body
//  lying at seventy degrees has no wheels on the road. What is shared is what
//  is the same: Tyre.h, the engine and the box (motorPowertrain), CarInput.
//
//  It is steered by leaning. `CarInput::steer` asks for a lean; the bars are
//  turned to get it, the other way first, as a rider does. Below walking pace a
//  limited torque holds it up, and at a stand a foot does. Limited: a hit
//  throws it, and from there it is a body in PhysWorld, not a Bike.
//
//  The body is the machine and its rider in one, six degrees of freedom; the
//  wheels are on a raked fork and a swing arm, and each tyre is round across
//  as well as along: leaning, it stands on its side. Nothing holds it upright
//  above that walking pace but where the bars put the front wheel.
//
//  Made from a VehicleDef whose axles are `single`. Axes and units as Chassis.h.
// =============================================================================
#pragma once
#include "Chassis.h"
#include "VehicleDef.h"

namespace pm {

enum BikeWheel { BikeFront = 0, BikeRear, BikeWheels };

// Where a rider's body goes, world. Left is 0, as in SeatRig.
struct RiderPoints {
    Vec3 hip;
    Vec3 grip[2];
    Vec3 peg[2];
    Vec3 knee[2];                        // the tank's sides
    Vec3 footDown[2];                    // on the road beside it, for a stop
    Quat rot = Quat::identity();         // the machine's turn, lean and all
    Quat bars = Quat::identity();        // the handlebar's, steered
    // How far the rider hangs off the middle, m, + to the right. The balance
    // already counts on this weight being there: the pose has to follow it.
    float hang = 0.0f;
    float brace = 0.0f;                  // the same along the machine, + forward
    float foot = 0.0f;                   // 0..1 how far the left foot is on its way to the road
};

enum class BikeState : uint8_t {
    Riding = 0,                          // it balances
    Foot,                                // held up by a leg at a stand
    Stand,                               // on its stand, nobody on it
    Down                                 // fallen: whoever owns the wreck moves it
};

// How it went down, for the rider's own fall and for the sound of it.
enum class BikeFall : uint8_t {
    None = 0,
    LowSide,                             // the tyres went and it lay down into the corner
    HighSide,                            // the rear slid, bit again and threw it over the other way
    Over,                                // end over end: a loop, or the front wheel stopped
    Hit,                                 // something ran into it, or it into something
    Dropped                              // let go of
};

// What it is ridden with. Made from the def by init(); the aids are switches.
struct BikeSpec {
    float mass = 200.0f, riderMass = 78.0f;     // kg
    float wheelbase = 1.4f;
    float rake = 0.42f, trail = 0.10f;
    float steerLock = 0.55f;                    // radians, at the bars
    float leanMax = 0.75f;                      // what full keys ask for, radians
    float dragArea = 0.5f;
    float brakeTorque = 900.0f;                 // N m, both wheels together
    float rearLever = 400.0f;                   // N m of CarInput::handbrake: the rear alone, never ABS'd
    bool  abs = true;                           // both wheels, and less of the front while it leans
    bool  tcs = true;                           // the throttle, when the rear spins
    bool  antiWheelie = true;                   // ... and when the front is too high
    bool  antiStoppie = true;                   // the front brake, when the rear is
    bool  autoGear = true;                      // changes gear by itself
    float helpTorque = 420.0f;                  // N m that hold it up below 15 km/h. No more than that
    float legTorque = 520.0f;                   // N m of a foot on the road, or of the stand
};

class Bike {
public:
    // False if the def is no motorcycle: two single wheels, the front one
    // steered, the rear one driven, an engine of its own.
    bool init(const VehicleDef& def);
    void place(const Vec3& groundPos, float yaw);       // on its stand
    // Under way already, upright, in the gear for it: traffic, tests.
    void roll(const Vec3& groundPos, float yaw, float speed);
    void update(float dt, const CarInput& in);          // sub steps inside, as Vehicle's

    void mount(bool somebody);           // a rider's weight is on it, or not
    // N s at a point. More than the balance can take, and it is Down.
    void addImpulse(const Vec3& j, const Vec3& worldPoint);
    // Something that moves ran into it: a car's box, where it is now. Returns
    // the push it got, N s: the car gets the other way what is taken of it.
    // Ask every frame while they may touch; Down, it is the wreck's to feel.
    Vec3 struckBy(const Vec3& center, const Quat& rot, const Vec3& half, const Vec3& vel, float mass);
    void drop();                         // let go of it
    void pickUp();                       // back on its wheels where it lies

    // ---- what the world is, as Vehicle has it ------------------------------
    void setGroundHeightFn(Vehicle::GroundHeightFn fn, void* user) { m_heightFn = fn; m_heightUser = user; }
    void setBlocks(const std::vector<SolidBox>* b) { m_blocks = b; }
    void setGrip(float g) { m_grip = clampf(g, 0.05f, 1.2f); }
    void setWheelGrip(int i, float g) { m_wheelGrip[i] = clampf(g, 0.05f, 1.4f); }
    void setWind(const Vec3& w) { m_wind = w; }
    // Down, whoever has the wreck says where it is (BikeWreck).
    void setBodyState(const Vec3& pos, const Quat& rot, const Vec3& vel, const Vec3& angVel);

    // ---- where it is -------------------------------------------------------
    BikeState state() const { return m_state; }
    const Vec3& position() const { return m_machine; }        // centre of mass, without the rider
    const Quat& rotation() const { return m_rot; }        // lean and pitch in it
    const Vec3& velocity() const { return m_vel; }
    const Vec3& angularVel() const { return m_angVel; }
    float speed() const;                 // signed, along the facing, m/s
    float lean() const;                  // radians, + to the right
    float barAngle() const { return m_bar; }              // radians, + to the right
    Vec3  forward() const { return rotate(m_rot, Vec3(0, 0, 1)); }
    float pitch() const;                 // radians, + the nose up: a wheelie
    bool  scraping() const { return m_scrape; }              // the pegs are on the road
    Vec3  scrapeAt() const { return m_scrapeAt; }              // ... here
    BikeFall fall() const { return m_fall; }               // how it last went down
    bool  absWorking() const { return m_absLit; }
    // The machine's def axes in the world: what the models are drawn with.
    Vec3  toWorld(const Vec3& defPoint) const;
    Mat4  bodyMatrix() const;            // of a model in the def's axes
    Mat4  forkMatrix() const;            // ... of what turns with the bars, above the springs
    Mat4  sliderMatrix() const;          // ... and below them: with the front wheel, not spinning
    Mat4  armMatrix() const;             // the swing arm, turned about its pivot
    Mat4  wheelMatrix(int i) const;      // about the wheel's own centre
    const WheelState& wheel(int i) const { return m_wheels[i]; }        // BikeWheel
    RiderPoints rider() const;

    // What it ran into in the last update(), and how it fell, for the rider's
    // own fall: the velocity at the seat when the balance went.
    const std::vector<BodyImpact>& impacts() const { return m_impacts; }
    bool consumeThrown(Vec3& seatVel);

    Powertrain&       pt() { return m_pt; }
    const Powertrain& pt() const { return m_pt; }
    const VehicleDef& def() const { return m_def; }

    BikeSpec spec;                       // after init(): the aids may be switched, masses not

private:
    struct Wheel {                       // what does not change on the road
        TyreSpec tyre;
        Vec3  hub;                       // def axes, as it stands with a rider
        Vec3  strut;                     // the way the spring works, def axes, up
        float crown = 0.06f;             // m the tread is round across
        float k = 0.0f, c[2] = {};       // spring N/m, damper N s/m in and out
        float stand = 0.0f;              // m the spring is in, standing with a rider
        float travel = 0.12f;
        float nominal = 1300.0f;         // N it carries then
        float brake = 0.0f;              // N m of the pedal
    };
    struct Contact { Vec3 n, fwd, side, at; float in = 0.0f, surf = 0.0f; };

    void  weigh();
    Vec3  machineCentre() const { return Vec3(0.0f, m_def.cg.y, m_def.cg.z); }
    void  step(float dt, const CarInput& in);
    void  steer(float dt, const CarInput& in, const Vec3& ahead, float v);
    void  roadUnder(int i, const Vec3& hub, const Vec3& ahead, Vec3& n, float& y) const;
    float surface(float x, float z, float ceiling) const;
    struct Feeler { Vec3 at; float r; };
    static constexpr int kFeelers = 13;
    int   feelers(Feeler out[kFeelers]) const;           // def axes; the last is whoever is on it
    void  hitBoxes();
    void  gears(float dt, float throttle, CarInput& in);
    void  goDown(BikeFall how);
    Vec3  pointVel(const Vec3& local) const { return m_vel + cross(m_angVel, local); }
    Quat  barsTurn() const;
    Vec3  hubAt(int i, float compression) const;        // def axes, bars turned, spring worked
    float invMassAt(const Vec3& r, const Vec3& n) const;
    void  push(const Vec3& j, const Vec3& r);
    void  finish();

    VehicleDef m_def;
    Powertrain m_pt;
    Wheel      m_w[BikeWheels];
    WheelState m_wheels[BikeWheels];
    BikeState  m_state = BikeState::Stand;
    BikeFall   m_fall = BikeFall::None;
    bool  m_ready = false, m_mounted = false, m_thrown = false;
    Vec3  m_seatVel;

    float m_mass = 280.0f;               // with whoever is on it
    Vec3  m_centre;                      // of that, def axes
    Vec3  m_inertia = Vec3(1, 1, 1);     // about it: pitch, yaw, roll
    float m_high = 0.6f;                 // the centre's height, standing

    Vec3  m_org, m_loc;                  // where it is: m_org + m_loc, so that a slow metre far out is not lost
    Vec3  m_pos, m_vel, m_angVel;        // of the whole; m_machine is the bike's own centre
    Vec3  m_machine;
    Quat  m_rot = Quat::identity();

    float m_ask = 0.0f;                  // the keys, smoothed
    float m_want = 0.0f, m_wantRate = 0.0f;   // the lean the rider is after
    float m_trim = 0.0f;                 // what it takes to keep it there
    float m_bar = 0.0f, m_hang = 0.0f, m_brace = 0.0f, m_footDown = 0.0f, m_help = 0.0f;
    float m_gearWait = 0.0f, m_abs[BikeWheels] = {};
    bool  m_absLit = false, m_scrape = false, m_paddle = false;
    Vec3  m_scrapeAt;
    Vec3  m_touch;                       // where the front tyre stands, from the centre
    float m_slidLean = 0.0f;             // ... and its lean then
    float m_shock = 0.0f;                // m/s a moving thing has given it lately
    float m_slid = 0.0f;                 // s since the rear was last well sideways
    Vec3  m_ratio[BikeWheels];           // the tyre's force over the load, a step ago
    float m_inWas[BikeWheels] = {};
    Vec3  m_stick[BikeWheels];

    float m_grip = 1.0f, m_wheelGrip[BikeWheels] = { 1.0f, 1.0f };
    Vec3  m_wind;
    Vehicle::GroundHeightFn m_heightFn = nullptr;
    void* m_heightUser = nullptr;
    const std::vector<SolidBox>* m_blocks = nullptr;
    std::vector<BodyImpact> m_impacts;
};

} // namespace pm
