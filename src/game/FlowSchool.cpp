#include "FlowSchool.h"
#include "CityService.h"
#include "Traffic.h"
#include "../world/LandHeight.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {
// A step to the side or along the street: as high over the ground there as it was at `from`.
Vec3 level(Vec3 p, const Vec3& from) { p.y += Land::streetAt(p.x, p.z) - Land::streetAt(from.x, from.z); return p; }
}

void FlowSchool::update(Traffic& t, const CityService& service, const Vec3& eye, float hour, float dt) {
    for (FlowSchoolStop& s : m_stops) s.seen = false;
    const auto& units = service.units();
    for (int i = 0; i < (int)units.size(); ++i) {
        const ServiceUnit& u = units[(size_t)i];
        if (u.kind != WagonKind::SchoolBus || u.doing != ServiceDoing::Standing || !u.beacon) continue;
        FlowSchoolStop* s = nullptr;
        for (FlowSchoolStop& o : m_stops) if (o.unit == i) s = &o;
        if (!s) {
            const Vec3 way(std::sin(u.state.yaw), 0, std::cos(u.state.yaw)), right(way.z, 0, -way.x);
            FlowSchoolStop n;
            n.unit = i; n.morning = hour < 12.0f;
            std::vector<int> near_;
            m_net->linksNear(u.state.pos, 7.0f, near_);
            for (int li : near_) {
                const RoadLink& L = m_net->link(li);
                if (L.fast() || std::fabs(dot(L.dir, way)) < 0.95f) continue;
                n.lane = { li, dot(L.dir, way) > 0.0f ? 0 : 1, 0 };
            }
            if (!n.lane.valid()) continue;
            const Vec3 zero = m_net->lanePoint(n.lane, 0.0f);
            n.s = dot(u.state.pos - zero, m_net->laneDirAt(n.lane, 0.0f));
            n.door = level(u.state.pos + way * (wagonSize(u.kind).half - 1.1f) + right * (wagonSize(u.kind).wide + 0.35f), u.state.pos);
            const RoadLink& L = m_net->link(n.lane.link);
            const float across = std::fabs(dot(u.state.pos - m_net->node(L.a).pos, right)), kerb = std::max(L.halfWidth() - across, wagonSize(u.kind).wide + 0.6f);
            const int many = 2 + (int)(roll() * 5.0f), grown = 1 + (int)(roll() * 2.0f);
            for (int k = 0; k < many + grown; ++k) {
                FlowSchoolStop::Child c;
                c.grown = k >= many; c.size = c.grown ? 1.0f : 0.66f + 0.2f * roll(); c.seed = (uint32_t)(roll() * 1e9f) | 1u;
                // In a row back from the door, the grown-ups behind them.
                c.kerb = u.state.pos + way * (wagonSize(u.kind).half - 1.3f - 0.75f * (float)(c.grown ? 2 * (k - many) + 1 : k)) + right * (kerb + (c.grown ? 2.1f : 0.8f) + 0.2f * roll());
                c.kerb.y = u.state.pos.y + 0.15f;
                c.kerb = level(c.kerb, u.state.pos);
                c.at = 2.0f + 1.7f * (float)k;
                c.aboard = !c.grown && !n.morning;
                c.pos = c.aboard ? n.door : c.kerb;
                c.yaw = std::atan2(-right.x, -right.z);
                n.all.push_back(c);
            }
            m_stops.push_back(n);
            s = &m_stops.back();
            ++counts.stops; counts.children += many;
        }
        s->seen = true;
        s->lamps = u.beacon && u.working;
    }
    for (size_t k = 0; k < m_stops.size();) {
        FlowSchoolStop& s = m_stops[k];
        s.clock += dt;
        if (!s.seen) s.lamps = false;
        const Vec3 way = m_net->laneDirAt(s.lane, 0.0f);
        bool gone = true;
        for (FlowSchoolStop::Child& c : s.all) {
            c.speed = 0.0f;
            const auto walk = [&](const Vec3& to, float v) {
                const Vec3 e(to.x - c.pos.x, 0, to.z - c.pos.z);
                const float left = lengthXZ(e), go = std::min(v * dt, left), high = Land::over(c.pos);
                if (left > 0.03f) { c.pos += e * (go / left); c.yaw = dampAngle(c.yaw, std::atan2(e.x, e.z), 8.0f, dt); c.travel += go; c.speed = v; }
                c.pos.y = damp(high, Land::over(to), 6.0f, dt) + Land::streetAt(c.pos.x, c.pos.z);
                return left < 0.08f;
            };
            const bool may = s.clock > c.at;
            if (!c.grown && s.morning && s.seen && !c.aboard && may) { if (walk(s.door, 1.25f)) c.aboard = true; }
            else if (!c.grown && !s.morning && may) { if (c.aboard) { c.aboard = false; c.pos = s.door; } if (s.seen) walk(c.kerb, 1.2f); }
            // It has gone: they go too, the small ones beside the big ones.
            if (!s.seen && !c.aboard) walk(level(c.pos + way * ((s.unit & 1) ? 2.0f : -2.0f), c.pos), c.grown ? 1.25f : 1.3f);
            if (!c.aboard && !(lengthXZ(c.pos - eye) > 60.0f && !s.seen)) gone = false;
        }
        // Nobody walks on into the next street: at its corner they are out of the story.
        if (!s.seen && (gone || s.clock > 90.0f)) { m_stops[k] = std::move(m_stops.back()); m_stops.pop_back(); continue; }
        if (s.lamps && m_net->link(s.lane.link).median < 1.0f) {
            const float len = m_net->laneLength(s.lane);
            for (int d = 0; d < 2; ++d)
                for (int i = 0; i < m_net->lanesOn(s.lane.link, d == 0 ? s.lane.dir : 1 - s.lane.dir); ++i)
                    for (int j : t.inLane({ s.lane.link, d == 0 ? s.lane.dir : 1 - s.lane.dir, i })) {
                        if (j < 0 || j >= t.count()) continue;
                        TrafficCar& c = t.car(j);
                        const float at = (d == 0 ? s.s : len - s.s) - 6.0f - 6.0f - c.halfLength, left = at - c.s;
                        // One in fifty has not seen it, or says so.
                        if (left < 0.13f * c.speed * c.speed || left > 60.0f || c.id % 50u == 7u) continue;
                        if (c.order.stop < 0.0f || at < c.order.stop) { c.order.stop = at; c.order.waits = true; if (c.speed < 0.3f && left < 2.0f) ++counts.held; }
                    }
        }
        ++k;
    }
}

void FlowSchool::scene(EventScene& out) const {
    static const FolkAct waits[4] = { FolkAct::Strap, FolkAct::Talk, FolkAct::Gaze, FolkAct::Phone };
    for (const FlowSchoolStop& s : m_stops)
        for (const FlowSchoolStop::Child& c : s.all) {
            if (c.aboard) continue;
            EventPerson p;
            p.pos = c.pos; p.yaw = c.yaw; p.seed = c.seed; p.scale = c.size; p.travel = c.travel; p.speed = c.speed;
            if (c.speed > 0.1f) p.pose = EventPose::Walk; else p.act = waits[c.seed % (c.grown ? 4u : 3u)];
            if (c.grown) p.member = c.seed & 4u ? "a mother" : "a father";
            out.people.push_back(p);
        }
}

} // namespace pm
