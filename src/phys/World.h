// =============================================================================
//  World.h - everything that moves, stepped together.
//
//  One clock for all of it: a fixed outer step of 1/240 s (the chassis' own
//  rate), each chopped into sub steps by what is in it - a car in a crash
//  wants 8, a body 4, a tumbling plank 2. Frames are fed through an
//  accumulator, so the physics does the same thing at 30 and 300 fps, and a
//  frame that took too long slows time down instead of spiralling.
//
//  Each outer step the moving things are grouped into ISLANDS: whatever is
//  touching, or could touch before the step ends, or is jointed, solves
//  together; everything else solves alone. Islands share nothing, so they go
//  to the thread pool whole, biggest first, and the answer does not depend on
//  the thread that got it.
//
//  An island that has been still for half a second goes to sleep and costs
//  nothing until something wakes it.
// =============================================================================
#pragma once
#include <cstdint>
#include <vector>
#include "../core/Math.h"
#include "Static.h"
#include "Soft.h"
#include "Rigid.h"
#include "SoftContact.h"
#include "Jobs.h"

namespace pm {

struct PhysStats {
    double stepMs = 0.0;        // wall time of the last step() call
    double worstMs = 0.0;       // worst single outer step in it
    int    outerSteps = 0;      // outer steps in the last step() call
    int    islands = 0;         // awake islands in the last outer step
    int    awakeSoft = 0;
    int    awakeRigid = 0;
    int    pairs = 0;           // dynamic pairs (soft-soft, rigid-rigid, mixed)
    double broadMs = 0.0;       // finding them and the islands, last outer step
};

// Something that has to act between outer steps, on the main thread: a car
// hybrid puts its chassis' forces into its lattice before a step and reads
// the body back out after it (CarHybrid.h).
class PhysStepHook {
public:
    virtual ~PhysStepHook() = default;
    virtual void beforeStep(float stepDt) = 0;
    virtual void afterStep(float stepDt) = 0;
};

class PhysWorld {
public:
    void init(StaticWorld* statics, int workers = -1);
    void shutdown();

    void add(SoftBody* b);
    void remove(SoftBody* b);
    int  softCount() const { return (int)m_soft.size(); }

    void addHook(PhysStepHook* h);
    void removeHook(PhysStepHook* h);

    RigidSet& rigids() { return m_rigid; }
    const RigidSet& rigids() const { return m_rigid; }

    // Feeds a frame. Returns the outer steps it ran.
    int  step(float frameDt);
    // One outer step, now. Tests call this directly.
    void stepOnce();
    // How far into the next outer step the frame ends, 0..1, for drawing.
    float alpha() const { return m_acc / stepDt; }

    Vec3  gravity = Vec3(0.0f, -9.81f, 0.0f);
    float stepDt = 1.0f / 240.0f;
    int   softSubsteps = 8;
    int   rigidSubsteps = 4;
    int   maxStepsPerFrame = 6;
    float broadCell = 2.0f;     // m, the pair grid

    SoftContacts& skins() { return m_skins; }
    // The rigid contacts of the last outer step, for whoever turns them into
    // sounds or cracks (PhysStepHook::afterStep). Off unless asked for. The
    // order does not depend on the threads.
    bool  keepContacts = false;
    const std::vector<RigidContact>& contacts() const { return m_contacts; }

    const PhysStats& stats() const { return m_stats; }
    JobPool& jobs() { return m_jobs; }
    const StaticWorld& statics() const { return *m_static; }
    double timeNow() const { return m_time; }

private:
    struct Unit {               // what an island is made of
        int kind;               // 0 = soft body, 1 = rigid group
        int index;
    };
    struct Island {
        int first = 0, count = 0;   // range in m_islandUnits
        int substeps = 1;
        float cost = 0.0f;
        int pairFirst = 0, pairCount = 0;   // its rigid group pairs in m_islandPairs
        int skinFirst = 0, skinCount = 0;   // its pairs with a soft body in m_islandSkins
    };
    int  find(int u);
    void unite(int a, int b);
    void buildIslands();
    void solveIsland(int i);

    StaticWorld* m_static = nullptr;
    std::vector<SoftBody*> m_soft;
    std::vector<PhysStepHook*> m_hooks;
    RigidSet m_rigid;
    SoftContacts m_skins;
    JobPool  m_jobs;

    std::vector<Unit>   m_units;
    std::vector<int>    m_parent;
    std::vector<Island> m_islands;
    std::vector<int>    m_islandUnits;
    std::vector<int>    m_order;
    // Island building (main thread only) and per-thread solving scratch,
    // grown before the jobs start so a warmed-up step allocates nothing.
    struct Box { Vec3 lo, hi; bool awake; bool moving; int unit; };
    std::vector<Box> m_boxes;
    // The grid the pairs are found in: every unit's fat bounds entered in
    // each cell they cover, sorted by cell; units too big for it are tested
    // against everyone.
    struct Entry { uint64_t key; int box; };
    std::vector<Entry> m_entries;
    std::vector<int>   m_big;
    std::vector<int>   m_pairA, m_pairB;       // overlapping units this step
    std::vector<int>   m_islandPairs;          // rigid group pairs by island, 2 ints each
    std::vector<int>   m_pairStart, m_pairFill;
    // Pairs with a soft body in them: which units, and what SoftContacts keeps for them.
    struct Skins { int a, b, pair; };
    std::vector<Skins> m_skinPairs;
    std::vector<int>   m_islandSkins;          // SoftContacts pairs by island
    std::vector<int>   m_skinStart, m_skinFill;
    std::vector<int> m_root, m_islandOf, m_start, m_fill, m_sorted;
    struct Scratch {
        std::vector<int> groups;
        std::vector<SoftBody*> softs;
        std::vector<RigidContact> contacts;
        std::vector<Vec3> at;             // where the rigid bodies were as the step began
        std::vector<Quat> turned;
        std::vector<RigidContact> kept;     // of every island this thread solved
    };
    std::vector<Scratch> m_scratch;
    struct Kept { int slot = 0, first = 0, count = 0; };
    std::vector<Kept>         m_kept;       // by island: where its contacts are
    std::vector<RigidContact> m_contacts;
    float  m_acc = 0.0f;
    double m_time = 0.0;
    PhysStats m_stats;
};

} // namespace pm
