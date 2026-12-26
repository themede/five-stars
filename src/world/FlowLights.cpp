#include "FlowLights.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {
constexpr int kBins = 60;                // moments of a cycle the waves are worked out in

double wrap(double x, double c) { x = std::fmod(x, c); return x < 0 ? x + c : x; }

// How much each direction carries, by the part of the day: into the middle of town in the
// morning, out of it in the evening. 1 is an ordinary street at noon.
float tide(const Vec3& from, const Vec3& to, int plan) {
    if (plan == 0 || plan == 2) return 1.0f;
    const float x = 0.0f, z = -120.0f;   // midtown
    const float in = lengthXZ(from - Vec3(x, 0, z)) - lengthXZ(to - Vec3(x, 0, z)), l = std::max(lengthXZ(to - from), 1.0f);
    return 1.0f + (plan == 1 ? 0.8f : -0.8f) * clampf(in / l, -1.0f, 1.0f);
}
}

void FlowLights::init(const RoadNet& net) {
    m_net = &net;
    m_clock = 0;
    m_nodes.assign((size_t)net.nodeCount(), Node());
    m_axis.resize((size_t)net.linkCount());
    for (int i = 0; i < net.linkCount(); ++i) m_axis[(size_t)i] = (uint8_t)net.axisOf(i);
    for (int i = 0; i < net.nodeCount(); ++i) {
        const RoadNode& N = net.node(i);
        Node& n = m_nodes[(size_t)i];
        n.lit = N.signalled;
        if (!n.lit) continue;
        float carries[2] = { 0, 0 }, wide[2] = { 0, 0 };
        for (int k = 0; k < N.legs; ++k) {
            const RoadLink& L = net.link(N.leg[k]);
            const int a = m_axis[(size_t)N.leg[k]], in = L.b == i ? 0 : 1;
            carries[a] = std::max(carries[a], (float)L.lanes[in] * L.speed);
            if (!L.fast()) wide[a] = std::max(wide[a], 2.0f * L.halfWidth());
            if (L.lanes[in] <= 0) continue;
            for (int j = 0; j < N.legs; ++j) {
                const RoadLink& O = net.link(N.leg[j]);
                const int out = O.a == i ? 0 : 1;
                if (j != k && O.lanes[out] > 0 && net.turnSign({ N.leg[k], in, 0 }, { N.leg[j], out, 0 }) < 0) n.left[a] = true;
            }
        }
        n.first = carries[1] >= carries[0] ? 1 : 0;
        for (int a = 0; a < 2; ++a) {
            n.share[a] = std::max(carries[a], 4.0f);
            // While this road has green, people walk over the other one, pavement to pavement, and not
            // all of them set off at once. The reds in between are theirs too.
            n.need[a] = wide[1 - a] > 0 ? std::max((wide[1 - a] + 3.4f) / cfg.walk + 4.5f - cfg.yellow - 2.0f * cfg.allRed, cfg.leastGreen) : cfg.leastGreen;
        }
    }
    for (int p = 0; p < 4; ++p) weave(p);
    // Every junction is somewhere in its cycle already, and in step.
    for (Node& n : m_nodes) {
        if (!n.lit) continue;
        const float c = cycle();
        const double begin = (double)n.offset[m_plan] - c;
        decide(n, begin, c, n.now);
        decide(n, n.now.end, c, n.next);
        n.was[0] = n.was[1] = begin;
    }
    step(0.0f);
}

void FlowLights::setHour(float h) {
    m_plan = h < 6.0f || h >= 22.5f ? 0 : h < 10.0f ? 1 : h < 15.5f ? 2 : h < 20.0f ? 3 : 2;
}

// The greens a junction has when nothing in particular is going on, from the start of its cycle.
void FlowLights::nominal(const Node& n, float c, float g0[2], float g1[2]) const {
    const int f = n.first, o = 1 - f;
    const float all = c - 2.0f * (cfg.yellow + cfg.allRed);
    const float want = all * n.share[f] / (n.share[f] + n.share[o]);
    const float gf = clampf(want, std::min(n.need[f], all - cfg.leastGreen), std::max(all - n.need[o], cfg.leastGreen));
    g0[f] = 0.0f; g1[f] = gf;
    g0[o] = gf + cfg.yellow + cfg.allRed; g1[o] = g0[o] + all - gf;
}

// The waves. Cars that leave a green in a bunch are at the next light so many seconds later, a
// little spread out; those who meet red wait. Turn one junction's clock at a time to where the
// waiting on all its roads is least, until nothing gets better.
void FlowLights::weave(int plan) {
    const float c = cfg.cycle[plan], bin = c / (float)kBins;
    struct Way { int to; float cost[kBins]; };               // cost[d]: with the far clock d bins behind the near one
    std::vector<std::vector<Way>> out(m_nodes.size()), in(m_nodes.size());
    for (int i = 0; i < m_net->linkCount(); ++i) {
        const RoadLink& L = m_net->link(i);
        for (int dir = 0; dir < 2; ++dir) {
            const int a = dir ? L.b : L.a, b = dir ? L.a : L.b;
            if (L.lanes[dir] <= 0 || !m_nodes[(size_t)a].lit || !m_nodes[(size_t)b].lit || L.fast()) continue;
            const int ax = m_axis[(size_t)i];
            float u0[2], u1[2], v0[2], v1[2];
            nominal(m_nodes[(size_t)a], c, u0, u1);
            nominal(m_nodes[(size_t)b], c, v0, v1);
            const float weight = (float)L.lanes[dir] * L.speed * tide(m_net->node(a).pos, m_net->node(b).pos, plan) * (L.cls == RoadClass::Avenue ? 1.6f : 1.0f);
            const float travel = L.length / (0.82f * L.speed);
            // Who arrives when: the bunch from the green, and a few who turned in from the side.
            float come[kBins] = {};
            for (int k = 0; k < kBins; ++k) {
                const float t = ((float)k + 0.5f) * bin;
                const float w = t >= u0[ax] && t < u1[ax] ? 1.0f : t >= u0[1 - ax] && t < u1[1 - ax] ? 0.22f : 0.0f;
                if (w <= 0.0f) continue;
                for (int s = -2; s <= 3; ++s) {
                    static const float spread[6] = { .08f, .20f, .30f, .22f, .13f, .07f };
                    const int at = (int)std::floor((t + travel * (1.0f + 0.05f * (float)s)) / bin);
                    come[at % kBins] += w * spread[s + 2];
                }
            }
            Way w{ b, {} };
            for (int d = 0; d < kBins; ++d) {
                float sum = 0.0f;
                for (int k = 0; k < kBins; ++k) {
                    const float t = (float)wrap(((double)(k - d) + 0.5) * bin, c);
                    if (t >= v0[ax] && t < v1[ax]) continue;
                    const float wait = (float)wrap(v0[ax] - t, c);
                    sum += come[k] * (wait + 4.0f);          // and the stop itself, which costs more than the seconds
                }
                w.cost[d] = sum * weight;
            }
            out[(size_t)a].push_back(w);
            Way back = w; back.to = a;
            in[(size_t)b].push_back(back);
        }
    }
    std::vector<int> at(m_nodes.size(), 0);
    // Begin with a wave up every avenue: good already, and the search only has to mend it.
    for (size_t i = 0; i < m_nodes.size(); ++i) {
        const Vec3& p = m_net->node((int)i).pos;
        const int up = ((int)std::floor(p.x / 180.0f) & 1) ? 1 : -1;
        at[i] = (int)wrap((double)up * p.z / 11.0 / bin, kBins);
    }
    for (int pass = 0; pass < 16; ++pass) {
        bool better = false;
        for (size_t i = 0; i < m_nodes.size(); ++i) {
            if (!m_nodes[i].lit || (out[i].empty() && in[i].empty())) continue;
            float best = 1e18f, here = 0.0f; int to = at[i];
            for (int o = 0; o < kBins; ++o) {
                float sum = 0.0f;
                for (const Way& w : out[i]) sum += w.cost[(at[(size_t)w.to] - o + 2 * kBins) % kBins];
                for (const Way& w : in[i]) sum += w.cost[(o - at[(size_t)w.to] + 2 * kBins) % kBins];
                if (o == at[i]) here = sum;
                if (sum < best) { best = sum; to = o; }
            }
            if (best < 0.999f * here) { at[i] = to; better = true; }
        }
        if (!better) break;
    }
    for (size_t i = 0; i < m_nodes.size(); ++i) m_nodes[i].offset[plan] = (float)at[i] * bin;
}

float FlowLights::carried(int way) const {
    const RoadLink& L = m_net->link(way / 2);
    const int a = (way & 1) ? L.b : L.a, b = (way & 1) ? L.a : L.b, ax = m_axis[(size_t)(way / 2)];
    if (!m_nodes[(size_t)a].lit || !m_nodes[(size_t)b].lit) return 1.0f;
    const float c = cycle();
    float u0[2], u1[2], v0[2], v1[2];
    nominal(m_nodes[(size_t)a], c, u0, u1);
    nominal(m_nodes[(size_t)b], c, v0, v1);
    int met = 0; constexpr int n = 40;
    for (int k = 0; k < n; ++k) {
        const float t = u0[ax] + (u1[ax] - u0[ax]) * ((float)k + 0.5f) / n + m_nodes[(size_t)a].offset[m_plan] + L.length / (0.82f * L.speed) - m_nodes[(size_t)b].offset[m_plan];
        const float u = (float)wrap(t, c);
        met += u >= v0[ax] && u < v1[ax];
    }
    return (float)met / n;
}

void FlowLights::sense(int node, int axis, float queue, float lefts, bool people) {
    Node& n = m_nodes[(size_t)node];
    n.queue[axis] = std::max(n.queue[axis], queue);
    n.lefts[axis] = std::max(n.lefts[axis], lefts);
    n.people[axis] = n.people[axis] || people;
}

// One cycle from `from` on, about `target` seconds long.
void FlowLights::decide(Node& n, double from, float target, Turn& t) const {
    const int f = n.first, o = 1 - f;
    const bool hand = n.pattern == (uint8_t)FlowPattern::Hand;
    float bend[2], start[2];
    for (int a = 0; a < 2; ++a) {
        bend[a] = n.left[a] && n.lefts[a] >= 0.9f ? clampf(cfg.arrow + 1.6f * (n.lefts[a] - 1.0f), cfg.arrow, cfg.arrowMost) : 0.0f;
        // People over the other road start with this one.
        start[a] = n.people[1 - a] && !hand ? cfg.start : 0.0f;
    }
    if (hand) target = clampf(26.0f + 1.6f * (n.queue[0] + n.queue[1]), 28.0f, 64.0f);
    const float alone = n.alone && !hand && (n.people[0] || n.people[1]) ? cfg.alone : 0.0f;
    float fixed = 2.0f * (cfg.yellow + cfg.allRed) + start[0] + start[1] + alone;
    for (int a = 0; a < 2; ++a) if (bend[a] > 0.0f) fixed += bend[a];
    // By nature, and by who has been standing. Nobody gets so little that people cannot get over beside him.
    const float all = std::max(target - fixed, 2.0f * cfg.leastGreen);
    float w[2];
    // The longest lane says how many seconds a road needs to empty; what it is by nature, how many come meanwhile.
    for (int a = 0; a < 2; ++a) w[a] = hand ? 1.0f + n.queue[a] : 1.5f + 4.0f * n.share[a] / (n.share[0] + n.share[1]) + std::min(n.queue[a], 12.0f);
    const float needF = std::min(std::max(n.need[f] - start[f], cfg.leastGreen), 0.6f * all), needO = std::min(std::max(n.need[o] - start[o], cfg.leastGreen), 0.6f * all);
    float gf = all * w[f] / (w[f] + w[o]);
    if (needF + needO <= all) gf = clampf(gf, needF, all - needO); else gf = all * needF / (needF + needO);
    const float g[2] = { f == 0 ? gf : all - gf, f == 1 ? gf : all - gf };
    double at = from;
    for (int k = 0; k < 2; ++k) {
        const int a = k == 0 ? f : o;
        at += start[a];
        t.go[a] = at; at += g[a];
        t.warn[a] = at; at += cfg.yellow;
        t.stop[a] = at;
        // The arrow goes on through the main light's yellow and for its own time, less its own yellow.
        t.bend[a] = bend[a] > 0.0f ? at + std::max(bend[a] - cfg.yellow, 1.0f) : t.warn[a];
        t.over[a] = bend[a] > 0.0f ? t.bend[a] + cfg.yellow : t.stop[a];
        at = t.over[a] + cfg.allRed;
    }
    t.end = at + alone;
    for (int a = 0; a < 2; ++a) { n.queue[a] *= 0.35f; n.lefts[a] = 0.0f; n.people[a] = false; }
}

void FlowLights::setPattern(int node, FlowPattern p) {
    if (node >= 0 && node < (int)m_nodes.size()) m_nodes[(size_t)node].pattern = (uint8_t)p;
}

void FlowLights::step(float dt) {
    m_clock += dt;
    const float c = cycle();
    for (Node& n : m_nodes) {
        if (!n.lit) continue;
        while (m_clock >= n.now.end) {
            for (int a = 0; a < 2; ++a) n.was[a] = n.now.stop[a];
            n.now = n.next;
            // In step with the others: where should the one after next begin, and how far off is that?
            float target = c;
            if (n.pattern == (uint8_t)FlowPattern::Wave) {
                double off = wrap(n.now.end - (double)n.offset[m_plan], c);        // late by that much
                if (off > 0.5 * c) off -= c;
                target = c - clampf((float)off, -cfg.shift, cfg.shift);
            }
            decide(n, n.now.end, target, n.next);
        }
    }
}

Light FlowLights::light(int node, int link, int turn) const {
    const Node& n = m_nodes[(size_t)node];
    if (!n.lit) return Light::Green;
    const int a = m_axis[(size_t)link];
    const Turn& t = n.now;
    if (n.pattern == (uint8_t)FlowPattern::Dark) return Light::Red;
    if (m_clock < t.go[a]) return Light::Red;
    if (turn < 0 && t.over[a] > t.stop[a]) return m_clock < t.bend[a] ? Light::Green : m_clock < t.over[a] ? Light::Yellow : Light::Red;
    return m_clock < t.warn[a] ? Light::Green : m_clock < t.stop[a] ? Light::Yellow : Light::Red;
}

float FlowLights::left(int node, int link, int turn) const {
    const Node& n = m_nodes[(size_t)node];
    if (!n.lit) return 1e9f;
    const int a = m_axis[(size_t)link], b = 1 - a;
    const Turn& t = n.now;
    const Light l = light(node, link, turn);
    const bool arrow = turn < 0 && t.over[a] > t.stop[a];
    if (l == Light::Green) return (float)((arrow ? t.bend[a] : t.warn[a]) - m_clock);
    if (l == Light::Yellow) return (float)((arrow ? t.over[a] : t.stop[a]) - m_clock);
    // Its own arrow still brings cars out of that road, and the other road's sends them into it.
    if (m_clock >= t.stop[a] && m_clock < t.over[a]) return 0.0f;
    const auto until = [&](const Turn& q) {
        double e = q.go[a];
        if (q.over[b] > q.stop[b] && q.over[b] > m_clock && q.stop[b] < e) e = std::max(q.warn[b], m_clock);
        return e;
    };
    double e;
    if (m_clock < t.go[a]) e = until(t);
    else {
        e = until(n.next);
        if (t.over[b] > t.stop[b] && t.over[b] > m_clock && t.go[b] > t.go[a]) e = std::min(e, std::max(t.warn[b], m_clock));
    }
    return (float)std::max(e - m_clock, 0.0);
}

float FlowLights::redFor(int node, int link) const {
    const Node& n = m_nodes[(size_t)node];
    const int a = m_axis[(size_t)link];
    if (!n.lit || light(node, link, 0) != Light::Red) return 0.0f;
    return (float)(m_clock - (m_clock >= n.now.stop[a] ? n.now.stop[a] : n.was[a]));
}

bool FlowLights::arrow(int node, int link) const {
    return light(node, link, -1) == Light::Green && light(node, link, 0) != Light::Green;
}

bool FlowLights::peopleOnly(int node) const {
    const Node& n = m_nodes[(size_t)node];
    return n.lit && n.alone && m_clock > std::max(n.now.over[0], n.now.over[1]) + cfg.allRed;
}

int FlowLights::axisUp(int node) const {
    const Node& n = m_nodes[(size_t)node];
    if (!n.lit) return -1;
    for (int a = 0; a < 2; ++a) if (m_clock >= n.now.go[a] && m_clock < n.now.stop[a]) return a;
    return -1;
}

} // namespace pm
