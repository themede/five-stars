// =============================================================================
//  BodyDirector.cpp - see the header.
// =============================================================================
#include "BodyDirector.h"
#include <algorithm>
#include <cmath>

namespace pm {

namespace {

Vec3 flatOf(const Vec3& v) { return Vec3(v.x, 0.0f, v.z); }

Vec3 turnOf(const Quat& from, const Quat& to) {             // world rotation vector
    Quat d = to * conjugate(from);
    if (d.w < 0.0f) d = Quat(-d.x, -d.y, -d.z, -d.w);
    const Vec3 a(d.x, d.y, d.z);
    const float s = length(a);
    return s > 1.0e-7f ? a * (2.0f * std::atan2(s, d.w) / s) : a * 2.0f;
}

// Where a pose is going to be a frame later if every joint goes on as it was.
void carryOn(const Skeleton& sk, const Pose& before, const Pose& now, float share, Pose& out) {
    out = now;
    for (int i = 0; i < sk.count(); ++i) {
        const size_t b = (size_t)i;
        const Vec3 turn = clampLength(turnOf(before.localRot[b], now.localRot[b]) * share, 0.6f);
        const float a = length(turn);
        if (a > 1.0e-6f) out.localRot[b] = normalize(Quat::axisAngle(turn * (1.0f / a), a) * now.localRot[b]);
        out.localPos[b] = now.localPos[b] + (now.localPos[b] - before.localPos[b]) * share;
    }
    out.computeWorld(sk);
}

float yawOf(const Quat& q) {
    const Vec3 f = rotate(q, Vec3(0, 0, 1));
    return std::atan2(f.x, f.z);
}

// One skill's wishes on the way to the next one's.
void mixGoal(const BodyGoal& a, BodyGoal& b, float w, int root) {
    const size_t n = std::min(a.pose.localRot.size(), b.pose.localRot.size());
    for (size_t i = 0; i < n; ++i) {
        // The root counts only as far as somebody has the body on a path.
        if ((int)i == root && (a.path <= 0.0f || b.path <= 0.0f)) {
            if (a.path > 0.0f) { b.pose.localPos[i] = a.pose.localPos[i]; b.pose.localRot[i] = a.pose.localRot[i]; }
            continue;
        }
        b.pose.localRot[i] = slerp(a.pose.localRot[i], b.pose.localRot[i], w);
        b.pose.localPos[i] = lerp(a.pose.localPos[i], b.pose.localPos[i], w);
    }
    for (int i = 0; i < kPartCount; ++i) b.strength[i] = lerpf(a.strength[i], b.strength[i], w);
    b.stiffness = lerpf(a.stiffness, b.stiffness, w);
    for (int l = 0; l < kLimbCount; ++l) {
        const LimbReach& p = a.reach[l];
        LimbReach& q = b.reach[l];
        if (p.weight <= 0.0f) { q.weight *= w; continue; }
        const float weight = lerpf(p.weight, q.weight, w);
        if (q.weight <= 0.0f || (length(p.at - q.at) > 0.4f && w < 0.5f)) {
            q = p;
            q.grip = 0.0f;                                  // the next one did not ask to hold on
        }
        q.weight = weight;
    }
    if (a.aid > 0.0f && b.aid <= 0.0f) b.aidYaw = a.aidYaw;
    else if (a.aid > 0.0f) b.aidYaw = a.aidYaw + wrapPi(b.aidYaw - a.aidYaw) * w;
    b.aidVel = lerp(a.aidVel, b.aidVel, w);
    b.aid = lerpf(a.aid, b.aid, w);
    b.path = lerpf(a.path, b.path, w);
}

} // namespace

// The parts and the poses, some 30 KB: made for a person when the first thing
// happens to them, and kept.
struct BodyDirector::Near {
    ActiveBody parts;
    BodyCompany* company = nullptr;
    bool counted = false;
    BodyGoal goal, last;                // this frame's wishes, and those of the skill before
    float goalT = 9.0f, goalOver = 0.1f;
    Pose now, before;                   // the gait's last two
    double seen = -9.0;                 // world time of `now`
    Pose left;                          // the pose the physics let go of
    Vec3 leftVel;
    float leftT = 9.0f;
    struct Blow { Part part; Vec3 J, at; Vec3 all; };
    std::vector<Blow> blows;            // waiting for the parts
    float slick = 0.0f;                 // s, and so is this
    ~Near() { if (counted && company) --company->awake; }
};

BodyDirector::BodyDirector() = default;
BodyDirector::~BodyDirector() = default;
BodyDirector::BodyDirector(BodyDirector&&) noexcept = default;
BodyDirector& BodyDirector::operator=(BodyDirector&&) noexcept = default;

void BodyDirector::init(HumanRig* rig, uint32_t seed) {
    m_rig = rig;
    m_far.init(rig, seed);
    cfg = m_far.cfg;
    reset();
}

void BodyDirector::setBody(const Physique& p) {
    m_phys = p;
    m_far.setBody(p);
    cfg.bodyLength = m_far.cfg.bodyLength;
    cfg.mass = m_far.cfg.mass;
    cfg.comHeight = m_far.cfg.comHeight;
    if (m_near && m_world && m_rig) m_near->parts.init(*m_rig, m_phys, *m_world);
}

void BodyDirector::setWorld(PhysWorld* world, BodyCompany* company) {
    if (physical()) reset();
    m_near.reset();
    m_world = world;
    if (!world) return;
    m_near = std::make_unique<Near>();
    m_near->company = company;
    m_near->blows.reserve(8);
    if (m_rig) {
        m_near->parts.init(*m_rig, m_phys, *world);
        m_near->goal.reset(m_rig->skel);
    }
}

void BodyDirector::use(BodyBehaviour* b, BodyMode mode, std::initializer_list<BodyEventKind> kinds) {
    uint32_t mask = 0;
    for (BodyEventKind k : kinds) mask |= 1u << (int)k;
    m_skills.push_back({ b, mode, mask });
}

BodyBehaviour* BodyDirector::find(BodyMode mode, BodyEventKind kind) const {
    BodyBehaviour* any = nullptr;
    for (const Skill& s : m_skills) {
        if (s.mode != mode) continue;
        if (s.kinds & (1u << (int)kind)) return s.b;
        if (!s.kinds && !any) any = s.b;
    }
    return any;
}

ActiveBody* BodyDirector::parts() { return m_near ? &m_near->parts : nullptr; }
bool BodyDirector::physical() const { return m_near && m_near->parts.active(); }
const Pose* BodyDirector::drawn() const {
    return m_near && m_world && m_world->timeNow() - m_near->seen < 0.25 ? &m_near->now : nullptr;
}

bool BodyDirector::near(const Vec3& at) const {
    if (!m_near || !m_world || !m_rig || m_skills.empty()) return false;
    const BodyCompany* c = m_near->company;
    return !c || m_always || (c->awake < c->most && lengthXZ(at - c->eye) <= c->range);
}

void BodyDirector::count(bool awake) {
    if (!m_near->company || awake == m_near->counted) return;
    m_near->company->awake += awake ? 1 : -1;
    m_near->counted = awake;
}

void BodyDirector::setPerson(float health, float strain, const float limp[2], bool conscious, bool alive) {
    m_health = health;
    m_strain = strain;
    if (limp) { m_limp[0] = limp[0]; m_limp[1] = limp[1]; }
    m_conscious = conscious;
    m_alive = alive;
    if ((conscious && alive) || active()) return;           // update() sees to a body it has
    if (!m_near || !find(BodyMode::Limp, BodyEventKind::None)) return;
    if (!drawn() || !near(drawn()->worldPos[(size_t)m_rig->root])) return;
    BodyEvent e;
    e.kind = alive ? BodyEventKind::Faint : BodyEventKind::Death;
    begin(BodyMode::Limp, e);
}

void BodyDirector::reset() {
    m_far.reset();
    if (m_near) {
        m_near->parts.release();
        m_near->blows.clear();
        m_near->leftT = 9.0f;
        m_near->seen = -9.0;
        count(false);
    }
    m_mode = BodyMode::Animated;
    m_now = nullptr;
    m_fresh = m_landed = false;
    m_hold = m_landing = 0.0f;
    m_sinceLanding = 9.0f;
}

// ----------------------------------------------------- as Knockdown says it ----
FallPhase BodyDirector::phase() const {
    if (m_far.active()) return m_far.phase();
    switch (m_mode) {
    case BodyMode::Animated:
    case BodyMode::Flinch:  return FallPhase::None;
    case BodyMode::Balance: return FallPhase::Stagger;
    case BodyMode::Lie:     return FallPhase::Down;
    case BodyMode::Rise:    return FallPhase::Rising;
    case BodyMode::Limp:    return !m_fresh && (m_sense.at(Part::Chest).touching || m_sense.at(Part::Pelvis).touching)
                                   ? FallPhase::Down : FallPhase::Falling;
    // Flat on the ground is down, though the limbs are still settling.
    case BodyMode::Fall:    return m_lain > 0.15f ? FallPhase::Down : FallPhase::Falling;
    default:                return FallPhase::Falling;
    }
}

float BodyDirector::tilt() const {
    if (m_far.active()) return m_far.tilt();
    return m_mode == BodyMode::Animated || m_fresh ? 0.0f : std::acos(clampf(m_sense.up.y, -1.0f, 1.0f));
}

float BodyDirector::riseFrac() const {
    if (m_far.active()) return m_far.riseFrac();
    if (m_mode != BodyMode::Rise) return 0.0f;
    // How much of the way up the hips are, once they have begun.
    return saturate((m_sense.comAbove / std::max(m_phys.height, 0.5f) - 0.12f) / 0.42f);
}

bool BodyDirector::consumeLanded() {
    if (m_far.active()) return m_far.consumeLanded();
    const bool l = m_landed;
    m_landed = false;
    return l;
}

BodySense BodyDirector::senseNow(const Character& body) const {
    if (physical()) return m_sense;
    BodySense s = m_sense;
    s.mass = m_phys.mass;
    s.height = m_phys.height;
    s.com = body.state().pos + Vec3(0, 0.55f * m_phys.height, 0);
    s.comVel = body.state().velocity;
    s.yaw = body.state().yaw;
    s.groundY = body.state().pos.y;
    s.health = m_health; s.strain = m_strain;
    for (int i = 0; i < 2; ++i) s.limp[i] = std::max(m_limp[i], legHurt(i));
    s.conscious = m_conscious; s.alive = m_alive;
    return s;
}

// A blow known by its height only: the part there, on the side it came from.
BodyEvent BodyDirector::eventAt(const Character& body, const Vec3& J, float height, BodyEventKind kind) const {
    BodyEvent e;
    e.kind = kind;
    e.impulse = flatOf(J);
    const float H = std::max(m_phys.height, 0.5f), h = clampf(height, 0.02f * H, 0.98f * H) / H;
    const Vec3 dir = normalizeSafe(e.impulse, Vec3(0, 0, 1));
    const float yaw = body.state().yaw;
    // The side it came from. Rig: left is -X, and at yaw 0 the body faces +Z.
    const int side = dot(dir, Vec3(std::cos(yaw), 0, -std::sin(yaw))) > 0.0f ? 0 : 1;
    e.part = h < 0.09f ? sided(Part::FootL, side) : h < 0.28f ? sided(Part::ShinL, side) : h < 0.49f ? sided(Part::ThighL, side)
           : h < 0.60f ? Part::Pelvis : h < 0.68f ? Part::Belly : h < 0.85f ? Part::Chest : Part::Head;
    e.point = body.state().pos + Vec3(0, h * H, 0) - dir * (0.10f * H / kRefHeight);
    if (physical()) {                                       // where that part is now, not on a standing body
        const PartSense& p = m_sense.at(e.part);
        e.point = p.pos - dir * 0.06f;
    } else if (const Pose* p = drawn()) {
        const Vec3 c = partCentre(*m_rig, *p, e.part);
        e.point = Vec3(c.x, e.point.y, c.z) - dir * 0.06f;
    }
    return e;
}

BodyMode BodyDirector::verdict(const BodySense& s, const BodyEvent& e, float height) const {
    if (!s.alive || !s.conscious) return BodyMode::Limp;
    const float J = lengthXZ(e.impulse);
    if (J / std::max(cfg.mass, 1.0f) < cfg.minStaggerSpeed) return BodyMode::Flinch;
    if (height < cfg.sweepHeight * cfg.bodyLength) return BodyMode::Fall;    // no leg to step with
    BalanceRace race;
    race.setBody(cfg);
    return Knockdown::comSpeedOf(cfg, J, height) > tune.sureFall * race.losingSpeed() ? BodyMode::Fall : BodyMode::Balance;
}

static HitResult resultOf(BodyMode m) {
    return m == BodyMode::Animated || m == BodyMode::Flinch ? HitResult::None
         : m == BodyMode::Balance ? HitResult::Stagger : HitResult::Fall;
}

HitResult BodyDirector::event(Character& body, const BodyEvent& e) {
    const float height = e.point.y - body.state().pos.y;
    if (m_far.active() || (m_mode == BodyMode::Animated && !near(body.state().pos))) {
        m_far.cfg = cfg;
        if (e.kind == BodyEventKind::Trip) return m_far.trip(body, e.strength);
        if (e.kind == BodyEventKind::Slip) return m_far.slip(body, e.strength);
        if (e.kind == BodyEventKind::Faint || e.kind == BodyEventKind::Death) {
            if (!m_far.active()) m_far.knock(body, Vec3(std::sin(body.state().yaw), 0, std::cos(body.state().yaw)) *
                                                   (cfg.minKnockSpeed * 1.05f), 0.6f * cfg.bodyLength);
            m_far.holdDown();
            return HitResult::Fall;
        }
        return m_far.hit(body, e.impulse, height);
    }
    if (m_mode != BodyMode::Animated) {
        // The parts have it, or will this frame: they feel it, and whoever has
        // the muscles sees what it did.
        if (m_now && !m_fresh) struck(*m_now, m_sense, e);
        if (lengthSq(e.impulse) > 0.0f) m_near->blows.push_back({ e.part, e.impulse, e.point, Vec3() });
        return resultOf(m_mode);
    }
    BodyMode m;
    switch (e.kind) {
    case BodyEventKind::Trip:
    case BodyEventKind::Slip:  m = BodyMode::Balance; break;
    case BodyEventKind::Drop:  m = BodyMode::Air; break;
    case BodyEventKind::Faint:
    case BodyEventKind::Death: m = BodyMode::Limp; break;
    default:                   m = verdict(senseNow(body), e, height); break;
    }
    if (m == BodyMode::Flinch) {
        if (drawn()) flinch(*drawn(), e);
        return HitResult::None;
    }
    return start(body, m, e) ? resultOf(m) : HitResult::None;
}

bool BodyDirector::start(Character& body, BodyMode mode, const BodyEvent& why) {
    if (m_mode != BodyMode::Animated) {
        if (m_fresh) return false;
        if (lengthSq(why.impulse) > 0.0f) m_near->blows.push_back({ why.part, why.impulse, why.point, Vec3() });
        change(mode, why);
        return true;
    }
    if (m_far.active() || !near(body.state().pos)) return false;
    if (!find(mode, why.kind) && !find(BodyMode::Fall, why.kind) && !find(BodyMode::Limp, why.kind)) return false;
    begin(mode, why);
    if (lengthSq(why.impulse) > 0.0f) m_near->blows.push_back({ why.part, why.impulse, why.point, Vec3() });
    body.setDown(true);                                     // the controller lets go until it is handed back
    return true;
}

void BodyDirector::begin(BodyMode mode, const BodyEvent& why) {
    m_mode = mode;
    m_why = why;
    m_now = nullptr;
    m_fresh = true;
    m_landed = m_met = false;
    m_lain = 0.0f;
    m_landing = 0.0f;
    m_sinceLanding = 9.0f;
    m_near->blows.clear();
    m_near->slick = 0.0f;
}

HitResult BodyDirector::hit(Character& body, const Vec3& impulse, float height) {
    if (m_far.active() || (m_mode == BodyMode::Animated && !near(body.state().pos))) {
        m_far.cfg = cfg;
        return m_far.hit(body, impulse, height);
    }
    if (lengthXZ(impulse) < 1.0e-4f) return HitResult::None;
    return event(body, eventAt(body, impulse, height, BodyEventKind::Push));
}

bool BodyDirector::knock(Character& body, const Vec3& dv, float height) {
    if (m_far.active() || (m_mode == BodyMode::Animated && !near(body.state().pos))) {
        m_far.cfg = cfg;
        return m_far.knock(body, dv, height);
    }
    const Vec3 v = flatOf(dv);
    if (lengthXZ(v) < cfg.minKnockSpeed) return false;
    const bool up = m_mode == BodyMode::Animated || m_mode == BodyMode::Balance;
    BodyEvent e = eventAt(body, v * m_phys.mass, height, BodyEventKind::Push);
    // This much is not one part's to carry. It arrives where it arrives and
    // most of it is the whole body's at once.
    const Vec3 J = e.impulse * 0.35f;
    e.impulse = Vec3();
    if (m_mode == BodyMode::Animated) { if (!start(body, BodyMode::Fall, e)) return false; }
    else {
        BodyEvent told = e;
        told.impulse = v * m_phys.mass;
        if (m_now && !m_fresh) struck(*m_now, m_sense, told);
        if (m_mode == BodyMode::Balance) {
            if (m_fresh) m_mode = BodyMode::Fall;
            else change(BodyMode::Fall, e);
        }
    }
    m_near->blows.push_back({ e.part, J, e.point, v * 0.65f });
    return up;
}

HitResult BodyDirector::strike(Character& body, const Vec3& dv, float height) {
    if (m_far.active() || (m_mode == BodyMode::Animated && !near(body.state().pos))) {
        m_far.cfg = cfg;
        return m_far.strike(body, dv, height);
    }
    // The same two halves as Knockdown's: a nudge is a shove to the hips.
    const float speed = lengthXZ(dv);
    if (speed < 1.20f) return HitResult::None;
    if (speed < 2.85f) return hit(body, flatOf(dv) * (cfg.mass * 0.72f), std::max(height, cfg.bodyLength * 0.48f));
    knock(body, dv, height);
    return resultOf(m_mode);
}

// The one on its way ahead: what a kerb catches.
int BodyDirector::forwardFoot(const Character& body) const {
    if (!drawn() || m_near->before.worldPos.empty()) return 0;
    float v[2];
    for (int i = 0; i < 2; ++i) {
        const size_t f = (size_t)m_rig->foot[i];
        v[i] = dot(m_near->now.worldPos[f] - m_near->before.worldPos[f], body.state().velocity) + 0.02f * m_near->now.worldPos[f].y;
    }
    return v[1] > v[0] ? 1 : 0;
}

HitResult BodyDirector::trip(Character& body, float strength) {
    if (active()) return HitResult::None;
    if (!near(body.state().pos)) { m_far.cfg = cfg; return m_far.trip(body, strength); }
    // The foot that was on its way forward is the one that caught.
    BodyEvent e;
    e.kind = BodyEventKind::Trip;
    e.strength = clampf(strength, 0.1f, 1.0f);
    const int foot = forwardFoot(body);
    const Vec3 at = body.state().pos;
    e.point = at + normalizeSafe(flatOf(body.state().velocity), Vec3(std::sin(body.state().yaw), 0, std::cos(body.state().yaw))) * 0.2f;
    if (drawn()) e.point = m_near->now.worldPos[(size_t)m_rig->toe[foot]];
    e.part = sided(Part::FootL, foot);
    return start(body, BodyMode::Balance, e) ? HitResult::Stagger : HitResult::None;
}

void BodyDirector::holdDown() {
    if (m_far.active()) { m_far.holdDown(); return; }
    m_hold = 0.25f;
    if (m_mode == BodyMode::Balance && m_fresh) m_mode = BodyMode::Fall;
}

// -------------------------------------------------------------- the frame ----
void BodyDirector::change(BodyMode mode, const BodyEvent& why) {
    Near& n = *m_near;
    n.last = n.goal;
    n.goalT = 0.0f;
    n.goalOver = mode == BodyMode::Fall || mode == BodyMode::Air ? tune.goalUrgent : tune.goalBlend;
    m_mode = mode;
    m_why = why;
    m_slackFor = 0.0f;
    m_now = find(mode, why.kind);
    if (!m_now) return;
    // Lie to Rise and back is one skill's own business.
    beforeBegin(*m_now, m_sense, why);
    m_now->begin(m_sense, why);
}

void BodyDirector::takeOver(float dt, const Character& body, const Pose& pose) {
    Near& n = *m_near;
    const Skeleton& sk = m_rig->skel;
    // The gait's last two poses are this frame's past: the parts start where
    // the next one would have been. Older than that (a car seat, a ladder) and
    // the pose last drawn goes on at the speed the controller has.
    Pose next, last;
    const double age = m_world->timeNow() - n.seen;
    if (age < 1.6 * dt + 0.005 && n.before.localRot.size() == n.now.localRot.size() && !n.before.localRot.empty()) {
        carryOn(sk, n.before, n.now, 1.0f, next);
        last = n.now;
    } else {
        last = pose.localRot.size() == (size_t)sk.count() ? pose : Pose();
        if (last.localRot.empty()) {
            last.init(sk);
            last.localPos[(size_t)m_rig->root] = body.state().pos;
            last.localRot[(size_t)m_rig->root] = Quat::rotY(body.state().yaw);
        }
        last.computeWorld(sk);
        next = last;
        next.localPos[(size_t)m_rig->root] += body.state().velocity * dt;
        next.computeWorld(sk);
    }
    n.parts.takeOver(next, last, dt);
    tellParts();
    n.goal.reset(sk);
    n.goal.pose.localRot = next.localRot;
    n.goal.pose.localPos = next.localPos;
    n.goalT = 9.0f;
}

void BodyDirector::tellParts() {
    const float limp[2] = { std::max(m_limp[0], legHurt(0)), std::max(m_limp[1], legHurt(1)) };
    m_near->parts.setPerson(m_health, m_strain, limp, m_conscious, m_alive);
}

void BodyDirector::noteLanding(float dt) {
    m_sinceLanding += dt;
    float v = 0.0f;
    for (Part p : { Part::Pelvis, Part::Belly, Part::Chest, Part::Head, Part::UpperArmL, Part::UpperArmR, Part::ThighL, Part::ThighR }) {
        const PartSense& s = m_sense.at(p);
        if (s.touching && s.touchNormal.y > 0.35f) v = std::max(v, s.hitSpeed);
    }
    const bool flat = !m_fresh && m_sense.up.y < 0.45f && length(m_sense.comVel) < 0.8f &&
                      (m_sense.at(Part::Chest).touching || m_sense.at(Part::Belly).touching || m_sense.at(Part::Pelvis).touching);
    m_lain = flat ? m_lain + dt : 0.0f;
    // Let down by the hands it may never be a blow, but he is on the ground.
    if (v < 0.8f && (m_met || m_lain <= 0.0f)) return;
    m_met = true;
    if (m_sinceLanding < tune.landAgain) { m_landing = std::max(m_landing, v); return; }     // the same arrival
    m_landing = v;
    m_landed = true;
    m_sinceLanding = 0.0f;
}

void BodyDirector::place(Character& body, const Pose& pose) {
    const size_t root = (size_t)m_rig->root;
    body.teleport(pose.worldPos[root]);
    body.setYaw(yawOf(pose.worldRot[root]));
    body.setVelocity(flatOf(m_sense.comVel));
}

void BodyDirector::giveBack(Character& body, const Pose& pose) {
    Near& n = *m_near;
    n.left = pose;
    n.leftVel = flatOf(m_sense.comVel);
    n.leftT = 0.0f;
    n.seen = -9.0;
    n.parts.release();
    n.blows.clear();
    count(false);
    m_mode = BodyMode::Animated;
    m_now = nullptr;
    body.setDown(false);
    body.setVelocity(flatOf(m_sense.comVel));
}

void BodyDirector::update(float dt, Character& body, Pose& pose) {
    if (m_far.active()) {
        m_far.cfg = cfg;
        m_far.update(dt, body, pose);
        return;
    }
    if (m_mode == BodyMode::Animated || !m_near) return;
    dt = clampf(dt, 1.0e-4f, 0.1f);
    Near& n = *m_near;
    m_hold = std::max(0.0f, m_hold - dt);

    if (m_fresh) {
        body.setDown(true);
        takeOver(dt, body, pose);
    }
    tellParts();
    if (!m_fresh) m_sense = n.parts.sense();
    // What this frame's step did, before the blows of this frame.
    if (!m_fresh) noteLanding(dt);
    n.parts.writePose(pose);
    for (const Near::Blow& b : n.blows) {
        if (lengthSq(b.all) > 0.0f) n.parts.addVelocity(b.all);
        if (lengthSq(b.J) > 0.0f) n.parts.impulse(b.part, b.J, b.at);
        n.parts.wake();
    }
    const bool felt = !n.blows.empty();
    n.blows.clear();
    if (n.slick > 0.0f) n.parts.slick(n.slick);
    n.slick = 0.0f;
    if (m_fresh || felt) {
        // What the blow took is not a reading of this step's contacts.
        m_sense = n.parts.sense();
    }
    if (m_fresh) {
        m_fresh = false;
        const BodyMode m = m_mode;
        change(m, m_why);
        n.goalT = 9.0f;
    }

    // Nobody home, and whoever has the muscles may not have noticed.
    if ((!m_conscious || !m_alive) && m_mode != BodyMode::Limp && m_mode != BodyMode::Car && find(BodyMode::Limp, BodyEventKind::None)) {
        BodyEvent e;
        e.kind = m_alive ? BodyEventKind::Faint : BodyEventKind::Death;
        change(BodyMode::Limp, e);
    } else if (m_hold > 0.0f && (m_mode == BodyMode::Balance || m_mode == BodyMode::Rise)) {
        BodyEvent e;
        e.kind = BodyEventKind::Faint;
        change(BodyMode::Fall, e);
    }

    think(dt, m_sense);
    const BodyMode back = again(m_mode, m_sense);
    if (back != m_mode && find(back, BodyEventKind::None)) {
        n.last = n.goal;
        n.goalT = 0.0f;
        n.goalOver = tune.goalUrgent;
        m_mode = back;
        m_now = find(back, BodyEventKind::None);
    }

    BodyMode next = m_mode;
    for (int turn = 0; turn < 3; ++turn) {
        n.goal.reset(m_rig->skel);
        if (m_now) {
            next = m_now->update(m_sense, dt, n.goal);
        } else {
            // Nobody knows how: let go, and after a while be up again.
            n.goal.setStrength(0.1f);
            m_slackFor += dt;
            next = m_slackFor > 2.5f && m_conscious && m_alive && m_hold <= 0.0f ? BodyMode::Animated : m_mode;
        }
        if (next == BodyMode::Flinch) next = BodyMode::Animated;
        if (next == m_mode) break;
        if (next == BodyMode::Animated) break;
        if (m_now && m_now == find(next, BodyEventKind::None) && m_now->mode() == next) { m_mode = next; break; }  // Lie to Rise
        change(next, BodyEvent());
    }

    if (next == BodyMode::Animated) {
        place(body, pose);
        giveBack(body, pose);
        return;
    }
    dress(m_mode, m_sense, dt, n.goal);
    n.goalT += dt;
    if (n.goalT < n.goalOver) mixGoal(n.last, n.goal, smoothstep01(n.goalT / n.goalOver), m_rig->root);
    n.parts.setGoal(n.goal);
    place(body, pose);
    count(!n.parts.asleep());
    n.now = pose;                                           // drawn(): where a blow lands
    n.seen = m_world->timeNow();
    n.before = Pose();
}

void BodyDirector::after(float dt, const Character& body, Pose& pose) {
    (void)body;
    if (!m_near || !m_rig || active()) return;
    Near& n = *m_near;
    const Skeleton& sk = m_rig->skel;
    if ((int)pose.localRot.size() != sk.count()) return;
    if (n.leftT < tune.gaitBack && (int)n.left.localRot.size() == sk.count()) {
        n.leftT += dt;
        const float w = smoothstep01(n.leftT / tune.gaitBack);
        if (w < 1.0f) {
            pose.computeWorld(sk);
            // The hips from where the physics left them, going on as they went;
            // everything that hangs on them by its own bend.
            const size_t pel = (size_t)m_rig->pelvis, root = (size_t)m_rig->root;
            const float go = n.leftT * (1.0f - 0.5f * n.leftT / tune.gaitBack);
            const Vec3 hip = lerp(n.left.worldPos[pel] + n.leftVel * go, pose.worldPos[pel], w);
            const Quat turn = slerp(n.left.worldRot[pel], pose.worldRot[pel], w);
            for (int i = 0; i < sk.count(); ++i) {
                if (i == (int)root || i == (int)pel) continue;
                pose.localRot[(size_t)i] = slerp(n.left.localRot[(size_t)i], pose.localRot[(size_t)i], w);
            }
            const Quat back = conjugate(pose.worldRot[root]);
            pose.localPos[pel] = rotate(back, hip - pose.worldPos[root]);
            pose.localRot[pel] = normalize(back * turn);
            pose.computeWorld(sk);
        }
    }
    layer(dt, pose);
    remember(dt, pose);
}

void BodyDirector::remember(float dt, const Pose& pose) {
    Near& n = *m_near;
    std::swap(n.before, n.now);
    n.now = pose;
    const double t = m_world->timeNow();
    if (t - n.seen > 1.6 * dt + 0.005) n.before = Pose();   // a gap: no speed to read across it
    n.seen = t;
}

// ------------------------------------------------------- under a Knockdown ----
void BodyDirector::watch(float dt, const Character&, const Pose& pose) {
    if (!m_near || !m_rig || active() || (int)pose.localRot.size() != m_rig->skel.count()) return;
    // Nobody falls so far from the eye that is worth the copy.
    const BodyCompany* c = m_near->company;
    if (c && !m_always && lengthXZ(pose.worldPos[(size_t)m_rig->root] - c->eye) > c->range) return;
    remember(dt, pose);
}

// N s per kg and metre of height that a slip turns a body with.
constexpr float kSlipTurn = 0.34f;

bool BodyDirector::take(const FallStart& why, Character& body, const Pose&) {
    if (active() || !near(body.state().pos)) return false;
    switch (why.kind) {
    case FallStart::Kind::Blow: {
        // knock() would call a weak one a shove; somebody has already decided.
        const float least = cfg.minKnockSpeed;
        cfg.minKnockSpeed = 0.0f;
        const bool ok = knock(body, why.dv, why.height);
        cfg.minKnockSpeed = least;
        return ok;
    }
    case FallStart::Kind::Trip:
    case FallStart::Kind::Slip: {
        BodyEvent e;
        e.kind = why.kind == FallStart::Kind::Trip ? BodyEventKind::Trip : BodyEventKind::Slip;
        e.strength = clampf(why.strength, 0.1f, 1.0f);
        e.part = sided(Part::FootL, forwardFoot(body));
        if (!start(body, BodyMode::Fall, e)) return false;
        if (why.kind == FallStart::Kind::Slip) {
            // The feet run on ahead, the chest stays behind: a turn over the
            // back and no speed gained or lost.
            const Vec3 v = flatOf(body.state().velocity);
            const Vec3 way = lengthXZ(v) > 0.5f ? normalize(v) : rotate(Quat::rotY(body.state().yaw), Vec3(0, 0, 1));
            const float J = kSlipTurn * e.strength * m_phys.mass * m_phys.height;
            const Vec3 at = body.state().pos;
            m_near->slick = 0.45f;
            for (int i = 0; i < 2; ++i)
                m_near->blows.push_back({ sided(Part::ShinL, i), way * (0.5f * J), at + Vec3(0, 0.12f * m_phys.height, 0), Vec3() });
            m_near->blows.push_back({ Part::Chest, way * -J, at + Vec3(0, 0.74f * m_phys.height, 0), Vec3() });
        }
        return true;
    }
    default: return start(body, BodyMode::Fall, BodyEvent());
    }
}

FallPhase BodyDirector::carry(float dt, Character& body, Pose& pose) {
    update(dt, body, pose);
    return phase();
}

void BodyDirector::push(Character& body, const Vec3& dv, float height) {
    if (!active()) return;
    const float v = lengthXZ(dv), first = 0.8f;             // m/s of the whole of him one place can take
    if (!physical() || m_fresh || m_sense.up.y > 0.55f || v < 1.0e-4f) { hit(body, dv * m_phys.mass, height); return; }
    // Lying, a height says nothing of where: all of it into the shin it named
    // threw him round by one leg. The hips are pushed, and he goes along.
    BodyEvent e = eventAt(body, dv * (std::min(v, first) / v * m_phys.mass), height, BodyEventKind::Push);
    e.part = Part::Pelvis;
    e.point = m_sense.at(Part::Pelvis).pos - flatOf(dv) * (0.06f / v);
    event(body, e);
    if (v > first) m_near->blows.push_back({ Part::Pelvis, Vec3(), Vec3(), flatOf(dv) * (1.0f - first / v) });
}

// ------------------------------------------------- for whoever has the skills ----
void BodyDirector::think(float, const BodySense&) {}
BodyMode BodyDirector::again(BodyMode mode, const BodySense&) { return mode; }
void BodyDirector::beforeBegin(BodyBehaviour&, const BodySense&, const BodyEvent&) {}
void BodyDirector::struck(BodyBehaviour&, const BodySense&, const BodyEvent&) {}
void BodyDirector::flinch(const Pose&, const BodyEvent&) {}
void BodyDirector::layer(float, Pose&) {}
void BodyDirector::dress(BodyMode, const BodySense&, float, BodyGoal&) {}

} // namespace pm
