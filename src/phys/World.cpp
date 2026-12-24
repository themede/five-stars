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
    m_hooks.clear();
    m_rigid.clear();
    m_skins.clear();
}

void PhysWorld::add(SoftBody* b) {
    if (std::find(m_soft.begin(), m_soft.end(), b) == m_soft.end()) m_soft.push_back(b);
}

void PhysWorld::addHook(PhysStepHook* h) {
    if (std::find(m_hooks.begin(), m_hooks.end(), h) == m_hooks.end()) m_hooks.push_back(h);
}

void PhysWorld::removeHook(PhysStepHook* h) {
    m_hooks.erase(std::remove(m_hooks.begin(), m_hooks.end(), h), m_hooks.end());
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
            // Asleep is not standing still: a car lattice sleeps while its
            // chassis carries it down the road (SoftBody::placeRigid).
            b.moving = b.awake || s.maxSpeed() > 0.05f;
        } else {
            const int g = m_units[(size_t)u].index;
            m_rigid.groupBounds(g, 0.03f, b.lo, b.hi);
            b.awake = b.moving = m_rigid.groupAwake(g);
        }
        boxes.push_back(b);
    }
    // Pairs: a hash grid by sorting. Each box goes into every cell of
    // broadCell it covers; boxes sharing a cell are tested, and a pair is
    // kept only in the cell holding the low corner of their overlap, so a
    // pair sharing several cells is reported once. Sleeping pairs are skipped.
    m_stats.pairs = 0;
    m_pairA.clear();
    m_pairB.clear();
    m_entries.clear();
    m_big.clear();
    // Room for the world as it is, with slack: a warmed up step allocates
    // nothing even when a tumbling box starts to cover more cells.
    // A car at speed does so in every step, up to the 64 at which it is "big".
    const size_t cells = (size_t)nu * 16 + m_soft.size() * 64;
    if (m_entries.capacity() < cells) m_entries.reserve(cells);
    if (m_pairA.capacity() < (size_t)nu * 8) { m_pairA.reserve((size_t)nu * 8); m_pairB.reserve((size_t)nu * 8); }
    if (m_islandPairs.capacity() < (size_t)nu * 16) m_islandPairs.reserve((size_t)nu * 16);
    if (m_big.capacity() < (size_t)nu) m_big.reserve((size_t)nu);
    if (m_skinPairs.capacity() < (size_t)nu * 8) { m_skinPairs.reserve((size_t)nu * 8); m_islandSkins.reserve((size_t)nu * 8); }
    m_skinPairs.clear();
    m_skins.begin();
    const float inv = 1.0f / broadCell;
    auto cellKey = [](int ix, int iy, int iz) {
        const uint64_t m = 0x1FFFFFu;
        return (((uint64_t)(ix + (1 << 20)) & m) << 42) | (((uint64_t)(iy + (1 << 20)) & m) << 21) |
               ((uint64_t)(iz + (1 << 20)) & m);
    };
    auto cellOf = [&](float v) { return (int)std::floor(v * inv); };
    // A sleeper away from everything that moves is in no pair: it costs its bounds.
    Vec3 wlo(1e30f), whi(-1e30f);
    for (const Box& b : boxes) if (b.moving) { wlo = minV(wlo, b.lo); whi = maxV(whi, b.hi); }
    for (int i = 0; i < nu; ++i) {
        const Box& b = boxes[(size_t)i];
        if (!b.moving && (b.lo.x > whi.x || b.hi.x < wlo.x || b.lo.y > whi.y || b.hi.y < wlo.y || b.lo.z > whi.z || b.hi.z < wlo.z)) continue;
        const int x0 = cellOf(b.lo.x), x1 = cellOf(b.hi.x), y0 = cellOf(b.lo.y), y1 = cellOf(b.hi.y);
        const int z0 = cellOf(b.lo.z), z1 = cellOf(b.hi.z);
        if ((x1 - x0 + 1) * (y1 - y0 + 1) * (z1 - z0 + 1) > 64) { m_big.push_back(i); continue; }
        for (int x = x0; x <= x1; ++x)
            for (int y = y0; y <= y1; ++y)
                for (int z = z0; z <= z1; ++z) m_entries.push_back({ cellKey(x, y, z), i });
    }
    std::sort(m_entries.begin(), m_entries.end(), [](const Entry& a, const Entry& b) {
        return a.key < b.key || (a.key == b.key && a.box < b.box);
    });
    auto touch = [&](int ia, int ib) {
        const Box& a = boxes[(size_t)ia];
        const Box& b = boxes[(size_t)ib];
        if (!a.moving && !b.moving) return;
        if (a.lo.x > b.hi.x || a.hi.x < b.lo.x || a.lo.y > b.hi.y || a.hi.y < b.lo.y ||
            a.lo.z > b.hi.z || a.hi.z < b.lo.z) return;
        const Unit& ua = m_units[(size_t)a.unit];
        const Unit& ub = m_units[(size_t)b.unit];
        const bool soft = ua.kind == 0 || ub.kind == 0;
        if (soft && !(a.awake && b.awake)) {
            // Bounds are roomy: a car's cross its neighbour's at every parking
            // space. A sleeping lattice wakes for what is about to touch it.
            const bool hit = ua.kind == 0 && ub.kind == 0
                ? m_skins.closing(*m_soft[(size_t)ua.index], *m_soft[(size_t)ub.index], stepDt)
                : (ua.kind == 0 ? m_skins.closing(*m_soft[(size_t)ua.index], m_rigid, ub.index, stepDt)
                                : m_skins.closing(*m_soft[(size_t)ub.index], m_rigid, ua.index, stepDt));
            if (!hit) return;
        }
        // A sleeper something is about to touch wakes up now.
        for (const Box* s : { &a, &b }) {
            if (s->awake) continue;
            const Unit& un = m_units[(size_t)s->unit];
            if (un.kind == 0) m_soft[(size_t)un.index]->wake();
            else m_rigid.wakeGroup(un.index);
        }
        unite(a.unit, b.unit);
        if (soft) {
            const int lo = std::min(a.unit, b.unit), hi = std::max(a.unit, b.unit);   // soft bodies come first
            const Unit& us = m_units[(size_t)lo];
            const Unit& uo = m_units[(size_t)hi];
            m_skinPairs.push_back({ lo, hi, uo.kind == 0 ? m_skins.pairOf(m_soft[(size_t)us.index], m_soft[(size_t)uo.index])
                                                         : m_skins.pairOf(m_soft[(size_t)us.index], uo.index) });
        } else {
            m_pairA.push_back(a.unit);
            m_pairB.push_back(b.unit);
        }
        ++m_stats.pairs;
    };
    for (size_t r = 0; r < m_entries.size();) {
        size_t e = r + 1;
        while (e < m_entries.size() && m_entries[e].key == m_entries[r].key) ++e;
        for (size_t i = r; i < e; ++i)
            for (size_t j = i + 1; j < e; ++j) {
                const Box& a = boxes[(size_t)m_entries[i].box];
                const Box& b = boxes[(size_t)m_entries[j].box];
                const Vec3 lo = maxV(a.lo, b.lo);
                if (cellKey(cellOf(lo.x), cellOf(lo.y), cellOf(lo.z)) != m_entries[r].key) continue;
                touch(m_entries[i].box, m_entries[j].box);
            }
        r = e;
    }
    for (size_t k = 0; k < m_big.size(); ++k) {
        for (int j = 0; j < nu; ++j) {
            if (j == m_big[k]) continue;
            // two big ones meet once
            if (std::find(m_big.begin(), m_big.end(), j) != m_big.end() && j < m_big[k]) continue;
            touch(m_big[k], j);
        }
    }

    for (SoftBody* s : m_soft) m_skins.selfOf(*s);
    m_skins.end();
    // In the order of the bodies, whichever cell of the grid found them.
    std::sort(m_skinPairs.begin(), m_skinPairs.end(),
              [](const Skins& x, const Skins& y) { return x.a != y.a ? x.a < y.a : x.b < y.b; });
    // Groups tied by a rope or a spring can hit each other, so they
    // stay two, but they are solved together.
    auto unitOf = [&](int g) {
        return (int)(std::lower_bound(m_units.begin() + (int)m_soft.size(), m_units.end(), g,
                                      [](const Unit& u, int v) { return u.index < v; }) - m_units.begin());
    };
    for (int i = 0, ga, gb; i < m_rigid.tieCount(); ++i)
        if (m_rigid.tie(i, ga, gb)) unite(unitOf(ga), unitOf(gb));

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
    // The rigid group pairs, sorted by island the same way.
    m_pairStart.reserve((size_t)nu + 1);
    m_pairFill.reserve((size_t)nu + 1);
    m_pairStart.assign((size_t)islands + 1, 0);
    for (size_t p = 0; p < m_pairA.size(); ++p) {
        if (m_units[(size_t)m_pairA[p]].kind != 1 || m_units[(size_t)m_pairB[p]].kind != 1) continue;
        m_pairStart[(size_t)islandOf[(size_t)root[(size_t)m_pairA[p]]] + 1]++;
    }
    for (int i = 0; i < islands; ++i) m_pairStart[(size_t)i + 1] += m_pairStart[(size_t)i];
    m_pairFill.assign(m_pairStart.begin(), m_pairStart.end() - 1);
    m_islandPairs.resize((size_t)m_pairStart[(size_t)islands] * 2);
    for (size_t p = 0; p < m_pairA.size(); ++p) {
        const Unit& ua = m_units[(size_t)m_pairA[p]];
        const Unit& ub = m_units[(size_t)m_pairB[p]];
        if (ua.kind != 1 || ub.kind != 1) continue;
        const int at = m_pairFill[(size_t)islandOf[(size_t)root[(size_t)m_pairA[p]]]]++;
        m_islandPairs[(size_t)at * 2] = ua.index;
        m_islandPairs[(size_t)at * 2 + 1] = ub.index;
    }
    // ... and what soft bodies share, the same way.
    m_skinStart.reserve((size_t)nu + 1);
    m_skinFill.reserve((size_t)nu + 1);
    m_skinStart.assign((size_t)islands + 1, 0);
    for (const Skins& s : m_skinPairs) m_skinStart[(size_t)islandOf[(size_t)root[(size_t)s.a]] + 1]++;
    for (int i = 0; i < islands; ++i) m_skinStart[(size_t)i + 1] += m_skinStart[(size_t)i];
    m_skinFill.assign(m_skinStart.begin(), m_skinStart.end() - 1);
    m_islandSkins.resize(m_skinPairs.size());
    for (const Skins& s : m_skinPairs) m_islandSkins[(size_t)m_skinFill[(size_t)islandOf[(size_t)root[(size_t)s.a]]]++] = s.pair;
    for (int ii = 0; ii < islands; ++ii) {
        Island isl;
        isl.skinFirst = m_skinStart[(size_t)ii];
        isl.skinCount = m_skinStart[(size_t)ii + 1] - m_skinStart[(size_t)ii];
        bool any = false;
        isl.first = (int)m_islandUnits.size();
        isl.pairFirst = m_pairStart[(size_t)ii];
        isl.pairCount = m_pairStart[(size_t)ii + 1] - m_pairStart[(size_t)ii];
        for (int k = start[(size_t)ii]; k < start[(size_t)ii + 1]; ++k) {
            const int u = sorted[(size_t)k];
            const Unit& un = m_units[(size_t)u];
            if (un.kind == 0) {
                SoftBody& s = *m_soft[(size_t)un.index];
                any |= s.awake();
                isl.substeps = std::max(isl.substeps, s.substeps > 0 ? s.substeps : softSubsteps);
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
    for (SoftBody* s : softs) {
        if (!s->awake()) s->wake();
        s->beginStep(world, stepDt);
        SoftContacts::beginSkin(*s, world, stepDt);
        m_skins.beginSelf(*s, stepDt);
    }
    for (int g : groups) {
        if (!m_rigid.groupAwake(g)) m_rigid.wakeGroup(g);   // only the sleepers: waking resets the still clock
        m_rigid.beginGroup(g, world, stepDt);
    }

    const int* skins = isl.skinCount ? &m_islandSkins[(size_t)isl.skinFirst] : nullptr;
    for (int k = 0; k < isl.skinCount; ++k) m_skins.beginPair(skins[k], m_rigid, stepDt);

    const float h = stepDt / (float)isl.substeps;
    const int ng = (int)groups.size();
    sc.at.clear();
    sc.turned.clear();
    if (isl.skinCount)
        for (int g : groups)
            for (int bi : m_rigid.groupBodies(g)) { sc.at.push_back(m_rigid.body(bi).x); sc.turned.push_back(m_rigid.body(bi).q); }
    contacts.clear();
    const size_t kept0 = sc.kept.size();
    const int* pairs = isl.pairCount ? &m_islandPairs[(size_t)isl.pairFirst * 2] : nullptr;
    if (ng) m_rigid.findContacts(groups.data(), ng, pairs, isl.pairCount, world, stepDt, contacts);
    for (int s = 0; s < isl.substeps; ++s) {
        for (SoftBody* b : softs) b->predict(h, gravity);
        if (ng && s > 0 && m_rigid.spinsFast(groups.data(), ng, h)) {
            // Something spun up this step: find the contacts again for the
            // rest of it, warm started from the impulses so far.
            m_rigid.storeContacts(groups.data(), ng, contacts);
            m_rigid.findContacts(groups.data(), ng, pairs, isl.pairCount, world, h * (float)(isl.substeps - s), contacts);
        }
        if (ng) {
            m_rigid.integrateVelocities(groups.data(), ng, h, gravity);
            m_rigid.warmJoints(groups.data(), ng);
            m_rigid.warmStart(contacts);
            m_rigid.solveJoints(groups.data(), ng, h, true, &contacts);
            m_rigid.solveContacts(contacts, h, true);
            m_rigid.integratePositions(groups.data(), ng, h);
            m_rigid.solveJoints(groups.data(), ng, h, false);
            m_rigid.solveContacts(contacts, h, false);
        }

        for (SoftBody* b : softs) { b->solveBeams(h); m_skins.solveSelf(*b, h); }
        // Each other first, the world last: a car may be squeezed between two
        // others, but not into the ground. But what lies on the ground meets
        // the others from there, not from where its beams have just pressed
        // it: else the two take turns, and a thing under a car never lies still.
        if (isl.skinCount) for (SoftBody* b : softs) b->solveWorld(world, h);
        for (int k = 0; k < isl.skinCount; ++k) m_skins.solvePair(skins[k], m_rigid, h);
        for (SoftBody* b : softs) SoftContacts::solveSkin(*b, world, h);
        for (SoftBody* b : softs) b->solveWorld(world, h);
        for (SoftBody* b : softs) b->finishSubstep(h);
    }
    if (ng) {
        m_rigid.restitution(contacts);
        m_rigid.storeContacts(groups.data(), ng, contacts);
        if (keepContacts) {
            sc.kept.insert(sc.kept.end(), contacts.begin(), contacts.end());
            m_kept[(size_t)ii] = { JobPool::slot(), (int)kept0, (int)(sc.kept.size() - kept0) };
        }
    }
    // Asleep together or not at all: one alone would be woken by the next.
    float still = 1.0e30f;
    size_t was = 0;
    for (int g : groups) {
        // A car's weight on a wheel is a push down at the end of each sub step
        // and the ground's answer at the start of the next: between the two it
        // has speed and goes nowhere. So where it went is what counts.
        const std::vector<int>& bodies = m_rigid.groupBodies(g);
        float before = 0.0f;
        bool stays = isl.skinCount > 0;
        for (size_t k = 0; stays && k < bodies.size(); ++k) {
            const RigidBody& b = m_rigid.body(bodies[k]);
            const Quat d = b.q * conjugate(sc.turned[was + k]);
            stays = length(b.x - sc.at[was + k]) < m_rigid.sleepSpeed * stepDt &&
                    2.0f * std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z) < m_rigid.sleepSpin * stepDt;
            before = std::max(before, b.still);
        }
        was += bodies.size();
        float t = m_rigid.endGroup(g, stepDt);
        if (stays && t <= 0.0f) {
            t = before + stepDt;
            for (int bi : bodies) m_rigid.body(bi).still = t;
        }
        still = std::min(still, t);
    }
    bool all = ng == 0 || still >= m_rigid.sleepTime;
    for (SoftBody* s : softs) all &= s->endStep(stepDt) >= s->sleepTime;
    if (!all) return;
    for (SoftBody* s : softs) s->sleep();
    for (int g : groups) m_rigid.sleepGroup(g);
}

void PhysWorld::stepOnce() {
    for (PhysStepHook* h : m_hooks) h->beforeStep(stepDt);
    const auto t0 = std::chrono::steady_clock::now();
    buildIslands();
    m_stats.broadMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    m_stats.islands = (int)m_islands.size();
    m_scratch.resize((size_t)m_jobs.workers() + 1);
    for (Scratch& sc : m_scratch) {
        sc.softs.reserve(m_soft.size());
        sc.groups.reserve((size_t)m_rigid.groupCount());
        sc.contacts.reserve(4096);
        sc.at.reserve((size_t)m_rigid.bodyCount());
        sc.turned.reserve((size_t)m_rigid.bodyCount());
        sc.kept.clear();
        if (keepContacts) sc.kept.reserve(512);
    }
    if (keepContacts) { m_kept.assign(m_islands.size(), Kept()); m_contacts.reserve(1024); }
    auto job = [this](int i) { solveIsland(i); };
    m_jobs.forEach((int)m_islands.size(), job);
    m_rigid.dropLoads();
    m_rigid.settleJoints();
    m_contacts.clear();
    if (keepContacts) {
        for (const Kept& k : m_kept) {
            const auto from = m_scratch[(size_t)k.slot].kept.begin() + k.first;
            m_contacts.insert(m_contacts.end(), from, from + k.count);
        }
    }
    m_stats.awakeSoft = 0;
    for (SoftBody* s : m_soft) m_stats.awakeSoft += s->awake() ? 1 : 0;
    m_stats.awakeRigid = 0;
    for (int i = 0; i < m_rigid.bodyCount(); ++i)
        m_stats.awakeRigid += (m_rigid.body(i).alive && m_rigid.body(i).awake) ? 1 : 0;
    for (PhysStepHook* h : m_hooks) h->afterStep(stepDt);
    m_time += stepDt;
}

} // namespace pm
