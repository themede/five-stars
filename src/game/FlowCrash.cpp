#include "FlowCrash.h"
#include "CityService.h"
#include "FlowNarrow.h"
#include "Traffic.h"
#include "../world/LandHeight.h"
#include "../world/NyHarbourKit.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {
constexpr float kConesBefore = 9.0f;
constexpr int   kCones = 5;
}

void FlowCrash::init(const RoadNet& net, uint32_t seed) {
    m_net = &net; m_sites.clear(); m_number = 0; m_dice = seed * 2246822519u | 1u; counts = Counts();
}

Vec3 FlowCrash::along(const FlowSite& s, float at, float side) const {
    const LaneRef l{ s.link, s.dir, 0 };
    at = clampf(at, 0.0f, m_net->laneLength(l));
    return m_net->lanePoint(l, at) + m_net->laneRightAt(l, at) * side;
}

void FlowCrash::begin(const Traffic& t, int a, int b, const Vec3& at, float energy) {
    const TrafficCar& c = t.car(a);
    // One more in the same heap.
    for (FlowSite& s : m_sites) {
        const bool near_ = lengthXZ(s.pos - at) < 14.0f;
        bool known = false;
        for (int k = 0; k < s.count; ++k) known = known || s.cars[k] == c.id || (b >= 0 && s.cars[k] == t.car(b).id);
        if (!near_ && !known) continue;
        for (int i : { a, b }) {
            if (i < 0 || s.count >= 4) continue;
            bool have = false;
            for (int k = 0; k < s.count; ++k) have = have || s.cars[k] == t.car(i).id;
            if (!have) s.cars[s.count++] = t.car(i).id;
        }
        s.energy += energy;
        return;
    }
    if ((int)m_sites.size() >= most || !c.lane.valid() || m_net->link(c.lane.link).fast()) return;
    FlowSite s;
    s.id = 700000 + ++m_number; s.pos = at; s.energy = energy; s.seed = (uint32_t)(roll() * 1e9f) | 1u;
    s.cars[s.count++] = c.id;
    if (b >= 0) s.cars[s.count++] = t.car(b).id;
    s.link = c.lane.link; s.dir = c.lane.dir; s.node = c.inJunction ? c.node : -1;
    const LaneRef l{ s.link, s.dir, 0 };
    for (int k = 0; k < 14; ++k) s.glass.push_back(at + Vec3(2.6f * (roll() - 0.5f), 0, 2.6f * (roll() - 0.5f)));
    // Who happens to be on the pavement. They come over one after another and lose interest one by one.
    const float middle = clampf(dot(at - m_net->lanePoint(l, 0.0f), m_net->laneDirAt(l, 0.0f)), 3.0f, m_net->laneLength(l) - 3.0f);
    const float kerb = ((float)m_net->lanesOn(s.link, s.dir) - 0.5f) * m_net->laneWidth(l) + 3.0f;
    for (int k = 0, n = 3 + (int)(roll() * 5.0f); k < n; ++k) {
        FlowSite::Looker w;
        w.at = along(s, middle + 9.0f * (roll() - 0.5f), kerb + 0.9f * roll());
        const Vec3 d = at - w.at;
        w.yaw = std::atan2(d.x, d.z) + 0.3f * (roll() - 0.5f);
        w.seed = (uint32_t)(roll() * 1e9f) | 1u; w.from = 5.0f + 26.0f * roll(); w.until = w.from + 40.0f + 90.0f * roll();
        w.does = (int)(roll() * 5.0f);
        s.lookers.push_back(w);
    }
    m_sites.push_back(s);
    ++counts.sites;
}

// What of the lane the wrecks take up now.
void FlowCrash::measure(FlowSite& s, const Traffic& t) const {
    const LaneRef l{ s.link, s.dir, 0 };
    const Vec3 zero = m_net->lanePoint(l, 0.0f), d = m_net->laneDirAt(l, 0.0f), r = m_net->laneRightAt(l, 0.0f);
    s.left = 0; s.s0 = 1e9f; s.s1 = -1e9f; float reach = -1e9f;
    for (int i = 0; i < t.count(); ++i) {
        const TrafficCar& c = t.car(i);
        bool mine = false;
        for (int k = 0; k < s.count; ++k) mine = mine || s.cars[k] == c.id;
        if (!mine || !c.wrecked()) continue;
        ++s.left;
        const Vec3 e = c.pos - zero, f = c.forward();
        const float q = std::fabs(dot(f, d)), w = std::fabs(dot(f, r)), a = c.halfLength * q + c.halfWidth * w, b = c.halfLength * w + c.halfWidth * q;
        s.s0 = std::min(s.s0, dot(e, d) - a); s.s1 = std::max(s.s1, dot(e, d) + a);
        reach = std::max(reach, b - dot(e, r));
        s.pos = c.pos;
    }
    if (s.left) s.side = reach + 1.35f;
}

Vec3 FlowCrash::constable(const FlowSite& s) const {
    // Beside his cones, where both sides see him.
    return along(s, s.s0 - kConesBefore + 1.0f, 0.4f);
}

void FlowCrash::update(Traffic& t, CityService* service, FlowNarrow& narrow, const Vec3& eye, float dt) {
    for (const TrafficImpact& m : t.impacts())
        if (m.car >= 0 && m.car < t.count() && t.car(m.car).wrecked() && lengthXZ(m.point - eye) < 220.0f)
            begin(t, m.car, m.other >= 0 && m.other < t.count() ? m.other : -1, m.point, m.energy);
    for (size_t k = 0; k < m_sites.size();) {
        FlowSite& s = m_sites[k];
        s.clock += dt; s.age += dt; counts.open += dt;
        const auto next = [&](FlowSite::Phase p) { s.phase = p; s.clock = 0.0f; };
        const int had = s.left;
        measure(s, t);
        if (had > s.left && s.phase < FlowSite::Towing) counts.drove += had - s.left;
        // Nobody is there who could see to it, or it has all driven off by itself.
        if (lengthXZ(s.pos - eye) > 240.0f || s.age > 420.0f) { narrow.release(s.id); m_sites[k] = std::move(m_sites.back()); m_sites.pop_back(); continue; }
        if (s.left == 0 && s.phase < FlowSite::Sweeping) { narrow.release(s.id); next(s.cones > 0.0f ? FlowSite::Sweeping : FlowSite::Over); }
        // Where nobody gets past, the drivers push it to the kerb themselves and that is that: it is as it was
        // without us. Otherwise they stay until somebody has dealt with them: Traffic asks before it forgets one.
        const float len = s.link >= 0 ? m_net->laneLength({ s.link, s.dir, 0 }) : 0.0f;
        const bool past = s.node < 0 && s.link >= 0 && (m_net->lanesOn(s.link, s.dir) > 1 || (m_net->lanesOn(s.link, 1 - s.dir) == 1 && s.s0 > FlowNarrow::kBefore + 9.0f && s.s1 + FlowNarrow::kAfter + 8.0f < len));
        for (int i = 0; i < t.count(); ++i) for (int c = 0; c < s.count; ++c) if (t.car(i).id == s.cars[c]) t.car(i).kept = past && s.phase < FlowSite::Sweeping && s.age < 300.0f;

        const auto there = [&](WagonKind kind) {
            if (!service) return false;
            for (const ServiceUnit& u : service->units())
                if (u.kind == kind && u.doing == ServiceDoing::Scene && lengthXZ(u.ride.pos() - s.pos) < 45.0f) return true;
            return false;
        };
        switch (s.phase) {
        case FlowSite::Fresh:
            if (s.clock > 9.0f) next(FlowSite::Called);
            break;
        case FlowSite::Called:
            // A scratch is settled between the two of them, if they can.
            if (!s.police && (s.energy > 9000.0f || s.clock > 25.0f) && service) { s.police = service->call(WagonKind::PoliceCar, s.pos); if (s.police) ++counts.police; }
            if (there(WagonKind::PoliceCar) || there(WagonKind::PoliceVan)) next(FlowSite::Police);
            else if (s.clock > (past ? 95.0f : 30.0f)) next(FlowSite::Towing);                       // nobody could get through; the garage round the corner comes on foot
            break;
        case FlowSite::Police:
            s.cones = std::min(s.cones + 0.55f * dt, (float)kCones);
            if (s.cones >= kCones && s.s0 < 1e8f && s.node < 0)
                narrow.hold(s.id, s.link, s.dir, std::max(s.s0 - 3.0f, 0.0f), s.s1, s.side, true);
            if (s.clock > 14.0f) next(FlowSite::Towing);
            break;
        case FlowSite::Towing: {
            if (!s.tow && service) s.tow = service->call(WagonKind::Tow, s.pos);
            const bool lorry = there(WagonKind::Tow);
            if (!lorry && s.clock < (past ? 80.0f : 12.0f)) break;
            // Hooked up one after another. Without a lorry they are pushed round the corner, which takes longer.
            s.hook += dt;
            if (s.hook < (lorry ? 16.0f : past ? 24.0f : 8.0f)) break;
            for (int c = 0; c < s.count; ++c) {
                int at = -1;
                for (int i = 0; i < t.count(); ++i) if (t.car(i).id == s.cars[c] && t.car(i).wrecked()) at = i;
                if (at < 0) continue;
                // Not before anybody's eyes, unless a lorry stands beside it.
                if (!lorry && lengthXZ(t.car(at).pos - eye) < 45.0f && s.clock < (past ? 170.0f : 60.0f)) break;
                t.release(s.cars[c]);
                ++counts.towed;
                s.hook = 0.0f;
                break;
            }
            break;
        }
        case FlowSite::Sweeping:
            s.cones = std::max(s.cones - 0.8f * dt, 0.0f);
            if (s.cones <= 0.0f && s.clock > 5.0f) next(FlowSite::Over);
            break;
        case FlowSite::Over: break;
        }
        if (s.phase == FlowSite::Over && s.clock > 20.0f) { ++counts.cleared; m_sites[k] = std::move(m_sites.back()); m_sites.pop_back(); continue; }
        ++k;
    }
}

void FlowCrash::scene(EventScene& out, float night, float seconds) const {
    const auto ground = [&](Vec3 p, float up) { p.y = m_net->node(0).pos.y + up + Land::streetAt(p.x, p.z); return p; };
    for (const FlowSite& s : m_sites) {
        const bool lane = s.link >= 0 && s.s0 < 1e8f && s.node < 0;
        for (int k = 0; k < (int)(s.cones + 0.01f) && lane; ++k) {
            // A slant from the kerb to the outer flank of what stands there.
            const float u = (float)k / (float)(kCones - 1);
            const Vec3 at = along(s, s.s0 - kConesBefore + 7.5f * u, lerpf(1.1f, -std::min(s.side - 1.35f, 1.3f), u));
            out.things.push_back({ EventThing::Cone, nykit::pose(at, 0, 0, 0, 1) });
            if (night > 0.4f && k % 2 == 0) {
                const float flick = 0.75f + 0.25f * std::sin(seconds * 23.0f + (float)k * 2.1f) * std::sin(seconds * 13.7f);
                EventLight l; l.pos = at + Vec3(0.25f, 0.15f, 0); l.color = Vec3(1.0f, 0.18f, 0.08f); l.power = 60.0f * flick; l.range = 7.0f;
                out.lights.push_back(l);
                EventPuff p; p.pos = l.pos + Vec3(0, 0.1f, 0); p.vel = Vec3(0.1f, 0.5f, 0); p.size = 0.35f; p.alpha = 0.16f; p.rnd = std::fmod(seconds + (float)k, 1.0f);
                out.puffs.push_back(p);
            }
        }
        if ((s.phase == FlowSite::Police || s.phase == FlowSite::Towing || s.phase == FlowSite::Sweeping) && lane && s.police) {
            EventPerson p;
            p.pos = constable(s); p.seed = s.seed; p.member = "the guard";
            const Vec3 back = m_net->laneDirAt({ s.link, s.dir, 0 }, 0.0f) * -1.0f;
            p.yaw = std::atan2(back.x, back.z);
            p.pose = s.phase == FlowSite::Sweeping ? EventPose::Folk : EventPose::Direct;
            p.hold = Vec3(0.3f, 1.3f, 6.0f);                 // of his own body
            out.people.push_back(p);
        }
        for (const FlowSite::Looker& w : s.lookers) {
            if (s.age < w.from || s.age > w.until || s.phase == FlowSite::Over) continue;
            static const FolkAct acts[5] = { FolkAct::ArmsFolded, FolkAct::Photo, FolkAct::Gaze, FolkAct::Talk, FolkAct::Phone };
            EventPerson p;
            p.pos = ground(w.at, 0.12f); p.yaw = w.yaw; p.seed = w.seed; p.act = acts[w.does];
            p.settle = saturate((s.age - w.from) * 0.8f);
            out.people.push_back(p);
        }
        // Steam from a radiator for the first half minute of a bad one.
        if (s.energy > 30000.0f && s.age < 40.0f && s.left)
            for (int k = 0; k < 3; ++k) {
                const float a = std::fmod(seconds * 0.6f + 0.33f * (float)k, 1.0f);
                EventPuff p; p.pos = s.pos + Vec3(0, 0.6f + 1.4f * a, 0); p.vel = Vec3(0.2f, 0.9f, 0); p.size = 0.4f + 0.7f * a; p.alpha = 0.22f * (1.0f - a); p.rnd = 0.33f * (float)k;
                out.puffs.push_back(p);
            }
    }
}

void FlowCrash::obstacles(std::vector<TrafficObstacle>& out) const {
    for (const FlowSite& s : m_sites)
        if ((s.phase == FlowSite::Police || s.phase == FlowSite::Towing) && s.police && s.link >= 0 && s.s0 < 1e8f && s.node < 0) {
            TrafficObstacle o; o.pos = constable(s); o.radius = 0.4f; o.id = 920000 + s.id % 1000; o.behind = true;
            out.push_back(o);
        }
}

} // namespace pm
