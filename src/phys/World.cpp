// =============================================================================
//  World.cpp - the clock, the islands and the pool.
// =============================================================================
#include "World.h"
#include <algorithm>
#include <chrono>

namespace pm {

void PhysWorld::init(StaticWorld* statics, int workers) {
    m_static = statics;
    m_jobs.start(workers);
    m_acc = 0.0f;
    m_time = 0.0;
}

void PhysWorld::shutdown() {
    m_jobs.stop();
    m_soft.clear();
    m_rigid.clear();
}

void PhysWorld::add(SoftBody* b) {
    if (std::find(m_soft.begin(), m_soft.end(), b) == m_soft.end()) m_soft.push_back(b);
}

void PhysWorld::remove(SoftBody* b) {
    m_soft.erase(std::remove(m_soft.begin(), m_soft.end(), b), m_soft.end());
}

int PhysWorld::step(float frameDt) {
    const auto t0 = std::chrono::high_resolution_clock::now();
    m_acc += std::max(frameDt, 0.0f);
    int n = 0;
    m_stats.worstMs = 0.0;
    while (m_acc >= stepDt * 0.9999f && n < maxStepsPerFrame) {
        const auto s0 = std::chrono::high_resolution_clock::now();
        stepOnce();
        const double ms = std::chrono::duration<double, std::milli>(
            std::chrono::high_resolution_clock::now() - s0).count();
        m_stats.worstMs = std::max(m_stats.worstMs, ms);
        m_acc -= stepDt;
        ++n;
    }
    // Behind by more than the cap: drop the rest rather than spiral.
    if (n == maxStepsPerFrame && m_acc > stepDt) m_acc = 0.0f;
    if (m_acc < 0.0f) m_acc = 0.0f;
    m_stats.outerSteps = n;
    m_stats.stepMs = std::chrono::duration<double, std::milli>(
        std::chrono::high_resolution_clock::now() - t0).count();
    return n;
}

int PhysWorld::find(int u) {
    while (m_parent[(size_t)u] != u) {
        m_parent[(size_t)u] = m_parent[(size_t)m_parent[(size_t)u]];
        u = m_parent[(size_t)u];
    }
    return u;
}

void PhysWorld::unite(int a, int b) {
    a = find(a); b = find(b);
    if (a == b) return;
    // The lower index is the root: the island's identity does not depend on
    // the order pairs were found in.
    if (a < b) m_parent[(size_t)b] = a; else m_parent[(size_t)a] = b;
}

void PhysWorld::buildIslands() {
    m_units.clear();
    for (int i = 0; i < (int)m_soft.size(); ++i) m_units.push_back({ 0, i });
    for (int g = 0; g < m_rigid.groupCount(); ++g)
        if (!m_rigid.groupBodies(g).empty()) m_units.push_back({ 1, g });
    const int nu = (int)m_units.size();
    m_parent.resize((size_t)nu);
    for (int i = 0; i < nu; ++i) m_parent[(size_t)i] = i;

    // Fat bounds per unit, then sweep along x.
    std::vector<Box>& boxes = m_boxes;
    boxes.clear();
    boxes.reserve((size_t)nu);
    for (int u = 0; u < nu; ++u) {
        Box b;
        b.unit = u;
        if (m_units[(size_t)u].kind == 0) {
            SoftBody& s = *m_soft[(size_t)m_units[(size_t)u].index];
            s.bounds(b.lo, b.hi);
            const float r = s.maxSpeed() * stepDt * 1.5f + 0.05f;
            b.lo -= Vec3(r); b.hi += Vec3(r);
            b.awake = s.awake();
        } else {
            const int g = m_units[(size_t)u].index;
            m_rigid.groupBounds(g, 0.03f, b.lo, b.hi);
            b.awake = m_rigid.groupAwake(g);
        }
        boxes.push_back(b);
    }
    std::sort(boxes.begin(), boxes.end(), [](const Box& a, const Box& b) {
        return a.lo.x < b.lo.x || (a.lo.x == b.lo.x && a.unit < b.unit);
    });
    m_stats.pairs = 0;
    for (size_t i = 0; i < boxes.size(); ++i) {
        for (size_t j = i + 1; j < boxes.size() && boxes[j].lo.x <= boxes[i].hi.x; ++j) {
            const Box& a = boxes[i];
            const Box& b = boxes[j];
            if (!a.awake && !b.awake) continue;
            if (a.lo.y > b.hi.y || a.hi.y < b.lo.y || a.lo.z > b.hi.z || a.hi.z < b.lo.z) continue;
            // A sleeper something is about to touch wakes up now.
            for (const Box* s : { &a, &b }) {
                if (s->awake) continue;
                const Unit& un = m_units[(size_t)s->unit];
                if (un.kind == 0) m_soft[(size_t)un.index]->wake();
                else m_rigid.wakeGroup(un.index);
            }
            unite(a.unit, b.unit);
            ++m_stats.pairs;
        }
    }

    // Collect islands of awake units.
    m_islands.clear();
    m_islandUnits.clear();
    m_islands.reserve((size_t)nu);
    m_islandUnits.reserve((size_t)nu);
    std::vector<int>& root = m_root;
    root.resize((size_t)nu);
    for (int u = 0; u < nu; ++u) root[(size_t)u] = find(u);
    std::vector<int>& islandOf = m_islandOf;
    islandOf.assign((size_t)nu, -1);
    // Counting sort of units by island: no vector of vectors, nothing to
    // allocate once the arrays have grown to the world's size.
    std::vector<int>& start = m_start;
    std::vector<int>& fill = m_fill;
    std::vector<int>& sorted = m_sorted;
    start.reserve((size_t)nu + 1);
    fill.reserve((size_t)nu + 1);
    int islands = 0;
    for (int u = 0; u < nu; ++u) {
        const int r = root[(size_t)u];
        if (islandOf[(size_t)r] < 0) islandOf[(size_t)r] = islands++;
    }
    start.assign((size_t)islands + 1, 0);
    for (int u = 0; u < nu; ++u) start[(size_t)islandOf[(size_t)root[(size_t)u]] + 1]++;
    for (int i = 0; i < islands; ++i) start[(size_t)i + 1] += start[(size_t)i];
    fill.assign(start.begin(), start.end() - 1);
    sorted.resize((size_t)nu);
    for (int u = 0; u < nu; ++u) sorted[(size_t)fill[(size_t)islandOf[(size_t)root[(size_t)u]]]++] = u;
    for (int ii = 0; ii < islands; ++ii) {
        Island isl;
        bool any = false;
        isl.first = (int)m_islandUnits.size();
        for (int k = start[(size_t)ii]; k < start[(size_t)ii + 1]; ++k) {
            const int u = sorted[(size_t)k];
            const Unit& un = m_units[(size_t)u];
            if (un.kind == 0) {
                SoftBody& s = *m_soft[(size_t)un.index];
                any |= s.awake();
                isl.substeps = std::max(isl.substeps, softSubsteps);
                isl.cost += (float)(s.nodeCount() + s.beamCount());
            } else {
                any |= m_rigid.groupAwake(un.index);
                isl.substeps = std::max(isl.substeps, rigidSubsteps);
                isl.cost += m_rigid.groupCost(un.index);
            }
            m_islandUnits.push_back(u);
        }
        isl.count = (int)m_islandUnits.size() - isl.first;
        isl.cost *= (float)isl.substeps;
        if (any) m_islands.push_back(isl);
        else m_islandUnits.resize((size_t)isl.first);
    }
    // Biggest first, ties by first unit: a stable order for the pool.
    std::sort(m_islands.begin(), m_islands.end(), [&](const Island& a, const Island& b) {
        if (a.cost != b.cost) return a.cost > b.cost;
        return m_islandUnits[(size_t)a.first] < m_islandUnits[(size_t)b.first];
    });
}

void PhysWorld::solveIsland(int ii) {
    const Island& isl = m_islands[(size_t)ii];
    const StaticWorld& world = *m_static;
    // Scratch of the thread running this island, sized in stepOnce().
    Scratch& sc = m_scratch[(size_t)JobPool::slot()];
    std::vector<int>& groups = sc.groups;
    std::vector<SoftBody*>& softs = sc.softs;
    std::vector<RigidContact>& contacts = sc.contacts;
    groups.clear();
    softs.clear();
    for (int k = 0; k < isl.count; ++k) {
        const Unit& un = m_units[(size_t)m_islandUnits[(size_t)(isl.first + k)]];
        if (un.kind == 0) softs.push_back(m_soft[(size_t)un.index]);
        else groups.push_back(un.index);
    }
    for (SoftBody* s : softs) { if (!s->awake()) s->wake(); s->beginStep(world, stepDt); }
    for (int g : groups) {
        if (!m_rigid.groupAwake(g)) m_rigid.wakeGroup(g);   // only the sleepers: waking resets the still clock
        m_rigid.beginGroup(g, world, stepDt);
    }

    const float h = stepDt / (float)isl.substeps;
    const int ng = (int)groups.size();
    contacts.clear();
    if (ng) m_rigid.findContacts(groups.data(), ng, world, stepDt, contacts);
    for (int s = 0; s < isl.substeps; ++s) {
        for (SoftBody* b : softs) b->predict(h, gravity);
        if (ng && s > 0 && m_rigid.spinsFast(groups.data(), ng, h)) {
            // Something spun up this step: find the contacts again for the
            // rest of it, warm started from the impulses so far.
            m_rigid.storeContacts(groups.data(), ng, contacts);
            m_rigid.findContacts(groups.data(), ng, world, h * (float)(isl.substeps - s), contacts);
        }
        if (ng) {
            m_rigid.integrateVelocities(groups.data(), ng, h, gravity);
            m_rigid.warmJoints(groups.data(), ng);
            m_rigid.warmStart(contacts);
            m_rigid.solveJoints(groups.data(), ng, h, true);
            m_rigid.solveContacts(contacts, h, true);
            m_rigid.integratePositions(groups.data(), ng, h);
            m_rigid.solveJoints(groups.data(), ng, h, false);
            m_rigid.solveContacts(contacts, h, false);
        }

        for (SoftBody* b : softs) b->solveBeams(h);
        for (SoftBody* b : softs) b->solveWorld(world, h);
        for (SoftBody* b : softs) b->finishSubstep(h);
    }
    if (ng) {
        m_rigid.restitution(contacts);
        m_rigid.storeContacts(groups.data(), ng, contacts);
    }
    for (SoftBody* s : softs) s->endStep(stepDt);
    float still = 1.0e30f;
    for (int g : groups) still = std::min(still, m_rigid.endGroup(g, stepDt));
    bool softsAsleep = true;
    for (SoftBody* s : softs) softsAsleep &= !s->awake();
    if (ng && softsAsleep && still >= m_rigid.sleepTime)
        for (int g : groups) m_rigid.sleepGroup(g);
}

void PhysWorld::stepOnce() {
    buildIslands();
    m_stats.islands = (int)m_islands.size();
    m_scratch.resize((size_t)m_jobs.workers() + 1);
    for (Scratch& sc : m_scratch) {
        sc.softs.reserve(m_soft.size());
        sc.groups.reserve((size_t)m_rigid.groupCount());
        sc.contacts.reserve(4096);
    }
    auto job = [this](int i) { solveIsland(i); };
    m_jobs.forEach((int)m_islands.size(), job);
    m_stats.awakeSoft = 0;
    for (SoftBody* s : m_soft) m_stats.awakeSoft += s->awake() ? 1 : 0;
    m_stats.awakeRigid = 0;
    for (int i = 0; i < m_rigid.bodyCount(); ++i)
        m_stats.awakeRigid += (m_rigid.body(i).alive && m_rigid.body(i).awake) ? 1 : 0;
    m_time += stepDt;
}

} // namespace pm
