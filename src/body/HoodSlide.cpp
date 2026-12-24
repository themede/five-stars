#include "HoodSlide.h"
#include <algorithm>
#include <cmath>

namespace pm {

using namespace acro;

static constexpr float D = PI / 180.0f;
static constexpr float kG = 9.81f;

const char* hoodStageName(HoodStage s) {
    switch (s) {
    case HoodStage::Run:    return "run";
    case HoodStage::Flight: return "flight";
    case HoodStage::Slide:  return "slide";
    case HoodStage::Off:    return "off";
    case HoodStage::Land:   return "land";
    default:                return "none";
    }
}

BonnetOffer findBonnet(const Vec3& feet, const Vec3& vel, float groundY, const HumanRig& rig,
                       const Bonnet& b, const AcroWorld& w, const HoodConfig& cfg) {
    BonnetOffer o;
    const float k = rig.legScale, H = rig.height;
    o.height = b.top() - groundY;
    o.ground = groundY;
    if (o.height < cfg.minHeight * H || o.height > cfg.maxHeight * H) return o;
    if (lengthXZ(b.vel) > cfg.carSpeed) return o;
    Vec3 dir = Vec3(vel.x, 0, vel.z);
    const float speed = length(dir);
    if (speed < cfg.minSpeed) return o;
    dir = dir * (1.0f / speed);
    const Vec3 ax = yawRight(b.yaw), az = yawFwd(b.yaw);
    const float across = dot(dir, ax);
    if (std::fabs(across) < cfg.minAlign) return o;
    // The way through the box, cut out by its four sides - the box where it
    // will be when the hip comes down on it, not where it is.
    const float dx = across, dz = dot(dir, az);
    float t0 = 1.0f, t1 = 1.0f, pz = 0.0f;
    auto cut = [&](float p, float d, float h) {
        if (std::fabs(d) < 1.0e-4f) { if (std::fabs(p) > h) t0 = 1.0e9f; return; }
        const float a = (-h - p) / d, c = (h - p) / d;
        t0 = std::max(t0, std::min(a, c));
        t1 = std::min(t1, std::max(a, c));
    };
    for (int pass = 0; pass < 3; ++pass) {
        const Vec3 rel = feet - b.centre - b.vel * (clampf(t0 + 0.30f * k, 0.0f, 3.0f) / speed);
        pz = dot(rel, az);
        t0 = -1.0e9f; t1 = 1.0e9f;
        cut(dot(rel, ax), dx, b.half.x);
        cut(pz, dz, b.half.z);
    }
    if (t1 - t0 < 0.60f || t1 - t0 > cfg.maxAcross) return o;
    // The hips and the hand need metal under them all the way across.
    const float mid = pz + dz * 0.5f * (t0 + t1);
    if (std::fabs(mid) > b.half.z - 0.15f * k) return o;
    // Far enough off to get the legs up, near enough to reach it.
    if (t0 < 0.62f * k || t0 > 1.05f * k + 0.24f * speed) return o;
    // Room to land.
    const Vec3 land = feet + dir * (t1 + 0.9f * k);
    if (w.floorAt(land.x, land.z, groundY + 0.4f) < groundY - 0.6f) return o;
    const Vec3 edge = feet + dir * (t1 + 0.02f);
    if (w.wallAhead(Vec3(edge.x, groundY, edge.z), dir, groundY + 0.45f, groundY + 0.9f * H, 1.1f * k) < 1.0f * k) return o;
    o.ok = true;
    o.dir = dir;
    o.enter = t0;
    o.leave = t1;
    return o;
}

void HoodSlide::init(const HumanRig* rig, const Physique& phys) {
    m_rig = rig;
    m_phys = phys;
    m_k = rig->legScale;
    m_shape.build(*rig);
    m_from.init(rig->skel);
    m_work.init(rig->skel);
    Pose p;
    p.init(rig->skel);
    p.computeWorld(rig->skel);
    m_hipUp = p.worldPos[(size_t)rig->pelvis].y;
    m_ankle = p.worldPos[(size_t)rig->foot[0]].y;
    m_ball = std::max(p.worldPos[(size_t)rig->toe[0]].z - p.worldPos[(size_t)rig->foot[0]].z, 0.08f * rig->footScale);
    reset();
}

void HoodSlide::reset() {
    m_stage = HoodStage::None;
    m_end = HoodEnd::None;
    m_finished = false;
}

float HoodSlide::speedAt(float t) const {
    for (int i = 0; i < kEvents - 1; ++i)
        if (t < m_T[i + 1]) return lerpf(m_V[i], m_V[i + 1], invlerp(m_T[i], m_T[i + 1], t));
    return m_V[kEvents - 1];
}
float HoodSlide::along(float t) const {
    float s = m_s0;
    for (int i = 0; i < kEvents - 1; ++i) {
        if (t <= m_T[i]) break;
        const float e = std::min(t, m_T[i + 1]), h = m_T[i + 1] - m_T[i];
        if (h <= 0.0f) continue;
        s += 0.5f * (m_V[i] + lerpf(m_V[i], m_V[i + 1], (e - m_T[i]) / h)) * (e - m_T[i]);
    }
    return s + std::max(t - m_T[kEvents - 1], 0.0f) * m_V[kEvents - 1];
}

Vec3 HoodSlide::frameAt(float s, float y) const { return m_org + m_o.dir * s + Vec3(0, y, 0); }

// ---------------------------------------------------------------------------
//  The body at time t with the hips at the origin of the way: trunk back and
//  over to the hand's side, legs first.
// ---------------------------------------------------------------------------
void HoodSlide::shapeAt(float t, float lie, Pose& p) const {
    const HumanRig& r = *m_rig;
    //                        start    off      on       half     leave    foot     up
    static const float pitch[7] = {  9,      -2,     -32,     -44,     -30,       8,       8 };
    static const float roll[7]  = {  0,       3,      15,      20,      12,       2,       0 };
    static const float turn[7]  = {  0,       8,      22,      26,      18,       6,       0 };
    static const float curl[7]  = {  4,       8,      12,      12,      14,      12,       6 };
    static const float look[7]  = {  0,       2,      18,      26,      14,      -4,       0 };
    static const float hipU[7]  = { 20,      82,      72,      62,      48,      24,     -14 };
    static const float kneeU[7] = { 40,      66,      24,      18,      14,      12,      22 };
    static const float hipD[7]  = {  0,     -14,      58,      64,      54,      34,      40 };
    static const float kneeD[7] = { 20,      16,      92,      96,      62,      58,      62 };
    static const float upF[7]   = {  0,      40,      62,      54,      48,      12,     -18 };   // the free arm
    static const float upS[7]   = {  8,      26,      40,      44,      42,      24,      10 };
    static const float bendF[7] = { 60,      50,      34,      30,      36,      52,      70 };
    static const float upH[7]   = {  0,     -18,     -34,     -38,     -30,      20,      34 };   // the hand that goes down
    auto k = [&](const float* v) { return track(m_T, v, kEvents, t) * D; };
    const int d = m_side, u = 1 - m_side;
    const float over = d == 0 ? 1.0f : -1.0f;            // roll and turn for the left hand
    auto rot = [&](int b, const Quat& q) { p.localRot[(size_t)b] = q; };
    p.resetToBind(r.skel);
    p.localPos[(size_t)r.root] = Vec3(0, lie, 0);
    const float c = k(curl);
    rot(r.root, Quat::rotY(m_yaw0 + over * k(turn)) * Quat::rotZ(over * k(roll)) * Quat::rotX(k(pitch) - 0.4f * c));
    p.localPos[(size_t)r.pelvis] = Vec3();
    rot(r.spine1, Quat::rotX(0.30f * c) * Quat::rotZ(-over * 0.15f * k(roll)));
    rot(r.spine2, Quat::rotX(0.36f * c) * Quat::rotZ(-over * 0.20f * k(roll)));
    rot(r.chest,  Quat::rotX(0.34f * c) * Quat::rotY(-over * 0.25f * k(turn)));
    rot(r.neck, Quat::rotX(0.45f * k(look)) * Quat::rotY(-over * 0.35f * k(turn)) * Quat::rotZ(-over * 0.25f * k(roll)));
    rot(r.head, Quat::rotX(0.55f * k(look)) * Quat::rotY(-over * 0.40f * k(turn)) * Quat::rotZ(-over * 0.25f * k(roll)));
    const float out = smoothstep01(k(kneeD) / (90.0f * D));
    auto side = [](int i) { return i == 1 ? 1.0f : -1.0f; };
    rot(r.thigh[u], Quat::rotZ(side(u) * 5.0f * D) * Quat::rotX(-k(hipU)));
    rot(r.calf[u],  Quat::rotX(k(kneeU)));
    rot(r.foot[u],  Quat::rotX(8.0f * D));
    // The lower leg is folded flat under the other, its knee out to the side.
    rot(r.thigh[d], Quat::rotZ(side(d) * (5.0f + 16.0f * out) * D) * Quat::rotX(-k(hipD)) * Quat::rotY(side(d) * 34.0f * out * D));
    // Heel to the seat first, then the thigh up: it has to come over the edge.
    const float early = 0.40f * (m_T[2] - m_T[1]) * smoothstep01((t - m_T[1]) / 0.05f) * (1.0f - smoothstep01((t - m_T[2]) / 0.10f));
    rot(r.calf[d],  Quat::rotX(track(m_T, kneeD, kEvents, t + early) * D));
    rot(r.foot[d],  Quat::rotX(24.0f * D));
    rot(r.upperarm[u], Quat::rotZ(side(u) * k(upS)) * Quat::rotX(-k(upF)));
    rot(r.lowerarm[u], Quat::rotX(-k(bendF)));
    rot(r.upperarm[d], Quat::rotZ(side(d) * 16.0f * D) * Quat::rotX(-k(upH)));
    rot(r.lowerarm[d], Quat::rotX(-30.0f * D));
    p.computeWorld(r.skel);
}

// The hips over the metal when the body lies on it: what is lowest of the
// seat and the thighs touches.
float HoodSlide::lieOn(float t) {
    shapeAt(t, 0.0f, m_work);
    AcroWorld flat;
    const float g = std::min(m_shape.partGap(m_work, flat, Part::Pelvis),
                             std::min(m_shape.partGap(m_work, flat, Part::ThighL), m_shape.partGap(m_work, flat, Part::ThighR)));
    return -g - 0.010f * m_k;
}

bool HoodSlide::begin(const BonnetOffer& o, const Bonnet& b, const Pose& pose, const Vec3& vel) {
    if (!o.ok || !m_rig || active()) return false;
    const HumanRig& r = *m_rig;
    m_o = o;
    m_end = HoodEnd::None;
    m_finished = false;
    m_haveHip = false;
    m_from = pose;
    m_t = 0.0f;
    m_carVel = b.vel;
    m_jolt = 0.0f;
    m_planted = false;
    m_yaw0 = std::atan2(o.dir.x, o.dir.z);
    m_yaw = m_yaw0;
    m_right = yawRight(m_yaw0);
    const Vec3 hip = pose.worldPos[(size_t)r.pelvis];
    const Vec3 fl = pose.worldPos[(size_t)r.foot[0]], fr = pose.worldPos[(size_t)r.foot[1]];
    // The foot on the ground pushes; its hip and hand are the ones that go down.
    m_side = fl.y < fr.y ? 0 : 1;
    m_push = m_side == 0 ? fl : fr;
    m_push.y = std::max(m_push.y, o.ground + m_ankle);
    // The way starts under the hips; the origin of its frame is on the road.
    m_org = Vec3(hip.x, o.ground, hip.z);
    m_s0 = 0.0f;
    m_x0 = 0.0f;
    m_y0 = hip.y - o.ground;
    m_vy0 = vel.y;
    const float v0 = std::max(dot(vel, o.dir), 1.5f);
    m_vx0 = dot(vel, m_right);
    const float across = o.leave - o.enter;
    const float on = o.enter + std::min(0.30f * m_k, 0.35f * across), off = o.leave - std::min(0.16f * m_k, 0.2f * across);
    const float vOn = clampf(v0 * 0.94f, 2.3f, 5.6f);
    // Cloth on paint takes some of it; enough has to be left to get off.
    const float vOff = std::max(std::sqrt(std::max(vOn * vOn - 2.0f * cfg.friction * kG * (off - on), 0.0f)), 0.78f * vOn);
    const float vOut = std::max(0.94f * vOff, 0.72f * v0);
    m_V[0] = v0; m_V[2] = vOn; m_V[4] = vOff; m_V[3] = 0.5f * (vOn + vOff); m_V[5] = vOut; m_V[6] = std::max(vOut, 0.78f * v0);
    m_T[0] = 0.0f;
    m_T[2] = std::max(2.0f * on / (v0 + vOn), 0.20f);
    // A bonnet that is high for this body wants a longer hop.
    m_yOn = o.height + 0.17f * m_k;
    m_yOff = m_hipUp + 0.05f * m_k;
    const float hop = 0.24f + 0.55f * std::max(m_yOn - m_yOff - 0.02f, 0.0f);
    m_T[1] = clampf(m_T[2] - hop, 0.30f * m_T[2], 0.5f * m_T[2]);
    m_V[1] = lerpf(v0, vOn, m_T[1] / m_T[2]);
    const float slide = 2.0f * (off - on) / (vOn + vOff);
    m_T[3] = m_T[2] + 0.5f * slide;
    m_T[4] = m_T[2] + slide;
    m_T[5] = m_T[4] + clampf(0.62f * m_k / vOut, 0.14f, 0.24f);
    m_T[6] = m_T[5] + 0.26f;
    m_road = o.ground;

    const float top = o.height;
    m_yOn = top + lieOn(m_T[2]);
    m_yLeave = top + lieOn(m_T[4]);
    const float fly = m_T[2] - m_T[1];
    m_vyOff = (m_yOn - m_yOff + 0.5f * kG * fly * fly) / fly;
    m_yLand = 0.90f * m_hipUp;
    m_stage = HoodStage::Run;
    return true;
}

void HoodSlide::update(float dt, const Bonnet& b, const AcroWorld& w, Pose& out) {
    if (!active() || dt <= 0.0f) return;
    const HumanRig& r = *m_rig;
    m_t += dt;
    const float t = m_t, top = m_o.height;
    // The whole way goes with the car until the hips are off it; after that it
    // keeps the speed it left with, and the feet run that off.
    if (t < m_T[4]) {
        m_jolt += (length(b.vel - m_carVel) / dt - m_jolt) * (1.0f - std::exp(-dt / 0.05f));
        m_carVel = b.vel;
    } else if (t > m_T[5]) {
        m_carVel = m_carVel * std::exp(-dt / 0.25f);
    }
    // From the first touch: cloth takes a moment to catch hold.
    m_org += m_carVel * (dt * smoothstep01((t - m_T[2]) / 0.07f + 0.5f));
    if (t > m_T[2] && t < m_T[4] && (m_jolt > 9.0f || lengthXZ(b.vel) > 1.6f * cfg.carSpeed)) {
        finish(HoodEnd::Thrown);
        m_vel = m_o.dir * speedAt(t) + b.vel * 0.7f + Vec3(0, 1.0f, 0);
        return;
    }

    // --- where the hips are ---------------------------------------------------
    const float s = along(t);
    float y;
    if (t < m_T[1])      y = hermite(m_y0, m_vy0, m_yOff, m_vyOff, m_T[1], t);
    else if (t < m_T[2]) { const float e = t - m_T[1]; y = m_yOff + m_vyOff * e - 0.5f * kG * e * e; }
    else if (t < m_T[4]) y = top + lieOn(t);
    else if (t < m_T[5]) y = hermite(m_yLeave, 0.0f, m_yLand, -0.7f, m_T[5] - m_T[4], t - m_T[4]);
    else                 y = hermite(m_yLand, -0.7f, m_hipUp - 0.015f * m_k, 0.0f, m_T[6] - m_T[5], t - m_T[5]);
    // Coming down on the metal is a landing, not a stop.
    if (t >= m_T[2] && t < m_T[4]) {
        const float vy = m_vyOff - kG * (m_T[2] - m_T[1]), e = t - m_T[2];
        y += vy * e * std::exp(-e / 0.035f) * 0.45f;
    }
    const float x = m_vx0 * 0.25f * (1.0f - std::exp(-t / 0.25f));
    if (t >= m_T[4]) {
        // The road on the other side may be a kerb.
        const Vec3 q = frameAt(s + 0.3f * m_k, 0.0f);
        const float g = w.floorAt(q.x, q.z, m_o.ground + 0.45f);
        if (g > m_o.ground - 0.5f) m_road += (g - m_road) * (1.0f - std::exp(-dt / 0.06f));
        y += (m_road - m_o.ground) * smoothstep01((t - m_T[4]) / (m_T[5] - m_T[4]));
    }
    shapeAt(t, 0.0f, m_work);
    const Vec3 hip = frameAt(s, y) + m_right * x;
    shift(m_work, r, hip);

    const float over = m_side == 0 ? -1.0f : 1.0f;         // the hand's side
    const int d = m_side, u = 1 - m_side;

    // --- the foot that pushes -------------------------------------------------
    {
        const float hold = 1.0f - smoothstep01((t - m_T[1]) / 0.10f);
        if (hold > 0.0f) {
            const LimbSet free = legSet(r, m_work, d);
            const float rise = 55.0f * D * smoothstep01(t / m_T[1]);
            const float bz = m_ball;
            const Vec3 ball = m_push + m_o.dir * bz + Vec3(0, -m_ankle, 0);
            const Vec3 an = ball + Vec3(0, std::cos(rise) * m_ankle + std::sin(rise) * bz, 0) +
                            m_o.dir * (std::sin(rise) * m_ankle - std::cos(rise) * bz);
            leg(r, m_work, d, an, m_o.dir + m_right * (0.1f * over));
            footRot(r, m_work, d, Quat::rotY(m_yaw0) * Quat::rotX(rise));
            setLeg(r, m_work, d, mix(free, legSet(r, m_work, d), hold));
            m_work.localRot[(size_t)r.toe[d]] = Quat::rotX(-rise * hold);
            m_work.computeWorld(r.skel);
        }
    }
    // --- feet over the edge, not through it -----------------------------------
    if (t < m_T[5])
        for (int i = 0; i < 2; ++i) {
            const Vec3 an = m_work.worldPos[(size_t)r.foot[i]];
            const float at = dot(an - m_org, m_o.dir), lip = 0.20f * m_k;
            const float in = smoothstep01((at - (m_o.enter - lip - 0.34f * m_k)) / (0.36f * m_k)) *
                             (1.0f - smoothstep01((at - m_o.leave - 0.05f) / 0.22f));
            const float need = m_o.ground + (top + 0.09f * m_k) * in - an.y;
            const float soft = 0.05f * m_k;
            if (in > 0.0f && need > -soft)
                nudgeLeg(r, m_work, i, an + Vec3(0, need > soft ? need : sq(need + soft) / (4.0f * soft), 0));
        }
    // --- the hand beside the hip ----------------------------------------------
    {
        const float a = m_T[2] - 0.07f, z = m_T[4] - 0.04f;
        const float hold = smootherstep01((t - (a - 0.10f)) / 0.10f) * (1.0f - smootherstep01((t - z) / 0.12f));
        if (hold > 0.0f) {
            const LimbSet free = armSet(r, m_work, d);
            const float back = lerpf(0.10f, 0.26f, smoothstep01((t - a) / std::max(z - a, 0.05f))) * r.armScale;
            const float s2 = clampf(s - back, m_o.enter + 0.08f, m_o.leave - 0.05f);
            const Vec3 palm = frameAt(s2, top + 0.024f * r.handScale) + m_right * (over * 0.36f * r.armScale + x);
            const Vec3 fingers = normalize(m_right * over * 0.75f - m_o.dir * 0.65f);
            arm(r, m_work, d, palm - fingers * (0.05f * r.handScale), m_right * (over * 0.5f) - m_o.dir * 0.9f + Vec3(0, 0.2f, 0));
            handRot(r, m_work, d, palmOn(d, fingers, Vec3(0, 1, 0)));
            setArm(r, m_work, d, mix(free, armSet(r, m_work, d), hold));
            m_work.computeWorld(r.skel);
        }
        // Coming and going it stays over the metal as well.
        const Vec3 wr = m_work.worldPos[(size_t)r.hand[d]];
        const float at = dot(wr - m_org, m_o.dir);
        const float in = smoothstep01((at - m_o.enter + 0.20f) / 0.16f) * (1.0f - smoothstep01((at - m_o.leave - 0.06f) / 0.16f)) * (1.0f - hold);
        const float need = m_o.ground + top + 0.085f * r.armScale - wr.y;
        if (t < m_T[5] && in > 0.0f && need > 0.0f) nudgeArm(r, m_work, d, wr + Vec3(0, need * in, 0));
    }
    // --- the foot that finds the road -----------------------------------------
    if (t > m_T[4]) {
        if (!m_planted && t >= m_T[5]) {
            m_planted = true;
            m_plant = m_work.worldPos[(size_t)r.foot[u]];
            m_plant.y = m_road + m_ankle;
        }
        const LimbSet free = legSet(r, m_work, u);
        Vec3 to = m_planted ? m_plant : m_work.worldPos[(size_t)r.foot[u]];
        if (!m_planted) to.y = std::max(to.y, m_road + m_ankle);
        leg(r, m_work, u, to, m_o.dir);
        const float roll = m_planted ? 40.0f * D * smoothstep01((t - m_T[5] - 0.10f) / 0.16f) : 0.0f;
        footRot(r, m_work, u, Quat::rotY(m_yaw0) * Quat::rotX(roll));
        const float hold = smoothstep01((t - m_T[4]) / (0.8f * (m_T[5] - m_T[4])));
        setLeg(r, m_work, u, mix(free, legSet(r, m_work, u), hold));
        m_work.computeWorld(r.skel);
        // The other one swings through over the road.
        const Vec3 an = m_work.worldPos[(size_t)r.foot[d]];
        footRot(r, m_work, d, Quat::rotY(m_yaw0) * Quat::rotX(12.0f * D), hold);
        m_work.computeWorld(r.skel);
        const float need = m_road + m_ankle + 0.04f * m_k - an.y;
        if (need > 0.0f) nudgeLeg(r, m_work, d, an + Vec3(0, need, 0));
    }

    const float in = smootherstep01(t / std::max(0.9f * m_T[1], 0.13f));
    if (in < 1.0f) {
        blend(r, m_from, m_work, in, out);
        // The hips are the path's own from the start.
        shift(out, r, hip - out.worldPos[(size_t)r.pelvis]);
    } else {
        out = m_work;
    }

    const Vec3 h = out.worldPos[(size_t)r.pelvis];
    if (m_haveHip) m_vel = (h - m_hipWas) / dt;
    m_hipWas = h;
    m_haveHip = true;
    m_feet = Vec3(h.x, t < m_T[4] ? m_o.ground : m_road, h.z);
    m_stage = t < m_T[1] ? HoodStage::Run : t < m_T[2] ? HoodStage::Flight : t < m_T[4] ? HoodStage::Slide
            : t < m_T[5] ? HoodStage::Off : HoodStage::Land;
    if (t >= m_T[6]) {
        m_vel = m_o.dir * m_V[6] + m_carVel;
        m_vel.y = 0.0f;
        finish(HoodEnd::Running);
    }
}

} // namespace pm
