// =============================================================================
//  CarHit.cpp - see CarHit.h.
// =============================================================================
#include "CarHit.h"
#include "FallKit.h"
#include "../game/CarContact.h"
#include "../phys/Collide.h"

namespace pm {

namespace {

Vec3  flat(const Vec3& v) { return Vec3(v.x, 0.0f, v.z); }
float ease(float t) { return smoothstep01(t); }
Vec3  forwardOf(float yaw) { return Vec3(std::sin(yaw), 0.0f, std::cos(yaw)); }

// The spring a panel hangs on is damped to seven tenths of critical.
float dampingOf(const CarSkinShape& s) { return 1.4f * std::sqrt(s.stiff * s.mass); }

// How far a shape of a body is from a car's box, and where. Negative = in it.
bool nearBox(const RigidBody& b, const CarSkinShape& s, float margin, Vec3& at, Vec3& n, float& gap) {
    const BoxPose B = boxPose(s.c, s.q, s.half);
    Vec3 pa[8], pb[8], ne[8];
    int k = 0;
    if (b.shape == RigidShapeKind::Box) {
        Vec3 one;
        k = collideBoxBox(boxPose(b.x, b.q, b.half), B, margin, one, pa, pb);
        for (int i = 0; i < k; ++i) ne[i] = one;
    } else {
        const Vec3 ax = b.shape == RigidShapeKind::Capsule ? rotate(b.q, Vec3(0, b.half.y, 0)) : Vec3();
        k = collideCapsuleBox(b.x - ax, b.x + ax, b.radius, B, margin, ne, pa, pb);
    }
    gap = 1.0e9f;
    for (int i = 0; i < k; ++i) {
        const float g = dot(pa[i] - pb[i], ne[i]);
        if (g < gap) { gap = g; at = pb[i]; n = ne[i]; }
    }
    return k > 0;
}

} // namespace

const char* carPartName(CarPart p) {
    static const char* const n[] = { "bumper", "bonnet", "windscreen", "roof", "side", "rear", "mirror" };
    return p < CarPart::Count ? n[(int)p] : "?";
}

// ---------------------------------------------------------------------------
//  CarBoxes
// ---------------------------------------------------------------------------
CarBuild carBuildOf(const VehicleSense& c) {
    CarBuild b;
    const float van = saturate((c.halfLength - 2.45f) / 0.9f);
    b.halfLength = c.halfLength;
    b.halfWidth = c.halfWidth;
    b.bumper = c.bumper;
    b.nose = lerpf(b.nose, 1.15f, van);
    b.cowl = lerpf(b.cowl, 1.35f, van);
    b.roof = lerpf(b.roof, 2.35f, van);
    b.bonnetLen = lerpf(b.bonnetLen, 0.55f, van);
    b.screenLen = lerpf(b.screenLen, 0.50f, van);
    b.mass = 1250.0f * (c.halfLength * c.halfWidth) / (2.05f * 0.88f) * lerpf(1.0f, 1.25f, van);
    return b;
}

void CarBoxes::set(const CarBuild& b) {
    m_b = b;
    m_given = 0.0f;
    m_loss = Vec3();
    for (int i = 0; i < 2; ++i) m_fold[i] = m_foldJ[i] = 0.0f;
    m_placed = false;
}

void CarBoxes::place(const Vec3& ground, const Vec3& fwd, const Vec3& vel, float yawRate, bool jump) {
    const float yaw = std::atan2(fwd.x, fwd.z);
    if (jump || !m_placed || length(ground - m_pos) > 0.6f) {
        m_pos = ground;
        m_yaw = yaw;
        m_err = Vec3();
        m_yawErr = 0.0f;
        m_placed = true;
    } else {
        m_err = ground - m_pos;
        m_yawErr = wrapPi(yaw - m_yaw);
    }
    m_vel = vel;
    m_yawRate = yawRate;
}

Vec3 CarBoxes::takeLoss() {
    const Vec3 v = m_loss;
    m_loss = Vec3();
    return v;
}

Vec3 CarBoxes::toWorld(const Vec3& l) const { return m_pos + rotate(Quat::rotY(m_yaw), l); }

void CarBoxes::advance(float h) {
    const float k = 1.0f - std::exp(-10.0f * h);
    m_pos += m_vel * h + m_err * k;
    m_yaw = wrapPi(m_yaw + m_yawRate * h + m_yawErr * k);
    m_err *= 1.0f - k;
    m_yawErr *= 1.0f - k;
    for (int i = 0; i < 2; ++i)
        if (m_foldJ[i] > 6.0f) m_fold[i] = std::min(m_fold[i] + h / 0.06f, 1.0f);
}

int CarBoxes::skin(CarSkinShape* out, int max) const {
    const CarBuild& b = m_b;
    const Quat q = Quat::rotY(m_yaw);
    const float L = b.halfLength, W = b.halfWidth;
    int n = 0;
    const auto add = [&](CarPart part, const Vec3& c, float pitch, const Vec3& half, float mass, float stiff, float force, float mu) {
        if (n >= max) return;
        CarSkinShape& s = out[n++];
        s.part = part;
        s.q = pitch != 0.0f ? q * Quat::rotX(pitch) : q;
        const Vec3 r = rotate(q, c);
        s.c = m_pos + r;
        s.half = half;
        s.vel = m_vel + cross(Vec3(0, m_yawRate, 0), r);
        s.mass = mass;
        s.stiff = stiff;
        s.force = force;
        s.friction = mu;
    };
    // A slab whose upper face runs from (y0, z0) at the front to (y1, z1).
    const auto slab = [&](CarPart part, float y0, float z0, float y1, float z1, float halfW, float thick, float mass, float stiff, float force, float mu) {
        const float a = std::atan2(y1 - y0, z0 - z1), len = std::sqrt(sq(y1 - y0) + sq(z0 - z1));
        const Vec3 up = rotate(Quat::rotX(a), Vec3(0, 1, 0));
        const Vec3 c = Vec3(0, (y0 + y1) * 0.5f, (z0 + z1) * 0.5f) - up * thick;
        add(part, c, a, Vec3(halfW, thick, len * 0.5f), mass, stiff, force, mu);
    };
    const float front = L - 0.07f, cowlZ = front - b.bonnetLen, roofZ = cowlZ - b.screenLen;
    add(CarPart::Bumper, Vec3(0, b.bumper, L - 0.14f), 0.0f, Vec3(W * 0.97f, 0.15f, 0.14f), 55.0f, 1.6e5f, 12000.0f, 0.40f);
    slab(CarPart::Bonnet, b.nose, front, b.cowl, cowlZ, W * 0.90f, 0.13f, 38.0f, 0.9e5f, 7500.0f, 0.24f);
    slab(CarPart::Windscreen, b.cowl, cowlZ, b.roof, roofZ, W * 0.80f, 0.10f, 30.0f, 1.1e5f, 7000.0f, 0.18f);
    slab(CarPart::Roof, b.roof, roofZ, b.roof - 0.03f, -L + 0.45f, W * 0.76f, 0.07f, 45.0f, 1.8e5f, 9000.0f, 0.22f);
    add(CarPart::Rear, Vec3(0, (0.30f + b.cowl) * 0.5f, -L + 0.16f), 0.0f, Vec3(W * 0.94f, (b.cowl - 0.30f) * 0.5f, 0.16f), 50.0f, 1.4e5f, 9000.0f, 0.40f);
    add(CarPart::Rear, Vec3(0, (b.cowl + b.roof - 0.05f) * 0.5f, -L + 0.36f), 0.0f, Vec3(W * 0.78f, (b.roof - 0.05f - b.cowl) * 0.5f, 0.12f), 30.0f, 1.1e5f, 7000.0f, 0.30f);
    for (int i = 0; i < 2; ++i) {
        const float s = i ? 1.0f : -1.0f;
        add(CarPart::Side, Vec3(s * (W - 0.10f), (0.24f + b.cowl) * 0.5f, 0.0f), 0.0f,
            Vec3(0.10f, (b.cowl - 0.24f) * 0.5f, L - 0.30f), 60.0f, 1.4e5f, 9000.0f, 0.35f);
        const float zf = lerpf(cowlZ, roofZ, 0.55f), zb = -L + 0.40f;
        add(CarPart::Side, Vec3(s * (W * 0.80f - 0.06f), (b.cowl + b.roof - 0.06f) * 0.5f, (zf + zb) * 0.5f), 0.0f,
            Vec3(0.06f, (b.roof - 0.06f - b.cowl) * 0.5f, (zf - zb) * 0.5f), 30.0f, 1.1e5f, 7000.0f, 0.28f);
    }
    if (b.mirrors)
        for (int i = 0; i < 2; ++i) {
            // Folded it lies back along the door.
            const float s = i ? 1.0f : -1.0f, f = m_fold[i];
            add(CarPart::Mirror, Vec3(s * (W + lerpf(0.11f, 0.02f, f)), b.cowl + 0.04f, cowlZ - 0.26f - 0.10f * f), 0.0f,
                Vec3(lerpf(0.105f, 0.045f, f), 0.075f, lerpf(0.045f, 0.10f, f)), 3.0f, 1.2e4f, f > 0.5f ? 200.0f : 750.0f, 0.35f);
        }
    return n;
}

void CarBoxes::took(int i, const Vec3& J, const Vec3& at) {
    (void)at;
    const Vec3 dv = flat(J) * (1.0f / std::max(m_b.mass, 1.0f));
    m_vel -= dv;
    m_loss += dv;
    m_given += length(J);
    if (m_b.mirrors && i >= 10 && i < 12) m_foldJ[i - 10] += length(J);
}

// ---------------------------------------------------------------------------
//  CarRam
// ---------------------------------------------------------------------------
CarRam::~CarRam() {
    if (!m_world) return;
    m_world->removeHook(this);
    for (int i = 0; i < kMaxShapes; ++i) m_world->rigids().removeBody(m_body[i]);
}

void CarRam::init(PhysWorld& world) {
    if (m_world) return;
    m_world = &world;
    RigidSet& rs = world.rigids();
    const int g = rs.newGroup();
    for (int i = 0; i < kMaxShapes; ++i) {
        RigidBody b;
        b.shape = RigidShapeKind::Box;
        b.group = g;
        b.layer = kLayer;
        b.collideMask = ~kLayer;         // two cars' boxes are the game's business
        // Kinematic: the static world is not looked up for it, it keeps nobody
        // awake and never sleeps. The mass comes after, in beforeStep: to the
        // bodies it meets it is a panel of so many kilograms.
        b.kinematic = true;
        b.restitution = 0.0f;
        b.rolling = 0.0f;
        m_body[i] = rs.addBody(b);
    }
    world.addHook(this);
    park();
}

void CarRam::park() {
    RigidSet& rs = m_world->rigids();
    for (int i = 0; i < kMaxShapes; ++i) {
        RigidBody& b = rs.body(m_body[i]);
        b.alive = b.awake = false;
        b.x = b.xp = Vec3(0, -900.0f, 0);
        b.v = b.w = Vec3();
        m_load[i] = 0.0f;
        m_off[i] = m_F[i] = Vec3();
    }
    m_live = false;
    m_n = 0;
    m_push = m_pinT = 0.0f;
}

void CarRam::attach(CarSurface* car) {
    if (!m_world || car == m_car) return;
    park();
    m_car = car;
    for (Watch& w : m_watch) w = Watch();
    if (!car) return;
    m_live = true;
    m_n = car->skin(m_skin, kMaxShapes);
    RigidSet& rs = m_world->rigids();
    for (int i = 0; i < m_n; ++i) {
        RigidBody& b = rs.body(m_body[i]);
        b.alive = b.awake = true;
        b.x = b.xp = m_skin[i].c;
        b.user = kShapeUser - (int)m_skin[i].part;
    }
}

void CarRam::watch(ActiveBody* body) {
    if (!body || touches(body)) return;
    for (Watch& w : m_watch)
        if (!w.body) { w = Watch(); w.body = body; return; }
}
void CarRam::unwatch(const ActiveBody* body) {
    for (Watch& w : m_watch) if (w.body == body) w = Watch();
}
const CarTouchState* CarRam::touches(const ActiveBody* body) const {
    for (const Watch& w : m_watch) if (body && w.body == body) return w.part;
    return nullptr;
}
float CarRam::sinceTouch(const ActiveBody* body) const {
    for (const Watch& w : m_watch) if (body && w.body == body) return w.last;
    return 99.0f;
}

void CarRam::beforeStep(float) {
    if (!m_live) return;
    RigidSet& rs = m_world->rigids();
    m_n = m_car->skin(m_skin, kMaxShapes);
    const Vec3 spin = m_car->spin();
    for (int i = 0; i < m_n; ++i) {
        const CarSkinShape& s = m_skin[i];
        RigidBody& b = rs.body(m_body[i]);
        b.half = s.half;
        b.q = s.q;
        b.w = spin;
        b.friction = s.friction;
        b.invMass = 1.0f / s.mass;
        b.invI = Vec3(1.0e-5f, 1.0e-5f, 1.0e-5f);      // the car holds it straight
        Vec3 F;
        if (m_load[i] <= 0.0f) {
            b.x = b.xp = s.c;
            b.v = s.vel;
        } else {
            const Vec3 e = s.c - b.x, rel = s.vel - b.v;
            // Metal that was pushed in does not throw anybody off again.
            const float back = saturate(-dot(rel, normalizeSafe(e, Vec3())) / 0.6f);
            F = e * (s.stiff * lerpf(1.0f, 0.12f, back)) + rel * (dampingOf(s) * lerpf(1.0f, 0.6f, back));
            F = clampLength(F, s.force);
        }
        b.force = F - m_world->gravity * s.mass;
        m_v0[i] = b.v;
        m_F[i] = F;
        m_off[i] = b.x - s.c;
    }
    const bool moving = m_n > 0 && length(m_skin[0].vel) > 0.05f;
    for (Watch& w : m_watch) {
        if (!w.body || !w.body->active()) continue;
        const bool sleeping = w.body->asleep();
        for (int p = 0; p < kPartCount; ++p) {
            const RigidBody& b = rs.body(w.body->rigidOf((Part)p));
            w.v0[p] = b.v;
            w.w0[p] = b.w;
            if (!sleeping || !moving) continue;
            // Nobody sleeps through a car.
            Vec3 at, n;
            float gap;
            for (int i = 0; i < m_n; ++i)
                if (nearBox(b, m_skin[i], 0.05f, at, n, gap)) { w.body->wake(); break; }
        }
    }
}

void CarRam::afterStep(float h) {
    if (!m_live) return;
    RigidSet& rs = m_world->rigids();
    Vec3 J[kMaxShapes];
    float push = 0.0f;
    for (int i = 0; i < m_n; ++i) {
        const CarSkinShape& s = m_skin[i];
        RigidBody& b = rs.body(m_body[i]);
        if (m_load[i] > 0.0f && lengthSq(b.v - m_v0[i]) == 0.0f && lengthSq(m_F[i]) > 0.0f) {
            // Nobody near: the world did not step it, so it goes home by itself.
            b.v += m_F[i] * (h / s.mass);
            b.x += b.v * h;
        }
        b.force = Vec3();
        // The bodies got what the spring gave and the panel did not keep.
        J[i] = m_F[i] * h - (b.v - m_v0[i]) * s.mass;
        if (lengthSq(J[i]) > sq(2.0e-3f)) m_load[i] = 0.25f;
        else {
            J[i] = Vec3();
            m_load[i] = std::max(m_load[i] - h, lengthSq(b.x - (s.c + s.vel * h)) > sq(0.004f) ? h : 0.0f);
        }
        push += length(J[i]) / h;
    }
    m_push = damp(m_push, push, 60.0f, h);
    m_pinT = m_push > 1500.0f ? std::min(m_pinT + h, 0.5f) : std::max(m_pinT - 4.0f * h, 0.0f);

    Vec3 where[kMaxShapes];
    for (int i = 0; i < m_n; ++i) where[i] = rs.body(m_body[i]).x;
    for (Watch& w : m_watch) {
        if (!w.body || !w.body->active()) continue;
        w.t += h;
        w.last += h;
        for (int p = 0; p < kPartCount; ++p) {
            CarTouchState& t = w.part[p];
            const RigidBody& b = rs.body(w.body->rigidOf((Part)p));
            int on = -1;
            float best = 1.0e9f, gap;
            Vec3 at, n;
            if (b.hitPeak > 0.0f)
                for (int i = 0; i < m_n; ++i) {
                    if (lengthSq(J[i]) <= 0.0f) continue;
                    CarSkinShape s = m_skin[i];
                    s.c = rs.body(m_body[i]).x;
                    if (nearBox(b, s, 0.02f, at, n, gap) && gap < best && dot(b.hitJ, n) > 0.0f) {
                        best = gap;
                        on = i;
                        t.at = at;
                        t.n = n;
                    }
                }
            const bool was = t.now;
            t.now = on >= 0;
            if (!t.now) continue;
            w.last = 0.0f;
            t.last = m_skin[on].part;
            t.J += dot(b.hitJ, t.n);
            where[on] = t.at;
            if (!was) {
                const Vec3 skin = m_v0[on] + cross(m_car->spin(), t.at - m_skin[on].c);
                const Vec3 mine = w.v0[p] + cross(w.w0[p], t.at - b.x);
                t.closing = std::max(dot(skin - mine, t.n), 0.0f);
                ++t.hits;
            }
            if (!t.ever) { t.ever = true; t.on = t.last; t.first = w.t; }
        }
    }
    for (int i = 0; i < m_n; ++i)
        if (lengthSq(J[i]) > 0.0f) m_car->took(i, J[i], where[i]);
    m_car->advance(h);
}

// ---------------------------------------------------------------------------
//  CarHit: before it arrives
// ---------------------------------------------------------------------------
void CarHit::init(const HumanRig& rig, const Physique& phys, uint32_t seed) {
    m_rig = &rig;
    m_phys = phys;
    m_rng = (seed + 7u) * 2654435761u ^ 0x9e3779b9u;
    for (int i = 0; i < 3; ++i) rnd01();
    m_k = rig.scale;
    m_arm = rig.armScale;
    m_trunk = rig.trunkScale;
    m_poser.init(rig);
    m_log.reset();
    calm();
}

float CarHit::rnd01() {
    m_rng ^= m_rng << 13;
    m_rng ^= m_rng >> 17;
    m_rng ^= m_rng << 5;
    return (float)(m_rng & 0xFFFFFFu) / 16777216.0f;
}

void CarHit::calm() {
    m_ttc = 99.0f;
    m_brace = m_seenT = 0.0f;
    m_hopT = -1.0f;
    m_hop = 0.0f;
    m_seen = false;
}

bool CarHit::watch(const VehicleSense& car, const Vec3& feet, const Vec3& vel, bool sees, float dt) {
    VehicleSense wide = car;                        // a door mirror sticks out
    if (length(flat(car.bodyVel) - flat(vel)) > 4.0f) wide.halfWidth += 0.16f;
    m_ttc = carTimeToContact(wide, feet, vel, 0.20f * m_k, cfg.seeAhead + 0.3f);
    if (m_ttc > cfg.seeAhead) {
        m_seenT = std::max(m_seenT - dt, 0.0f);
        if (m_ttc > cfg.seeAhead + 0.25f) m_seen = false;
        return false;
    }
    const Vec3 rel = flat(carPointVel(car, feet)) - flat(vel);
    m_closing = length(rel);
    m_from = normalizeSafe(rel, car.fwd) * -1.0f;
    if (sees && !m_seen) {
        m_seen = true;
        m_willHop = rnd01() < 0.65f;
    }
    if (m_seen) m_seenT += dt;
    return m_ttc <= cfg.takeAhead + dt && m_closing > 1.2f;
}

Vec3 CarHit::bodyFrame(const Vec3& w, float yaw) const { return rotate(Quat::rotY(-yaw), w); }

// An arm along a direction given in the body's own yaw frame, elbow bent so
// many radians the way elbows go.
void CarHit::armTo(Pose& p, int side, const Vec3& dir, float elbow, float w) const {
    const HumanRig& r = *m_rig;
    const size_t ua = (size_t)r.upperarm[side], la = (size_t)r.lowerarm[side];
    const Vec3 d = normalizeSafe(dir, Vec3(0, -1, 0));
    p.localRot[ua] = slerp(p.localRot[ua], fromTo(Vec3(0, -1, 0), d), w);
    p.localRot[la] = slerp(p.localRot[la], Quat::rotX(-elbow), w);
}

void CarHit::layer(float dt, Pose& pose) {
    if (!m_rig) return;
    // A look takes a sixth of a second to become a hand.
    const bool act = m_seen && m_seenT > 0.16f && m_ttc < cfg.seeAhead && m_closing > 1.6f;
    m_brace = damp(m_brace, act ? 1.0f : 0.0f, act ? 13.0f : 5.0f, dt);
    if (m_hopT >= 0.0f) m_hopT += dt;
    else if (act && m_willHop && m_ttc < 0.17f && m_closing > cfg.shoveSpeed) m_hopT = 0.0f;
    m_hop = m_hopT >= 0.0f ? std::max(1.75f * m_hopT - 4.9f * m_hopT * m_hopT, 0.0f) * m_k : 0.0f;
    if (m_brace < 0.01f && m_hop <= 0.0f) return;

    const HumanRig& r = *m_rig;
    const float w = m_brace, yaw = quatYawOf(pose.worldRot[(size_t)r.pelvis]);
    const Vec3 d = bodyFrame(m_from, yaw);
    // Weight away from it, face towards it.
    const Vec3 ax = cross(Vec3(0, 1, 0), d * -1.0f);
    pose.localRot[(size_t)r.spine1] = Quat::axisAngle(ax, 0.10f * w) * pose.localRot[(size_t)r.spine1];
    pose.localRot[(size_t)r.spine2] = Quat::axisAngle(ax, 0.08f * w) * pose.localRot[(size_t)r.spine2];
    const float look = clampf(std::atan2(d.x, d.z), -1.15f, 1.15f);
    pose.localRot[(size_t)r.neck] = slerp(pose.localRot[(size_t)r.neck], Quat::rotY(look * 0.5f), w);
    pose.localRot[(size_t)r.head] = slerp(pose.localRot[(size_t)r.head], Quat::rotY(look * 0.5f), w);
    for (int i = 0; i < 2; ++i) {
        const float s = i ? 1.0f : -1.0f;
        // Each hand on its own side of the line to the car; the far one only as
        // far across as a shoulder goes.
        Vec3 to(d.x, -0.75f, d.z);
        if (to.x * s < 0.10f) to.x = s * lerpf(0.10f, -0.35f, saturate(-to.x * s));
        if (to.z < -0.35f) to.z = -0.35f;
        armTo(pose, i, to, 1.05f, w);
        pose.localRot[(size_t)r.hand[i]] = slerp(pose.localRot[(size_t)r.hand[i]], Quat::rotX(0.55f), w);
    }
    if (m_hop > 0.0f) {
        const float up = saturate(m_hop / (0.12f * m_k));
        pose.localPos[(size_t)r.root].y += m_hop;
        for (int i = 0; i < 2; ++i) {
            pose.localRot[(size_t)r.thigh[i]] = slerp(pose.localRot[(size_t)r.thigh[i]], Quat::rotX(-0.55f), up * 0.8f);
            pose.localRot[(size_t)r.calf[i]]  = slerp(pose.localRot[(size_t)r.calf[i]], Quat::rotX(1.05f), up * 0.8f);
        }
    }
    pose.computeWorld(r.skel);
}

// ---------------------------------------------------------------------------
//  CarHit: and after
// ---------------------------------------------------------------------------
void CarHit::setContact(CarRam* ram, ActiveBody* body) {
    if (m_ram && m_body && (ram != m_ram || body != m_body)) m_ram->unwatch(m_body);
    m_ram = ram;
    m_body = body;
}

void CarHit::begin(const BodySense& s, const BodyEvent& why) {
    m_t = m_restT = m_over = 0.0f;
    m_touchT = -1.0f;
    m_racing = false;
    m_log.reset();
    for (Blow& b : m_blow) b = Blow();
    const Vec3 rel = flat(why.surfaceVel) - flat(s.comVel);
    m_closing = length(rel);
    m_way = normalizeSafe(flat(why.surfaceVel), normalizeSafe(rel, Vec3(0, 0, 1)));
    m_from = normalizeSafe(rel, m_way) * -1.0f;
    m_kind = m_closing <= cfg.shoveSpeed ? CarHitKind::Shove : CarHitKind::Hit;
    m_aware = m_seen && m_seenT > 0.16f;
    m_react = m_aware ? 0.02f : cfg.surprise * (0.80f + 0.55f * rnd01());
    m_side = rnd01() < 0.5f ? -1.0f : 1.0f;
    m_tuck = rnd01();
    m_wild = rnd01() * TWO_PI;
    fallkit::poseFromSense(*m_rig, s, m_start);
    if (m_ram && m_body) { m_ram->unwatch(m_body); m_ram->watch(m_body); }
}

BodyMode CarHit::update(const BodySense& s, float dt, BodyGoal& goal) {
    if (!m_rig) return BodyMode::Fall;
    dt = clampf(dt, 1.0f / 480.0f, 1.0f / 15.0f);
    m_t += dt;
    const CarTouchState* T = m_ram ? m_ram->touches(m_body) : nullptr;
    noteImpacts(s, dt);
    if (!s.alive || !s.conscious) return BodyMode::Limp;
    if (!m_ram || !m_ram->count()) return BodyMode::Fall;

    bool front = false, flank = false;
    if (T)
        for (int p = 0; p < kPartCount; ++p) {
            if (!T[p].ever) continue;
            const bool side = T[p].on == CarPart::Mirror || T[p].on == CarPart::Side;
            (side ? flank : front) = true;
        }
    if (!front && !flank) {
        // A few hundredths of a second in which nothing has happened yet.
        goal.pose.localRot = m_start.localRot;
        goal.pose.localRot[(size_t)m_rig->root] = m_start.localRot[(size_t)m_rig->root];
        goal.aid = 0.45f;
        goal.aidVel = flat(s.comVel);
        goal.aidYaw = quatYawOf(m_start.localRot[(size_t)m_rig->root]);
        goal.pose.localPos[(size_t)m_rig->pelvis] = m_start.localPos[(size_t)m_rig->pelvis];
        return m_t > 0.40f ? BodyMode::Balance : BodyMode::Car;
    }
    if (m_touchT < 0.0f) {
        m_touchT = 0.0f;
        if (m_kind == CarHitKind::Hit && !front) m_kind = CarHitKind::Clip;
    } else m_touchT += dt;
    if (m_kind == CarHitKind::Clip && front) m_kind = CarHitKind::Hit;

    const float off = m_ram ? m_ram->sinceTouch(m_body) : 99.0f;
    switch (m_kind) {
    case CarHitKind::Shove: {
        if (!shove(s, dt, goal)) return BodyMode::Fall;
        // Stopped, or gone: they stand by themselves.
        const float carV = length(flat(m_ram->shapes()[0].vel));
        const bool over = off > 0.12f || carV < 0.35f;
        m_restT = over && s.up.y > 0.80f && s.feetDown > 0 ? m_restT + dt : 0.0f;
        return m_restT > 0.10f && length(flat(s.comVel)) < 1.6f ? BodyMode::Balance : BodyMode::Car;
    }
    case CarHitKind::Clip:
        // A door mirror takes an arm along and turns the rest: the feet see to it.
        hit(s, dt, goal);
        goal.aid = 0.30f;
        goal.aidVel = flat(s.comVel);
        goal.aidYaw = s.yaw;
        return off > 0.03f ? BodyMode::Balance : BodyMode::Car;
    default: break;
    }
    hit(s, dt, goal);
    if (off < cfg.freeTime || m_touchT < 0.15f) return BodyMode::Car;
    if (s.feetDown > 0 && s.up.y > 0.85f && length(s.comVel) < 2.0f) return BodyMode::Balance;
    return s.timeToGround > 0.55f && s.timeToGround < 90.0f ? BodyMode::Air : BodyMode::Fall;
}

bool CarHit::caughtAgain(const BodySense& s) const {
    if (!m_ram || !m_ram->count() || m_ram->sinceTouch(m_body) > 0.02f || !s.conscious || !s.alive) return false;
    const CarTouchState* T = m_ram->touches(m_body);
    int on = 0;
    for (int p = 0; p < (int)Part::ThighL; ++p) on += T[p].now && T[p].n.y > 0.5f ? 1 : 0;
    // Lying on it: the trunk rests there, well above the road.
    return on > 0 && s.comAbove > 0.75f * m_ram->shapes()[0].half.y + 0.45f && T[idx(Part::Pelvis)].now + T[idx(Part::Belly)].now + T[idx(Part::Chest)].now > 0;
}

// The bumper of a car that was nearly stopped: at the knees and slow. They go
// along with it, as somebody is walked off by a crowd: the hips stay a hand's
// breadth ahead of the metal, the feet hurry after them, and because the push
// is at the knees the trunk is over the bonnet and a hand goes down on it.
// Balance has them again as soon as the car has nothing more to say.
bool CarHit::shove(const BodySense& s, float dt, BodyGoal& goal) {
    const HumanRig& r = *m_rig;
    const CarTouchState* T = m_ram->touches(m_body);
    const Vec3 right = yawRight3(m_yaw0);
    const float carV = std::max(dot(flat(m_ram->shapes()[0].vel), m_way), 0.0f);
    if (!m_racing) {
        m_racing = true;
        m_yaw0 = s.yaw;
        Pose p;
        fallkit::poseFromSense(r, s, p);
        m_poser.floorY = s.groundY;
        m_poser.start(p, flat(s.at(Part::Pelvis).vel), 0.20f);
        m_plan = flat(s.at(Part::Pelvis).pos);
        m_planV = std::max(dot(flat(s.comVel), m_way), 0.0f);
        m_drift = flat(s.comVel) - m_way * dot(flat(s.comVel), m_way);
        m_front = -1.0e9f;
        m_hipY = s.at(Part::Pelvis).pos.y - s.groundY;
        for (int i = 0; i < 2; ++i) {
            ShoveFoot& ft = m_foot[i];
            ft = ShoveFoot();
            ft.at = p.worldPos[(size_t)r.foot[i]];
            ft.at.y = s.groundY;
            ft.yaw = quatYawOf(p.worldRot[(size_t)r.foot[i]]);
        }
    }
    // Where the metal is, along its way.
    m_front += carV * dt;
    for (int p = 0; p < kPartCount; ++p)
        if (T && T[p].now && T[p].last != CarPart::Windscreen && T[p].at.y < s.groundY + 0.8f * m_hipY) m_front = std::max(m_front, dot(T[p].at, m_way));
    const float off = m_ram->sinceTouch(m_body);
    const bool pushing = off < 0.12f && carV > 0.35f;
    m_planV = damp(m_planV, pushing ? carV : std::min(carV, m_planV), 22.0f, dt);
    m_drift = m_drift * std::exp(-5.0f * dt);
    m_plan += (m_way * m_planV + m_drift) * dt;
    const float behind = m_front + 0.15f * m_k - dot(m_plan, m_way);
    if (behind > 0.0f && m_front > -1.0e8f) m_plan += m_way * behind;
    // The body as it is has a say too, or the plan walks off without it.
    const Vec3 err = flat(s.at(Part::Pelvis).pos) - m_plan;
    m_plan += clampLength(err, 0.3f * m_k) * (1.0f - std::exp(-3.0f * dt));

    // ---- the feet: always the one further behind, one at a time -------------
    const float stepT = 0.19f * std::sqrt(m_k);
    const Vec3 lead = m_way * (m_planV * (stepT + 0.08f)) + m_drift * stepT;
    const auto place = [&](int i) {
        Vec3 to = m_plan + lead + right * ((i ? 1.0f : -1.0f) * (r.hipHalfWidth + 0.05f * m_k));
        to.y = fallkit::groundUnder(s, Vec3(to.x, s.groundY + 0.4f * m_k, to.z));
        return to;
    };
    bool busy = false;
    for (int i = 0; i < 2; ++i) {
        ShoveFoot& ft = m_foot[i];
        if (ft.t >= 1.0f) continue;
        ft.t = std::min(ft.t + dt / stepT, 1.0f);
        ft.to = lerp(place(i), ft.to, smoothstep01(ft.t));
        ft.at = lerp(ft.from, ft.to, smoothstep01(ft.t));
        ft.lift = 4.0f * ft.t * (1.0f - ft.t) * 0.075f * m_k;
        busy = busy || ft.t < 0.75f;
    }
    if (!busy) {
        const float d0 = lengthXZ(place(0) - m_foot[0].at), d1 = lengthXZ(place(1) - m_foot[1].at);
        const int i = m_foot[0].t >= 1.0f && (m_foot[1].t < 1.0f || d0 > d1) ? 0 : 1;
        if (m_foot[i].t >= 1.0f && std::max(d0, d1) > 0.10f * m_k) {
            m_foot[i].from = m_foot[i].to = m_foot[i].at;
            m_foot[i].t = 0.0f;
        }
    }

    // ---- the pose ----------------------------------------------------------
    m_over = damp(m_over, pushing ? 1.0f : 0.0f, m_touchT < 0.4f ? 13.0f : 4.5f, dt);
    const Vec3 d = bodyFrame(m_from, m_yaw0);
    const float stand = r.skel.bindWorldPos[(size_t)r.pelvis].y;
    m_hipY = damp(m_hipY, stand * (0.955f - 0.025f * m_over), 9.0f, dt);
    m_poser.pelvisAt = m_plan + Vec3(0, s.groundY + m_hipY, 0);
    m_poser.pelvisRot = Quat::rotY(m_yaw0 + clampf(std::atan2(d.x, d.z), -0.9f, 0.9f) * 0.35f * m_over);
    m_poser.bend = (0.08f + 0.30f * std::max(d.z, 0.25f)) * m_over;
    m_poser.tip = 0.28f * d.x * m_over;
    m_poser.twist = clampf(std::atan2(d.x, d.z), -1.0f, 1.0f) * 0.30f * m_over;
    m_poser.headPitch = 0.15f * m_over;
    m_poser.headYaw = clampf(std::atan2(d.x, d.z), -1.0f, 1.0f) * 0.4f * m_over;
    for (int i = 0; i < 2; ++i) {
        const float s1 = i ? 1.0f : -1.0f, mine = saturate(0.5f + d.x * s1 * 0.8f + 0.4f * std::max(d.z, 0.0f));
        m_poser.arm[i].raise = lerpf(0.25f, 0.95f * std::max(d.z, 0.3f), mine) * m_over;
        m_poser.arm[i].spread = lerpf(0.45f, 0.75f * std::fabs(d.x), mine) * m_over + 0.12f;
        m_poser.arm[i].elbow = lerpf(0.9f, 0.35f, mine) * m_over + 0.25f;
        ShoveFoot& ft = m_foot[i];
        m_poser.place(2 + i, m_poser.footAt(i, ft.at + Vec3(0, ft.lift, 0), ft.yaw, 0.25f * std::sin(PI * ft.t)));
    }
    m_poser.update(dt);
    goal.pose = m_poser.pose();
    goal.setStrength(1.0f);
    goal.stiffness = 1.2f;
    // The back holds: a push at the knees throws it at the bonnet.
    goal.strength[(int)Part::Belly] = goal.strength[(int)Part::Chest] = 1.6f;
    goal.strength[(int)Part::ThighL] = goal.strength[(int)Part::ThighR] = 1.4f;
    for (int i = 0; i < 2; ++i) {
        LimbReach& l = goal.limb(i ? Limb::FootR : Limb::FootL);
        l.at = m_foot[i].at + Vec3(0, m_foot[i].lift, 0) + yawForward(m_foot[i].yaw) * (0.055f * m_k);
        l.weight = m_foot[i].t < 1.0f ? 0.85f : 0.30f;
        goal.strength[(int)Part::UpperArmL + i] = goal.strength[(int)Part::ForearmL + i] = lerpf(0.8f, 1.3f, m_over);
    }
    goal.aid = 0.85f;
    goal.aidVel = m_way * m_planV + m_drift - clampLength(err, 0.3f) * 4.0f;
    goal.aidYaw = quatYawOf(goal.pose.localRot[(size_t)r.root]);
    // Next to nothing while the metal pushes: whatever holds them to a place
    // then is a wall the car runs into. All the more once it has stopped.
    goal.path = lerpf(0.62f, 0.16f, smoothstep01(m_over * 1.6f)) * smoothstep01(m_touchT / 0.10f);
    handsOnBonnet(s, goal, m_over);
    // Folded over a bonnet is not down: the hips are what tells.
    return s.at(Part::Pelvis).pos.y - s.groundY > 0.58f * stand && s.up.y > (pushing ? -0.2f : 0.25f);
}

void CarHit::handsOnBonnet(const BodySense& s, BodyGoal& goal, float w) {
    if (!m_ram || w <= 0.0f) return;
    for (int i = 0; i < m_ram->count(); ++i) {
        const CarSkinShape& b = m_ram->shapes()[i];
        if (b.part != CarPart::Bonnet) continue;
        for (int h = 0; h < 2; ++h) {
            const Vec3 sh = fallkit::shoulderPos(*m_rig, s, h);
            const Vec3 l = rotate(conjugate(b.q), sh - b.c);
            const Vec3 on(clampf(l.x, -b.half.x + 0.10f, b.half.x - 0.10f), b.half.y, clampf(l.z, -b.half.z, b.half.z - 0.15f));
            const Vec3 at = b.c + rotate(b.q, on);
            const float d = length(at - sh), reach = m_rig->armReach + 0.07f * m_arm;
            const float can = 1.0f - ease((d / std::max(reach, 0.1f) - 0.92f) / 0.10f);
            // Not through the body: the hand on the car's side of it.
            const Vec3 across = flat(sh - s.com);
            const float mine = ease((dot(across, m_from) / (0.10f * m_k) + 1.2f) * 0.8f);
            const float g = w * can * mine;
            LimbReach& r = goal.limb(h ? Limb::HandR : Limb::HandL);
            if (g < 0.05f || g < r.weight) continue;
            r.weight = g;
            r.at = at + b.vel * (1.0f / 120.0f);
            r.normal = rotate(b.q, Vec3(0, 1, 0));
            r.grip = 0.0f;
        }
        return;
    }
}

// A hit proper. The legs go with the bumper, the trunk lies down over it, and
// the only thing anybody manages to do is get the arms in front of the face.
void CarHit::hit(const BodySense& s, float dt, BodyGoal& goal) {
    const HumanRig& r = *m_rig;
    const float yaw = s.yaw;
    const float act = ease((m_touchT - m_react) / 0.13f);        // how much of an answer there is by now
    const float late = ease((m_touchT - 0.45f) / 0.35f);         // over the car, or off it
    Pose& p = goal.pose;

    // Which way the car is, in the trunk's own frame: they fold towards it.
    const Vec3 d = bodyFrame(m_from, yaw);
    const Vec3 ax = cross(Vec3(0, 1, 0), d);
    const float fold = lerpf(0.15f, 0.70f, act) * (1.0f - 0.6f * late);
    p.localRot[(size_t)r.spine1] = Quat::axisAngle(ax, fold * 0.40f);
    p.localRot[(size_t)r.spine2] = Quat::axisAngle(ax, fold * 0.35f);
    p.localRot[(size_t)r.chest]  = Quat::axisAngle(ax, fold * 0.25f);
    // Chin in, face turned from the glass.
    const float away = d.x > 0.0f ? -1.0f : 1.0f;
    p.localRot[(size_t)r.neck] = Quat::rotY(away * 0.30f * act) * Quat::rotX(0.18f * act);
    p.localRot[(size_t)r.head] = Quat::rotY(away * 0.25f * act) * Quat::rotX(0.16f * act);
    for (int i = 0; i < 2; ++i) {
        const float sg = i ? 1.0f : -1.0f, lead = sg == m_side ? 1.0f : 0.6f;
        p.localRot[(size_t)r.thigh[i]] = Quat::rotZ(sg * 0.14f) * Quat::rotX(-0.16f - 0.10f * act * lead + 0.10f * late);
        p.localRot[(size_t)r.calf[i]]  = Quat::rotX(0.28f + 0.18f * act * lead);
        p.localRot[(size_t)r.foot[i]]  = Quat::rotX(0.20f);
        // Up in front of the face; on the far side of the car they fly out to
        // meet whatever comes next.
        const Vec3 cover(sg * 0.22f, 0.42f, 0.90f), out(sg * 0.85f, 0.05f, 0.45f);
        armTo(p, i, lerp(lerp(Vec3(sg * 0.30f, -1.0f, 0.15f), cover, act), out, late * (0.6f + 0.4f * lead)), lerpf(0.35f, lerpf(1.95f, 0.70f, late), act), 1.0f);
    }
    for (int q = 0; q < kPartCount; ++q) {
        const Part pt = (Part)q;
        float v = 0.35f;
        if (pt == Part::Head) v = lerpf(0.35f, 0.95f, act);
        else if (pt == Part::Belly || pt == Part::Chest) v = lerpf(0.16f, 0.50f, act);
        else if (pt >= Part::UpperArmL && pt <= Part::HandR) v = lerpf(0.12f, 0.75f, act);
        else if (pt >= Part::ThighL) v = lerpf(0.18f, 0.50f, act * ease((m_touchT - 0.14f) / 0.10f));
        goal.strength[q] = v;
    }
    goal.stiffness = 0.7f;

    const Vec3 car = m_ram && m_ram->count() ? m_ram->shapes()[0].vel : Vec3();
    // A real back is laid down by the bonnet along the whole of its length and
    // stays laid: the metal gives, the clothes hold. Here a few hard parts meet
    // a few flat boxes and the swing of the legs would carry on into a
    // headstand, so the hips are steered to lying, head to the glass, by no
    // more than one person could do it with their hands.
    const float held = m_ram ? 1.0f - ease((m_ram->sinceTouch(m_body) - 0.06f) / 0.12f) : 0.0f;
    if (held > 0.0f && m_kind == CarHitKind::Hit) {
        const Quat q = s.at(Part::Pelvis).rot;
        const Vec3 to = normalize(m_way * -0.92f + Vec3(0, 0.38f, 0));
        p.localRot[(size_t)r.pelvis] = fromTo(rotate(q, Vec3(0, 1, 0)), to) * q;
        p.localPos[(size_t)r.pelvis].y = 0.05f;
        goal.aid = 0.90f * held;
        goal.aidVel = flat(s.comVel);
        goal.aidYaw = 0.0f;
    }
    // Left lying on the bonnet of a car that has stopped: they slide off it.
    const bool lying = m_ram && m_ram->sinceTouch(m_body) < 0.05f && length(flat(s.comVel) - flat(car)) < 0.7f && length(flat(car)) < 2.5f;
    m_restT = lying ? m_restT + dt : std::max(m_restT - dt, 0.0f);
    if (m_restT > 0.30f && m_ram && m_ram->count()) {
        const CarSkinShape& b = m_ram->shapes()[0];              // the bumper: the middle of the nose
        const Vec3 l = rotate(conjugate(b.q), s.com - b.c);
        const Vec3 out = rotate(b.q, std::fabs(l.x) > 0.45f * b.half.x ? Vec3(signf(l.x), 0, 0.25f) : Vec3(0.3f * m_side, 0, 1.0f));
        goal.aid = 0.35f * ease((m_restT - 0.30f) / 0.4f);
        goal.aidVel = normalizeSafe(flat(out), m_way) * 1.1f + flat(car);
        goal.aidYaw = 0.0f;
        p.localRot[(size_t)r.pelvis] = s.at(Part::Pelvis).rot;
        p.localPos[(size_t)r.pelvis].y = 0.05f;
    }
}

void CarHit::noteImpacts(const BodySense& s, float dt) {
    const CarTouchState* T = m_ram ? m_ram->touches(m_body) : nullptr;
    BodySense ground = s;                // the same without what the car did
    if (T)
        for (int p = 0; p < kPartCount; ++p) {
            Blow& b = m_blow[p];
            if (T[p].now) ground.part[p].hit = 0.0f;
            if (T[p].hits > b.hits) {
                if (b.t < 0.0f) { b.t = 0.0f; b.J0 = b.hits ? T[p].J : 0.0f; b.v = 0.0f; }
                b.hits = T[p].hits;
                b.v = std::max(b.v, T[p].closing);
            }
            if (b.t < 0.0f) continue;
            b.t += dt;
            if (b.t < 0.09f) continue;
            const float m = s.mass * partMassShare((Part)p) * 3.0f;
            const float e = std::min(0.5f * (T[p].J - b.J0) * b.v, 0.5f * m * sq(b.v));
            b.t = -1.0f;
            if (b.v < m_log.minSpeed || e < m_log.minEnergy) continue;
            BodyHitImpact i;
            i.part = (Part)p;
            i.zone = hitZoneOf(i.part);
            i.side = (int8_t)sideOf(i.part);
            i.energy = e;
            i.speed = b.v;
            i.at = T[p].at;
            m_log.add(i);
        }
    m_log.feed(ground, dt);
}

} // namespace pm
