// =============================================================================
//  Collapse.cpp - see Collapse.h.
//
//  Signs, on this rig: rotX(+) leans a trunk forward and takes a hanging limb
//  back; the hip flexes with rotX(-), the knee with rotX(+), the elbow with
//  rotX(-). rotZ(-) lifts the left arm out to its side, rotZ(+) the right.
// =============================================================================
#include "Collapse.h"
#include "Probe.h"
#include "HitReact.h"
#include "../phys/Static.h"
#include <algorithm>
#include <cmath>

namespace pm {

namespace {

inline float ease(float t) { t = saturate(t); return t * t * (3.0f - 2.0f * t); }
inline Vec3 flat(const Vec3& v) { return Vec3(v.x, 0.0f, v.z); }

// When each joint's muscle gives out, as a share of the fade, and over how
// much of it. The joint above the part, as everywhere.
struct Fade { float at, over; };
Fade fadeOf(Part p) {
    switch (p) {
    case Part::Belly:     return { 0.42f, 0.55f };
    case Part::Chest:     return { 0.46f, 0.55f };
    case Part::Head:      return { 0.60f, 0.50f };
    case Part::UpperArmL: case Part::UpperArmR: return { 0.62f, 0.42f };
    case Part::ForearmL:  case Part::ForearmR:  return { 0.66f, 0.42f };
    case Part::HandL:     case Part::HandR:     return { 0.70f, 0.40f };
    case Part::ThighL:    case Part::ThighR:    return { 0.22f, 0.62f };
    case Part::ShinL:     case Part::ShinR:     return { 0.12f, 0.62f };
    case Part::FootL:     case Part::FootR:     return { 0.18f, 0.60f };
    default:              return { 0.3f, 0.6f };
    }
}

} // namespace

float Collapse::rnd01() {
    m_rng = m_rng * 1664525u + 1013904223u;
    return (float)((m_rng >> 8) & 0xFFFFFF) / 16777216.0f;
}

void Collapse::init(const HumanRig& rig, const Physique& phys, uint32_t seed) {
    m_rig = &rig;
    m_phys = phys;
    m_k = rig.scale;
    m_rng = seed * 2654435761u + 0x51ED270Bu;
    for (int i = 0; i < 4; ++i) rnd01();
    m_from.init(rig.skel);
    m_want.init(rig.skel);
}

// Sixteen world rotations as a pose of the whole rig.
void Collapse::poseOf(const Quat given[kPartCount], Pose& out) const {
    const Skeleton& sk = m_rig->skel;
    Quat rot[kPartCount];
    for (int p = 0; p < kPartCount; ++p) rot[p] = given[p];
    for (int i = 0; i < 2; ++i) {
        // A slack elbow gives a few degrees the wrong way, and an elbow bent
        // the wrong way is how the body recognises an arm posed by the two
        // bone solver, which it then reads half a turn round. Straight, then.
        const int up = (int)sided(Part::UpperArmL, i), lo = (int)sided(Part::ForearmL, i);
        const Quat rel = conjugate(rot[up]) * rot[lo];
        const float flex = -2.0f * std::atan2(rel.w < 0.0f ? -rel.x : rel.x, std::fabs(rel.w));
        if (flex < 0.04f) rot[lo] = rot[up] * Quat::rotX(-0.05f);
    }
    std::vector<Quat>& w = out.worldRot;
    int partOfBone[256];
    for (int i = 0; i < 256; ++i) partOfBone[i] = -1;
    for (int p = 0; p < kPartCount; ++p) partOfBone[partBone(*m_rig, (Part)p)] = p;
    for (size_t b = 0; b < sk.bones.size(); ++b) {
        const int par = sk.bones[b].parent;
        const Quat up = par >= 0 ? w[(size_t)par] : Quat::identity();
        const int p = b < 256 ? partOfBone[b] : -1;
        if (p < 0) out.localRot[b] = Quat::identity();
        w[b] = p >= 0 ? rot[p] : up;
        out.localRot[b] = normalize(conjugate(up) * w[b]);
    }
}

// Every limb let down onto the ground from wherever it was left standing: an
// arm in the air to the side it leans to, a raised knee outwards. Asked for
// from where the limb is at the moment, so it is a pull and not a place.
void Collapse::layPose(const BodySense& s, Pose& out) const {
    Quat rot[kPartCount];
    for (int p = 0; p < kPartCount; ++p) rot[p] = s.part[p].rot;
    const Quat chest = s.at(Part::Chest).rot, hips = s.at(Part::Pelvis).rot;
    for (int p = (int)Part::UpperArmL; p <= (int)Part::ShinR; ++p) {
        if (p == (int)Part::HandL || p == (int)Part::HandR) continue;
        const bool leg = p >= (int)Part::ThighL;
        const Vec3 d = rotate(rot[p], Vec3(0, -1, 0));
        const float side = (float)sideOf((Part)p);
        const Vec3 out1 = flat(rotate(leg ? hips : chest, Vec3(side, 0, leg ? 0.0f : -0.3f)));
        const Vec3 along = flat(d) + normalizeSafe(out1, Vec3()) * (std::fabs(d.y) * (leg ? 0.7f : 0.5f));
        // From a shoulder that is still up an arm hangs; only what is near the
        // ground lies on it.
        const float high = leg ? 0.0f : saturate((s.part[p].pos.y - s.groundY - 0.22f * m_k) / (0.25f * m_k));
        const Vec3 to = normalizeSafe(normalizeSafe(along, Vec3(side, 0, 0)) * (1.0f - 0.85f * high) - Vec3(0, 0.06f + 0.9f * high, 0), d);
        Vec3 ax = cross(d, to);
        const float sn = length(ax), an = std::atan2(sn, dot(d, to));
        if (sn > 1.0e-4f) rot[p] = Quat::axisAngle(ax * (1.0f / sn), std::min(an, 0.9f)) * rot[p];
    }
    // Hands and feet go with what they hang from.
    for (int p : { (int)Part::HandL, (int)Part::HandR, (int)Part::FootL, (int)Part::FootR })
        rot[p] = rot[p - 2] * conjugate(s.part[p - 2].rot) * rot[p];
    poseOf(rot, out);
}

// ---------------------------------------------------------------------------
//  Poses
// ---------------------------------------------------------------------------
// On the way down with nothing to lean on: from standing (0) to a heap on the
// knees (1).
void Collapse::standingPose(Pose& p, float sink) const {
    const HumanRig& r = *m_rig;
    const float s = sink, fwd = dot(m_way, rotate(Quat::rotY(m_yaw), Vec3(0, 0, 1)));
    const float side = dot(m_way, rotate(Quat::rotY(m_yaw), Vec3(1, 0, 0)));
    const float fold = 0.10f + s * (fwd > -0.3f ? 0.62f : 0.40f);
    p.localRot[(size_t)r.spine1] = Quat::rotZ(-side * 0.22f * s) * Quat::rotX(fold * 0.40f);
    p.localRot[(size_t)r.spine2] = Quat::rotZ(-side * 0.16f * s) * Quat::rotX(fold * 0.35f);
    p.localRot[(size_t)r.chest]  = Quat::rotY(m_side * 0.10f * s) * Quat::rotX(fold * 0.25f);
    p.localRot[(size_t)r.neck]   = Quat::rotX(0.12f + 0.25f * s);
    p.localRot[(size_t)r.head]   = Quat::rotZ(-m_side * 0.10f * s) * Quat::rotX(0.08f + 0.20f * s);
    for (int i = 0; i < 2; ++i) {
        const float sg = i ? 1.0f : -1.0f;
        const float lead = sg == m_side ? 1.0f : 0.72f;     // one knee goes before the other
        const float hip = (0.12f + 1.05f * s) * lead, knee = (0.24f + 1.95f * s) * lead;
        p.localRot[(size_t)r.thigh[i]] = Quat::rotZ(sg * 0.10f * s) * Quat::rotX(-hip);
        p.localRot[(size_t)r.calf[i]]  = Quat::rotX(knee);
        p.localRot[(size_t)r.foot[i]]  = Quat::rotX(-(knee - hip) * 0.55f);
        // Arms hang and swing a little forward of a folding trunk.
        p.localRot[(size_t)r.upperarm[i]] = Quat::rotZ(sg * (0.14f + 0.10f * s)) * Quat::rotX(-0.15f - 0.30f * s);
        p.localRot[(size_t)r.lowerarm[i]] = Quat::rotX(-0.35f - 0.25f * s);
    }
}

// Down a wall: the back stays on it, the feet walk out, the knees come up.
void Collapse::sittingPose(Pose& p, float sink) const {
    const HumanRig& r = *m_rig;
    const float s = sink;
    p.localRot[(size_t)r.spine1] = Quat::rotX(0.05f + 0.06f * s);
    p.localRot[(size_t)r.spine2] = Quat::rotX(0.04f + 0.06f * s);
    p.localRot[(size_t)r.chest]  = Quat::rotX(0.05f + 0.04f * s);
    p.localRot[(size_t)r.neck]   = Quat::rotX(0.10f + 0.34f * s);
    p.localRot[(size_t)r.head]   = Quat::rotZ(-m_side * 0.18f * s) * Quat::rotX(0.08f + 0.26f * s);
    for (int i = 0; i < 2; ++i) {
        const float sg = i ? 1.0f : -1.0f;
        const bool longLeg = sg == m_side;
        // In the middle of the slide the knees are high; sat down, one leg has
        // gone out along the ground.
        const float hip = 0.20f + 1.35f * s;
        const float knee = longLeg ? 0.25f + 2.6f * s * (1.0f - 0.80f * s) : 0.25f + 1.55f * s;
        p.localRot[(size_t)r.thigh[i]] = Quat::rotZ(sg * 0.16f * s) * Quat::rotX(-hip);
        p.localRot[(size_t)r.calf[i]]  = Quat::rotX(knee);
        p.localRot[(size_t)r.foot[i]]  = Quat::rotX(-0.10f);
        p.localRot[(size_t)r.upperarm[i]] = Quat::rotZ(sg * 0.16f) * Quat::rotX(0.10f - 0.25f * s);
        p.localRot[(size_t)r.lowerarm[i]] = Quat::rotX(-0.35f - 0.20f * s);
    }
}

// What a joint goes to when nobody holds it: half way, not straight.
void Collapse::lyingPose(Pose& p) const {
    const HumanRig& r = *m_rig;
    const float c = m_curl;
    p.localRot[(size_t)r.spine1] = Quat::rotX(0.06f + 0.10f * c);
    p.localRot[(size_t)r.spine2] = Quat::rotX(0.05f + 0.08f * c);
    p.localRot[(size_t)r.chest]  = Quat::rotX(0.04f);
    p.localRot[(size_t)r.neck]   = Quat::rotX(0.06f);
    p.localRot[(size_t)r.head]   = Quat::rotY(m_side * 0.35f) * Quat::rotX(0.04f);
    for (int i = 0; i < 2; ++i) {
        const float sg = i ? 1.0f : -1.0f, more = sg == m_side ? 1.0f : 0.45f;
        p.localRot[(size_t)r.thigh[i]] = Quat::rotZ(sg * (0.16f + 0.14f * more)) * Quat::rotX(-(0.05f + 0.26f * c * more));
        p.localRot[(size_t)r.calf[i]]  = Quat::rotX(0.12f + 0.50f * c * more);
        p.localRot[(size_t)r.foot[i]]  = Quat::rotX(0.30f);
        p.localRot[(size_t)r.upperarm[i]] = Quat::rotZ(sg * (0.35f + 0.25f * more)) * Quat::rotX(-0.10f);
        p.localRot[(size_t)r.lowerarm[i]] = Quat::rotX(-(0.40f + 0.45f * more));
        p.localRot[(size_t)r.hand[i]]  = Quat::rotX(-0.15f);
    }
}

// ---------------------------------------------------------------------------
void Collapse::probeWall(const BodySense& s) {
    m_wall = false;
    if (!s.world) return;
    const Vec3 back = normalizeSafe(flat(s.fwd) * -1.0f, Vec3(0, 0, -1));
    const Vec3 chest = s.at(Part::Chest).pos, hip = s.at(Part::Pelvis).pos;
    const float reach = (cfg.wallReach + 0.12f) * m_k;
    SurfaceHit hi, lo;
    if (!probeWorld(*s.world, chest, chest + back * reach, hi) || std::fabs(hi.normal.y) > 0.35f) return;
    if (!probeWorld(*s.world, hip, hip + back * reach, lo) || std::fabs(lo.normal.y) > 0.35f) return;
    m_wallN = normalizeSafe(flat(hi.normal), back * -1.0f);
    if (dot(m_wallN, back) > -0.55f) return;                // more along it than against it
    m_wallAt = hi.point;
    m_wall = true;
}

void Collapse::begin(const BodySense& s, const BodyEvent& why) {
    m_t = m_downT = m_wakeT = m_freeT = 0.0f;
    m_down = m_spent = m_settled = false;
    m_markT = 1.0e3f;
    m_sink = 0.0f;
    m_hangT = 0.02f + 0.09f * rnd01();
    m_side = rnd01() < 0.5f ? -1.0f : 1.0f;
    m_curl = 0.25f + 0.75f * rnd01();
    m_yaw = s.yaw;

    const float E = why.energy;
    if (why.kind == BodyEventKind::Faint) m_kind = CollapseKind::Faint;
    else if (why.part == Part::Head && (why.kind == BodyEventKind::Bullet || why.kind == BodyEventKind::Death)) m_kind = CollapseKind::Sudden;
    else if (why.part == Part::Chest && E > cfg.suddenEnergy) m_kind = CollapseKind::Sudden;
    else m_kind = !s.alive || s.conscious ? CollapseKind::Fading : CollapseKind::Faint;

    // Somebody small and somebody with little left goes sooner.
    m_fade = lerpf(cfg.fadeMin, cfg.fadeMax, rnd01()) * lerpf(1.10f, 0.80f, saturate(E / 2000.0f));
    if (m_kind == CollapseKind::Faint) m_fade *= 0.85f;
    m_try = 0.34f + 0.16f * rnd01();
    m_tryBy = 0.35f + 0.35f * rnd01();

    // Standing, and slow enough for the legs to have a say?
    const float speed = length(flat(s.comVel));
    m_standing = s.feetDown > 0 && s.comAbove > 0.62f * 0.95f * m_k && s.up.y > 0.70f && speed < 2.6f;
    // Dead and thrown already: nothing to stay up for, or he comes down a plank.
    if (!m_standing && !s.alive) m_fade *= 0.4f;

    // Which way: with what they had, else with what hit them, else as it falls.
    const Quat q = Quat::rotY(s.yaw);
    const Vec3 f = rotate(q, Vec3(0, 0, 1)), r = rotate(q, Vec3(1, 0, 0));
    const float roll = rnd01();
    Vec3 any = roll < 0.48f ? f + r * (m_side * 0.35f)
             : roll < 0.74f ? r * m_side + f * 0.25f
                            : f * -1.0f + r * (m_side * 0.35f);
    Vec3 way = normalizeSafe(any, f) * 0.55f + flat(s.comVel) * 1.1f;
    if (lengthSq(why.impulse) > 1.0f) way += normalizeSafe(flat(why.impulse), Vec3()) * 0.35f;
    m_way = normalizeSafe(way, f);

    probeWall(s);
    if (speed > 1.2f && dot(flat(s.comVel), m_wallN) > 0.0f) m_wall = false;     // walking away from it
    for (int p = 0; p < kPartCount; ++p) m_str[p] = 1.0f;
    Quat rot[kPartCount];
    for (int p = 0; p < kPartCount; ++p) rot[p] = s.part[p].rot;
    poseOf(rot, m_from);
    m_set = false;
    m_hold = cfg.setStrength;
}

BodyMode Collapse::update(const BodySense& s, float dt, BodyGoal& goal) {
    if (!m_rig) return BodyMode::Limp;
    m_t += dt;
    const HumanRig& rig = *m_rig;

    // ---- is it down? -------------------------------------------------------
    const bool trunk = s.at(Part::Pelvis).touching || s.at(Part::Belly).touching || s.at(Part::Chest).touching;
    const float low = s.at(Part::Pelvis).pos.y - s.groundY;
    if (m_down || (trunk && (low < (m_wall ? 0.22f : 0.42f) * m_k || s.up.y < 0.35f))) m_downT += dt;
    else m_downT = 0.0f;
    if (m_downT > 0.03f) m_down = true;
    // Folded up over their own legs, touching nothing with the trunk: as far
    // down as they are going.
    const bool done = low < 0.42f * m_k || m_t > (m_kind == CollapseKind::Sudden ? 0.4f : m_fade);
    m_freeT = done && length(s.comVel) < 0.35f ? m_freeT + dt : 0.0f;
    if (m_freeT > 0.30f) m_down = true;

    // ---- coming round ------------------------------------------------------
    if (s.alive && s.conscious && m_kind == CollapseKind::Faint && m_t > 0.4f) {
        if (m_wakeT <= 0.0f) {
            Quat rot[kPartCount];
            for (int p = 0; p < kPartCount; ++p) rot[p] = s.part[p].rot;
            poseOf(rot, m_want);
        }
        m_wakeT += dt;
        goal.pose.localRot = m_want.localRot;
        goal.pose.localRot[(size_t)rig.root] = goal.pose.localRot[(size_t)rig.pelvis] = Quat::identity();
        const float w = ease(m_wakeT / cfg.wakeTime) * cfg.wakeStrength;
        for (int p = 0; p < kPartCount; ++p) goal.strength[p] = m_str[p] = std::max(m_str[p] - dt, w);
        // The body stays as it lies; the head comes up off the ground first.
        // Whoever gets them up decides the rest.
        const Vec3 upIn = rotate(conjugate(s.at(Part::Chest).rot), Vec3(0, 1, 0));
        const Vec3 ax = cross(Vec3(0, 1, 0), upIn);
        if (lengthSq(ax) > 1.0e-4f)
            goal.pose.localRot[(size_t)rig.neck] = Quat::axisAngle(normalize(ax), 0.75f * w) * m_want.localRot[(size_t)rig.neck];
        m_str[(int)Part::Head] = goal.strength[(int)Part::Head] = std::min(1.0f, w * 1.6f);
        goal.stiffness = 0.6f;
        goal.aid = 0.002f;               // nothing to lean on: it only says somebody is awake
        return m_wakeT >= cfg.wakeTime ? BodyMode::Lie : BodyMode::Limp;
    }
    m_wakeT = 0.0f;

    // ---- how much each muscle has left -------------------------------------
    const float u = m_t / m_fade;
    const bool sudden = m_kind == CollapseKind::Sudden;
    // The one try: for a moment the legs take the weight again.
    const float tryNow = sudden || !m_standing || m_down ? 0.0f
        : m_tryBy * ease((u - m_try) / 0.10f) * (1.0f - ease((u - m_try - 0.17f) / 0.12f));
    for (int p = 0; p < kPartCount; ++p) {
        float v;
        if (sudden) {
            // All at once, but no two people come apart the same way: one leg
            // is a moment ahead of the other, and so is one side of the back.
            const bool leg = p >= (int)Part::ThighL;
            const float late = leg && sideOf((Part)p) * m_side < 0.0f ? m_hangT : 0.0f;
            v = 1.0f - ease((m_t - 0.01f - late) / (leg ? 0.05f : 0.09f));
        } else {
            const Fade f = fadeOf((Part)p);
            v = 1.0f - ease((u - f.at) / f.over);
            if (p >= (int)Part::ThighL) v = std::max(v * 0.85f, tryNow);
            // Fainting takes the neck and the arms along with the knees.
            if (m_kind == CollapseKind::Faint && p >= (int)Part::Head && p < (int)Part::ThighL)
                v = std::min(v, 1.0f - ease((u - 0.18f) / 0.5f));
        }
        // Down a wall the back is the last to let go: it slides, it does not
        // fold over the knees.
        if (m_wall && m_standing && !m_down && !sudden && p != (int)Part::Head &&
            (p <= (int)Part::Head || p == (int)Part::ThighL || p == (int)Part::ThighR))
            v = std::max(v, p <= (int)Part::Head ? 0.55f : 0.40f * (1.0f - ease((u - 0.55f) / 0.30f)));
        // Once the trunk is on the ground there is nothing to hold up.
        if (m_down) {
            v *= 1.0f - ease(m_downT / 0.45f);
            // Then what stands up is let down, and at the end the body keeps
            // the shape it has: a slack joint alone would creep for minutes.
            const bool limb = p >= (int)Part::UpperArmL;
            const float lay = ease((m_downT - 0.15f) / 0.30f);
            const bool seat = m_wall && (!limb || p == (int)Part::ThighL || p == (int)Part::ThighR);
            if (seat && m_downT < cfg.layTime) v = std::max(v, limb ? 0.30f * lay : lerpf(0.60f, 0.35f, ease((m_downT - 0.4f) / 0.4f)));
            else if (m_downT < cfg.layTime) v = std::max(v, (limb ? 0.17f : 0.02f) * lay);
            else v = m_wall && !limb ? std::max(0.24f, m_hold) : m_hold;
        }
        m_str[p] = std::min(m_str[p] + dt * 4.0f, v);
    }
    const float legs = std::max(m_str[(int)Part::ShinL], m_str[(int)Part::ShinR]);
    const float arms = std::max(m_str[(int)Part::UpperArmL], m_str[(int)Part::UpperArmR]);

    // ---- the pose ----------------------------------------------------------
    if (m_standing && !m_down) {
        // Sinking follows what the legs still hold, and never goes back up more
        // than the try gives it.
        const float want = m_wall ? ease((u - 0.10f) / 0.85f)
                                  : std::max(ease((u - 0.12f) / 0.72f) - tryNow * 0.45f, 0.0f);
        m_sink = want > m_sink ? std::min(want, m_sink + dt * 2.6f) : std::max(want, m_sink - dt * 1.2f);
        if (m_wall) sittingPose(m_want, m_sink); else standingPose(m_want, m_sink);
    } else if (!m_down) {
        lyingPose(m_want);
    } else if (!m_set) {
        layPose(s, m_want);
        if (m_wall) {
            // The back stays on it; the head and the arms do as they like.
            sittingPose(m_from, 1.0f);
            // The hips open against the thighs: that is what keeps a seat upright.
            for (int b : { rig.spine1, rig.spine2, rig.chest, rig.neck, rig.head, rig.thigh[0], rig.thigh[1] }) m_want.localRot[(size_t)b] = m_from.localRot[(size_t)b];
        }
        if (m_downT >= cfg.layTime) {
            // Here and like this.
            Quat rot[kPartCount];
            for (int p = 0; p < kPartCount; ++p) rot[p] = s.part[p].rot;
            poseOf(rot, m_want);
            m_set = true;
            m_hold = cfg.setStrength;
        }
    }
    // Somebody ran into it, or the step it lay on let it go: slack again, and
    // it finds a new shape.
    if (m_set && (length(s.comVel) > 0.45f || length(s.at(Part::Chest).vel) > 0.9f)) { m_set = false; m_downT = 0.15f; }
    const float in = m_down ? 1.0f : ease(m_t / 0.22f);
    for (size_t b = 0; b < m_want.localRot.size(); ++b)
        goal.pose.localRot[b] = slerp(m_from.localRot[b], m_want.localRot[b], in);
    goal.pose.localRot[(size_t)rig.root] = Quat::identity();
    goal.pose.localRot[(size_t)rig.pelvis] = Quat::identity();
    for (int p = 0; p < kPartCount; ++p) goal.strength[p] = m_str[p];
    goal.stiffness = m_set ? 1.0f : sudden || m_down ? 0.5f : 0.85f;

    // ---- the helping hand: only what the legs would have given -------------
    if (m_standing && !m_down && !sudden) {
        goal.aidYaw = m_yaw;
        if (m_wall) {
            // Leaning back until it is there, then down along it.
            // The seat ends a hand's breadth out from it, so that the back
            // leans on it and not over the knees.
            const float gap = dot(s.at(Part::Chest).pos - m_wallAt, m_wallN) - 0.13f * m_k;
            const float seat = dot(s.at(Part::Pelvis).pos - m_wallAt, m_wallN) - (0.13f + 0.13f * m_sink) * m_k;
            goal.aid = cfg.aid * lerpf(1.0f, 0.45f, m_sink);
            goal.aidVel = m_wallN * -clampf(lerpf(gap, seat, ease(m_sink * 2.0f)) * 3.0f + 0.05f, -0.6f, 0.7f);
            goal.aidYaw = std::atan2(m_wallN.x, m_wallN.z);
            goal.pose.localRot[(size_t)rig.pelvis] = Quat::rotX(-0.45f * m_sink);
        } else {
            goal.aid = cfg.aid * std::max(legs, 0.0f);
            goal.aidVel = m_way * (0.10f + 0.75f * m_sink);
            const float fwd = dot(m_way, rotate(Quat::rotY(m_yaw), Vec3(0, 0, 1)));
            const float side = dot(m_way, rotate(Quat::rotY(m_yaw), Vec3(1, 0, 0)));
            goal.pose.localRot[(size_t)rig.pelvis] = Quat::rotZ(-side * 0.35f * m_sink) * Quat::rotX(fwd * 0.30f * m_sink);
        }
        // Hips at the height the bent legs have them.
        const float stand = rig.skel.bindWorldPos[(size_t)rig.pelvis].y;
        const float sat = m_wall ? 0.11f * m_k : 0.42f * m_k;
        goal.pose.localPos[(size_t)rig.pelvis].y = rig.skel.bones[(size_t)rig.pelvis].bindLocalPos.y - (stand - sat) * m_sink;
    }

    if (m_wall && m_down && m_downT < 0.9f) {
        // The seat tips back until the shoulders are on the wall.
        goal.aid = 0.30f * (1.0f - ease((m_downT - 0.5f) / 0.4f));
        goal.aidYaw = std::atan2(m_wallN.x, m_wallN.z);
        goal.aidVel = m_wallN * 0.12f;
        goal.pose.localRot[(size_t)rig.pelvis] = Quat::rotX(-0.45f);
        goal.pose.localPos[(size_t)rig.pelvis].y = 0.05f;
    }

    // ---- hands to the wound while there is anything in the arms ------------
    if (m_hits && !sudden && m_kind != CollapseKind::Faint && arms > 0.05f)
        m_hits->dress(s, goal, ease(arms * 1.6f) * ease((m_t - 0.08f) / 0.40f));

    // ---- propped on knees and forehead -------------------------------------
    // Nobody balances like that with nothing holding them: over it goes, to
    // the side it already leans to.
    if (m_down && !m_wall && m_downT < 2.2f) {
        const float up = saturate((low - 0.24f * m_k) / (0.10f * m_k));
        if (up > 0.0f) {
            const Vec3 along = normalizeSafe(flat(s.at(Part::Chest).pos - s.at(Part::Pelvis).pos), rotate(Quat::rotY(s.yaw), Vec3(0, 0, 1)));
            const Vec3 across(along.z, 0.0f, -along.x);
            const float to = dot(s.comVel, across) > 0.05f ? 1.0f : dot(s.comVel, across) < -0.05f ? -1.0f : m_side;
            // The pelvis alone is asked to roll; the height it is asked for is
            // below where it is, so nothing is lifted.
            goal.aid = std::max(goal.aid, 0.10f * up);
            goal.aidVel = across * (to * 0.8f);
            goal.aidYaw = 0.0f;
            goal.pose.localPos[(size_t)rig.pelvis].y = 0.05f;
            goal.pose.localRot[(size_t)rig.pelvis] = Quat::axisAngle(along, -to * 0.9f) * s.at(Part::Pelvis).rot;
        }
    }

    m_spent = m_set;
    if (m_set) {
        for (int l = 0; l < kLimbCount; ++l) goal.reach[l].weight = 0.0f;
        goal.aid = 0.0f;
    }
    // ---- has it really stopped? --------------------------------------------
    m_markT += dt;
    if (!m_spent) {
        m_settled = false;
        m_markT = 1.0e3f;                   // the clock starts when the muscles are done
    } else if (m_markT > cfg.stillTime) {
        float moved = 0.0f, turned = 0.0f;
        for (int p = 0; p < kPartCount; ++p) {
            moved = std::max(moved, length(s.part[p].pos - m_markX[p]));
            const Quat d = conjugate(m_markQ[p]) * s.part[p].rot;
            turned = std::max(turned, 2.0f * std::acos(clampf(std::fabs(d.w), 0.0f, 1.0f)));
            m_markX[p] = s.part[p].pos;
            m_markQ[p] = s.part[p].rot;
        }
        // The longer they have lain, the less a last centimetre matters.
        const float lax = 1.0f + 2.5f * saturate((m_downT - 1.6f) / 1.2f);
        m_settled = m_markT < 100.0f && moved < cfg.stillMove * m_k * lax && turned < cfg.stillTurn * lax;
        // Something is heavier than what holds it: an arm in the air whose
        // muscle gives all it may swings on it like on a spring with no
        // friction. A little more each time, and never a new target: a target
        // that follows the body lets it creep for ever.
        if (!m_settled && m_markT < 100.0f) m_hold = std::min(m_hold + 0.12f, 0.60f);
        m_markT = 0.0f;
    }
    return BodyMode::Limp;
}

} // namespace pm
