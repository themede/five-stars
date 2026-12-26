#include "ChatterBody.h"
#include "../world/LandHeight.h"
#include "FolkBody.h"
#include "../world/NewYork.h"
#include "../world/StandTops.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {
using folk::Body;
using folk::unit;
using folk::wander;

Vec3 heading(float yaw) { return Vec3(std::sin(yaw), 0, std::cos(yaw)); }
bool walksOff(ChatDo d) { return d == ChatDo::Flee || d == ChatDo::Gather || d == ChatDo::HelpUp || d == ChatDo::StepAside; }
// Those who hold still for it; a glance and a quicker step need no holding.
bool takes(ChatDo d) { return d != ChatDo::None && d != ChatDo::Look && d != ChatDo::Hurry; }
constexpr float kFade = 0.32f;

void handsUp(Body& b) {
    b.stand(b.idle(0.11f));
    b.spine(-0.03f, 0.0f, 0.0f, 0.05f);
    b.head(0.10f * wander(b.t, b.seed + 3, 0.5f), 0.02f);
    for (int i = 0; i < 2; ++i) {
        const float e = Body::sign(i), shake = 0.008f * wander(b.t, b.seed + 5u + (uint32_t)i, 3.1f);
        b.reach(i, Vec3(e * (0.33f + shake), 1.80f + 0.03f * unit(b.seed, 9) + shake, 0.13f), Vec3(-e * 0.05f, 1.0f, 0.05f), Vec3(0, 0.05f, 1.0f),
            Vec3(e, -0.55f, -0.15f));
    }
}
// On the haunches, small, the arms over the head.
void duck(Body& b) {
    const float ay = b.r.ankleHeight, quake = 0.004f * wander(b.t, b.seed + 7, 4.0f);
    b.pelvis(Vec3(quake, 0.415f, -0.17f), Quat::rotX(0.42f));
    // One foot is flat, the other on its ball, as one sits down in a hurry.
    b.leg(0, Vec3(-0.13f, ay, 0.05f), 0.0f, -0.22f, Vec3(-0.30f, 0.45f, 1.0f));
    b.leg(1, Vec3(0.13f, ay + 0.075f, -0.13f), 0.65f, 0.18f, Vec3(0.26f, 0.35f, 1.0f));
    b.spine(0.62f, 0.05f * wander(b.t, b.seed + 8, 0.6f));
    b.head(0.12f * wander(b.t, b.seed + 9, 0.4f), 0.82f);
    const Vec3 h = b.at(b.r.head);
    const Quat q = b.rot(b.r.head);
    for (int i = 0; i < 2; ++i) {
        const float e = Body::sign(i);
        b.reach(i, h + rotate(q, Vec3(e * 0.065f, 0.135f, -0.095f)), rotate(q, Vec3(-e * 0.75f, 0.15f, -0.55f)), rotate(q, Vec3(-e * 0.15f, -0.65f,
            0.75f)), rotate(q, Vec3(e * 1.0f, 0.15f, 0.65f)));
    }
}
// Bent over somebody on the ground, both hands down to them.
void help(Body& b) {
    const float ay = b.r.ankleHeight, tug = 0.5f + 0.5f * wander(b.t, b.seed + 11, 0.28f);
    const Vec3 l(-0.14f, ay, 0.16f), r(0.13f, ay, -0.20f);
    const Quat q = Quat::rotX(0.55f);
    Vec3 hips(0.0f, 0.0f, -0.20f);
    hips.y = b.hipsOver(hips, q, l, r) - 0.20f + 0.05f * tug;
    b.pelvis(hips, q);
    b.leg(0, l, 0.0f, -0.12f, Vec3(-0.12f, 0, 1));
    b.leg(1, r, 0.0f, 0.25f, Vec3(0.20f, 0, 1));
    b.spine(0.40f);
    b.head(0.10f * wander(b.t, b.seed + 12, 0.3f), 0.60f);
    for (int i = 0; i < 2; ++i) {
        const float e = Body::sign(i);
        b.reach(i, b.within(i, Vec3(e * 0.15f, 0.52f + 0.10f * tug, 0.55f)), Vec3(-e * 0.15f, -0.75f, 0.65f), Vec3(-e * 0.8f, 0.45f, 0.2f),
            Vec3(e * 0.6f, -0.3f, -0.8f));
    }
}
} // namespace

void ChatterBody::pose(Pose p, float t, const FolkWho& who, FolkPose& out) {
    static const FolkFit none;
    Body b(out, t, who, none);
    if (p == Pose::HandsUp) handsUp(b); else if (p == Pose::Duck) duck(b); else if (p == Pose::Help) help(b); else folk::poseStand(b, FolkAct::Stand);
}

void ChatterBody::turnHead(FolkPose& p, float yaw, float pitch) {
    const HumanRig& r = folkRig();
    yaw = clampf(yaw, -1.2f, 1.2f); pitch = clampf(pitch, -0.6f, 0.6f);
    if (std::fabs(yaw) + std::fabs(pitch) < 0.01f) return;
    // The neck takes a third of it, the head the rest; whatever hangs on them goes along.
    for (int k = 0; k < 2; ++k) {
        const int from = k ? r.head : r.neck;
        const Quat q = Quat::rotY(yaw * (k ? 0.65f : 0.35f)) * Quat::rotX(pitch * (k ? 0.65f : 0.35f));
        const Vec3 at = p.pose.worldPos[(size_t)from];
        for (int i = from; i < kHumanSkinBoneCount; ++i) {
            int up = i;
            while (up > from) up = r.skel.bones[(size_t)up].parent;
            if (up != from) continue;
            p.pose.worldPos[(size_t)i] = at + rotate(q, p.pose.worldPos[(size_t)i] - at);
            p.pose.worldRot[(size_t)i] = q * p.pose.worldRot[(size_t)i];
        }
    }
}

void ChatterBody::init(const HumanRig& mesh, const StandTops& tops, uint32_t salt) {
    m_mesh = mesh; m_tops = &tops; m_salt = salt;
    m_held.clear();
}

// A shop's front is a wall with one opening as high as a person: that is the door.
void ChatterBody::findDoors(const NewYork& city) {
    if (!m_tops) return;
    for (const NyShopLot& l : city.shopLots()) {
        const Vec3 o = l.out, along(std::fabs(o.z), 0, std::fabs(o.x));
        const Vec3 mid(0.5f * (l.at.x0 + l.at.x1), 0, 0.5f * (l.at.z0 + l.at.z1));
        const float deep = std::fabs(o.x) > 0.5f ? 0.5f * (l.at.x1 - l.at.x0) : 0.5f * (l.at.z1 - l.at.z0), wide = std::fabs(o.x) > 0.5f
            ? 0.5f * (l.at.z1 - l.at.z0) : 0.5f * (l.at.x1 - l.at.x0);
        float open = 0.0f, best = 0.0f, where = 0.0f;
        for (float a = -wide + 0.2f; a <= wide - 0.2f; a += 0.1f) {
            const Vec3 in = mid + along * a + o * (deep - 0.9f), out = mid + along * a + o * (deep + 0.5f);
            const bool shut = m_tops->wallBetween(in.x, in.z, out.x, out.z, 0.5f) || m_tops->wallBetween(in.x, in.z, out.x, out.z, 1.5f);
            open = shut ? 0.0f : open + 0.1f;
            if (open > best) { best = open; where = a - 0.5f * open + 0.05f; }
        }
        if (best >= 0.7f && best < 2.6f) m_doors.push_back(mid + along * where + o * deep);
    }
}

// relief: a height over the ground of the place, as the plan has it.
static float over(const Vec3& p) { return p.y - Land::floorAt(p.x, p.z); }

float ChatterBody::Floor::under(float x, float z, float near_) const {
    // relief: people are where they are, ways and tops lie on the plan.
    const float lie = Land::floorAt(x, z);
    if (level || !tops) return flat + (lie - Land::floorAt(at.x, at.z));
    near_ -= lie;
    float y = 0.0f;
    const bool on = tops->below(x, z, near_ + 0.36f, y), ground = !tops->noGround(x, z, near_) && near_ > -0.36f;
    if (on) return (ground ? std::max(y, 0.0f) : y) + lie;
    return (ground ? 0.0f : near_) + lie;
}

// ==================================== on their way ====================================
// The way nearest to somebody, out of those of the hall they are in.
bool ChatterBody::findWay(const Folk& folk, const Folk::Person& p, Held& h) const {
    const FolkPlan& plan = folk.plan();
    if (h.walked && p.path >= 0 && p.path < (int)plan.paths.size()) { h.path = p.path; h.s = p.s; h.side = p.dir * p.side; h.dir = 1.0f;
        return true; }
    if (p.hall < 0 || p.hall >= (int)plan.rooms.size()) return false;
    const FolkRoom& r = plan.rooms[(size_t)p.hall];
    float best = 4.0f;
    for (int i = r.path0; i < r.path0 + r.paths && i < (int)plan.paths.size(); ++i) {
        const FolkWay& w = plan.paths[(size_t)i].way;
        for (size_t k = 0; k < w.at.size(); ++k) {
            const Vec3 e = plan.paths[(size_t)i].real(w.at[k].p) - p.pos;
            const float d = lengthXZ(e) + 2.0f * std::fabs(e.y);
            if (d < best) { best = d; h.path = i; h.s = w.long_ * (float)k / (float)std::max(w.at.size() - 1, (size_t)1); }
        }
    }
    if (h.path < 0) return false;
    Vec3 d;
    const FolkNode at = plan.paths[(size_t)h.path].way.spot(h.s, &d);
    h.side = clampf(dot(p.pos - at.p, Vec3(d.z, 0, -d.x)), -at.left, at.right);
    h.dir = 1.0f;
    return true;
}

// `side` is kept to the right of the way's own direction, whichever way one runs.
bool ChatterBody::along(const Folk& folk, Folk::Person& p, Held& h, float pace, const ChatBodyFeed& f, float dt) {
    const FolkWay& way = folk.plan().paths[(size_t)h.path].way;
    // No further than the kerb, unless already in the road.
    float room = way.ring ? 1e6f : h.dir > 0 ? way.long_ - h.s : h.s;
    for (const FolkWay::Gate& g : way.gates) {
        const float to = h.dir > 0 ? g.a - h.s : h.s - g.b;
        if (to > -0.05f) room = std::min(room, std::max(to - 0.3f, 0.0f));
    }
    h.speed = std::min(h.speed + 4.5f * dt, std::min(pace, 0.4f + 2.2f * room));
    if (room < 0.15f) { h.speed = 0.0f; return false; }
    Vec3 d0;
    const FolkNode here = way.spot(h.s, &d0);
    const Vec3 r0(d0.z, 0, -d0.x), go = d0 * h.dir;
    // Round whoever stands there; past the player with a whole arm between.
    float want = h.side;
    auto pass = [&](const Vec3& o, float wide) {
        const Vec3 e = o - p.pos;
        const float a = dot(e, go), b = dot(e, r0);
        if (std::fabs(e.y) > 1.2f || a < -0.2f || a > 1.4f + 0.7f * h.speed || std::fabs(b) > wide) return;
        const float right = h.side + b + wide, left = h.side + b - wide;
        if (right <= here.right && (left < -here.left || std::fabs(right - h.side) <= std::fabs(left - h.side))) want = right;
        else if (left >= -here.left) want = left;
        else if (a > 0.0f && a < 0.9f) h.speed = std::min(h.speed, 0.4f);
    };
    for (const auto& o : folk.people()) if (o.get() != &p && !o->rides && std::fabs(o->pos.x - p.pos.x) < 4.0f &&
        std::fabs(o->pos.z - p.pos.z) < 4.0f) pass(o->pos, 0.55f);
    if (f.afoot) pass(f.player, 0.75f);
    want = clampf(want, -here.left, here.right);
    h.side += clampf(want - h.side, -1.6f * dt, 1.6f * dt) * saturate(h.speed);
    h.s += h.dir * h.speed * dt;
    if (way.ring) h.s -= way.long_ * std::floor(h.s / way.long_); else h.s = clampf(h.s, 0.0f, way.long_);
    Vec3 d;
    const FolkNode now = way.spot(h.s, &d);
    const Vec3 at = now.p + Vec3(d.z, 0, -d.x) * clampf(h.side, -now.left, now.right);
    Vec3 e = at - p.pos;
    e.y = 0.0f;
    const float l = length(e), most = (1.15f * h.speed + 0.5f) * dt;
    if (l > most) e = e * (most / l);
    const Vec3 vel = dt > 1e-5f ? e * (1.0f / dt) : Vec3();
    p.pos = folk.plan().paths[(size_t)h.path].real(Vec3(p.pos.x + e.x, now.p.y, p.pos.z + e.z));
    const float to = lengthXZ(vel) > 0.3f ? std::atan2(vel.x, vel.z) : p.yaw;
    p.yaw = wrapPi(p.yaw + clampf(wrapPi(to - p.yaw), -6.0f * dt, 6.0f * dt));
    Floor floor;
    floor.tops = m_tops; floor.level = way.level; floor.flat = p.pos.y; floor.at = p.pos;
    p.feet.step(dt, p.pos, p.yaw, vel, floor);
    return true;
}

// Whatever one is told to do, one does not do it in the middle of a crossing.
bool ChatterBody::offRoad(const Folk& folk, Folk::Person& p, Held& h, const ChatBodyFeed& f, float dt) {
    if (h.path < 0) return false;
    for (const FolkWay::Gate& g : folk.plan().paths[(size_t)h.path].way.gates) {
        if (h.s <= g.a || h.s >= g.b) continue;
        h.dir = h.s - g.a < g.b - h.s ? -1.0f : 1.0f;
        return along(folk, p, h, 2.8f, f, dt);
    }
    return false;
}

bool ChatterBody::step(Folk::Person& p, Held& h, const Vec3& to, float pace, float dt) {
    Vec3 e = to - p.pos;
    e.y = 0.0f;
    const float l = length(e);
    Floor floor;
    floor.flat = p.pos.y; floor.at = p.pos;
    if (l < 0.03f) { h.speed = 0.0f; p.feet.step(dt, p.pos, p.yaw, Vec3(), floor); return true; }
    h.speed = std::min(h.speed + 4.0f * dt, std::min(pace, 0.15f + 2.5f * l));
    const Vec3 vel = e * (h.speed / l), go = vel * std::min(dt, l / std::max(h.speed, 0.01f));
    const float was = Land::floorAt(p.pos.x, p.pos.z);
    p.pos = p.pos + go;
    p.pos.y += Land::floorAt(p.pos.x, p.pos.z) - was;
    // Further than two paces one goes forwards; nearer, sideways or back.
    if (l > 1.2f) p.yaw = wrapPi(p.yaw + clampf(wrapPi(std::atan2(e.x, e.z) - p.yaw), -4.0f * dt, 4.0f * dt));
    p.feet.step(dt, p.pos, p.yaw, vel, floor);
    return false;
}

// ==================================== orders ====================================
void ChatterBody::begin(const Folk& folk, Folk::Person& p, Held& h) {
    const ChatOrder& o = h.order;
    h.aimed = false; h.back = false;
    if (h.scaled != 1.0f) { p.pace = h.pace; h.scaled = 1.0f; }
    if (o.what == ChatDo::Hurry && !h.owns && p.walks) { h.pace = p.pace; h.scaled = clampf(o.pace, 0.7f, 1.7f); p.pace = h.pace * h.scaled; return; }
    if (!takes(o.what)) return;
    h.from = p.pose; h.fade = kFade;
    if (!h.owns) {
        h.owns = true;
        h.walked = p.walks; h.act = p.act; h.carry = p.carry; h.home = p.pos; h.homeYaw = p.yaw;
        h.speed = p.walks ? p.speed : 0.0f; h.path = -1; h.door = -1;
        if (!folkSits(p.act)) {
            if (!p.walks) p.feet.place(p.pos, p.yaw, p.who.scale, p.who.seed);
            findWay(folk, p, h);
        }
        p.walks = false;
    }
    if (folkSits(h.act)) return;
    if (o.what == ChatDo::StepAside) {
        // Away from it if there is room, else to one side.
        const Vec3 e = p.pos - o.target;
        const Vec3 away = normalizeSafe(Vec3(e.x, 0, e.z), heading(p.yaw) * -1.0f);
        for (float turn : { 0.0f, 0.8f, -0.8f, 1.5f, -1.5f }) {
            const Vec3 to = p.pos + rotate(Quat::rotY(turn), away) * 0.7f;
            const Vec3 body = to + rotate(Quat::rotY(turn), away) * 0.28f;
            if (m_tops && (m_tops->wallBetween(p.pos.x, p.pos.z, body.x, body.z, over(p.pos) + 0.8f) || m_tops->noGround(to.x, to.z, over(p.pos)))) continue;
            if (h.path >= 0) {                                    // and not into the road
                Vec3 d;
                const FolkNode n = folk.plan().paths[(size_t)h.path].way.spot(h.s, &d);
                const float s = dot(to - n.p, Vec3(d.z, 0, -d.x));
                if (s < -n.left - 0.1f || s > n.right + 0.1f) continue;
            }
            h.aim = to; h.aimed = true;
            break;
        }
    }
    if (h.path >= 0 && (o.what == ChatDo::Flee || o.what == ChatDo::Gather || o.what == ChatDo::HelpUp)) {
        const FolkWay& w = folk.plan().paths[(size_t)h.path].way;
        const float ahead = lengthXZ(w.spot(h.s + 6.0f).p - o.target), behind = lengthXZ(w.spot(h.s - 6.0f).p - o.target);
        h.dir = (o.what == ChatDo::Flee ? ahead >= behind : ahead <= behind) ? 1.0f : -1.0f;
        if (o.what == ChatDo::Flee && !w.ring) {                  // nobody runs into a dead end two steps long
            const float room = h.dir > 0 ? w.long_ - h.s : h.s;
            if (room < 2.5f && std::fabs(ahead - behind) < 6.0f) h.dir = -h.dir;
        }
    }
}

void ChatterBody::run(const Folk& folk, Folk::Person& p, Held& h, const ChatBodyFeed& f, float dt) {
    if (folkSits(h.act)) {
        // On a bench one stays; only when the order is over is there something to undo.
        if (!h.on) give(p, h);
        return;
    }
    const ChatDo what = h.on ? h.order.what : ChatDo::None;
    const Vec3 to = h.order.target - p.pos;
    const float away = lengthXZ(to);
    auto face = [&](const Vec3& at, float rate) {
        const Vec3 e = at - p.pos;
        if (lengthXZ(e) > 0.2f) p.yaw = wrapPi(p.yaw + clampf(wrapPi(std::atan2(e.x, e.z) - p.yaw), -rate * dt, rate * dt));
        h.speed = 0.0f;
        Floor floor;
        floor.flat = p.pos.y; floor.at = p.pos;
        p.feet.step(dt, p.pos, p.yaw, Vec3(), floor);
    };
    h.strides = false; h.shown = Pose::None; p.act = FolkAct::Stand;
    if (takes(what) && what != ChatDo::Flee && what != ChatDo::HandsUp && offRoad(folk, p, h, f, dt)) { h.strides = true; return; }
    switch (what) {
    case ChatDo::HandsUp: h.shown = Pose::HandsUp; face(h.order.target, 5.0f); return;
    case ChatDo::Duck:    h.shown = Pose::Duck; h.speed = 0.0f; return;
    case ChatDo::Stop:    face(h.order.target, 3.0f); h.strides = !p.feet.still(); return;
    case ChatDo::Call:    face(p.pos - to, 1.6f); h.strides = !p.feet.still(); if (!h.strides) p.act = FolkAct::Call; return;
    case ChatDo::Film:    face(h.order.target, 3.0f); h.strides = !p.feet.still(); if (!h.strides) p.act = FolkAct::Photo; return;
    case ChatDo::Listen:  face(h.order.target, 2.4f); h.strides = !p.feet.still(); if (!h.strides) p.act = p.who.seed % 3u ? FolkAct::ArmsFolded
        : FolkAct::Clap; return;
    case ChatDo::StepAside:
        h.strides = true;
        if (!h.aimed || step(p, h, h.aim, 1.35f, dt)) { h.aimed = false; face(h.order.target, 3.0f); h.strides = !p.feet.still(); }
        return;
    case ChatDo::Flee: {
        if (h.hidden) return;
        if (h.door < 0 && !m_doors.empty())
            for (size_t i = 0; i < m_doors.size(); ++i) {
                if (std::fabs(m_doors[i].x - p.pos.x) > 4.5f || std::fabs(m_doors[i].z - p.pos.z) > 4.5f || m_inside[i] >= 5) continue;
                if (lengthXZ(m_doors[i] - h.order.target) < away - 1.0f || std::fabs(over(p.pos)) > 0.5f) continue;
                h.door = (int)i; ++m_inside[i];
                break;
            }
        if (h.door >= 0) {
            h.strides = true;
            if (step(p, h, m_doors[(size_t)h.door], h.order.pace, dt)) h.hidden = true;
            return;
        }
        if (h.path < 0) { h.shown = Pose::Duck; return; }
        // Far enough: they walk on, and look back.
        const float pace = away > 48.0f ? 1.5f : h.order.pace;
        const FolkWay& w = folk.plan().paths[(size_t)h.path].way;
        // round the block and back to it
        if (w.ring && away < 26.0f && lengthXZ(w.spot(h.s + h.dir * 5.0f).p - h.order.target) < away - 2.5f) { h.shown = Pose::Duck; h.speed = 0.0f;
            return; }
        if (along(folk, p, h, pace, f, dt)) h.strides = true;
        else { h.shown = Pose::Duck; }
        return;
    }
    case ChatDo::Gather: case ChatDo::HelpUp: {
        const float near_ = std::max(h.order.room, 0.6f);
        if (what == ChatDo::HelpUp && away < 3.2f && away > near_) {      // the last steps are straight to them
            h.strides = true;
            const Vec3 e = Vec3(to.x, 0, to.z) * ((away - near_ + 0.02f) / away), goal = p.pos + e;
            if (!m_tops || (!m_tops->wallBetween(p.pos.x, p.pos.z, goal.x, goal.z, over(p.pos) + 0.45f) && !m_tops->wallBetween(p.pos.x, p.pos.z,
                goal.x, goal.z, over(p.pos) + 1.2f))) { step(p, h, goal, 1.5f, dt); return; }
        }
        if (h.path >= 0 && away > near_) {
            const FolkWay& w = folk.plan().paths[(size_t)h.path].way;
            const float next = lengthXZ(w.spot(h.s + h.dir * 1.5f).p - h.order.target), at = lengthXZ(w.spot(h.s).p - h.order.target);
            if (next < at - 0.2f && along(folk, p, h, h.order.pace, f, dt)) { h.strides = true; return; }
        }
        face(h.order.target, 3.0f);
        h.strides = !p.feet.still();
        if (h.strides) return;
        if (what == ChatDo::HelpUp && away < near_ + 0.6f) h.shown = Pose::Help;
        else { static const FolkAct kLook[] = { FolkAct::ArmsFolded, FolkAct::OnHips, FolkAct::Gaze, FolkAct::Stand, FolkAct::Pockets };
            p.act = kLook[p.who.seed % 5u]; }
        return;
    }
    default: break;
    }
    // ---- it is over ----
    if (h.hidden) {
        // Out again when nobody is looking at the door, and not all at the same moment.
        if (!h.back) { h.back = true; h.aim = Vec3(3.0f + 9.0f * unit(p.who.seed, 77), 0, 0); }
        h.aim.x -= dt;
        if (h.aim.x > 0.0f) return;
        h.hidden = false; h.aimed = false; h.speed = 0.0f;
        p.feet.place(p.pos, p.yaw, p.who.scale, p.who.seed);
    }
    h.back = true;
    if (h.door >= 0) { m_inside[(size_t)h.door] = std::max(m_inside[(size_t)h.door] - 1, 0); h.door = -1; }
    h.strides = true;
    const FolkWay* w = h.path >= 0 ? &folk.plan().paths[(size_t)h.path].way : nullptr;
    if (h.walked) { give(p, h); return; }                         // the pavement is theirs again
    // Back to the wall, the kerb, the queue they stood in.
    const float home = lengthXZ(h.home - p.pos);
    if (w && home > 3.0f) {
        const float ahead = lengthXZ(w->spot(h.s + 3.0f).p - h.home), behind = lengthXZ(w->spot(h.s - 3.0f).p - h.home);
        h.dir = ahead < behind ? 1.0f : -1.0f;
        if (std::fabs(ahead - behind) > 0.3f && along(folk, p, h, 1.6f, f, dt)) return;
    }
    if (!step(p, h, h.home, 1.2f, dt)) return;
    p.yaw = wrapPi(p.yaw + clampf(wrapPi(h.homeYaw - p.yaw), -2.6f * dt, 2.6f * dt));
    if (std::fabs(wrapPi(h.homeYaw - p.yaw)) < 0.03f && p.feet.still()) give(p, h);
}

void ChatterBody::give(Folk::Person& p, Held& h) const {
    if (!h.owns) return;
    h.owns = false;
    h.from = m_work; h.fade = kFade;
    if (h.walked && h.path >= 0) {
        p.walks = true;
        p.s = h.s; p.speed = h.speed; p.wait = 0.0f; p.stuck = 0.0f; p.barred = false;
        // On in the direction they face, on the line they are on.
        p.side = p.dir * h.side;
        p.lane = clampf(0.5f + 0.35f * p.dir * h.side, 0.05f, 1.0f);
        p.act = h.act; p.carry = h.carry;
    } else { p.act = h.act; p.yaw = folkSits(h.act) ? p.yaw : h.homeYaw; if (!folkSits(h.act)) p.pos = h.home; }
}

// ==================================== what is seen ====================================
void ChatterBody::show(Folk::Person& p, Held& h, const ChatBodyFeed& f, float dt) {
    p.away = length(p.pos + Vec3(0, 0.9f, 0) - f.eye);
    if (h.hidden) {                                              // inside: out of every picture
        p.place = matFromQuatPos(Quat::identity(), p.pos - Vec3(0, 900.0f, 0));
        folkBones(p.pose, m_mesh, p.place, p.bones.data());
        return;
    }
    const float t = (float)std::fmod(f.seconds, 36000.0) + 900.0f * unit(p.who.seed, 61);
    Vec3 at = p.pos;
    float yaw = p.yaw;
    if (h.owns && !folkSits(h.act)) {
        if (h.strides) {
            FolkStride s;
            p.feet.stride(s);
            folkWalk(s, FolkCarry::Free, t, p.who, m_work);
            at = p.feet.at(); yaw = p.feet.yaw();
        } else if (h.shown != Pose::None) pose(h.shown, t, p.who, m_work);
        else folkPose(p.act, t, p.who, p.fit, m_work);
    } else if (h.owns && h.on && h.order.what == ChatDo::Duck) {  // down over the knees
        m_work = p.pose;
        turnHead(m_work, 0.0f, 0.6f);
    } else m_work = p.pose;
    // From one pose to the next in a third of a second.
    const int kind = (h.owns ? 1 : 0) + (h.strides ? 2 : 0) + 4 * (int)h.shown;
    if (h.owns && kind != h.drawn) { h.from = p.pose; h.fade = kFade; h.drawn = kind; }
    // The eyes on it, as far as the neck goes; not while running.
    float wantYaw = 0.0f, wantPitch = 0.0f;
    const bool glance = h.on && h.order.what != ChatDo::Duck && h.order.what != ChatDo::Hurry && h.order.what != ChatDo::Film &&
        !(h.order.what == ChatDo::Flee && unit(p.who.seed, 78) < 0.6f);
    if (glance) {
        const Vec3 e = h.order.target - at;
        const float d = lengthXZ(e);
        if (d > 0.3f) {
            const float turn = wrapPi(std::atan2(e.x, e.z) - yaw);
            // Behind the back nobody can look: they turn as far as they can, and give up.
            wantYaw = std::fabs(turn) < 2.3f ? clampf(turn, -1.15f, 1.15f) : 0.0f;
            wantPitch = clampf(-std::atan2(e.y + (h.order.what == ChatDo::HelpUp ? 0.3f : 0.0f), std::max(d, 0.8f)), -0.35f, 0.45f);
        }
    }
    const float k = 1.0f - std::exp(-7.0f * dt);
    h.headYaw += (wantYaw - h.headYaw) * k; h.headPitch += (wantPitch - h.headPitch) * k;
    turnHead(m_work, h.headYaw, h.headPitch);
    if (h.fade > 0.0f) {
        h.fade = std::max(h.fade - dt, 0.0f);
        const float mix_ = smoothstep01(h.fade / kFade);
        for (int i = 0; i < kHumanSkinBoneCount; ++i) {
            const size_t n = (size_t)i;
            m_work.pose.worldPos[n] = lerp(m_work.pose.worldPos[n], h.from.pose.worldPos[n], mix_);
            m_work.pose.worldRot[n] = slerp(m_work.pose.worldRot[n], h.from.pose.worldRot[n], mix_);
        }
    }
    p.place = matFromQuatPos(Quat::rotY(yaw), at);
    p.bones.resize((size_t)kHumanSkinBoneCount);
    folkBones(m_work, m_mesh, p.place, p.bones.data());
    if (h.owns) p.pose = m_work;                                  // the next fade begins here
}

void ChatterBody::update(Folk& folk, const std::vector<ChatOrder>& orders, const ChatBodyFeed& f, float dt) {
    if (orders.empty() && m_held.empty()) return;
    dt = clampf(dt, 0.0f, 0.1f);
    m_inside.resize(m_doors.size(), 0);
    for (auto& h : m_held) { h.second.on = false; h.second.seen = false; }
    for (const ChatOrder& o : orders) {
        if ((o.key & 0x80000000u) != m_salt) continue;
        Held& h = m_held[o.key & 0x7FFFFFFFu];
        h.order.target = o.target;
        if (h.life == 0 && h.number == 0) h.life = o.life;
        if (h.life == o.life) { h.on = true; if (o.number != h.number) { h.order = o; } }
    }
    for (const auto& one : folk.people()) {
        Folk::Person& p = *one;
        const auto i = m_held.find(p.key);
        if (i == m_held.end() || p.rides || p.bones.empty()) continue;
        Held& h = i->second;
        // Somebody else has that key by now, or they came anew: Folk made them as they should be.
        if (h.life != p.life || (h.owns && h.walked && p.walks)) continue;
        h.seen = true;
        if (h.on && h.order.number != h.number) { h.number = h.order.number; begin(folk, p, h); }
        if (!h.on && h.scaled != 1.0f) { p.pace = h.pace; h.scaled = 1.0f; }
        if (h.owns) run(folk, p, h, f, dt);
        show(p, h, f, dt);
    }
    for (auto i = m_held.begin(); i != m_held.end();) {
        const Held& h = i->second;
        const bool done = !h.on && !h.owns && h.fade <= 0.0f && std::fabs(h.headYaw) + std::fabs(h.headPitch) < 0.02f;
        if (done || !h.seen) {
            if (h.door >= 0 && h.door < (int)m_inside.size()) m_inside[(size_t)h.door] = std::max(m_inside[(size_t)h.door] - 1, 0);
            i = m_held.erase(i);
        } else ++i;
    }
}

void ChatterBody::release(Folk& folk) {
    for (const auto& one : folk.people()) {
        const auto i = m_held.find(one->key);
        if (i == m_held.end() || i->second.life != one->life) continue;
        if (i->second.scaled != 1.0f) one->pace = i->second.pace;
        give(*one, i->second);
    }
    m_held.clear();
    std::fill(m_inside.begin(), m_inside.end(), 0);
}

void chatPeople(const Folk& folk, uint32_t salt, std::vector<ChatPerson>& out) {
    for (const auto& one : folk.people()) {
        const Folk::Person& p = *one;
        if (p.rides && p.away > 25.0f) continue;
        ChatPerson c;
        c.key = p.key | salt; c.life = p.life;
        c.pos = p.pos; c.yaw = p.yaw; c.high = 1.79f * p.who.scale;
        c.woman = p.look & 1;
        c.walks = p.walks; c.sits = folkSits(p.act); c.speed = p.walks ? p.speed : 0.0f;
        c.calls = p.walks ? p.carry == FolkCarry::Phone : p.act == FolkAct::Call;
        c.umbrella = p.carry == FolkCarry::Umbrella;
        c.works = p.act == FolkAct::Sweep || p.act == FolkAct::Counter || p.act == FolkAct::Till || p.act == FolkAct::Tray || p.act == FolkAct::Wipe;
        if (p.act == FolkAct::Talk || p.act == FolkAct::SitTalk) { c.pair = p.who.pair; c.role = p.who.role; }
        out.push_back(c);
    }
}

} // namespace pm
