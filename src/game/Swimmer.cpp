#include "Swimmer.h"
#include "../world/Water.h"
#include <cmath>

namespace pm {

const char* swimPhaseName(SwimPhase p) {
    switch (p) {
    case SwimPhase::Dry:     return "dry";
    case SwimPhase::Wading:  return "wading";
    case SwimPhase::Surface: return "swimming";
    default:                 return "diving";
    }
}

// One full stroke cycle carries the body about this far. The phase is driven by
// DISTANCE, exactly like the walk cycle: pull harder, go faster, and the arms
// turn over faster on their own instead of being told to.
static const float kStrokeLength = 2.05f;

void Swimmer::init(const Water* water) {
    m_water = water;
    reset();
}

void Swimmer::reset() {
    m_st = SwimState();
    m_lungs = 1.0f;
    m_prone = 0.0f;
    m_vy = 0.0f;
    m_strokeDist = 0.0f;
    m_hand[0] = m_hand[1] = HandContact{};
    m_wakePhase = 0.f;
    m_sandCredit = 0.f;
    m_holdDepth = false;
    m_enterSplash = 0.0f;
    m_stoodUp = false;
    m_exitSpeed = 0.0f;
    m_exitProne = 0.0f;
    m_pitch.reset(0.0f);
    m_roll.reset(0.0f);
}

void Swimmer::setBody(const Physique& p) {
    cfg.mass = p.mass;
    cfg.standHeight = p.height;
    cfg.centreHeight = p.comHeight();
    // The reference body (1.79 m, 0.93 m legs) swims at 1.42 m and stands
    // back up at 1.15 m. Those offsets ride the legs so a short person is
    // swimming in water a tall one is still wading.
    cfg.swimDepth  = p.legLength() + 0.49f * p.scale();
    cfg.standDepth = p.legLength() + 0.22f * p.scale();
}

// Displacement. The lungs are two and a half litres of it, which is the whole
// difference between floating and sinking.
float Swimmer::volume() const {
    const float base = cfg.mass / std::max(cfg.bodyDensity, 1.0f);
    return base - cfg.lungVolume * (1.0f - m_lungs);
}

// Vertical extent: a body lying flat presents a fifth of a metre to the
// surface, a treading one nearly a metre. That is what decides how sharply
// buoyancy reacts as the surface moves past it.
float Swimmer::halfHeight() const {
    return lerpf(0.86f, 0.19f, m_prone);
}

void Swimmer::update(float dt, Character& body, const SwimInput& in) {
    if (!m_water) { m_st.phase = SwimPhase::Dry; return; }
    dt = clampf(dt, 1.0f / 480.0f, 1.0f / 15.0f);

    const CharacterState& cs = body.state();
    const float bed = m_water->bedHeight(cs.pos.x, cs.pos.z);
    const WaterSample ws = m_water->sampleAt(Vec3(cs.pos.x,swimming() ? m_st.centre.y :
                                                 m_water->level(),cs.pos.z));
    const float waterDepth = std::max(ws.height - bed, 0.0f);
    // A crate in the drink is the floor if the body is already on it.
    // Default groundHeight is 0 - the dry-land plane, not a raft - so a
    // leftover 0 over a deep bed is still the bed.
    const float given = body.groundHeight();
    const bool lidLooksReal = given > bed + 0.12f
        && (std::fabs(given) > 0.08f || bed > -0.20f);
    const bool onLid = lidLooksReal
        && cs.pos.y >= given - 0.42f
        && cs.pos.y <= given + 0.85f;
    const float floor = onLid ? given : bed;
    const float waterAbove = std::max(ws.height - floor, 0.0f);

    body.setGroundHeight(floor);
    m_st.surfaceY = ws.height;
    m_st.waterDepth = waterDepth;

    const bool wasSwimming = swimming();
    const bool wasUnder = m_st.underwater;
    if (!wasSwimming) m_hand[0] = m_hand[1] = HandContact{};
    const bool haveWater = waterDepth > 0.03f;

    // ---- phase --------------------------------------------------------------
    // How deep the basin is, and whether the BODY is in it. A hop over a
    // channel is a column of water under the feet, not a swim: wait until
    // the feet meet the surface. Standing in that same column is a swim.
    const bool hopOwnsY = body.floating() && !wasSwimming;
    const bool reachedWater = cs.pos.y <= ws.height + 0.10f;
    if (!haveWater) {
        m_st.phase = SwimPhase::Dry;
    } else if (waterAbove < 0.06f && cs.pos.y >= floor - 0.20f) {
        // Standing on a crate at or above the surface: a raft, not a swim.
        m_st.phase = SwimPhase::Dry;
    } else if (!wasSwimming) {
        if (hopOwnsY && !reachedWater)
            m_st.phase = SwimPhase::Dry;
        else
            m_st.phase = (waterAbove > cfg.swimDepth) ? SwimPhase::Surface
                                                      : SwimPhase::Wading;
    } else if (waterAbove < cfg.standDepth) {
        m_st.phase = SwimPhase::Wading;
    }

    // ---- on land or on the bottom ------------------------------------------
    if (m_st.phase == SwimPhase::Dry || m_st.phase == SwimPhase::Wading) {
        m_holdDepth = false;
        // A hop over the basin still owns Y. Snapping floating off here
        // would drop the body onto the bed in one frame.
        const float w = saturate(waterAbove / 1.4f);
        // A hop over the basin still owns Y (floating, not yet a swim).
        // Standing up out of a swim must release it, or the body stays
        // parked at last frame's swim height.
        if (!(body.floating() && !wasSwimming)) {
            body.setFloating(false, floor);
            // Wading is the same walk, through treacle. The resistance is the
            // submerged fraction of the legs, so it comes on as the bed drops.
            body.setMedium(lerpf(1.0f, 0.34f, w), lerpf(1.0f, 0.40f, w),
                           lerpf(1.0f, 0.55f, w));
        }

        if (m_st.phase == SwimPhase::Wading)
            body.soak(lerpf(0.35f, 1.0f, w));
        if (wasSwimming) {
            // Standing up out of a swim: the body comes up where it was, and
            // the controller takes its height back. How fast and how flat
            // it still is belong to whoever owns balance - a crawl onto
            // the beach is a trip, treading out of a pool is a step.
            m_stoodUp = true;
            m_exitSpeed = cs.speed;
            m_exitProne = m_prone;
            m_strokeDist = 0.0f;
            body.soak(1.0f);
        }
        m_prone = damp(m_prone, 0.0f, 6.0f, dt);
        m_vy = 0.0f;
        m_lungs = damp(m_lungs, 1.0f, 3.0f, dt);
        m_st.centre = cs.pos + Vec3(0.0f, cfg.centreHeight, 0.0f);
        m_st.submersion = saturate(waterAbove / (cfg.centreHeight * 2.0f));
        m_st.depth = 0.0f;
        m_st.underwater = false;
        m_st.panicking = false;
        m_st.breath = damp(m_st.breath, 1.0f, 1.0f / std::max(cfg.breathRecover, 0.1f) * 3.0f, dt);
        m_st.effort = saturate(cs.speed / 2.0f) * w;
        m_st.glide = damp(m_st.glide, 0.0f, 4.0f, dt);
        m_st.prone = m_prone;
        m_st.centreHeight = cfg.centreHeight;
        m_st.velocity = cs.velocity;
        m_st.speed = cs.speed;
        m_st.yaw = cs.yaw;
        m_pitch.updateCritical(0.0f, 2.0f, dt);
        m_roll.updateCritical(0.0f, 2.0f, dt);
        m_st.pitch = m_pitch.value;
        m_st.roll = m_roll.value;

        // Feet through water throw it about; standing still does not.
        if (m_fx && m_st.phase == SwimPhase::Wading) {
            const float splashy = saturate(cs.speed / 2.2f) * w;
            if (splashy > 0.05f) {
                m_fx->wake(Vec3(cs.pos.x, ws.height, cs.pos.z), cs.velocity, splashy * 0.7f, dt, m_wakePhase);
                m_enterSplash += dt * splashy * 3.5f;
                if (m_enterSplash > 1.0f) {
                    m_enterSplash = 0.0f;
                    m_fx->splash(Vec3(cs.pos.x, ws.height, cs.pos.z), 0.25f + splashy * 0.5f);
                }
            }
        }
        // Coming out of the water: let the next entry splash again.
        if (m_st.phase == SwimPhase::Dry) m_enterSplash = 0.0f;
        return;
    }

    // ---- swimming -----------------------------------------------------------
    if (!wasSwimming) {
        // Just left the bottom - or just hit the surface from the air.
        // The hop's leftover is the entry speed; walking in has none.
        m_st.centre = cs.pos + Vec3(0.0f, cfg.centreHeight, 0.0f);
        m_vy = body.liftVel();
        body.setLiftVel(0.0f);
        if (m_fx && m_st.centre.y>ws.height-.65f) {
            const float slam = saturate(std::fabs(m_vy) / 6.0f);
            m_fx->splash(Vec3(cs.pos.x, ws.height, cs.pos.z),
                         0.8f + cs.speed * 0.25f + slam);
        }
    }

    body.soak(1.0f);

    const bool hasInput = lengthXZ(in.moveDir) > 0.05f;
    const float effortTarget = hasInput ? (in.sprint ? 1.0f : 0.62f) : 0.16f;
    m_st.effort = damp(m_st.effort, effortTarget, 3.0f, dt);

    // A swimmer flattens out as they get going and stands up in the water to
    // tread. Everything about the pose follows from this one number.
    const float proneTarget = saturate(cs.speed / 0.75f) * 0.85f +
                              (in.dive ? 0.15f : 0.0f) + (hasInput ? 0.12f : 0.0f);
    m_prone = damp(m_prone, saturate(proneTarget), 3.5f, dt);

    // ---- breath -------------------------------------------------------------
    // Air is spent faster the harder the body works, and running out of it is
    // not a death timer - it takes the dive away from the player and goes up.
    if (m_st.underwater) {
        const float burn = (1.0f + m_st.effort * 1.8f) / std::max(cfg.breathHold, 1.0f);
        m_st.breath = saturate(m_st.breath - burn * dt);
    } else {
        m_st.breath = saturate(m_st.breath + dt / std::max(cfg.breathRecover, 0.1f));
    }
    m_st.panicking = m_st.breath < cfg.panicBreath;

    const bool wantUp = in.ascend || m_st.panicking;
    const bool wantDown = in.dive && !wantUp;
    // After a deliberate dive, scull at the depth reached when Ctrl was
    // released. Use still level, so a passing crest cannot trap a swimmer.
    if (wantUp || m_st.centre.y>m_water->level()-.58f) m_holdDepth=false;
    else if ((wantDown || !wasSwimming) && m_st.centre.y<m_water->level()-1.05f) {
        m_holdDepth=true;
        m_holdY=m_st.centre.y;
    }

    // The lungs are the ballast: you cannot stay under with a chest full of air,
    // and that is the honest reason a dive starts with an exhale.
    const float lungTarget = wantDown ? 0.18f : (m_st.underwater ? 0.55f : 1.0f);
    m_lungs = damp(m_lungs, lungTarget, wantDown ? 2.2f : 1.4f, dt);

    // ---- the vertical -------------------------------------------------------
    // Buoyancy against weight, and the water's drag on whatever is in it. The
    // only integration this module does: the controller owns the other two axes.
    const float dragArea = lerpf(cfg.dragAreaUp, cfg.dragArea, m_prone);
    const Vec3 vel(cs.velocity.x, m_vy, cs.velocity.z);
    const Vec3 acc = m_water->buoyancyAccel(m_st.centre, vel, cfg.mass, volume(),
                                            halfHeight(), dragArea);
    m_vy += acc.y * dt;

    // Kicks. A dive is a kick plus the exhale above; a surface kick is the same
    // thing pointed the other way and is what a swimmer does to get their head
    // out of a wave.
    if (wantDown) m_vy -= cfg.diveThrust * dt * (0.55f + 0.45f * m_st.effort);
    if (wantUp)   m_vy += cfg.kickThrust * dt * (m_st.panicking ? 1.5f : 1.0f);

    // Treading water. A body floats with its crown at the surface and its face
    // just under it - which is why floating without moving drowns you and why
    // treading water is WORK. So a swimmer who is not deliberately going down
    // is always kicking a little to hold their mouth in the air, and this small
    // controller is that kicking.
    const float headUpNow = lerpf(0.62f, 0.13f, m_prone);
    if (!wantDown && m_holdDepth) {
        const float trim=(m_holdY-m_st.centre.y)*9.f-5.f*m_vy;
        m_vy+=clampf(trim,-cfg.diveThrust,cfg.kickThrust)*dt;
        m_st.effort=std::max(m_st.effort,saturate(std::fabs(trim)*.09f));
    } else if (!wantDown) {
        const float err = (ws.height + 0.12f) - (m_st.centre.y + headUpNow);
        if (err > 0.0f) {
            const float kick = std::min(err * 16.0f, cfg.kickThrust * 1.4f);
            m_vy += kick * dt;
            m_st.effort = std::max(m_st.effort, saturate(err * 1.6f));
        }
    }
    m_vy = clampf(m_vy, -4.5f, 4.5f);

    m_st.centre.y += m_vy * dt;

    // Sweep a short footprint along the body. A prone swimmer clears
    // rocks with the chest and hips, an upright one with the feet.
    const Vec3 forward(std::sin(cs.yaw),0,std::cos(cs.yaw));
    const Vec3 feet=cs.pos-forward*(.71f*m_prone);
    const Vec3 head=cs.pos+forward*(.65f*m_prone);
    const float centreFloor=m_water->diveFloor(cs.pos.x,cs.pos.z);
    const float rearFloor=m_water->diveFloor(feet.x,feet.z);
    const float frontFloor=m_water->diveFloor(head.x,head.z);
    const float floorY=std::max({centreFloor+.39f,frontFloor+.35f,
                                 rearFloor+lerpf(cfg.centreHeight+.04f,.33f,m_prone)});
    const float clearance=std::max(0.f,m_st.centre.y-floorY);
    if (m_st.centre.y < floorY) {
        m_st.centre.y = floorY;
        if (m_vy < 0.0f) m_vy *= -0.15f;
    }
    // ... and a swimmer cannot leave the water upwards either.
    const float ceilY = ws.height + cfg.centreHeight * 0.55f;
    if (m_st.centre.y > ceilY) {
        m_st.centre.y = ceilY;
        if (m_vy > 0.0f) m_vy = 0.0f;
    }
    m_st.centre.x = cs.pos.x;
    m_st.centre.z = cs.pos.z;

    // The head rides above the centre when upright and just in front of it when
    // prone; which of the two decides whether there is air to breathe.
    const float headUp = headUpNow;
    m_st.depth = ws.height - (m_st.centre.y + headUp);
    // A few centimetres of wave washing over the face is not being under water:
    // without this margin every swell would count as a duck under and the
    // breath would drain at the surface.
    m_st.underwater = m_st.depth > 0.05f;
    m_st.phase = m_st.underwater ? SwimPhase::Under : SwimPhase::Surface;
    m_st.submersion = m_water->submergedFraction(m_st.centre, halfHeight());

    // ---- what the controller is allowed to do -------------------------------
    // Under water the body is streamlined and turns on its own axis, so it is
    // quicker than at the surface, where half of it is ploughing through waves.
    const float sink = saturate(m_st.depth / 1.2f);
    body.setMedium(cfg.swimSpeedScale * lerpf(1.0f, 1.25f, sink) *
                       lerpf(0.55f, 1.0f, m_st.effort),
                   cfg.swimAccelScale, cfg.swimTurnScale * lerpf(1.0f, 1.35f, sink));
    body.setFloating(true, m_st.centre.y - cfg.centreHeight);

    // Carried by the water itself: a current and the orbital swing of a swell
    // move a swimmer whether they are stroking or not.
    body.addImpulse(Vec3(ws.velocity.x, 0.0f, ws.velocity.z) * (dt * 0.9f));

    // ---- the stroke ---------------------------------------------------------
    // Distance, not a timer. Standing still in the water it ticks over slowly on
    // its own, which is the sculling of treading water.
    m_strokeDist += cs.speed * dt + dt * lerpf(0.75f, 0.0f, saturate(cs.speed)) * kStrokeLength;
    m_st.stroke = wrap01(m_strokeDist / kStrokeLength);
    m_st.strokeRate = (cs.speed + lerpf(0.75f, 0.0f, saturate(cs.speed)) * kStrokeLength) /
                      kStrokeLength;

    m_st.velocity = Vec3(cs.velocity.x, m_vy, cs.velocity.z);
    m_st.speed = cs.speed;
    m_st.yaw = cs.yaw;

    // Pitch: the body points where it is going. Vertical speed against forward
    // speed is an angle, and that is all a dive attitude is.
    float pitchTarget = std::atan2(clampf(m_vy, -3.0f, 3.0f), std::max(cs.speed, 0.85f));
    if (wantDown) pitchTarget = std::min(pitchTarget, -0.55f);
    // Ease out of the dive before the hands reach the floor.
    const float slope=std::atan2(frontFloor-rearFloor,1.36f)*m_prone;
    pitchTarget=lerpf(slope,pitchTarget,smoothstep01(clearance/.92f));
    pitchTarget = lerpf(pitchTarget * 0.35f, pitchTarget, m_prone);
    m_pitch.updateCritical(clampf(pitchTarget, -1.3f, 1.0f), 1.3f, dt);
    m_st.pitch = m_pitch.value;

    // Roll: a crawl rolls onto the pulling arm, and it rolls more the harder it
    // pulls. Treading water does not roll at all.
    const float rollTarget = std::sin(m_st.stroke * TWO_PI) * 0.55f * m_prone * m_st.effort;
    m_roll.updateCritical(rollTarget, 2.2f, dt);
    m_st.roll = m_roll.value;

    // Only streamline while coasting. Hovering upright needs both hands
    // sculling by the chest, even with the movement keys released.
    const float glideTarget = (m_st.underwater && !hasInput)
                            ? smoothstep01((m_prone-.23f)/.57f) : 0.f;
    m_st.glide = damp(m_st.glide, glideTarget, 1.6f, dt);
    m_st.prone = m_prone;
    m_st.centreHeight = cfg.centreHeight;

    // ---- what the water sees ------------------------------------------------
    if (m_fx) {
        if (m_st.underwater) {
            // Bubbles: the air being spent, so they come out of the exhale and
            // not out of a constant emitter.
            const float exhale = saturate((1.0f - m_lungs) * 1.2f + m_st.effort * 0.35f);
            m_fx->bubbles(m_st.centre + forward*(.56f*m_prone) + Vec3(0.0f, headUp, 0.0f),
                          Vec3(cs.velocity.x, 0.0f, cs.velocity.z), exhale * 0.9f, dt);
            if (clearance<1.f && (hasInput || wantDown)) {
                const float beat=std::sin(TWO_PI*3*m_st.stroke);
                const Vec3 side(forward.z,0,-forward.x);
                const Vec3 kick=Vec3(feet.x,m_st.centre.y-.64f*(1-m_prone),feet.z)
                                +side*(beat*.14f);
                const float power=(.28f+.72f*m_st.effort)*(.38f+.62f*beat*beat);
                m_fx->stirSand(kick,m_st.velocity,power,dt,m_sandCredit);
            }
        } else {
            // The torso leaves the wake. Hand entries come from the solved pose.
            m_fx->wake(Vec3(cs.pos.x, ws.height, cs.pos.z), cs.velocity,
                       0.25f + m_st.effort * 0.85f, dt, m_wakePhase);
        }
        // One burst as the head comes up, independent of render frequency.
        if (wasUnder && !m_st.underwater && m_vy > 0.9f)
            m_fx->splash(Vec3(cs.pos.x, ws.height, cs.pos.z), m_vy * 0.35f);
    }
}

// Sample both world-space hand paths against the same moving surface as
// the torso. Each hand must clear the water before it can throw spray again.
void Swimmer::handContacts(float dt, const Vec3& left, const Vec3& right) {
    if (!m_fx || !m_water || !swimming() || dt <= 0.f) return;
    for (int i=0; i<2; ++i) {
        HandContact& h = m_hand[i];
        const Vec3& p = i ? right : left;
        const float above = p.y - m_water->heightAt(p.x,p.z);
        if (h.armed && above <= 0.f) {
            h.armed = false;
            const float travel = h.clearance - above;
            const float speed = travel/dt;
            if (speed > .15f && lengthSq(p-h.prev) < 1.f) {
                const Vec3 at = lerp(h.prev,p,saturate(h.clearance/std::max(travel,.0001f)));
                m_fx->splash(at, (.12f+.65f*saturate(speed/3.8f))*(.55f+.45f*m_st.effort));
            }
        }
        if (above > .035f) h.armed = true;
        h.prev = p;
        h.clearance = above;
    }
}

} // namespace pm
