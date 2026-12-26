// The pavements: where people walk, wait, lean, talk and queue. Every block has a
// round of its own, and down both sides of every avenue there is a long way that
// goes over the crossings with the lights. How far one may step aside is felt out
// against the solids, so nobody walks through a hydrant or a stair.
#include "FolkBody.h"
#include "FolkPlan.h"
#include "../world/NewYork.h"
#include "../world/NyRelief.h"
#include "../world/Roads.h"
#include "../world/Sidewalks.h"
#include <algorithm>
#include <cmath>
#include <unordered_map>

namespace pm {
namespace {
using folk::mix;
using folk::unit;

constexpr float kBody = 0.27f, kStep = 1.0f;

float busyOf(NyZone z) {
    switch (z) {
    case NyZone::Tower: case NyZone::Landmark: return 1.0f;
    case NyZone::Midrise: case NyZone::Shops: case NyZone::Fair: return 0.9f;
    case NyZone::Tenement: return 0.8f;
    case NyZone::Brownstone: case NyZone::Park: case NyZone::Loft: case NyZone::Flats: case NyZone::Strip: return 0.6f;
    default: return 0.4f;
    }
}

struct Streets {
    const NewYork& city;
    const StandTops& tops;
    const WalkNet& walk;
    FolkPlan& plan;
    uint32_t seed;

    // Everything at the height of a body, by four metre squares: posts, trees and bins too.
    struct Block { float x0, z0, x1, z1; };
    std::unordered_map<int64_t, std::vector<Block>> cells;
    static int64_t cell(int x, int z) { return ((int64_t)x << 32) ^ (uint32_t)z; }
    static int at(float v) { return (int)std::floor(v * 0.25f); }
    void gather() {
        std::vector<NewYork::Solid> all;
        city.solidsNear(Vec3(), 1e6f, all);
        for (const NewYork::Solid& s : all) {
            if (s.center.y - s.half.y > 1.85f || s.center.y + s.half.y < 0.32f) continue;
            const Block b{ s.center.x - s.half.x, s.center.z - s.half.z, s.center.x + s.half.x, s.center.z + s.half.z };
            for (int x = at(b.x0 - 1); x <= at(b.x1 + 1); ++x) for (int z = at(b.z0 - 1); z <= at(b.z1 + 1); ++z) cells[cell(x, z)].push_back(b);
        }
    }
    const std::vector<Block>& near_(const Vec3& p) const {
        static const std::vector<Block> none;
        const auto i = cells.find(cell(at(p.x), at(p.z)));
        return i == cells.end() ? none : i->second;
    }
    // Is any of a square this big round the point taken?
    bool taken(const Vec3& p, float half) const {
        for (const Block& b : near_(p)) if (b.x0 < p.x + half && b.x1 > p.x - half && b.z0 < p.z + half && b.z1 > p.z - half) return true;
        return tops.noGround(p.x, p.z, 0.0f);
    }

    // Feels to both sides of the line. `kerb` and `wall`: how far each may be, `wallR`: the wall is on the right.
    FolkNode feel(const Vec3& p, const Vec3& r, float kerb, float wall, bool wallR) const {
        const float lo = wallR ? -kerb : -wall, hi = wallR ? wall : kerb;
        if (NyRelief::raised(p, 3.0f)) { FolkNode k; k.p = p; k.left = k.right = -1.0f; return k; }      // relief: not ready for a slope
        std::vector<std::pair<float, float>> shut;
        auto take = [&](const Vec3& c) {
            for (const Block& b : near_(c)) {
                // The strip half a step either way, across the way.
                const bool alongZ = std::fabs(r.x) > 0.5f;
                const float a0 = alongZ ? b.z0 - p.z : b.x0 - p.x, a1 = alongZ ? b.z1 - p.z : b.x1 - p.x;
                if (a0 > 0.55f * kStep || a1 < -0.55f * kStep) continue;
                const float s = alongZ ? r.x : r.z, u = (alongZ ? b.x0 - p.x : b.z0 - p.z) * s, v = (alongZ ? b.x1 - p.x : b.z1 - p.z) * s;
                shut.push_back({ std::min(u, v), std::max(u, v) });
            }
        };
        take(p); take(p + r * lo); take(p + r * hi);
        for (float o = lo; o <= hi; o += 0.5f) if (tops.noGround(p.x + r.x * o, p.z + r.z * o, 0.0f)) shut.push_back({ o - 0.5f, o + 0.5f });
        std::sort(shut.begin(), shut.end());
        shut.push_back({ hi, hi + 1.0f });
        // The widest free stretch, and of two alike the one nearer the line.
        float best = -1e9f, from = lo, bestA = 0.0f, bestB = -1.0f;
        for (const auto& s : shut) {
            const float to = std::min(s.first, hi), w = to - from - 0.15f * std::fabs(0.5f * (from + to));
            if (to > from && w > best) { best = w; bestA = from; bestB = to; }
            from = std::max(from, s.second);
            if (from >= hi) break;
        }
        FolkNode k;
        k.p = p;
        k.left = -(bestA + kBody);
        k.right = bestB - kBody;
        return k;
    }

    // Room is taken from the narrowest place a few steps either way, so one is over in time.
    static void ease(std::vector<FolkNode>& v, bool ring) {
        const std::vector<FolkNode> raw = v;
        const int n = (int)v.size();
        for (int i = 0; i < n; ++i) {
            float l = raw[(size_t)i].left, r = raw[(size_t)i].right;
            for (int k = -3; k <= 3; ++k) {
                int j = i + k;
                if (ring) j = (j + n) % n; else j = std::max(0, std::min(j, n - 1));
                const FolkNode& o = raw[(size_t)j];
                if (o.left + o.right < 0.0f) continue;
                if (std::min(l, o.left) + std::min(r, o.right) >= 0.0f) { l = std::min(l, o.left); r = std::min(r, o.right); }
            }
            v[(size_t)i].left = l; v[(size_t)i].right = r;
        }
    }

    // One way, or the pieces of it between places where nobody gets through.
    void add(std::vector<FolkNode> v, bool ring, const std::vector<FolkWay::Gate>& gates, int hall, float busy, uint32_t s) {
        auto shut = [&](const FolkNode& k) { return k.left + k.right < 0.0f; };
        ring = ring && std::none_of(v.begin(), v.end(), shut);
        ease(v, ring);
        auto put = [&](size_t a, size_t b) {
            if (b - a < 12) return;
            FolkPath p;
            p.way.at.assign(v.begin() + (long long)a, v.begin() + (long long)b);
            if (ring) p.way.at.push_back(v[0]);
            p.way.ring = ring;
            for (size_t i = 1; i < p.way.at.size(); ++i) p.way.long_ += lengthXZ(p.way.at[i].p - p.way.at[i - 1].p);
            // The gates come by number of node. The nodes are not quite a metre apart, and
            // FolkWay::spot takes them for even, so its metres are what counts.
            const float even = p.way.long_ / (float)(p.way.at.size() - 1);
            for (const FolkWay::Gate& g : gates) if (g.a > (float)a && g.b < (float)b) p.way.gates.push_back({ (g.a - (float)a) * even, (g.b - (float)a) * even, g.crossing });
            p.hall = hall; p.busy = busy; p.seed = mix(s, (uint32_t)a);
            plan.paths.push_back(std::move(p));
        };
        size_t from = 0;
        for (size_t i = 0; i <= v.size(); ++i)
            if (i == v.size() || shut(v[i])) { put(from, i); from = i + 1; }
    }

    void spot(int hall, const Vec3& at, const Vec3& face, FolkJob job, std::initializer_list<FolkAct> acts, float busy, uint32_t s) {
        FolkSpot o;
        o.at = at; o.yaw = std::atan2(face.x, face.z); o.job = job; o.hall = (int16_t)hall; o.busy = busy; o.seed = s;
        for (FolkAct a : acts) o.does(a);
        plan.spots.push_back(o);
    }
    // Room for one more, and nobody has it yet.
    bool roomAt(const Vec3& p, float half = 0.26f) const {
        const size_t from = plan.spots.size() > 60 ? plan.spots.size() - 60 : 0;
        for (size_t i = from; i < plan.spots.size(); ++i) if (lengthXZ(plan.spots[i].at - p) < 0.62f) return false;
        return !taken(p, half);
    }

    // Those who are not on their way anywhere.
    void linger(const FolkNode& k, const Vec3& d, bool wallR, int hall, float busy, uint32_t s) {
        const Vec3 r(d.z, 0, -d.x), in = wallR ? r : r * -1.0f;             // `in`: to the houses
        const float toWall = wallR ? k.right : k.left, toKerb = wallR ? k.left : k.right;
        if (toWall + toKerb < 1.3f) return;
        const float u = unit(s, 1);
        const Vec3 wall = k.p + in * (toWall - 0.03f), kerb = k.p - in * (toKerb - 0.1f);
        const Vec3 behind = wall + in * 0.42f;
        const bool wallThere = taken(behind, 0.02f);
        if (u < 0.30f && wallThere) {
            if (!roomAt(wall - in * 0.05f, 0.2f)) return;
            spot(hall, wall, in * -1.0f, FolkJob::Stand, { FolkAct::Lean, FolkAct::Phone, FolkAct::Cup, FolkAct::Call }, busy, s);
        } else if (u < 0.55f) {
            const Vec3 mid = u < 0.45f ? wall - in * 0.25f : kerb + in * 0.4f, a = mid - d * 0.45f, b = mid + d * 0.45f;
            if (!roomAt(a) || !roomAt(b)) return;
            const int i = (int)plan.spots.size();
            spot(hall, a, d, FolkJob::Talk, { FolkAct::Talk }, busy, s);
            spot(hall, b, d * -1.0f, FolkJob::Talk, { FolkAct::Talk }, busy, s);
            plan.spots[(size_t)i].mate = i + 1; plan.spots[(size_t)i + 1].mate = i;
            plan.spots[(size_t)i + 1].role = 1;
        } else if (u < 0.72f) {
            if (roomAt(kerb)) spot(hall, kerb, in * -1.0f, FolkJob::Stand, { FolkAct::Wait, FolkAct::Bags, FolkAct::Phone, FolkAct::Gaze }, busy, s);
        } else if (u < 0.82f && toWall + toKerb > 2.0f) {
            // A queue for something: one behind the other, along the wall.
            const int n = 3 + (int)(unit(s, 2) * 4.0f);
            for (int i = 0; i < n; ++i) {
                const Vec3 p = wall - in * 0.12f - d * (0.78f * (float)i + 0.12f * unit(s, 10u + (uint32_t)i));
                if (!roomAt(p)) break;
                spot(hall, p, d, FolkJob::Stand, { FolkAct::Stand, FolkAct::Phone, FolkAct::ArmsFolded, FolkAct::Pockets }, busy * 1.4f, mix(s, 20u + (uint32_t)i));
            }
        } else if (u < 0.93f) {
            const Vec3 p = kerb + in * (0.3f + 0.6f * unit(s, 3));
            if (roomAt(p)) spot(hall, p, normalizeSafe(d + in * (unit(s, 4) - 0.5f), d), FolkJob::Stand, { FolkAct::Photo, FolkAct::Gaze, FolkAct::Paper, FolkAct::OnHips }, busy, s);
        } else if (wallThere) {
            const Vec3 p = wall - in * 0.45f;
            if (roomAt(p)) spot(hall, p, d, FolkJob::Stand, { FolkAct::Sweep, FolkAct::Cup, FolkAct::Call }, busy, s);
        }
    }

    int room(const Vec3& lo, const Vec3& hi, const std::string& name) {
        FolkRoom r;
        r.lo = lo; r.hi = hi + Vec3(0, 3, 0); r.kind = FolkHall::Street; r.name = name;
        r.area = 1.0f; r.spot0 = (int)plan.spots.size(); r.path0 = (int)plan.paths.size();
        plan.rooms.push_back(r);
        return (int)plan.rooms.size() - 1;
    }
    void close(int hall) {
        FolkRoom& r = plan.rooms[(size_t)hall];
        r.spots = (int)plan.spots.size() - r.spot0;
        r.paths = (int)plan.paths.size() - r.path0;
    }

    void block(const NyBlock& b, int index) {
        const float wx = std::max(std::min(b.x0 - b.px0, b.px1 - b.x1), 2.4f), wz = std::max(std::min(b.z0 - b.pz0, b.pz1 - b.z1), 2.4f);
        if (b.px1 - b.px0 < 3.0f * wx || b.pz1 - b.pz0 < 3.0f * wz) return;
        const uint32_t s = mix(seed, 0x51000u + (uint32_t)index);
        const float busy = busyOf(b.zone);
        const int hall = room(Vec3(b.px0, 0, b.pz0), Vec3(b.px1, 0, b.pz1), "Pavement");
        const float x0 = b.px0 + 0.5f * wx, x1 = b.px1 - 0.5f * wx, z0 = b.pz0 + 0.5f * wz, z1 = b.pz1 - 0.5f * wz;
        // Clockwise seen from above: the houses are always on the right.
        const Vec3 c[4] = { { x0, 0, z0 }, { x0, 0, z1 }, { x1, 0, z1 }, { x1, 0, z0 } };
        std::vector<FolkNode> v;
        for (int side = 0; side < 4; ++side) {
            const Vec3 a = c[side], e = c[(side + 1) % 4] - a, d = e / length(e), r(d.z, 0, -d.x);
            const float half = 0.5f * (side % 2 ? wz : wx), cut = half;
            const int n = std::max(4, (int)((length(e) - 2.0f * cut) / kStep));
            const float every = side % 2 ? 6.5f : 2.8f;            // the avenues are the short sides, and the full ones
            float next = every * unit(s, 40u + (uint32_t)side);
            for (int i = 0; i <= n; ++i) {
                const float at = (length(e) - 2.0f * cut) * (float)i / (float)n;
                const FolkNode k = feel(a + d * (cut + at), r, half - 0.35f, half, true);
                v.push_back(k);
                if (at < next || at < 3.0f || at > length(e) - 2.0f * cut - 3.0f) continue;
                next = at + every * (0.6f + 0.8f * unit(s, 100u + (uint32_t)(side * 1000 + i)));
                linger(k, d, true, hall, busy, mix(s, 5000u + (uint32_t)(side * 1000 + i)));
            }
        }
        add(std::move(v), true, {}, hall, 0.55f * busy, mix(s, 1));
        close(hall);
    }

    // Down one side of an avenue: over every street that has a crossing there.
    void avenue(std::vector<const NyBlock*> col, bool east, uint32_t s) {
        std::sort(col.begin(), col.end(), [](const NyBlock* a, const NyBlock* b) { return a->pz0 < b->pz0; });
        for (size_t i = 0; i < col.size();) {
            std::vector<FolkNode> v;
            std::vector<FolkWay::Gate> gates;
            const size_t first = i;
            float busy = 0.0f, x = 0.0f, half = 0.0f;
            for (; i < col.size(); ++i) {
                const NyBlock& b = *col[i];
                const float w = std::max(east ? b.x0 - b.px0 : b.px1 - b.x1, 2.4f), bx = east ? b.px0 + 0.5f * w : b.px1 - 0.5f * w;
                if (i > first) {
                    const float gap0 = col[i - 1]->pz1, gap1 = b.pz0;
                    int over = -1;
                    float near_ = 5.0f;
                    for (int k = 0; k < walk.crossingCount(); ++k) {
                        const Crossing& c = walk.crossing(k);
                        const float off = std::fabs(c.mid.x - bx) + 0.5f * std::fabs(c.mid.z - 0.5f * (gap0 + gap1));
                        if (std::fabs(c.axis.z) > 0.9f && c.signalled && off < near_) { near_ = off; over = k; }
                    }
                    if (over < 0 || std::fabs(bx - x) > 1.5f || i - first >= 5) break;
                    const float a = (float)v.size() - 1.0f;
                    const int n = std::max(2, (int)((gap1 - gap0) / kStep));
                    for (int k = 1; k < n; ++k) {
                        FolkNode o;
                        o.p = Vec3(lerpf(x, bx, (float)k / (float)n), 0, lerpf(gap0, gap1, (float)k / (float)n));
                        o.left = o.right = NyRelief::raised(o.p, 3.0f) ? -1.0f : 1.3f;      // relief: not ready for a slope
                        v.push_back(o);
                    }
                    gates.push_back({ a + 0.5f, (float)v.size() - 0.5f, over });
                }
                x = bx; half = 0.5f * w;
                const int n = std::max(4, (int)((b.pz1 - b.pz0) / kStep));
                for (int k = 0; k <= n; ++k) v.push_back(feel(Vec3(x, 0, lerpf(b.pz0 + 0.3f, b.pz1 - 0.3f, (float)k / (float)n)), Vec3(1, 0, 0), half - 0.35f, half, east));
                busy = std::max(busy, busyOf(b.zone));
            }
            const int hall = room(Vec3(x - 3, 0, col[first]->pz0), Vec3(x + 3, 0, col[i - 1]->pz1), "Avenue");
            add(std::move(v), false, gates, hall, busy, mix(s, (uint32_t)first));
            close(hall);
        }
    }
};
} // namespace

void FolkPlan::surveyStreets(const NewYork& city, const StandTops& tops, const WalkNet& walk, uint32_t seed) {
    rooms.clear(); spots.clear(); paths.clear(); buskers.clear();
    Streets s{ city, tops, walk, *this, seed };
    s.gather();
    std::vector<NyBlock> all = city.blocks();
    all.insert(all.end(), city.kings().begin(), city.kings().end());
    for (size_t i = 0; i < all.size(); ++i) s.block(all[i], (int)i);
    // Blocks that stand in a line share an avenue's side.
    for (int side = 0; side < 2; ++side) {
        std::vector<const NyBlock*> left;
        for (const NyBlock& b : all) if (b.pz1 - b.pz0 > 12.0f && b.px1 - b.px0 > 12.0f) left.push_back(&b);
        for (uint32_t n = 0; !left.empty(); ++n) {
            const float x = side ? left[0]->px0 : left[0]->px1;
            std::vector<const NyBlock*> col, rest;
            for (const NyBlock* b : left) (std::fabs((side ? b->px0 : b->px1) - x) < 1.5f ? col : rest).push_back(b);
            s.avenue(col, side == 1, mix(seed, 0x70000u + n * 2u + (uint32_t)side));
            left.swap(rest);
        }
    }
}

} // namespace pm
