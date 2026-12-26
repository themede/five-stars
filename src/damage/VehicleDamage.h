// =============================================================================
//  VehicleDamage.h - what a crash does to a car.
//
//  One class owns the whole answer, because the parts of that answer are not
//  independent: the same hit that folds the wing is the one that pops the door
//  open, bursts the tyre under it and bends the steering. Splitting those into
//  four systems would mean four copies of "where on the car did this land".
//
//  It holds five things:
//
//    * a DentField  - the plastic deformation of the shell (see Deform.h)
//    * panels       - bumpers, doors, bonnet, boot, mirrors: each with its own
//                     health, its own hinge, and three states (on / hanging /
//                     gone). A hanging door is the interesting one: it flaps
//                     with the car's own acceleration and eventually tears off.
//    * glass        - four panes that crack, then burst. Glass does not dent,
//                     which is why it cannot live in the dent field: it is
//                     intact until the moment it is not.
//    * tyres        - punctures that leak, and blowouts that do not. A flat
//                     tyre is a smaller, softer, draggier tyre, and the chassis
//                     is told exactly that - the pull to one side is not faked,
//                     it comes out of one corner rolling harder than the other.
//    * the engine   - a front impact goes through the radiator into the block.
//                     Steam first, then power loss, then it stops.
//
//  Everything is in the car's OWN space, so the module never sees a world
//  matrix and never has to be told where the car is. The game converts.
// =============================================================================
#pragma once
#include <vector>
#include <cstdint>
#include "Deform.h"
#include "../vehicle/Chassis.h"

namespace pm {

// ------------------------------------------------------------- panels -------
enum CarPanelId {
    PanelFrontBumper = 0, PanelRearBumper,
    PanelHood, PanelTrunk,
    PanelDoorL, PanelDoorR,
    PanelMirrorL, PanelMirrorR,
    PanelCount
};

// Where a panel is and how it is held on. Derived from the ChassisSpec, so the
// van's doors are the van's size without a second table anywhere.
struct PanelGeom {
    Vec3  pivot;                    // the hinge / mounting point, body space
    Vec3  center;                   // middle of the panel, body space
    Vec3  half;                     // the region of the body it covers
    Vec3  hingeAxis = Vec3(0,1,0);  // what it swings about while it hangs
    float hingeMax  = 1.2f;         // radians before the hinge gives up
    float toughness = 30000.0f;     // joules of abuse it survives
    float mass      = 22.0f;        // kg, once it is a loose piece
    bool  hinged    = true;         // false: it simply falls off (bumper, mirror)
};

enum class PanelState : uint8_t { Attached, Hanging, Detached };

struct PanelDamage {
    float      health = 1.0f;       // 1 = factory, 0 = it is on the road
    float      hinge  = 0.0f;       // how far it has swung open, radians
    float      hingeVel = 0.0f;
    PanelState state  = PanelState::Attached;
};

// -------------------------------------------------------------- glass -------
enum CarGlassId { GlassWindscreen = 0, GlassRear, GlassSideL, GlassSideR, GlassCount };

// A pane as a rectangle: centre, two half-axes and the way it faces. The same
// four numbers answer "was this pane hit" and "where do the shards start".
struct PaneGeom {
    Vec3 center, u, v, normal;
};

// Where each pane sits on the greenhouse: along the car in fractions of
// bodyLength, and around the cabin's cross section in radians (0 = the right
// flank, PI/2 = the roof, PI = the left flank).
//
// This is the ONE place the glass is described. The damage model turns it into
// the rectangle a round is tested against; src/game/CarBody lofts the actual
// pane out of the same numbers. What you shoot is what you see.
struct PaneSpan {
    float z0, z1;
    float th0, th1;
};
const PaneSpan& paneSpan(int glassId);

struct GlassDamage {
    float health = 1.0f;
    int   cracks = 0;               // bullet holes, visible before it goes
    bool  shattered = false;
};

// -------------------------------------------------------------- lamps -------
enum CarLampId { LampHeadL = 0, LampHeadR, LampTailL, LampTailR, LampCount };

// A lamp is a lens to draw, a hit box to break, and a light to cast - one
// struct, because the three have to be in the same place. A headlight that has
// been knocked out has to stop lighting the road in the same frame it stops
// glowing, and nothing else in the engine should have to arrange that.
struct LampGeom {
    Vec3  pos;                      // body space, the middle of the lens
    Vec3  dir;                      // body space, where the beam goes
    Vec3  half;                     // the lens itself
    Vec3  color = Vec3(1, 1, 1);
    float intensity = 60.0f;        // radiant power, before the inverse square
    float range     = 28.0f;
    float outerDeg  = 0.0f;         // 0 = it only glows, > 0 = it is a beam
    bool  head      = true;
};

struct LampDamage {
    float health = 1.0f;
    bool  broken = false;
};

// -------------------------------------------------------------- tyres -------
struct TyreDamage {
    float health    = 1.0f;
    float inflation = 1.0f;         // 1 = up, 0 = on the rim
    float leak      = 0.0f;         // inflation lost per second
    bool  burst     = false;

    // A corner that has been hit hard enough stops pointing where it should.
    // Camber is not cosmetic: a leaning tyre generates thrust toward the way it
    // leans, which is what drags a crashed car off line even on new rubber.
    float camber    = 0.0f;         // radians out of true, + = top leaning out
    bool  lost      = false;        // the hub let go and the wheel is gone
};

// ------------------------------------------------------------- events -------
// Drained by the game once a frame: this is where debris, sound and smoke come
// from. The damage model never spawns anything itself.
enum class DamageEventType : uint8_t {
    Crash,          // a structural hit: value = joules
    PanelLoose,     // a panel has come off its latch and is hanging
    PanelLost,      // ... and now it is gone; value = the speed it left with
    GlassCracked,
    GlassShattered,
    TyrePunctured,
    TyreBurst,
    WheelBent,      // the corner is out of true; value = camber in radians
    WheelLost,      // ... or gone altogether
    LampBroken,
    EngineSteam,    // the radiator has gone
    EngineDead
};

struct DamageEvent {
    DamageEventType type = DamageEventType::Crash;
    int   index = -1;               // panel / pane / wheel
    Vec3  point;                    // body space
    Vec3  dir;                      // body space, the way the energy went
    float value = 0.0f;
};

// ---------------------------------------------------------------------------
class VehicleDamage {
public:
    // `wheelLocal` is the four rest positions from Vehicle::wheelRestLocal, so
    // the tyres are where the chassis says they are and not where this module
    // guesses they might be.
    void init(const ChassisSpec& ch, const Vec3* wheelLocal, uint32_t seed = 0xDA11u);
    void reset();                   // straightened, re-glazed, new tyres

    // ---- taking damage (everything body space) ----------------------------
    // A structural impact: a wall, a post, another car. `radius` is how spread
    // out the contact was - a flat wall smears the energy over the whole nose,
    // a bollard puts all of it through one point.
    void impact(const Vec3& localPoint, const Vec3& localDir, float energy, float radius);

    // One round. Energy is what the round had left when it arrived.
    void bullet(const Vec3& localPoint, const Vec3& localDir, float energy);

    // A window that was gone before anybody looked: no shards, no sound.
    void glassGone(int i) { if (i >= 0 && i < GlassCount) { m_glass[i].shattered = true; m_glass[i].health = 0; } }

    // An explosion centred at `localCenter`. Hits everything it can see.
    void blast(const Vec3& localCenter, float energy, float radius);

    // Scraping along a wall: paint and creases, no structure.
    void scrape(const Vec3& localPoint, const Vec3& localDir, float energy);

    // `localAccel` is the car's own acceleration in its own frame - what makes
    // a hanging door swing - and `speed` is how hard the air is pulling at it.
    void update(float dt, const Vec3& localAccel, float speed);

    // ---- what the rest of the game asks -----------------------------------
    const DentField& dents() const { return m_dents; }
    const PanelDamage& panel(int i) const { return m_panels[i]; }
    const PanelGeom&   panelGeom(int i) const { return m_geom[i]; }
    const GlassDamage& glass(int i) const { return m_glass[i]; }
    const PaneGeom&    paneGeom(int i) const { return m_pane[i]; }
    const TyreDamage&  tyre(int i) const { return m_tyres[i]; }
    const LampDamage&  lamp(int i) const { return m_lamps[i]; }
    const LampGeom&    lampGeom(int i) const { return m_lampGeom[i]; }

    // Rotation to draw a hanging panel with, about its own pivot.
    Quat panelSwing(int i) const;

    float engineHealth() const { return m_engine; }
    float radiator() const { return m_radiator; }
    bool  engineDead() const { return m_engine <= 0.0f; }
    // Fraction of the engine's power still available.
    float powerScale() const;
    // Steam and then smoke out of the bonnet, 0..1.
    float smokeRate() const;
    bool  onFire() const { return m_fire > 0.0f; }
    float fire() const { return m_fire; }

    // Radians of steer the driver has to hold against after a front impact.
    float steerBias() const { return m_steerBias; }
    // Multiplier on the aerodynamic drag area: a folded nose and a flapping
    // door are not slippery.
    float dragScale() const;
    // 0..1 overall wreckedness, for the HUD and for deciding when it is dead.
    float severity() const;
    float totalEnergy() const { return m_absorbed; }

    std::vector<DamageEvent>& events() { return m_events; }
    void clearEvents() { m_events.clear(); }

private:
    float rnd01();
    // Which panel covers a point, or -1. `dist` comes back as how far outside
    // the panel's own box the point was.
    int   panelAt(const Vec3& localPoint, float* dist = nullptr) const;
    int   paneAt(const Vec3& localPoint, float tolerance) const;
    int   wheelAt(const Vec3& localPoint, float tolerance) const;
    int   lampAt(const Vec3& localPoint, float tolerance) const;
    void  hurtLamp(int i, float damage, const Vec3& point);
    void  hurtWheel(int i, float energy, const Vec3& point);
    // How far the shell can fold at this point before it runs out of metal.
    float crushLimit(const Vec3& localPoint) const;
    void  hurtPanel(int i, float damage, const Vec3& point, const Vec3& dir);
    void  hurtGlass(int i, float damage, bool bullet, const Vec3& point);
    void  hurtTyre(int i, float damage, float leak);
    void  hurtEngine(const Vec3& localPoint, float energy);
    void  detach(int i, const Vec3& dir, float speed);
    void  push(DamageEventType t, int idx, const Vec3& p, const Vec3& d, float v);

    ChassisSpec m_spec;
    PanelGeom   m_geom[PanelCount];
    PanelDamage m_panels[PanelCount];
    PaneGeom    m_pane[GlassCount];
    GlassDamage m_glass[GlassCount];
    TyreDamage  m_tyres[WheelCount];
    LampGeom    m_lampGeom[LampCount];
    LampDamage  m_lamps[LampCount];
    Vec3        m_wheelLocal[WheelCount];

    DentField m_dents;
    float m_engine    = 1.0f;
    float m_radiator  = 1.0f;
    float m_fire      = 0.0f;
    float m_steerBias = 0.0f;
    float m_absorbed  = 0.0f;       // joules of structural damage taken
    float m_misfire   = 0.0f;       // a dying engine stumbling, 0..1
    uint32_t m_rng    = 0xDA11u;

    std::vector<DamageEvent> m_events;
};

} // namespace pm
