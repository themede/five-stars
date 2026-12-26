// Where on the pavements a scene can be. Every side of every block is a strip of cells a
// quarter of a metre wide; whatever stands on it is painted in, from the boxes one walks into
// and from the drawn clutter that has none. A place is a stretch of the strip that is empty,
// has a flat wall, a kerb or a door at its back, and leaves a metre and a half to walk past.
// All of it is looked for on the flat plan; the last step sets the places on the hill.
#include "StreetScenesStage.h"
#include "../world/Roads.h"
#include "../world/NyRelief.h"
#include <algorithm>
#include <cmath>

namespace pm {
using namespace streetscene;
namespace {
constexpr float kCell = 0.25f, kWay = 1.5f, kCorner = 6.0f;
constexpr float kSill = 0.12f;                     // relief: a door further from the pavement than this is no door

// relief: the level of the wall behind a place of the plan, over the pavement before it.
float houseOver(const SceneSite& q) {
    const Vec3 in = q.at - q.fwd() * 0.3f;
    return NyRelief::datum(Vec3(in.x, 1.5f, in.z)) - Land::streetAt(q.at.x, q.at.z);
}

struct Strip {
    Vec3  at;                                      // on the kerb line, in the middle
    float yaw = 0, len = 0, wide = 0;              // local z: from the kerb to the houses
    int   nu = 0, nv = 0;
    const NyBlock* block = nullptr;
    bool  avenue = false, kings = false;
    std::vector<uint8_t> hit;                      // nu * nv
    std::vector<float> face, top;                  // of every column: where the wall is, how high. 1e9: none
    std::vector<float> doors;                      // u of the middle of a front door
    Vec3 f() const { return Vec3(std::sin(yaw), 0, std::cos(yaw)); }
    Vec3 r() const { return Vec3(std::cos(yaw), 0, -std::sin(yaw)); }
    void local(const Vec3& w, float& u, float& v) const { const Vec3 d = w - at; u = dot(d, r()) + .5f * len; v = dot(d, f()); }
    void mark(float u0, float u1, float v0, float v1) {
        const int a = std::max(0, (int)std::floor(u0 / kCell + .05f)), b = std::min(nu - 1, (int)std::floor(u1 / kCell - .05f));
        const int c = std::max(0, (int)std::floor(v0 / kCell + .05f)), d = std::min(nv - 1, (int)std::floor(v1 / kCell - .05f));
        for (int i = a; i <= b; ++i) for (int k = c; k <= d; ++k) hit[(size_t)(i * nv + k)] = 1;
    }
    bool clear(float u0, float u1, float v0, float v1) const {
        const int a = (int)std::floor(u0 / kCell + .05f), b = (int)std::floor(u1 / kCell - .05f), c = std::max(0, (int)std::floor(v0 / kCell + .05f)), d = (int)std::floor(v1 / kCell - .05f);
        if (a < 0 || b >= nu || d >= nv) return false;
        for (int i = a; i <= b; ++i) for (int k = c; k <= d; ++k) if (hit[(size_t)(i * nv + k)]) return false;
        return true;
    }
};

void paintSolids(Strip& s, const std::vector<NewYork::Solid>& all) {
    for (const NewYork::Solid& b : all) {
        const float bottom = b.center.y - b.half.y, top = b.center.y + b.half.y;
        if (top < .06f || bottom > 2.1f || b.deck) continue;
        float u, v;
        s.local(b.center, u, v);
        const bool turned = std::fabs(std::sin(s.yaw)) > .5f;
        const float hu = turned ? b.half.z : b.half.x, hv = turned ? b.half.x : b.half.z;
        if (u + hu < 0 || u - hu > s.len || v + hv < 0 || v - hv > s.wide + .6f) continue;
        s.mark(u - hu, u + hu, v - hv, v + hv);
        if (top < 2.6f || v - hv < s.wide - 1.6f || bottom > .6f) continue;       // too low or too far out for the wall of a house
        const int a = std::max(0, (int)std::floor((u - hu) / kCell + .3f)), e = std::min(s.nu - 1, (int)std::floor((u + hu) / kCell - .3f));
        for (int i = a; i <= e; ++i) {
            if (v - hv < s.face[(size_t)i] - .02f) { s.face[(size_t)i] = v - hv; s.top[(size_t)i] = top; }
            else if (v - hv < s.face[(size_t)i] + .12f) s.top[(size_t)i] = std::max(s.top[(size_t)i], top);
        }
    }
    // The floors above often stand on the ground floor as a box of their own.
    for (const NewYork::Solid& b : all) {
        if (b.center.y - b.half.y < .6f || b.center.y - b.half.y > 8.0f || b.deck) continue;
        float u, v;
        s.local(b.center, u, v);
        const bool turned = std::fabs(std::sin(s.yaw)) > .5f;
        const float hu = turned ? b.half.z : b.half.x, hv = turned ? b.half.x : b.half.z;
        for (int i = std::max(0, (int)((u - hu) / kCell)); i <= std::min(s.nu - 1, (int)((u + hu) / kCell)); ++i)
            if (std::fabs(v - hv - s.face[(size_t)i]) < .15f && b.center.y - b.half.y < s.top[(size_t)i] + .3f) s.top[(size_t)i] = std::max(s.top[(size_t)i], b.center.y + b.half.y);
    }
}

// Which squares of 16 m touch which strips: ten million triangles want a quick no.
struct Squares {
    static constexpr float kSize = 16.0f;
    int x0 = 0, z0 = 0, nx = 0, nz = 0;
    std::vector<std::vector<int>> in;
    explicit Squares(const std::vector<Strip>& all) {
        float ax = 1e9f, az = 1e9f, bx = -1e9f, bz = -1e9f;
        for (const Strip& s : all) { ax = std::min(ax, s.block->px0); az = std::min(az, s.block->pz0); bx = std::max(bx, s.block->px1); bz = std::max(bz, s.block->pz1); }
        x0 = (int)std::floor(ax / kSize); z0 = (int)std::floor(az / kSize);
        nx = (int)std::floor(bx / kSize) - x0 + 1; nz = (int)std::floor(bz / kSize) - z0 + 1;
        in.resize((size_t)(nx * nz));
        for (size_t i = 0; i < all.size(); ++i) {
            const Strip& s = all[i];
            const Vec3 a = s.at - s.r() * (.5f * s.len), b = s.at + s.r() * (.5f * s.len) + s.f() * s.wide;
            for (int x = (int)std::floor(std::min(a.x, b.x) / kSize); x <= (int)std::floor(std::max(a.x, b.x) / kSize); ++x)
                for (int z = (int)std::floor(std::min(a.z, b.z) / kSize); z <= (int)std::floor(std::max(a.z, b.z) / kSize); ++z) in[(size_t)((x - x0) * nz + z - z0)].push_back((int)i);
        }
    }
    const std::vector<int>* at(const Vec3& p) const {
        const int x = (int)std::floor(p.x / kSize) - x0, z = (int)std::floor(p.z / kSize) - z0;
        if (x < 0 || z < 0 || x >= nx || z >= nz) return nullptr;
        const std::vector<int>& v = in[(size_t)(x * nz + z)];
        return v.empty() ? nullptr : &v;
    }
};

void paintDetail(std::vector<Strip>& strips, const NyDetail& d) {
    const Squares squares(strips);
    auto dot_ = [&](const Vec3& p) {
        if (p.y < .15f || p.y > 2.0f) return;
        const std::vector<int>* in = squares.at(p);
        if (!in) return;
        for (int i : *in) {
            Strip& s = strips[(size_t)i];
            float u, v;
            s.local(p, u, v);
            if (u <= 0 || v <= 0 || u >= s.len || v >= s.wide) continue;
            s.hit[(size_t)((int)(u / kCell) * s.nv + std::min((int)(v / kCell), s.nv - 1))] = 1;
        }
    };
    auto mesh = [&](const SimpleMeshData& m) {
        for (size_t i = 0; i + 2 < m.idx.size(); i += 3) {
            const Vec3 p[3] = { m.verts[m.idx[i]].pos, m.verts[m.idx[i + 1]].pos, m.verts[m.idx[i + 2]].pos };
            if (std::max({ p[0].y, p[1].y, p[2].y }) < .15f || std::min({ p[0].y, p[1].y, p[2].y }) > 2.0f) continue;
            for (int k = 0; k < 3; ++k) {                         // along its edges: a table top is two big triangles
                const Vec3 a = p[k], e = p[(k + 1) % 3] - a;
                const int n = std::min(200, 1 + (int)(length(e) / (.8f * kCell)));
                for (int j = 0; j < n; ++j) dot_(a + e * ((float)j / (float)n));
            }
        }
    };
    for (const NyPart& p : d.parts) {
        Vec3 lo, hi;
        p.bounds(lo, hi);
        if (hi.y < .15f || lo.y > 2.0f) continue;
        for (const SimpleMeshData& m : p.skin) mesh(m);
        mesh(p.glass); mesh(p.paint);
    }
}

int tasteOf(const Strip& s) {
    switch (s.block->zone) {
    case NyZone::Tower: case NyZone::Midrise: case NyZone::Landmark: return 0;
    case NyZone::Tenement: return s.kings ? 4 : 1;
    case NyZone::Brownstone: return 2;
    case NyZone::Warehouse: case NyZone::Loft: case NyZone::Quay: return 3;
    default: return 4;
    }
}
float busyOf(const Strip& s) {
    const int t = tasteOf(s);
    const float zone[5] = { 1.15f, 1.0f, .72f, .68f, .85f };
    return zone[t] * (s.avenue ? 1.0f : .74f) * (s.block->zone == NyZone::Shops ? 1.15f : 1.0f);
}
}

void StreetScenes::init(const NewYork& city, const RoadNet&, const NyDetail* detail, uint32_t seed) {
    m_seed = seed; m_sites.clear(); m_shows.clear(); m_rest.clear(); m_cells.assign(1024, {}); m_fresh = true;
    std::vector<Strip> strips;
    const size_t first = city.blocks().size();
    size_t number = 0;
    for (const NyBlock* b : city.allBlocks()) {
        const bool kings = number++ >= first;
        if (b->zone == NyZone::Park || b->zone == NyZone::Strip || b->zone == NyZone::Shore || b->zone == NyZone::Fair) continue;
        const float cx = .5f * (b->px0 + b->px1), cz = .5f * (b->pz0 + b->pz1), lx = b->px1 - b->px0, lz = b->pz1 - b->pz0;
        const struct { Vec3 at; float yaw, len, wide; bool ave; } sides[4] = {
            { Vec3(cx, 0, b->pz0), 0.0f, lx, b->z0 - b->pz0, false }, { Vec3(cx, 0, b->pz1), PI, lx, b->pz1 - b->z1, false },
            { Vec3(b->px0, 0, cz), HALF_PI, lz, b->x0 - b->px0, true }, { Vec3(b->px1, 0, cz), -HALF_PI, lz, b->px1 - b->x1, true } };
        std::vector<NewYork::Solid> solids;
        for (const auto& q : sides) {
            if (q.len < 24.0f || q.wide < 3.2f) continue;
            if (solids.empty()) city.solidsNear(b->centre(), .5f * std::sqrt(lx * lx + lz * lz) + 8.0f, solids);
            Strip s;
            s.at = q.at; s.yaw = q.yaw; s.len = q.len; s.wide = q.wide; s.block = b; s.avenue = q.ave; s.kings = kings;
            s.nu = (int)(q.len / kCell) + 1; s.nv = (int)(q.wide / kCell);
            s.hit.assign((size_t)(s.nu * s.nv), 0); s.face.assign((size_t)s.nu, 1e9f); s.top.assign((size_t)s.nu, 0.0f);
            paintSolids(s, solids);
            auto post = [&](const Vec3& p, float r) { float u, v; s.local(p, u, v); if (v > -.3f && v < s.wide) s.mark(u - r, u + r, v - r, v + r); };
            for (const NyTree& t : b->trees) post(t.pos, .45f);
            for (const CityFixture& f : b->fixtures) if (f.kind != FixtureKind::WaterTower && f.kind != FixtureKind::Manhole) post(f.base, .45f);
            // A lamp hangs out from its post, and the post is nearer to the kerb.
            for (const CityLamp& l : b->lamps) { float u, v; s.local(l.pos, u, v); if (l.pos.y < 14 && v > -4.0f && v < s.wide) s.mark(u - .35f, u + .35f, 0.0f, std::max(v, .9f)); }
            if (detail) for (const NyTree& t : detail->trees) if (t.pos.y < 2.0f) post(t.pos, .45f);
            for (const NyRect& c : city.cuts()) { float u, v; s.local(Vec3(.5f * (c.x0 + c.x1), 0, .5f * (c.z0 + c.z1)), u, v); const bool turned = std::fabs(std::sin(s.yaw)) > .5f; const float a = .5f * (c.x1 - c.x0) + .3f, e = .5f * (c.z1 - c.z0) + .3f; const float hu = turned ? e : a, hv = turned ? a : e; if (u + hu > 0 && u - hu < s.len && v + hv > 0 && v - hv < s.wide) s.mark(u - hu, u + hu, v - hv, v + hv); }
            for (const CityFacade& f : b->facades) {
                if (f.upper || f.kind != CityFacade::Tower || dot(f.out, s.f()) > -.9f) continue;
                float u, v;
                s.local(f.center + f.out * (std::fabs(f.out.x) > .5f ? f.half.x : f.half.z), u, v);
                if (std::fabs(v - s.wide) < .4f && u > kCorner && u < s.len - kCorner) s.doors.push_back(u);
            }
            strips.push_back(std::move(s));
        }
    }
    if (detail) paintDetail(strips, *detail);

    for (size_t n = 0; n < strips.size(); ++n) {
        Strip& s = strips[n];
        uint32_t h = mix(seed, (uint32_t)n);
        const float busy = busyOf(s);
        const size_t from = m_sites.size();
        // The flat front over [u0, u1]: where it stands; 1e9 when it is none. A gap in it is a shop's door.
        auto front = [&](float u0, float u1, float& high) {
            float a = 1e9f, b = -1e9f; high = 1e9f;
            for (int i = (int)(u0 / kCell); i <= (int)(u1 / kCell); ++i) { if (i < 0 || i >= s.nu) return 1e9f; a = std::min(a, s.face[(size_t)i]); b = std::max(b, s.face[(size_t)i]); high = std::min(high, s.top[(size_t)i]); }
            return b - a > .10f ? 1e9f : a;
        };
        auto place = [&](float u, int anchor, float half) {
            SceneSite q;
            q.half = half; q.anchor = anchor;
            const Vec3 r = s.r(), f = s.f();
            if (anchor == SceneKerb) {
                float deep = 0.0f, high;
                for (float d = .75f; d <= 3.01f && s.clear(u - half, u + half, .10f, d + kWay); d += .25f) deep = d;
                if (deep < 1.0f) return false;
                q.at = s.at + r * (u - .5f * s.len); q.yaw = s.yaw; q.deep = deep;
                const float w = front(u - half, u + half, high);
                q.wall = w < 1e8f ? w : s.wide; q.high = 9.0f;
            } else {
                float high;
                const float w = front(u - half - .6f, u + half + .6f, high);
                if (w > 1e8f || w < 2.6f) return false;
                // Within a hand of the wall there are sills and boards; they do not count.
                float deep = 0.0f;
                for (float d = .75f; d <= 3.01f && d + kWay <= w + .01f && s.clear(u - half, u + half, w - d - kWay, w - .38f); d += .25f) deep = d;
                if (deep < 1.0f) return false;
                if (anchor == SceneWall) for (float d : s.doors) if (std::fabs(d - u) < half + 1.9f) return false;
                q.at = s.at + r * (u - .5f * s.len) + f * w; q.yaw = wrapPi(s.yaw + PI); q.deep = deep; q.wall = w; q.high = high;
            }
            if (NyRelief::on() && anchor == SceneDoor && std::fabs(houseOver(q)) > kSill) return false;
            q.taste = (uint8_t)tasteOf(s); q.busy = busy; q.seed = mix(h, (uint32_t)(u * 4.0f));
            m_sites.push_back(q);
            return true;
        };
        float u = kCorner + 7.0f * unit(h, 1), last = -99.0f;
        size_t door = 0;
        std::sort(s.doors.begin(), s.doors.end());
        while (u < s.len - kCorner) {
            const uint32_t k = mix(h, (uint32_t)(u * 4.0f) + 77u);
            bool put = false;
            while (door < s.doors.size() && s.doors[door] < u - 2.0f) ++door;
            // Every other front door has something going on at it.
            if (door < s.doors.size() && s.doors[door] < u + 6.0f && unit(k, 1) < .6f)
                for (float half : { 4.0f, 3.0f, 2.2f }) if (s.doors[door] - half > kCorner - 1.0f && s.doors[door] + half < s.len - kCorner + 1.0f && s.doors[door] - half > last && place(s.doors[door], SceneDoor, half)) { u = s.doors[door]; put = true; last = u + half; break; }
            const int one = unit(k, 2) < .52f ? SceneKerb : SceneWall, other = one ^ (SceneKerb | SceneWall);
            for (int a : { one, other }) if (!put)
                for (float half : { 4.5f, 3.5f, 2.5f, 1.7f }) if (u - half > last && u + half < s.len - kCorner + 1.0f && place(u, a, half)) { put = true; last = u + half; break; }
            u += put ? (15.0f + 10.0f * unit(k, 3)) / std::min(busy, 1.1f) : 1.0f;
        }
        // How far one can walk from each: to a corner, or to what stands in the way.
        for (size_t i = from; i < m_sites.size(); ++i) {
            const SceneSite& q = m_sites[i];
            float a, b, c, d;
            s.local(q.p(-q.half, 0, .3f), a, b); s.local(q.p(q.half, 0, q.deep), c, d);
            s.mark(std::min(a, c), std::max(a, c), std::min(b, d), std::max(b, d));
        }
        for (size_t i = from; i < m_sites.size(); ++i) {
            SceneSite& q = m_sites[i];
            q.lane = q.deep + .5f * kWay;
            for (int side = 0; side < 2; ++side) {
                const float e = side ? 1.0f : -1.0f;
                float x = q.half - .5f;
                for (; x < 48.0f; x += .5f) {
                    float a, b;
                    s.local(q.p(e * (x + .5f), 0, q.lane), a, b);
                    if (a < 2.0f || a > s.len - 2.0f || !s.clear(a - .25f, a + .25f, b - .38f, b + .38f)) break;
                }
                (side ? q.right : q.left) = x;
            }
        }
    }
    if (NyRelief::on()) for (SceneSite& q : m_sites) {
        bool hill = false;
        for (float x = -q.left - 1.0f; x < q.right + 2.0f && !hill; x += 1.0f) { const Vec3 a = q.p(x, 0, q.lane), b = q.p(x, 0, 0); hill = Land::streetAt(a.x, a.z) > 0.0f || Land::streetAt(b.x, b.z) > 0.0f; }
        if (!hill) continue;
        if (q.anchor != SceneKerb) q.house = houseOver(q);
        q.at.y = Land::streetAt(q.at.x, q.at.z);
        q.hill = true;
    }
    for (size_t i = 0; i < m_sites.size(); ++i) m_cells[((uint32_t)(int)std::floor(m_sites[i].at.x / 64.0f) * 73856093u ^ (uint32_t)(int)std::floor(m_sites[i].at.z / 64.0f) * 19349663u) & 1023u].push_back((int)i);
}

// ---- which scene, when ----------------------------------------------------------------------
bool StreetScenes::fits(const SceneSite& s, SceneKind k) {
    const SceneInfo& i = sceneInfo(k);
    if (!(i.anchor & s.anchor) || s.half * 2.0f < i.len - .01f || s.deep < i.deep - .01f) return false;
    if (k == SceneKind::Cradle) return s.high > 11.0f;
    if (k == SceneKind::AwningHuddle || k == SceneKind::ShutterUp || k == SceneKind::ShutterDown || k == SceneKind::SignLadder || k == SceneKind::ClubQueue) return s.high > 4.2f && std::fabs(s.house) <= kSill;
    return true;
}

std::vector<SceneKind> StreetScenes::billFor(const SceneSite& s, int day, float hour, float rain) const {
    std::vector<SceneKind> out;
    // Each place changes over at its own times, two and a half hours apart.
    const float shift = hour + 24.0f * (float)(day % 7) + 2.5f * unit(s.seed, 2);
    const uint32_t h = mix(s.seed, (uint32_t)(shift / 2.5f) + 97u * (uint32_t)(day / 7));
    const float awake = hour < 5.0f ? .25f : hour < 6.5f ? .55f : hour < 22.5f ? 1.0f : .65f;
    if (unit(h, 3) > awake * std::min(1.0f, .55f + .5f * s.busy)) return out;
    const int week = ((day % 7) + 7) % 7, date = ((day % 365) + 365) % 365;
    std::vector<std::pair<float, SceneKind>> all;
    for (int i = 0; i < kSceneKinds; ++i) {
        const SceneKind k = (SceneKind)i;
        const SceneInfo& a = sceneInfo(k);
        if (!(a.days >> week & 1) || !a.taste[s.taste] || !fits(s, k)) continue;
        // Not in the last quarter of an hour of its time: it would be packing up.
        const float till = a.to - .2f;
        if (!(a.from <= a.to ? hour >= a.from && hour < till : hour >= a.from || hour < till)) continue;
        if (!(a.yearFrom <= a.yearTo ? date >= a.yearFrom && date <= a.yearTo : date >= a.yearFrom || date <= a.yearTo)) continue;
        if (a.sky == SceneSky::Dry && rain > .12f) continue;
        if (a.sky == SceneSky::Rain && rain < .2f) continue;
        // Weighted, without replacement: the smaller -ln(u)/w comes first.
        all.push_back({ -std::log(std::max(unit(h, 100u + (uint32_t)i), 1e-6f)) / (a.weight * (float)a.taste[s.taste] * (a.len > 1.6f * s.half ? 1.3f : 1.0f)), k });
    }
    std::sort(all.begin(), all.end(), [](const auto& x, const auto& y) { return x.first < y.first; });
    for (const auto& a : all) out.push_back(a.second);
    return out;
}

} // namespace pm
