// Room on the pavements, ways along them, places for a scene. See IncidentsGround.h.
#include "IncidentsGround.h"
#include "../world/Roads.h"
#include "../world/NyReliefOff.h"
#include "../world/Sidewalks.h"
#include "Shops.h"
#include <algorithm>
#include <cmath>
#include <queue>

namespace pm {
namespace {
constexpr float kReach = 1.5f, kIn = 2.0f;                // how far from WalkNet's line a pavement is felt, to the kerb and to the houses
constexpr float kPatch = 64.0f;
int patch(float v) { return (int)std::floor(v / kPatch); }
float chance(uint32_t& s) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float)(s >> 8) * (1.0f / 16777216.0f); }
}

void IncidentGround::add(const Block& b) {
    for (int x = cell(b.x0 - .5f); x <= cell(b.x1 + .5f); ++x) for (int z = cell(b.z0 - .5f); z <= cell(b.z1 + .5f); ++z) m_cells[key(x, z)].push_back(b);
}

void IncidentGround::init(const NewYork& city, const RoadNet& roads, const StandTops& tops, const NyDetail* detail, const WalkNet& walk) {
    m_city = &city; m_roads = &roads; m_tops = &tops; m_walk = &walk;
    m_cells.clear(); m_cold.clear(); m_coldAt = -1; m_edgesAt.clear(); m_blocksAt.clear(); m_trees.clear(); m_fronts.clear(); m_stairs.clear();
    std::vector<NewYork::Solid> all;
    city.solidsNear(Vec3(), 1e6f, all);
    for (const NewYork::Solid& s : all)
        if (s.center.y - s.half.y < 2.0f && s.center.y + s.half.y > .13f) add({ s.center.x - s.half.x, s.center.z - s.half.z, s.center.x + s.half.x, s.center.z + s.half.z });
    auto post = [&](const Vec3& p, float r) { if (p.y < 1.5f && p.y > -.5f) add({ p.x - r, p.z - r, p.x + r, p.z + r }); };
    m_blocks = city.allBlocks();
    for (size_t i = 0; i < m_blocks.size(); ++i) {
        const NyBlock& b = *m_blocks[i];
        for (const NyTree& t : b.trees) { post(t.pos, .35f); m_trees.push_back({ t.pos, t.height }); }
        for (const CityFixture& f : b.fixtures) post(f.base, .35f);
        for (int x = patch(b.px0); x <= patch(b.px1); ++x) for (int z = patch(b.pz0); z <= patch(b.pz1); ++z) m_blocksAt[key(x, z)].push_back((int)i);
    }
    if (detail) {
        for (const NyTree& t : detail->trees) { post(t.pos, .35f); m_trees.push_back({ t.pos, t.height }); }
        for (const NyPlace& p : detail->places)
            if (p.use == NyUse::Shop && std::fabs(p.pos.y) < 1.2f) m_fronts.push_back({ p.pos, p.id, p.name });
    }
    for (const NyRect& r : city.cuts()) m_stairs.push_back(Vec3(.5f * (r.x0 + r.x1), 0, .5f * (r.z0 + r.z1)));
    m_joins.assign((size_t)walk.nodeCount(), {});
    m_lanes.assign((size_t)walk.edgeCount(), {});
    for (int i = 0; i < walk.edgeCount(); ++i) {
        const WalkEdge& e = walk.edge(i);
        if (raisedOn(walk.node(e.a).pos, walk.node(e.b).pos)) continue;      // relief: not ready for a slope
        m_joins[(size_t)e.a].push_back(i); m_joins[(size_t)e.b].push_back(i);
        const Vec3 a = walk.node(e.a).pos, b = walk.node(e.b).pos;
        for (int x = patch(std::min(a.x, b.x) - 3); x <= patch(std::max(a.x, b.x) + 3); ++x)
            for (int z = patch(std::min(a.z, b.z) - 3); z <= patch(std::max(a.z, b.z) + 3); ++z) m_edgesAt[key(x, z)].push_back(i);
    }
    m_felt = 0;
}

bool IncidentGround::free(const Vec3& p, float r) const {
    if (NyRelief::raised(p)) return false;      // relief: not ready for a slope
    if (m_tops->noGround(p.x, p.z, 0.0f) || m_tops->noGround(p.x + r, p.z, 0.0f) || m_tops->noGround(p.x - r, p.z, 0.0f) || m_tops->noGround(p.x, p.z + r, 0.0f) || m_tops->noGround(p.x, p.z - r, 0.0f)) return false;
    const auto i = m_cells.find(key(cell(p.x), cell(p.z)));
    if (i == m_cells.end()) return true;
    for (const Block& b : i->second) if (b.x0 < p.x + r && b.x1 > p.x - r && b.z0 < p.z + r && b.z1 > p.z - r) return false;
    return true;
}
bool IncidentGround::line(const Vec3& a, const Vec3& b, float r) const {
    const int n = std::max(1, (int)std::ceil(lengthXZ(b - a) / .25f));
    for (int i = 0; i <= n; ++i) if (!free(lerp(a, b, (float)i / (float)n), r)) return false;
    return true;
}
bool IncidentGround::settle(Vec3& p, float r, float within) const {
    const bool foot = paved(p);
    for (float d = 0; d <= within; d += .3f) {
        const int n = d > 0 ? 6 + (int)(d * 4) : 1;
        for (int i = 0; i < n; ++i) {
            const float a = TWO_PI * (float)i / (float)n;
            const Vec3 q = p + Vec3(d * std::sin(a), 0, d * std::cos(a));
            if (free(q, r) && paved(q) == foot) { p = q; return true; }
        }
    }
    return false;
}
bool IncidentGround::paved(const Vec3& p) const {
    const auto i = m_blocksAt.find(key(patch(p.x), patch(p.z)));
    if (i == m_blocksAt.end()) return false;
    for (int k : i->second) { const NyBlock& b = *m_blocks[(size_t)k]; if (p.x > b.px0 && p.x < b.px1 && p.z > b.pz0 && p.z < b.pz1) return true; }
    return false;
}

// ---- the room beside the line ------------------------------------------------------------
Vec3 IncidentGround::inward(int edge) const {
    const WalkEdge& e = m_walk->edge(edge);
    const WalkNode& n = m_walk->node(e.a);
    if (n.link < 0) return Vec3(1, 0, 0);
    return m_roads->link(n.link).right * (float)n.side;
}
void IncidentGround::feel(int edge, Lane& l) const {
    const WalkEdge& e = m_walk->edge(edge);
    const Vec3 a = m_walk->node(e.a).pos, b = m_walk->node(e.b).pos, d = normalizeSafe(b - a, Vec3(0, 0, 1)), r(d.z, 0, -d.x);
    const int n = std::max(1, (int)std::ceil(e.length));
    l.known = true; l.step = e.length / (float)n; l.through = true;
    float lo = -1.1f, hi = 1.1f;
    if (e.kind == WalkKind::Pavement) { const bool right = dot(r, inward(edge)) > 0; lo = right ? -kReach : -kIn; hi = right ? kIn : kReach; }
    // At every metre the free stretches across; then the row of them that leaves most room at its narrowest.
    std::vector<std::vector<Room>> all((size_t)n + 1);
    for (int i = 0; i <= n; ++i) {
        const Vec3 p = a + d * (l.step * (float)i);
        float from = lo;
        bool open = false;
        for (float o = lo; ; o += .1f) {
            bool ok = o <= hi;
            for (float s : { -.5f, 0.0f, .5f }) ok = ok && free(p + r * o + d * (s * l.step), kBody);
            if (ok && !open) { from = o; open = true; }
            if (!ok && open) { all[(size_t)i].push_back({ from, o - .1f }); open = false; }
            if (o > hi) break;
        }
    }
    std::vector<std::vector<float>> best((size_t)n + 1);
    std::vector<std::vector<int>> came((size_t)n + 1);
    for (int i = 0; i <= n; ++i)
        for (const Room& k : all[(size_t)i]) {
            const float w = k.hi - k.lo + .3f - .1f * std::fabs(.5f * (k.hi + k.lo));
            float most = i ? -1.0f : w;
            int who = -1;
            if (i) for (size_t j = 0; j < all[(size_t)i - 1].size(); ++j) {
                const Room& q = all[(size_t)i - 1][j];
                const float both = std::min(q.hi, k.hi) - std::max(q.lo, k.lo), v = std::min({ best[(size_t)i - 1][j], w, both + .3f });
                if (both >= -.01f && v > most) { most = v; who = (int)j; }
            }
            best[(size_t)i].push_back(most); came[(size_t)i].push_back(who);
        }
    int k = -1;
    float most = 0.0f;
    for (size_t j = 0; j < best[(size_t)n].size(); ++j) if (best[(size_t)n][j] > most) { most = best[(size_t)n][j]; k = (int)j; }
    if (k < 0) { l.through = false; return; }
    l.at.resize((size_t)n + 1);
    for (int i = n; i >= 0; --i) { l.at[(size_t)i] = all[(size_t)i][(size_t)k]; k = came[(size_t)i][(size_t)k]; }
}
const IncidentGround::Lane& IncidentGround::lane(int edge) {
    Lane& l = m_lanes[(size_t)edge];
    if (!l.known) { feel(edge, l); ++m_felt; }
    return l;
}

void IncidentGround::warm(const Vec3& p) {
    const int x = patch(p.x), z = patch(p.z);
    if (key(x, z) != m_coldAt) {
        m_coldAt = key(x, z); m_cold.clear();
        for (int r = 4; r >= 0; --r) for (int i = -r; i <= r; ++i) for (int j = -r; j <= r; ++j) {
            if (std::max(std::abs(i), std::abs(j)) != r) continue;
            const auto c = m_edgesAt.find(key(x + i, z + j));
            if (c != m_edgesAt.end()) for (int e : c->second) if (!m_lanes[(size_t)e].known) m_cold.push_back(e);
        }
    }
    while (!m_cold.empty()) {
        const int e = m_cold.back();
        m_cold.pop_back();
        if (!m_lanes[(size_t)e].known) { lane(e); return; }
    }
}

// The points of an edge, inside its room, from `from` to `to` of its length.
void IncidentGround::ride(int edge, bool back, float weave, float& phase, std::vector<Vec3>& out, float from, float to) {
    const Lane& l = lane(edge);
    const WalkEdge& e = m_walk->edge(edge);
    const Vec3 a = m_walk->node(e.a).pos, d = normalizeSafe(m_walk->node(e.b).pos - a, Vec3(0, 0, 1)), r(d.z, 0, -d.x);
    const int n = (int)l.at.size() - 1;
    if (n < 1) return;
    std::vector<float> o((size_t)n + 1);
    auto fit = [&](int i, float v) { const Room& k = l.at[(size_t)i]; return clampf(v, k.lo, std::max(k.lo, k.hi)); };
    for (int i = 0; i <= n; ++i) {
        const Room& k = l.at[(size_t)i];
        const float s = phase + l.step * (float)(back ? n - i : i);
        o[(size_t)i] = fit(i, .35f * (k.lo + k.hi) + weave * 1.3f * std::sin(s * .42f));
    }
    phase += e.length * std::fabs(to - from);
    for (int pass = 0; pass < 14; ++pass)
        for (int i = 1; i < n; ++i) o[(size_t)i] = fit(i, lerpf(o[(size_t)i], .5f * (o[(size_t)i - 1] + o[(size_t)i + 1]), weave > 0 ? .3f : .9f));
    const int i0 = (int)std::ceil(from * (float)n - .01f), i1 = (int)std::floor(to * (float)n + .01f);
    if (!back) for (int i = i0; i <= i1; ++i) push(out, a + d * (l.step * (float)i) + r * o[(size_t)i]);
    else for (int i = i1; i >= i0; --i) push(out, a + d * (l.step * (float)i) + r * o[(size_t)i]);
}

int IncidentGround::nearEdge(const Vec3& p, float& t) const {
    int best = -1;
    float most = 30.0f;
    for (int dx = -1; dx <= 1; ++dx) for (int dz = -1; dz <= 1; ++dz) {
        const auto c = m_edgesAt.find(key(patch(p.x) + dx, patch(p.z) + dz));
        if (c == m_edgesAt.end()) continue;
        for (int i : c->second) {
            const WalkEdge& e = m_walk->edge(i);
            const Vec3 a = m_walk->node(e.a).pos, ab = m_walk->node(e.b).pos - a;
            const float u = saturate(((p.x - a.x) * ab.x + (p.z - a.z) * ab.z) / std::max(.01f, dot(ab, ab)));
            const float d = lengthXZ(p - (a + ab * u)) + (e.kind == WalkKind::Crossing ? 1.5f : 0.0f);
            if (d < most) { most = d; best = i; t = u; }
        }
    }
    return best;
}

// Round whatever stands between two places a few steps apart: a small map of squares.
bool IncidentGround::local(const Vec3& from, const Vec3& to, std::vector<Vec3>& out) const {
    if (line(from, to)) { push(out, from); push(out, to); return true; }
    constexpr float kCell = .35f, kRim = 5.0f;
    const Vec3 lo = minV(from, to) - Vec3(kRim, 0, kRim), hi = maxV(from, to) + Vec3(kRim, 0, kRim);
    const int w = (int)((hi.x - lo.x) / kCell) + 1, h = (int)((hi.z - lo.z) / kCell) + 1;
    if (w * h > 14000) return false;
    const bool road = !paved(from) || !paved(to);
    auto mid = [&](int c) { return Vec3(lo.x + kCell * (float)(c % w), 0, lo.z + kCell * (float)(c / w)); };
    auto at = [&](const Vec3& p) { return (int)std::lround((p.z - lo.z) / kCell) * w + (int)std::lround((p.x - lo.x) / kCell); };
    std::vector<float> cost((size_t)(w * h), 1e9f);
    std::vector<int> came((size_t)(w * h), -1);
    std::vector<int8_t> open((size_t)(w * h), -1);
    typedef std::pair<float, int> Q;
    std::priority_queue<Q, std::vector<Q>, std::greater<Q>> todo;
    const int s = at(from), g = at(to);
    auto ok = [&](int c) {
        int8_t& o = open[(size_t)c];
        if (o < 0) { const Vec3 p = mid(c); o = c == s || c == g || (free(p) && (road || paved(p))); }
        return o > 0;
    };
    cost[(size_t)s] = 0; todo.push({ 0.0f, s });
    while (!todo.empty()) {
        const int c = todo.top().second;
        todo.pop();
        if (c == g) break;
        for (int dx = -1; dx <= 1; ++dx) for (int dz = -1; dz <= 1; ++dz) {
            const int x = c % w + dx, z = c / w + dz;
            if ((!dx && !dz) || x < 0 || z < 0 || x >= w || z >= h) continue;
            const int q = z * w + x;
            if (!ok(q) || (dx && dz && (!ok(c / w * w + x) || !ok(z * w + c % w)))) continue;
            const float v = cost[(size_t)c] + (dx && dz ? 1.414f : 1.0f);
            if (v < cost[(size_t)q]) { cost[(size_t)q] = v; came[(size_t)q] = c; todo.push({ v + lengthXZ(mid(q) - mid(g)) / kCell, q }); }
        }
    }
    if (came[(size_t)g] < 0) return false;
    std::vector<Vec3> back{ to };
    for (int c = came[(size_t)g]; c >= 0 && c != s; c = came[(size_t)c]) back.push_back(mid(c));
    back.push_back(from);
    std::reverse(back.begin(), back.end());
    // Pulled straight wherever nothing is in the way.
    push(out, from);
    for (size_t i = 0; i + 1 < back.size();) {
        size_t j = std::min(back.size() - 1, i + 24);
        while (j > i + 1 && !line(back[i], back[j])) --j;
        push(out, back[j]);
        i = j;
    }
    return true;
}

bool IncidentGround::route(int from, float tf, int to, float tt, const std::vector<int>& shut, std::vector<int>& nodes) const {
    const WalkEdge &ef = m_walk->edge(from), &et = m_walk->edge(to);
    const Vec3 goal = lerp(m_walk->node(et.a).pos, m_walk->node(et.b).pos, tt);
    typedef std::pair<float, int> Q;
    std::priority_queue<Q, std::vector<Q>, std::greater<Q>> todo;
    std::unordered_map<int, std::pair<float, int>> seen;
    auto reach = [&](int n, float c, int by) {
        const auto i = seen.find(n);
        if (i != seen.end() && i->second.first <= c) return;
        seen[n] = { c, by };
        todo.push({ c + lengthXZ(m_walk->node(n).pos - goal), n });
    };
    reach(ef.a, ef.length * tf, -1); reach(ef.b, ef.length * (1 - tf), -1);
    float best = 1e9f;
    int last = -1;
    while (!todo.empty() && seen.size() < 6000) {
        const Q q = todo.top();
        todo.pop();
        if (q.first >= best) break;
        const float c = seen[q.second].first;
        for (int n : { et.a, et.b }) if (q.second == n) { const float v = c + et.length * (n == et.a ? tt : 1 - tt); if (v < best) { best = v; last = n; } }
        for (int i : m_joins[(size_t)q.second]) {
            const WalkEdge& e = m_walk->edge(i);
            if (std::find(shut.begin(), shut.end(), i) != shut.end()) continue;
            reach(e.a == q.second ? e.b : e.a, c + e.length + (e.kind == WalkKind::Crossing ? 9.0f : 0.0f), q.second);
        }
    }
    if (last < 0) return false;
    nodes.clear();
    for (int n = last; n >= 0; n = seen[n].second) nodes.push_back(n);
    std::reverse(nodes.begin(), nodes.end());
    return true;
}

bool IncidentGround::path(const Vec3& from, const Vec3& to, std::vector<Vec3>& out, float weave) {
    out.clear();
    const Vec3 a(from.x, 0, from.z), b(to.x, 0, to.z);
    const float away = lengthXZ(b - a);
    if (away < 22.0f && (paved(a) == paved(b)) && line(a, b) && paved((a + b) * .5f) == paved(a)) { push(out, a); push(out, b); return true; }
    if (away < 14.0f && local(a, b, out)) return true;
    float tf = 0, tt = 0;
    const int ef = nearEdge(a, tf), et = nearEdge(b, tt);
    if (ef < 0 || et < 0) { out.clear(); return local(a, b, out); }
    std::vector<int> shut, nodes;
    for (int go = 0; go < 9; ++go) {
        // Along one edge there is nothing to look up, if it can be walked at all.
        const bool same = ef == et && lane(ef).through;
        if (!same && !route(ef, tf, et, tt, shut, nodes)) break;
        std::vector<Vec3> way;
        float phase = 0;
        int bad = -1;
        if (same) ride(ef, tt < tf, weave, phase, way, std::min(tf, tt), std::max(tf, tt));
        else {
            const WalkEdge &e0 = m_walk->edge(ef), &e1 = m_walk->edge(et);
            if (!lane(ef).through) { if (std::min(tf, 1 - tf) * e0.length > 12.0f) break; }
            else if (nodes.front() == e0.a) ride(ef, true, weave, phase, way, 0, tf);
            else ride(ef, false, weave, phase, way, tf, 1);
            for (size_t i = 1; i < nodes.size() && bad < 0; ++i) {
                int edge = -1;
                float short_ = 1e9f;
                for (int k : m_joins[(size_t)nodes[i - 1]]) {
                    const WalkEdge& e = m_walk->edge(k);
                    if ((e.a == nodes[i] || e.b == nodes[i]) && e.length < short_ && std::find(shut.begin(), shut.end(), k) == shut.end()) { short_ = e.length; edge = k; }
                }
                if (edge < 0) break;
                if (!lane(edge).through) bad = edge;
                else ride(edge, m_walk->edge(edge).b == nodes[i - 1], weave, phase, way);
            }
            if (bad >= 0) { shut.push_back(bad); continue; }
            if (lane(et).through) { if (nodes.back() == e1.a) ride(et, false, weave, phase, way, 0, tt); else ride(et, true, weave, phase, way, tt, 1); }
        }
        // On to it and off it again; and a last look at every step, for the joints between two stretches.
        out.clear();
        if (way.empty()) way.push_back(b);
        if (!local(a, way.front(), out)) break;
        bool good = true;
        for (size_t i = 1; i < way.size() && good; ++i) {
            if (line(way[i - 1], way[i], kBody - .06f)) push(out, way[i]);
            else {
                size_t j = i;
                while (j + 1 < way.size() && !free(way[j])) ++j;
                good = local(out.back(), way[j], out);
                i = j;
            }
        }
        if (good && local(out.back(), b, out)) return true;
        break;
    }
    out.clear();
    return false;
}

bool IncidentGround::flight(const Vec3& from, const Vec3& threat, float metres, uint32_t& rng, std::vector<Vec3>& out) {
    out.clear();
    float t = 0, phase = 10.0f * chance(rng);
    int e = nearEdge(from, t);
    if (e < 0 || !lane(e).through) return false;
    const WalkEdge& first = m_walk->edge(e);
    const Vec3 a = m_walk->node(first.a).pos, b = m_walk->node(first.b).pos, off = from - threat;
    const bool toB = dot(b - a, off) > 0 ? t < .97f : t <= .03f;
    std::vector<Vec3> way;
    ride(e, !toB, .8f, phase, way, toB ? t : 0, toB ? 1 : t);
    if (way.empty()) way.push_back(toB ? b : a);
    if (!local(from, way.front(), out)) return false;
    float gone = lengthXZ(way.front() - way.back());
    int n = toB ? first.b : first.a;
    std::vector<int> been{ e };
    for (int k = 0; k < 24 && gone < metres; ++k) {
        int best = -1;
        float most = -1e9f;
        for (int i : m_joins[(size_t)n]) {
            if (std::find(been.begin(), been.end(), i) != been.end()) continue;
            const WalkEdge& q = m_walk->edge(i);
            const Vec3 d = m_walk->node(q.a == n ? q.b : q.a).pos - m_walk->node(n).pos;
            const float v = dot(normalizeSafe(d, Vec3()), normalizeSafe(m_walk->node(n).pos - threat, Vec3())) + .9f * chance(rng) - (q.kind == WalkKind::Crossing ? .55f : 0.0f);
            if (v > most && lane(i).through) { most = v; best = i; }
        }
        if (best < 0) break;
        const WalkEdge& q = m_walk->edge(best);
        ride(best, q.b == n, .8f, phase, way);
        been.push_back(best);
        gone += q.length;
        n = q.a == n ? q.b : q.a;
    }
    for (size_t i = 1; i < way.size(); ++i) {
        if (line(way[i - 1], way[i], kBody - .06f)) push(out, way[i]);
        else if (!local(out.back(), way[i], out)) break;
    }
    return out.size() > 3;
}

// ---- places -----------------------------------------------------------------------------------
bool IncidentGround::stretch(int edge, float s, IncidentSpot kind, IncidentPlace& out) {
    const Lane& l = lane(edge);
    const WalkEdge& e = m_walk->edge(edge);
    if (!l.through || e.length < 14.0f) return false;
    const int mid = (int)(s / l.step), n = (int)l.at.size();
    if (mid < 6 || mid > n - 7) return false;
    float lo = -9, hi = 9;
    for (int i = mid - 3; i <= mid + 3; ++i) { lo = std::max(lo, l.at[(size_t)i].lo); hi = std::min(hi, l.at[(size_t)i].hi); }
    if (hi - lo < 1.25f) return false;
    const Vec3 a = m_walk->node(e.a).pos, d = normalizeSafe(m_walk->node(e.b).pos - a, Vec3(0, 0, 1)), r(d.z, 0, -d.x);
    out.in = inward(edge);
    out.along = d;
    const bool right = dot(r, out.in) > 0;
    out.at = a + d * (l.step * (float)mid) + r * (.5f * (lo + hi));
    out.toWall = out.toKerb = .5f * (hi - lo);
    if (!paved(out.at) || !free(out.at)) return false;
    // The front of a house: something solid a step behind the free room, all along.
    out.walled = true;
    for (float o : { -1.4f, 0.0f, 1.4f }) { bool any = false; for (float w = .3f; w < 1.0f; w += .15f) any = any || !free(out.p(o, out.toWall + w), .05f); out.walled = out.walled && any; }
    if (kind == IncidentSpot::Wall && !out.walled) return false;
    const WalkNode& w = m_walk->node(e.a);
    if (w.link < 0) return false;
    const RoadLink& k = m_roads->link(w.link);
    const int dir = w.side > 0 ? 0 : 1;
    if (k.fast()) return false;
    if (k.lanes[dir] > 0) {
        float along = 0, side = 0;
        m_roads->project(w.link, out.at, along, side);
        out.road = m_roads->node(k.a).pos + k.dir * along + k.right * ((float)w.side * k.laneOffset(dir, k.lanes[dir] - 1));
        out.road.y = 0;
        out.roadYaw = std::atan2(k.dir.x, k.dir.z) + (dir ? PI : 0.0f);
        if (kind == IncidentSpot::Kerb) for (float o : { -2.4f, 0.0f, 2.4f }) if (!free(out.road + k.dir * o, .8f)) return false;
    } else if (kind == IncidentSpot::Kerb) return false;
    (void)right;
    float away = 60.0f;
    for (const NyBlock* q : m_blocks) { const float v = q->away(out.at); if (v < away) { away = v; out.zone = q->zone; } if (v <= 0) break; }
    out.kind = kind;
    return true;
}

bool IncidentGround::find(IncidentSpot kind, const Vec3& around, float least, float most, uint32_t& rng, IncidentPlace& out, uint32_t shops) {
    out = IncidentPlace();
    auto far_ = [&](const Vec3& p) { const float d = lengthXZ(p - around); return d >= least && d <= most; };
    // Somewhere beside a thing that is already there: the nearest stretch of pavement to it.
    auto beside = [&](const Vec3& p, float within) {
        float t = 0;
        const int e = nearEdge(p, t);
        if (e < 0 || m_walk->edge(e).kind != WalkKind::Pavement) return false;
        const float len = m_walk->edge(e).length;
        for (float o : { 0.0f, 3.0f, -3.0f, 6.0f, -6.0f }) if (stretch(e, t * len + o, kind == IncidentSpot::Shop ? IncidentSpot::Pavement : kind, out) && lengthXZ(out.at - p) < within && far_(out.at)) { out.kind = kind; return true; }
        return false;
    };
    if (kind == IncidentSpot::Shop || kind == IncidentSpot::Tree || kind == IncidentSpot::Station) {
        const size_t n = kind == IncidentSpot::Shop ? m_fronts.size() : kind == IncidentSpot::Tree ? m_trees.size() : m_stairs.size();
        if (!n) return false;
        size_t i = (size_t)(chance(rng) * (float)n);
        int tries = 0;
        for (size_t k = 0; k < n && tries < 4; ++k, i = (i + 1) % n) {
            const Vec3 p = kind == IncidentSpot::Shop ? m_fronts[i].pos : kind == IncidentSpot::Tree ? m_trees[i].pos : m_stairs[i];
            if (!far_(p) || (kind == IncidentSpot::Shop && !(shops >> m_fronts[i].kind & 1u)) || (kind == IncidentSpot::Tree && (m_trees[i].high < 5.0f || std::fabs(p.y) > .5f))) continue;
            ++tries;
            if (!beside(p, kind == IncidentSpot::Shop ? 16.0f : kind == IncidentSpot::Tree ? 4.5f : 7.0f)) continue;
            out.post = p;
            if (kind == IncidentSpot::Shop) { out.shop = m_fronts[i].kind; out.name = m_fronts[i].name; }
            if (kind == IncidentSpot::Tree) out.high = m_trees[i].high;
            return true;
        }
        return false;
    }
    const int R = (int)(most / kPatch) + 1;
    for (int go = 0; go < 6; ++go) {
        const int cx = patch(around.x) + (int)std::lround((chance(rng) * 2 - 1) * (float)R), cz = patch(around.z) + (int)std::lround((chance(rng) * 2 - 1) * (float)R);
        const auto c = m_edgesAt.find(key(cx, cz));
        if (c == m_edgesAt.end()) continue;
        const int e = c->second[std::min((size_t)(chance(rng) * (float)c->second.size()), c->second.size() - 1)];
        const WalkEdge& w = m_walk->edge(e);
        if (kind == IncidentSpot::Corner || kind == IncidentSpot::Broad) {
            if (w.kind != WalkKind::Crossing || w.crossing < 0) continue;
            const Crossing& x = m_walk->crossing(w.crossing);
            if (!x.signalled || !lane(e).through || (kind == IncidentSpot::Broad ? x.halfRoad < 6.5f : x.halfRoad > 7.5f)) continue;
            const bool flip = chance(rng) < .5f;
            const Vec3 a = m_walk->node(flip ? w.b : w.a).pos, b = m_walk->node(flip ? w.a : w.b).pos;
            if (!far_(a) || !free(a) || !free(b)) continue;
            out.kind = kind; out.at = a; out.over = b; out.in = normalizeSafe(a - b, Vec3(1, 0, 0)); out.along = Vec3(out.in.z, 0, -out.in.x);
            // Kept a step back from the kerb, where there is a pavement.
            out.toWall = out.toKerb = .8f; out.crossing = w.crossing;
            if (!paved(a) || !paved(b)) continue;
            for (const NyBlock* q : m_blocks) if (q->away(a) < 6.0f) out.zone = q->zone;
            out.road = x.mid; out.roadYaw = std::atan2(out.along.x, out.along.z);
            return true;
        }
        if (w.kind != WalkKind::Pavement) continue;
        const float s = chance(rng) * w.length;
        const Vec3 p = lerp(m_walk->node(w.a).pos, m_walk->node(w.b).pos, s / std::max(w.length, .1f));
        if (far_(p) && stretch(e, s, kind, out) && far_(out.at)) return true;
    }
    return false;
}

NyZone IncidentGround::zone(const Vec3& p) const {
    NyZone z = NyZone::Tenement;
    float best = 1e9f;
    for (const NyBlock* b : m_blocks) { const float d = b->away(p); if (d < best) { best = d; z = b->zone; } if (d <= 0) break; }
    return z;
}

std::string IncidentGround::where(const Vec3& p) const {
    const int l = m_roads->nearestLink(Vec3(p.x, 0, p.z), 22.0f);
    if (l < 0) return NewYork::placeName(p);
    const RoadLink& k = m_roads->link(l);
    const std::string own = m_roads->streetName(l);
    const RoadNode& n = m_roads->node(lengthXZ(m_roads->node(k.a).pos - p) < lengthXZ(m_roads->node(k.b).pos - p) ? k.a : k.b);
    for (int i = 0; i < n.legs; ++i) {
        const std::string other = m_roads->streetName(n.leg[i]);
        if (!other.empty() && other != own && !m_roads->link(n.leg[i]).fast()) return own + ", by " + other;
    }
    return own.empty() ? NewYork::placeName(p) : own;
}

bool IncidentGround::safeToCross(int crossing) const {
    if (crossing < 0 || crossing >= m_walk->crossingCount()) return true;
    const Crossing& x = m_walk->crossing(crossing);
    return !x.signalled || (m_roads->light(x.node, x.link) == Light::Red && m_roads->lightRemaining(x.node, x.link) > 2.0f);
}

} // namespace pm
