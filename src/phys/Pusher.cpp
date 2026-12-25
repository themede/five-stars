// =============================================================================
//  Pusher.cpp - legs, soles and shoulders.
// =============================================================================
#include "Pusher.h"
#include "Collide.h"
#include "Hold.h"
#include <algorithm>
#include <cmath>

namespace pm {

static const float kStep = 0.8f, kLeg = 10.0f;          // m from one footfall to the next, kg

// ----------------------------------------------------------- body shapes ---
// The person's rod against one body: at most 4 points, normals from the body
// to the person. Of several pieces the one that is nearest or deepest in: the
// others have their turn once that one is dealt with.
static int meet(const Vec3& a0, const Vec3& a1, float r, const RigidBody& b, float margin, Vec3* n, Vec3* pa, Vec3* pb) {
    ConvexShape rod;
    rod.kind = ConvexShape::Round;
    rod.a0 = a0 - b.x;
    rod.a1 = a1 - b.x;
    rod.r = r;
    int most = 0;
    float least = 1.0e9f;
    for (int i = 0, c = rigidShapeCount(b); i < c; ++i) {
        ConvexShape s;
        rigidShapeAt(b, i, b.x, s);
        Vec3 nn[4], qa[4], qb[4];
        const int k = collide(rod, s, margin, nn, qa, qb);
        float sep = 1.0e9f;
        for (int j = 0; j < k; ++j) sep = std::min(sep, dot(qa[j] - qb[j], nn[j]));
        if (sep >= least) continue;
        least = sep;
        most = k;
        for (int j = 0; j < k; ++j) { n[j] = nn[j]; pa[j] = qa[j] + b.x; pb[j] = qb[j] + b.x; }
    }
    return most;
}

static float topOf(const RigidBody& b) {
    Vec3 lo, hi;
    rigidBounds(b, lo, hi);
    return hi.y;
}

void Pusher::init(PropWorld& props, const Vec3& feet, const PusherSpec& s) {
    shutdown();
    spec = s;
    m_props = &props;
    m_near.reserve(64);
    m_walls.reserve(64);
    props.phys().addHook(this);
    place(feet);
}

void Pusher::shutdown() {
    if (!m_props) return;
    m_props->phys().removeHook(this);
    m_props = nullptr;
}

void Pusher::place(const Vec3& feet) {
    m_x = m_px = feet;
    m_v = Vec3();
    m_crouch = m_push = m_spring = m_springT = 0.0f;
    m_grounded = false;
    m_under = -1;
    m_tick = (int)std::floor(feet.x * 3.0f + feet.z * 5.0f) & 7;    // a crowd does not look round all at once
    findNear();
}

void Pusher::jump(float speed) {
    if (!m_grounded) return;
    m_v.y = std::max(m_v.y, m_carry.y) + speed;
    m_grounded = false;
    // The push-off is a tenth of a second long for what they stood on.
    m_springT = 0.1f;
    m_spring = spec.mass * speed / m_springT;
}

// ----------------------------------------------------- what is about them ---
void Pusher::findNear() {
    m_near.clear();
    const RigidSet& rs = m_props->phys().rigids();
    const Vec3 c = m_x + Vec3(0, 0.5f * spec.height, 0);
    const float reach = 0.5f * spec.height + spec.radius + 0.3f;
    const float ahead = 10.0f * m_props->phys().stepDt;     // until this is asked again, and a little
    for (int i = 0; i < rs.bodyCount(); ++i) {
        const RigidBody& b = rs.body(i);
        if (!b.alive) continue;
        const float r = reach + rigidReach(b) + length(b.v - m_v) * ahead;
        if (lengthSq(b.x - c) < r * r) m_near.push_back(i);
    }
}

// How high a loose thing one still steps on to rather than into: a light one
// goes over under a foot put on its edge, a heavy one is a step.
float Pusher::stepOf(const RigidBody& b) const {
    if (b.invMass <= 0.0f) return spec.step;
    return lerpf(spec.stepLoose, spec.step, saturate((b.mass() - 10.0f) / 15.0f));
}

// A can, a bottle or a ball is not something one stands on: the foot moves it
// aside or comes down beside it. What the game itself moves (a lift) is.
bool Pusher::canStandOn(const RigidBody& b) const {
    if (b.invMass <= 0.0f) return true;
    if (b.shape == RigidShapeKind::Sphere && b.radius < 0.4f) return false;
    if (b.shape == RigidShapeKind::Capsule && b.radius < 0.10f) return false;
    if ((b.shape == RigidShapeKind::Box || b.shape == RigidShapeKind::Compound) && std::max(b.half.x, std::max(b.half.y, b.half.z)) < 0.09f) return false;
    return b.mass() > 0.3f;
}

int Pusher::inHands() const { return m_hold && m_hold->state() != HoldState::Drag ? m_hold->body() : -1; }

Pusher::Under Pusher::probe() const {
    Under u;
    const PhysWorld& pw = m_props->phys();
    const RigidSet& rs = pw.rigids();
    const int held = inHands();
    // Under the middle of the feet and round them: standing half off a crate
    // is standing on the crate.
    const float ring = 0.6f * spec.radius;
    const Vec3 off[5] = { Vec3(), Vec3(ring, 0, 0), Vec3(-ring, 0, 0), Vec3(0, 0, ring), Vec3(0, 0, -ring) };
    struct Foot { float y; Vec3 at; int body; uint8_t mat; } foot[5];
    int n = 0;
    const Vec3 base = feet();               // not m_x: with bent knees that is inside the floor
    for (const Vec3& o : off) {
        const Vec3 from = base + o + Vec3(0, spec.step + 0.02f, 0), to = base + o - Vec3(0, 0.3f, 0);
        PhysRayHit h;
        bool ok = physRayShapes(pw.statics(), m_walls, from, to, h) && h.normal.y > 0.6f;
        if (!ok) h = PhysRayHit();
        for (int i : m_near) {
            const RigidBody& b = rs.body(i);
            if (!b.alive || i == held || i == m_skip || !canStandOn(b)) continue;
            float t = h.t;
            Vec3 nn;
            if (!physRayBody(b, from, to, t, nn) || nn.y < 0.6f) continue;
            // What one is already on may be as high as it likes; a thing in
            // the way has to be low to be a step.
            if (i != m_under && from.y + (to.y - from.y) * t > base.y + stepOf(b)) continue;
            ok = true;
            h.t = t;
            h.body = i;
            h.material = b.material;
        }
        if (ok) foot[n++] = { from.y + (to.y - from.y) * h.t, from + (to - from) * h.t, h.body, h.material };
        if (m_near.empty() && n == 1 && std::fabs(foot[0].y - base.y) < 0.005f) break;     // flat street, nothing about
    }
    for (int i = 0; i < n; ++i)
        if (!u.ok || foot[i].y > u.y + 0.002f) { u.ok = true; u.y = foot[i].y; u.body = foot[i].body; u.material = foot[i].mat; }
    // The weight goes down through every part of the soles that bears.
    float k = 0.0f;
    for (int i = 0; i < n; ++i)
        if (foot[i].body == u.body && foot[i].y > u.y - 0.04f) { u.at += foot[i].at; k += 1.0f; }
    if (k > 0.0f) u.at = u.at / k;
    return u;
}

// ------------------------------------------------------------- the step ----
void Pusher::standOn(const Under& u, const Vec3& force, float dt) {
    RigidSet& rs = m_props->phys().rigids();
    RigidBody& b = rs.body(u.body);
    if (b.invMass <= 0.0f) return;
    // Asleep under a load that has not changed, it stays asleep.
    const bool same = std::fabs(length(force) - m_load) < 0.05f * m_load && lengthSq(u.at - m_loadAt) < 0.01f * 0.01f;
    if (!same) { m_load = length(force); m_loadAt = u.at; }
    if (!b.awake) {
        if (same && m_under == u.body) return;
        rs.wakeGroup(b.group);
    }
    b.force += force;
    b.torque += cross(u.at - b.x, force);
    (void)dt;
}

void Pusher::meetBodies(const Under& u, float dt) {
    RigidSet& rs = m_props->phys().rigids();
    const int held = inHands();
    // The bottom of the rod reaches below the floor, so what it meets down
    // there it meets with its side: a foot moves a ball along, not down.
    const Vec3 a0 = feet() + Vec3(0, 0.02f, 0), a1 = m_x + Vec3(0, spec.height - spec.radius, 0);
    m_stride += lengthXZ(m_v - m_carry) * dt;
    if (m_stride >= kStep) { m_stride = 0.0f; m_leg = kLeg * lengthXZ(m_v - m_carry); }
    if (!m_grounded) m_leg = 0.0f;
    float pushed = 0.0f;
    bool skipping = false, met = true;
    for (int pass = 0; pass < 3 && met; ++pass) {
        met = false;
        for (int i : m_near) {
            RigidBody& b = rs.body(i);
            if (!b.alive || i == held || i == u.body) continue;
            Vec3 n[4], pa[4], pb[4];
            const float margin = 0.01f + length(b.v - m_v) * dt;
            const float far = spec.radius + rigidReach(b) + margin;
            if (sq(b.x.x - m_x.x) + sq(b.x.z - m_x.z) > far * far) continue;
            const int k = meet(a0, a1, spec.radius, b, margin, n, pa, pb);
            if (k == 0) continue;
            // Low enough to step on: the feet deal with it.
            if (canStandOn(b) && topOf(b) < feet().y + stepOf(b)) continue;
            // One push at the middle of where they touch.
            Vec3 nn, at;
            float sep = 1.0f;
            for (int j = 0; j < k; ++j) {
                nn += n[j];
                at += pb[j];
                sep = std::min(sep, dot(pa[j] - pb[j], n[j]));
            }
            // Let go of between the arms: until it is clear of them.
            if (i == m_skip) { skipping = skipping || sep < 0.0f; if (sep < 0.0f) continue; }
            at = at / (float)k;
            const bool overhead = nn.y < -0.7f * length(nn);
            if (!overhead) nn.y = 0.0f;
            nn = normalizeSafe(nn, Vec3());
            if (lengthSq(nn) < 0.5f) continue;
            const Vec3 r = at - b.x;
            const float closing = dot(nn, m_v - b.pointVel(at));
            const float gap = std::max(sep, 0.0f) / dt;
            const float need = -closing - gap;              // m/s to stop them passing into each other
            if (need <= 0.0f) continue;
            met = true;
            // Underfoot: moved aside with what a foot has, and if it will not go
            // (a ball against a kerb) stepped over.
            if (!canStandOn(b) && topOf(b) < feet().y + spec.step) {
                if (pass == 0) rs.applyImpulse(i, nn * -std::min(need / rigidInvMassAt(b, r, nn), 60.0f * dt), at);
                continue;
            }
            const float im = rigidInvMassAt(b, r, nn);
            // Light things below the hip meet a leg on its way forward, which
            // goes at up to twice the pace of the body over it: without that a
            // stack of cartons steps aside as one column. A leg weighs 10 kg
            // and has one swing a step to give.
            if (pass == 0 && m_leg > 0.0f && b.invMass > 0.0f) {
                const float to = -dot(nn, m_v - m_carry), low = 1.0f - (at.y - feet().y) / (0.5f * spec.height);
                const float fast = to * (1.0f + saturate(low) * std::sin(PI * m_stride / kStep)) + dot(nn, b.pointVel(at) - m_carry);
                const float kick = std::min(fast / (1.0f / kLeg + im), m_leg) * saturate((12.0f - b.mass()) / 8.0f);
                if (low > 0.0f && fast * (im / (1.0f / kLeg + im)) > need && kick > 0.0f) {
                    rs.wakeGroup(b.group);
                    m_leg -= kick;
                    m_v += nn * (kick / spec.mass);
                    rs.applyImpulse(i, nn * -kick, at);
                    continue;
                }
            }
            const float j = need / (1.0f / spec.mass + im);
            if (!b.awake && b.invMass > 0.0f) {
                if (j < 0.02f * dt * spec.push) continue;
                rs.wakeGroup(b.group);
            }
            // What came of its own speed is a blow; what came of the legs is a push.
            const float own = std::max(dot(nn, b.pointVel(at)), 0.0f) * j / std::max(need, 1.0e-6f);
            if (own > 1.0f) m_blow = std::max(m_blow, own);
            pushed += j;
            m_v += nn * (j / spec.mass);
            rs.applyImpulse(i, nn * -j, at);
            // Already inside each other: the person gives way, gently.
            if (sep < 0.0f && pass == 0) m_x += nn * std::min(-sep * 0.2f, 1.0f * dt);
        }
    }
    if (!skipping) m_skip = -1;
    m_push += (pushed / dt - m_push) * (1.0f - std::exp(-dt / 0.08f));
}

void Pusher::meetWalls(float dt) {
    const StaticWorld& w = m_props->phys().statics();
    const float r = spec.radius;
    const Vec3 a0 = feet() + Vec3(0, spec.step + r, 0), a1 = m_x + Vec3(0, spec.height - r, 0);
    for (int pass = 0; pass < 2; ++pass)
        for (int si : m_walls) {
            const StaticShape& s = w.shape(si);
            Vec3 n[4], pa[4], pb[4];
            int k = 0;
            const float margin = 0.02f + length(m_v) * dt;
            switch (s.kind) {
            case StaticKind::Box:
            case StaticKind::OBox:
                k = collideCapsuleBox(a0, a1, r, boxPose(s.c, s.kind == StaticKind::OBox ? s.q : Quat::identity(), s.h), margin, n, pa, pb);
                break;
            case StaticKind::Capsule: k = collideCapsuleCapsule(a0, a1, r, s.c, s.h, s.r, margin, n, pa, pb); break;
            case StaticKind::Tri: {
                const Vec3 t[3] = { s.c, s.h, s.t };
                k = collideCapsuleTri(a0, a1, r, t, s.r, margin, n, pa, pb);
                break;
            }
            }
            for (int j = 0; j < k; ++j) {
                Vec3 nn = n[j];
                if (std::fabs(nn.y) < 0.7f) nn = normalizeSafe(Vec3(nn.x, 0, nn.z), nn);
                const float sep = dot(pa[j] - pb[j], n[j]);
                const float vn = dot(nn, m_v), least = -std::max(sep, 0.0f) / dt;
                if (vn < least) m_v += nn * (least - vn);
                if (sep < 0.0f && pass == 0) m_x += nn * std::min(-sep * 0.4f, 2.0f * dt);
            }
        }
}

void Pusher::beforeStep(float dt) {
    m_px = feet();
    PhysWorld& pw = m_props->phys();
    RigidSet& rs = pw.rigids();
    // Whatever was let go of starts out between their arms.
    if (m_hold && m_hold->body() < 0 && m_props->alive(m_hold->lastProp()) && m_hold->lastEnd() != HoldEnd::None &&
        m_wasHeld >= 0 && !m_wasDrag && m_props->body(m_hold->lastProp()) == m_wasHeld) {
        m_skip = m_wasHeld;
        m_skipProp = m_hold->lastProp();
    }
    m_wasHeld = m_hold ? m_hold->body() : -1;
    m_wasDrag = m_hold && m_hold->state() == HoldState::Drag;
    // Broken or taken away since the last step, and somebody else has its body.
    auto still = [&](int body, PropHandle whose) { return body < rs.bodyCount() && rs.body(body).alive && m_props->ofBody(body) == whose; };
    if (m_skip >= 0 && !still(m_skip, m_skipProp)) m_skip = -1;
    if (m_under >= 0 && !still(m_under, m_underProp)) { m_under = -1; m_springT = 0.0f; }
    if (m_tick++ % 8 == 0) findNear();
    // The scenery about them, once for the feet and the shoulders.
    {
        const Vec3 f = feet();
        const float r = spec.radius + 0.02f + length(m_v) * dt;
        m_walls.clear();
        pw.statics().query(f - Vec3(r, 0.32f, r), f + Vec3(r, spec.height, r), m_walls);
    }

    const float M = spec.mass, g = -pw.gravity.y;
    const Vec3 load = m_hold ? m_hold->reaction() : Vec3();
    Under u = probe();
    const float gapDown = m_x.y - u.y;
    const bool rising = m_v.y - m_carry.y > 0.5f && !m_grounded;
    // Jumping off bent knees, the legs come straight first and the feet leave after.
    const float floor = u.ok && rising ? u.y : -1.0e9f;
    if (gapDown > 0.02f || rising) u = Under();

    // The knees.
    float legs = 0.0f;
    Vec3 carry;
    float grip = 0.0f;
    float slip = 1.0f / M;                                  // m/s their feet gain on it per N s
    if (u.ok) {
        if (u.body >= 0) {
            const RigidBody& b = rs.body(u.body);
            carry = b.pointVel(u.at);
            // A bucket under a man has no up and down of its own: it is
            // pressed on what it stands on. Answering every twitch of it with
            // a man's knees shook it to pieces.
            if (b.invMass > 0.0f) carry.y *= saturate((b.mass() - 2.0f) / 6.0f);
            slip += rigidInvMassAt(b, u.at - b.x, normalizeSafe(Vec3(m_v.x - carry.x, 0, m_v.z - carry.z), Vec3(1, 0, 0)));
        }
        const float w = 22.0f;                              // 3.5 Hz: a person on slightly bent knees
        const float up = clampf(u.y - m_x.y, -0.02f, 0.12f);
        const float a = (w * w * up - 2.0f * w * (m_v.y - carry.y)) / (1.0f + 2.0f * w * dt + w * w * dt * dt);
        legs = clampf(M * (g + a) - load.y, 0.0f, 4.0f * M * g);
        if (u.body >= 0) m_carryYaw += rs.body(u.body).w.y * dt;
        grip = physFriction(spec.sole, (PhysMat)u.material) * legs;
    }
    m_v.y += (-g + (legs + load.y) / M) * dt;
    m_carry = carry;
    m_grounded = u.ok;

    // The legs along the ground: towards the pace wanted, over what they
    // stand on, slower the harder they are pushing already.
    Vec3 F;
    if (u.ok) {
        const Vec3 way = normalizeSafe(Vec3(want.x, 0, want.z), Vec3());
        const float against = std::max(-dot(load, way), 0.0f);
        const float slow = saturate(1.0f - (m_push + against) / spec.push);
        const Vec3 to = Vec3(want.x, 0, want.z) * slow + Vec3(carry.x, 0, carry.z);
        // Something in the way takes the arms' and legs' strength, not the
        // whole grip of the soles, and strength comes on in a tenth of a
        // second, not at once.
        const bool heaving = m_push > 5.0f || against > 5.0f;
        // On something loose the step gives both of them their share of speed,
        // and nobody sets off across a crate as they would across a street.
        F = (to - Vec3(m_v.x, 0, m_v.z)) * (1.0f / ((heaving ? 0.1f : dt) * slip)) - Vec3(load.x, 0, load.z);
        float strength = heaving ? std::min(spec.push, grip) : grip;
        if (u.body >= 0 && rs.body(u.body).invMass > 0.0f) strength = std::min(strength, 4.0f * M);
        F = clampLength(F, strength);
    }
    m_v += (F + Vec3(load.x, 0, load.z)) * (dt / M);

    // Nobody walks off with their hands still on it.
    if (m_hold && m_hold->state() == HoldState::Drag) {
        const Vec3 at = m_hold->grip(), d(m_x.x - at.x, 0.0f, m_x.z - at.z);
        const float L = length(d);
        if (m_reach <= 0.0f) m_reach = std::max(L, 0.60f) + 0.15f;
        if (L > 1e-3f) {
            const Vec3 n = d / L;
            const RigidBody& b = rs.body(m_hold->body());
            // They stop; the pull itself is the hands' (Hold.cpp), and a thing
            // that runs away from them does not take them along.
            const float v = dot(m_v, n), most = std::max(dot(b.pointVel(at), n), 0.0f) + std::max(m_reach - L, 0.0f) / 0.1f;
            if (v > most) m_v -= n * (v - most);
        }
    } else {
        m_reach = 0.0f;
    }

    // What is underfoot gets the weight, and the other end of the step.
    if (u.ok && u.body >= 0) standOn(u, Vec3(-F.x, -legs, -F.z), dt);
    if (m_springT > 0.0f) {
        if (m_under >= 0 && rs.body(m_under).invMass > 0.0f) {
            RigidBody& b = rs.body(m_under);
            rs.wakeGroup(b.group);
            b.force += Vec3(0, -m_spring, 0);
        }
        m_springT -= dt;
    } else {
        if (m_under >= 0 && m_under != u.body && !rs.body(m_under).awake)
            rs.wakeGroup(rs.body(m_under).group);           // it has lost a load it slept under
        m_under = u.ok ? u.body : -1;
        m_underProp = m_props->ofBody(m_under);
    }

    meetBodies(u, dt);
    meetWalls(dt);
    m_x += m_v * dt;
    if (u.ok) {
        // As far as knees bend; what speed is left after that is a blow, to
        // them and to what they came down on.
        if (u.y - m_x.y > kDeepest) {
            m_x.y = u.y - kDeepest;
            const float J = M * (carry.y - m_v.y);
            if (J > 0.0f) {
                m_v.y = carry.y;
                m_blow = std::max(m_blow, J);
                if (u.body >= 0) rs.applyImpulse(u.body, Vec3(0, -J, 0), u.at);
            }
        }
        // Up a step no faster than the knees go, and never through the floor.
        m_crouch = std::max(u.y - m_x.y, 0.0f);
    } else {
        m_crouch = std::max(floor - m_x.y, 0.0f);
    }
}

} // namespace pm
