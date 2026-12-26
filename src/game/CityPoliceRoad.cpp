// Cars: who gets out of them, what the player does at the wheel, roads closed before him. See CityPoliceWorks.h.
#include "CityPoliceWorks.h"
#include "../world/NyRelief.h"
#include <algorithm>
#include <cmath>

namespace pm {

const PolicePatrol* PoliceWorks::patrol(int unit) const {
    for (int i = 0; i < feed.carCount; ++i) if (feed.cars[i].unit == unit) return &feed.cars[i];
    return nullptr;
}
const PolicePatrol* PoliceWorks::patrolNear(const Vec3& p, float within, WagonKind kind, bool standing) const {
    const PolicePatrol* best = nullptr;
    float least = within;
    for (int i = 0; i < feed.carCount; ++i) {
        const PolicePatrol& c = feed.cars[i];
        if (c.kind != kind || (standing && c.speed > .4f)) continue;
        if (const float d = lengthXZ(c.pos - p); d < least) { least = d; best = &c; }
    }
    return best;
}
bool PoliceWorks::crewOut(const PolicePatrol& c, int most) {
    for (const CarOut& o : carsOut) if (o.unit == c.unit) return false;
    const Vec3 right(std::cos(c.yaw), 0, -std::sin(c.yaw));
    int n = 0;
    for (int k = 0; k < most; ++k) {
        Vec3 p = c.pos + right * (k ? -1.45f : 1.45f);
        p.y = 0.0f;
        if (!ground.settle(p, .32f, 1.4f)) continue;
        const int id = enlist(PoliceRole::Patrol, p, c.yaw);
        man(id).car = c.unit; man(id).part = PolicePart::Comb; man(id).clock = 99.0f;
        ++n;
    }
    if (n) carsOut.push_back({ c.unit, 90.0f });
    return n > 0;
}
void PoliceWorks::crewBack(PoliceMan& m) {
    const PolicePatrol* c = patrol(m.car);
    if (!c || c->speed > .6f) { m.car = -1; return; }       // it has driven off without him: he walks
    const Vec3 right(std::cos(c->yaw), 0, -std::sin(c->yaw)), a = c->pos + right * 1.5f, b = c->pos - right * 1.5f;
    const Vec3 door = lengthSq(a - m.pos) < lengthSq(b - m.pos) ? a : b;
    if (lengthXZ(door - m.pos) < 1.0f) { dismiss(m.id); return; }
    if (m.lost) { m.car = -1; m.lost = false; return; }
    if (!m.going || lengthXZ(m.goal - door) > 1.5f) { const bool l = m.leaving; go(m.id, Vec3(door.x, 0, door.z), 1.6f, .8f); m.leaving = l; }
}

// ---- the player at the wheel ------------------------------------------------------------------------------
void PoliceWorks::driverStep() {
    driveIn = std::max(0.0f, driveIn - kDt); redIn = std::max(0.0f, redIn - kDt);
    if (!feed.driving || feed.carSpeed < 2.5f || stance >= PoliceStance::Word) { pullFor = pullStill = 0.0f; redLink = -1; return; }
    const int link = roads->nearestLink(you, .5f);
    const Vec3 way = normalizeSafe(Vec3(youVel.x, 0, youVel.z), Vec3(std::sin(youYaw), 0, std::cos(youYaw)));
    // Over the stop line while it shows red: he was on a road's lanes, now he is in the junction.
    if (link >= 0 && !roads->link(link).fast()) {
        const RoadLink& l = roads->link(link);
        float s = 0.0f, side = 0.0f;
        roads->project(link, you, s, side);
        const bool onward = dot(way, l.dir) > 0.0f;
        const float to = onward ? l.length - l.trim[1] - s : s - l.trim[0];
        const int node = onward ? l.b : l.a;
        if (to > 0.0f && to < 9.0f && std::fabs(dot(way, l.dir)) > .7f) redLink = roads->node(node).signalled && roads->light(node, link) == Light::Red ? link : -1;
        if (to < -1.5f && to > -7.0f && redLink == link && redIn <= 0.0f && feed.carSpeed > 3.0f) { act(PoliceAct::RedLight, you, 1.0f); redIn = 12.0f; redLink = -1; }
        const bool fast = feed.carSpeed > l.speed * 1.55f;
        pullFor = fast ? pullFor + kDt : 0.0f;
        if (pullFor > 1.5f && driveIn <= 0.0f) { act(PoliceAct::Speeding, you, saturate(feed.carSpeed / (l.speed * 2.5f)) + .4f); driveIn = 14.0f; pullFor = 0.0f; }
        // Against the arrows, or on the others' side.
        const int own = onward ? 0 : 1;
        const bool wrong = std::fabs(dot(way, l.dir)) > .8f && s > l.trim[0] && s < l.length - l.trim[1] && (l.lanes[own] == 0 || (l.lanes[1 - own] > 0 && side * (onward ? 1.0f : -1.0f) < -1.4f));
        pullStill = wrong ? pullStill + kDt : 0.0f;
        if (pullStill > 2.2f && driveIn <= 0.0f) { act(PoliceAct::WrongWay, you, 1.0f); driveIn = 14.0f; pullStill = 0.0f; }
    } else pullFor = pullStill = 0.0f;
    // Where people walk. Not the mere kerb: a wheel on it is a bad driver, not a crime.
    pavementFor = !ground.onRoad(you) && you.y < 1.0f && youRoom < 0 ? pavementFor + kDt : 0.0f;
    if (pavementFor > .7f && feed.carSpeed > 4.0f && driveIn <= 0.0f) { act(PoliceAct::PavementDrive, you, 1.0f); driveIn = 10.0f; pavementFor = 0.0f; }
}

// ---- roads closed ---------------------------------------------------------------------------------------------
bool PoliceWorks::blockAhead() {
    const Vec3 way = normalizeSafe(Vec3(lastVel.x, 0, lastVel.z), Vec3());
    if (lengthSq(way) < .5f) return false;
    static thread_local std::vector<int> links;
    links.clear();
    roads->linksNear(last + way * 150.0f, 75.0f, links);
    int best = -1;
    float cost = 1e9f;
    Vec3 at;
    for (int i : links) {
        const RoadLink& l = roads->link(i);
        if (l.fast() || l.length < 45.0f || std::fabs(dot(l.dir, way)) < .8f) continue;
        const Vec3 mid = lerp(roads->node(l.a).pos, roads->node(l.b).pos, .5f), d = mid - last;
        const float along = dot(d, way);
        if (along < 80.0f || along > 230.0f || lengthXZ(mid - you) < 75.0f || looked(mid)) continue;
        if (NyRelief::raised(mid, 14.0f)) continue;      // relief: not ready for a slope
        bool taken = false;
        for (const PoliceBlock& b : blocks) taken |= b.on && b.link == i;
        // Nobody else's traffic is caught between the barriers.
        for (int k = 0; k < feed.trafficCount; ++k) taken |= lengthXZ(feed.traffic[k].pos - mid) < 9.0f;
        const float c = lengthXZ(d - way * along) + .2f * std::fabs(along - 110.0f);
        if (!taken && c < 34.0f && c < cost) { cost = c; best = i; at = mid; }
    }
    if (best < 0) return false;
    const RoadLink& l = roads->link(best);
    PoliceBlock b;
    b.on = true; b.link = best; b.at = at; b.half = l.halfWidth(); b.fwd = l.dir * (dot(l.dir, way) > 0 ? 1.0f : -1.0f);
    // Two stand behind it, one at each pavement.
    const Vec3 right(b.fwd.z, 0, -b.fwd.x);
    for (int k = 0; k < 2; ++k) {
        Vec3 p = at + b.fwd * 4.5f + right * ((b.half - 1.2f) * (k ? 1.0f : -1.0f));
        if (!ground.settle(p, .32f, 1.5f)) continue;
        const int id = enlist(PoliceRole::Guard, p, policeYaw(p, p - b.fwd));
        man(id).act = FolkAct::OnHips; man(id).vest = true;
        b.men.push_back(id);
    }
    for (PoliceBlock& o : blocks) if (!o.on) { o = b; b.on = false; break; }
    if (b.on) blocks.push_back(b);
    onAir(PoliceSay::AirBlock, -1, at, lastVel);
    if (!b.men.empty()) onAir(PoliceSay::AirBlockSet, b.men[0], at, lastVel, 2.0f);
    return true;
}
void PoliceWorks::roadStep() {
    for (CarOut& c : carsOut) c.until -= kDt;
    carsOut.erase(std::remove_if(carsOut.begin(), carsOut.end(), [](const CarOut& c) { return c.until <= 0.0f; }), carsOut.end());
    driverStep();
    if ((stance == PoliceStance::Hunt || (stance == PoliceStance::Search && blind < 12.0f)) && level >= 3 && feed.driving && feed.carSpeed > 6.0f) {
        if ((blockIn -= kDt) <= 0.0f) blockIn = blockAhead() ? 22.0f : 2.0f;
    } else blockIn = std::max(blockIn, 5.0f);
    shut.clear();
    for (PoliceBlock& b : blocks) {
        if (!b.on) continue;
        b.age += kDt;
        const bool behind = dot(b.at - you, youVel) < 0.0f && lengthXZ(b.at - you) > 70.0f;
        if (b.gone > 0.0f || behind || b.age > 90.0f) b.gone += kDt;
        if (b.gone > 3.0f && !looked(b.at) && lengthXZ(b.at - you) > 45.0f) {
            for (int id : b.men) if (valid(id) && man(id).role == PoliceRole::Guard) { if (looked(man(id).pos)) release(man(id)); else dismiss(id); }
            b = PoliceBlock();
            continue;
        }
        // They point, they wave, they step back when he comes on.
        for (int id : b.men) {
            if (!valid(id) || !man(id).up()) continue;
            PoliceMan& m = man(id);
            if (m.part != PolicePart::None) continue;
            const float away = lengthXZ(you - m.pos);
            m.face = away < 60.0f ? PoliceMan::kYou : -9;
            m.does = away < 45.0f && feed.driving ? PoliceDo::Halt : PoliceDo::Nothing;
            if (!feed.driving && away < 16.0f && m.knows && m.seeing && level > 0) { m.part = PolicePart::Chase; m.role = PoliceRole::Patrol; m.breath = 1.0f; }
        }
        shut.push_back(b.link);
    }
    std::sort(shut.begin(), shut.end());
}
void PoliceWorks::blockScene(EventScene& s) const {
    for (const PoliceBlock& b : blocks) {
        if (!b.on || lengthXZ(b.at - you) > 330.0f) continue;
        const Vec3 right(b.fwd.z, 0, -b.fwd.x);
        const float yaw = std::atan2(b.fwd.x, b.fwd.z);
        // Two cars nose to nose across the road, a gap at one kerb that a careful man gets through on foot.
        for (int k = 0; k < 2; ++k) {
            const float side = k ? 1.0f : -1.0f;
            if (b.half < 4.8f && k) break;
            EventWagon w;
            w.kind = WagonKind::PoliceCar; w.look = 0;
            w.state.pos = b.at + right * (b.half < 4.8f ? 0.0f : side * 2.65f) + b.fwd * (.35f * side);
            w.state.yaw = wrapPi(yaw + side * (PI * .5f + .22f)); w.state.clock = (float)std::fmod(t + 2.0 * k, 840.0); w.state.flash = true; w.state.lamps = true;
            s.wagons.push_back(w);
            const WagonSize& z = wagonSize(WagonKind::PoliceCar);
            const float c = std::fabs(std::cos(w.state.yaw)), n = std::fabs(std::sin(w.state.yaw));
            s.solids.push_back({ w.state.pos + Vec3(0, .7f, 0), Vec3(.92f * (z.half * n + z.wide * c), .7f, .92f * (z.half * c + z.wide * n)) });
            const int on = wagonFlash(w.state.clock);
            if (on) s.lights.push_back({ w.state.pos + Vec3(0, 1.7f, 0), on == 1 ? Vec3(1, .08f, .05f) : Vec3(.1f, .25f, 1), 90.0f, 16.0f, Vec3(), 0.0f });
        }
        const int n = std::max(1, (int)((2.0f * b.half) / 2.7f));
        for (int k = 0; k < n; ++k) {
            const Vec3 p = b.at - b.fwd * 5.5f + right * (((float)k - .5f * (float)(n - 1)) * 2.7f);
            s.things.push_back({ EventThing::Barrier, matFromQuatPos(Quat::rotY(yaw), p) });
            s.solids.push_back({ p + Vec3(0, .5f, 0), Vec3(std::fabs(right.x) * 1.2f + .15f, .5f, std::fabs(right.z) * 1.2f + .15f) });
        }
        for (int k = -2; k <= 2; ++k) s.things.push_back({ EventThing::Cone, matFromQuatPos(Quat::rotY(0), b.at - b.fwd * (10.0f + 1.6f * (float)(k + 2)) + right * (b.half - .8f - .5f * (float)(k + 2))) });
    }
}

} // namespace pm
