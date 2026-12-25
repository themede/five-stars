#include "Knockdown.h"
#include <cmath>

namespace pm {

static const float kGravity = 9.81f;

// ---------------------------------------------------------------------------
//  The race
// ---------------------------------------------------------------------------
void BalanceRace::setBody(const KnockdownConfig& cfg) {
    l = std::max(cfg.bodyLength * cfg.comHeight, 0.20f);
    w = std::sqrt(kGravity / l);
    footSpeed = cfg.stepSpeed * std::sqrt(cfg.bodyLength / 1.79f);
    room = cfg.staggerTravel * cfg.bodyLength;
    leanLimit = l * std::sin(cfg.contactAngle * 0.60f);
    still = 0.02f * cfg.bodyLength;
}

BalanceRace::End BalanceRace::step(float dt, float accel, float* moved) {
    v += accel * dt;
    v += (w * w) * x * dt;
    x += v * dt;

    // The capture point: put a foot exactly here and the body comes exactly to
    // rest. Further, and it sits back down on its heels; short, and it keeps
    // falling. The feet aim for it every frame - but they can only travel so
    // fast, and everything they fail to cover stays in the lean.
    const float capture = x + v / w;
    const float move = clampf(capture, -footSpeed * dt, footSpeed * dt);
    x -= move;
    travel += std::fabs(move);
    if (moved) *moved = move;

    // Out of room. Real staggers end after a few steps whether the body is
    // ready or not, because the ground is not an empty corridor and the legs
    // are not fresh - and by then the lean has usually decided it anyway.
    if (travel > room || x > leanLimit) return End::Lost;
    // Won it: the feet are back underneath and the body is barely moving.
    if (std::fabs(x) < still && std::fabs(v) < 0.30f) return End::Won;
    return End::Running;
}

float BalanceRace::lean() const { return std::asin(clampf(x / l, -0.98f, 0.98f)); }

float BalanceRace::losingSpeed() const {
    float lo = 0.3f, hi = 8.0f;
    for (int i = 0; i < 16; ++i) {
        BalanceRace r = *this;
        r.start(0.5f * (lo + hi));
        End e = End::Running;
        for (int n = 0; n < 1200 && e == End::Running; ++n) e = r.step(1.0f / 240.0f);
        (e == End::Lost ? hi : lo) = 0.5f * (lo + hi);
    }
    return 0.5f * (lo + hi);
}

float Knockdown::comSpeedOf(const KnockdownConfig& cfg, float impulse, float height) {
    // All of it is there as linear momentum; a high hit adds the rotation on
    // top, which is why the same shove in the chest topples what the same
    // shove in the hip does not.
    const float com = cfg.bodyLength * cfg.comHeight;
    const float lever = clampf(height, 0.05f, cfg.bodyLength) - com;
    const float frac = saturate(lever / std::max(cfg.bodyLength - com, 0.1f));
    return impulse / std::max(cfg.mass, 1.0f) * (1.0f + 0.60f * frac);
}

void Knockdown::init(HumanRig* rig, uint32_t seed) {
    m_rig = rig;
    m_rng = seed ? seed : 1u;
    if (rig && rig->height > 0.5f) cfg.bodyLength = rig->height;
    reset();
}

void Knockdown::setBody(const Physique& p) {
    cfg.bodyLength = p.height;
    cfg.mass       = p.mass;
    cfg.comHeight  = clampf(p.comHeight() / std::max(p.height, 0.5f), 0.35f, 0.70f);
}

void Knockdown::reset() {
    if (m_carried) m_flesh->drop();
    m_carried = m_asked = false;
    m_start.kind = FallStart::Kind::Race;
    m_hooked = false;
    if (m_riser) m_riser->reset();
    m_steps = Steps::No;
    if (m_stepper) m_stepper->reset();
    m_phase = FallPhase::None;
    m_sure = false;
    m_tilt = m_tiltVel = m_lift = m_crouch = 0.0f;
    m_timer = m_rise = 0.0f;
    m_landing = 0.0f;
    m_landed = false;
    m_race = BalanceRace();
    m_stepCycle = 0.0f;
    m_slide = Vec3();
    m_groundN = Vec3(0, 1, 0);
    m_spine.reset(0.0f); m_head.reset(0.0f);
    m_armRaise.reset(0.0f); m_armSpread.reset(0.0f); m_elbow.reset(0.0f);
    m_hip.reset(0.0f); m_knee.reset(0.0f); m_legSpread.reset(0.0f);
    m_crouchSpring.reset(0.0f);
    m_stagger.reset(0.0f);
    m_mixT = 0.0f;
    m_catch = false;
    m_over = 0.0f;
    m_short = false;
    m_sh = Shove();
}

float Knockdown::rnd01() {
    m_rng = m_rng * 1664525u + 1013904223u;
    return (float)((m_rng >> 8) & 0xFFFFFF) / 16777216.0f;
}

// Which way the body turns is decided by WHERE it was hit, not by how hard.
// The impulse acts about the centre of mass, so a hit above it throws the head
// away from the blow and a hit below it - a bumper at the shins, a sweep at the
// ankles - throws the feet out and drops the body back TOWARDS whatever hit it.
// That is why a car scoops a pedestrian up rather than knocking them flat away.
void Knockdown::aimFall(const Vec3& hitDir, float lever, float yaw) {
    m_fallDir = (lever >= 0.0f) ? hitDir : hitDir * -1.0f;
    // Which way they land decides the whole pose: hit from behind and you go
    // down on your face, hit from the front and you land on your back.
    const Vec3 fwd(std::sin(yaw), 0.0f, std::cos(yaw));
    m_faceDown = dot(m_fallDir, fwd) > 0.0f;
}

void Knockdown::beginFall(Character& body, const Vec3& hitDir, float speed, float lever) {
    const CharacterState& cs = body.state();
    const Vec3 own(cs.velocity.x, 0.0f, cs.velocity.z);

    m_yaw = cs.yaw;
    m_pivot = Vec3(cs.pos.x, cs.pos.y, cs.pos.z);
    followGround(body);
    m_written = m_pivot;
    aimFall(hitDir, lever, cs.yaw);

    // Angular velocity from the impulse about the centre of mass, damped down
    // from the free-body value because the feet are still on the ground and
    // fighting it. A hit right at the centre of mass barely rotates the body
    // at all: it just shoves them, and they topple slowly from there.
    m_tiltVel = clampf(3.5f * speed * std::fabs(lever) / sq(cfg.bodyLength), 0.25f, 8.0f);
    m_tilt = 0.02f;

    // The body is carried along by the blow whichever way it is turning - so a
    // low hit slides the feet forward while the shoulders go back - and it
    // keeps whatever it was already doing. Tripping at a sprint throws you a
    // long way; tripping at a walk drops you where you stood.
    m_slide = hitDir * (speed * cfg.slideFromHit) + own * cfg.carryOwnSpeed;

    m_restTime = lerpf(cfg.restMin, cfg.restMax, rnd01());
    m_timer = 0.0f;
    m_rise = 0.0f;
    m_landed = false;
    m_sh.on = false;
    m_sh.mid = 0.0f;
    m_start = { FallStart::Kind::Blow, hitDir * speed, lever + comLength(), 1.0f };
    m_catch = m_catch || m_phase == FallPhase::None;
    m_phase = FallPhase::Falling;
    body.setDown(true);        // the controller lets go until we hand it back
    body.setVelocity(m_slide); // the world has to see the body moving
}

bool Knockdown::knock(Character& body, const Vec3& dv, float height) {
    const Vec3 flat(dv.x, 0.0f, dv.z);
    const float speed = lengthXZ(flat);
    if (!(speed >= cfg.minKnockSpeed)) return false;       // a shove, not a fall (nor a NaN)
    if (m_carried) { m_flesh->push(body, flat, height); return false; }

    const Vec3 hitDir = flat * (1.0f / speed);
    const float h = clampf(height, 0.10f, cfg.bodyLength);
    const float lever = h - cfg.bodyLength * cfg.comHeight;

    // Hit while it is already on the floor: the blow lands, it just has
    // nothing left to take away. It shoves the body along and buys it more
    // time down there - and a kick to somebody halfway to their feet puts them
    // straight back down.
    if (m_phase == FallPhase::Down || m_phase == FallPhase::Rising) {
        m_slide += hitDir * (speed * cfg.slideFromHit);
        m_restTime = lerpf(cfg.restMin, cfg.restMax, rnd01());
        m_timer = 0.0f;
        if (m_phase == FallPhase::Rising) {
            dropRise(body);
            m_phase = FallPhase::Down;
            m_rise = 0.0f;
            m_tilt = HALF_PI;
            m_tiltVel = 0.0f;
        }
        return false;                                      // it did not knock it down: it already was
    }
    if (m_phase == FallPhase::Falling) return false;       // on its way, leave it

    beginFall(body, hitDir, speed, lever);
    return true;
}

HitResult Knockdown::hit(Character& body, const Vec3& impulse, float height) {
    const Vec3 flat(impulse.x, 0.0f, impulse.z);
    const float J = lengthXZ(flat);
    // Written so that a NaN is no hit: a race started with one never ends.
    if (!(J >= 1.0e-4f)) return HitResult::None;

    const Vec3 dir = flat * (1.0f / J);
    const float dv = J / std::max(cfg.mass, 1.0f);         // what it does to THIS body

    if (m_carried) { m_flesh->push(body, dir * dv, height); return HitResult::Fall; }
    if (m_phase == FallPhase::Down || m_phase == FallPhase::Rising) {
        knock(body, dir * std::max(dv, cfg.minKnockSpeed), height);
        return HitResult::Fall;
    }
    if (m_phase == FallPhase::Falling) return HitResult::Fall;

    if (dv < cfg.minStaggerSpeed) return HitResult::None;  // worn, not felt

    const float h = clampf(height, 0.05f, cfg.bodyLength);
    const float lever = h - comLength();

    // Below the knees there is no race to run: what the hit took away is the
    // support itself, and you cannot step with a leg that is no longer under
    // you. Everything above that is a question of whether the feet are quick
    // enough, and the answer comes out of the pendulum, not out of a constant.
    if (h < cfg.sweepHeight * cfg.bodyLength) {
        beginFall(body, dir, std::max(dv, cfg.minKnockSpeed * 0.6f), lever);
        return HitResult::Fall;
    }

    const float comSpeed = comSpeedOf(cfg, J, h);

    if (m_phase == FallPhase::Stagger && m_sh.on) {
        m_sh.v += dir * comSpeed;
        m_sh.caught = false;
        return HitResult::Stagger;
    }
    if (m_phase == FallPhase::Stagger) {
        // Caught again while still fighting for it. Same race, worse odds: only
        // the part of the new hit along the way it is already going counts.
        m_race.v += comSpeed * dot(dir, m_fallDir);
        m_short = false;
        return HitResult::Stagger;
    }

    const CharacterState& cs = body.state();
    m_yaw = cs.yaw;
    m_pivot = Vec3(cs.pos.x, cs.pos.y, cs.pos.z);
    followGround(body);
    m_written = m_pivot;

    // A stagger goes where the centre of mass is going, which is where the hit
    // pushed it - the lever decides how a FALL turns, not which way a step is
    // taken. If the race is lost later the body keeps this direction rather
    // than snapping round to face the other way halfway through.
    aimFall(dir, 1.0f, cs.yaw);

    m_race.setBody(cfg);
    m_race.start(comSpeed);
    m_over = 0.0f;
    m_stepCycle = 0.0f;
    m_tilt = 0.0f;
    m_tiltVel = 0.0f;
    m_slide = Vec3();
    m_short = false;
    // The race decides; what is seen of it are the feet a push has.
    m_sh = Shove();
    m_sh.drawn = m_sh.fresh = true;
    m_sh.dir = dir;
    m_sh.who = cs.pos - dir * 0.8f + Vec3(0, 0.9f * cfg.bodyLength, 0);
    m_sh.trunk.vel = dir * std::min(1.1f * comSpeed, 2.6f);
    for (int i = 0; i < 2; ++i) { m_sh.spread[i].reset(0.08f); m_sh.elbow[i].reset(0.25f); }
    m_landed = false;
    m_catch = true;
    m_phase = FallPhase::Stagger;
    body.setDown(true);
    body.setVelocity(m_fallDir * m_race.v);
    return HitResult::Stagger;
}

// The support goes and the body does not: `way` is where the feet go, seen from
// where the body is heading. -1, they are held back; +1, they run on ahead.
HitResult Knockdown::loseFeet(Character& body, float strength, float way) {
    if (m_phase != FallPhase::None || m_sure) return HitResult::None;

    const CharacterState& cs = body.state();
    const float speed = lengthXZ(cs.velocity);
    const Vec3 dir = normalizeSafe(Vec3(cs.velocity.x, 0.0f, cs.velocity.z),
                                   Vec3(std::sin(cs.yaw), 0.0f, std::cos(cs.yaw)));

    // The impulse is its own momentum, applied at the ankle - which is exactly
    // the sweep case.
    const float s = clampf(strength, 0.1f, 1.5f);
    if (m_stepper && m_stepper->shrugs(body, way)) {
        body.addImpulse(dir * (-(0.12f + 0.13f * s) * speed));
        body.absorbLand(2.60f + 1.60f * saturate(s));
        return HitResult::Stagger;
    }
    if (m_stepper && m_stepper->wants(body, s, way)) {
        m_yaw = cs.yaw;
        m_pivot = m_written = cs.pos;
        aimFall(dir, 1.0f, cs.yaw);
        m_race.setBody(cfg);
        m_race.start(0.0f);
        m_over = m_stepCycle = m_tilt = m_tiltVel = 0.0f;
        m_slide = Vec3();
        m_landed = m_short = false;
        m_sh = Shove();
        m_steps = Steps::Asked;                              // it needs the pose: the next update()
        m_stepStrength = s;
        m_stepWay = way;
        m_stepVel = Vec3(cs.velocity.x, 0.0f, cs.velocity.z);
        m_phase = FallPhase::Stagger;
        body.setDown(true);
        return HitResult::Stagger;
    }
    if (cfg.peopleProof) {              // a broken stride: some of the speed, never the stick
        body.addImpulse(dir * (-(0.12f + 0.13f * std::min(s, 1.0f)) * speed));
        body.absorbLand(2.60f + 1.60f * saturate(s));
        return HitResult::Stagger;
    }
    const HitResult r = hit(body, dir * (way * speed * cfg.mass * s), cfg.bodyLength * 0.12f);
    if (r == HitResult::Fall)
        m_start = { way < 0.0f ? FallStart::Kind::Trip : FallStart::Kind::Slip, Vec3(), 0.0f, s };
    return r;
}

HitResult Knockdown::trip(Character& body, float strength) {
    // Catching a foot is the mirror image of being shoved: the body keeps
    // going and the SUPPORT is what stops, so you go over the top of whatever
    // you tripped on.
    const Vec3 v = body.state().velocity;
    const HitResult r = loseFeet(body, strength, -1.0f);
    // The foot is held for a moment, not kicked back: what it held back turns
    // the body over, and the ground is covered at the speed it came with.
    if (r == HitResult::Fall) {
        m_slide = Vec3(v.x, 0.0f, v.z) * cfg.carryOwnSpeed;
        body.setVelocity(m_slide);
    }
    return r;
}

void Knockdown::collapse(Character& body) {
    if (m_phase != FallPhase::None) { holdDown(); return; }
    const Vec3 v(body.state().velocity.x, 0.0f, body.state().velocity.z);
    const float yaw = body.state().yaw, speed = lengthXZ(v);
    const Vec3 dir = normalizeSafe(v, Vec3(std::sin(yaw), 0.0f, std::cos(yaw)));
    beginFall(body, dir * -1.0f, std::max(speed, cfg.minKnockSpeed * 0.6f), cfg.bodyLength * 0.12f - comLength());
    m_start = { FallStart::Kind::Race, Vec3(), 1.0f, 1.0f };       // the legs go, nobody pushed
    m_slide = v * cfg.carryOwnSpeed;
    body.setVelocity(m_slide);
}

HitResult Knockdown::slip(Character& body, float strength) {
    return loseFeet(body, strength, 1.0f);
}

HitResult Knockdown::slam(Character& body, float into, const Vec3& n, float top) {
    if (!(into >= cfg.slamSpeed) || m_phase != FallPhase::None || m_sure) return HitResult::None;
    // What the arms did not take comes back. Sound legs answer it with a step.
    // It lands as high as the thing is and no higher than the chest. Not under
    // the knees either: the legs are stopped by it, not taken away.
    const float at = clampf(0.90f * top, (cfg.sweepHeight + 0.01f) * cfg.bodyLength, 0.70f * cfg.bodyLength);
    const HitResult r = hit(body, n * (cfg.mass * (unsteady(body) ? 0.40f : 0.13f) * into), at);
    m_sh.drawn = m_sh.fresh = false;     // the hands and the trunk of it are WallMeet's and m_over's
    if (r == HitResult::Stagger && cfg.peopleProof) {
        m_race.v = std::min(m_race.v, 0.55f * m_race.losingSpeed());
        m_short = true;
        m_timer = 0.0f;
    }
    if (r == HitResult::Stagger)
        m_over = 1.25f * (1.0f - saturate((top / cfg.bodyLength - 0.36f) / 0.22f)) * saturate(into / 6.0f);
    return r;
}

bool Knockdown::unsteady(const Character& body) {
    return body.traction() < 0.50f || body.hurtScale() < 0.55f || body.strain() > 0.72f;
}

HitResult Knockdown::stumble(Character& body, float rise) {
    if (m_phase != FallPhase::None || m_sure) return HitResult::None;
    const float pace = body.state().speed / std::max(body.config.sprintSpeed, 0.5f);
    if (unsteady(body) || (body.winded() && pace > 0.80f))
        return trip(body, clampf(rise / 0.22f, 0.35f, 1.15f));
    const float how = saturate(rise / 0.22f) * saturate(pace);
    body.absorbLand(2.60f + 1.60f * how);
    return HitResult::Stagger;
}

HitResult Knockdown::bumped(Character& body, const Vec3& impulse, float height) {
    if (!cfg.peopleProof) return hit(body, impulse, height);
    const Vec3 dv = Vec3(impulse.x, 0.0f, impulse.z) * (1.0f / std::max(cfg.mass, 1.0f));
    const float v = lengthXZ(dv);
    if (m_phase != FallPhase::None || !(v >= cfg.minStaggerSpeed)) return HitResult::None;
    body.addImpulse(dv * (std::min(v, 1.40f) / v));
    body.absorbLand(2.60f + 0.40f * saturate(v / 3.0f));
    return HitResult::Stagger;
}

HitResult Knockdown::overSomebody(Character& body, float strength) {
    if (!cfg.peopleProof) return trip(body, strength);
    if (m_phase != FallPhase::None || m_sure) return HitResult::None;
    body.absorbLand(2.60f + 0.60f * saturate(strength));   // under what costs him the sprint
    return HitResult::Stagger;
}

HitResult Knockdown::strike(Character& body, const Vec3& dv, float height) {
    const Vec3 flat(dv.x, 0.0f, dv.z);
    const float speed = lengthXZ(flat);
    if (!(speed >= 1.20f)) return HitResult::None;
    if (m_phase == FallPhase::Falling) return HitResult::Fall;

    // A slow bumper is a hip shove: raise it out of the sweep band so the
    // feet still get to run. Past a jog, the legs are gone and knock()
    // owns it - that is the scoop over the bonnet.
    if (speed < 2.85f) {
        const float h = std::max(height, cfg.bodyLength * 0.48f);
        return hit(body, flat * (cfg.mass * 0.72f), h);
    }
    knock(body, flat, height);
    if (m_phase == FallPhase::Falling || m_phase == FallPhase::Down)
        return HitResult::Fall;
    return HitResult::Stagger;
}

void Knockdown::holdDown() {
    if (m_phase == FallPhase::None) return;
    if (m_carried) { m_flesh->stayDown(); return; }
    if (m_phase == FallPhase::Stagger && m_sh.on) { loseShove(); return; }
    if (m_phase == FallPhase::Stagger) {
        m_tilt = std::max(m_tilt, 0.16f);
        m_tiltVel = std::max(m_race.v / std::max(comLength(), 0.20f), 1.10f);
        m_slide = m_slide + m_fallDir * (m_race.v * 0.45f);
        if (m_sh.drawn) { limbsFromShove(); m_catch = true; }
        m_phase = FallPhase::Falling;
        return;
    }
    if (m_phase == FallPhase::Rising) {
        m_phase = FallPhase::Down;
        m_rise = 0.0f;
        m_tilt = HALF_PI;
        m_tiltVel = 0.0f;
    }
    m_timer = 0.0f;
}

// ---------------------------------------------------------------------------
//  Pushed by a person. The race of BalanceRace in the plane instead of along a
//  line, because a push meets a body that is going somewhere already, and with
//  the speed handed over in the time two bodies need for it. The support is what
//  the race moves; the feet are real and step to where it will be.
// ---------------------------------------------------------------------------
HitResult Knockdown::shove(Character& body, const Vec3& dv, float height, float turn, const Vec3& from) {
    const Vec3 flat(dv.x, 0.0f, dv.z);
    const float speed = lengthXZ(flat);
    if (!(speed >= 0.05f)) return HitResult::None;
    if (m_phase != FallPhase::None && !(m_phase == FallPhase::Stagger && m_sh.on))
        return m_phase == FallPhase::Stagger ? HitResult::Stagger : HitResult::Fall;

    const Vec3 dir = flat * (1.0f / speed);
    if (m_phase == FallPhase::None) {
        const CharacterState& cs = body.state();
        m_sh = Shove();
        m_sh.on = m_sh.fresh = true;
        m_sh.v = Vec3(cs.velocity.x, 0.0f, cs.velocity.z);
        m_sh.dir = dir;
        m_yaw = cs.yaw;
        m_pivot = cs.pos;
        followGround(body);
        m_written = m_pivot;
        m_race.setBody(cfg);
        m_race.start(0.0f);
        m_tilt = m_tiltVel = m_over = 0.0f;
        m_slide = Vec3();
        m_landed = false;
        m_catch = true;
        m_phase = FallPhase::Stagger;
        body.setDown(true);
        body.setVelocity(m_sh.v);
        for (int i = 0; i < 2; ++i) { m_sh.spread[i].reset(0.08f); m_sh.elbow[i].reset(0.25f); }
    }
    m_sh.left += flat;
    // What lands over the weight tips the trunk; it does not move it any faster.
    m_sh.high = 0.6f + saturate((height - comLength()) / std::max(cfg.bodyLength - comLength(), 0.1f));
    m_sh.rate = std::max(m_sh.rate, lengthXZ(m_sh.left) / std::max(cfg.shoveTime, 0.02f));
    m_sh.caught = false;
    m_sh.who = from;
    m_sh.yawVel = clampf(m_sh.yawVel + turn, -3.2f, 3.2f);
    m_sh.twist.vel += clampf(turn, -3.2f, 3.2f) * 1.6f;
    return HitResult::Stagger;
}

void Knockdown::press(const Vec3& pace, float dt) {
    if (!shoved()) return;
    const float want = lengthXZ(pace);
    const Vec3 way = normalizeSafe(Vec3(pace.x, 0.0f, pace.z), Vec3());
    m_sh.v += way * std::min(std::max(want - dot(m_sh.v, way), 0.0f), 3.5f * dt);
    m_sh.caught = false;
}

Vec3 Knockdown::footHome(int side) const {
    // Locomotion::idlePlant: where the gait stands, so that it takes the feet
    // over from where they are.
    const float s = side ? 1.0f : -1.0f;
    const Vec3 fwd(std::sin(m_yaw), 0.0f, std::cos(m_yaw)), right(fwd.z, 0.0f, -fwd.x);
    return right * (s * (m_rig->hipHalfWidth + 0.056f * m_rig->hipScale)) + fwd * (s * 0.063f * m_rig->legScale);
}

void Knockdown::readFeet(const Character& body, const Pose& pose) {
    m_sh.fresh = false;
    const Vec3 at = body.state().pos;
    for (int i = 0; i < 2; ++i) {
        Shove::Foot& f = m_sh.foot[i];
        f = Shove::Foot();
        f.at = m_pivot + footHome(i);
        f.yaw = m_yaw;
        if (pose.worldPos.size() > (size_t)m_rig->toe[i]) {
            const Vec3 a = pose.worldPos[(size_t)m_rig->foot[i]];
            if (lengthXZ(a - at) < 1.2f * m_rig->legReach) {
                const Vec3 d = pose.worldPos[(size_t)m_rig->toe[i]] - a;
                f.at = Vec3(a.x, 0.0f, a.z);
                if (lengthXZ(d) > 0.02f) f.yaw = std::atan2(d.x, d.z);
                f.high = std::max(0.0f, a.y - m_rig->ankleHeight - groundAt(body, a.x, a.z));
            }
        }
        f.at.y = groundAt(body, f.at.x, f.at.z);
        f.from = f.to = f.at;
        f.yawFrom = f.yaw;
        // Caught in the middle of a step: that one is finished first.
        if (f.high > 0.03f) { f.t = 0.0f; f.dur = 0.20f; }
        else f.high = 0.0f;
    }
    if (m_sh.foot[0].t < 1.0f && m_sh.foot[1].t < 1.0f)     // a runner in the air
        m_sh.foot[dot(m_sh.foot[0].at - m_sh.foot[1].at, m_sh.v) > 0.0f ? 0 : 1].dur = 0.10f;
}

bool Knockdown::updateShove(float dt, Character& body) {
    Shove& s = m_sh;
    const float w = m_race.w, l = m_race.l;
    // Anybody runs forwards better than backwards.
    const Vec3 to = normalizeSafe(s.v, s.dir);
    const float legs = m_race.footSpeed * lerpf(0.55f, 1.0f, saturate(body.traction())) *
                       (1.0f + 0.12f * (to.x * std::sin(m_yaw) + to.z * std::cos(m_yaw)));
    const Vec3 was = m_pivot;
    const int n = std::max(1, (int)std::ceil(dt * 120.0f));
    const float h = dt / (float)n;
    bool lost = false;
    for (int i = 0; i < n && !lost; ++i) {
        s.time += h;
        const float left = lengthXZ(s.left);
        if (left > 0.0f) {
            const Vec3 g = s.left * std::min(1.0f, s.rate * h / left);
            s.left -= g;
            s.v += g;
            if (lengthXZ(s.left) < 1.0e-4f) { s.left = Vec3(); s.rate = 0.0f; }
            // The chest is what was hit: it leaves before the hips do.
            s.trunk.vel += g * (3.4f * s.high);
        }
        s.v += s.x * (w * w * h);
        s.x += s.v * h;
        // Under the capture point, but the feet do not brake from further in front
        // than people do: it takes them another step instead of a lean into
        // whoever pushed.
        const Vec3 ahead = clampLength(s.v * (1.0f / w), 0.17f * l);
        const Vec3 mv = clampLength(s.x + ahead, legs * h * smoothstep01(s.time / cfg.feltAt));
        s.x -= mv;
        m_pivot += mv;
        s.room += lengthXZ(mv);
        // Behind the weight's way it is a brake, not a fall.
        lost = dot(s.x, s.v) > 0.0f && (s.room > m_race.room || lengthXZ(s.x) > 0.70f * m_race.leanLimit);
    }
    followGround(body);
    s.sup = Vec3(m_pivot.x - was.x, 0.0f, m_pivot.z - was.z) * (1.0f / std::max(dt, 1.0e-4f));
    m_tilt = std::asin(clampf(lengthXZ(s.x) / l, 0.0f, 0.98f));
    if (lengthXZ(s.x) > 0.01f) m_fallDir = normalizeSafe(s.x, s.dir);
    m_yaw = wrapPi(m_yaw + s.yawVel * dt);
    s.yawVel *= std::exp(-6.0f * dt);
    if (lengthXZ(s.x) < m_race.still && lengthXZ(s.v) < 0.30f && lengthXZ(s.left) <= 0.0f) s.caught = true;
    if (s.caught) {
        // Up: what is left of the sway dies over standing feet.
        s.v = dampV(s.v, s.x * -3.0f, 12.0f, dt);
        s.room = std::max(0.0f, s.room - 1.2f * dt);
    }
    stepFeet(dt, body);
    if (lost) return false;
    if (s.caught && s.foot[0].t >= 1.0f && s.foot[1].t >= 1.0f) {
        float off = 0.0f;
        for (int i = 0; i < 2; ++i) off = std::max(off, lengthXZ(m_pivot + footHome(i) - s.foot[i].at));
        if (off < 0.03f && lengthXZ(s.x) < 0.02f && lengthXZ(s.v) < 0.08f) m_phase = FallPhase::None;
    }
    return true;
}

void Knockdown::stepFeet(float dt, const Character& body) {
    Shove& s = m_sh;
    const float k = m_rig->legScale, pace = lengthXZ(s.sup);
    const Vec3 fwd(std::sin(m_yaw), 0.0f, std::cos(m_yaw)), right(fwd.z, 0.0f, -fwd.x);
    const float quick = clampf(0.30f - 0.045f * pace, 0.17f, 0.30f) * std::sqrt(k);
    // Where a foot has to come down: under the weight half way through its stand,
    // and never across the other one.
    const float far = 0.52f * m_rig->legReach;      // from under the hips, with the knees giving
    const Vec3 hips(m_pivot.x + s.x.x, 0.0f, m_pivot.z + s.x.z);
    const auto goal = [&](int i, float in) {
        Vec3 t = m_pivot + footHome(i) + s.sup * (s.caught ? 0.0f : in + 0.5f * quick);
        const Shove::Foot& o = s.foot[1 - i];
        const float side = i ? 1.0f : -1.0f;
        const float apart = dot((o.t < 1.0f ? o.to : o.at) - t, right) * -side, least = 0.15f * m_rig->hipScale;
        if (apart < least) t += right * (side * (least - apart));
        return t;
    };
    for (int i = 0; i < 2; ++i) {
        Shove::Foot& f = s.foot[i];
        if (f.t >= 1.0f) continue;
        const float left = f.dur * (1.0f - f.t);
        // The weight can be stopped short by a body in its way: the foot in the
        // air comes down where the leg reaches.
        if (f.t < 0.75f) f.to = dampV(f.to, goal(i, left), 24.0f, dt);
        f.to = hips + clampLength(Vec3(f.to.x - hips.x, 0.0f, f.to.z - hips.z), far);
        f.t = std::min(1.0f, f.t + dt / f.dur);
        const float u = smoothstep01(f.t);
        f.at = lerp(f.from, f.to, u);
        f.at.y = groundAt(body, f.at.x, f.at.z);
        f.yaw = f.yawFrom + wrapPi(m_yaw + (i ? 0.07f : -0.13f) - f.yawFrom) * u;
        // One that was caught high comes down from there.
        const float arc = (0.035f + 0.11f * lengthXZ(f.to - f.from)) * k;
        f.lift = arc * sq(std::sin(PI * f.t)) + f.high * (1.0f - smoothstep01(f.t));
        if (f.t >= 1.0f) { f.lift = f.high = 0.0f; ++s.steps; }
    }
    if (s.time < 0.5f * cfg.feltAt) return;
    // One foot in the air at a time; at a run the next leaves as this one lands,
    // and one the weight has left behind goes at once: that is a run's flight.
    bool wait = false, behind = false;
    for (int i = 0; i < 2; ++i) {
        wait = wait || s.foot[i].t < (pace > 1.6f ? 0.86f : 1.0f);
        behind = behind || (s.foot[i].t >= 1.0f && lengthXZ(s.foot[i].at - hips - s.v * dt) > far);
    }
    if (wait && !behind) return;
    float most = s.caught ? 0.022f : 0.075f * k;
    int go = -1;
    for (int i = 0; i < 2; ++i) {
        if (s.foot[i].t < 1.0f) continue;
        const float off = lengthXZ(goal(i, quick) - s.foot[i].at);
        if (off > most) { most = off; go = i; }
    }
    if (go < 0) return;
    Shove::Foot& f = s.foot[go];
    f.from = f.at;
    f.to = goal(go, quick);
    f.yawFrom = f.yaw;
    f.t = f.high = 0.0f;
    f.dur = quick;
}

// The legs did not make it: from here it is a fall like any other, at the speed
// the weight has and not a bit more. What the support was doing the feet go on
// doing; the difference is the turn.
void Knockdown::loseShove() {
    Shove& s = m_sh;
    s.on = false;
    const float x = lengthXZ(s.x), sn = clampf(x / m_race.l, 0.0f, 0.90f);
    m_fallDir = x > 0.03f ? s.x * (1.0f / x) : normalizeSafe(s.v, s.dir);
    m_tilt = std::max(std::asin(sn), 0.02f);
    const float with = dot(s.v - s.sup, m_fallDir);
    m_tiltVel = clampf(with / (m_race.l * std::max(std::cos(m_tilt), 0.4f)), 0.30f, 4.0f);
    m_slide = clampLength(s.sup, m_race.footSpeed) * 0.94f;
    m_faceDown = dot(m_fallDir, Vec3(std::sin(m_yaw), 0.0f, std::cos(m_yaw))) > 0.0f;
    m_restTime = lerpf(cfg.restMin, cfg.restMax, rnd01());
    m_timer = m_rise = 0.0f;
    m_landed = false;
    s.left = Vec3();
    s.mid = cfg.comHeight - 0.42f;
    limbsFromShove();
    m_phase = FallPhase::Falling;
}

void Knockdown::limbsFromShove() {
    Shove& s = m_sh;
    s.drawn = false;
    m_armRaise.reset(0.5f * (s.raise[0].value + s.raise[1].value));
    m_armSpread.reset(0.5f * (s.spread[0].value + s.spread[1].value));
    m_elbow.reset(0.5f * (s.elbow[0].value + s.elbow[1].value));
    m_spine.reset(0.0f); m_head.reset(0.0f); m_hip.reset(0.15f); m_knee.reset(0.35f);
    m_legSpread.reset(0.10f); m_crouchSpring.reset(s.drop.value); m_stagger.reset(0.0f);
}

void Knockdown::buildShove(float dt, const Character& body, Pose& pose) {
    Shove& s = m_sh;
    const HumanRig& rig = *m_rig;
    const Skeleton& sk = rig.skel;
    const Vec3 fwd(std::sin(m_yaw), 0.0f, std::cos(m_yaw)), right(fwd.z, 0.0f, -fwd.x);
    const float theta = m_tilt;
    const float ahead = dot(m_fallDir, fwd), aside = dot(m_fallDir, right);
    const float need = s.caught ? 0.0f : saturate(std::max(lengthXZ(s.x) / 0.22f, (lengthXZ(s.v) - 0.25f) / 1.7f));

    // Going back the hips break and the trunk stays over the feet; going forward
    // it is out in front of them.
    const float share = ahead >= 0.0f ? lerpf(0.15f, 0.65f, ahead) : lerpf(0.15f, -0.45f, -ahead);
    s.trunk.updateCritical(m_fallDir * (theta * share), 1.7f, dt);
    const Vec3 T = clampLength(Vec3(s.trunk.value.x, 0.0f, s.trunk.value.z), 0.62f);
    s.twist.updateCritical(0.0f, 1.9f, dt);
    const float tw = clampf(s.twist.value, -0.60f, 0.60f);

    // Arms out for the balance: in front of whoever goes back, out to the side he
    // is going to, and never both the same.
    // The first swing is the wide one; whoever goes on stepping has them lower.
    const float wide = need * lerpf(1.0f, 0.50f, smoothstep01((s.time - 0.45f) / 0.5f));
    const float wave = std::sin(s.time * 8.5f) * wide;
    for (int i = 0; i < 2; ++i) {
        const float sgn = i ? 1.0f : -1.0f;
        const float lead = saturate(aside * sgn);
        const float up = ahead < 0.0f ? lerpf(0.35f, 1.05f, -ahead) : lerpf(0.35f, 0.60f, ahead);
        s.raise[i].updateCritical(wide * (up + 0.30f * wave * sgn), 2.6f, dt);
        s.spread[i].updateCritical(0.08f + wide * (0.42f + 0.75f * lead - 0.12f * wave * sgn), 2.6f, dt);
        s.elbow[i].updateCritical(0.22f + need * (0.75f - 0.40f * lead), 2.6f, dt);
    }
    s.drop.updateCritical((0.012f + 0.055f * need) * cfg.bodyLength / 1.79f, 3.0f, dt);

    pose.resetToBind(sk);
    const Vec3 at = body.state().pos;
    pose.localPos[(size_t)rig.root] = Vec3(at.x, m_pivot.y, at.z);
    pose.localRot[(size_t)rig.root] = Quat::rotY(m_yaw);
    // The hips are a little lower than the weight, and stay behind the chest.
    const Vec3 hips = s.x * -0.10f - T * (0.16f * rig.trunkScale);
    const Quat Qi = Quat::rotY(-m_yaw);
    pose.localPos[(size_t)rig.pelvis] += rotate(Qi, hips);
    const float sink = s.drop.value + rig.hipHeight * (1.0f - std::cos(theta));
    pose.localPos[(size_t)rig.pelvis].y -= sink;

    // Down the spine: how much of the lean, how much of the twist.
    const int bone[6] = { rig.pelvis, rig.spine1, rig.spine2, rig.chest, rig.neck, rig.head };
    const float tip[6] = { 0.22f, 0.50f, 0.80f, 1.0f, 0.70f, 0.42f }, turn[6] = { 0.15f, 0.40f, 0.70f, 1.0f, 0.55f, 0.25f };
    s.look.updateCritical(s.time > 0.16f ? 1.0f : 0.0f, 1.3f, dt);
    const Vec3 to = s.who - (at + Vec3(0, 0.9f * cfg.bodyLength, 0));
    const float eyes = clampf(wrapPi(std::atan2(to.x, to.z) - m_yaw), -1.20f, 1.20f) * s.look.value;
    const float lean = length(T);
    const Vec3 axis = lean > 1.0e-4f ? cross(Vec3(0, 1, 0), T * (1.0f / lean)) : Vec3(1, 0, 0);
    Quat parent = pose.localRot[(size_t)rig.root];
    for (int i = 0; i < 6; ++i) {
        const float face = i == 5 ? eyes : i == 4 ? 0.5f * eyes : 0.0f;
        const Quat q = Quat::axisAngle(axis, lean * tip[i]) * Quat::rotY(m_yaw + tw * turn[i] * (i >= 4 ? 1.0f - s.look.value : 1.0f) + face);
        pose.localRot[(size_t)bone[i]] = normalize(conjugate(parent) * q);
        parent = q;
    }
    for (int i = 0; i < 2; ++i) {
        const float sgn = i ? 1.0f : -1.0f;
        pose.localRot[(size_t)rig.clav[i]] = Quat::rotY(-sgn * s.spread[i].value * 0.18f);
        pose.localRot[(size_t)rig.upperarm[i]] = Quat::rotX(-s.raise[i].value) * Quat::rotZ(sgn * s.spread[i].value);
        pose.localRot[(size_t)rig.lowerarm[i]] = Quat::rotX(-s.elbow[i].value);
    }
    pose.computeWorld(sk);
    mixPose(body, pose, m_mixT / cfg.handOverTime);

    // The feet last, over everything: they stand where they stand.
    const float L1 = rig.thighLen, L2 = rig.calfLen, reach = (L1 + L2) * 0.997f;
    Vec3 ankle[2];
    float pitch[2] = {}, low = 0.0f;
    for (int i = 0; i < 2; ++i) {
        const Shove::Foot& f = s.foot[i];
        const Vec3 hip = pose.worldPos[(size_t)rig.thigh[i]];
        ankle[i] = f.at + Vec3(0, rig.ankleHeight + f.lift, 0);
        const Vec3 toe(std::sin(f.yaw), 0.0f, std::cos(f.yaw));
        // Too far behind for a flat sole: up on the ball of the foot, which stays.
        const float ball = 0.13f * rig.footScale;
        const float over = length(ankle[i] - hip) - reach;
        if (over > 0.0f && dot(hip - ankle[i], toe) > 0.0f) {
            pitch[i] = clampf(over * 3.2f / std::max(rig.legScale, 0.3f), 0.0f, 0.75f);
            ankle[i] += toe * (ball * (1.0f - std::cos(pitch[i]))) + Vec3(0, ball * std::sin(pitch[i]), 0);
        }
        const Vec3 d = ankle[i] - hip;
        low = std::max(low, -d.y - std::sqrt(std::max(sq(reach) - sq(lengthXZ(d)), sq(0.25f * reach))));
    }
    if (low > 0.0f) {
        pose.localPos[(size_t)rig.pelvis].y -= std::min(low, 0.20f * rig.legScale);
        pose.computeWorld(sk);
    }
    for (int i = 0; i < 2; ++i) {
        const Shove::Foot& f = s.foot[i];
        const Vec3 toe(std::sin(f.yaw), 0.0f, std::cos(f.yaw));
        solveTwoBoneIK(pose, sk, rig.thigh[i], rig.calf[i], ankle[i], normalizeSafe(fwd + toe, fwd), L1, L2, 1.0f);
        pose.computeWorld(sk);
        const float air = f.t < 1.0f ? 0.35f * std::sin(PI * f.t) * saturate(lengthXZ(f.to - f.from) / 0.4f) : 0.0f;
        pose.setWorldRot(sk, rig.foot[i], Quat::rotY(f.yaw) * Quat::rotX(pitch[i] + air));
        pose.computeWorld(sk);
    }
}

static float knockdownHint(const Character& body, const Vec3& pivot) {
    return std::max(body.state().pos.y, std::max(pivot.y, body.groundHeight()));
}

float Knockdown::groundAt(const Character& body, float x, float z) const {
    const float terrain = m_heightFn ? m_heightFn(m_heightUser, x, z) : 0.0f;
    if (m_lidFn) {
        const float lid = m_lidFn(m_lidUser, x, z);
        if (lid > terrain + 0.02f && knockdownHint(body, m_pivot) >= lid - 0.42f)
            return lid;
    }
    if (m_heightFn) return terrain;
    return body.groundHeight();
}

Vec3 Knockdown::sampleNormal(const Character& body, float x, float z) const {
    if (m_lidFn && m_heightFn) {
        const float terrain = m_heightFn(m_heightUser, x, z);
        const float lid = m_lidFn(m_lidUser, x, z);
        if (lid > terrain + 0.02f && knockdownHint(body, m_pivot) >= lid - 0.42f)
            return Vec3(0, 1, 0);
    }
    if (m_heightFn) {
        const float eps = 0.35f;
        return heightFieldNormal(
            m_heightFn(m_heightUser, x - eps, z),
            m_heightFn(m_heightUser, x + eps, z),
            m_heightFn(m_heightUser, x, z - eps),
            m_heightFn(m_heightUser, x, z + eps), eps);
    }
    return body.groundNormal();
}

void Knockdown::followGround(Character& body) {
    m_pivot.y = groundAt(body, m_pivot.x, m_pivot.z);
    m_groundN = sampleNormal(body, m_pivot.x, m_pivot.z);
    body.setGroundHeight(m_pivot.y);
    body.setGroundNormal(m_groundN);
}

Vec3 Knockdown::visualUp() const {
    // Standing is world-up (that is how the body walked here). Lying is
    // the slope, or a body on a beach would hover on the downhill side
    // and sink into the uphill one. The tilt itself blends the two.
    const float flat = std::sin(clampf(m_tilt, 0.0f, HALF_PI));
    return normalizeSafe(lerp(Vec3(0, 1, 0), m_groundN, flat), Vec3(0, 1, 0));
}

Vec3 Knockdown::lieDir() const {
    // The pose tips toward this, not toward horizontal fallDir: on a
    // hill that is the slope itself, otherwise a lying body is a
    // horizontal rod through the dirt.
    return normalizeSafe(projectOnPlane(m_fallDir, visualUp()), m_fallDir);
}

bool Knockdown::crownHits(const Character& body) const {
    const float tilt = clampf(m_tilt, 0.0f, HALF_PI);
    const Vec3 up = visualUp();
    const Vec3 axis = up * std::cos(tilt) + lieDir() * std::sin(tilt);
    const Vec3 crown = m_pivot + axis * cfg.bodyLength;
    return crown.y <= groundAt(body, crown.x, crown.z) + cfg.lieHeight * 0.45f;
}

// A body sliding on the ground sheds speed to friction, whatever phase it is in.
// One Coulomb: clothes on the ground hold `groundDrag` (?? g cos??), gravity
// on the plane is the rest. The walker's 0.85 shoe ?? would hold a 40??
// beach, which is why a lying body used to stop the moment the hit died.
void Knockdown::slideStep(float dt, Character& body) {
    followGround(body);
    const Vec3 n = m_groundN;
    const Vec3 gTan = projectOnPlane(Vec3(0.0f, -kGravity, 0.0f), n);
    const Vec3 gXZ(gTan.x, 0.0f, gTan.z);
    const float gH = lengthXZ(gXZ);
    const float hold = cfg.groundDrag * body.traction() * std::max(n.y, 0.25f);

    m_slide += gXZ * dt;
    const float sl = lengthXZ(m_slide);
    if (sl > 1.0e-4f)
        m_slide = m_slide * (std::max(sl - hold * dt, 0.0f) / sl);
    else if (gH <= hold)
        m_slide = Vec3();

    m_pivot.x += m_slide.x * dt;
    m_pivot.z += m_slide.z * dt;
    followGround(body);
}

// ---------------------------------------------------------------------------
//  The race. The centre of mass is a linear inverted pendulum over the support
//  point, so the ground reaction pushes it further away the further it gets -
//  that is why standing still is not a stable state, only a controlled one.
//  The control is the support: wherever the foot goes, the lean goes with it.
// ---------------------------------------------------------------------------
void Knockdown::updateStagger(float dt, Character& body) {
    followGround(body);
    // Downhill leftover is more lean the feet have to buy. Ice on a
    // beach is why the same shove that you catch on the yard puts you
    // over here.
    const Vec3 gTan = projectOnPlane(Vec3(0.0f, -kGravity, 0.0f), m_groundN);
    const Vec3 gXZ(gTan.x, 0.0f, gTan.z);
    const float hold = body.traction() * 0.85f * kGravity * std::max(m_groundN.y, 0.15f);
    const float along = dot(gXZ, m_fallDir);
    float move = 0.0f;
    BalanceRace::End end = m_race.step(dt, std::max(along - hold, 0.0f), &move);
    m_timer += dt;
    if (m_short && (end == BalanceRace::End::Lost || m_timer >= cfg.shortStagger - 0.5f * dt)) end = BalanceRace::End::Won;

    m_pivot = m_pivot + m_fallDir * move;
    followGround(body);
    m_stepCycle = wrap01(m_stepCycle + std::fabs(move) /
                                       std::max(0.42f * cfg.bodyLength, 0.15f));

    m_tilt = m_race.lean();
    if (m_sh.drawn) {
        m_sh.time += dt;
        m_sh.x = m_fallDir * m_race.x;
        m_sh.v = m_fallDir * m_race.v;
        m_sh.sup = m_fallDir * (move / std::max(dt, 1.0e-4f));
        stepFeet(dt, body);
    }

    if (end == BalanceRace::End::Lost) {
        m_tilt = std::max(m_tilt, 0.02f);
        m_tiltVel = std::max(m_race.v / m_race.l, 0.25f);
        m_slide = m_slide + m_fallDir * (m_race.v * 0.45f);
        m_restTime = lerpf(cfg.restMin, cfg.restMax, rnd01());
        m_timer = 0.0f;
        m_rise = 0.0f;
        m_phase = FallPhase::Falling;
        return;
    }

    if (end == BalanceRace::End::Won) m_phase = FallPhase::None;
}

// ---------------------------------------------------------------------------
//  The fall is somebody else's. Asked once for each, with the pose as it was last
//  drawn; the phases and numbers of this class are kept true meanwhile.
// ---------------------------------------------------------------------------
void Knockdown::setFallBody(std::shared_ptr<FallBody> b) {
    if (m_carried) reset();
    m_flesh = std::move(b);
}

bool Knockdown::carryFall(float dt, Character& body, Pose& pose) {
    if (!m_carried) {
        if (m_phase != FallPhase::Falling) { m_asked = false; return false; }
        if (!m_flesh || m_asked) return false;
        m_asked = true;
        const FallStart why = m_start;
        m_start.kind = FallStart::Kind::Race;       // unless the next one says otherwise
        m_carried = m_flesh->take(why, body, pose);
        if (!m_carried) return false;
        m_catch = m_carry = m_sh.drawn = false;
        m_mixT = 0.0f;
    }
    const FallPhase was = m_phase;
    m_flesh->hurry(m_wantsUp);
    m_phase = m_flesh->carry(dt, body, pose);
    // Up already, and fighting for his balance: not standing yet.
    if (m_phase == FallPhase::Stagger) m_phase = was == FallPhase::Falling ? was : FallPhase::Rising;
    float v = 0.0f;
    if (m_flesh->landedAt(v)) { m_landing = v; m_landed = true; }
    m_tilt = m_flesh->fallTilt();
    m_rise = m_flesh->risen();
    m_yaw = body.state().yaw;
    m_pivot = m_written = body.state().pos;
    if (m_phase == FallPhase::Down) m_timer += dt;              // stirs()
    // He has lain long enough. Whoever is better at getting up has him from the
    // pose just drawn; where he is not wanted the body goes on by itself.
    if (m_phase == FallPhase::Rising && was == FallPhase::Down && m_riser && m_riser->begin(body, pose, m_landing)) {
        m_flesh->drop();
        m_carried = m_asked = false;
        m_hooked = true;
        m_rise = 0.0f;
        m_slide = Vec3();
        body.setDown(true);
        return true;
    }
    if (m_phase != FallPhase::None) return true;
    m_carried = m_asked = false;
    m_tilt = m_tiltVel = m_lift = 0.0f;
    m_slide = Vec3();
    body.setDown(false);
    keepPose(body, pose);
    return true;
}

void Knockdown::update(float dt, Character& body, Pose& pose) {
    if (m_phase == FallPhase::None || !m_rig) return;
    if (carryFall(dt, body, pose)) return;
    dt = clampf(dt, 1.0f / 480.0f, 1.0f / 15.0f);
    if (m_catch) {
        keepPose(body, pose);
        m_catch = false;
        if (m_sh.fresh) readFeet(body, pose);
    }
    m_mixT = std::max(0.0f, m_mixT - dt);

    if (m_phase == FallPhase::Rising && m_hooked && hookedRise(dt, body, pose)) return;
    if (m_steps != Steps::No && hookedSteps(dt, body, pose)) return;
    // held down in the middle of it (holdDown has no body to ask)
    if (m_hooked && m_phase != FallPhase::Rising) { dropRise(body); m_catch = false; keepPose(body, pose); }

    // Anything that pushed the body while it was lying there (the crowd, a
    // wall, the car) moved the controller, not the pivot. Carry it over.
    const Vec3 nowPos = body.state().pos;
    const Vec3 moved(nowPos.x - m_written.x, 0.0f, nowPos.z - m_written.z);
    if (m_phase == FallPhase::Stagger && m_sh.on) {
        // The feet stand; it is the weight over them that was moved. Whatever
        // moved it against its way is in its way.
        // Leaning on whoever moved it, all of it goes to setting him upright:
        // the feet carried on in front, and he fell back onto the one pushing.
        const float mine = dot(m_sh.x, moved) < 0.0f ? 1.0f : 0.35f;
        m_sh.x += moved * mine;
        m_pivot += moved * (1.0f - mine);
        const float l = lengthXZ(moved), into = l > 1.0e-5f ? dot(m_sh.v, moved) / l : 0.0f;
        if (into < 0.0f) m_sh.v -= moved * (into / l * std::min(1.0f, 90.0f * dt));
    } else {
        m_pivot += moved;
    }
    followGround(body);

    // The pendulum: a rod pivoting on the ground, so the further it goes the
    // harder gravity pulls it over. This is the whole fall.
    const float k = 1.5f * kGravity / cfg.bodyLength;

    switch (m_phase) {
    case FallPhase::Stagger: {
        if (m_sh.on) {
            if (!updateShove(dt, body)) {
                loseShove();
                keepPose(body, pose);
                m_carry = true;
                m_carryTilt = m_tilt;
                m_carryRoot = m_sh.x + m_wasRoot;       // where this frame would have had it
                break;
            }
            const bool over = m_phase == FallPhase::None;
            body.setYaw(m_yaw);
            body.teleport(m_pivot + m_sh.x);
            m_written = body.state().pos;
            if (over) body.setDown(false);
            body.setVelocity(m_sh.v);
            buildShove(dt, body, pose);
            if (over) { m_sh.on = false; m_tilt = m_lift = 0.0f; keepPose(body, pose); }
            return;
        }
        const bool drawn = m_sh.drawn;
        updateStagger(dt, body);
        if (drawn && m_phase == FallPhase::Falling) {
            limbsFromShove();
            keepPose(body, pose);
            m_carry = true;
            m_carryTilt = m_tilt;
            m_carryRoot = m_fallDir * m_race.x + m_wasRoot;
        }
        if (m_phase == FallPhase::None) {
            // Back on its feet under its own power. Hand the body over where
            // the feet actually ended up, not where the hit found them.
            followGround(body);
            body.teleport(m_pivot);
            m_written = body.state().pos;
            body.setDown(false);
            // They won the race on their feet: hand over what is left of the
            // lean as a step, not a dead stop. The plants still have to
            // catch that leftover - it is a hop the legs just ate.
            body.setVelocity(m_fallDir * m_race.v);
            body.absorbLand(2.80f + std::fabs(m_race.v) * 0.80f);
            m_lift = 0.0f;
            if (drawn) buildShove(dt, body, pose);
            m_tilt = 0.0f;
            m_sh.drawn = false;
            if (!drawn) {
                buildPose(dt, pose);
                mixPose(body, pose, m_mixT / cfg.handOverTime);
            }
            keepPose(body, pose);
            return;
        }
        break;
    }
    case FallPhase::Falling: {
        m_tiltVel += k * std::sin(m_tilt) * dt;
        m_tilt += m_tiltVel * dt;
        slideStep(dt, body);

        if (m_tilt >= cfg.contactAngle || crownHits(body)) {
            // Landed. Some of it comes back up, most of it does not - and how
            // fast the shoulder was travelling when it arrived is the one thing
            // anybody outside wants to know about the fall. Sliding into the
            // ground is part of that arrival, not a separate event.
            m_landing = m_tiltVel * cfg.bodyLength * cfg.comHeight
                      + 0.25f * lengthXZ(m_slide);
            m_landed = true;
            m_tiltVel = -m_tiltVel * cfg.bounce;
            m_timer = 0.0f;
            m_phase = FallPhase::Down;
        }
        break;
    }
    case FallPhase::Down: {
        // Still being pulled flat, and bouncing off the floor until it settles.
        m_tiltVel += k * std::sin(m_tilt) * dt;
        m_tilt += m_tiltVel * dt;
        if (m_tilt > HALF_PI) {
            m_tilt = HALF_PI;
            m_tiltVel = (m_tiltVel > 0.35f) ? -m_tiltVel * cfg.bounce : 0.0f;
        }
        slideStep(dt, body);

        m_timer += dt;
        if (m_timer >= (m_wantsUp ? std::min(m_restTime, 0.15f) : m_restTime) && lengthXZ(m_slide) < 0.2f) {
            // Where the feet will be once they are pulled under the hips: the
            // body stands up roughly where it was lying, not where it fell
            // from, which is why the pivot has to move during the rise.
            m_standPos = m_pivot + m_fallDir * (cfg.bodyLength * 0.48f);
            m_standPos.y = groundAt(body, m_standPos.x, m_standPos.z);
            m_rise = 0.0f;
            m_phase = FallPhase::Rising;
            if (m_riser && m_riser->begin(body, pose, m_landing)) {
                m_hooked = true;
                hookedRise(dt, body, pose);
                return;
            }
        }
        break;
    }
    case FallPhase::Rising: {
        m_rise = saturate(m_rise + dt / std::max(cfg.riseTime, 0.2f));

        // The first fifth is spent gathering - rolling in, planting the hands,
        // tucking the knees - and only then does the body actually come up.
        const float e = smootherstep01(saturate((m_rise - 0.20f) / 0.80f));
        m_tilt = HALF_PI * (1.0f - e);
        m_pivot = dampV(m_pivot, m_standPos, 2.0f + 6.0f * e, dt);
        followGround(body);

        if (m_rise >= 1.0f) {
            m_phase = FallPhase::None;
            m_tilt = 0.0f;
            m_tiltVel = 0.0f;
            followGround(body);
            body.setDown(false);     // back on its feet, the controller has it
            body.setVelocity(Vec3());
            // Standing up is work the first plants have to finish. A
            // hard landing is a heavier catch than a slow tip.
            body.absorbLand(3.40f + m_landing * 0.55f);
        }
        break;
    }
    default: break;
    }

    if (m_phase == FallPhase::Falling || m_phase == FallPhase::Down) {
        // Nobody stays on their edge. Hit from the side a body rolls about its
        // own length on the way down, onto the chest or the back: without it one
        // arm and one leg went into the ground and the others stood in the air.
        const float flat = std::sin(clampf(m_tilt, 0.0f, HALF_PI));
        const float lie = std::atan2(m_fallDir.x, m_fallDir.z) + (m_faceDown ? 0.0f : PI);
        m_yaw = wrapPi(m_yaw + wrapPi(lie - m_yaw) * (1.0f - std::exp(-(1.5f + 9.0f * flat) * dt)));
    }
    // They get up facing the way they lay, and the controller has to know.
    if (m_phase != FallPhase::Stagger) body.setYaw(m_yaw);

    // A lying body sits on top of the ground, not in it, and a standing one
    // does not: the lift follows the tilt.
    m_lift = (m_phase == FallPhase::Stagger)
           ? 0.0f
           : cfg.lieHeight * std::sin(clampf(m_tilt, 0.0f, HALF_PI));

    // Report where the body ended up. While it is lying down the meaningful
    // ground position is the middle of the body, not the soles of its feet -
    // that is what the crowd has to walk around. On its feet and staggering it
    // is the centre of mass, for the same reason.
    Vec3 report;
    if (m_phase == FallPhase::Stagger) {
        report = m_pivot + m_fallDir * m_race.x;
    } else {
        // Over the first of the rise, not in its first frame: the camera is on it.
        // Out of a shove the weight itself was reported: it is left bit by bit.
        const float own = m_sh.mid * (1.0f - smoothstep01(m_tilt / cfg.contactAngle));
        const float mid = own * cfg.bodyLength * std::sin(clampf(m_tilt, 0.0f, HALF_PI)) + lerpf(0.42f, 0.30f, m_phase == FallPhase::Rising ? smoothstep01(m_rise * 3.0f) : 0.0f) *
                          cfg.bodyLength * std::sin(clampf(m_tilt, 0.0f, HALF_PI));
        report = m_pivot + m_fallDir * mid;
    }
    body.teleport(report);
    m_written = body.state().pos;

    // Publish the motion the solver is applying. A stagger is the centre of
    // mass running; a fall or a slide is the pivot being carried along.
    // None has already handed the body back and written its own leftover.
    if (m_phase == FallPhase::Stagger)
        body.setVelocity(m_fallDir * m_race.v);
    else if (m_phase == FallPhase::Rising)
        body.setVelocity(m_slide * (1.0f - m_rise));
    else if (m_phase == FallPhase::Falling && m_sh.mid > 0.0f)      // the weight itself, as it was in the shove
        body.setVelocity(m_slide + m_fallDir * ((0.42f + m_sh.mid * (1.0f - smoothstep01(m_tilt / cfg.contactAngle))) * cfg.bodyLength *
                                                  std::cos(clampf(m_tilt, 0.0f, HALF_PI)) * m_tiltVel));
    else if (m_phase != FallPhase::None)
        body.setVelocity(m_slide);

    if (m_phase == FallPhase::Stagger && m_sh.drawn) { buildShove(dt, body, pose); return; }
    buildPose(dt, pose);
    mixPose(body, pose, m_mixT / cfg.handOverTime);
    if (m_mixT > 0.0f && (m_phase == FallPhase::Falling || m_phase == FallPhase::Down)) {
        // Lost in the middle of a step: the knee that was in front comes down first,
        // and the rest of him over it, not through the ground.
        const float size = cfg.bodyLength / 1.79f;
        float low = 0.0f;
        for (int i = 0; i < 2; ++i) {
            const Vec3 knee = pose.worldPos[(size_t)m_rig->calf[i]], hand = pose.worldPos[(size_t)m_rig->hand[i]];
            low = std::max(low, groundAt(body, knee.x, knee.z) + 0.05f * size - knee.y);
            low = std::max(low, groundAt(body, hand.x, hand.z) + 0.03f * size - hand.y);
        }
        if (low > 0.0f) {
            pose.localPos[(size_t)m_rig->root].y += low;
            pose.computeWorld(m_rig->skel);
        }
    }
    if (m_phase == FallPhase::None) keepPose(body, pose);
}

// The rise as the hook draws it. Always true: the frame is done.
bool Knockdown::hookedRise(float dt, Character& body, Pose& pose) {
    const bool on = m_riser->update(dt, cfg.riseTime, body, pose);
    m_rise = on ? m_riser->frac() : 1.0f;
    m_tilt = HALF_PI * (1.0f - m_rise);
    m_yaw = body.state().yaw;
    m_written = body.state().pos;
    if (!on) {
        m_hooked = false;
        m_phase = FallPhase::None;
        m_tilt = m_tiltVel = 0.0f;
        body.setDown(false);
        keepPose(body, pose);
    }
    return true;
}

// The steps as the hook draws them. False: the pendulum has the body from here.
bool Knockdown::hookedSteps(float dt, Character& body, Pose& pose) {
    const auto give = [&]() {
        m_steps = Steps::No;
        m_stepper->reset();
        keepPose(body, pose);
    };
    if (m_phase != FallPhase::Stagger) { give(); return false; }          // knocked or held down meanwhile
    const bool first = m_steps == Steps::Asked;
    StepHook::End end = StepHook::End::Lost;
    // A blow in the middle of it (hit() put it into the race) is one too many.
    if (m_race.v < 0.6f && (!first || m_stepper->begin(body, pose, m_stepVel, m_stepStrength, m_stepWay))) {
        m_steps = Steps::On;
        end = m_stepper->update(dt, body, pose);
    }
    m_yaw = body.state().yaw;
    m_pivot = m_written = body.state().pos;
    if (end == StepHook::End::Running) return true;
    const Vec3 over = (first ? m_stepVel : m_stepper->falling()) + m_fallDir * m_race.v;
    give();
    if (end == StepHook::End::Stands) {
        m_phase = FallPhase::None;
        body.setDown(false);
        return true;
    }
    if (cfg.peopleProof) {                                   // the player: no trip or slip ends in a fall
        if (m_race.v >= 0.6f) return false;                  // the blow that came is an ordinary stagger
        m_phase = FallPhase::None;
        body.setDown(false);
        body.setVelocity(over * 0.6f);
        body.absorbLand(4.0f);
        return true;
    }
    const float v = lengthXZ(over);
    if (v > 0.2f) aimFall(over * (1.0f / v), 1.0f, m_yaw);
    m_race.v = 0.0f;
    m_tilt = 0.10f;
    m_tiltVel = std::max(v / std::max(comLength(), 0.3f), 0.6f);
    m_slide = over * 0.45f;
    m_restTime = lerpf(cfg.restMin, cfg.restMax, rnd01());
    m_timer = m_rise = 0.0f;
    m_phase = FallPhase::Falling;
    followGround(body);
    return false;
}

// Down again in the middle of it: the rod lies under where the body is.
void Knockdown::dropRise(const Character& body) {
    if (!m_hooked) return;
    m_hooked = false;
    m_riser->reset();
    m_pivot = body.state().pos - m_fallDir * (0.42f * cfg.bodyLength);
    m_written = body.state().pos;
    m_catch = true;
}

// ---------------------------------------------------------------------------
//  One owner of the pose to the next. The pose that was is held where it stood
//  against the body and fades out of the one that is.
// ---------------------------------------------------------------------------
void Knockdown::keepPose(const Character& body, const Pose& pose) {
    m_mixT = 0.0f;
    m_carry = false;
    if (pose.localRot.size() < m_rig->skel.bones.size() || pose.localPos.size() != pose.localRot.size()) return;
    m_wasRot = pose.localRot;
    m_wasPos = pose.localPos;
    m_wasRoot = pose.localPos[(size_t)m_rig->root] - body.state().pos;
    // A pose nobody has drawn yet is not this body's: nothing to come from.
    if (length(m_wasRoot) > 1.5f) return;
    m_mixT = cfg.handOverTime;
}

void Knockdown::mixPose(const Character& body, Pose& pose, float was) const {
    if (!(was > 0.0f) || m_wasRot.size() != pose.localRot.size()) return;
    const float w = smoothstep01(was);
    const size_t r = (size_t)m_rig->root;
    Quat rootWas = m_wasRot[r];
    Vec3 rootAt = body.state().pos + m_wasRoot;
    if (m_carry && m_phase != FallPhase::None) {
        const Quat over = Quat::axisAngle(normalizeSafe(cross(Vec3(0, 1, 0), m_fallDir), Vec3(1, 0, 0)), m_tilt - m_carryTilt);
        rootWas = normalize(over * rootWas);
        rootAt = m_pivot + rotate(over, m_carryRoot);
    }
    for (size_t i = 0; i < pose.localRot.size(); ++i) {
        pose.localRot[i] = slerp(pose.localRot[i], i == r ? rootWas : m_wasRot[i], w);
        if ((int)i != m_rig->root) pose.localPos[i] = lerp(pose.localPos[i], m_wasPos[i], w);
    }
    Vec3& root = pose.localPos[(size_t)m_rig->root];
    root = lerp(root, rootAt, w);
    pose.computeWorld(m_rig->skel);
}

void Knockdown::handOver(float dt, const Character& body, Pose& pose) {
    if (m_mixT <= 0.0f || m_phase != FallPhase::None || !m_rig) return;
    m_mixT = std::max(0.0f, m_mixT - dt);
    mixPose(body, pose, m_mixT / cfg.handOverTime);
}

// ---------------------------------------------------------------------------
// The limbs. Every channel is a target that a critically damped spring chases,
// so the difference between phases is a change of intent, never a jump.
void Knockdown::buildPose(float dt, Pose& pose) {
    const HumanRig& rig = *m_rig;
    const Skeleton& sk = rig.skel;

    float spine = 0.0f, head = 0.0f, armRaise = 0.0f, armSpread = 0.0f, elbow = 0.0f;
    float hip = 0.0f, knee = 0.0f, legSpread = 0.0f, crouch = 0.0f;
    float freq = 4.0f;
    float stagger = 0.0f;

    // The body turns about the axis through its own hips, so its local X stays
    // horizontal however far over it goes - but its local Z swings from level
    // to straight down (face first) or straight up (on its back). Anything
    // that swings a limb along Z therefore has to be wound off as the body
    // goes down, or the arms of a falling man end up a foot under the pavement.
    const float flat = std::sin(clampf(m_tilt, 0.0f, HALF_PI));
    const float zSafe = m_faceDown ? (1.0f - flat) : 1.0f;   // swings toward +Z
    const float zBack = m_faceDown ? 1.0f : (1.0f - flat);   // ... and toward -Z

    switch (m_phase) {
    case FallPhase::Stagger: {
        // Not a fall and not a walk: the arms come up and out to slow the
        // rotation, the trunk pulls back against the direction it is going,
        // and the whole thing reads as effort rather than as choreography.
        const float lean = saturate(std::fabs(m_tilt) / 0.45f);
        stagger = 1.0f;
        spine = -0.24f * lean + m_over;
        head = -0.22f * lean - 0.5f * m_over;
        m_over = damp(m_over, 0.0f, 4.5f, dt);
        armRaise = 0.55f + 0.85f * lean;
        armSpread = 0.55f + 0.55f * lean;
        elbow = 0.65f + 0.35f * lean;
        crouch = 0.055f * cfg.bodyLength * lean;   // dropping the hips to catch it
        freq = 7.5f;
        break;
    }
    case FallPhase::Falling:
        // Arms go out and the chin tucks in - what a body does on the way down
        // without being told to. Out to the SIDES as it flattens, because that
        // is the only direction still above the ground.
        spine = (m_faceDown ? 0.22f : -0.10f) * zSafe;
        head = (m_faceDown ? 0.35f : 0.42f) * zSafe;
        armRaise = (m_faceDown ? 1.15f : 0.75f) * zSafe;
        armSpread = lerpf(0.45f, 1.15f, flat);
        elbow = 0.55f * zSafe;
        hip = 0.30f * zSafe;
        knee = 0.55f * (0.3f + 0.7f * zBack);
        legSpread = lerpf(0.14f, 0.34f, flat);
        freq = 5.5f;
        break;
    case FallPhase::Down:
        spine = (m_faceDown ? 0.10f : -0.06f) * zSafe;
        head = 0.18f * zSafe;
        // On the back nothing holds the arms and the legs up any more.
        armRaise = m_faceDown ? 0.22f * zSafe : -0.04f;
        armSpread = m_faceDown ? 1.05f : 0.70f;
        elbow = (m_faceDown ? 0.30f : 0.40f) * zSafe;
        hip = m_faceDown ? 0.16f * zSafe : 0.02f;
        knee = (m_faceDown ? 0.22f : 0.30f) * zBack;
        legSpread = 0.30f;
        freq = 2.6f;
        break;
    case FallPhase::Rising: {
        // Gather (hands under the shoulders, knees tucked), push, then unwind
        // into a standing body.
        const float gather = 1.0f - smoothstep01(saturate((m_rise - 0.15f) / 0.45f));
        const float push = smoothstep01(saturate((m_rise - 0.10f) / 0.40f)) *
                           (1.0f - smoothstep01(saturate((m_rise - 0.55f) / 0.45f)));
        const float up = smootherstep01(saturate((m_rise - 0.45f) / 0.55f));

        // Same rule as the fall: while the chest is still flat the arms can
        // only work sideways, and they are free to come forward - under the
        // shoulders, where a push comes from - as the body rises.
        spine = lerpf(0.75f, 0.0f, up) * (0.4f + 0.6f * gather + 0.6f * push) * zSafe;
        head = lerpf(0.30f, 0.0f, up) * zSafe;
        armRaise = (0.95f * push + 0.25f * gather) * lerpf(zSafe, 1.0f, up);
        armSpread = lerpf(0.85f, 0.35f, up) * (0.5f + 0.5f * push);
        elbow = (1.25f * push + 0.5f * gather) * lerpf(0.35f + 0.65f * zSafe, 1.0f, up);
        hip = lerpf(1.05f, 0.0f, up) * (0.5f + 0.5f * gather) * lerpf(zSafe, 1.0f, up);
        knee = lerpf(1.70f, 0.0f, up) * (0.55f + 0.45f * gather) * lerpf(zBack, 1.0f, up);
        legSpread = 0.22f * (1.0f - up);
        // Deepest crouch in the middle of the move: it comes up through a
        // squat, not straight from flat to standing.
        crouch = 0.40f * cfg.bodyLength / 1.79f *
                 std::sin(PI * saturate(m_rise * 0.92f + 0.05f)) * (1.0f - m_rise * 0.25f);
        freq = 4.5f;
        break;
    }
    default: break;
    }

    m_spine.updateCritical(spine, freq, dt);
    m_head.updateCritical(head, freq, dt);
    m_armRaise.updateCritical(armRaise, freq, dt);
    m_armSpread.updateCritical(armSpread, freq, dt);
    m_elbow.updateCritical(elbow, freq, dt);
    m_hip.updateCritical(hip, freq, dt);
    m_knee.updateCritical(knee, freq, dt);
    m_legSpread.updateCritical(legSpread, freq, dt);
    m_crouchSpring.updateCritical(crouch, 5.0f, dt);
    m_stagger.updateCritical(stagger, 8.0f, dt);

    pose.resetToBind(sk);

    // One rotation does the entire fall: the body turns about the horizontal
    // axis through its own feet. Tip, lie, rise - all of it is this angle, and
    // a stagger is the same angle only small and going the other way.
    const Vec3 up = visualUp();
    const Vec3 axis = normalizeSafe(cross(up, lieDir()), Vec3(1, 0, 0));
    pose.localPos[rig.root] = m_pivot + up * m_lift;
    // Bind Y is world up. On a slope the body first stands on that
    // slope and then tips along it - otherwise a lying body is a
    // horizontal rod through the hill.
    pose.localRot[rig.root] = Quat::axisAngle(axis, m_tilt)
                            * fromTo(Vec3(0, 1, 0), up)
                            * Quat::rotY(m_yaw);

    const Vec3 bindPelvis = sk.bones[rig.pelvis].bindLocalPos;
    pose.localPos[rig.pelvis] = bindPelvis - Vec3(0.0f, m_crouchSpring.value, 0.0f);

    // A crouch has to be paid for by the knees. Drop the pelvis without
    // bending the legs and the feet simply go through the floor - which is
    // exactly what a body coming up off the ground would do on the last half
    // metre. Both segments tilt by the same angle, so the ankle stays under
    // the hip: (L1 + L2) cos(phi) = reach - crouch.
    const float reach = std::max(rig.legReach, 0.10f);
    const float phi = std::acos(clampf(1.0f - m_crouchSpring.value / reach, -1.0f, 1.0f));

    const float s = m_spine.value;
    pose.localRot[rig.spine1] = Quat::rotX(s * 0.40f);
    pose.localRot[rig.spine2] = Quat::rotX(s * 0.35f);
    pose.localRot[rig.chest]  = Quat::rotX(s * 0.25f);
    pose.localRot[rig.neck]   = Quat::rotX(m_head.value * 0.45f);
    pose.localRot[rig.head]   = Quat::rotX(m_head.value * 0.55f);

    // While the feet are running to catch the body they are doing exactly what
    // they do in a gait, only faster and without any say in where they land:
    // one leg reaches ahead, the other is left behind, and the cycle turns
    // with the ground the support has covered rather than with a clock.
    const float sw = m_stagger.value;
    const float cyc = m_stepCycle;

    for (int i = 0; i < 2; ++i) {
        const float side = (i == 0) ? -1.0f : 1.0f;   // 0 = left, on -X
        // Limb bones point along local -Y, so a forward swing is -X rotation
        // and a spread is a roll about Z away from the body's centre line.
        pose.localRot[rig.clav[i]] = Quat::rotY(-side * m_armSpread.value * 0.25f);
        pose.localRot[rig.upperarm[i]] =
            Quat::rotX(-m_armRaise.value) * Quat::rotZ(side * m_armSpread.value);
        pose.localRot[rig.lowerarm[i]] = Quat::rotX(-m_elbow.value);

        float legHip = m_hip.value, legKnee = m_knee.value;
        float footPitch = -m_knee.value * 0.25f * zSafe;

        if (sw > 0.001f) {
            const float u = wrap01(cyc + 0.5f * (float)i);
            // Swing for the first four tenths of the cycle, stance for the
            // rest - the same duty a fast walk has, which is what a recovery
            // step is.
            const float swing = (u < 0.40f) ? (u / 0.40f) : -1.0f;
            const float stepHip = (swing >= 0.0f)
                ? lerpf(-0.34f, 0.46f, smootherstep01(swing))
                : lerpf(0.46f, -0.34f, smoothstep01((u - 0.40f) / 0.60f));
            const float stepKnee = (swing >= 0.0f)
                ? 0.95f * std::sin(PI * swing)          // pick the foot up to clear it
                : 0.10f;
            legHip = lerpf(legHip, stepHip, sw);
            legKnee = lerpf(legKnee, stepKnee, sw);
            footPitch = lerpf(footPitch, -stepKnee * 0.35f, sw);
        }

        pose.localRot[rig.thigh[i]] =
            Quat::rotX(-legHip - phi) * Quat::rotZ(side * m_legSpread.value);
        pose.localRot[rig.calf[i]] = Quat::rotX(legKnee + 2.0f * phi);
        // The sole stays flat on the ground under the squat, and the toe
        // sticks out along +Z - so pointing it while the body is face down is
        // how you put a foot through the pavement.
        pose.localRot[rig.foot[i]] = Quat::rotX(footPitch - phi);
    }

    pose.computeWorld(sk);

    // Off its face a body comes up over its hands and knees: whatever they are
    // short of the ground they stand on, the rest of it is lifted by.
    if (m_faceDown && m_phase != FallPhase::Stagger) {
        const float k = cfg.bodyLength / 1.79f;
        float low = 0.0f;
        for (int i = 0; i < 2; ++i) {
            low = std::max(low, 0.05f * k - dot(pose.worldPos[rig.calf[i]] - m_pivot, up));
            low = std::max(low, 0.03f * k - dot(pose.worldPos[rig.hand[i]] - m_pivot, up));
        }
        if (low > 0.0f) {
            pose.localPos[rig.root] += up * low;
            pose.computeWorld(sk);
        }
    }

    // And nobody gets up through the air. The body turns about its feet while the
    // legs are still folded, so knees, hands and soles all came off the ground at
    // once, by a hand or two: it rests on whichever of them is lowest.
    if (m_phase == FallPhase::Rising || m_phase == FallPhase::None) {
        const float k = cfg.bodyLength / 1.79f;
        float gap = 1.0e9f;
        const auto rests = [&](int b, float flesh) {
            gap = std::min(gap, dot(pose.worldPos[(size_t)b] - m_pivot, up) - flesh);
        };
        for (int i = 0; i < 2; ++i) {
            rests(rig.calf[i], 0.05f * k);
            rests(rig.hand[i], 0.03f * k);
            rests(rig.foot[i], sk.bindWorldPos[(size_t)rig.foot[i]].y);
            rests(rig.toe[i], sk.bindWorldPos[(size_t)rig.toe[i]].y);
        }
        rests(rig.pelvis, cfg.lieHeight);
        rests(rig.chest, cfg.lieHeight);
        rests(rig.head, 0.10f * k);
        if (gap > 0.0f) {
            // The root stays: it is the point he stands on, not a part of him.
            pose.localPos[rig.pelvis] -= rotate(conjugate(pose.localRot[rig.root]), up * (gap * smoothstep01(m_rise / 0.15f)));
            pose.computeWorld(sk);
        }
    }
}

} // namespace pm
