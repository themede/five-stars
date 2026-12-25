// =============================================================================
//  FallReact.cpp - meeting the ground on the front, the back or the side.
// =============================================================================
#include "FallReact.h"

namespace pm {

using namespace fallkit;

void FallReact::init(const HumanRig& rig, const Physique& phys, uint32_t seed) {
    m_rig = &rig;
    m_phys = phys;
    m_rng = mixSeed(seed + 0x9E3779B9u);
    m_want.init(rig.skel);
    m_tumble.init(rig, phys, m_rng * 7919u + 3u);
    m_roll.init(rig, phys);
}

float FallReact::rnd01() {
    m_rng = m_rng * 1664525u + 1013904223u;
    return (float)((m_rng >> 8) & 0xFFFFFF) / 16777216.0f;
}

void FallReact::begin(const BodySense& s, const BodyEvent& why) {
    m_log.reset();
    m_clock = m_down = m_still = m_flight = m_stall = 0.0f;
    m_tumbling = m_rolled = false;
    m_loose = 0.0f;
    m_headlong.reset(0.0f);
    m_mood = rnd01();
    // A push is not a run, however fast it made him.
    m_ran = lengthXZ(s.comVel) > (why.kind == BodyEventKind::Push ? 5.0f : 3.2f);
    m_fromY = groundUnder(s, s.com);
    m_roll.reset();
    for (Hand& h : m_hand) h = Hand();
    if (m_rig) m_ease.begin(*m_rig, s);

    // A startled muscle answers in 100-150 ms; a hurt or spent one later. With
    // no blow behind it this fall is the end of something the person was
    // already busy with (a stagger), and only the change of mind takes time.
    const float hurt = 1.0f - saturate(s.health / 100.0f);
    m_delay = lerpf(0.10f, 0.15f, rnd01()) * (1.0f + 0.7f * hurt + 0.5f * saturate(s.strain));
    if (why.kind == BodyEventKind::None) m_delay *= 0.35f;

    const Side2 g = groundSide(s, 0.35f);
    m_gx.reset(g.x);
    m_gz.reset(g.z);
    // The face turns to the side it is already turned to, else to either.
    const Vec3 face = rotate(conjugate(s.at(Part::Chest).rot) * s.at(Part::Head).rot, Vec3(0, 0, 1));
    m_faceSide = std::fabs(face.x) > 0.08f ? signf(face.x) : (rnd01() < 0.5f ? -1.0f : 1.0f);
    // The knee that is already the more bent, or the further back, goes first.
    const auto flat = [&](int i) { return dot(s.at(sided(Part::FootL, i)).pos - s.com, Vec3(std::sin(s.yaw), 0, std::cos(s.yaw))); };
    // Already down on the haunches (a landing that was too much): the middle
    // has given way, there is nothing left to hold.
    m_folded = 0.0f;
    if (s.at(Part::FootL).touching || s.at(Part::FootR).touching)
        if (s.comAbove < 0.45f * s.height && tiltOf(s) < 1.1f) { m_stall = 0.20f; m_folded = 1.0f; }
    m_rest.leg = rnd01() < 0.5f ? 0 : 1;
    m_rest.draw = sq(rnd01());
    m_rest.draw = 1.0f - m_rest.draw;
    m_rest.arm = rnd01();
    m_rest.low = rnd01();
    m_rest.roll = lerpf(0.10f, 0.45f, rnd01());
    m_firstKnee = std::fabs(flat(0) - flat(1)) > 0.05f ? (flat(0) < flat(1) ? 0 : 1) : (rnd01() < 0.5f ? 0 : 1);
}

// ---------------------------------------------------------------------------
//  The three ways down. `t` is how long until the shoulders arrive.
// ---------------------------------------------------------------------------
void FallReact::shapeFront(const BodySense& s, float t, Shape& o) const {
    const float near01 = 1.0f - saturate(t / 0.35f);
    o.bend = lerpf(0.12f, -0.16f, near01);
    o.nod = lerpf(-0.20f, -0.70f, near01);
    o.turn = m_faceSide * lerpf(0.15f, 0.65f, near01);
    // Nobody lands square: one shoulder goes ahead of the other.
    o.twist = m_faceSide * m_rest.roll * lerpf(0.4f, 1.0f, near01);
    o.lean = -0.4f * o.twist;
    for (int i = 0; i < 2; ++i) {
        o.raise[i] = 1.35f; o.spread[i] = 0.40f; o.elbow[i] = 0.55f;
    }
    // Time to spare and still fairly upright: fold, one knee ahead of the
    // other, and fall from half the height.
    const float early = saturate((1.05f - tiltOf(s)) / 0.45f);
    const int a = m_firstKnee, b = 1 - m_firstKnee;
    o.hip[a] = lerpf(0.05f, 0.10f, early);  o.knee[a] = lerpf(0.55f, 1.55f, early);
    o.hip[b] = lerpf(0.10f, 0.45f, early);  o.knee[b] = lerpf(0.40f, 1.15f, early);
    // The legs part on the way and turn out, or they land on the tips of the
    // shoes, side by side.
    o.splay[0] = o.splay[1] = 0.14f;
    o.splay[m_rest.leg] = lerpf(0.14f, 0.20f + 0.35f * m_rest.draw, near01);
    o.turnout[0] = o.turnout[1] = 0.60f * near01;
    o.ankle[a] = o.ankle[b] = 0.45f;
}

void FallReact::shapeBack(const BodySense&, float t, Shape& o) const {
    // The arms go forward first, against the way the body is going, and come
    // down flat beside it just ahead of the back.
    const float slap = 1.0f - saturate((t - 0.12f) / 0.16f);
    o.bend = 0.62f;
    o.nod = 0.80f;
    for (int i = 0; i < 2; ++i) {
        o.raise[i] = lerpf(0.95f, -0.20f, slap);
        o.spread[i] = lerpf(0.45f, 0.85f, slap);
        o.roll[i] = lerpf(0.2f, 1.25f, slap);
        o.elbow[i] = lerpf(0.60f, 0.25f, slap);
        // Sit down into it, but only so far: a body that folds up in the air
        // turns twice as fast and comes down on its neck.
        o.hip[i] = 0.30f + 0.12f * (float)i;
        o.knee[i] = 0.50f + 0.15f * (float)i;
        o.splay[i] = 0.20f;
        o.ankle[i] = -0.10f;
    }
}

void FallReact::shapeSide(const BodySense&, float t, Shape& o) const {
    const float near01 = 1.0f - saturate(t / 0.35f);
    const float toRight = m_near == 1 ? 1.0f : -1.0f;
    const int n = m_near, f = 1 - m_near;
    o.bend = 0.22f;
    o.lean = 0.28f * toRight * near01;       // the trunk curls away from the ground
    o.tip = 0.60f * toRight;                 // ... and the head more
    o.nod = 0.15f;
    o.twist = 0.30f * toRight;               // the chest turns to look at it
    o.raise[n] = 0.55f; o.spread[n] = 1.15f; o.elbow[n] = 0.45f; o.roll[n] = 0.3f;
    o.raise[f] = 1.20f; o.spread[f] = -0.25f; o.elbow[f] = 0.75f; o.roll[f] = 0.3f;
    o.hip[n] = 0.55f; o.knee[n] = 1.05f; o.splay[n] = 0.02f;
    o.hip[f] = 0.70f; o.knee[f] = 0.95f; o.splay[f] = 0.10f;
    o.ankle[n] = o.ankle[f] = 0.25f;
}

// Where the limbs drop. Not a pose anybody holds: the muscles are nearly gone
// by then, this is only which way each of them was going when they went.
void FallReact::shapeRest(const BodySense&, Shape& o) const {
    const int up = m_rest.leg, other = 1 - m_rest.leg;
    const float d = m_rest.draw;
    const auto leg = [](Shape& p, int i, float hip, float knee, float splay, float turnout, float ankle) {
        p.hip[i] = hip; p.knee[i] = knee; p.splay[i] = splay; p.turnout[i] = turnout; p.ankle[i] = ankle;
    };
    const auto arm = [](Shape& p, int i, float raise, float spread, float elbow, float roll) {
        p.raise[i] = raise; p.spread[i] = spread; p.elbow[i] = elbow; p.roll[i] = roll;
    };
    // On the belly: the cheek down, a hand up beside the face it looks at, the
    // other one along the body; one leg straight, one drawn up along the
    // ground; the feet on their sides, they do not stand on their toes.
    Shape f;
    const int face = m_faceSide > 0.0f ? 1 : 0;
    f.bend = 0.04f; f.nod = 0.10f; f.turn = 1.15f * m_faceSide; f.twist = 0.5f * m_rest.roll * m_faceSide;
    arm(f, face, lerpf(0.9f, 1.9f, m_rest.arm), 0.85f, lerpf(1.7f, 1.1f, m_rest.arm), 0.3f);
    arm(f, 1 - face, lerpf(-0.10f, 0.45f, m_rest.low), lerpf(0.30f, 0.80f, m_rest.low), lerpf(0.25f, 1.0f, m_rest.low), 0.5f);
    leg(f, up, 0.10f + 0.50f * d, 0.08f + 0.60f * d, 0.25f + 0.45f * d, 0.70f, 0.55f);
    leg(f, other, -0.05f, 0.04f, 0.14f, 0.60f, 0.70f);
    // On the back: one knee falls open, one hand is left on the belly or not.
    Shape b;
    b.bend = 0.06f; b.nod = 0.10f; b.turn = 0.8f * m_faceSide * (0.4f + 0.6f * m_rest.low);
    arm(b, up, lerpf(0.05f, 0.60f, m_rest.arm), lerpf(0.75f, 0.15f, m_rest.arm), lerpf(0.35f, 1.45f, m_rest.arm), 0.4f);
    arm(b, other, -0.05f, lerpf(0.45f, 1.20f, m_rest.low), lerpf(0.25f, 0.8f, m_rest.low), 0.9f);
    leg(b, up, 0.10f + 0.55f * d, 0.15f + 1.10f * d, 0.20f + 0.25f * d, 0.65f, 0.35f);
    leg(b, other, 0.02f, 0.06f, 0.16f, 0.55f, 0.45f);
    // On the side: half curled up, the upper knee ahead of the lower one.
    Shape c;
    const float toRight = m_near == 1 ? 1.0f : -1.0f;
    const int n = m_near, u = 1 - m_near;
    c.bend = 0.18f; c.nod = 0.12f; c.tip = -0.25f * toRight;
    arm(c, n, lerpf(0.9f, 1.9f, m_rest.arm), 0.25f, lerpf(1.2f, 0.4f, m_rest.arm), 0.2f);
    arm(c, u, lerpf(0.5f, 1.1f, m_rest.low), 0.0f, 0.9f, 0.2f);
    leg(c, n, 0.20f + 0.25f * d, 0.45f + 0.5f * d, 0.0f, 0.1f, 0.35f);
    leg(c, u, 0.45f + 0.55f * d, 0.70f + 0.6f * d, -0.05f, -0.1f, 0.35f);
    addScaled(o, f, m_front);
    addScaled(o, b, m_back);
    addScaled(o, c, m_sideW);
}

// ---------------------------------------------------------------------------
//  The hands. In the angles above they are in the right neighbourhood; the
//  ground is an exact place, so they are sent to it. Once a palm is down it is
//  asked for a point UNDER the ground, the deeper the faster the chest is still
//  coming: an arm that wants to be longer than it can be is an arm that pushes,
//  and one that pushes in step with the speed is a damper. It stops pushing when
//  the chest stops falling, so nobody bounces off their own hands.
// ---------------------------------------------------------------------------
void FallReact::arms(const BodySense& s, float t, float dt, BodyGoal& goal) {
    const HumanRig& rig = *m_rig;
    const float k = rig.scale;
    const float full = armLength(rig);
    // The way the body is going over, flat, and the way its head points.
    const Vec3 toGround = rotate(s.at(Part::Chest).rot, Vec3(m_gx.value, 0, m_gz.value));
    const Vec3 fallDir = normalizeSafe(Vec3(toGround.x, 0, toGround.z), Vec3(std::sin(s.yaw), 0, std::cos(s.yaw)));
    const Vec3 headDir = normalizeSafe(Vec3(s.up.x, 0, s.up.z), fallDir);
    const bool awake = m_clock >= m_delay;

    for (int i = 0; i < 2; ++i) {
        Hand& h = m_hand[i];
        const float side = i == 0 ? -1.0f : 1.0f;
        const float nearW = saturate(side * m_gx.value * 1.4f);       // this arm is on the low side
        const float farW = saturate(-side * m_gx.value * 1.4f);
        // Behind the back a hand has nothing to reach for: the slap does it.
        const float want = saturate(1.3f * m_front + m_sideW * (nearW + 0.65f * farW));
        const PartSense& hand = s.at(sided(Part::HandL, i));
        const Vec3 sh = shoulderPos(rig, s, i);
        const Vec3 sv = shoulderVel(rig, s, i);

        // Where this shoulder is going to be as the hand lands.
        const float ahead = clampf(t * 0.8f, 0.02f, 0.45f);
        Vec3 at = sh + sv * ahead;
        const Vec3 outward = rotate(s.at(Part::Chest).rot, Vec3(side, 0, 0));
        at += headDir * (0.10f * k * m_front) + Vec3(outward.x, 0, outward.z) * (0.07f * k * m_front);
        at += fallDir * ((0.30f * nearW + 0.10f * farW) * k * m_sideW);
        at.y = sh.y;
        Vec3 n;
        at.y = groundUnder(s, at, &n);
        if (!h.set) { h.at = at; h.set = true; }

        if (!h.down) {
            // The hand follows the changing landing point, it does not jump to it.
            h.at = dampV(h.at, at, 18.0f, dt);
            if (awake && hand.touching && hand.touchNormal.y > 0.3f && tiltOf(s) > 0.35f) {
                h.down = true;
                h.held = 0.0f;
                h.at = hand.touchPoint;
            }
        } else {
            h.held += dt;
            // It slides along with a body that slides.
            if (hand.touching) h.at = dampV(h.at, hand.touchPoint, 10.0f, dt);
            if (!hand.touching && length(h.at - sh) > full + 0.12f * k) h.down = false;
        }
        h.weight = damp(h.weight, awake ? want : 0.0f, 16.0f, dt);
        const float w = h.weight * (1.0f - smoothstep01((m_down - 0.15f) / 0.35f));
        if (w <= 0.01f) continue;

        LimbReach& r = goal.reach[(int)Limb::HandL + i];
        // Down at a metre a second is what the elbows allow: faster and they
        // push, slower and they fold. A fall that ends in a plank is a gymnast.
        const float falling = -dot(sv, n);
        const float push = h.down ? clampf(0.11f * (falling - 1.0f * std::sqrt(k)), -0.12f, 0.30f) * k : 0.0f;
        r.weight = w;
        r.at = h.at - n * push;
        r.normal = n;
    }
}

// ---------------------------------------------------------------------------
//  Stopped half way: on the heels, on the knees, sitting. A person who has
//  given up on staying up does not balance there like a statue, the middle
//  goes soft and whatever way they lean is the way they go.
// ---------------------------------------------------------------------------
float FallReact::stalled(const BodySense& s, float dt) {
    const bool haunches = s.feetDown > 0 && s.comAbove < 0.45f * s.height;
    const bool stuck = (m_clock > 0.25f || haunches) && tiltOf(s) < 1.30f && std::fabs(s.comVel.y) < 0.8f && lengthXZ(s.comVel) < 0.9f;
    m_stall = stuck ? m_stall + dt : std::max(0.0f, m_stall - 0.7f * dt);
    m_stall = std::min(m_stall, 0.6f);
    return smoothstep01((m_stall - 0.04f) / 0.25f) * smoothstep01((1.45f - tiltOf(s)) / 0.3f);
}

void FallReact::topple(const BodySense& s, float soft, float able, BodyGoal& goal) {
    if (soft <= 0.0f) return;
    for (Part p : { Part::Belly, Part::Chest, Part::ThighL, Part::ThighR, Part::ShinL, Part::ShinR })
        goal.strength[idx(p)] *= lerpf(1.0f, 0.25f, soft);
    const Vec3 seat = Vec3(-std::sin(s.yaw), 0, -std::cos(s.yaw));
    // Mostly the way they lean, a little to one side: a heap, not a bow.
    const Vec3 beside = Vec3(std::cos(s.yaw), 0, -std::sin(s.yaw)) * m_faceSide;
    Vec3 way(s.up.x, 0, s.up.z);
    way = normalizeSafe(way * 2.0f + Vec3(s.comVel.x, 0, s.comVel.z) * 0.5f + beside * 0.5f + seat * 0.05f, seat);
    const Quat over = Quat::axisAngle(cross(Vec3(0, 1, 0), way), 0.9f) * s.at(Part::Pelvis).rot;
    goal.pose.localRot[(size_t)m_rig->pelvis] = Quat::rotY(-s.yaw) * over;
    goal.pose.localPos[(size_t)m_rig->pelvis].y = 0.05f;      // nothing holds it up
    goal.aid = 0.55f * soft * able;
    goal.aidYaw = s.yaw;
    goal.aidVel = way * 1.3f;
    // The hands come down where the body goes, late: they break this fall,
    // they do not prop it up.
    for (int i = 0; i < 2; ++i) goal.reach[(int)Limb::HandL + i].weight *= lerpf(1.0f, 0.45f, soft);
}

BodyMode FallReact::update(const BodySense& s, float dt, BodyGoal& goal) {
    if (!m_rig) return BodyMode::Fall;
    dt = clampf(dt, 1.0f / 480.0f, 1.0f / 15.0f);
    m_clock += dt;
    m_log.add(s, dt);
    const float able = ability(s);

    // Nobody home: nothing is done about anything.
    if (able <= 0.0f) {
        goal.setStrength(0.0f);
        goal.stiffness = 0.2f;
        return BodyMode::Limp;
    }
    if (m_tumbling) {
        const BodyMode m = m_tumble.update(s, dt, goal);
        return m;
    }

    // Too fast to stop, or turning over whatever the arms do: with it, then.
    if (!m_rolled && !m_spent && m_clock >= m_delay && m_clock < m_delay + 0.35f && FallRoll::wanted(s)) {
        m_rolled = true;
        // On the feet again only out of a run, on the level: nobody rolls down
        // a staircase and walks off.
        const bool level = std::fabs(groundUnder(s, s.com + s.comVel * 0.3f) - m_fromY) < 0.12f;
        m_roll.begin(s, m_ran && level && m_mood * able > 0.45f);
    }
    if (m_roll.active()) {
        switch (m_roll.update(s, dt, goal)) {
        case FallRoll::State::On: return BodyMode::Fall;
        case FallRoll::State::Up: return BodyMode::Balance;
        default: break;                          // the solver has the body from here
        }
        m_ease.begin(*m_rig, s);
        m_down = std::max(m_down, 0.05f);
        m_loose = 0.8f;
        goal.reset(m_rig->skel);
    }

    const float t = timeToChest(s);
    const Side2 g = groundSide(s, clampf(t, 0.05f, 0.35f));
    fallkit::settle(m_gx, g.x, 5.0f, dt);
    fallkit::settle(m_gz, g.z, 5.0f, dt);
    const float l2 = std::max(sq(m_gx.value) + sq(m_gz.value), 1.0e-4f);
    m_front = m_gz.value > 0.0f ? sq(m_gz.value) / l2 : 0.0f;
    m_back  = m_gz.value < 0.0f ? sq(m_gz.value) / l2 : 0.0f;
    m_sideW = sq(m_gx.value) / l2;
    m_near = m_gx.value > 0.0f ? 1 : 0;

    const bool trunkDown = s.at(Part::Chest).touching || s.at(Part::Belly).touching ||
                           (s.at(Part::Pelvis).touching && tiltOf(s) > 0.9f);
    // Or come to rest on a shoulder, an elbow and a hip: that is down as well.
    const bool low = s.supported && tiltOf(s) > 1.2f && s.comAbove < 0.17f * s.height && length(s.comVel) < 0.4f;
    const bool propped = low && !trunkDown && !s.at(Part::Head).touching;
    if (trunkDown || low || m_down > 0.0f) m_down += dt;
    m_flight = s.supported ? 0.0f : m_flight + dt;

    Shape f, b, d;
    shapeFront(s, t, f);
    shapeBack(s, t, b);
    shapeSide(s, t, d);
    Shape sh;
    addScaled(sh, f, m_front);
    addScaled(sh, b, m_back);
    addScaled(sh, d, m_sideW);
    // Coming in head first (a staircase, a leg swept away): no arm is long
    // enough for that. The head goes in and aside, a shoulder goes under it.
    const Vec3 fast(s.comVel.x, 0, s.comVel.z);
    const Vec3 way = normalizeSafe(length(fast) > 0.7f ? fast : Vec3(s.up.x, 0, s.up.z), Vec3(0, 0, 1));
    const float landing = tiltOf(s) + std::max(FallRoll::overRate(s, way), 0.0f) * std::min(t, 0.30f);
    fallkit::settle(m_headlong, m_down > 0.0f ? 0.0f : smoothstep01((landing - 1.70f - 0.55f * m_front) / 0.35f), 6.0f, dt);
    const float head1 = saturate(m_headlong.value);
    if (head1 > 0.0f) {
        Shape in = sh;
        in.bend = 0.70f; in.nod = 0.85f; in.turn = 0.0f;
        in.tip = 0.45f * m_faceSide; in.twist = -0.50f * m_faceSide; in.lean = 0.15f * m_faceSide;
        const int under = m_faceSide > 0.0f ? 0 : 1;       // the shoulder the head leans away from
        in.raise[under] = 1.9f; in.elbow[under] = 1.1f; in.spread[under] = 0.1f;
        in.raise[1 - under] = 1.6f; in.elbow[1 - under] = 0.7f;
        sh = mix(sh, in, head1);
    }
    // Down: the trunk holds its shape for a moment longer than the legs, which
    // have nothing left to do and drop.
    const float settle = smoothstep01((m_down - 0.20f) / 0.5f);
    const float legs = smoothstep01((m_down - 0.03f) / 0.22f);
    if (legs > 0.0f) {
        Shape r;
        shapeRest(s, r);
        Shape m = mix(sh, r, settle);
        const Shape l = mix(sh, r, legs);
        for (int i = 0; i < 2; ++i) {
            m.hip[i] = l.hip[i]; m.knee[i] = l.knee[i]; m.splay[i] = l.splay[i]; m.ankle[i] = l.ankle[i]; m.turnout[i] = l.turnout[i];
        }
        sh = m;
    }
    // Let out of a roll: opening up is what stops it, a ball would roll on
    // until it sits.
    float again = 0.0f;
    if (m_loose > 0.0f) {
        Shape open;
        // Sat up out of it and going down again backwards: round, the chin in.
        const bool lands = s.at(Part::Chest).touching || s.at(Part::Head).touching;
        again = lands ? 0.0f : m_back * smoothstep01((s.at(Part::Chest).pos.y - groundUnder(s, s.at(Part::Chest).pos) - 0.16f) / 0.15f);
        open.bend = -0.05f + 0.35f * again; open.nod = 0.45f + 0.40f * again; open.twist = 0.35f * m_faceSide;
        for (int i = 0; i < 2; ++i) {
            open.raise[i] = 0.35f; open.spread[i] = 0.95f; open.elbow[i] = 0.35f; open.roll[i] = 0.8f;
            open.hip[i] = 0.10f + 0.25f * (float)i; open.knee[i] = 0.30f + 0.45f * (float)i; open.splay[i] = 0.22f; open.ankle[i] = 0.2f;
        }
        sh = mix(sh, open, smoothstep01(m_loose / 0.4f));
        m_loose = std::max(0.0f, m_loose - dt);
    }
    // Stopped on the haunches: stay folded and go over as one heap.
    const float soft = stalled(s, dt);
    if (soft > 0.0f) {
        Shape heap = sh;
        heap.bend = 0.65f; heap.nod = 0.35f; heap.twist = 0.25f * m_faceSide; heap.lean = -0.20f * m_faceSide;
        for (int i = 0; i < 2; ++i) {
            heap.hip[i] = 1.45f; heap.knee[i] = 1.75f; heap.splay[i] = 0.15f; heap.ankle[i] = -0.3f;
            heap.raise[i] = 0.9f; heap.spread[i] = 0.45f; heap.elbow[i] = 0.8f;
        }
        sh = mix(sh, heap, soft);
    }
    writeShape(sh, *m_rig, m_want);
    arms(s, t, dt, goal);

    // Before the muscles have heard about it they go on holding what they held.
    const bool awake = m_clock >= m_delay;
    if (awake) m_ease.towards(m_want, std::max(lerpf(14.0f, 5.0f, settle), 14.0f * again), dt);
    m_ease.write(goal.pose);

    float strength = awake ? std::max(lerpf(1.0f, 0.22f, settle), 0.6f * again) : 0.45f;
    goal.setStrength(strength * able);
    goal.stiffness = lerpf(1.0f, 0.5f, settle);
    const float draw = smoothstep01((m_down - 0.12f) / 0.15f) * (1.0f - smoothstep01((m_down - 0.60f) / 0.30f));
    // Legs that have lost the race fold; they do not hold the body up like a post.
    for (int i = 0; i < 2; ++i) {
        // On the ground there is a last pull in them, one knee up, the feet over.
        goal.strength[idx(Part::ThighL) + i] *= std::max(lerpf(1.0f, 0.25f, legs), 3.5f * draw);
        goal.strength[idx(Part::ShinL) + i] *= std::max(lerpf(0.6f, 0.25f, legs), 2.5f * draw);
        goal.strength[idx(Part::FootL) + i] *= 0.4f;
        // Once the arms have taken the speed there is nothing to hold up.
        float tired = 1.0f - 0.65f * smoothstep01((m_hand[i].held - 0.18f) / 0.35f);
        if (propped) tired *= 0.15f;             // resting on the elbows is not lying
        goal.strength[idx(Part::UpperArmL) + i] *= tired;
        goal.strength[idx(Part::ForearmL) + i] *= tired;
    }
    // And then nothing: whatever still sticks up drops.
    const float limp = smoothstep01((m_down - 0.70f) / 0.5f) * (1.0f - again);
    if (limp > 0.0f)
        for (int i = 0; i < 2; ++i)
            for (Part p : { Part::ThighL, Part::ShinL, Part::FootL, Part::UpperArmL, Part::ForearmL, Part::HandL })
                goal.strength[idx(sided(p, i))] *= lerpf(1.0f, 0.15f, limp);
    // A leg that is folded and loaded is on its way down: straightening it now
    // would be a jump out of a fall.
    m_folded = std::max(0.0f, m_folded - dt / 0.7f);
    for (int i = 0; i < 2; ++i) {
        const PartSense& foot = s.at(sided(Part::FootL, i));
        if (m_folded <= 0.0f && (!foot.touching || foot.touchNormal.y < 0.35f)) continue;
        const Quat bent = conjugate(s.at(sided(Part::ThighL, i)).rot) * s.at(sided(Part::ShinL, i)).rot;
        const float knee = 2.0f * std::acos(clampf(std::fabs(bent.w), 0.0f, 1.0f));
        const float up = smoothstep01((knee - sh.knee[i] - 0.05f) / 0.30f);
        goal.strength[idx(Part::ThighL) + i] *= lerpf(1.0f, 0.10f, up);
        goal.strength[idx(Part::ShinL) + i] *= lerpf(1.0f, 0.06f, up);
    }
    topple(s, soft, able, goal);
    // A neck is worth holding to the last: until the head has come down with it.
    const float nodOff = smoothstep01((m_down - 0.55f) / 0.5f);
    goal.strength[idx(Part::Head)] = std::max(goal.strength[idx(Part::Head)], awake ? lerpf(1.0f, 0.06f, nodOff) * able : 0.45f * able);

    goal.strength[idx(Part::Head)] = std::max(goal.strength[idx(Part::Head)], 0.95f * again * able);

    // --- what next ---
    const float speed = length(s.comVel);
    const float turning = length(s.at(Part::Chest).spin);
    if (m_down > 0.05f && Tumble::wanted(s) && (speed > 0.5f || m_down > 0.3f)) {
        m_tumbling = true;
        m_tumble.begin(s, BodyEvent());
        return BodyMode::Fall;
    }
    if (m_flight > 0.16f && s.timeToGround > 0.30f) return BodyMode::Air;
    m_still = (m_down > 0.0f && speed < 0.25f && turning < 0.7f) ? m_still + dt : 0.0f;
    // A knee left standing is still going to slide down: not lying yet.
    float limbs = 0.0f;
    for (const PartSense& p : s.part) limbs = std::max(limbs, length(p.vel));
    if (m_still > (limbs < 0.35f && !propped ? 0.30f : 1.10f)) return BodyMode::Lie;
    return BodyMode::Fall;
}

} // namespace pm
