#include "NyUnderWays.h"
#include "NyUnder.h"
#include "NySubwayKit.h"
#include <algorithm>
#include <cmath>

namespace pm {
using namespace nysub;

float UnderLink::length() const { return pm::length(foot - top); }

int UnderWays::root(int s) { return s == 6 ? 2 : stationAt(s).host >= 0 ? stationAt(s).host : s; }
std::vector<int> UnderWays::joined(int r) {
    std::vector<int> v;
    for (int i = 0; i < stationCount(); ++i) if (root(i) == r) v.push_back(i);
    return v;
}

int UnderWays::cellOn(const Floor& f, float x, float z) const {
    const int i = (int)std::floor((x - f.x0) / kCell), k = (int)std::floor((z - f.z0) / kCell);
    return i < 0 || k < 0 || i >= f.nx || k >= f.nz ? -1 : f.first + k * f.nx + i;
}

void UnderWays::lay(const NyRect& r, float y, const std::vector<const NewYork::Solid*>& near_) {
    Floor f;
    f.y = y; f.x0 = r.x0; f.z0 = r.z0;
    f.nx = std::max(1, (int)std::ceil((r.x1 - r.x0) / kCell)); f.nz = std::max(1, (int)std::ceil((r.z1 - r.z0) / kCell));
    f.first = (int)m_open.size();
    const size_t n = (size_t)f.nx * (size_t)f.nz;
    std::vector<uint8_t> ground(n, 0), blocked(n, 0);
    auto each = [&](float x0, float z0, float x1, float z1, auto&& what) {   // cells whose middle is inside
        const int i0 = std::max(0, (int)std::ceil((x0 - f.x0) / kCell - 0.5f)), i1 = std::min(f.nx - 1, (int)std::floor((x1 - f.x0) / kCell - 0.5f));
        const int k0 = std::max(0, (int)std::ceil((z0 - f.z0) / kCell - 0.5f)), k1 = std::min(f.nz - 1, (int)std::floor((z1 - f.z0) / kCell - 0.5f));
        for (int k = k0; k <= k1; ++k) for (int i = i0; i <= i1; ++i) what((size_t)k * (size_t)f.nx + (size_t)i);
    };
    constexpr float kBody = 0.22f;
    for (const NewYork::Solid* q : near_) {
        const Vec3 a = q->center - q->half, b = q->center + q->half;
        if (std::fabs(b.y - y) < 0.08f) each(a.x - 0.01f, a.z - 0.01f, b.x + 0.01f, b.z + 0.01f, [&](size_t c) { ground[c] = 1; });
        else if (b.y > y + 0.25f && a.y < y + 1.6f) each(a.x - kBody, a.z - kBody, b.x + kBody, b.z + kBody, [&](size_t c) { blocked[c] = 1; });
    }
    m_open.resize(m_open.size() + n, 0);
    auto good = [&](int i, int k) { return i >= 0 && k >= 0 && i < f.nx && k < f.nz && ground[(size_t)(k * f.nx + i)] && !blocked[(size_t)(k * f.nx + i)]; };
    for (int k = 0; k < f.nz; ++k) for (int i = 0; i < f.nx; ++i) {
        if (!good(i, k)) continue;
        int bad = 0;
        for (int d = -1; d <= 1; ++d) for (int e = -1; e <= 1; ++e) bad += !good(i + d, k + e);
        // A foot from the edge of a platform is not a place to walk; beside a bench is.
        bool brink = false;
        for (int d = -1; d <= 1; ++d) for (int e = -1; e <= 1; ++e) {
            const int x = i + d, z = k + e;
            if (x >= 0 && z >= 0 && x < f.nx && z < f.nz) { const size_t c = (size_t)(z * f.nx + x); brink = brink || (!ground[c] && !blocked[c]); }
        }
        m_open[(size_t)(f.first + k * f.nx + i)] = brink ? 3 : bad ? 2 : 1;
    }
    m_floors.push_back(f);
}

int UnderWays::cellAt(const Vec3& p, float reach) const {
    int best = -1;
    float d = sq(reach) + 1e-3f;
    for (const Floor& f : m_floors) {
        if (std::fabs(p.y - f.y) > 0.9f) continue;
        const int here = cellOn(f, p.x, p.z);
        if (here >= 0 && m_open[(size_t)here]) return here;
        const int r = (int)std::ceil(reach / kCell), ci = (int)std::floor((p.x - f.x0) / kCell), ck = (int)std::floor((p.z - f.z0) / kCell);
        for (int k = std::max(0, ck - r); k <= std::min(f.nz - 1, ck + r); ++k) for (int i = std::max(0, ci - r); i <= std::min(f.nx - 1, ci + r); ++i) {
            const int c = f.first + k * f.nx + i;
            if (!m_open[(size_t)c]) continue;
            const float q = sq(f.x0 + ((float)i + 0.5f) * kCell - p.x) + sq(f.z0 + ((float)k + 0.5f) * kCell - p.z);
            if (q < d) { d = q; best = c; }
        }
    }
    return best;
}
Vec3 UnderWays::middleOf(int c) const {
    for (const Floor& f : m_floors)
        if (c >= f.first && c < f.first + f.nx * f.nz) { const int i = (c - f.first) % f.nx, k = (c - f.first) / f.nx; return Vec3(f.x0 + ((float)i + 0.5f) * kCell, f.y, f.z0 + ((float)k + 0.5f) * kCell); }
    return Vec3();
}
bool UnderWays::open(const Vec3& p) const {
    for (const Floor& f : m_floors) if (std::fabs(p.y - f.y) < 0.5f) { const int c = cellOn(f, p.x, p.z); if (c >= 0 && m_open[(size_t)c]) return true; }
    return false;
}

// Outwards from the goal, the nearest first, in buckets of one tenth of a cell.
void UnderWays::reachOut(Goal& g, const std::vector<int>& from) const {
    constexpr int kRing = 1024;                          // longer than any one step
    g.far_.assign(m_open.size(), 65535);
    std::vector<std::vector<int>> ring((size_t)kRing);
    int waiting = 0;
    auto put = [&](int c, int d) {
        if (d >= 65000 || d >= g.far_[(size_t)c]) return;
        g.far_[(size_t)c] = (uint16_t)d; ring[(size_t)(d % kRing)].push_back(c); ++waiting;
    };
    for (int c : from) put(c, 0);
    std::vector<int> now;
    for (int d = 0; waiting > 0; ++d) {
        now.swap(ring[(size_t)(d % kRing)]);
        ring[(size_t)(d % kRing)].clear();
        waiting -= (int)now.size();
        for (int c : now) {
            if (g.far_[(size_t)c] != d) continue;
            const Floor* f = nullptr;
            for (const Floor& q : m_floors) if (c >= q.first && c < q.first + q.nx * q.nz) f = &q;
            const int i = (c - f->first) % f->nx, k = (c - f->first) / f->nx;
            for (int e = -1; e <= 1; ++e) for (int b = -1; b <= 1; ++b) {
                if ((!b && !e) || i + b < 0 || i + b >= f->nx || k + e < 0 || k + e >= f->nz) continue;
                const int o = c + e * f->nx + b;
                const int kind = m_open[(size_t)o];
                if (!kind) continue;
                if (b && e && (!m_open[(size_t)(c + b)] || !m_open[(size_t)(c + e * f->nx)])) continue;        // not through a corner
                put(o, d + (b && e ? 14 : 10) + (kind == 3 ? 22 : kind == 2 ? 5 : 0));
            }
            for (const UnderLink& l : links) {
                if (l.kind == UnderLink::Street) continue;
                const int cost = (int)(l.length() / kCell * (l.kind == UnderLink::Moving ? 9.0f : 16.0f));
                if (l.cellFoot == c && l.goes <= 0) for (int t = cost, o = l.cellTop; o >= 0; o = -1) { while (t >= kRing) t = kRing - 1; put(o, d + t); }
                if (l.cellTop == c && l.goes >= 0) for (int t = cost, o = l.cellFoot; o >= 0; o = -1) { while (t >= kRing) t = kRing - 1; put(o, d + t); }
            }
        }
        now.clear();
    }
}

Vec3 UnderWays::heading(int goal, const Vec3& p, int& link) const {
    link = -1;
    const int c = cellAt(p, 1.2f);
    if (c < 0) return Vec3();
    const std::vector<uint16_t>& far_ = m_goals[(size_t)goal].far_;
    const int here = far_[(size_t)c];
    if (here == 65535) return Vec3();
    for (int i = 0; i < (int)links.size(); ++i) {
        const UnderLink& l = links[(size_t)i];
        if (l.kind == UnderLink::Street) continue;
        if (l.goes <= 0 && lengthSq(l.top - p) < sq(1.0f) && l.cellFoot >= 0 && far_[(size_t)l.cellFoot] < here - 12) { link = i; return Vec3(); }
        if (l.goes >= 0 && lengthSq(l.foot - p) < sq(1.0f) && l.cellTop >= 0 && far_[(size_t)l.cellTop] < here - 12) { link = i; return Vec3(); }
    }
    const Floor* f = nullptr;
    for (const Floor& q : m_floors) if (c >= q.first && c < q.first + q.nx * q.nz) f = &q;
    // Not to the next cell but to the furthest of a few in a row: otherwise people walk like chessmen.
    int at = c;
    Vec3 aim = middleOf(c);
    const Vec3 start = open(p) ? p : aim;
    for (int n = 0; n < 7; ++n) {
        const int i = (at - f->first) % f->nx, k = (at - f->first) / f->nx;
        int best = -1, low = far_[(size_t)at];
        for (int e = -1; e <= 1; ++e) for (int b = -1; b <= 1; ++b) {
            if ((!b && !e) || i + b < 0 || i + b >= f->nx || k + e < 0 || k + e >= f->nz) continue;
            if (b && e && (!m_open[(size_t)(at + b)] || !m_open[(size_t)(at + e * f->nx)])) continue;
            const int o = at + e * f->nx + b;
            if (m_open[(size_t)o] && far_[(size_t)o] < low) { low = far_[(size_t)o]; best = o; }
        }
        if (best < 0) break;
        const Vec3 q = middleOf(best);
        bool clear_ = true;
        for (int j = 1; j < 6 && clear_; ++j) clear_ = open(lerp(start, q, (float)j / 6.0f));
        if (!clear_ && n) break;
        at = best; aim = q;
    }
    Vec3 d = aim - p;
    d.y = 0;
    return lengthSq(d) < 1e-4f ? Vec3() : normalize(d);
}

int UnderWays::goalOfStair(int stair) const {
    for (int i = 0; i < (int)m_goals.size(); ++i) if (m_goals[(size_t)i].stair == stair && stair >= 0) return i;
    return -1;
}
int UnderWays::goalOfEdge(int edge, float s) const {
    const UnderEdge& e = edges[(size_t)edge];
    return e.firstGoal + std::clamp((int)((s - e.s0) / (e.s1 - e.s0) * (float)e.goals), 0, e.goals - 1);
}

std::shared_ptr<const UnderWays> UnderWays::build(int which, const std::vector<NewYork::Solid>& solids) {
    auto w = std::make_shared<UnderWays>();
    w->station = root(which);
    w->stations = joined(w->station);
    struct Want { NyRect r; float y; };
    std::vector<Want> floors;
    auto join = [](NyRect a, const NyRect& b) { return NyRect{ std::min(a.x0, b.x0), std::min(a.z0, b.z0), std::max(a.x1, b.x1), std::max(a.z1, b.z1) }; };
    const Hall h = hallOf(w->station);
    const Way hw = hallWay(w->station);
    const std::vector<Stair>& all = allStairs();
    if (h.any) {
        NyRect r = hw.rect(-h.half - 2.2f, h.s0 - 0.2f, h.half + 2.2f, h.s1 + 0.2f);
        for (int i : w->stations) {
            const Way lw = wayOf(stationAt(i).line);
            if (const Shaft q = shaftOf(i); q.any) r = join(r, lw.rect(q.mid - 1.7f, std::min(q.top, q.wall) - 0.3f, q.mid + 1.7f, std::max(q.top, q.wall) + 0.3f));
            if (i == 6) for (const Flight& f : hallOf(6).flights) r = join(r, lw.rect(f.a0, std::min(f.top, kX + kHallHalf), f.a1, std::max(f.top, kX + kHallHalf)));
        }
        floors.push_back({ r, kHallY });
    }
    for (int i : w->stations) {
        const Station& t = stationAt(i);
        const Way lw = wayOf(t.line);
        for (const Platform& p : platformsOf(i)) {
            NyRect r = lw.rect(p.r.a0, p.r.s0, p.r.a1, p.r.s1);
            if (const Shaft q = shaftOf(i); q.any) r = join(r, lw.rect(p.r.a0, q.foot - 0.5f, p.r.a1, q.foot + 0.5f));
            for (const Flight& f : (i == w->station || i == 6 ? hallOf(i).flights : std::vector<Flight>{})) {
                const float m = 0.5f * (f.a0 + f.a1), e = f.foot() + (float)f.dir * 1.0f;
                if (m > p.r.a0 && m < p.r.a1) r = join(r, lw.rect(p.r.a0, std::min(f.foot(), e), p.r.a1, std::max(f.foot(), e)));
            }
            floors.push_back({ r, t.platformY() });
        }
    }
    NyRect whole = floors.empty() ? NyRect{ 0, 0, 0, 0 } : floors[0].r;
    for (const Want& f : floors) whole = join(whole, f.r);
    w->lo[0] = whole.x0; w->lo[1] = whole.z0; w->hi[0] = whole.x1; w->hi[1] = whole.z1;
    std::vector<const NewYork::Solid*> near_;
    for (const NewYork::Solid& q : solids)
        if (q.center.y - q.half.y < -0.5f && q.center.x + q.half.x > whole.x0 - 1 && q.center.x - q.half.x < whole.x1 + 1 && q.center.z + q.half.z > whole.z0 - 1 && q.center.z - q.half.z < whole.z1 + 1) near_.push_back(&q);
    for (const Want& f : floors) w->lay(f.r, f.y, near_);

    // ---- stairs -------------------------------------------------------------------
    auto add = [&](UnderLink l) {
        if (l.kind != UnderLink::Street) l.cellTop = w->cellAt(l.top, 1.0f);
        l.cellFoot = w->cellAt(l.foot, 1.0f);
        w->links.push_back(l);
    };
    for (int i = 0; i < (int)all.size(); ++i) {
        if (all[(size_t)i].station != w->station) continue;
        const Stair& q = all[(size_t)i];
        UnderLink l;
        l.kind = UnderLink::Street; l.stair = i; l.half = 0.30f;
        l.top = q.mouth;
        l.foot = q.mouth + q.down * (1.0f + kFlight + 0.5f * kLand);
        l.foot.y = kHallY;
        add(l);
    }
    for (int i : w->stations) {
        const Station& t = stationAt(i);
        const Way lw = wayOf(t.line);
        if (i == w->station || i == 6) for (const Flight& f : hallOf(i).flights) {
            // Where one half of it is a moving stair that stopped, people take the other.
            const float d = (float)f.dir, wide = f.a1 - f.a0, m = wide > 2.8f ? (f.a0 > 0 ? f.a0 + 0.5f * (1.15f) : f.a1 - 0.5f * 1.15f) : 0.5f * (f.a0 + f.a1);
            UnderLink l;
            l.half = wide > 2.8f ? 0.28f : 0.5f * wide - 0.42f;
            l.top = lw.p(m, f.yTop, f.top - d * 0.45f); l.foot = lw.p(m, f.yBot, f.foot() + d * 0.45f);
            add(l);
        }
        if (const Shaft q = shaftOf(i); q.any) {
            const float d = (float)q.dir;
            for (int lane = -1; lane <= 1; ++lane) {
                UnderLink l;
                l.station = i;
                l.kind = lane ? UnderLink::Moving : UnderLink::Steps;
                l.goes = lane ? laneGoes(i, lane > 0 ? 1 : 0, 0.0) : 0;
                l.half = lane ? 0.06f : 0.24f;
                const float a = q.mid + (float)lane * kLaneMid;
                l.top = lw.p(a, q.yTop, q.top - d * 0.75f); l.foot = lw.p(a, q.yBot, q.foot + d * 0.65f);
                add(l);
            }
        }
    }

    // ---- where one may want to go ------------------------------------------------------
    if (h.gate0 > h.s0 && h.any) { const Vec3 p = hw.p(0, 0, h.gate0); w->gates.push_back(Vec3(p.x, 4.5f, p.z)); }
    if (h.gate1 < h.s1 && h.any) { const Vec3 p = hw.p(0, 0, h.gate1); w->gates.push_back(Vec3(p.x, 4.5f, p.z)); }
    for (const UnderLink& l : w->links) {
        if (l.kind != UnderLink::Street) continue;
        Goal g;
        g.stair = l.stair;
        if (l.cellFoot >= 0) w->reachOut(g, { l.cellFoot }); else g.far_.assign(w->m_open.size(), 65535);
        w->m_goals.push_back(std::move(g));
    }
    for (int i : w->stations) {
        const Station& t = stationAt(i);
        const Way lw = wayOf(t.line);
        const std::vector<Platform> plats = platformsOf(i);
        for (int p = 0; p < (int)plats.size(); ++p) for (int bit : { 1, 2 }) {
            if (!(plats[(size_t)p].edges & bit)) continue;
            UnderEdge e;
            e.station = i; e.platform = p; e.side = bit == 1 ? 1 : -1;
            e.a = bit == 1 ? plats[(size_t)p].r.a0 : plats[(size_t)p].r.a1;
            e.s0 = t.mid - t.half; e.s1 = t.mid + t.half;
            e.goals = std::max(1, (int)std::lround((e.s1 - e.s0) / kCarPitch));
            e.firstGoal = (int)w->m_goals.size();
            for (int k = 0; k < e.goals; ++k) {
                const float a = lerpf(e.s0, e.s1, (float)k / (float)e.goals), b = lerpf(e.s0, e.s1, (float)(k + 1) / (float)e.goals);
                std::vector<int> from;
                for (float s = a + 2.0f; s < b - 1.5f; s += kCell) for (float o : { 1.2f, 1.6f, 2.0f }) {
                    const Vec3 q = lw.p(e.a + (float)e.side * o, t.platformY(), s);
                    if (w->open(q)) from.push_back(w->cellAt(q, 0.1f));
                }
                Goal g;
                w->reachOut(g, from);
                w->m_goals.push_back(std::move(g));
            }
            w->edges.push_back(e);
        }
    }
    return w;
}

} // namespace pm
