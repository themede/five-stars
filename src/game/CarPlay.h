// =============================================================================
//  CarPlay.h - the car as a thing in the game world.
//
//  `Vehicle` (src/vehicle) is pure physics: it has never heard of a renderer, a
//  crowd or a player. This is the layer that gives it a body to look at, a seat
//  to sit in, and wires it to everything else that is already running:
//
//    weather  -> grip and wind          (the same numbers the character gets)
//    crowd    -> it is one of the solids the crowd meets (src/game/CarContact):
//                people are shoved out of the way, and knocked over if it hurts
//    weapons  -> the bodywork is a box in the trace world, so rounds hit it
//    camera   -> the car hands out a CharacterState and the existing spring arm
//                follows it without knowing it is following a car
//
//  The car mesh is generated here rather than in MeshBuilder: it is lofted from
//  the very ChassisSpec the physics uses, so a longer wheelbase or a lower roof
//  changes the shape and the handling together, and there is no second set of
//  numbers to keep in sync.
// =============================================================================
#pragma once
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include "../vehicle/Chassis.h"
#include "../vehicle/CarTuning.h"
#include "../vehicle/Locators.h"
#include "../render/Renderer.h"
#include "../anim/Seated.h"
#include "../anim/VehicleEntry.h"
#include "../anim/Knockdown.h"
#include "../damage/VehicleDamage.h"
#include "../damage/Debris.h"
#include "../world/Ground.h"
#include "CarBody.h"
#include "CarExhaust.h"
#include "CarRain.h"
#include "CarWater.h"
#include "Character.h"
#include "DoorWalk.h"
#include "DriveInput.h"

namespace pm {

class TestWorld;
class CrashCar;
struct GroundProbe;
class Water;
class StreetWater;

class CarPlay {
public:
    // `newCar`: the crash engine's car (CrashCar.h) in place of the chassis
    // with VehicleDamage. Everything below works the same for both.
    // `vehicle`: its name; it stands in for the kind the car is made as. Empty:
    // the kind's own.
    explicit CarPlay(bool newCar = false, const std::string& vehicle = std::string());
    // Why init() failed, if the new car knows.
    const std::string& error() const { return m_error; }
    ~CarPlay();
    bool init(Renderer& gfx, CarKind kind, const Vec3& groundPos, float yaw);
    void release();
    // Folder that contains cars/*.glb. Empty keeps the lofted hull.
    void setAssetRoot(const std::string& root) { m_assetRoot = root; exhaust.setRoot(root); }

    void setBlocks(const std::vector<SolidBox>* b);
    // The AABB the bodywork occupies this frame. Debris hits this so a
    // crate lands on the bonnet instead of falling through the cabin.
    SolidBox hull() const;
    // The body as it actually sits in the world: an oriented box that is
    // moving. Debris rides this. The AABB from hull() stays on the traces.
    MovingHull bodyHull() const;
    // What the tyres and the springs stand on. Height per wheel (a beach is
    // a slope, not a plane) and a Surface per corner (sand vs tarmac).
    void setGround(const Ground* g);
    // Roads above the ground. The probe holds this car's own height, so a car on
    // a bridge stands on the bridge and one under it does not. Set after setGround.
    void setDecks(GroundProbe* p);
    // The same basin the walker swims in. Height, density and leftover
    // transport go to the chassis each frame; splash and wake come back.
    void setWater(Water* w) { m_water = w; }
    // The puddles: every wheel feels its own and leaves a track in it. The grip
    // handed to update() must then be gripWithoutPuddles() (CarWater.h).
    void setStreetWater(StreetWater* w, int who = -1) { m_street = w; m_streetWho = who; }
    // How wet the road is and how hard it rains, 0..1: wet rubber does not smoke,
    // the body gets wet, the wipers go. Zero: as if there were no weather.
    void setRain(float wet, float rain) { m_wetRoad = saturate(wet); m_rain = saturate(rain); }
    // The water on the body, for the layer drawn over it.
    void queueRain(CarRain& layer, const Vec3& eye, const Renderer& gfx) const;
    void attachToWorld(TestWorld& world);      // so rounds hit the bodywork
    void setKind(CarKind k);                   // swap the car, keep the spot
    // A car from somewhere else, where it stands: its own physics, and drawn by whoever
    // knows its looks. `k` is the kind it sounds and breaks like. setKind() ends it.
    void setOwn(CarKind k, const CarSetup& s, const Vec3& ground, float yaw, const Vec3& paint,
                std::function<void(Renderer&, const CarPlay&, bool)> look);
    bool own() const { return (bool)m_look; }
    void breakGlass(uint8_t panes);            // bits as NyCarPane has them: how the car stood at the kerb

    // ---- parts (vehicle/CarTuning.h) ----------------------------------------
    // Kept by kind: the hatchback in the garage is the same hatchback. A car taken
    // at the kerb has its own set, and it is gone with the car.
    TuneSet parts[(int)CarKind::Count];
    // Smoke, steam and flames of every car about: begin() before update(), feed() it the
    // others, end() after them.
    CarExhaust exhaust;
    TuneSet& partsHere() { return m_look ? m_curbParts : parts[(int)m_kind]; }
    const CarSetup& stock() const { return m_stock; }     // as it left the factory
    bool canTune() const { return !m_crash; }
    void fitParts();                           // puts what partsHere() says into the car, where it stands
    float braking() const { return m_brakeLight; }

    // ---- damage ------------------------------------------------------------
    // Where the bits that come off end up. Without one the car still deforms,
    // still loses its glass and still goes flat: it just has nowhere to put the
    // door it has torn off, so the door vanishes instead of landing.
    void setDebris(DebrisSystem* d) { m_debris = d; }
    // What the car is allowed to demolish rather than bounce off.
    void setBarriers(IBarrier* b);

    VehicleDamage&       damage()       { return m_dmg; }
    const VehicleDamage& damage() const { return m_dmg; }
    void repair();                             // straight panels, new glass
    // A Pay 'n' Spray chip. Rebuilds the body in that colour. Kind default
    // comes back the next time setKind() swaps the car.
    void setPaint(const Vec3& rgb);
    const Vec3& paint() const { return m_paint; }

    // ---- lights ------------------------------------------------------------
    // The game decides when it is dark enough to need them; the car decides
    // which of them still work. Brake lights come on by themselves - the car
    // already knows the driver is on the pedal.
    void setHeadlights(bool on) { m_lightsOn = on; }
    bool headlights() const { return m_lightsOn; }
    // Fills `out` with the lights this car is casting right now and returns how
    // many. A broken lamp is simply not in the list, which is the whole point:
    // shoot a headlight out and that side of the road goes dark.
    int collectLights(PunctualLight* out, int maxOut) const;

    // A round, or a blast, arriving in world space. Returns true if it was this
    // car's problem. Energy is in joules, which is what the weapon system's
    // Impact event already carries.
    bool takeBullet(const Vec3& worldPos, const Vec3& worldDir, float energy);
    bool takeBlast(const Vec3& worldCenter, float energy, float radius);
    bool containsPoint(const Vec3& worldPos, float margin) const;

    // grip and wind come straight from Weather, exactly like the character's.
    void update(float dt, const CarInput& in, float grip, const Vec3& wind);

    void autoGear(CarInput& in) const { pm::autoGear(m_car, in); }

    // ---- the cockpit -------------------------------------------------------
    // Seat, wheel and pedals, in car space (see `cockpitFor` in anim/Seated.h).
    // The steering wheel mesh, the driver's hands and the seat all read this
    // one struct, so they cannot drift apart.
    const Cockpit& cockpit() const { return m_pit; }
    Mat4 steeringMatrix() const;

    // Hand the car the rig and it will pose a driver into the seat while
    // somebody is behind the wheel. The mesh stays with whoever owns it: this
    // only hands back the bone palette to draw it with.
    // The driver's own skeleton, and the rig the body MESH was built around.
    // They are not the same any more: a rig is built at the person's height,
    // and the one mesh is scaled onto whichever of them is behind the wheel.
    // Pass the same rig twice and nothing scales.
    void setDriverRig(HumanRig* rig, const HumanRig* meshRig = nullptr);
    // Photographed paint / rubber / trim. Null keeps the procedural material.
    // Paint modulates so a red hatchback stays red. Rubber modulates too:
    // replace painted the rim the same black as the tread and the wheel
    // became a ring.
    void setSurfaces(const SurfaceTexture* paint,
                     const SurfaceTexture* rubber,
                     const SurfaceTexture* trim) {
        m_paintSurf = paint; m_rubberSurf = rubber; m_trimSurf = trim;
    }
    const std::vector<Mat4>& driverBones() const { return m_driverBones; }
    // The driver's mesh has fingers to close round the rim.
    void setFingers(bool on) { m_fingers = on; }
    // How far a hand's fingers are off the rim: 0 closed on it, 1 open, on its way
    // to a new hold (anim/WheelHands.h). 0 left, 1 right.
    float rimLoose(int side) const { return m_seated.hands().open(side); }

    // ---- the player --------------------------------------------------------
    bool driving() const { return m_driving; }
    // What stands and drives about, for whoever has to walk round it.
    NearSolids around() const { return NearSolids{ m_blocks, &m_movers }; }
    bool nearDoor(const Vec3& feet, float* outDist = nullptr) const;
    // Instant sit. Used by `-car` and anything else that wants the body already
    // in the seat: the climb is a different call, because cutting to the seat
    // is what this used to do for every F press.
    bool enter();
    // Go to the door, open it, sit, shut it: the driver's own door, round the
    // car if need be, and the other one with a move across the seats when that
    // is up against something. False if already in, already on the way, the car
    // is moving, or neither door opens.
    bool beginBoard(const Vec3& feet);
    // On the way to the handle. The character does the walking: approach() says
    // where to, and starts the climb from `pose` once it is there.
    bool approaching() const { return m_walk.on(); }
    Vec3 approach(float dt, const CharacterState& who, const Pose& pose, int& gait);
    // Not after all: the walk is called off, or the climb if it still can be.
    void cancelBoard();
    // Out by the door. A car on the move is stopped first; asked again before it
    // stands, the driver stays. False: nobody to get out.
    bool leave();
    // Out this instant, no climb: a respawn, a load. Returns where to stand.
    Vec3 putOut();
    // The body that was climbing is on its feet and wants to go: it may.
    bool walkOff() { return m_entry.canWalkOff() && m_entry.cancel(); }
    // The car was knocked away from under somebody getting in or out of it. Once.
    bool consumeThrown(Vec3& vel);
    // Lets go of the last pose of the climb over the first steps after it.
    void handOver(float dt, Pose& pose);

    bool  entryActive() const { return m_entry.active(); }
    bool  boarding() const { return m_walk.on() || (m_entry.active() && m_entry.entering()); }   // on the way in
    bool  entering() const { return m_entry.entering(); }
    Vec3  entryFeet() const { return m_steppedOut ? m_outAt : m_entry.feet(); }
    float entryYaw() const { return m_steppedOut ? quatYawOf(m_car.rotation()) : m_entry.yaw(); }
    bool  consumeEntryFinished() {
        if (m_entry.consumeFinished()) { m_steppedOut = false; return true; }
        const bool f = m_steppedOut && !m_outTold;
        m_outTold = true;
        return f;
    }
    const Pose& driverPose() const { return m_driverPose; }

    // What the third person camera follows. The camera only ever wanted a
    // position, a facing and a speed - a car has all three.
    CharacterState cameraState() const;

    void draw(Renderer& gfx, bool shadowPass, float clockHours=0.f) const;
    void debugDraw(Renderer& gfx) const;

    // Rubber on the road and smoke off the tyres - both driven by the same
    // `WheelState::skid` the tyre model already computes, so the effects are
    // the physics drawing itself rather than a guess about what looks fast.
    // Marks get their own line flush: they lie on the ground and have to be
    // depth tested, while the debug overlay deliberately is not.
    void drawEffects(Renderer& gfx);

    // The new car (CrashCar.h), or null. It is moved by place() and push(), not
    // through car(): its body is more than the chassis.
    const CrashCar* crash() const { return m_crash.get(); }
    void place(const Vec3& groundPos, float yaw);
    void push(const Vec3& impulse, const Vec3& at);
    void setMovers(const MovingHull* hulls, int count);     // solid traffic, for the new car
    const std::vector<BodyImpact>& impacts() const;
    float severity() const;                                 // 0 whole .. 1 a wreck
    Vehicle&       car()       { return m_car; }
    const Vehicle& car() const { return m_car; }
    CarKind        kind() const { return m_kind; }

    // Named support points on this car, world matrices from the last update().
    const VehicleLocators& locators() const { return m_loc; }

private:
    void buildMeshes(Renderer& gfx);
    void releaseMeshes();
    void rebuildCockpit();
    void drawInstruments(Renderer& gfx, const Mat4& body, float clockHours) const;
    void drawLive(Renderer& gfx, const Mat4& body, float clockHours) const;      // of a cabin of its own
    Doorway makeDoorway(bool leftSide) const;
    void    poseDriver(float dt, const CarInput& use);
    void    beginOut();

    Vehicle    m_own;                       // the chassis, unless a CrashCar brings its own
    std::unique_ptr<CrashCar> m_crash;     // -newcar
    std::string m_named, m_error;          // -newcar's value; what was wrong with it
    CarKind m_namedFor = CarKind::Sports;
    Vehicle&   m_car;                      // whichever it is
    VehicleLocators m_loc;
    CarKind    m_kind = CarKind::Hatchback;
    Vec3       m_paint = Vec3(0.5f, 0.5f, 0.5f);
    bool       m_customPaint = false;
    bool       m_driving = false;
    bool       m_leftDoor = true;
    VehicleEntry m_entry;
    DoorWalk   m_walk;
    float      m_doorRoom = 1.05f;         // how far the one in use may open here
    // A bus: its doors slide, and there is a whole cabin between them and the
    // wheel. Nobody is taken through its wall: they walk to the front door and
    // are at the wheel, and the other way round.
    bool       noDoors() const;
    Vec3       busDoor() const;
    bool       m_steppedOut = false, m_outTold = false;
    Vec3       m_outAt;
    GpuMesh    m_tread;                    // the step of a high cab
    bool       m_wantOut = false;          // braking to a stop to get out
    bool       m_thrown = false;
    float      m_handOver = 0.0f;          // seconds of the climb's last pose left
    const std::vector<SolidBox>* m_blocks = nullptr;
    std::vector<MovingHull> m_movers;

    // The bodywork, in the pieces a car is made of: one welded shell, eight
    // bolted-on panels and four panes. Each one deforms with the dent field
    // while it is still attached, and stops the moment it is not.
    DeformMesh m_shell;
    DeformMesh m_chrome;
    DeformMesh m_panelMesh[PanelCount];
    DeformMesh m_paneMesh[GlassCount];
    GpuMesh    m_clearMesh[GlassCount];
    DeformMesh m_lampMesh[LampCount];
    GpuMesh    m_wheelMesh, m_caliperMesh, m_steerMesh, m_gearLever;
    GpuMesh    m_interiorMesh, m_displayMesh, m_needleMesh, m_fixedGlass;
    Vec3       m_dial[2];
    Vec3       m_readout;
    CabinLive  m_live;
    bool       m_importedSteering = false;
    GpuMesh    m_glyph[CarBody::kDashGlyphs];

    // Imported body from assets/cars. When this is valid the lofted shell,
    // panels, panes and lamps stay hidden - the file is the car.
    std::string m_assetRoot;
    DeformMesh m_assetBody;
    GpuMesh    m_assetWheel[WheelCount];
    Vec3       m_assetWheelFit[WheelCount];
    bool       m_useAsset = false;
    bool       m_assetWheels = false;

    VehicleDamage m_dmg;
    DebrisSystem* m_debris = nullptr;
    int   m_panelPiece[PanelCount] = {};      // debris slot a lost panel became
    int   m_wheelPiece[WheelCount] = {};      // ... and a corner that let go
    CarSetup m_stock;
    TuneSet m_curbParts;
    float m_baseDrag = 0.68f;                 // before the bodywork was folded
    float m_engineSmoke = 0.0f;               // emitter phase, not a state
    bool  m_lightsOn = false;
    std::function<void(Renderer&, const CarPlay&, bool)> m_look;
    float m_brakeLight = 0.0f;                // 0..1, what the pedal is doing

    void applyDamage(float dt, CarInput& use);
    void drainDamageEvents();
    void refreshMeshes();
    Vec3 m_cabinShift;                     // the old cabin's dash, to where the new body has its rim
    void drawCabin(Renderer& gfx, bool shadowPass, const Mat4& body, float clockHours) const;     // dash, dials, rim
    Mat4 panelMatrix(int i) const;
    void fitScreen();

    Renderer*  m_gfx = nullptr;
    TestWorld* m_world = nullptr;
    const Ground* m_ground = nullptr;
    GroundProbe*  m_decks = nullptr;
    Water*        m_water = nullptr;
    float         m_prevWaterFrac = 0.0f;
    StreetWater*  m_street = nullptr;
    int           m_streetWho = -1;
    WheelWater    m_wheelWater;
    float         m_wetRoad = 0.0f, m_rain = 0.0f;
    BodyWater     m_wet;                      // and what of it is on the body
    Windscreen    m_screen;
    int        m_worldBox = -1;

    struct Mark { Vec3 a, b; float life = 0.0f, strength = 0.0f; };
    void  updateEffects(float dt);
    float rnd01();
    std::vector<Mark> m_marks;
    int   m_markNext = 0;
    Vec3  m_lastMark[WheelCount];
    bool  m_marking[WheelCount] = { false, false, false, false };
    float m_smokeTimer[WheelCount] = { 0, 0, 0, 0 };
    Vec3  m_wind;                              // same wind the chassis gets
    uint32_t m_rng = 0x9E3779B9u;

    Cockpit    m_pit;
    HumanRig*  m_rig = nullptr;
    SeatedPose m_seated;
    Pose       m_seatScratch;           // seated solve, so entry can blend onto it
    SeatedPose m_beside;                // the same in the other seat, on the way through it
    Pose       m_besidePose;
    Pose       m_driverPose;
    std::vector<Mat4> m_driverBones;
    bool              m_fingers = false;
    const HumanRig*   m_meshRig = nullptr;
    const SurfaceTexture* m_paintSurf  = nullptr;
    const SurfaceTexture* m_rubberSurf = nullptr;
    const SurfaceTexture* m_trimSurf   = nullptr;
    Vec3       m_prevVel, m_accel;
};

} // namespace pm
