// CurbCars.cpp - where cars may stand, and who stands there at what hour.
#include "CurbCars.h"
#include "../world/LandHeight.h"
#include <algorithm>
#include <chrono>
#include <cmath>

namespace pm {
namespace {
constexpr float kAny = 9.0f;                            // longer than anything that is left at a kerb
constexpr float kCell = 80.0f, kRow = 1.0f;             // the middle of a row of parked cars is this far from the kerb

uint32_t mix(uint32_t a, uint32_t b) {
    uint32_t h = a * 2654435761u ^ (b + 0x9E3779B9u + (a << 6) + (a >> 2));
    h ^= h >> 15; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}
float unit(uint32_t h) { return (float)(h >> 8) / 16777216.0f; }
float unit(uint32_t seed, uint32_t what) { return unit(mix(seed, what)); }

// Doors that must stay free, whoever lives behind them.
struct Door { float x, z, r; };
const Door kDoors[] = { { 298, 320, 11 }, { -289, 320, 8 }, { -95, 225, 9 } };      // the engine company, the precinct's yard, the garage

float toSegment(const Vec3& p, const Vec3& a, const Vec3& b) {
    const Vec3 d = b - a, q = p - a;
    const float t = saturate((q.x * d.x + q.z * d.z) / std::max(d.x * d.x + d.z * d.z, 1e-4f));
    return std::hypot(q.x - d.x * t, q.z - d.z * t);
}
} // namespace

Mat4 CurbPose::world() const { return matFromQuatPos(Quat::rotY(yaw) * Quat::rotX(-pitch) * Quat::rotZ(roll), pos); }

// =============================== the kerbs ===================================
void CurbCars::survey(const NewYork& city, const RoadNet& net) {
    m_net = &net;
    m_places.clear(); m_groups.clear(); m_cells.clear(); m_state.clear(); m_hand.clear(); m_drives.clear(); m_awake.clear(); m_loose.clear(); m_blocks.clear(); m_blocked.clear();
    std::vector<Clear> shut = m_shut;
    for (const Door& d : kDoors) shut.push_back({ Vec3(d.x, 0, d.z), d.r });
    std::vector<Vec3> hydrants;
    for (const NyBlock* b : city.allBlocks())
        for (const CityFixture& f : b->fixtures) if (f.kind == FixtureKind::Hydrant) hydrants.push_back(f.base);

    std::unordered_map<int64_t, int> cellAt;
    for (int li = 0; li < net.linkCount(); ++li) {
        const RoadLink& L = net.link(li);
        if (L.parking <= 0 || L.fast() || L.shape >= 0) continue;
        std::vector<Vec3> here;                          // the hydrants of this street
        for (const Vec3& h : hydrants) if (toSegment(h, net.node(L.a).pos, net.node(L.b).pos) < L.halfWidth() + 4) here.push_back(h);
        for (int side = -1; side <= 1; side += 2) {
            const Vec3 a = net.node(L.a).pos + L.right * ((float)side * (L.halfWidth() - kRow)), face = L.dir * (float)side;
            const float from = L.trim[0] + 9, to = L.length - L.trim[1] - 9;
            const uint32_t street = mix((uint32_t)li * 2 + (side > 0 ? 1u : 0u), 0xC0B1u);
            float s = from + 3 * unit(street, 1);
            const size_t first = m_places.size();
            for (uint32_t n = 0; s < to - 3; ++n) {
                CurbPlace p;
                p.seed = mix(street, n * 16 + 5);
                // As long as the car of whoever parks here most.
                p.len = nyCarInfo(draw(p.seed, kAny, 3).model).len;
                if (s + p.len > to) break;
                p.s = s + .5f * p.len;
                p.at = a + L.dir * p.s;
                p.at.y += Land::streetAt(p.at.x, p.at.z);
                p.slope = Land::gradeAt(p.at.x, p.at.z, face);
                p.yaw = std::atan2(face.x, face.z);
                p.link = li; p.side = side;
                const Vec3 nose = p.at + face * (.5f * p.len - .8f), tail = p.at - face * (.5f * p.len - .8f);
                bool open = city.decks().ceiling(p.at.x, p.at.z, .5f) > 100;
                for (const Clear& c : shut) open = open && toSegment(c.at, nose, tail) > c.r;
                for (const Vec3& h : here) open = open && toSegment(h, nose, tail) > 3.8f;
                if (open) m_places.push_back(p);
                // Most stand close; one in six has left room enough to drive straight out of.
                s += p.len + (unit(p.seed, 2) < .17f ? kFree + .1f + .7f * unit(p.seed, 3) : .7f + .8f * unit(p.seed, 3));
            }
            // What is free before each, the way it faces.
            for (size_t i = first; i < m_places.size(); ++i) {
                CurbPlace& p = m_places[i];
                const float end = p.s + (float)side * .5f * p.len;
                p.ahead = side > 0 ? to + 6 - end : end - from + 6;
                const size_t j = side > 0 ? i + 1 : i - 1;
                if (side > 0 ? j < m_places.size() : i > first) p.ahead = std::fabs(m_places[j].s - (float)side * .5f * m_places[j].len - end);
            }
            for (size_t i = first; i < m_places.size(); ++i) {
                CurbPlace& p = m_places[i];
                const int cx = (int)std::floor(p.at.x / kCell), cz = (int)std::floor(p.at.z / kCell);
                const auto made = cellAt.emplace((int64_t)cx * 100000 + cz, (int)m_cells.size());
                if (made.second) { m_cells.emplace_back(); m_cells.back().lo = Vec3(1e9f, 1e9f, 1e9f); m_cells.back().hi = Vec3(-1e9f, 0, -1e9f); }
                const int cell = made.first->second;
                if (i == first || m_groups.back().cell != cell || m_groups.back().count == 4) {
                    Group g;
                    g.first = (int)i; g.cell = cell; g.lo = Vec3(1e9f, 1e9f, 1e9f); g.hi = Vec3(-1e9f, 0, -1e9f);
                    m_cells[(size_t)cell].groups.push_back((int)m_groups.size());
                    m_groups.push_back(g);
                }
                Group& g = m_groups.back();
                ++g.count;
                p.group = (int)m_groups.size() - 1;
                const Vec3 r(std::fabs(face.x) * .5f * p.len + 1.1f, std::fabs(p.slope) * .5f * p.len, std::fabs(face.z) * .5f * p.len + 1.1f);
                g.lo = minV(g.lo, p.at - r); g.hi = maxV(g.hi, p.at + r + Vec3(0, 3.4f, 0));
                Cell& c = m_cells[(size_t)cell];
                c.lo = minV(c.lo, g.lo); c.hi = maxV(c.hi, g.hi);
            }
        }
    }
    m_now.assign(m_places.size(), CurbCar());
    m_held.assign(m_places.size(), 0);
}

// ============================== who stands there =============================
// Any car that goes into `len` metres and is not lost in it.
CurbCar CurbCars::draw(uint32_t seed, float len, float hour) const {
    CurbCar c;
    c.seed = seed;
    c.here = true;
    const bool work = hour > 7 && hour < 18.5f;
    float all = 0, share[kNyCars];
    for (int i = 0; i < kNyCars; ++i) {
        const NyCarInfo& f = nyCarInfo((NyCarId)i);
        float w = f.len <= len + .02f && (f.len > len - 1.7f || len >= kAny) ? f.common : 0;
        if (f.sort == NyCarSort::Van || f.sort == NyCarSort::Lorry) w *= work ? 1.0f : .45f;
        if (f.sort == NyCarSort::Cab) w *= work ? .6f : 1.0f;                       // off its shift
        all += share[i] = w;
    }
    float r = unit(seed, 21) * all;
    int id = 0;                                                                     // the shortest: it goes in anywhere
    for (int i = 1; i < kNyCars; ++i) if (nyCarInfo((NyCarId)i).len < nyCarInfo((NyCarId)id).len) id = i;
    if (all > 0) for (int i = 0; i < kNyCars; ++i) { if (share[i] > 0) id = i; if ((r -= share[i]) < 0) break; }
    c.model = (NyCarId)id;
    const NyCarInfo& f = nyCarInfo(c.model);
    c.look = unit(seed, 22) < (f.year < 1990 ? .5f : .28f) ? 1 : 0;
    const float p = unit(seed, 23);
    c.paint = f.paint[p < .37f ? 0 : p < .63f ? 1 : p < .83f ? 2 : 3] * (.92f + .16f * unit(seed, 24));
    c.off = (f.wide > 2.15f ? .04f : .08f) + (f.wide > 2 ? .03f : .13f) * unit(seed, 25) * unit(seed, 26);      // the broad ones take care
    c.skew = .022f * (unit(seed, 27) - .5f);
    c.turned = unit(seed, 28) < .04f;
    return c;
}

CurbCar CurbCars::planned(int place, int day, float hour) const {
    const CurbPlace& p = m_places[(size_t)place];
    if (m_net && m_net->shut(p.link)) return CurbCar();                             // towed away before the parade
    if (unit(p.seed, 11) < .5f) {                                                   // somebody who lives here; half of those drive to work
        const float out = 6.8f + 2.4f * unit(p.seed, 12), back = 16.8f + 3 * unit(p.seed, 13);
        const bool works = unit(p.seed, 14) < .5f && ((day % 7) + 7) % 7 < 5;
        if (!works || hour < out || hour > back) return draw(p.seed, kAny, 3);
    }
    const float turn = 2.0f + 4.5f * unit(p.seed, 15);
    const int k = (int)std::floor(((float)(day % 4096) * 24 + hour) / turn + unit(p.seed, 16));
    const uint32_t seed = mix(p.seed, (uint32_t)k * 32 + 7);
    if (unit(seed, 17) < (hour < 7 || hour > 21 ? .10f : .20f)) return CurbCar();
    return draw(seed, p.len, hour);
}
CurbCar CurbCars::carAt(int place) const {
    const CurbPlace& p = m_places[(size_t)place];
    if (m_cells[(size_t)m_groups[(size_t)p.group].cell].awake) return m_now[(size_t)place];
    const auto h = m_hand.find(place);
    return h != m_hand.end() && h->second.first == m_feed.day ? h->second.second : planned(place, m_feed.day, m_feed.hour);
}

CurbPose CurbCars::pose(int place, const CurbCar& c) const {
    const CurbPlace& p = m_places[(size_t)place];
    const NyCarInfo& f = nyCarInfo(c.model);
    CurbPose q;
    q.place = place; q.model = c.model; q.look = c.look; q.paint = c.paint;
    q.yaw = p.yaw + c.skew + (c.turned ? PI : 0);
    const Vec3 kerb(std::cos(p.yaw), 0, -std::sin(p.yaw));                          // its right hand side
    q.pos = p.at + kerb * (kRow - .5f * f.wide - c.off);
    q.slope = c.turned ? -p.slope : p.slope;
    q.pitch = std::atan(q.slope);
    const auto k = m_state.find(place);
    if (k == m_state.end()) return q;
    const Kept& s = k->second;
    q.broken = s.broken; q.flat = s.flat; q.clamp = s.clamp; q.ticket = s.ticket; q.merged = !s.apart();
    // It lies on the rims of its flat tyres.
    float h[4], mean = 0;
    for (int i = 0; i < 4; ++i) { h[i] = s.flat >> i & 1 ? -.24f * f.wheel : 0.0f; mean += .25f * h[i]; }
    q.pos.y += mean;
    q.roll = (h[1] + h[3] - h[0] - h[2]) / (4 * f.track) + s.rock;
    q.pitch += (h[0] + h[1] - h[2] - h[3]) / (2 * (f.axleF - f.axleR));
    const bool on = std::fmod(s.clock, .72f) < .38f;
    if ((s.alarm > 0 || s.blink > 0) && on) {
        q.lit = (1 << (int)NyCarLamp::TurnLeft) | (1 << (int)NyCarLamp::TurnRight);
        if (s.alarm > 0 && (c.seed & 1)) q.lit |= 1 << (int)NyCarLamp::Head;        // the better sort flashes everything it has
    }
    return q;
}

bool CurbCars::seen(const Vec3& p, float half) const {
    const Vec3 d = p - m_feed.eye;
    const float away = length(d);
    return away < 16 + half || (away < 230 && dot(d, m_feed.look) > .42f * away - half);
}
void CurbCars::touched(int place) {
    Group& g = m_groups[(size_t)m_places[(size_t)place].group];
    ++g.version;
    ++m_cells[(size_t)g.cell].version;
}
void CurbCars::put(int place, const CurbCar& c) {
    m_now[(size_t)place] = c;
    m_state.erase(place);
    if (c.here) {                                                                   // some have been written up already
        const float r = unit(c.seed, 31);
        if (r < .055f) m_state[place].ticket = true;
        if (r < .009f) m_state[place].clamp = 0;
    }
    touched(place);
}
void CurbCars::say(CurbEventKind k, int car, NyCarId model, const Vec3& pos, float yaw, float seconds, const Vec3& to) {
    CurbEvent e;
    e.kind = k; e.car = car; e.model = model; e.pos = pos; e.yaw = yaw; e.seconds = seconds; e.to = to;
    (m_inside ? m_events : m_later).push_back(e);
}

// ================================ the streets near ===========================
void CurbCars::wake(int cell) {
    Cell& c = m_cells[(size_t)cell];
    c.awake = true;
    m_awake.push_back(cell);
    refresh(cell, true);
}
// What the calendar says now, unless somebody would see it change: then it is driven.
void CurbCars::refresh(int cell, bool all) {
    for (int gi : m_cells[(size_t)cell].groups) {
        const Group& g = m_groups[(size_t)gi];
        for (int i = g.first; i < g.first + g.count; ++i) {
            if (m_held[(size_t)i]) continue;
            const auto h = m_hand.find(i);
            if (h != m_hand.end() && h->second.first != m_feed.day) m_hand.erase(h);
            const CurbCar want = m_hand.count(i) ? m_hand[i].second : planned(i, m_feed.day, m_feed.hour);
            const CurbCar now = m_now[(size_t)i];
            if (!all && want.here == now.here && want.seed == now.seed) continue;
            const CurbPlace& p = m_places[(size_t)i];
            if (all || !seen(p.at)) { put(i, want); continue; }
            if (m_net->shut(p.link)) continue;
            if (m_drives.size() >= 2 || p.ahead < kFree || lengthXZ(p.at - m_feed.eye) > 110) continue;
            if (now.here) leave(i, now, m_state.count(i) ? m_state[i] : Kept());
            else come(i, want, false);
        }
    }
}

void CurbCars::update(const CurbFeed& f, float dt) {
    const auto t0 = std::chrono::steady_clock::now();
    const bool jumped = f.day != m_feed.day || std::fabs(f.hour - m_feed.hour) > .5f;     // slept, travelled, a test
    m_feed = f;
    m_events.clear();
    m_events.swap(m_later);
    m_inside = true;
    // Streets come and go with a margin, so that nobody walks on the edge between.
    for (size_t i = 0; i < m_awake.size();) {
        Cell& c = m_cells[(size_t)m_awake[i]];
        const float dx = std::max({ c.lo.x - f.eye.x, f.eye.x - c.hi.x, 0.0f }), dz = std::max({ c.lo.z - f.eye.z, f.eye.z - c.hi.z, 0.0f });
        if (dx * dx + dz * dz < sq(sightRange + 25)) { ++i; continue; }
        for (int gi : c.groups) for (int k = m_groups[(size_t)gi].first; k < m_groups[(size_t)gi].first + m_groups[(size_t)gi].count; ++k) m_state.erase(k);
        c.awake = false;
        ++c.version;
        m_awake[i] = m_awake.back();
        m_awake.pop_back();
    }
    for (size_t i = 0; i < m_cells.size(); ++i) {
        const Cell& c = m_cells[i];
        if (c.awake) continue;
        const float dx = std::max({ c.lo.x - f.eye.x, f.eye.x - c.hi.x, 0.0f }), dz = std::max({ c.lo.z - f.eye.z, f.eye.z - c.hi.z, 0.0f });
        if (dx * dx + dz * dz < sq(sightRange)) wake((int)i);
    }
    if (jumped) for (int c : m_awake) refresh(c, true);
    else if (!m_awake.empty()) refresh(m_awake[++m_turn % m_awake.size()], false);

    schedule(dt);
    nurse(dt);
    m_loose.clear();
    m_blocked.clear();
    std::vector<CurbBlock> blocks;                       // each looks out for where the others were a moment ago
    for (size_t i = 0; i < m_drives.size();) {
        if (!step(m_drives[i], dt)) { m_drives.erase(m_drives.begin() + (ptrdiff_t)i); continue; }
        const Drive& d = m_drives[i++];
        const CurbPose q = poseOf(d);
        m_loose.push_back(q);
        if (d.step == Step::Boarding || d.step == Step::Waiting) continue;
        const NyCarInfo& n = nyCarInfo(d.car.model);
        const Vec3 dir(std::sin(q.yaw), 0, std::cos(q.yaw));
        blocks.push_back({ d.id, q.pos, dir * (d.step == Step::Backing ? -d.v : d.v), dir, .5f * n.len, .5f * n.wide });
        if (d.delivery && d.step == Step::Unloading) m_blocked.push_back(d.lane.link);
    }
    m_blocks.swap(blocks);
    std::sort(m_blocked.begin(), m_blocked.end());
    for (const auto& s : m_state) if (!m_held[(size_t)s.first] && m_now[(size_t)s.first].here) m_loose.push_back(pose(s.first, m_now[(size_t)s.first]));
    m_inside = false;
    m_stats.awakeCars = 0;
    for (int c : m_awake) for (int gi : m_cells[(size_t)c].groups) m_stats.awakeCars += m_groups[(size_t)gi].count;
    m_stats.driving = (int)m_drives.size();
    m_stats.microseconds = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t0).count();
}

} // namespace pm
