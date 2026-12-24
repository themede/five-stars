// =============================================================================
//  Soft.h - a body made of nodes and beams that can bend and stay bent.
//
//  This is what a car is, structurally: a few hundred point masses joined by
//  a couple of thousand beams. Each beam is a stiff spring that YIELDS - push
//  it harder than its yield force and it stops pushing back any harder and
//  shortens instead, for good. That one rule is the whole of crumpling: a
//  front end that absorbs a crash is a set of beams in the load path all
//  flowing at their yield force, and the energy it eats is those forces times
//  how far they flowed. Nothing about crumple zones is written anywhere else.
//
//  The solver is XPBD with small sub steps: each sub step predicts where the
//  nodes go under gravity and outside forces, moves them back to satisfy every
//  beam once (a beam's stiffness is its compliance, not a number of
//  iterations), pushes them out of whatever they are touching, and reads the
//  velocity off the distance travelled. With sub steps short enough, one pass
//  converges as well as many iterations of a long step would, and nothing
//  stiff can blow up.
//
//  Kinds of beam, because a car is not one material:
//
//    Frame, Skin, Brace  - ordinary beams; they differ only in their numbers
//    Support             - pushes back only when squeezed: keeps the engine
//                          from passing through the bulkhead without holding
//                          the two together
//    Limit               - slack between lmin and lmax of its factory length,
//                          stiff outside: a door check strap, a hinge stop
//    Hinge, Latch, Mount - ordinary beams the damage layer watches: when the
//                          latch goes a door hangs, when the hinge goes it is
//                          on the road, when a mount goes the wheel is
//    GlassFrame          - ordinary beams around a pane; their strain is what
//                          bursts the glass
//
//  Everything is SI. Node positions are kept from the body's own origin, a
//  point in whole metres that follows the body around (see origin): world
//  space is origin + x. A body knows nothing about cars.
// =============================================================================
#pragma once
#include <cstdint>
#include <vector>
#include "../core/Math.h"
#include "Static.h"

namespace pm {

enum class BeamKind : uint8_t {
    Frame = 0, Skin, Brace, Support, Limit, Hinge, Latch, Mount, GlassFrame, Count
};
const char* beamKindName(BeamKind k);
bool beamKindFromName(const char* s, BeamKind& out);

// Node flags.
enum : uint32_t {
    NodeSurface = 1u << 0,   // takes part in collisions
    NodeHub     = 1u << 1,
    NodeStrut   = 1u << 2,
    NodeSteer   = 1u << 3,
    NodeEngine  = 1u << 4,
    NodeSeat    = 1u << 5,
    NodeAxle    = 1u << 6,
    NodePinned  = 1u << 7,   // infinite mass (tests, a wreck welded to a crane)
    // Leaves the world alone for now: a wheel the chassis is carrying (the
    // tyre is the chassis' contact with the road, CarHybrid), until it
    // comes off and is a thing of its own again. Never written to a file.
    NodeNoWorld = 1u << 8,
    // No longer part of this body: cut out into a body of its own (a door
    // that came off, CarParts). Massless, still, touches nothing, left out of
    // the bounds; its index stays so nothing that names nodes has to change.
    // Never written to a file.
    NodeGone    = 1u << 9,
};

struct BeamSpec {
    int      a = 0, b = 0;
    BeamKind kind = BeamKind::Frame;
    float    k = 1.0e6f;          // N/m
    float    c = 0.0f;            // N s/m along the beam
    float    yieldC = 0.0f;       // N of compression before it flows, 0 = never
    float    yieldT = 0.0f;       // N of tension before it flows, 0 = never
    float    harden = 0.0f;       // yield grows by this fraction per unit plastic strain
    float    breakStrain = 0.0f;  // plastic stretch that tears it, 0 = never. Crushed
                                  // metal folds up and stays: only stretching tears.
    float    lmin = 1.0f, lmax = 1.0f;   // Limit: slack band, fractions of length
    int      group = 0;
    bool     bar = false;         // stands bare: touches things like a side of the skin does
};

struct Beam {
    uint16_t a = 0, b = 0;
    BeamKind kind = BeamKind::Frame;
    uint8_t  broken = 0;
    int16_t  group = 0;
    float    rest = 1.0f;         // what it is now, after any flow
    float    rest0 = 1.0f;        // what it left the factory at
    float    compliance = 1.0e-6f;
    float    damp = 0.0f;
    float    yc = 0.0f, yt = 0.0f;
    float    harden = 0.0f;
    float    brk = 0.0f;
    float    lmin = 1.0f, lmax = 1.0f;
    float    force = 0.0f;        // N on the last sub step of the last outer step, + = tension
    uint8_t  bar = 0;             // BeamSpec::bar
};

enum : uint8_t {
    // This side of the triangle has no neighbour: something may go round it.
    // Worked out by skinChanged(), read by the contacts (SoftContact.cpp).
    TriOpenAB = 1u << 0,
    TriOpenBC = 1u << 1,
    TriOpenCA = 1u << 2,
    // Out of the skin: touches nothing (a pane that burst). Whoever sets it
    // calls skinChanged() after.
    TriGone   = 1u << 3,
};

struct SoftTri {
    uint16_t a = 0, b = 0, c = 0;
    uint8_t  material = 0;
    uint8_t  bits = 0;            // TriOpen*, TriGone
    int16_t  group = 0;
};

// One corner of a piece of box section: a car's rail, an apron, a truck's cab
// wall. Beams only know distances, so a bay of them that has started to give
// way has nothing left against sliding sideways or turning inside out: in a
// corner hit the front rings of a car's nose went through each other, the
// aprons ended up behind the rings they had stood in front of, and the nose
// turned up like the toe of an old shoe. A real section folds along itself.
// p is the corner's next ring forward, a, b, c the same corner and its two
// neighbours in this one (a the corner). p keeps its place along a-b and a-c,
// as the section's bending and shear strength would keep it, up to `yield`
// newtons, past which it slides for good; and never comes nearer the plane
// a, b, c than `gap`, the thickness of the folds. Moving the bay's ends
// straight together costs it nothing: that is the beams' business.
//
// With `press` it is a point of sheet metal over what carries it instead: p is
// held at its height over a, b, c both ways, up to `press` newtons, and past
// that stays pushed in; the deeper, the more metal is behind it. A dent is where
// something touched, and what the panel hangs on feels no more than `press`.
struct SoftFold {
    uint16_t p = 0, a = 0, b = 0, c = 0;
    float    gap = 0.03f;         // m; 0 or less: no such stop
    float    sb = 0.0f, sc = 0.0f;   // where p stands along a-b and a-c, m
    float    compliance = 5.0e-8f;
    float    yield = 0.0f;        // N, each way; 0: free to slide, only the stop
    float    press = 0.0f;        // N; not 0: held at `gap`, dented past this
    float    flat = 0.0f;         // the height as built, m
    int16_t  group = 0;
    bool     on = false;          // the stop was pushing last sub step
};

// Totals per group, so whoever cares (the damage layer) can ask "how much did
// the radiator take" without walking the beams.
struct SoftGroupStats {
    float plasticWork = 0.0f;     // J
    int   broken = 0;             // beams torn this session
    int   beams = 0;
};

struct SoftBreak {                // a beam that tore this step
    int beam = -1;
    int group = 0;
    BeamKind kind = BeamKind::Frame;
};

// A side of a triangle, once; or a bar (then `beam`). `l`, `r`: the far corners
// of the two triangles it is a seam of, the same node twice if it is not one.
struct SoftEdge { uint16_t a = 0, b = 0; int beam = -1; uint16_t l = 0, r = 0; };

// A wheel somebody else carries (the chassis, CarHybrid): a cylinder fixed to
// the axle line of two hub nodes. It does not meet the ground here - that is
// the suspension's - but walls, posts, other cars and crates do, and push on
// the hub through it. Only used while its outer hub node is NodeNoWorld; a
// wheel that came off is its own thing again.
// Where the skin was rubbed in the last outer step, and how hard.
struct SoftRub {
    int   node = -1;       // the nearest
    Vec3  at;              // body frame
    Vec3  n;               // out of what it met, times N s
    Vec3  slid;            // m the skin went along it
    float work = 0.0f;     // J of friction
};

// A shut panel lies flush with what is round it, though here it may stand
// some centimetres proud: a door's front edge took a post passing along the
// car end on, 145 kN of it, and was torn out. Met from outside, such a rim
// turns the thing away over the sheet instead: `n` (out of the thing, into
// the panel) is laid to within a fifth of the sheet's own normal. Met end on
// it stays what it is. `face`: out of the sheet, zero for none.
Vec3 flushNormal(const Vec3& n, const Vec3& face);

struct SoftTyre {
    int   in = -1, out = -1;      // hub nodes
    float radius = 0.3f, halfWidth = 0.1f;
    // Where its middle is from the outer hub node and which way its axle
    // points (unit), world axes, for the coming outer step. Zero axis: on the
    // hub line, middle at the outer node.
    Vec3  offset, axis;
    float tread = 0.0f;           // m/s its tread goes round at
    bool  stands = false;         // on the road: what presses it down presses on that
};

class SoftBody {
public:
    // ---- building ----------------------------------------------------------
    void clear();
    int  addNode(const Vec3& p, float mass, float radius = 0.0f, int group = 0,
                 uint32_t flags = 0);
    int  addBeam(const BeamSpec& s);
    int  addTri(int a, int b, int c, int group = 0, uint8_t material = 0);
    // k N/m and yield N sideways, along each of a-b and a-c. The plane must be
    // further than `gap` from p as built, or there is no stop. yield 0: the
    // stop alone, for two parts that only must not pass through each other.
    int  addFold(int p, int a, int b, int c, float gap, float k, float yield, int group = 0, float press = 0.0f);
    void setGroupCount(int n) { m_groups.assign((size_t)std::max(n, 1), SoftGroupStats()); }
    void addTyre(const SoftTyre& t) { tyres.push_back(t); }
    // Masses to inverse masses, group totals. Call once after building.
    void finalize();
    // Call after changing `tris` by hand: finds the sides without a neighbour.
    void skinChanged();

    // ---- placing -----------------------------------------------------------
    void transform(const Quat& q, const Vec3& t);     // rest shape kept (world: q (origin + x) + t)
    void setVelocity(const Vec3& v, const Vec3& w = Vec3(), const Vec3& about = Vec3());
    // Every node where a rigid body at (q, c) would carry it: `rest` is the
    // shape about its centre of mass in the body's own axes, one point per
    // node. Velocities are the rigid body's, v + w x r. Awake or asleep stays
    // as it was: a sleeping car lattice is carried along by its chassis.
    void placeRigid(const Quat& q, const Vec3& c, const std::vector<Vec3>& rest,
                    const Vec3& vel, const Vec3& angVel);
    void pin(int node, bool on);
    // Takes `nodes` out of this body into `out` (cleared first): their places,
    // speeds, masses and the beams and triangles among them, as they are now,
    // with this body's tuning. Here they are gone (NodeGone) and every beam
    // to them is broken. `map` comes back one per node of this body: its
    // index in `out`, or -1. Every node of `out` meets the world.
    void cutOut(const std::vector<int>& nodes, SoftBody& out, std::vector<int>& map);
    // Only the second half: the nodes are gone, the beams to them broken.
    void retire(const std::vector<int>& nodes);
    bool gone(int node) const { return (flags[(size_t)node] & NodeGone) != 0; }

    // ---- stepping (PhysWorld calls these) ----------------------------------
    // Outer step: bounds, contact candidates for the whole step.
    const Vec3* sheetFaces() const { return m_face.size() == x.size() ? m_face.data() : nullptr; }
    void beginStep(const StaticWorld& world, float stepDt);
    void substep(const StaticWorld& world, float h, const Vec3& gravity) {
        predict(h, gravity); solveBeams(h); solveWorld(world, h); finishSubstep(h);
    }
    // ... the same in its four phases, so a world with several bodies can put
    // the contacts BETWEEN them in the right place: after everybody has
    // predicted and before anybody reads a velocity.
    void predict(float h, const Vec3& gravity);
    void solveBeams(float h);
    void solveWorld(const StaticWorld& world, float h);
    void finishSubstep(float h);
    // How long it has been still, s. PhysWorld puts bodies that touch to
    // sleep together: one asleep alone would be woken by its neighbour.
    float endStep(float stepDt);
    // Per-beam constants for a sub step of length h (done on demand).
    void prepare(float h);

    // Outside force on a node for the coming outer step (suspension, a tyre,
    // the wind). Cleared by endStep().
    void addForce(int node, const Vec3& f) { m_force[(size_t)node] += f; }
    // An impulse right now (kg m/s).
    void addImpulse(int node, const Vec3& j);

    // ---- what happened -----------------------------------------------------
    int   nodeCount() const { return (int)x.size(); }
    int   beamCount() const { return (int)beams.size(); }
    float mass() const { return m_mass; }
    Vec3  centerOfMass() const;           // world space
    Vec3  pos(int node) const { return origin + x[(size_t)node]; }   // world space
    Vec3  momentum() const;
    float kineticEnergy() const;
    float elasticEnergy() const;          // at each beam's last force, as the solver's spring
    float plasticWork() const { return m_plasticWork; }
    float dampingLoss() const { return m_dampLoss; }
    // Kinetic energy taken by contacts with the world: the speed into a
    // surface that a push-out stops, and what friction holds back (J).
    float contactLoss() const { return m_contactLoss; }
    int   brokenBeams() const { return m_brokenTotal; }
    const SoftGroupStats& group(int g) const { return m_groups[(size_t)g]; }
    int   groupCount() const { return (int)m_groups.size(); }
    std::vector<SoftBreak>& breaks() { return m_breaks; }

    bool  awake() const { return m_awake; }
    void  wake() { m_awake = true; m_still = 0.0f; }
    void  sleep();
    // The solver works from its own packed copy of the beams. Call this after
    // changing anything in `beams` (rest length, stiffness, damping, broken)
    // or a node's mass by hand - a loaded save, a part cut off - or the
    // change is not seen.
    void  beamsChanged() { m_preparedH = 0.0f; }
    float maxSpeed() const;
    void  bounds(Vec3& lo, Vec3& hi) const { lo = m_lo + origin; hi = m_hi + origin; }   // world space
    int   contactCount() const { return m_contactCount; }
    int   touching() const { return m_touching; }
    int   selfTouching() const { return m_selfTouching; }      // its own parts on each other
    // How a node really went over the last outer step, m/s. Not v where things
    // press on each other: what the beams push into a contact and the contact
    // puts back is speed to the solver, sub step after sub step, and goes
    // nowhere. Whether something lies still is asked of this.
    Vec3  went(int i) const { return (x[(size_t)i] - m_was[(size_t)i]) * m_perStep; }
    Vec3  contactImpulse() const { return m_contactJ; }   // last outer step, N s

    // ---- state, public so the car and the renderer can read it -------------
    // Where x is measured from. The solver reads a node's velocity off how
    // far it moved in a sub step, a few hundredths of a millimetre for a
    // car at rest - and a float a hundred metres from zero only holds
    // positions to 0.008 mm. Measured from the world origin, a car standing
    // 100 m out sped up to 3 m/s on rounding alone, and at 1 km it crushed
    // itself. So x stays within a few metres of zero: whenever the body has
    // wandered off, the origin moves after it by whole metres (exact in a
    // float out to 16 000 km) and x moves back by the same.
    Vec3                  origin;
    std::vector<Vec3>     x, xp, v;
    std::vector<float>    w, nmass, radius;
    std::vector<uint32_t> flags;
    std::vector<int16_t>  ngroup;
    std::vector<SoftEdge> edges;          // of the skin, each once, then the bars (skinChanged)
    std::vector<SoftTyre> tyres;
    std::vector<Beam>     beams;
    std::vector<SoftTri>  tris;
    std::vector<SoftFold> folds;
    // Its own parts against each other (SoftContacts::beginSelf): by group, does
    // it hang or bolt on in front of the rest - a bonnet, a door, a bumper. Those
    // meet everything that is not theirs. Empty: nothing does. `built`: x as
    // built, which says how near to each other the parts belong.
    std::vector<uint8_t> panels;
    std::vector<uint8_t> hanging;     // by group: a panel off its latch, its rim bare
    bool  keepRubs = false;      // fill `rubs` (not by its own parts)
    std::vector<SoftRub> rubs;
    std::vector<Vec3>    built;

    // Tuning that is the same for the whole body.
    float friction = 0.55f;       // against the world
    // A node found already deep inside something (spawned in a wall, pushed
    // through by a bigger body) climbs out no faster than this. What it
    // travelled INTO the surface this sub step is always undone in full, so
    // a car at 100 km/h is still stopped by the wall in one sub step.
    float maxDepenetration = 2.0f;   // m/s
    // Beam damping acts on the speed at which a beam opens or closes up to
    // this much and no more (0 = no limit). A lattice then stops ringing at
    // rest as fast as a well damped one, while a crash - the ends closing
    // at 25 m/s while the metal flows - loses next to nothing to it: crushed
    // metal takes energy by yielding, not by being sticky.
    float dampCapSpeed = 0.0f;       // m/s
    // Sub steps this body needs at least (0: the world's softSubsteps). With
    // one solver pass a stiff beam between light nodes is only as stiff as
    // m/(2h^2), and a car hitting a wall puts hundreds of kN through a chain
    // of them: at 8 its bulkhead gave 10 cm at 30 km/h, at 12 it holds.
    int   substeps = 0;
    float sleepSpeed = 0.04f;     // m/s
    float sleepTime  = 0.5f;      // s below it before the body sleeps
    // Which rigid bodies it meets: both must agree (RigidBody::layer, collideMask).
    uint32_t layer = 1u, collideMask = 0xFFFFFFFFu;
    bool  canSleep = true;
    // With canSleep off its owner says when. This is how: it may, together with
    // whatever lies against it. One of two alone would be woken by the other.
    bool  restful = false;
    bool  collideWorld = true;

private:
    void solveFolds(float h);
    void rubbed(const SoftRub& r);
    void facePanels();
    bool bolted(int g, int h) const { return (m_bolted[(size_t)g * panels.size() + (size_t)h]) != 0; }
    bool joined(int a, int b) const { return (m_joined[((size_t)a * x.size() + (size_t)b) >> 6] >> (((size_t)a * x.size() + (size_t)b) & 63)) & 1; }
    struct NodeShape { uint16_t node; int shape; };   // shape -1 = the ground
    // A side of a static shape (a post's axis, a box's edge) near a triangle.
    // key: shape, which side, triangle. p, d from the body's origin.
    // Bit 60 set: near a bar instead.
    struct TriSeg { uint64_t key = 0; int8_t side = 0; Vec3 p, d; float r = 0.0f; };
    struct TyreShape { int tyre; int shape; };

    friend class SoftContacts;                        // the skin against everything (SoftContact.h)
    std::vector<Vec3>       m_force;
    std::vector<Vec3>       m_face;      // out of the sheet at a shut panel's nodes; zero elsewhere
    std::vector<Vec3>       m_dx;        // this sub step's travel so far, per node
    std::vector<int>        m_cand;
    std::vector<NodeShape>  m_pairs;
    std::vector<TriSeg>     m_triSegs, m_triSegsWas;
    std::vector<TyreShape>  m_tyreShapes;
    std::vector<SoftGroupStats> m_groups;
    std::vector<SoftBreak>  m_breaks;
    std::vector<uint16_t>   m_order;     // beams by colour: no two in a run share a node
    void buildOrder();
    void recentre();
    // What the inner loop reads, packed and in colour order: 32 bytes a beam
    // read front to back, instead of 60 picked out of `beams` all over.
    // Rest length and yield are copied back to `beams` whenever they move.
    struct HotBeam {
        uint16_t a = 0, b = 0;
        uint16_t index = 0;          // into beams
        uint8_t  kind = 0, live = 1;
        float    rest = 1.0f;
        float    inv = 0.0f;         // 1 / (wa + wb + compliance / h^2)
        float    kap = 0.0f;         // damping share, min(c h, 1 / (wa + wb))
        float    lossK = 0.0f;       // J the damping takes per m^2 of travel
        float    yc = 0.0f, yt = 0.0f;
    };
    std::vector<HotBeam>    m_hot;
    std::vector<float>      m_hotForce;
    std::vector<uint64_t>   m_joined;    // node by node: a beam between them that holds (selfTouches)
    std::vector<uint8_t>    m_bolted;    // group by group: beams hold them together, or did
    bool                    m_selfWatch = false;
    int                     m_selfPair = -1;     // SoftContacts' for this outer step
    float                   m_flowedAt = 0.0f;   // plastic work when the outer step began
    bool                    m_flows = false;     // metal gave way in the step before
    std::vector<std::pair<uint16_t, Vec3>> m_panel;   // solveBeams: skin beams of this pass and their directions
    float m_preparedH = 0.0f;            // the sub step inv/kap were worked out for
    Vec3  m_lo, m_hi;
    float m_mass = 0.0f;
    float m_plasticWork = 0.0f;
    float m_dampLoss = 0.0f;
    float m_contactLoss = 0.0f;
    float m_still = 0.0f;
    int   m_brokenTotal = 0;
    int   m_contactCount = 0;
    int   m_selfTouching = 0;
    int   m_touching = 0;             // of those, with other bodies (SoftContacts)
    std::vector<Vec3> m_was;          // x at the start of the outer step
    float m_perStep = 0.0f;
    Vec3  m_contactJ;
    bool  m_awake = true;
};

} // namespace pm
