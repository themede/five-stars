#include "MindsNet.h"
#include "FolkBody.h"
#include "../world/NewYork.h"
#include "../world/NyRelief.h"
#include "../world/Roads.h"
#include "../world/Sidewalks.h"
#include "../world/StandTops.h"
#include <algorithm>
#include <cmath>
#include <queue>

namespace pm {
namespace {
constexpr float kStep = 1.0f;
constexpr int   kFields = 192;                                // kept at once
constexpr size_t kHash = 1024;
size_t cellOf(int x, int z) { return (size_t)(((uint32_t)x * 73856093u ^ (uint32_t)z * 19349663u) & (kHash - 1)); }
int    at32(float v) { return (int)std::floor(v / 32.0f); }

float busyOf(NyZone z) {
    switch (z) {
    case NyZone::Tower: case NyZone::Landmark: return 1.0f;
    case NyZone::Midrise: case NyZone::Shops: case NyZone::Fair: return 0.9f;
    case NyZone::Tenement: return 0.8f;
    case NyZone::Brownstone: case NyZone::Park: case NyZone::Loft: case NyZone::Flats: case NyZone::Strip: return 0.6f;
    default: return 0.35f;
    }
}
} // namespace

// ---- what stands about ------------------------------------------------------------
void MindsNet::gather(const NewYork& city) {
    std::vector<NewYork::Solid> all;
    city.solidsNear(Vec3(), 1e6f, all);
    m_boxes.clear();
    for (const NewYork::Solid& s : all) {
        // What one steps over, and what one walks under.
        if (s.center.y - s.half.y > 1.85f || s.center.y + s.half.y < 0.32f) continue;
        m_boxes.push_back({ s.center.x - s.half.x, s.center.z - s.half.z, s.center.x + s.half.x, s.center.z + s.half.z, s.center.y - s.half.y, s.center.y + s.half.y });
    }
    // An open stairwell stops a walk as well as a wall does.
    for (const NyRect& r : city.cuts()) m_boxes.push_back({ r.x0, r.z0, r.x1, r.z1, -1.0f, 1.0f });
    // Each bank of the river has squares of its own, or most of them would lie under water.
    m_areas.clear();
    size_t cells = 0;
    for (int bank = 0; bank < 2; ++bank) {
        float x0 = 1e9f, x1 = -1e9f, z0 = 1e9f, z1 = -1e9f;
        for (const Paved& b : m_blocks) if (b.kings == (bank == 1)) { x0 = std::min(x0, b.x0); x1 = std::max(x1, b.x1); z0 = std::min(z0, b.z0); z1 = std::max(z1, b.z1); }
        if (x1 < x0) continue;
        Area a{ x0 - 24.0f, z0 - 24.0f, (int)((x1 - x0 + 48.0f) * 0.25f) + 1, (int)((z1 - z0 + 48.0f) * 0.25f) + 1, cells };
        cells += (size_t)a.w * (size_t)a.h;
        m_areas.push_back(a);
    }
    // Counted, then laid out: a box lies in every square it comes within half a metre of.
    std::vector<uint32_t> many(cells + 1, 0);
    auto over = [&](const Box& b, auto&& f) {
        for (const Area& a : m_areas) {
            const int xa = std::max(0, (int)std::floor((b.x0 - 0.6f - a.x0) * 0.25f)), xb = std::min(a.w - 1, (int)std::floor((b.x1 + 0.6f - a.x0) * 0.25f));
            const int za = std::max(0, (int)std::floor((b.z0 - 0.6f - a.z0) * 0.25f)), zb = std::min(a.h - 1, (int)std::floor((b.z1 + 0.6f - a.z0) * 0.25f));
            for (int z = za; z <= zb; ++z) for (int x = xa; x <= xb; ++x) f(a.first + (size_t)(z * a.w + x));
        }
    };
    for (const Box& b : m_boxes) over(b, [&](size_t c) { ++many[c]; });
    m_begin.assign(cells + 1, 0);
    for (size_t c = 0; c < cells; ++c) m_begin[c + 1] = m_begin[c] + many[c];
    m_list.assign(m_begin[cells], 0);
    std::vector<uint32_t> put(m_begin.begin(), m_begin.end());
    for (uint32_t i = 0; i < (uint32_t)m_boxes.size(); ++i) over(m_boxes[i], [&](size_t c) { m_list[put[c]++] = i; });
}

bool MindsNet::free(const Vec3& p, float r) const {
    bool ok = true;
    boxesAt(p, [&](const Box& b) {
        const float dx = std::max({ b.x0 - p.x, p.x - b.x1, 0.0f }), dz = std::max({ b.z0 - p.z, p.z - b.z1, 0.0f });
        if (dx * dx + dz * dz < r * r && b.y1 > p.y + 0.32f && b.y0 < p.y + 1.85f) ok = false;
        return ok;
    });
    return ok;
}
bool MindsNet::freeLine(const Vec3& a, const Vec3& b, float r) const {
    const float l = lengthXZ(b - a);
    const int n = std::max(1, (int)std::ceil(l / 0.25f));
    for (int i = 0; i <= n; ++i) if (!free(lerp(a, b, (float)i / (float)n), r)) return false;
    return true;
}
bool MindsNet::push(Vec3& p, float r) const {
    bool moved = false;
    for (int round = 0; round < 3; ++round) {
        bool hit = false;
        boxesAt(p, [&](const Box& b) {
            if (b.y1 < p.y + 0.32f || b.y0 > p.y + 1.85f) return true;
            const float qx = clampf(p.x, b.x0, b.x1), qz = clampf(p.z, b.z0, b.z1), dx = p.x - qx, dz = p.z - qz, d2 = dx * dx + dz * dz;
            if (d2 >= r * r) return true;
            hit = true;
            if (d2 > 1e-8f) { const float d = std::sqrt(d2), k = (r - d + 0.002f) / d; p.x += dx * k; p.z += dz * k; return true; }
            // The middle itself is inside: out over the nearest side.
            const float to[4] = { p.x - b.x0, b.x1 - p.x, p.z - b.z0, b.z1 - p.z };
            const int k = (int)(std::min_element(to, to + 4) - to);
            if (k == 0) p.x = b.x0 - r; else if (k == 1) p.x = b.x1 + r; else if (k == 2) p.z = b.z0 - r; else p.z = b.z1 + r;
            return true;
        });
        if (!hit) break;
        moved = true;
    }
    return moved;
}
int MindsNet::blockAt(const Vec3& p) const {
    for (size_t i = 0; i < m_blocks.size(); ++i) { const Paved& b = m_blocks[i]; if (p.x > b.x0 && p.x < b.x1 && p.z > b.z0 && p.z < b.z1) return (int)i; }
    return -1;
}
bool MindsNet::paved(const Vec3& p, float in) const {
    for (const Paved& b : m_blocks) if (p.x > b.x0 + in && p.x < b.x1 - in && p.z > b.z0 + in && p.z < b.z1 - in) return true;
    return false;
}

// Feels across the line at p. Between `lo` and `hi`, what is the widest free stretch?
MindRoom MindsNet::feel(const Vec3& p, const Vec3& r, float lo, float hi) const {
    // Quarter metres: finer than a body, and nothing thin stands alone on a pavement but posts,
    // which a body's width finds.
    const int n = std::max(1, (int)((hi - lo) / 0.12f));
    MindRoom best{ 0.0f, -1.0f };
    if (NyRelief::raised(p, 3.0f)) return best;      // relief: not ready for a slope
    float width = -1.0f, from = 0.0f;
    bool open = false;
    const Vec3 d(-r.z, 0, r.x);
    auto close = [&](float to) {
        const float w = to - from - 0.15f * std::fabs(0.5f * (from + to));             // of two alike, the one nearer the line
        if (w > width) { width = w; best.left = -from; best.right = to; }
        open = false;
    };
    float last = lo;
    for (int i = 0; i <= n; ++i) {
        const float o = lerpf(lo, hi, (float)i / (float)n);
        const Vec3 q = p + r * o;
        const bool ok = free(q, kBody) && free(q + d * (0.5f * kStep), kBody) && free(q - d * (0.5f * kStep), kBody);
        if (ok && !open) { open = true; from = o; }
        if (!ok && open) close(last);
        last = o;
    }
    if (open) close(hi);
    return best;
}

int MindsNet::corner(const Vec3& p, int block, float merge) {
    for (size_t i = m_corners.size(); i-- > 0;) if (m_corners[i].block == block && lengthXZ(m_corners[i].at - p) < merge) return (int)i;
    MindCorner c;
    c.at = p; c.block = block;
    m_corners.push_back(c);
    return (int)m_corners.size() - 1;
}

// A stretch, or the pieces of it between places where nobody gets through.
void MindsNet::side(int block, const Vec3& a, const Vec3& b, float toRight, float toLeft, float in, MindGround kind, float busy) {
    const Vec3 e = b - a, d = normalizeSafe(e, Vec3(0, 0, 1)), r(d.z, 0, -d.x);
    const float l = lengthXZ(e);
    if (l < 3.0f) return;
    const int n = std::max(3, (int)(l / kStep));
    const float step = l / (float)n;
    std::vector<MindRoom> raw((size_t)n + 1);
    for (int i = 0; i <= n; ++i) raw[(size_t)i] = feel(a + d * (step * (float)i), r, -toLeft, toRight);
    auto shut = [&](int i) { return raw[(size_t)i].left + raw[(size_t)i].right < 0.05f; };
    for (int i = 0; i <= n;) {
        if (shut(i)) { ++i; continue; }
        int k = i;
        // One goes on while the next metre's free part and this one's have a common stretch.
        while (k < n && !shut(k + 1) && std::min(raw[(size_t)k].right, raw[(size_t)k + 1].right) + std::min(raw[(size_t)k].left, raw[(size_t)k + 1].left) > 0.0f) ++k;
        if (k - i >= 4 || (i == 0 && k == n)) {
            MindStrip s;
            s.block = block; s.kind = kind; s.in = in; s.busy = busy; s.step = step;
            s.from = a + d * (step * (float)i); s.dir = d; s.right = r; s.long_ = step * (float)(k - i);
            s.avenue = std::fabs(d.z) > 0.5f;
            s.a = corner(s.from, block); s.b = corner(s.at(s.long_), block);
            s.room.assign(raw.begin() + i, raw.begin() + k + 1);
            // Room is taken from the narrowest place a few steps either way, so one is over in time.
            const std::vector<MindRoom> was = s.room;
            for (int j = 0; j < (int)was.size(); ++j)
                for (int o = -2; o <= 2; ++o) {
                    const int q = std::max(0, std::min(j + o, (int)was.size() - 1));
                    MindRoom& m = s.room[(size_t)j];
                    const float left = std::min(m.left, was[(size_t)q].left), right = std::min(m.right, was[(size_t)q].right);
                    if (left + right >= 0.0f) { m.left = left; m.right = right; }
                }
            if (s.a != s.b) add(std::move(s));
        }
        i = k + 1;
    }
}

// ---- the stretches ------------------------------------------------------------------
void MindsNet::ring(int i) {
    const Paved& b = m_blocks[(size_t)i];
    if (b.zone == (int)NyZone::Shore) return;                 // its pavement is the river walk
    const float wx = std::max(std::min(b.hx0 - b.x0, b.x1 - b.hx1), 2.4f), wz = std::max(std::min(b.hz0 - b.z0, b.z1 - b.hz1), 2.4f);
    if (b.x1 - b.x0 < 3.0f * wx || b.z1 - b.z0 < 3.0f * wz) return;
    const float x0 = b.x0 + 0.5f * wx, x1 = b.x1 - 0.5f * wx, z0 = b.z0 + 0.5f * wz, z1 = b.z1 - 0.5f * wz;
    // Clockwise from above: the houses are always on the right.
    const Vec3 c[4] = { { x0, 0, z0 }, { x0, 0, z1 }, { x1, 0, z1 }, { x1, 0, z0 } };
    const float busy = busyOf((NyZone)b.zone);
    for (int k = 0; k < 4; ++k) {
        const float half = 0.5f * (k % 2 ? wz : wx);
        side(i, c[k], c[(k + 1) % 4], half - 0.05f, half - 0.40f, 1.0f, MindGround::Pavement, k % 2 ? 0.55f * busy : busy);
    }
}

// Four gates, the straight paths to the fountain, the round inside the fence.
void MindsNet::park(const NewYork& city) {
    for (size_t i = 0; i < m_blocks.size(); ++i) {
        const Paved b = m_blocks[i];
        if (b.kings || b.zone != (int)NyZone::Park) continue;
        const NyBlock& nb = city.blocks()[i];
        const Vec3 c = nb.centre();
        const float hx = 0.5f * (b.hx1 - b.hx0) - 18.0f, hz = 0.5f * (b.hz1 - b.hz0) - 18.0f, in = 14.0f;
        const int me = (int)i;
        auto path = [&](const Vec3& p, const Vec3& q, float half) { side(me, p, q, half, half, 0.0f, MindGround::Path, 0.5f); };
        for (int k = 0; k < 4; ++k) {
            const Vec3 d = k == 0 ? Vec3(1, 0, 0) : k == 1 ? Vec3(0, 0, 1) : k == 2 ? Vec3(-1, 0, 0) : Vec3(0, 0, -1), s(d.z, 0, -d.x);
            const bool ew = k % 2 == 0;
            const float toRing = ew ? hx : hz, toGate = (ew ? 0.5f * (b.hx1 - b.hx0) : 0.5f * (b.hz1 - b.hz0)) + 0.5f * (ew ? b.hx0 - b.x0 : b.hz0 - b.z0), other = ew ? hz : hx;
            path(c + d * in, c + d * toRing, 2.5f);
            path(c + d * toRing, c + d * toGate, 2.5f);
            for (float e : { -1.0f, 1.0f }) {
                path(c + d * toRing, c + d * toRing + s * (e * other), 1.6f);                      // half a side of the round
                path(c + d * in, c + d * in + s * (e * in), 2.5f);                                 // round the basin
            }
        }
    }
}

// From end to end of the bulkhead, in stretches a block long.
void MindsNet::river() {
    for (size_t i = 0; i < m_blocks.size(); ++i) {
        const Paved b = m_blocks[i];
        if (b.zone != (int)NyZone::Shore) continue;
        side((int)i, Vec3(754.5f, 0, b.z0), Vec3(754.5f, 0, b.z1), 5.5f, 5.5f, 0.0f, MindGround::Path, 0.5f);
    }
    // To it, under the drive, from the back of the houses at every street.
    for (int j = -6; j < 6; ++j) for (float o : { 6.0f, 74.0f, 86.0f, 154.0f })
        side(blockAt(Vec3(700.0f, 0, 160.0f * (float)j + o)), Vec3(673.0f, 0, 160.0f * (float)j + o), Vec3(754.5f, 0, 160.0f * (float)j + o), 2.5f, 2.5f, 0.0f, MindGround::Path, 0.1f);
}

// Where a path ends upon another stretch, the two have a corner in common.
void MindsNet::hang() {
    for (size_t i = 0; i < m_corners.size(); ++i) {
        if (m_corners[i].strips.size() != 1 || strip(m_corners[i].strips[0]).kind != MindGround::Path) continue;
        const Vec3 p = m_corners[i].at;
        const int mine = m_corners[i].strips[0];
        for (size_t k = 0; k < m_strips.size(); ++k) {
            const MindStrip& w = m_strips[k];
            const float s = dot(p - w.from, w.dir);
            if ((int)k == mine || s < -1.0f || s > w.long_ + 1.0f || lengthXZ(p - w.at(clampf(s, 0.0f, w.long_))) > 1.6f) continue;
            const int c = split((int)k, s);
            MindStrip& g = m_strips[(size_t)mine];
            (g.a == (int)i ? g.a : g.b) = c;
            m_corners[(size_t)c].strips.push_back(mine);
            m_corners[i].strips.clear();
            break;
        }
    }
}

// Blocks that lie against each other have one pavement.
void MindsNet::joints() {
    const size_t n = m_corners.size();
    for (size_t i = 0; i < n; ++i)
        for (size_t k = i + 1; k < n; ++k) {
            const MindCorner &a = m_corners[i], &b = m_corners[k];
            const Vec3 e = b.at - a.at;
            const float l = lengthXZ(e);
            if (l > 7.0f || l < 0.01f || (a.block == b.block && l > 4.0f)) continue;
            if (std::min(std::fabs(e.x), std::fabs(e.z)) > 3.0f || !freeLine(a.at, b.at, kBody)) continue;
            bool dry = true;                                  // no road between them
            for (int q = 0; q <= 8 && dry; ++q) dry = paved(lerp(a.at, b.at, (float)q / 8.0f), -0.8f);
            bool have = false;
            for (int s : a.strips) have |= m_strips[(size_t)s].a == (int)k || m_strips[(size_t)s].b == (int)k;
            if (!dry || have) continue;
            MindStrip s;
            s.a = (int)i; s.b = (int)k; s.block = a.block; s.kind = MindGround::Joint; s.busy = 0.1f;
            s.from = a.at; s.dir = normalizeSafe(e, Vec3(0, 0, 1)); s.right = Vec3(s.dir.z, 0, -s.dir.x); s.long_ = l; s.step = l;
            s.room = { { 0.3f, 0.3f }, { 0.3f, 0.3f } };
            add(std::move(s));
        }
}

// A new corner in the middle of a stretch.
int MindsNet::split(int i, float s) {
    MindStrip& w = m_strips[(size_t)i];
    if (s < 2.0f) return w.a;
    if (s > w.long_ - 2.0f) return w.b;
    const size_t k = std::max((size_t)1, std::min(w.room.size() - 2, (size_t)(s / w.step + 0.5f)));
    MindStrip rest = w;
    const float cut = w.step * (float)k;
    MindCorner c;
    c.at = w.at(cut); c.block = w.block;
    const int id = (int)m_corners.size();
    m_corners.push_back(c);
    std::vector<int>& end = m_corners[(size_t)w.b].strips;
    end.erase(std::remove(end.begin(), end.end(), i), end.end());
    rest.a = id; rest.from = c.at; rest.long_ = w.long_ - cut; rest.room.erase(rest.room.begin(), rest.room.begin() + (long long)k);
    w.b = id; w.long_ = cut; w.room.resize(k + 1);
    m_corners[(size_t)id].strips.push_back(i);
    add(std::move(rest));
    return id;
}

// The corner by a kerb; where a crossing ends in the middle of a pavement, one is made.
int MindsNet::cornerNear(const Vec3& p, float reach, int notBlock) {
    int best = -1;
    float d0 = reach;
    for (size_t i = 0; i < m_corners.size(); ++i) {
        const float d = lengthXZ(m_corners[i].at - p);
        if (d < d0 && m_corners[i].block != notBlock && !m_corners[i].strips.empty()) { d0 = d; best = (int)i; }
    }
    if (best >= 0) return best;
    d0 = reach;
    float s0 = 0;
    for (size_t i = 0; i < m_strips.size(); ++i) {
        const MindStrip& w = m_strips[i];
        if (w.block == notBlock || w.kind == MindGround::Crossing || w.kind == MindGround::Joint) continue;
        const Vec3 e = p - w.from;
        const float s = clampf(dot(e, w.dir), 0.0f, w.long_), d = lengthXZ(p - w.at(s));
        if (d < d0) { d0 = d; best = (int)i; s0 = s; }
    }
    return best < 0 ? -1 : split(best, s0);
}

void MindsNet::crossings(const WalkNet& walk, const RoadNet& roads) {
    for (int k = 0; k < walk.crossingCount(); ++k) {
        const Crossing& x = walk.crossing(k);
        const Vec3 p = x.mid - x.axis * (0.5f * x.length), q = x.mid + x.axis * (0.5f * x.length);
        const int a = cornerNear(p, 4.5f, -2);
        if (a < 0) continue;
        const int b = cornerNear(q, 4.5f, m_corners[(size_t)a].block);
        if (b < 0) continue;
        bool have = false;
        for (int s : m_corners[(size_t)a].strips) have |= m_strips[(size_t)s].a == b || m_strips[(size_t)s].b == b;
        // Along the bars, not from corner to corner: at a red light a car's nose is over the
        // half of them that is further from the junction. The line lies a little to that side,
        // because the other edge is where the traffic of the other road goes by.
        const Vec3 off = x.mid - roads.node(x.node).pos, r(x.axis.z, 0, -x.axis.x);
        const float outer = dot(off, r) > 0 ? 1.0f : -1.0f;
        MindStrip s;
        s.from = p + r * (outer * 0.70f);
        s.long_ = x.length;
        if (have || s.long_ < 4.0f || s.long_ > 40.0f) continue;
        s.a = a; s.b = b; s.kind = MindGround::Crossing; s.crossing = k; s.busy = 0.0f;
        s.dir = x.axis; s.right = r;
        s.road0 = 0.0f; s.road1 = s.long_;
        while (s.road0 < 0.5f * s.long_ && paved(s.at(s.road0 + 0.1f))) s.road0 += 0.1f;
        while (s.road1 > 0.5f * s.long_ && paved(s.at(s.road1 - 0.1f))) s.road1 -= 0.1f;
        const int n = std::max(2, (int)s.long_);
        s.step = s.long_ / (float)n;
        bool shut = false;
        for (int i = 0; i <= n; ++i) {
            const MindRoom m = outer > 0 ? feel(s.at(s.step * (float)i), s.right, -1.10f, 1.05f) : feel(s.at(s.step * (float)i), s.right, -1.05f, 1.10f);
            shut |= m.left + m.right < 0.05f;
            s.room.push_back(m);
        }
        if (!shut) add(std::move(s));
    }
}

void MindsNet::pieces() {
    m_pieces.clear();
    for (size_t i = 0; i < m_corners.size(); ++i) {
        if (m_corners[i].piece >= 0 || m_corners[i].strips.empty()) continue;
        const int me = (int)m_pieces.size();
        float all = 0.0f;
        std::vector<int> open{ (int)i };
        m_corners[i].piece = me;
        while (!open.empty()) {
            const int c = open.back();
            open.pop_back();
            for (int s : m_corners[(size_t)c].strips) {
                const MindStrip& w = strip(s);
                const int o = w.a == c ? w.b : w.a;
                if (w.a == c) all += w.long_;
                if (m_corners[(size_t)o].piece < 0) { m_corners[(size_t)o].piece = me; open.push_back(o); }
            }
        }
        m_pieces.push_back(all);
    }
}

void MindsNet::index() {
    m_cells.assign(kHash, {});
    for (size_t i = 0; i < m_strips.size(); ++i) {
        const MindStrip& s = m_strips[i];
        const Vec3 e = s.at(s.long_), lo = minV(s.from, e), hi = maxV(s.from, e);
        for (int x = at32(lo.x - 4); x <= at32(hi.x + 4); ++x) for (int z = at32(lo.z - 4); z <= at32(hi.z + 4); ++z) {
            std::vector<int>& c = m_cells[cellOf(x, z)];
            if (c.empty() || c.back() != (int)i) c.push_back((int)i);
        }
    }
}

void MindsNet::build(const NewYork& city, const StandTops& tops, const WalkNet& walk, const RoadNet& roads) {
    m_tops = &tops;
    m_strips.clear(); m_corners.clear(); m_blocks.clear(); m_fields.clear();
    for (const auto* all : { &city.blocks(), &city.kings() })
        for (const NyBlock& b : *all) m_blocks.push_back({ b.px0, b.pz0, b.px1, b.pz1, b.x0, b.z0, b.x1, b.z1, (int)b.zone, all == &city.kings() });
    gather(city);
    for (size_t i = 0; i < m_blocks.size(); ++i) ring((int)i);
    park(city);
    river();
    hang();
    joints();
    crossings(walk, roads);
    pieces();
    index();
}

// ---- where, and which way ---------------------------------------------------------------
MindSpotOn MindsNet::locate(const Vec3& p, float within, bool crossings_) const {
    MindSpotOn best;
    float d0 = within;
    const std::vector<int>& c = m_cells[cellOf(at32(p.x), at32(p.z))];
    for (int i : c) {
        const MindStrip& w = m_strips[(size_t)i];
        if (w.kind == MindGround::Joint || (w.kind == MindGround::Crossing && !crossings_)) continue;
        const Vec3 e = p - w.from;
        const float s = clampf(dot(e, w.dir), 0.0f, w.long_), o = dot(e, w.right);
        const MindRoom r = w.roomAt(s);
        const float side_ = clampf(o, -r.left, std::max(r.right, -r.left)), d = lengthXZ(p - w.at(s, side_));
        if (d < d0) { d0 = d; best.strip = i; best.s = s; best.side = side_; }
    }
    return best;
}
void MindsNet::near_(const Vec3& p, float radius, std::vector<int>& out) const {
    out.clear();
    for (size_t i = 0; i < m_strips.size(); ++i) {
        const MindStrip& w = m_strips[i];
        if (std::fabs(p.x - w.from.x) > radius + w.long_ || std::fabs(p.z - w.from.z) > radius + w.long_) continue;
        const float s = clampf(dot(p - w.from, w.dir), 0.0f, w.long_);
        if (lengthXZ(p - w.at(s)) < radius) out.push_back((int)i);
    }
}

const std::vector<float>& MindsNet::field(int to) const {
    ++m_clock; ++stats.asked;
    size_t old = 0;
    for (size_t i = 0; i < m_fields.size(); ++i) {
        if (m_fields[i].to == to) { m_fields[i].used = m_clock; return m_fields[i].far_; }
        if (m_fields[i].used < m_fields[old].used) old = i;
    }
    if (m_fields.size() < (size_t)kFields) { old = m_fields.size(); m_fields.emplace_back(); }
    Field& f = m_fields[old];
    ++stats.fields;
    f.to = to; f.used = m_clock;
    f.far_.assign(m_corners.size(), 1e9f);
    std::priority_queue<std::pair<float, int>, std::vector<std::pair<float, int>>, std::greater<>> open;
    f.far_[(size_t)to] = 0.0f;
    open.push({ 0.0f, to });
    while (!open.empty()) {
        const auto [d, c] = open.top();
        open.pop();
        if (d > f.far_[(size_t)c]) continue;
        for (int i : m_corners[(size_t)c].strips) {
            const MindStrip& w = m_strips[(size_t)i];
            const int o = w.a == c ? w.b : w.a;
            const float g = d + cost(w);
            if (g < f.far_[(size_t)o]) { f.far_[(size_t)o] = g; open.push({ g, o }); }
        }
    }
    return f.far_;
}

float MindsNet::distance(const MindSpotOn& from, const MindSpotOn& to) const {
    if (!from.good() || !to.good()) return 1e9f;
    if (from.strip == to.strip) return std::fabs(from.s - to.s);
    const MindStrip &a = strip(from.strip), &b = strip(to.strip);
    float best = 1e9f;
    for (int e = 0; e < 2; ++e) {
        const std::vector<float>& f = field(e ? b.b : b.a);
        const float last = e ? b.long_ - to.s : to.s;
        best = std::min({ best, f[(size_t)a.a] + from.s + last, f[(size_t)a.b] + a.long_ - from.s + last });
    }
    return best;
}

bool MindsNet::route(const MindSpotOn& from, const MindSpotOn& to, uint32_t whim, std::vector<MindLeg>& out) const {
    out.clear();
    if (!from.good() || !to.good()) return false;
    if (from.strip == to.strip) { out.push_back({ from.strip, from.s, to.s }); return true; }
    const MindStrip &a = strip(from.strip), &b = strip(to.strip);
    // Over which end of the last stretch, and off by which end of the first.
    float best = 1e9f;
    int endA = 0, endB = 0;
    for (int e = 0; e < 2; ++e) {
        const std::vector<float>& f = field(e ? b.b : b.a);
        const float last = e ? b.long_ - to.s : to.s;
        for (int o = 0; o < 2; ++o) {
            const float l = f[(size_t)(o ? a.b : a.a)] + (o ? a.long_ - from.s : from.s) + last;
            if (l < best) { best = l; endA = o; endB = e; }
        }
    }
    if (best > 5e8f) return false;
    const std::vector<float>& f = field(endB ? b.b : b.a);
    out.push_back({ from.strip, from.s, endA ? a.long_ : 0.0f });
    int c = endA ? a.b : a.a;
    const int goal = endB ? b.b : b.a;
    for (int guard = 0; c != goal && guard < 400; ++guard) {
        int pick = -1;
        float least = 1e9f;
        for (int i : m_corners[(size_t)c].strips) {
            const MindStrip& w = strip(i);
            const int o = w.a == c ? w.b : w.a;
            if (f[(size_t)o] >= f[(size_t)c]) continue;
            // Everybody has corners they like; on a grid that decides among ways of one length.
            const float g = f[(size_t)o] + cost(w) + (whim ? 14.0f * folk::unit(whim, (uint32_t)o) : 0.0f);
            if (g < least) { least = g; pick = i; }
        }
        if (pick < 0) return false;
        const MindStrip& w = strip(pick);
        const bool up = w.a == c;
        // The last stretch, met from its other end: straight on to the goal.
        if (pick == to.strip) { out.push_back({ pick, up ? 0.0f : w.long_, to.s }); return true; }
        out.push_back({ pick, up ? 0.0f : w.long_, up ? w.long_ : 0.0f });
        c = up ? w.b : w.a;
    }
    if (c != goal) return false;
    out.push_back({ to.strip, endB ? b.long_ : 0.0f, to.s });
    return true;
}

bool MindsNet::loop(const MindSpotOn& from, float metres, uint32_t seed, std::vector<MindLeg>& out) const {
    out.clear();
    if (!from.good()) return false;
    const MindStrip& w = strip(from.strip);
    // Out for a third of it, by whim but never straight back, and then home by another way.
    bool up = folk::unit(seed, 1) < 0.5f;
    out.push_back({ from.strip, from.s, up ? w.long_ : 0.0f });
    int c = up ? w.b : w.a, last = from.strip;
    float gone = up ? w.long_ - from.s : from.s;
    for (uint32_t k = 0; gone < 0.55f * metres && k < 40; ++k) {
        int pick = -1;
        float best = -1.0f;
        for (int i : m_corners[(size_t)c].strips) {
            if (i == last) continue;
            const MindStrip& o = strip(i);
            // A park, a river, a quiet street before a kerb with a light at it.
            const float want = folk::unit(folk::mix(seed, k), (uint32_t)i) + (o.kind == MindGround::Path ? 0.8f : 0.0f) - (o.kind == MindGround::Crossing ? 0.25f : 0.0f);
            if (want > best) { best = want; pick = i; }
        }
        if (pick < 0) break;
        const MindStrip& o = strip(pick);
        up = o.a == c;
        out.push_back({ pick, up ? 0.0f : o.long_, up ? o.long_ : 0.0f });
        c = up ? o.b : o.a; gone += o.long_; last = pick;
    }
    const MindStrip& e = strip(last);
    MindSpotOn at;
    at.strip = last; at.s = e.b == c ? e.long_ : 0.0f;
    std::vector<MindLeg> home;
    if (!route(at, from, folk::mix(seed, 7), home)) return false;
    // The stub at the end of where one is already is no leg.
    if (!home.empty() && std::fabs(home[0].s1 - home[0].s0) < 0.01f) home.erase(home.begin());
    out.insert(out.end(), home.begin(), home.end());
    return true;
}

Vec3 MindsNet::along(const std::vector<MindLeg>& way, float metres, Vec3* dir, int* leg) const {
    for (size_t i = 0; i < way.size(); ++i) {
        const MindLeg& g = way[i];
        const float l = std::fabs(g.s1 - g.s0);
        if (metres > l && i + 1 < way.size()) { metres -= l; continue; }
        const float up = g.s1 >= g.s0 ? 1.0f : -1.0f;
        if (dir) *dir = strip(g.strip).dir * up;
        if (leg) *leg = (int)i;
        return strip(g.strip).at(g.s0 + up * std::min(metres, l));
    }
    return Vec3();
}

} // namespace pm
