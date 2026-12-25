#include "FlowRoute.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {
float opinion(uint32_t seed, int way) {
    uint32_t a = seed * 2654435761u ^ (uint32_t)way * 3266489917u;
    a ^= a >> 15; a *= 2246822519u; a ^= a >> 13;
    return (float)(a >> 8) / 16777216.0f;
}
}

void FlowRoads::init(const RoadNet& net) {
    m_first.assign((size_t)net.linkCount() * 2 + 1, 0);
    m_turns.clear();
    m_bans = 0;
    for (int w = 0; w < net.linkCount() * 2; ++w) {
        m_first[(size_t)w] = (int)m_turns.size();
        const LaneRef in = lane(w);
        const int lanes = net.lanesOn(in.link, in.dir);
        if (lanes <= 0) continue;
        const int n = net.nodeAhead(in);
        const RoadNode& N = net.node(n);
        if (N.freeFlow) {
            // Every lane has one way on; which of them a driver wants is a lane to be in.
            for (int i = 0; i < lanes; ++i) {
                uint32_t any = 1;
                const LaneRef out = net.chooseExit({ in.link, in.dir, i }, any);
                if (!out.valid()) continue;
                bool have = false;
                for (size_t k = (size_t)m_first[(size_t)w]; k < m_turns.size(); ++k) have = have || m_turns[k].to == way(out);
                if (have) continue;
                const bool off = net.link(out.link).cls == RoadClass::Ramp && net.link(in.link).cls == RoadClass::Highway && net.lanesOn(out.link, out.dir) < lanes;
                m_turns.push_back({ way(out), (int8_t)(off ? 1 : 0), false });
            }
            continue;
        }
        const Vec3 f = net.laneDirAt(in, net.laneLength(in));
        const size_t first = m_turns.size();
        for (int i = 0; i < N.legs; ++i) {
            const int li = N.leg[i], od = net.link(li).a == n ? 0 : 1;
            if (li == in.link || net.lanesOn(li, od) <= 0) continue;
            const LaneRef out{ li, od, 0 };
            if (dot(f, net.laneDirAt(out, 0.0f)) < -0.7f) continue;
            m_turns.push_back({ way(out), (int8_t)net.turnSign(in, out), false });
        }
        // Off an avenue nobody may turn left into a side street but at every third one, or the
        // whole lane would stand behind him. Never where that would leave no other way.
        const bool avenue = net.link(in.link).cls == RoadClass::Avenue && lanes >= 2;
        const int block = (int)std::lround((N.pos.z + 4000.0f) / 80.0f);
        if (avenue && N.signalled && N.legs >= 4 && m_turns.size() - first >= 3)
            for (size_t k = first; k < m_turns.size(); ++k)
                if (m_turns[k].turn < 0 && net.lanesOn(m_turns[k].to / 2, m_turns[k].to & 1) < 2 && block % 3 != 0) { m_turns[k].banned = true; ++m_bans; }
        // The end of a road: round, and back.
        if (m_turns.size() == first && net.lanesOn(in.link, 1 - in.dir) > 0) m_turns.push_back({ in.link * 2 + 1 - in.dir, -1, false });
    }
    m_first.back() = (int)m_turns.size();
}

void FlowRoute::init(const RoadNet& net, const FlowRoads& roads) {
    m_net = &net; m_roads = &roads;
    const size_t n = (size_t)roads.ways();
    m_usual.assign(n, 1e6f); m_pace.assign(n, 13.0f); m_end.assign(n, Vec3());
    for (size_t w = 0; w < n; ++w) {
        const LaneRef l = FlowRoads::lane((int)w);
        if (net.lanesOn(l.link, l.dir) <= 0) continue;
        const RoadLink& L = net.link(l.link);
        const RoadNode& N = net.node(net.nodeAhead(l));
        m_pace[w] = L.speed;
        m_end[w] = N.pos;
        // The light at the end: an avenue has the longer green, a side street waits longer.
        const float light = !N.signalled ? (N.freeFlow || N.legs < 3 ? 0.0f : 3.5f) : L.lanes[l.dir] >= 2 ? 9.0f : 17.0f;
        m_usual[w] = L.length / (0.8f * L.speed) + light;
    }
    m_now = m_usual; m_until.assign(n, 0.0); m_clock = 0.0;
    m_g.assign(n, 0.0f); m_from.assign(n, -1); m_seen.assign(n, 0); m_shut.assign(n, 0);
    m_mark = 0;
}

void FlowRoute::took(int way, float seconds) {
    float& w = m_now[(size_t)way];
    w = lerpf(w, clampf(seconds, 0.5f * m_usual[(size_t)way], 12.0f * m_usual[(size_t)way]), 0.25f);
}

void FlowRoute::stands(int way, float seconds) {
    float& w = m_now[(size_t)way];
    if (seconds > w) w = lerpf(w, std::min(seconds, 12.0f * m_usual[(size_t)way]), 0.2f);
}

void FlowRoute::step(float dt) {
    m_clock += dt;
    // A few of them each frame: news of a street nobody has driven along is worth less every minute.
    const int n = (int)m_now.size(), each = std::max(1, n / 64);
    const float back = 1.0f - std::exp(-dt * 64.0f / 150.0f);
    for (int k = 0; k < each && n > 0; ++k) {
        m_cool = (m_cool + 1) % n;
        m_now[(size_t)m_cool] = lerpf(m_now[(size_t)m_cool], m_usual[(size_t)m_cool], back);
    }
}

float FlowRoute::price(int way, const FlowTaste& t) const {
    // One red more than usual is luck, not a jam: only what goes beyond that is worth going round.
    const float usual = m_usual[(size_t)way], known = usual + t.knows * std::max(m_now[(size_t)way] - 1.6f * usual - 10.0f, 0.0f);
    return known * (0.96f + 0.08f * opinion(t.seed, way)) * (m_net->lanesOn(way / 2, way & 1) < 2 ? 1.2f : 1.0f) * (m_net->link(way / 2).fast() ? t.fast : 1.0f) + (m_clock < m_until[(size_t)way] ? 400.0f : 0.0f);
}

float FlowRoute::price(const FlowTurn& t, int from, const FlowTaste& taste) const {
    if (t.banned) return 600.0f;
    if (m_net->node(m_net->nodeAhead(FlowRoads::lane(from))).freeFlow) return 0.5f;
    return t.turn == 0 ? 0.0f : taste.turn + (t.turn < 0 ? taste.left : 0.0f) + (t.to / 2 == from / 2 ? 60.0f : 0.0f);
}

float FlowRoute::cost(const std::vector<int>& ways, size_t from, const FlowTaste& taste) const {
    float sum = 0.0f;
    for (size_t i = from; i + 1 < ways.size(); ++i) {
        sum += price(ways[i], taste);
        const FlowTurn* t = m_roads->find(ways[i], ways[i + 1]);
        if (!t || m_net->shut(ways[i + 1] / 2)) return 1e6f;
        sum += price(*t, ways[i], taste);
    }
    return sum;
}

bool FlowRoute::find(int from, int to, const FlowTaste& taste, std::vector<int>& out, float* seconds) {
    out.clear();
    if (from < 0 || to < 0 || from >= (int)m_g.size() || to >= (int)m_g.size()) return false;
    ++searches;
    if (++m_mark == 0) { std::fill(m_seen.begin(), m_seen.end(), 0); std::fill(m_shut.begin(), m_shut.end(), 0); m_mark = 1; }
    const Vec3 goal = m_net->lanePoint(FlowRoads::lane(to), 0.0f);
    // No car crosses town faster than this, lights and all; a little over it trades the very
    // best way for one found in a quarter of the time.
    const auto rest = [&](int w) { return lengthXZ(goal - m_end[(size_t)w]) / 15.0f; };
    const auto later = [](const Open& a, const Open& b) { return a.f > b.f; };
    m_open.clear();
    m_g[(size_t)from] = 0.0f; m_from[(size_t)from] = -1; m_seen[(size_t)from] = m_mark;
    m_open.push_back({ rest(from), from });
    bool first = true;
    while (!m_open.empty()) {
        std::pop_heap(m_open.begin(), m_open.end(), later);
        const int w = m_open.back().way;
        m_open.pop_back();
        if (m_shut[(size_t)w] == m_mark) continue;
        m_shut[(size_t)w] = m_mark;
        ++looked;
        // His own street again, the other end of it: once round the block.
        if (w == to && (!first || from != to)) {
            for (int k = w; k >= 0; k = m_from[(size_t)k]) { out.push_back(k); if (out.size() > 4000) return false; }
            std::reverse(out.begin(), out.end());
            if (seconds) *seconds = m_g[(size_t)w];
            return true;
        }
        first = false;
        const float g = m_g[(size_t)w] + price(w, taste);
        for (const FlowTurn* t = m_roads->begin(w); t != m_roads->end(w); ++t) {
            if (m_net->shut(t->to / 2) && t->to != to) continue;
            if (m_shut[(size_t)t->to] == m_mark) continue;
            const float h = g + price(*t, w, taste);
            if (m_seen[(size_t)t->to] == m_mark && h >= m_g[(size_t)t->to]) continue;
            m_seen[(size_t)t->to] = m_mark; m_g[(size_t)t->to] = h; m_from[(size_t)t->to] = w;
            m_open.push_back({ h + rest(t->to), t->to });
            std::push_heap(m_open.begin(), m_open.end(), later);
        }
    }
    return false;
}

} // namespace pm
