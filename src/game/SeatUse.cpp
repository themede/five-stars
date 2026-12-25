// See SeatUse.h.
#include "SeatUse.h"
#include "CarBody.h"
#include <algorithm>
#include <cmath>

namespace pm {

// ---------------------------------------------------------------- the way there
Vec3 SeatUse::approach(float dt, const CharacterState& who, const Pose& pose, int& gait) {
    if (!m_walk.on()) return Vec3();
    const Vec3 dir = m_walk.steer(dt, who.pos, gait);
    if (m_walk.lost()) { m_walk.stop(); return Vec3(); }
    if (!m_walk.there()) return dir;
    m_walk.stop();
    m_handOver = 0.0f;
    arrived(who, pose);
    return Vec3();
}

void SeatUse::handOver(float dt, Pose& pose) {
    if (m_handOver <= 0.0f || !m_rig) return;
    blendBodies(*m_rig, pose, m_pose, smoothstep01(m_handOver / 0.26f), pose);
    m_handOver -= dt;
}

// ----------------------------------------------------------- benches and chairs
bool nearestSeat(const std::vector<CityFixture>& all, const Vec3& from, float reach, SeatPlace& out,
                 Vec3& boxCentre, Vec3& boxHalf) {
    float best = reach;
    bool found = false;
    for (const CityFixture& f : all) {
        const bool bench = f.kind == FixtureKind::Bench;
        if ((!bench && f.kind != FixtureKind::Cafe) || lengthXZ(f.base - from) > reach + 1.5f) continue;
        const Vec3 fwd = f.out, right = cross(Vec3(0, 1, 0), f.out);
        auto offer = [&](SeatPlace s) {
            const float d = lengthXZ(s.clear - from);
            if (d >= best) return;
            best = d;
            out = s;
            boxCentre = f.base;
            // As the collision box of the set lies: along x, along z.
            const float w = bench ? 1.27f : 1.19f, dep = bench ? 0.35f : 0.52f;
            boxHalf = std::fabs(f.out.x) > 0.5f ? Vec3(dep, 0, w) : Vec3(w, 0, dep);
            found = true;
        };
        // The sizes are StreetFurniture.inl's: the slats and the backrest.
        if (bench) {
            for (float x : { 0.0f, -0.62f, 0.62f }) {
                SeatPlace s;
                s.at = f.base + right * x - fwd * 0.205f;
                s.yaw = std::atan2(fwd.x, fwd.z);
                s.height = 0.476f;
                s.depth = 0.51f;
                s.clear = f.base + right * x + fwd * 0.76f;
                offer(s);
            }
        } else {
            for (float side : { -1.0f, 1.0f }) {
                const Vec3 look = right * -side, chair = f.base + right * (0.87f * side);
                for (float end : { -1.0f, 1.0f }) {
                    SeatPlace s;
                    s.at = chair - look * 0.185f;
                    s.yaw = std::atan2(look.x, look.z);
                    s.height = 0.478f;
                    s.depth = 0.40f;
                    s.room = 0.55f;
                    s.clear = chair + look * 0.24f + fwd * (0.90f * end);
                    offer(s);
                }
            }
        }
    }
    return found;
}

void Rest::init(HumanRig* rig) {
    m_rig = rig;
    m_sit.init(rig);
    if (rig) m_pose.init(rig->skel);
}

bool Rest::begin(const std::vector<CityFixture>& all, const Vec3& feet, const NearSolids& around) {
    if (on() || !m_rig) return false;
    Vec3 c, h;
    if (!nearestSeat(all, feet, 2.6f, m_place, c, h)) return false;
    return m_walk.plan(feet, m_place.clear, c, 0.0f, h, around);
}

void Rest::arrived(const CharacterState& who, const Pose& pose) {
    m_place.at.y = m_place.clear.y = who.pos.y;
    m_sit.sit(m_place, who.pos, who.yaw, &pose);
}

void Rest::update(float dt) {
    m_sit.update(dt, m_pose);
    if (m_sit.consumeFinished()) done();
}

void Rest::leave() {
    if (walking()) { m_walk.stop(); return; }
    m_sit.stand();
    if (m_sit.consumeFinished()) done();
}

bool Rest::walkOff() {
    if (walking()) { m_walk.stop(); return true; }
    leave();
    return !m_sit.active();
}

// ---------------------------------------------------------------------- the cab
void CabRide::init(HumanRig* rig, CarKind kind, const Ground* ground) {
    m_rig = rig;
    m_kind = kind;
    m_ground = ground;
    m_spec = carChassis(kind);
    m_entry.init(rig);
    m_seat.init(rig);
    if (rig) { m_pose.init(rig->skel); m_seatPose.init(rig->skel); }
}

Doorway CabRide::doorway() const {
    const CarBody::CityDoor g = CarBody::cityDoor(m_kind, m_spec, false);
    const Cockpit pit = cockpitFor(m_spec.cgHeight, m_spec.cabinClearance(), m_spec.bodyWidth, true, m_spec.cabForward);
    const Quat q = Quat::rotY(m_yawCar);
    auto W = [&](const Vec3& p) { return m_at + rotate(q, p); };
    Doorway d;
    d.bodyRot = q;
    d.leftSide = false;
    d.standSpot = W(Vec3(g.grip.x + 0.42f, -m_spec.cgHeight, g.grip.z - 0.30f));
    d.groundY = m_ground ? m_ground->heightAt(d.standSpot.x, d.standSpot.z) : m_at.y - m_spec.cgHeight;
    d.standSpot.y = d.groundY;
    if (m_ground) { d.ground = &Ground::heightCb; d.groundUser = const_cast<Ground*>(m_ground); }
    d.hinge = W(Vec3(0.44f * m_spec.bodyWidth, 0, g.hingeZ));
    d.hingeAxis = Vec3(0, -1, 0);
    d.handleOuter = W(g.grip);
    d.handleInner = W(g.pull);
    d.sill = W(Vec3(g.sill.x, g.sill.y, pit.hip.z));
    d.floorY = W(Vec3(0, g.floorY, 0)).y;
    d.doorLen = g.hingeZ - g.rearZ;
    d.roofY = W(Vec3(0, g.roofY, 0)).y;
    d.roofIn = std::fabs(g.grip.x) - g.roofX;
    d.openAngle = std::min(std::min(1.10f, m_room), reachableOpening(d));
    return d;
}

bool CabRide::begin(const Vec3& feet, const NearSolids& around) {
    if (on() || !m_rig) return false;
    m_room = 2.0f;
    const Doorway d = doorway();
    // The cab itself is among the cars, and is not in its own way.
    std::vector<MovingHull> cars;
    if (around.cars)
        for (const MovingHull& h : *around.cars)
            if (lengthXZ(h.center - m_at) > 0.5f) cars.push_back(h);
    const NearSolids rest{ around.blocks, &cars };
    m_room = rest.doorRoom(d);
    if (m_room < 0.62f || !rest.free(d.standSpot, 0.20f)) return false;
    return m_walk.plan(feet, d.standSpot, m_at, m_yawCar, Vec3(0.5f * m_spec.bodyWidth, 0, 0.5f * m_spec.bodyLength), rest);
}

void CabRide::arrived(const CharacterState& who, const Pose& pose) {
    m_entry.beginEnter(doorway(), who.pos, who.yaw, &pose, who.velocity);
}

void CabRide::update(float dt) {
    if (dt > 1.0e-4f) {
        const Vec3 v = m_moved ? (m_at - m_last) / dt : Vec3();
        // The stub of a cab goes from nothing to its speed in one frame.
        m_accel = lerp(m_accel, clampLength((v - m_vel) / std::max(dt, 0.25f), 5.0f), saturate(dt * 5.0f));
        m_vel = v;
    }
    m_last = m_at;
    m_moved = true;
    if (!m_rig || (!holds() && m_entry.doorAngle() <= 0.0f)) return;
    const Cockpit k = cockpitFor(m_spec.cgHeight, m_spec.cabinClearance(), m_spec.bodyWidth, true, m_spec.cabForward);
    const Quat q = Quat::rotY(m_yawCar);
    auto W = [&](const Vec3& p) { return m_at + rotate(q, p); };
    SeatRig s;
    s.bodyRot = q;
    s.hip = W(Vec3(-k.hip.x, k.hip.y, k.hip.z));
    s.pedal[0] = W(Vec3(-k.hip.x - 0.11f, k.pedal[0].y + 0.06f, k.pedal[0].z - 0.06f));
    s.pedal[1] = W(Vec3(-k.hip.x + 0.11f, k.pedal[0].y + 0.06f, k.pedal[0].z - 0.02f));
    s.wheel = false;
    s.footPitch = 0.1f;
    s.elbows = true;
    s.accel = m_accel;
    const bool was = holds();
    m_seat.update(s, dt, m_seatPose);
    if (m_entry.active() || !m_in) {
        Pose none;
        const bool move = m_entry.active();
        m_entry.update(dt, doorway(), s, m_seatPose, move ? m_pose : none);
        m_in = m_entry.inSeat();
    }
    if (m_in && !m_entry.active()) m_pose = m_seatPose;
    if (was && !holds()) { m_entry.consumeFinished(); done(); }
}

Vec3 CabRide::feet() const {
    if (m_entry.active()) return m_entry.feet();
    if (!m_in) return m_entry.feet();
    Vec3 p = m_at + rotate(Quat::rotY(m_yawCar), Vec3(0.42f, 0, -0.25f));
    p.y = m_at.y - m_spec.cgHeight;
    return p;
}

void CabRide::leave() {
    if (walking()) { m_walk.stop(); return; }
    if (m_entry.active()) { if (m_entry.cancel()) { m_in = false; m_entry.consumeFinished(); done(); } return; }
    if (!m_in) return;
    const Pose now = m_pose;
    m_room = 2.0f;
    m_entry.beginExit(doorway(), &now);
    m_in = false;
}

bool CabRide::walkOff() {
    if (walking()) { m_walk.stop(); return true; }
    if (!m_entry.active() || !m_entry.canWalkOff()) return false;
    leave();
    return true;
}

} // namespace pm
