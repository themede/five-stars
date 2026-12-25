// =============================================================================
//  Break.h - things that come apart.
//
//  A prop is pieces and bonds (PropDef.h). Bonded to the ground and whole, it
//  is a few static shapes and costs nothing. Loose and whole, it is one rigid
//  body. When something runs into it, this is what happens, in the step before
//  the two would have touched:
//
//    1. the blow: how hard everything that touches the thing would push it if
//       it did not give at all (one inelastic collision, worked out for all of
//       them together, a car behind a board behind a rail included), and how
//       much energy that would eat;
//    2. the load: that push goes through the pieces and bonds as it does
//       through any frame (BreakNet.h), so every nail gets its own pull, shear
//       and bending;
//    3. the weakest one gives: a nail draws, a hinge bends, a board snaps where
//       it is bent most (Shatter.h), a pane cracks. It takes its energy from
//       the blow. The load finds its new way round, the next weakest gives, and
//       so on until the energy is spent or nothing that was hit still holds;
//    4. whoever hit it slows down by exactly what was eaten, and whatever is no
//       longer joined goes on as bodies of its own, with the weight, inertia,
//       speed and spin it had as part of the whole.
//
//  So nobody ever drives into a fence that is a wall for one step and planks
//  the next, there are no hit points, and what a fence costs a car comes out
//  of nails and wood. A steady load - a man on a table, the board hanging from
//  a post - goes through 2 and 3 with its force instead of an energy.
//
//  A bond that bends and `hangs` turns into a joint: a rail with one post gone
//  hangs from the other, a door without its latch swings.
//
//  All of it runs on the main thread between the world's steps.
// =============================================================================
#pragma once
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>
#include "../core/Math.h"
#include "BreakNet.h"
#include "Collide.h"
#include "PropDef.h"
#include "Shatter.h"
#include "World.h"

namespace pm {

// What happened, for sounds, dust and the camera.
struct BreakEvent {
    enum Kind : uint8_t {
        BondBroke,      // a joint let go
        BondBent,       // it bent and still holds: the thing hangs by it
        PieceBroke,     // a board, a brick, a pane went to bits
        PieceCracked,   // laminated glass: a web, still in one sheet
        Held,           // a blow that could have broken something and did not
        Gone,           // a loose piece was cleared away
        Pierced         // a round went in: a hole at `at`, size m^2 across it
    };
    Kind     kind = Held;
    PhysMat  mat = PhysMat::Default;
    uint32_t id = 0;            // whose
    int      piece = -1;        // PieceBroke: the one that is no more
    Vec3     at;                // world
    Vec3     dir;               // which way it was pushed
    float    energy = 0.0f;     // J it took
    float    size = 0.0f;       // m^2 of the bond or of new cracks: how much dust
};

// Something that hits and is not a body of the physics world: a fist, a boot,
// a round.
struct BreakBlow {
    Vec3  at;                   // where it lands, world
    Vec3  dir = Vec3(0, 0, 1);  // unit
    float mass = 3.0f;          // kg behind it: a fist with its arm 3, a boot 8, a rifle round 0.008
    float speed = 8.0f;         // m/s
    float reach = 0.08f;        // m: the nearest piece within this of `at` is the one it hits
    float stiffness = 2.0e4f;   // N/m of what lands: a bare fist 2e4, a boot 6e4, a round 1e8
};
struct BreakAnswer {
    uint32_t id = 0;            // 0: nothing there
    int   piece = -1;
    bool  broke = false;        // a bond or a piece gave
    float energy = 0.0f;        // J it cost
    float speedLeft = 0.0f;     // m/s of the one that hit, going on; 0 = stopped
    Vec3  impulse;              // N s the thing got
};

// A solid the game moves itself: a car on its chassis, a character's capsule
// as a box. sweep() clears its way and slows it down.
struct BreakMover {
    Vec3  x, v, w;              // centre of mass, speed, spin (world)
    Quat  q = Quat::identity();
    Vec3  c, half = Vec3(0.5f, 0.5f, 0.5f);     // its box, from the centre of mass, in its own axes
    float mass = 1350.0f;
    Vec3  inertia = Vec3(400, 1800, 1700);      // about its own axes, kg m^2
    PhysMat mat = PhysMat::SheetSteel;
    Vec3  push;                 // comes back: how far to move it, besides v dt, out of what still stands
};

// One piece as it is now, to draw or to look at.
struct BreakView {
    uint32_t id = 0;
    int      piece = -1;
    int      user = -1;
    PhysMat  mat = PhysMat::Default;
    Vec3     pos;               // where the prop's own axes are for this piece, world
    Quat     rot = Quat::identity();
    const PropPiece* whole = nullptr;       // a piece as it was made, or
    const Shard*     shard = nullptr;       // what is left of one (corners, outline: prop axes)
    const std::vector<Vec3>* web = nullptr; // cracks to draw on it: two ends each, prop axes
    float    grain = 0.0f;      // m, tempered glass: draw it as crumbs this big (shardCrumbs)
    float    apart = 0.0f;      // and how far they have come apart, 0..1
    float    show = 1.0f;       // 1..0 as it is cleared away
    bool     loose = false;
};

struct BreakStats {
    int   things = 0, loose = 0, bodies = 0;
    int   works = 0;            // blows and loads worked out in the last step
    float ms = 0.0f;            // both hooks, the last step
};

class BreakWorld : public PhysStepHook {
public:
    ~BreakWorld() override { shutdown(); }
    // Both must outlive it. It adds shapes to `statics`: call statics.build()
    // after adding things, as after anything else.
    void init(PhysWorld& world, StaticWorld& statics);
    void shutdown();

    // Stands or lies the thing at pos / rot (the prop's axes). With a bond to
    // the ground it is part of the scenery until it breaks, without one it is
    // a body at once. 0: a number in the def or the place is not one, or the
    // pool is full of things still whole. A number comes round again only after
    // 65 thousand things in the same slot.
    uint32_t add(const PropDef& def, const Vec3& pos, const Quat& rot = Quat::identity(), int user = -1);
    // A loose thing whose body somebody else made and looks after, its def's
    // axes at bodyPos / bodyRot in the body's. When it breaks `onTake` is
    // called with that body, to be let go of, and the pieces are ours. (Left
    // empty: the body is removed here.)
    uint32_t adopt(const PropDef& def, int body, const Vec3& bodyPos, const Quat& bodyRot, int user = -1);
    std::function<void(uint32_t id, int body)> onTake;
    void remove(uint32_t id);
    bool alive(uint32_t id) const { return find(id) >= 0; }
    bool broken(uint32_t id) const;         // anything bent, cracked, off or in pieces
    int  user(uint32_t id) const;
    // Whose a static shape or a rigid body is; 0 = not ours.
    uint32_t ofShape(int shape, int* piece = nullptr) const;
    uint32_t ofBody(int body) const;

    // ---- blows that are not rigid bodies: between steps, main thread --------
    BreakAnswer strike(const BreakBlow& b);
    // Before the mover is moved by dt: what is in its way gives or does not,
    // and v and w come back changed by what that cost. Then x += v dt + push.
    // True if anything broke.
    bool sweep(BreakMover& m, float dt);
    // A pressure wave: `impulse` N s per m^2 facing it a metre away, falling
    // off as the square of the distance. How many things broke.
    int  blast(const Vec3& at, float impulse, float radius);
    // A steady pull on one point of a thing (a rope, a tow bar), N: what it
    // breaks goes at once, one thing after another, until a part comes off or
    // all that is left holds. True if something gave.
    bool pull(uint32_t id, const Vec3& at, const Vec3& force);

    // ---- once a frame -------------------------------------------------------
    // Old crumbs fade, what is far off and out of sight goes.
    void frame(float dt, const Vec3& eye, const Vec3& look);
    std::vector<BreakEvent> events;         // oldest first; whoever reads it clears it
    // Every piece of every thing, or only of those that are broken or loose.
    void each(const std::function<void(const BreakView&)>& f, bool onlyBroken = false) const;

    // ---- saved games --------------------------------------------------------
    // The state of one thing as text, and back onto the same thing whole again.
    // It keeps the blows, not the splinters.
    std::string save(uint32_t id) const;
    bool load(uint32_t id, const std::string& text);

    // ---- settings -----------------------------------------------------------
    int   pool = 512;                       // loose lumps at most, over all things
    float farAway = 150.0f;                 // m, past which what is out of sight is cleared
    float crumbLife = 6.0f;                 // s a crumb or sliver lies there
    float fadeTime = 1.2f;                  // s it takes to go
    // What a body the game moves by hand weighs, kg: somebody walking, a lift.
    // Empty: 80, a person.
    std::function<float(int body)> massOf;
    float calmAfter = 2.0f;                 // s without a brisk move after which slow things are slowed further
    int   shardsMost = 32;                  // of one piece

    const BreakStats& stats() const { return m_stats; }
    int looseCount() const { return m_live; }

    void beforeStep(float dt) override;
    void afterStep(float dt) override;

private:
    enum { kPlanted = -1, kGone = -2 };
    struct Piece {
        int     def = -1;                   // its number in the def; -1 = a fragment
        int     lump = kPlanted;            // the loose lump it is in
        PhysMat mat = PhysMat::Wood;
        SolidMass m;                        // prop axes
        Vec3    c, half;                    // its box, or the one that stands for it, prop axes
        Quat    q = Quat::identity();
        Vec3    lo, hi;                     // bounds, prop axes
        bool    one = false;                // it is one box, so it can snap or shatter
        bool    tiny = false, cracked = false, laminated = false;
        int     shard = -1;                 // index into Built::shards
        int     web = -1;                   // index into Built::webs
        float   left = 1.0f;                // of its strength, after blows it held
        float   grain = 0.0f;
        float   film = 0.0f;                // J cracked laminated glass still stretches for
        Vec3    kick;                       // m/s it was thrown with as it broke off, prop axes
    };
    enum BondState : uint8_t { Whole, Bent, Broken };
    struct Bond {
        int   a = -1, b = -1;
        Vec3  at, n;
        float area = 0.0f;
        float T = 0.0f, S = 0.0f, M = 0.0f, W = 0.0f, E = 0.0f;     // N, N, N m, N m twisted, J
        float kn = 0.0f, kt = 0.0f, kb = 0.0f, kw = 0.0f;
        bool  hangs = false;
        BondState state = Whole;
        float left = 1.0f;
    };
    struct Built {
        std::vector<Piece> pieces;
        std::vector<Bond>  bonds;
        std::vector<Shard> shards;
        std::vector<std::vector<Vec3>> webs;
    };
    struct Kind {
        PropDef def;
        Built   fresh;
        Vec3    lo, hi;
        float   least = 0.0f;               // J: nothing in it gives for less
        bool    borne = false;              // standing upright it bears its own weight
    };
    struct Cut { int piece = -1; ShatterBlow blow; };
    struct Hinge { int bond = -1, joint = -1, la = -1, lb = -1; float age = 0.0f; };
    struct Shape { int piece = -1, shape = -1; Vec3 lo, hi; };  // with its bounds when it was put there
    // The last blow it had and stood, J, and when; what it is asked this step.
    struct Stood { float e = 0.0f, ask = 0.0f; int tick = -1000, asked = -1; uint32_t key = 0; };
    struct Thing {
        uint32_t gen = 0;
        bool  live = false;
        bool  planted = false;              // has something standing in the scenery
        int   kind = -1, user = -1;
        Vec3  pos;
        Quat  rot = Quat::identity();
        Vec3  lo, hi;                       // of what is planted, world
        std::unique_ptr<Built> own;         // from the first break on
        std::vector<Shape> shapes;
        std::vector<Cut>   cuts;
        std::vector<Hinge> hinges;
        std::vector<int>   lumps;
        int   sore = -1;                    // a piece next to the last break
        bool  asked = false;                // its steady load is to be looked at
        bool  fresh = false;                // for the first time, with nothing on it
        int   weighed = -1000;              // when it last was
        int   held = -1000;                 // when it last said that it held, and what
        float heldE = 0.0f;
        bool  hung = false;                 // it is in m_hung
        Stood stood;
    };
    struct Lump {
        bool  live = false;
        uint32_t serial = 0;
        int   thing = -1;
        std::vector<int> pieces;
        SolidMass m;                        // prop axes
        Quat  axes = Quat::identity();      // principal, prop axes
        Vec3  I;
        bool  whole = false;                // every piece in place: it collides with the def's shell
        bool  breakable = false, tiny = false, foreign = false;
        // Its bodies, and where each one's axes are in the prop's.
        std::vector<int>  bodies;
        std::vector<Vec3> bc;
        std::vector<Quat> bq;
        Vec3  P;                            // the prop's axes, world
        Quat  R = Quat::identity();
        float awakeFor = 0.0f, lying = 0.0f, fade = -1.0f;
        float apart = 0.0f;                 // tempered: 0 one clump, 1 crumbs all over
        int   quiet = 0;                    // looks in a row its heap was at rest
        bool  laid = false;                 // asleep, and seen to be out of the ground
        bool  lies = false;                 // on something that stands still, and nobody is moving it
        Vec3  lo, hi;                       // bounds, prop axes
        float reach = 0.0f;                 // from the centre of mass to its farthest corner
        float least = 0.0f;                 // J: nothing in it gives for less
        bool  held = false;                 // hangs from something that stands
        Stood stood;
    };
    // A thing or part of it a blow may land on: lump = -1: what is planted.
    enum class Mode : uint8_t { Blow, Weight, LetGo };
    struct Target { int thing = -1, lump = -1; uint32_t serial = 0; Mode mode = Mode::Blow; };

    // What a body or a piece looks like to a blow.
    struct Geo {
        bool cap = false;
        BoxPose box;
        Vec3 a0, a1;
        float r = 0.0f;
        void bounds(Vec3& lo, Vec3& hi) const;
    };
    // Everything that moves and might touch, once per step.
    struct Unit { int body = -1, lump = -1; Vec3 lo, hi, v; float rim = 0.0f, speed = 0.0f, im = 0.0f; };
    struct Side {
        int   unit = -1;                    // m_units, or
        int   given = -1;                   // m_given: a blow or mover from outside
        Vec3  x, v, w, v1, w1;              // v1, w1: before the target is met
        Vec3  v0, w0;                       // as they are before anything has met
        float im = 0.0f;
        Vec3  ii[3];
        float k = 1.0e6f;                   // N/m
    };
    struct Touch {
        int   s = 0, o = 1;                 // sides: s pushes o along n. 0 = the scenery, 1 = the target
        int   piece = -1;                   // of the target
        bool  both = false;                 // a hinge: it pulls too
        Vec3  at, n, t1, t2;
        float mu = 0.5f;
        float v = 0.0f;                     // closing speed as the target is met
        float jn = 0.0f, j1 = 0.0f, j2 = 0.0f, dj = 0.0f, part = 1.0f;
        // Per direction (n, t1, t2): its lever about each side's centre, and
        // the spin a unit of impulse gives there.
        struct Row { Vec3 la, lb, sa, sb; float m = 0.0f; } row[3];
    };
    struct Given { BreakMover m; int piece = -1; Vec3 at, dir; bool point = false; };
    struct Load { int next = -1; Vec3 p, f, m; };
    // What may give next, and at what share of the load.
    struct Weak { float s = 1e30f; int link = -1, piece = -1; bool bends = false; Vec3 at, dir; float need = 0.0f; };
    // One target being worked out.
    struct Job {
        Target g;
        const Built* w = nullptr;
        bool  loose = false, blow = true;
        bool  own = false;                  // its pieces say themselves which lump they are in
        Vec3  P, dir;                       // where its axes are; which way it is pushed, world
        Quat  R = Quat::identity();
        Vec3  sum, acc, spin;               // all that touches it; what that would do to it as a whole
        float squeeze = 0.0f, left = 0.0f, used = 0.0f;
        double C = 0.0;                     // how far it gives, for a load of 1
        size_t given = 0;                   // of m_loads: not from bonds
        int   root = -1;
        int   first = 0;                    // the node of the piece it lands on
        float fast = 0.0f;                  // m/s it comes at
        float quick = 0.0f;                 // 1/s: how soon it is over; 0 = there is all the time to spread
    };

    int  find(uint32_t id) const;
    const Built& built(const Thing& t) const { return t.own ? *t.own : m_kinds[(size_t)t.kind]->fresh; }
    Built& mine(Thing& t);
    int  kindOf(const PropDef& def);
    float moverMass(int body) const;
    bool still(const Shape& s) const;                   // the scenery has it as we put it
    bool pierce(const BreakBlow& b, const Vec3& dir, int ti, int lump, int piece);
    static void finishBond(Bond& b, const PropBond& p, const Built& w);
    static int  cutPiece(Built& w, const Cut& c);       // the first of the new pieces, -1: it did not come apart
    static float least(const Piece& p);

    // scenery
    void plant(int ti, int piece);
    void unplant(int ti, int piece);
    void wakeNear(const Vec3& lo, const Vec3& hi);
    void enter(int ti);                                 // the map of planted things
    void leave(int ti);

    // loose lumps, and the only place that knows how a lump is made of bodies
    int  newLump();
    void setUp(int li, int ti, const Vec3& P, const Quat& R);   // its pieces are listed: weigh them
    void freeLump(int li, bool gone);
    void makeBodies(int li, const Vec3& v, const Vec3& w);
    void killBodies(int li);
    void readPose(int li);
    void velocity(int li, Vec3& v, Vec3& w) const;
    void setVelocity(int li, const Vec3& v, const Vec3& w);
    void moveLump(int li, const Vec3& by);
    void hold(int li);                                  // several bodies as one
    bool lumpAwake(int li) const;
    void bodyGeos(int body, const Vec3& P, const Quat& R, std::vector<Geo>& out) const;
    int  bodyForPiece(int li, int piece) const;
    int  evict();

    void regroup(int ti, int li);                       // after bonds gave: who is still joined to whom
    void hang(int ti);                                  // joints for what hangs
    void lay(int li);
    void settleDown();
    void dropHinges(int ti, int li);

    // a blow
    void listUnits();
    static float energy(const Unit& a, const Unit& b);
    void lookRound();                                   // who is about to hit what hard enough to matter
    void pieceGeos(const Thing& t, const Piece& p, std::vector<Geo>& out) const;
    bool gather(const Target& g, Mode mode, float dt);
    void meetTouch(int s, int o, int piece, const Geo* a, int na, const Geo* b, int nb, float dt, float mu);
    int  sideOf(int unit, const Vec3& P, const Quat& R);
    float collide(const Target& g, float dt, float enough, bool again);     // 0 at once if it cannot come to `enough` J
    void weakPiece(const Piece& p, int node, bool moves, const Vec3& a, const Vec3& al, Weak& best, float& give) const;
    uint32_t idOf(int ti) const;
    bool here(const Job& j, int p) const {
        return (j.own ? j.w->pieces[(size_t)p].lump : j.g.lump) == j.g.lump && !m_off[(size_t)p];
    }
    void listBonds(const Built& w);
    void pickNodes(Job& j);
    void addLoad(int node, const Vec3& at, const Vec3& f, const Vec3& m);
    void loadNodes(Job& j, float dt);
    static float strain(const Bond& b, const NetForce& f, bool& bends, float& need);
    Weak weakest(Job& j);
    void giveBonds(Job& j, const Weak& weak);
    bool givePiece(Job& j, const Weak& weak);
    bool cameAway(const Job& j);
    int  partAt(const Built& w, const Vec3& at, int lump) const;
    void firstEdge(uint32_t seed);
    bool work(const Target& g, float dt);
    float settle(const Target& g, float share);         // the impulses go to whoever they belong to; the share that went
    void drain(float dt);
    void push(int ti, int li, Mode mode = Mode::Blow);
    void weighSoon(int ti, bool fresh = false);
    void shove(int li, float dt);
    int  nearest(const Vec3& at, float reach, int& piece, int& lump) const;

    PhysWorld*   m_world = nullptr;
    StaticWorld* m_static = nullptr;
    std::vector<std::unique_ptr<Kind>> m_kinds;
    std::vector<Thing> m_things;
    std::vector<int>   m_freeThings;
    std::vector<Lump>  m_lumps;
    std::vector<int>   m_freeLumps;
    std::vector<int>   m_ofBody;                        // by body: lump
    std::vector<int>   m_shapeThing, m_shapePiece;      // by static shape
    std::vector<int>   m_asked;                         // things whose steady load is to be looked at
    std::vector<int>   m_hung;                          // things with something hanging
    std::unordered_map<int64_t, std::vector<int>> m_map;
    int      m_live = 0;
    uint32_t m_serial = 0, m_seed = 1;
    bool     m_rebuild = false;
    double   m_time = 0.0;
    int      m_tick = 0;
    BreakStats m_stats;

    // scratch, kept so that a warmed up step allocates nothing
    std::vector<Unit>   m_units;                        // what is awake, by its low x
    std::vector<std::pair<float, int>> m_near;          // of m_units, the one with the most in it first
    bool                m_listed = false;
    bool                m_muted = false;                // work() was not done: the same as a moment ago
    int                 m_waited = 0;                   // steps since anything was weighed
    std::vector<double> m_rest;                         // what their own mass holds the blocks with
    std::vector<Side>   m_sides;
    std::vector<Touch>  m_touch;
    std::vector<Given>  m_given;
    std::vector<Geo>    m_ga, m_gb;
    std::vector<int>    m_found;
    std::vector<Target> m_todo;
    std::vector<char>   m_off;                          // by piece: no longer held, not sorted out yet
    std::vector<int>    m_loadHead;
    struct Heap { int up = 0, group = 0; bool calm = true, still = true, rest = false, borne = false; Vec3 lo, hi; float m = 0.0f, e = 0.0f; int quiet = 1 << 20; };
    std::vector<Heap>   m_heap;                         // awake groups, those that touch joined up
    std::vector<int>    m_heapOf;                       // by group
    std::vector<int>    m_nodeOf, m_nodes, m_order, m_bondAt, m_bondList, m_linkBond, m_loadOf, m_root;
    std::vector<NetLink> m_links;
    std::vector<NetForce> m_forces;
    std::vector<double> m_f, m_x;
    std::vector<Load>   m_loads;
    std::vector<Vec3>   m_extra;                        // force and place, two a pull
    BreakNet            m_net;
    BreakAnswer         m_answer;
};

} // namespace pm
