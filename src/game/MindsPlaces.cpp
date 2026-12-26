#include "MindsPlaces.h"
#include "CityFleet.h"
#include "FolkBody.h"
#include "FolkPlan.h"
#include "../world/NySubway.h"
#include "../world/NyRelief.h"
#include "../world/StandTops.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace pm {
using folk::mix;
using folk::unit;
namespace {
constexpr size_t kHash = 2048;
size_t cellOf(int x, int z) { return (size_t)(((uint32_t)x * 73856093u ^ (uint32_t)z * 19349663u) & (kHash - 1)); }
int at32(float v) { return (int)std::floor(v / 32.0f); }

MindPlace placeOf(ShopKind k) {
    switch (k) {
    case ShopKind::Diner: case ShopKind::Pizza: case ShopKind::Coffee: case ShopKind::Bakery: return MindPlace::Eatery;
    case ShopKind::Bar: return MindPlace::Bar;
    default: return MindPlace::Shop;
    }
}
// What a hall is to somebody in the street, and when it lets them in.
bool hallAs(FolkHall h, const char* name, MindPlace& p, float& from, float& to) {
    from = 7.0f; to = 22.0f;
    if (std::strstr(name, "chool") || std::strstr(name, "Classroom")) { p = MindPlace::School; from = 7.5f; to = 17.0f; return true; }
    switch (h) {
    case FolkHall::Terminal: p = MindPlace::Hall; from = to = 0.0f; return true;
    case FolkHall::Lobby: case FolkHall::Office: p = MindPlace::Office; from = 6.5f; to = 21.0f; return true;
    case FolkHall::Library: case FolkHall::Museum: p = MindPlace::Hall; from = 9.0f; to = 19.0f; return true;
    case FolkHall::Church: p = MindPlace::Church; from = 6.5f; to = 21.0f; return true;
    case FolkHall::Court: p = MindPlace::Office; from = 8.0f; to = 18.0f; return true;
    case FolkHall::Market: p = MindPlace::Shop; from = 7.0f; to = 20.0f; return true;
    case FolkHall::Eatery: case FolkHall::Lounge: p = MindPlace::Eatery; from = 7.0f; to = 23.0f; return true;
    case FolkHall::Bar: p = MindPlace::Bar; from = 16.0f; to = 3.0f; return true;
    case FolkHall::Shop: case FolkHall::Gym: p = MindPlace::Hall; from = 7.0f; to = 22.0f; return true;
    default: return false;
    }
}
} // namespace

const char* mindPlaceName(MindPlace p) {
    static const char* const kNames[kMindPlaces] = { "house", "office", "works", "shop", "eatery", "bar", "school", "hall", "church", "stairs", "stop", "bench", "stall", "window", "nook", "sight" };
    return kNames[(int)p];
}

bool MindsPlaces::tie(MindSpot& s, float within) const {
    if (NyRelief::raised(s.at, 3.0f)) return false;      // relief: not ready for a slope
    s.on = m_net->locate(s.at, within);
    return s.on.good() && m_net->pieceLong(m_net->piece(s.on.strip)) > 1000.0f;
}
// The steps before a door as they are built: the first that rises, and the one that is as
// high as the sill. A stoop is one block to stumble over; its four steps are drawn inside it.
void MindsPlaces::tread(MindSpot& s) const {
    const float way = dot(s.in - s.at, s.face);
    float first = -1.0f, full = -1.0f, low = 0.0f, top = 0.0f;
    for (float a = 0.0f; a < way && full < 0.0f; a += 0.05f) {
        float up = 0.0f;
        const Vec3 p = s.at + s.face * a;
        m_net->boxesAt(p, [&](const MindsNet::Box& b) {
            if (p.x > b.x0 && p.x < b.x1 && p.z > b.z0 && p.z < b.z1 && b.y1 < s.high + 0.12f && b.y0 < s.high) up = std::max(up, b.y1);
            return true;
        });
        if (first < 0.0f && up > 0.06f) { first = a; low = up; }
        if (up > 0.85f * s.high) { full = a; top = up; }
    }
    if (first < 0.0f || full < 0.0f) return;
    if (top - low < 0.1f) { s.rise0 = std::max(first - 0.15f, 0.0f); s.rise1 = first + std::max(1.18f * s.high, 0.1f); return; }
    // The lowest steps are too low for the net to know them: back along the same slope.
    s.rise1 = full + 0.15f;
    s.rise0 = std::max(first + 0.15f - low * (full - first) / (top - low), 0.0f);
}

int MindsPlaces::put(MindSpot s) {
    if (mindDoor(s.kind) && s.high > 0.05f) tread(s);
    const int i = (int)m_all.size();
    m_of[(int)s.kind].push_back(i);
    m_cells[cellOf(at32(s.at.x), at32(s.at.z))].push_back(i);
    m_all.push_back(std::move(s));
    return i;
}
bool MindsPlaces::doorNear(const Vec3& p, float within) const {
    for (int dx = -1; dx <= 1; ++dx) for (int dz = -1; dz <= 1; ++dz)
        for (int i : m_cells[cellOf(at32(p.x) + dx, at32(p.z) + dz)]) if (mindDoor(at(i).kind) && lengthXZ(at(i).at - p) < within) return true;
    return false;
}

// One behind the other, along the pavement, where there is room.
void MindsPlaces::queue(MindSpot& s, const Vec3& along, int most) const {
    for (float e : { 1.0f, -1.0f }) {
        std::vector<Vec3> line;
        for (int i = 1; i <= most; ++i) {
            const Vec3 p = s.at + along * (e * (0.78f * (float)i + 0.02f)) - s.face * (0.10f * (float)(i % 2));
            if (!m_net->free(p, 0.26f) || !m_net->paved(p, 0.2f)) break;
            line.push_back(p);
        }
        if (line.size() > s.line.size()) s.line = line;
    }
}

// Walks every pavement along the houses and feels inwards. Whoever comes through has
// found a door, and the room it leads to is the one he then stands in.
void MindsPlaces::openings(const NyDetail& detail, uint32_t seed) {
    constexpr float kEach = 0.25f;
    const StandTops& tops = *m_net->tops();
    for (size_t i = 0; i < m_net->strips().size(); ++i) {
        const MindStrip& w = m_net->strip((int)i);
        if (w.kind != MindGround::Pavement || w.in == 0.0f) continue;
        const MindsNet::Paved& b = m_net->blocks()[(size_t)w.block];
        const Vec3 in = w.right * w.in;
        // From the building line, which is this far off the middle of the pavement.
        const Vec3 m = w.at(0.5f * w.long_);
        const float line = std::fabs(in.x) > 0.5f ? (in.x > 0 ? b.hx0 - m.x : m.x - b.hx1) : (in.z > 0 ? b.hz0 - m.z : m.z - b.hz1);
        struct Hit { int room; float s, deep, y, sill; };
        std::vector<Hit> hits;
        auto close = [&] {
            if (hits.empty()) return;
            const Hit h = hits[hits.size() / 2];
            const NyRoom& r = detail.rooms[(size_t)h.room];
            const size_t many = hits.size();
            hits.clear();
            if (many > 60) return;                             // a yard, an open hall: no door
            MindSpot s;
            s.face = in; s.high = h.y; s.room = true; s.name = r.name;
            s.at = w.at(h.s, w.in * std::max(line - 0.35f, 0.0f));
            // No further in than somebody who comes to buy goes, and never into a counter.
            float deep = h.deep;
            while (deep < h.deep + 1.6f && m_net->free(w.at(h.s, w.in * (line + deep + 0.3f)) + Vec3(0, h.y, 0), 0.3f)) deep += 0.2f;
            s.in = w.at(h.s, w.in * (line + deep)) + Vec3(0, h.y, 0);
            s.rise1 = 0.35f + h.deep; s.rise0 = std::max(0.0f, s.rise1 - 1.9f * h.y);
            s.seed = mix(seed, (uint32_t)(i * 4096u) + (uint32_t)(h.s * 4.0f));
            bool known = false;
            for (const NyPlace& p : detail.places) {
                if (p.use != NyUse::Shop || p.pos.x < r.lo.x || p.pos.x > r.hi.x || p.pos.z < r.lo.z || p.pos.z > r.hi.z || std::fabs(p.pos.y - h.y) > 1.5f) continue;
                const ShopHours o = shopHours(shopAt((ShopKind)p.id, p.name));
                s.kind = placeOf((ShopKind)p.id); s.shop = p.id; s.from = o.from; s.to = o.to; s.name = p.name;
                known = true;
                break;
            }
            if (!known && !hallAs(folkHallOf(r.name), r.name, s.kind, s.from, s.to)) return;
            if (doorNear(s.at, 2.2f) || !tie(s, 5.0f)) return;
            s.weight = s.kind == MindPlace::Hall ? 3.0f : 2.0f;             // real rooms before painted doors
            put(std::move(s));
        };
        for (float s = 1.0f; s < w.long_ - 1.0f; s += kEach) {
            Hit h{ -1, s, 0.0f, 0.0f, 0.0f };
            float y = 0.0f;
            for (float d = -0.4f; d < 9.0f; d += 0.2f) {
                const Vec3 p = w.at(s, w.in * (line + d)) + Vec3(0, y, 0);
                float top = 0.0f;
                if (tops.below(p.x, p.z, y + 0.36f, top) && top > y - 0.4f) y = std::max(top, 0.0f); else if (y > 0.0f) y = 0.0f;
                if (!m_net->free(Vec3(p.x, y + 0.02f, p.z), 0.24f) || tops.noGround(p.x, p.z, y)) break;
                for (size_t k = 0; k < detail.rooms.size() && h.room < 0; ++k) {
                    const NyRoom& r = detail.rooms[k];
                    if (r.home || p.x < r.lo.x + 0.9f * std::fabs(in.x) || p.x > r.hi.x - 0.9f * std::fabs(in.x) || p.z < r.lo.z + 0.9f * std::fabs(in.z) || p.z > r.hi.z - 0.9f * std::fabs(in.z) || y < r.lo.y - 0.5f || y > r.lo.y + 1.4f) continue;
                    h.room = (int)k; h.deep = d; h.y = y;
                }
                if (h.room >= 0) break;
            }
            if (h.room < 0 || (!hits.empty() && hits.back().room != h.room)) close();
            if (h.room >= 0) hits.push_back(h);
        }
        close();
    }
}

// The houses nobody has built rooms in: the door is painted, and it opens all the same.
void MindsPlaces::doors(const NewYork& city, const NyDetail&, uint32_t seed) {
    auto front = [&](const Vec3& wall, const Vec3& out, float off, NyZone zone, uint32_t s, bool avenue) {
        // `off`: from the wall to the building line.
        MindSpot d;
        d.face = out * -1.0f; d.seed = s;
        d.at = wall + out * std::max(off + 0.30f, 0.75f);
        d.in = wall - out * 0.75f;
        const float u = unit(s, 1);
        switch (zone) {
        case NyZone::Tower: case NyZone::Landmark: d.kind = MindPlace::Office; d.from = 6.5f; d.to = 21.5f; d.weight = 1.6f; break;
        case NyZone::Midrise: d.kind = u < 0.45f ? MindPlace::Office : u < 0.62f && avenue ? MindPlace::Shop : MindPlace::House; break;
        case NyZone::Loft: d.kind = u < 0.6f ? MindPlace::Works : MindPlace::House; break;
        case NyZone::Warehouse: case NyZone::Quay: d.kind = MindPlace::Works; break;
        case NyZone::Shops: d.kind = u < 0.62f ? MindPlace::Shop : u < 0.80f ? MindPlace::Eatery : u < 0.88f ? MindPlace::Bar : MindPlace::House; break;
        case NyZone::Tenement: case NyZone::Strip: d.kind = !avenue ? MindPlace::House : u < 0.32f ? MindPlace::Shop : u < 0.46f ? MindPlace::Eatery : u < 0.53f ? MindPlace::Bar : MindPlace::House; break;
        default: break;
        }
        switch (d.kind) {
        case MindPlace::Office: d.from = 6.5f; d.to = 21.5f; break;
        case MindPlace::Works:  d.from = 6.0f; d.to = 19.0f; break;
        case MindPlace::Shop:   d.from = 8.5f + (float)(s % 3u) * 0.5f; d.to = 19.0f + (float)(s % 5u) * 0.5f; break;
        case MindPlace::Eatery: d.from = 7.0f; d.to = 22.5f; break;
        case MindPlace::Bar:    d.from = 16.0f; d.to = 3.5f; break;
        default: break;
        }
        // Clear from the pavement to the leaf: no tree, no lamp, no parked cart. A stoop or a
        // porch is climbed.
        const float way = lengthXZ(d.at - wall);
        for (float q = 0.0f; q < way - 0.30f; q += 0.1f) {
            const Vec3 p = d.at + d.face * q;
            bool wall_ = false;
            float up = 0.0f;
            m_net->boxesAt(p, [&](const MindsNet::Box& b) {
                const float dx = std::max({ b.x0 - p.x, p.x - b.x1, 0.0f }), dz = std::max({ b.z0 - p.z, p.z - b.z1, 0.0f });
                if (dx * dx + dz * dz > 0.22f * 0.22f) return true;
                if (b.y1 > 1.35f && b.y0 < d.high + 1.8f) { wall_ = true; return false; }
                if (b.y1 < 1.35f && b.y0 < 0.3f) up = std::max(up, b.y1);
                return true;
            });
            if (wall_) return;
            if (up > d.high) { if (d.high == 0.0f) d.rise0 = std::max(q - 0.05f, 0.0f); d.high = up; d.rise1 = std::min(d.rise0 + 1.45f * up, way - 0.1f); }
        }
        if (d.high > 0.0f && d.rise0 < 0.2f && d.high > 0.5f) return;                 // steps right on the pavement: not to be had
        if (!m_net->free(d.at, 0.24f)) return;
        if (doorNear(d.at, 3.0f) || !tie(d, 4.5f)) return;
        put(std::move(d));
    };
    const std::vector<NyBlock>& west = city.blocks();
    for (size_t i = 0; i < west.size(); ++i) {
        const NyBlock& b = west[i];
        for (size_t k = 0; k < b.facades.size(); ++k) {
            const CityFacade& f = b.facades[k];
            if (f.upper || f.center.y - f.half.y > 0.5f) continue;
            const Vec3 wall(f.center.x + f.out.x * f.half.x, 0, f.center.z + f.out.z * f.half.z);
            const float off = f.out.x > 0.5f ? b.x1 - wall.x : f.out.x < -0.5f ? wall.x - b.x0 : f.out.z > 0.5f ? b.z1 - wall.z : wall.z - b.z0;
            if (off > 7.0f || off < -0.5f) continue;
            NyZone zone = b.zone;
            if (f.kind == CityFacade::Brownstone && zone == NyZone::Brownstone && off < 1.5f) zone = NyZone::Tenement;       // the ends of such a block
            front(wall, f.out, off, zone, mix(seed, (uint32_t)(i * 512u + k)), std::fabs(f.out.x) > 0.5f);
        }
    }
    for (const KingsHouse& h : city.kingsHouses()) {
        const bool ew = std::fabs(h.out.x) > 0.5f;
        Vec3 wall(h.out.x > 0.5f ? h.at.x1 : h.out.x < -0.5f ? h.at.x0 : 0.5f * (h.at.x0 + h.at.x1), 0, h.out.z > 0.5f ? h.at.z1 : h.out.z < -0.5f ? h.at.z0 : 0.5f * (h.at.z0 + h.at.z1));
        if (h.kind == NyZone::Shops && (h.look & 2)) {
            const float half = 0.5f * (ew ? h.at.z1 - h.at.z0 : h.at.x1 - h.at.x0) - 0.12f;
            wall += cross(Vec3(0, 1, 0), h.out) * (0.55f * half);
        }
        front(wall, h.out, h.front, h.kind, mix(seed, 0x90000u + (uint32_t)h.look * 31u + (uint32_t)(h.at.x0 * 3 + h.at.z0 * 7)), ew);
    }
}

void MindsPlaces::street(const NewYork& city, const CityFleet* fleet, uint32_t seed) {
    static const std::vector<nysub::Stair> stairs = nysub::stairs();
    for (const nysub::Stair& q : stairs) {
        MindSpot s;
        s.kind = MindPlace::Stairs; s.face = q.down; s.at = q.mouth; s.seed = mix(seed, 0xA000u + (uint32_t)m_all.size());
        s.name = nysub::kStation[q.station].name;
        s.in = q.mouth + q.down * (1.0f + 0.72f * nysub::kFlight);
        s.in.y = nysub::kHallY * 0.72f;
        s.rise0 = 0.95f; s.rise1 = 0.95f + nysub::kFlight; s.high = nysub::kHallY; s.weight = 3.0f; s.room = true;
        if (tie(s, 5.0f)) put(std::move(s));
    }
    if (fleet)
        for (size_t l = 0; l < fleet->lines().size(); ++l)
            for (const BusStop& b : fleet->lines()[l].stops) {
                const Vec3 fwd(std::sin(b.yaw), 0, std::cos(b.yaw)), right(fwd.z, 0, -fwd.x);
                // Off the lane to the right as far as the kerb, and one pace more.
                Vec3 p = b.at + fwd * 1.6f;
                p.y = 0;
                for (int k = 0; k < 40 && !m_net->paved(p, 0.55f); ++k) p += right * 0.2f;
                MindSpot s;
                s.kind = MindPlace::Stop; s.face = right * -1.0f; s.name = b.name; s.owner = (int)l; s.seed = mix(seed, 0xB000u + (uint32_t)m_all.size()); s.weight = 2.0f;
                bool found = false;
                for (float o : { 0.0f, 0.8f, -0.8f, 1.6f, -1.6f, 2.4f }) if (!found && m_net->free(p + fwd * o, 0.3f)) { s.at = p + fwd * o; found = true; }
                if (!found || !tie(s, 5.0f)) continue;
                s.in = b.at;
                // They stand along the kerb, not in the way of those who walk.
                for (int k = 1; k < 14; ++k) {
                    const Vec3 q = s.at - fwd * (0.85f * (float)((k + 1) / 2) * (k % 2 ? 1.0f : -1.0f)) + right * (0.35f * unit(s.seed, 20u + (uint32_t)k));
                    if (m_net->free(q, 0.28f) && m_net->paved(q, 0.3f)) s.line.push_back(q);
                }
                put(std::move(s));
            }
    for (const auto* all : { &city.blocks(), &city.kings() })
        for (const NyBlock& b : *all)
            for (const CityFixture& f : b.fixtures) {
                if (f.kind == FixtureKind::Bench) {
                    const Vec3 r(f.out.z, 0, -f.out.x);
                    for (float o : { -0.72f, 0.0f, 0.72f }) {
                        MindSpot s;
                        s.kind = MindPlace::Bench; s.in = f.base + r * o + f.out * 0.02f; s.in.y = 0; s.at = f.base + r * o + f.out * 0.72f; s.at.y = 0; s.face = f.out;
                        s.seed = mix(seed, 0xC000u + (uint32_t)m_all.size());
                        if (m_net->free(s.at, 0.24f) && tie(s, 5.0f)) put(std::move(s));
                    }
                } else if (f.kind == FixtureKind::Newsstand || f.kind == FixtureKind::Cart) {
                    // One buys on the side of the houses. Whichever way the thing is turned, that is where the pavement is.
                    MindSpot s;
                    const bool news = f.kind == FixtureKind::Newsstand;
                    s.kind = MindPlace::Stall; s.name = news ? "newsstand" : "cart"; s.shop = news ? 1 : 0; s.seed = mix(seed, 0xD000u + (uint32_t)m_all.size());
                    s.from = 6.5f; s.to = 20.5f; s.weight = 2.0f;
                    for (float e : { 1.0f, -1.0f }) {
                        s.at = f.base + f.out * (e * (news ? 1.30f : 1.10f)); s.at.y = 0; s.face = f.out * -e;
                        if (m_net->free(s.at, 0.26f) && m_net->paved(s.at, 0.4f) && tie(s, 3.0f)) { queue(s, Vec3(f.out.z, 0, -f.out.x), 6); put(std::move(s)); break; }
                    }
                }
            }
}

// A thing is looked at from over the street, or from as far as one has to go to see its top.
void MindsPlaces::sights(const NewYork& city, uint32_t seed) {
    struct Thing { Vec3 mid; std::string name; float far_; };
    std::vector<Thing> things;
    static const char* const kSite[(int)NySite::Count] = { "the Vandermeer tower", "Harlan Terminal", "the Library", "the Castellane", "Thorne Plaza", "St Aldric's", "the Wedge", "Ashgrove Museum", "the Court House", "Tannery Market" };
    for (int i = 0; i < (int)NySite::Count; ++i) { const NyBlock& b = city.site((NySite)i); things.push_back({ b.centre(), kSite[i], 0.5f * lengthXZ(Vec3(b.x1 - b.x0, 0, b.z1 - b.z0)) + 34.0f }); }
    for (const NyLabel& l : city.labels()) if (l.rank >= 1 && l.text && l.pos.y < 40.0f) {
        bool capitals = true;
        for (const char* c = l.text; *c; ++c) capitals &= !(*c >= 'a' && *c <= 'z');
        if (!capitals) things.push_back({ Vec3(l.pos.x, 0, l.pos.z), l.text, 70.0f });
    }
    for (size_t t = 0; t < things.size(); ++t) {
        int have = 0;
        for (size_t i = 0; i < m_net->strips().size() && have < 14; ++i) {
            const MindStrip& w = m_net->strip((int)i);
            if (w.kind == MindGround::Crossing || w.kind == MindGround::Joint || w.long_ < 12.0f) continue;
            if (lengthXZ(things[t].mid - w.at(0.5f * w.long_)) > things[t].far_ + 0.5f * w.long_) continue;
            for (int k = 0; k < 3 && have < 14; ++k) {
                const uint32_t s = mix(seed, (uint32_t)(0xE0000u + t * 8192u + i * 4u + (size_t)k));
                const float at = w.long_ * unit(s, 1);
                const MindRoom r = w.roomAt(at);
                if (r.left + r.right < 1.6f) continue;
                const Vec3 e = things[t].mid - w.at(at);
                const float d = lengthXZ(e);
                if (d < 14.0f || d > things[t].far_) continue;
                MindSpot o;
                o.kind = MindPlace::Sight; o.face = e / d; o.name = things[t].name; o.seed = s; o.owner = (int)t;
                // By the edge that is further from the thing, out of everybody's way.
                o.at = w.at(at, dot(e, w.right) > 0 ? -r.left + 0.1f : r.right - 0.1f);
                o.on.strip = (int)i; o.on.s = at; o.on.side = dot(o.at - w.at(at), w.right);
                if (m_net->pieceLong(m_net->piece((int)i)) < 1000.0f || !m_net->free(o.at, 0.26f)) continue;
                put(std::move(o));
                ++have;
            }
        }
    }
}

// What a door brings with it: a window to look into, a wall to lean on beside it.
void MindsPlaces::beside(uint32_t seed) {
    const size_t n = m_all.size();
    for (size_t i = 0; i < n; ++i) {
        const MindSpot d = m_all[i];
        if (!mindDoor(d.kind)) continue;
        const Vec3 r(d.face.z, 0, -d.face.x);
        const uint32_t s = mix(seed, 0xF0000u + (uint32_t)i);
        for (float e : { -1.0f, 1.0f }) {
            const bool shows = d.kind == MindPlace::Shop || (d.kind == MindPlace::Eatery && unit(s, 3) < 0.4f);
            for (float o : { 1.35f, 2.0f, 2.8f }) {
                // On from the pavement to the wall, as far as there is room.
                Vec3 p = d.at + r * (e * o);
                if (!m_net->free(p, 0.26f)) continue;
                float in = 0.0f;
                while (in < 2.6f && m_net->free(p + d.face * (in + 0.06f), 0.24f)) in += 0.06f;
                if (in >= 2.6f) continue;
                MindSpot q;
                q.owner = (int)i; q.seed = mix(s, (uint32_t)(o * 10.0f + e)); q.from = q.to = 0.0f; q.name = d.name;
                if (shows) { q.kind = MindPlace::Window; q.at = p + d.face * std::max(in - 0.42f, 0.0f); q.face = d.face; q.from = d.from; q.to = d.to; }
                else { q.kind = MindPlace::Nook; q.at = p + d.face * in; q.face = d.face * -1.0f; }
                if (!tie(q, 4.0f)) continue;
                bool near2 = false;
                for (int k : m_cells[cellOf(at32(q.at.x), at32(q.at.z))]) near2 |= (at(k).kind == MindPlace::Window || at(k).kind == MindPlace::Nook) && lengthXZ(at(k).at - q.at) < 0.8f;
                if (!near2) { put(std::move(q)); break; }
            }
        }
    }
}

void MindsPlaces::build(const NewYork& city, const NyDetail& detail, const MindsNet& net, const CityFleet* fleet, uint32_t seed) {
    m_net = &net;
    m_all.clear();
    for (auto& o : m_of) o.clear();
    m_cells.assign(kHash, {});
    openings(detail, seed);
    doors(city, detail, seed);
    street(city, fleet, seed);
    sights(city, seed);
    beside(seed);
}

// ---- asked for ----------------------------------------------------------------------------
void MindsPlaces::around(const Vec3& p, float radius, std::vector<int>& out) const {
    out.clear();
    size_t seen[96];
    int n = 0;
    for (int x = at32(p.x - radius); x <= at32(p.x + radius); ++x) for (int z = at32(p.z - radius); z <= at32(p.z + radius); ++z) {
        const size_t c = cellOf(x, z);
        bool twice = false;
        for (int k = 0; k < n; ++k) twice |= seen[k] == c;
        if (twice) continue;
        if (n < 96) seen[n++] = c;
        for (int i : m_cells[c]) if (lengthXZ(at(i).at - p) < radius) out.push_back(i);
    }
}

int MindsPlaces::pick(MindPlace kind, const Vec3& p, float least, float most, float hour, uint32_t n, int piece) const {
    float all = 0.0f;
    int best = -1;
    // Everybody who fits gets a ticket for each of their worth; one ticket is drawn as they come by.
    for (int i : m_of[(int)kind]) {
        const MindSpot& s = at(i);
        const float d = lengthXZ(s.at - p);
        if (d < least || d > most || !s.open(hour) || (piece >= 0 && m_net->piece(s.on.strip) != piece)) continue;
        const float w = s.weight / (30.0f + d);
        all += w;
        if (unit(n, (uint32_t)i) * all < w) best = i;
    }
    return best;
}
int MindsPlaces::pickShop(int shop, const Vec3& p, float least, float most, float hour, uint32_t n) const {
    float all = 0.0f;
    int best = -1;
    for (MindPlace k : { MindPlace::Shop, MindPlace::Eatery, MindPlace::Bar })
        for (int i : m_of[(int)k]) {
            const MindSpot& s = at(i);
            const float d = lengthXZ(s.at - p);
            if (s.shop != shop || d < least || d > most || !s.open(hour)) continue;
            const float w = 1.0f / (30.0f + d);
            all += w;
            if (unit(n, (uint32_t)i) * all < w) best = i;
        }
    return best;
}
int MindsPlaces::nearest(MindPlace kind, const Vec3& p, float most, float hour) const {
    int best = -1;
    for (int i : m_of[(int)kind]) {
        const float d = lengthXZ(at(i).at - p);
        if (d < most && (hour < 0.0f || at(i).open(hour))) { most = d; best = i; }
    }
    return best;
}

} // namespace pm
