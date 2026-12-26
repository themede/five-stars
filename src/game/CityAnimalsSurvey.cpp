// Where the town has room for animals. Done once; everything here has been tried against
// the solids, so that nobody has to be got out of a wall afterwards.
#include "CityAnimals.h"
#include "../world/NySubway.h"
#include "../world/NyReliefOff.h"
#include "../world/NyPark.h"
#include "../world/NyHarbourKit.h"
#include "../world/Roads.h"
#include "FolkBody.h"
#include <algorithm>
#include <cmath>
#include <map>

namespace pm {
using nykit::heading;
using nykit::kUp;
using folk::mix;
using folk::unit;
using folk::both;

// Room to turn in: a ring high enough over people and low enough to be looked at, clear all
// round, with a clear way up to it from every place they stand.
bool CityAnimals::airOver(AnimalSite& s) const {
    auto clear = [&](const Vec3& a, const Vec3& b, float step = .6f) {
        const int n = std::max(1, (int)std::ceil(length(b - a) / step));
        for (int i = 0; i <= n; ++i) if (solid(lerp(a, b, (float)i / (float)n))) return false;
        return true;
    };
    for (float r : { 9.0f, 7.0f, 5.2f, 3.8f })
        for (float h : { 8.5f, 11.0f, 6.5f, 14.0f }) {
            for (int o = 0; o < 9; ++o) {
                const Vec3 c = s.at + kUp * h + (o ? heading(TWO_PI * (float)o / 8) * 6.0f : Vec3());
                bool ok = clear(c - kUp * 1.8f, c + kUp * 1.8f, .15f);
                for (int i = 0; ok && i < 16; ++i) {
                    const Vec3 a = c + heading(TWO_PI * (float)i / 16) * (r + .8f), b = c + heading(TWO_PI * (float)(i + 1) / 16) * (r + .8f);
                    ok = clear(a + kUp * 1.6f, b + kUp * 1.6f) && clear(a - kUp * 1.8f, b - kUp * 1.8f) && clear(c, a) && ((i & 1) || clear(a - kUp * 1.8f, a + kUp * 1.8f, .15f));
                }
                for (size_t i = 0; ok && i < s.spots.size(); ++i) ok = clear(s.spots[i] + kUp * .25f, c - kUp * 1.5f, .10f);        // not even a sheet of tin in the way
                if (ok) { s.air = c; s.turn = r; return true; }
            }
        }
    return false;
}

// Edges to sit on: a top with nothing beside it.
void CityAnimals::roostsBy(AnimalSite& s) const {
    for (float d : { 7.0f, 10.0f, 13.0f, 16.0f, 20.0f, 24.0f })
        for (int i = 0; i < 40 && s.roosts.size() < 24; ++i) {
            const Vec3 p = s.air + heading(TWO_PI * ((float)i + .37f * d) / 40) * d;
            float y;
            if (!m_ground.tops().below(p.x, p.z, 17.0f, y) || y < 3.0f || solid(Vec3(p.x, y + .15f, p.z)) || solid(Vec3(p.x, y + .6f, p.z))) continue;
            // A step towards the middle and there is nothing under it.
            const Vec3 in = normalizeSafe(Vec3(s.air.x - p.x, 0, s.air.z - p.z), Vec3(1, 0, 0));
            float at = -1;
            for (float k = 0; k < 3.0f; k += .1f) { float o; const Vec3 q = p + in * k; if (!m_ground.tops().below(q.x, q.z, y + .3f, o) || o < y - .5f) { at = k; break; } if (std::fabs(o - y) > .03f) break; }
            if (at < 0) continue;
            const Vec3 q = p + in * (at - .16f);
            float o;
            if (!m_ground.tops().below(q.x, q.z, y + .3f, o) || std::fabs(o - y) > .03f) continue;
            const Vec3 r(q.x, y, q.z);
            bool ok = true;
            for (float up : { .05f, .15f, .3f, .5f }) ok = ok && !solid(r + kUp * up);
            const int n = (int)(length(s.air - r) / .12f);
            for (int k = 1; ok && k < n; ++k) ok = !solid(lerp(r + kUp * .05f, s.air, (float)k / (float)n));
            for (const Vec3& t : s.roosts) if (lengthSq(t - r) < sq(.45f)) ok = false;
            if (ok) s.roosts.push_back(r);
        }
}

void CityAnimals::flocks(uint32_t seed) {
    auto add = [&](AnimalKind k, const Vec3& at, float radius, int count) {
        AnimalSite s;
        s.place = AnimalPlace::Flock; s.kind = k; s.at = at; s.radius = radius; s.count = count; s.seed = mix(seed, (uint32_t)m_sites.size() * 7919u + 3u);
        for (const AnimalSite& o : m_sites) if (o.place == AnimalPlace::Flock && lengthXZ(o.at - at) < 26.0f) return;
        const float y = m_ground.floor(at.x, at.z, at.y + .3f);
        if (y < -1.5f || y > 6) return;
        s.at.y = y;
        const float gap = k == AnimalKind::Sparrow ? .35f : k == AnimalKind::Gull ? 1.1f : .55f;
        for (int i = 0; i < count * 14 && (int)s.spots.size() < count; ++i) {
            const float a = TWO_PI * unit(s.seed, 100u + (uint32_t)i), r = radius * std::sqrt(unit(s.seed, 900u + (uint32_t)i));
            const Vec3 p = s.at + heading(a) * r;
            bool ok = m_ground.free(p, .22f);
            for (float up = 2.0f; ok && up < 6.0f; up += .5f) ok = !solid(p + kUp * up);          // nothing over them to come down through
            for (const Vec3& q : s.spots) if (lengthSq(q - p) < gap * gap) ok = false;
            if (ok) s.spots.push_back(p);
        }
        if ((int)s.spots.size() < std::max(4, count * 2 / 3) || !airOver(s)) return;
        s.count = (int)s.spots.size();
        roostsBy(s);
        m_sites.push_back(std::move(s));
    };
    // The squares first, where they are fed; then a corner here and there.
    for (const Vec3& p : { Vec3(-112, 0, 575), Vec3(-248, 0, 556), Vec3(-120, 0, 440), Vec3(-290, 0, 690), Vec3(-127, 0, 418), Vec3(2249, 0, 214), Vec3(2262, 0, 240), Vec3(2052, 0, -757), Vec3(2300, 0, -777) }) add(AnimalKind::Pigeon, p, 4.2f, 22);
    uint32_t n = 0;
    for (const NyBlock* b : m_ground.city().allBlocks()) {
        ++n;
        const uint32_t h = mix(seed + 11u, n);
        const Vec3 c = b->centre();
        // Halfway between the kerb and the houses, on a side the block chooses.
        for (int side = 0; side < 4; ++side) {
            const float roll = unit(h, 40u + (uint32_t)side), along = .5f + .36f * both(h, 60u + (uint32_t)side);
            Vec3 p;
            switch (side) {
            case 0: p = Vec3(.5f * (b->px0 + b->x0), 0, lerpf(b->pz0, b->pz1, along)); break;
            case 1: p = Vec3(.5f * (b->px1 + b->x1), 0, lerpf(b->pz0, b->pz1, along)); break;
            case 2: p = Vec3(lerpf(b->px0, b->px1, along), 0, .5f * (b->pz0 + b->z0)); break;
            default: p = Vec3(lerpf(b->px0, b->px1, along), 0, .5f * (b->pz1 + b->z1)); break;
            }
            if (b->zone == NyZone::Park) { p = lerp(p, c, .35f + .3f * roll); add(roll < .5f ? AnimalKind::Sparrow : AnimalKind::Pigeon, p, 3.4f, 12); }
            else if (roll < .22f) add(AnimalKind::Pigeon, p, 2.6f, 9 + (int)(8 * unit(h, 70)));
            else if (roll < .38f) add(AnimalKind::Sparrow, p, 2.0f, 8);
        }
    }
    // Gulls on the planks of the piers and by the water of Kings.
    for (float z = -900; z < 940; z += 33)
        for (float x : { 700.0f, 730.0f, 762.0f, 790.0f, 815.0f }) if (unit(mix(seed, (uint32_t)(int)z), (uint32_t)(int)x) < .35f) add(AnimalKind::Gull, Vec3(x, 1.0f, z), 4.5f, 8);
    for (float x = 1990; x < 2700; x += 62) add(AnimalKind::Gull, Vec3(x, .8f, -885.0f), 5.0f, 8);
    {
        // The pond: its west end, outside the boats' round.
        AnimalSite s;
        s.place = AnimalPlace::Flock; s.kind = AnimalKind::Duck; s.wet = true; s.seed = mix(seed, 4242u); s.radius = 5; s.count = 7;
        s.at = nypark::kPond + Vec3(-nypark::kPondX * .84f, nypark::kPondY, 0);
        for (int i = 0; i < s.count; ++i) {
            const float a = -HALF_PI + (-.42f + .84f * (float)i / 6);
            s.spots.push_back(nypark::kPond + Vec3(std::sin(a) * nypark::kPondX * (.84f + .03f * both(s.seed, (uint32_t)i)), nypark::kPondY, std::cos(a) * nypark::kPondZ * .84f));
        }
        if (airOver(s)) m_sites.push_back(std::move(s));
    }
}

// Walls, stoops, landings of fire escapes: a top wide enough for a cat, with nothing on it.
void CityAnimals::ledges(uint32_t seed, const NyDetail* detail) {
    std::vector<AnimalSite> all;
    auto tryOne = [&](const Vec3& c, const Vec3& h, uint32_t id) {
        const float top = c.y + h.y, wide = std::min(h.x, h.z), length_ = std::max(h.x, h.z);
        if (top < .45f || top > 7.5f || wide < .17f || wide > 1.0f || length_ < .45f || length_ > 14.0f) return;
        if (detail && nyIndoors(detail->rooms, Vec3(c.x, top, c.z))) return;
        const bool alongX = h.x >= h.z;
        const Vec3 dir = alongX ? Vec3(1, 0, 0) : Vec3(0, 0, 1);
        const float half = std::min(length_ - .30f, 3.0f);
        if (half < .12f) return;
        const Vec3 mid(c.x, top, c.z);
        // Level and bare from end to end, a cat's height of air above.
        for (float k = -half - .22f; k <= half + .22f; k += .11f) {
            const Vec3 p = mid + dir * k;
            float y;
            if (!m_ground.tops().below(p.x, p.z, top + .4f, y) || std::fabs(y - top) > .01f) return;
            for (float u : { .08f, .25f, .42f }) for (float e : { -.09f, .09f }) if (solid(p + kUp * u + cross(kUp, dir) * e)) return;
        }
        AnimalSite s;
        s.place = AnimalPlace::Ledge; s.kind = AnimalKind::Cat; s.at = mid; s.seed = mix(seed, id);
        s.spots.push_back(mid); s.dirs.push_back(dir * half);
        all.push_back(std::move(s));
    };
    uint32_t id = 0;
    if (detail) for (const NewYork::Solid& s : detail->solids) tryOne(s.center, s.half, ++id);
    for (const NyBlock* b : m_ground.city().allBlocks()) for (const NyBox& x : b->boxes) if (x.solid) tryOne(x.center, x.half, ++id);
    // A wall or a landing before a bench.
    auto rank = [](const AnimalSite& a) { return unit(a.seed, 3) + (a.at.y < .9f ? .6f : 0.0f) - (a.at.y > 2.2f ? .5f : 0.0f); };
    std::map<int, int> alike;                                   // of any one height a few: a town has more than one sort of wall
    std::sort(all.begin(), all.end(), [&](const AnimalSite& a, const AnimalSite& b) { return rank(a) < rank(b); });
    size_t kept = 0;
    for (AnimalSite& s : all) {
        if (kept >= 90) break;
        bool ok = true;
        for (const AnimalSite& o : m_sites) if (o.place == AnimalPlace::Ledge && lengthSq(o.at - s.at) < sq(38.0f)) { ok = false; break; }
        if (!ok || ++alike[(int)std::lround(s.at.y * 20)] > 9) continue;
        // Others within a leap: the way through the air tried as well.
        for (const AnimalSite& o : all) {
            const Vec3 d = o.at - s.at;
            if (&o == &s || o.spots.size() != 1 || s.spots.size() >= 4 || lengthXZ(d) > 4.2f || lengthXZ(d) < .8f || std::fabs(d.y) > 1.7f) continue;
            bool clear = true;
            for (const Vec3& p : s.spots) if (lengthSq(p - o.at) < .5f) clear = false;
            const float high = std::max(0.0f, d.y) + .35f + .10f * length(d);
            for (int i = 1; clear && i < 20; ++i) { const float t = (float)i / 20; Vec3 q = lerp(s.at, o.at, t); q.y = s.at.y + d.y * t + 4 * (high - .5f * std::max(d.y, 0.0f)) * t * (1 - t) + .12f; clear = !solid(q) && !solid(q + kUp * .2f); }
            if (clear) { s.spots.push_back(o.spots[0]); s.dirs.push_back(o.dirs[0]); }
        }
        m_sites.push_back(s);
        ++kept;
    }
}

// Straight pavement for somebody with a dog, and for a dog with nobody.
void CityAnimals::walks(uint32_t seed) {
    uint32_t n = 0;
    int kept = 0;
    for (const NyBlock* b : m_ground.city().allBlocks()) {
        ++n;
        for (int side = 0; side < 4; ++side) {
            const uint32_t h = mix(seed + 77u, n * 4u + (uint32_t)side);
            if (unit(h, 1) > .42f) continue;
            const bool alongZ = side < 2;
            const float from = alongZ ? b->pz0 : b->px0, to_ = alongZ ? b->pz1 : b->px1;
            const float kerb = side == 0 ? b->px0 : side == 1 ? b->px1 : side == 2 ? b->pz0 : b->pz1, line = side == 0 ? b->x0 : side == 1 ? b->x1 : side == 2 ? b->z0 : b->z1;
            if (std::fabs(line - kerb) < 2.6f) continue;
            float bestFrom = 0, best = 0, bestAt = 0;
            for (float f : { .62f, .50f, .74f }) {
                const float across = lerpf(kerb, line, f);
                float run = from + 2;
                for (float k = from + 2; k <= to_ - 2; k += .7f) {
                    bool ok = true;
                    for (float e : { -.75f, 0.0f, .75f }) ok = ok && m_ground.free(alongZ ? Vec3(across + e, 0, k) : Vec3(k, 0, across + e), .30f);
                    if (!ok) { run = k + .7f; continue; }
                    if (k - run > best) { best = k - run; bestFrom = run; bestAt = across; }
                }
            }
            if (best < 16.0f) continue;
            best = std::min(best, 70.0f);
            AnimalSite s;
            const float mid = bestFrom + .5f * best;
            const bool alone = unit(h, 2) < .28f;
            s.place = alone ? AnimalPlace::Stray : AnimalPlace::Walk; s.kind = AnimalKind::Dog; s.seed = h;
            s.at = alongZ ? Vec3(bestAt, 0, mid) : Vec3(mid, 0, bestAt);
            s.yaw = alongZ ? 0.0f : HALF_PI; s.half = .5f * best - 1.8f; s.radius = s.half;
            bool ok = true;
            for (const AnimalSite& o : m_sites) if ((o.place == AnimalPlace::Walk || o.place == AnimalPlace::Stray) && lengthXZ(o.at - s.at) < 60) ok = false;
            if (!ok) continue;
            m_sites.push_back(std::move(s));
            if (++kept >= 110) return;
        }
    }
}

// A platform's back wall, a corner by the bins at night: where a wall meets the floor.
void CityAnimals::holes(uint32_t seed) {
    auto wall = [&](const Vec3& from, const Vec3& dir, float within, Vec3& at) {
        for (float d = 0; d < within; d += .02f) {
            const Vec3 p = from + dir * d;
            if (std::fabs(m_ground.floor(p.x, p.z, from.y - .2f) - from.y) > .02f) return false;
            if (solid(p + kUp * .08f)) {
                // Straight for a hand's breadth to either side, and higher than the hole.
                const Vec3 r = cross(kUp, dir);
                for (float e : { -.14f, .14f }) if (solid(p + r * e - dir * .05f + kUp * .08f) || !solid(p + r * e + dir * .03f + kUp * .08f)) return false;
                if (!solid(p + dir * .03f + kUp * .35f)) return false;
                at = p;
                return d > .3f;
            }
        }
        return false;
    };
    auto add = [&](const Vec3& mid, const Vec3& along, const Vec3& dir, float half, int count, uint32_t id) {
        AnimalSite s;
        s.place = AnimalPlace::Rats; s.kind = AnimalKind::Rat; s.at = mid; s.count = count; s.seed = mix(seed, id); s.radius = half;
        for (float k = -half; k <= half && s.spots.size() < 4; k += 1.3f) {
            Vec3 at;
            if (!wall(mid + along * (k + .5f * unit(s.seed, (uint32_t)(k * 10 + 900))), dir, 5.0f, at)) continue;
            if (!s.spots.empty() && length(at - s.spots.back()) < 3.0f) continue;
            s.spots.push_back(at); s.dirs.push_back(dir * -1.0f);
        }
        if (s.spots.size() >= 2) m_sites.push_back(std::move(s));
    };
    for (int i = 0; i < nysub::stationCount(); ++i) {     // under: and the platforms of Eighth Avenue
        const nysub::Station& t = nysub::stationAt(i);
        if (i >= nysub::kStations && t.layout != nysub::Layout::Side) continue;
        const float x0 = nysub::lineOf(t.line).o.x;
        const float a0 = t.layout == nysub::Layout::Island ? 1.0f : t.wall - 1.6f;
        for (float e : { -1.0f, 1.0f })
            for (float part : { -.6f, .55f }) {
                const float s = t.mid + part * t.half;
                const Vec3 mid = t.shuttle ? Vec3(s, t.platformY(), nysub::kShuttleZ + e * a0) : Vec3(x0 + e * a0, t.platformY(), s);
                if (std::fabs(m_ground.floor(mid.x, mid.z, mid.y) - mid.y) > .1f) continue;
                add(mid, t.shuttle ? Vec3(1, 0, 0) : Vec3(0, 0, 1), t.shuttle ? Vec3(0, 0, e) : Vec3(e, 0, 0), 9.0f, 3, 500u + (uint32_t)i * 8u + (e > 0 ? 1u : 0u) + (part > 0 ? 2u : 0u));
            }
    }
    uint32_t n = 0;
    int kept = 0;
    for (const NyBlock* b : m_ground.city().allBlocks()) {
        const uint32_t h = mix(seed + 5u, ++n);
        if (unit(h, 1) > .5f || b->zone == NyZone::Park || kept >= 24) continue;
        const float z = lerpf(b->z0, b->z1, .25f + .5f * unit(h, 2));
        const size_t was = m_sites.size();
        const bool east = unit(h, 3) < .5f;
        add(Vec3(east ? .5f * (b->px1 + b->x1) : .5f * (b->px0 + b->x0), 0, z), Vec3(0, 0, 1), Vec3(east ? -1.0f : 1.0f, 0, 0), 8.0f, 2, 3000u + n);
        kept += m_sites.size() > was;
    }
}

// Trees near each other with grass between them.
void CityAnimals::groves(uint32_t seed) {
    std::vector<uint8_t> used(m_trees.size(), 0);
    // One that stands in a tub or grows through a roof is no use to a squirrel.
    for (size_t i = 0; i < m_trees.size(); ++i) {
        const NyTree& t = m_trees[i];
        for (float y = .15f; y < t.height * .5f && !used[i]; y += .3f) for (float e : { 0.0f, .3f, -.3f }) if (solid(t.pos + Vec3(e, y, 0)) || solid(t.pos + Vec3(0, y, e))) used[i] = 1;
    }
    int kept = 0;
    for (size_t i = 0; i < m_trees.size() && kept < 60; ++i) {
        const NyTree& t = m_trees[i];
        if (used[i] || t.height < 6 || t.radius < 1.9f || t.pos.y > .5f || t.pos.y < -.2f || unit(seed, (uint32_t)i) > .55f) continue;
        AnimalSite s;
        s.place = AnimalPlace::Trees; s.kind = AnimalKind::Squirrel; s.at = t.pos; s.radius = 13; s.seed = mix(seed + 9u, (uint32_t)i);
        for (size_t k = 0; k < m_trees.size(); ++k)
            if (!used[k] && lengthXZ(m_trees[k].pos - t.pos) < 14 && std::fabs(m_trees[k].pos.y - t.pos.y) < .1f && m_trees[k].height > 6 && m_trees[k].radius > 1.7f) s.trees.push_back((int)k);
        if (s.trees.size() < 3) continue;
        bool park = false;
        for (const NyBlock* b : m_ground.city().allBlocks()) if (b->zone == NyZone::Park && t.pos.x > b->px0 && t.pos.x < b->px1 && t.pos.z > b->pz0 && t.pos.z < b->pz1) park = true;
        if (!park) continue;
        for (uint32_t k = 0; k < 40 && s.spots.size() < 12; ++k) {
            const Vec3 p = s.at + heading(TWO_PI * unit(s.seed, k)) * (11.0f * std::sqrt(unit(s.seed, k + 100)));
            bool dry = true;
            const Vec3 o = p - nypark::kPond;
            if (sq(o.x / (nypark::kPondX + 2)) + sq(o.z / (nypark::kPondZ + 2)) < 1) dry = false;
            if (dry && m_ground.free(p, .3f)) s.spots.push_back(p);
        }
        if (s.spots.size() < 5) continue;
        for (int k : s.trees) used[(size_t)k] = 1;
        s.count = std::min(4, 1 + (int)s.trees.size() / 2);
        m_sites.push_back(std::move(s));
        ++kept;
    }
}

void CityAnimals::tower() {
    AnimalSite s;
    s.place = AnimalPlace::Tower; s.kind = AnimalKind::Hawk; s.seed = 77;
    const NyBlock& b = m_ground.city().site(NySite::SpireTower);
    s.at = b.centre(); s.at.y = 0;
    for (float x = b.x0; x < b.x1; x += 2) for (float z = b.z0; z < b.z1; z += 2) { float y; if (m_ground.tops().below(x, z, 4000, y)) s.at.y = std::max(s.at.y, y); }
    s.radius = 60; s.air = s.at + kUp * 16.0f; s.turn = 58;
    m_sites.push_back(std::move(s));
}

void CityAnimals::survey(const NyDetail* detail, uint32_t seed) {
    m_sites.clear();
    m_trees.clear();
    for (const NyBlock* b : m_ground.city().allBlocks()) m_trees.insert(m_trees.end(), b->trees.begin(), b->trees.end());
    if (detail) m_trees.insert(m_trees.end(), detail->trees.begin(), detail->trees.end());
    flocks(seed + 101); ledges(seed + 202, detail); walks(seed + 303); holes(seed + 404); groves(seed + 505); tower();
    m_sites.erase(std::remove_if(m_sites.begin(), m_sites.end(), [](const AnimalSite& s) {      // relief: not ready for a slope
        const float r = std::min(s.radius, 40.0f) + 2.0f;
        return s.at.y > -1.5f && raisedIn(s.at.x - r, s.at.z - r, s.at.x + r, s.at.z + r);
    }), m_sites.end());
}

} // namespace pm
