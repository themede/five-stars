// Reading the district, and granting wishes. See NySeasonsPlan.h.
#include "NySeasonsPlan.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace nyseason {

// =================================== the survey ===============================================
void Survey::wallsOf(const NyBlock& b, bool kings) {
    // The square blocks by hand have their own walls, made elsewhere, and hang their own things.
    if (b.zone == NyZone::Landmark || b.zone == NyZone::Park || b.zone == NyZone::Fair || b.zone == NyZone::Quay || b.zone == NyZone::Shore) return;
    for (const CityFacade& f : b.facades) {
        const Vec3 side = cross(Vec3(0, 1, 0), f.out);
        int bit = 1;
        for (const Vec3& n : { f.out, -f.out, side, -side }) {
            const bool there = (f.faces & bit) != 0;
            bit <<= 1;
            if (!there) continue;
            Wall w;
            const Vec3 right = cross(Vec3(0, 1, 0), n);
            w.out = n;
            w.yaw = std::atan2(n.x, n.z);
            w.half = std::fabs(dot(f.half, right));
            w.y0 = f.center.y - f.half.y;
            w.high = 2 * f.half.y;
            w.at = f.center + n * std::fabs(dot(f.half, n));
            w.at.y = w.y0;
            w.kind = f.kind; w.variant = std::abs(f.variant); w.zone = b.zone; w.kings = kings;
            w.front = dot(n, f.out) > .5f;
            w.upper = f.upper;
            w.seed = mix((uint32_t)(int)std::floor(w.at.x * 4), (uint32_t)(int)std::floor(w.at.z * 4) * 7u + (uint32_t)bit);
            const float line = n.x > .5f ? b.x1 - w.at.x : n.x < -.5f ? w.at.x - b.x0 : n.z > .5f ? b.z1 - w.at.z : w.at.z - b.z0;
            w.pave = n.x > .5f ? b.px1 - b.x1 : n.x < -.5f ? b.x0 - b.px0 : n.z > .5f ? b.pz1 - b.z1 : b.z0 - b.pz0;
            w.avenue = std::fabs(n.x) > .5f;
            w.gap = line;
            // The same arithmetic as facade() in CityRender.cpp.
            const bool tower = w.kind == CityFacade::Tower, campus = w.kind == CityFacade::Campus, brown = w.kind == CityFacade::Brownstone;
            w.base = w.upper ? 0.0f : tower ? 4.1f : campus ? 3.55f : 3.20f;
            const float pitch = tower ? 3.40f : campus ? 3.46f : 2.73f;
            w.floors = std::max(1, (int)std::round((w.high - w.base) / pitch));
            w.step = (w.high - w.base) / (float)w.floors;
            w.h = w.step * (tower ? .39f : .312f);
            const float sign = right.x + right.z, edge = tower ? .36f : .48f,
                        bay = tower                              ? 2.25f
                              : campus                           ? 2.50f
                              : !w.front && dot(n, f.out) > -.5f ? 2.82f
                                                                 : 2.08f;
            w.cols = std::max(2, (int)std::round((w.half - edge) * 2 / bay));
            w.dx = (w.half - edge) * 2 / (float)w.cols;
            w.w = tower ? w.dx * ((w.variant & 1) ? .43f : .376f) : std::min(w.dx * .335f, .57f + .044f * (float)(w.variant % 3));
            if (w.front && brown && f.detail && w.variant % 2 == 1) w.balcony = w.half * .42f * sign;
            if (w.front && !w.upper && !campus) {
                const float inner = tower ? 1.90f : 1.34f, span = w.half - edge - inner;
                for (float s : { -1.0f, 1.0f }) {
                    const bool shop = tower || w.variant % 4 == 2 || (w.variant % 3 == 1 && s * sign < 0);
                    if (shop && span > 1.2f) w.pane[w.panes++] = { s * (inner + span * .5f), span * .5f - .115f };
                }
            }
            w.dark = ny::underElevated(w.at.x + n.x * (line + w.pave + 3.0f), w.at.z + n.z * (line + w.pave + 3.0f));
            const bool behind = dot(n, f.out) < -.5f;
            if (behind) { w.rear = true; rears.push_back(w); }
            else if (line < 5.6f && w.pave > 1.5f) walls.push_back(w);
        }
        // The top, when nothing more stands on it.
        if (f.half.x > 2.6f && f.half.z > 4.0f)
            roofs.push_back({ f.center.x - f.half.x, f.center.z - f.half.z, f.center.x + f.half.x, f.center.z + f.half.z, f.center.y + f.half.y,
                              f.out, b.zone, mix((uint32_t)(int)(f.center.x * 8), (uint32_t)(int)(f.center.z * 8)) });
    }
}

void Survey::index() {
    auto add = [&](const std::vector<Wall>& all, int from) {
        for (size_t i = 0; i < all.size(); ++i) {
            const Wall& w = all[i];
            const int axis = std::fabs(w.out.x) > .5f ? 0 : 1;
            m_byPlane[key(axis ? w.at.z : w.at.x, axis)].push_back((int)i + from);
        }
    };
    add(walls, 0);
    add(rears, (int)walls.size());
}
const Wall* Survey::opposite(const Wall& w, float along, float high, float most) const {
    const int axis = std::fabs(w.out.x) > .5f ? 0 : 1;
    const Vec3 p = w.p(along, 0, 0);
    const float plane = axis ? p.z : p.x, dir = axis ? w.out.z : w.out.x, c = axis ? p.x : p.z;
    const Wall* best = nullptr;
    float near_ = most;
    for (int s = 0; s <= (int)(most / 8.0f) + 1; ++s) {
        const auto it = m_byPlane.find(key(plane + dir * 8.0f * (float)s, axis));
        if (it == m_byPlane.end()) continue;
        for (int i : it->second) {
            const Wall& o = i < (int)walls.size() ? walls[(size_t)i] : rears[(size_t)i - walls.size()];
            if (dot(o.out, w.out) > -.5f || o.rear != w.rear) continue;
            const float d = ((axis ? o.at.z : o.at.x) - plane) * dir, a = (axis ? o.at.x : o.at.z) - c;
            if (d < 3.0f || d > near_ || std::fabs(a) > o.half - .4f || o.y0 + o.high < high + .8f || o.y0 > high - .5f) continue;
            best = &o;
            near_ = d;
        }
    }
    return best;
}

void Survey::read(const NewYork& c, const NyDetail& detail) {
    city = &c;
    std::vector<std::pair<const NyBlock*, bool>> all;
    for (const NyBlock& b : c.blocks()) all.push_back({ &b, false });
    for (const NyBlock& b : c.kings()) all.push_back({ &b, true });
    std::unordered_map<int64_t, std::vector<int>> kerbAt;
    for (const auto& e : all) {
        const NyBlock& b = *e.first;
        wallsOf(b, e.second);
        if (b.zone == NyZone::Quay || b.zone == NyZone::Shore) continue;
        struct Edge { Vec3 from, along, in; float len, wide; };
        const float lx = b.px1 - b.px0, lz = b.pz1 - b.pz0;
        const Edge edges[4] = { { Vec3(b.px0, 0, b.pz1), Vec3(0, 0, -1), Vec3(1, 0, 0), lz, b.x0 - b.px0 },
                                { Vec3(b.px1, 0, b.pz0), Vec3(0, 0, 1), Vec3(-1, 0, 0), lz, b.px1 - b.x1 },
                                { Vec3(b.px0, 0, b.pz0), Vec3(1, 0, 0), Vec3(0, 0, 1), lx, b.z0 - b.pz0 },
                                { Vec3(b.px1, 0, b.pz1), Vec3(-1, 0, 0), Vec3(0, 0, -1), lx, b.pz1 - b.z1 } };
        for (int i = 0; i < 4; ++i) {
            const Edge& g = edges[i];
            if (g.wide < 1.5f || g.len < 20.0f) continue;
            // The rim of the island has no road behind it.
            const Vec3 road = g.from + g.along * (.5f * g.len) - g.in * 2.0f;
            if (!e.second && (road.x < -607 || road.x > 660 || road.z < -968 || road.z > 968)) continue;
            Kerb k;
            k.block = &b; k.from = g.from; k.along = g.along; k.in = g.in; k.len = g.len; k.wide = g.wide;
            k.avenue = i < 2; k.kings = e.second;
            k.dark = ny::underElevated(road.x - g.in.x * 2, road.z - g.in.z * 2);
            k.street = mix((uint32_t)(int)std::lround((i < 2 ? road.x - g.in.x * 4.0f : road.z - g.in.z * 3.0f) / 12.0f), i < 2 ? 1u : 2u);
            kerbs.push_back(k);
        }
    }
    // Only the kerbs of a block are asked, and they lie together.
    std::unordered_map<const NyBlock*, std::pair<size_t, size_t>> range;
    for (size_t i = 0; i < kerbs.size(); ++i) { auto& r = range[kerbs[i].block]; if (r.second == 0) r.first = i; r.second = i + 1; }
    auto near_ = [&](const Vec3& p, const NyBlock* b) {
        const auto it = range.find(b);
        int best = -1; float d = 3.2f;
        if (it != range.end()) for (size_t i = it->second.first; i < it->second.second; ++i) {
            const Kerb& k = kerbs[i];
            const float in = dot(p - k.from, k.in), al = dot(p - k.from, k.along);
            if (in > -.5f && in < d && al > -1 && al < k.len + 1) { d = in; best = (int)i; }
        }
        return best;
    };
    const auto kindOf = [](const NyTree& t) { return (int8_t)treeKindOf(seasonPaint((uint32_t)t.seed), t.height, t.radius, (uint32_t)t.seed); };
    for (const auto& e : all) {
        const NyBlock& b = *e.first;
        for (const CityLamp& l : b.lamps)
            if (l.pos.y > 3.0f && l.pos.y < 9.0f) posts.push_back({ Vec3(l.pos.x, 0, l.pos.z), l.pos.y, near_(l.pos, &b) });
        for (const NyTree& t : b.trees)
            trees.push_back({ t.pos, t.height, t.radius, mix((uint32_t)t.seed, 9), near_(t.pos, &b), b.zone == NyZone::Park, kindOf(t) });
    }
    for (const NyTree& t : detail.trees) trees.push_back({ t.pos, t.height, t.radius, mix((uint32_t)t.seed, 9), -1, true, kindOf(t) });
    for (const KingsHouse& h : c.kingsHouses()) {
        if (h.kind != NyZone::Frame) continue;
        Yard y;
        const Vec3 m(.5f * (h.at.x0 + h.at.x1), 0, .5f * (h.at.z0 + h.at.z1));
        const float deep = h.out.x != 0 ? h.at.x1 - h.at.x0 : h.at.z1 - h.at.z0;
        y.out = h.out; y.yaw = std::atan2(h.out.x, h.out.z);
        y.at = m + h.out * (.5f * deep);
        y.half = .5f * (h.out.x != 0 ? h.at.z1 - h.at.z0 : h.at.x1 - h.at.x0);
        y.front = h.front; y.high = h.high; y.porch = y.at + h.out * 2.3f; y.seed = mix((uint32_t)h.look, 77);
        yards.push_back(y);
    }
    index();
}

// =================================== the planner ================================================
bool seasonsMeet(SeasonSet a, SeasonSet b) {
    static const std::vector<bool> table = [] {
        std::vector<bool> t((size_t)(kSeasonSets * kSeasonSets), false);
        for (int d = 0; d < 365; ++d)
            for (int i = 0; i < kSeasonSets; ++i) if (seasonShare((SeasonSet)i, d) > 0)
                for (int j = 0; j < kSeasonSets; ++j) if (seasonShare((SeasonSet)j, d) > 0) t[(size_t)(i * kSeasonSets + j)] = true;
        return t;
    }();
    return table[(size_t)((int)a * kSeasonSets + (int)b)];
}

Space Planner::spaceOf(const SeasonPlace& p, const SeasonRoom& r) {
    Space s{ Vec3(1e9f, p.pos.y + r.y0, 1e9f), Vec3(-1e9f, p.pos.y + r.y1, -1e9f) };
    for (float x : { r.x0, r.x1 }) for (float z : { r.z0, r.z1 }) {
        const Vec3 q = p.p(x, 0, z);
        s.lo.x = std::min(s.lo.x, q.x); s.lo.z = std::min(s.lo.z, q.z);
        s.hi.x = std::max(s.hi.x, q.x); s.hi.z = std::max(s.hi.z, q.z);
    }
    return s;
}
void Planner::any(int take) { m_take.push_back(take); }
void Planner::ask(const SeasonPlace& p, uint32_t bars, int walk, const SeasonRoom* room) {
    const SeasonRoom r = room ? *room : seasonMake(p.item).room(p.size);
    Wish w;
    w.p = p; w.bars = bars; w.group = (int)m_take.size() - 1; w.hit = false; w.walks = walk != 0;
    w.room = spaceOf(p, r);
    if (walk) {
        SeasonRoom q = r;
        q.y0 = .1f; q.y1 = 2.0f;
        if (walk > 0) { q.z0 = r.z1; q.z1 = r.z1 + 1.6f; } else { q.z1 = r.z0; q.z0 = r.z0 - 1.6f; }
        w.way = spaceOf(p, q);
    } else w.way = { Vec3(0, 0, 0), Vec3(-1, -1, -1) };
    if (m_city.decks().ceiling(p.pos.x, p.pos.z, p.pos.y + .5f) < w.room.hi.y + .3f) return;
    if (ny::underElevated(p.pos.x, p.pos.z) && w.room.hi.y > 4.0f) return;
    const int i = (int)m_wishes.size();
    m_wishes.push_back(w);
    const Vec3 lo = w.walks ? minV(w.room.lo, w.way.lo) : w.room.lo, hi = w.walks ? maxV(w.room.hi, w.way.hi) : w.room.hi;
    for (float x = std::floor(lo.x / 6.0f) * 6.0f; x <= hi.x; x += 6.0f)
        for (float z = std::floor(lo.z / 6.0f) * 6.0f; z <= hi.z; z += 6.0f) m_grid[cell(x + 1, z + 1)].push_back(i);
}
void Planner::bar(const Space& s, uint32_t kind) { m_bars.push_back({ s, kind }); }

void Planner::hold(const Vec3& lo, const Vec3& hi, uint32_t kind) {
    constexpr float e = .045f;                                   // touching is not standing in
    auto in = [&](const Space& s) {
        return lo.x < s.hi.x - e && hi.x > s.lo.x + e && lo.y < s.hi.y - e && hi.y > s.lo.y + e && lo.z < s.hi.z - e && hi.z > s.lo.z + e;
    };
    const int x0 = (int)std::floor(lo.x / 6.0f), x1 = (int)std::floor(hi.x / 6.0f), z0 = (int)std::floor(lo.z / 6.0f),
              z1 = (int)std::floor(hi.z / 6.0f);
    for (int x = x0; x <= x1; ++x) for (int z = z0; z <= z1; ++z) {
        const auto it = m_grid.find(((int64_t)x << 32) ^ (int64_t)(uint32_t)z);
        if (it == m_grid.end()) continue;
        for (int i : it->second) {
            Wish& w = m_wishes[(size_t)i];
            if (w.hit) continue;
            if ((w.bars & kind) && in(w.room)) w.hit = true;
            else if (w.walks && (BarWalk & kind) && in(w.way)) w.hit = true;
        }
    }
}
void Planner::holdParts(const NyDetail& d) {
    // Ten million triangles go by here once. Most stand where nobody asks for anything, so
    // a patch is let through whole when no cell under it has a wish that is still open.
    for (const NyPart& p : d.parts) {
        for (int k = 0; k < (int)NySkin::Count + 2; ++k) {
            const SimpleMeshData& m = k < (int)NySkin::Count ? p.skin[k] : k == (int)NySkin::Count ? p.glass : p.glow;
            int64_t last = INT64_MIN; const std::vector<int>* here = nullptr;
            for (size_t i = 0; i + 2 < m.idx.size(); i += 3) {
                const Vec3 &a = m.verts[m.idx[i]].pos, &b = m.verts[m.idx[i + 1]].pos, &c = m.verts[m.idx[i + 2]].pos;
                const float top = std::max(a.y, std::max(b.y, c.y));
                if (top < .055f) continue;                       // laid on the ground, not standing on it
                const float x0 = std::min(a.x, std::min(b.x, c.x)), x1 = std::max(a.x, std::max(b.x, c.x)), z0 = std::min(a.z, std::min(b.z, c.z)),
                            z1 = std::max(a.z, std::max(b.z, c.z));
                if (x1 - x0 < 6 && z1 - z0 < 6) {
                    const int64_t c0 = cell(x0, z0);
                    if (c0 == cell(x1, z1)) {
                        if (c0 != last) { last = c0; const auto it = m_grid.find(c0); here = it == m_grid.end() ? nullptr : &it->second; }
                        if (!here) continue;
                    }
                }
                hold(Vec3(x0, std::min(a.y, std::min(b.y, c.y)), z0), Vec3(x1, top, z1), BarPart);
            }
        }
    }
}

void Planner::grant(const Survey& s, const NyDetail& d, std::vector<SeasonPlace>& out) {
    for (const auto& b : m_bars) hold(b.first.lo, b.first.hi, b.second);
    for (const NyBlock* b : m_city.allBlocks()) {
        for (const NyBox& x : b->boxes) hold(x.center - x.half, x.center + x.half, BarBody);
        for (const CityFixture& f : b->fixtures) {
            float r = .35f, y = 1.0f;
            switch (f.kind) {
            case FixtureKind::Bench: r = 1.2f; break;
            case FixtureKind::Cafe: case FixtureKind::BikeRack: r = 1.3f; break;
            case FixtureKind::Cart: r = 1.4f; y = 2.4f; break;
            case FixtureKind::Newsstand: r = 1.7f; y = 2.7f; break;
            case FixtureKind::Subway: r = 2.4f; y = 2.6f; break;
            case FixtureKind::TreeBed: r = .7f; y = .5f; break;
            case FixtureKind::Signpost: y = 3.2f; break;
            case FixtureKind::Grate: case FixtureKind::Manhole: continue;
            default: break;
            }
            hold(f.base - Vec3(r, 0, r), f.base + Vec3(r, y, r), BarFixture);
        }
    }
    // Houses made elsewhere are hollow: walls of triangles round nothing. Their solids say where the nothing is.
    // Under a roof as wide as a hall nobody hangs a street's lights either: a station is not a square.
    for (const auto& b : d.solids)
        if (std::min(b.half.x, b.half.z) > .9f && b.half.y > .4f) {
            const Vec3 in(.10f, .06f, .10f);
            Vec3 lo = b.center - b.half + in;
            if (std::min(b.half.x, b.half.z) > 6.0f && lo.y > 3.0f) lo.y = .02f;
            hold(lo, b.center + b.half - in, BarBody);
        }
    for (const Tree& t : s.trees) {
        hold(t.at - Vec3(.22f, 0, .22f), t.at + Vec3(.22f, t.high * .45f, .22f), BarTree);
        const float r = t.wide * .82f;
        hold(t.at + Vec3(-r, t.high * .45f, -r), t.at + Vec3(r, t.high, r), BarTree);
    }
    for (const Post& p : s.posts) hold(p.at - Vec3(.2f, 0, .2f), p.at + Vec3(.2f, p.high + .25f, .2f), BarPost);
    for (const Parked& c : s.cars) {
        const bool x = std::fabs(std::sin(c.yaw)) > .5f;
        const Vec3 h(x ? c.halfLong : c.halfWide, 0, x ? c.halfWide : c.halfLong);
        hold(c.at - h, c.at + h + Vec3(0, c.high, 0), BarCar);
    }
    // Before every door there is a way out, as wide as the door and longer than the stoop.
    for (const Wall& w : s.walls) if (w.front && !w.upper) {
        const float a = w.kind == CityFacade::Tower ? 1.5f : w.kind == CityFacade::Campus ? 2.2f : 1.18f, z = std::max(w.gap + 1.0f, 2.9f);
        const Vec3 p = w.p(-a, 0, 0), q = w.p(a, 2.2f, z);
        hold(minV(p, q), maxV(p, q), BarDoor);
    }
    for (const Yard& y : s.yards) {
        const Vec3 r(y.out.z, 0, -y.out.x), p = y.at - r * .85f, q = y.at + r * .85f + y.out * (y.front + 1.0f) + Vec3(0, 2.2f, 0);
        hold(minV(p, q), maxV(p, q), BarDoor);
    }
    // Shops made elsewhere have their doors somewhere in their front.
    for (const NyShopLot& l : m_city.shopLots()) {
        const Vec3 lo(l.at.x0, 0, l.at.z0), hi(l.at.x1, 2.4f, l.at.z1);
        hold(lo + minV(l.out * 1.5f, Vec3(0, 0, 0)), hi + maxV(l.out * 1.5f, Vec3(0, 0, 0)), BarDoor);
    }
    for (const NyPlace& p : d.places) hold(p.pos - Vec3(.7f, 0, .7f), p.pos + Vec3(.7f, 2, .7f), BarDoor);
    for (const NyRect& r : d.cuts) hold(Vec3(r.x0 - .7f, 0, r.z0 - .7f), Vec3(r.x1 + .7f, 3, r.z1 + .7f), BarCut);
    // The corners belong to people who wait to cross, and to those who see round them.
    for (const Kerb& k : s.kerbs)
        for (float e : { 0.0f, k.len }) {
            const float a = e > 0 ? k.len - 4.4f : 0.0f;
            const Vec3 p = k.p(a, -.4f), q = k.p(a + 4.4f, k.wide + .2f, 2.6f);
            hold(minV(p, q), maxV(p, q), BarCorner);
        }
    // Roads, as the blocks leave them: whatever stands may not reach over a kerb.
    for (const Kerb& k : s.kerbs) { const Vec3 p = k.p(-3, -6.5f, .02f), q = k.p(k.len + 3, -.02f, 3); hold(minV(p, q), maxV(p, q), BarRoad); }
    holdParts(d);

    // Granting. Our own things meet each other here, but only those that hang on the same day.
    std::unordered_map<int64_t, std::vector<int>> grid;
    std::vector<Own> own;
    std::vector<int> left = m_take;
    auto meets = [](const Space& a, const Space& b) {
        return a.lo.x < b.hi.x - .03f && a.hi.x > b.lo.x + .03f && a.lo.y < b.hi.y - .03f && a.hi.y > b.lo.y + .03f && a.lo.z < b.hi.z - .03f &&
               a.hi.z > b.lo.z + .03f;
    };
    auto cells = [&](const Space& s_, auto&& f) {
        for (int x = (int)std::floor(s_.lo.x / 6); x <= (int)std::floor(s_.hi.x / 6); ++x)
            for (int z = (int)std::floor(s_.lo.z / 6); z <= (int)std::floor(s_.hi.z / 6); ++z) f(((int64_t)x << 32) ^ (int64_t)(uint32_t)z);
    };
    auto free_ = [&](const Space& s_, SeasonSet set, bool stands, bool way, bool lies = false) {
        bool ok = true;
        cells(s_, [&](int64_t c) {
            const auto it = grid.find(c);
            if (!ok || it == grid.end()) return;
            for (int i : it->second) {
                const Own& o = own[(size_t)i];
                if (lies && !o.stands) continue;                 // snow lies round whatever hangs or is wound there
                if (way ? o.way || !o.stands : o.way && !stands) continue;
                if (seasonsMeet(o.set, set) && meets(o.s, s_)) { ok = false; return; }
            }
        });
        return ok;
    };
    auto keep = [&](const Space& s_, SeasonSet set, bool way, bool stands) {
        const int i = (int)own.size();
        own.push_back({ s_, set, way, stands });
        cells(s_, [&](int64_t c) { grid[c].push_back(i); });
    };
    for (const Wish& w : m_wishes) {
        if (w.hit || left[(size_t)w.group] <= 0) continue;
        const SeasonMake& m = seasonMake(w.p.item);
        // Snow on a thing, and the lights of the great tree, lie on what is already there; so do
        // leaves under a tree, and nobody goes round them to put something down.
        const bool loose =
            m.layer == SeasonLayer::Cap || m.layer == SeasonLayer::Frost || w.p.item == SeasonItem::GreatLights || w.p.item == SeasonItem::NestBox ||
            w.p.item == SeasonItem::LeafCarpet || w.p.item == SeasonItem::CrownLeaves;
        if (loose) { --left[(size_t)w.group]; out.push_back(w.p); continue; }
        if (!free_(w.room, w.p.set, m.stands, false, m.layer == SeasonLayer::Ridge) || (w.walks && !free_(w.way, w.p.set, false, true))) continue;
        --left[(size_t)w.group];
        keep(w.room, w.p.set, false, m.stands);
        if (w.walks) keep(w.way, w.p.set, true, false);
        out.push_back(w.p);
    }
}

} // namespace nyseason
} // namespace pm
