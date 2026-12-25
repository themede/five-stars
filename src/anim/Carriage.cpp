#include "Carriage.h"

namespace pm {

static inline Quat qPitchFwd(float a)  { return Quat::rotX(a); }   // + tips the up axis forward
static inline Quat qLeanRight(float a) { return Quat::rotZ(-a); }  // + tips the up axis to +X
static inline float sideOf(int i)      { return i == 0 ? -1.0f : 1.0f; }

// ---------------------------------------------------------------------------
//  From the body to the manner. Every line is 0 at muscle .5, fat .3, age 30.
//  Which numbers are measured and which are from memory: carriage.md.
// ---------------------------------------------------------------------------
static float over(float muscle) { return muscle - 0.5f; }

Manner mannerOf(const FigureShape& shape, const Physique& who) {
    Manner m;
    const float* g = shape.muscle;
    const float fat = clampf(shape.fat, 0.0f, kMaxFat), female = saturate(who.female), age = who.age;

    // How stout: 1 for a stout person, 2.4 at the end of the scale.
    const float stout = std::max(fat - 0.3f, 0.0f) / 0.7f;
    // How broad: 1 for a competition bodybuilder.
    const float broad = clampf(((g[kBackMuscles] + g[kShoulderMuscles] + g[kChestMuscles]) / 3.0f - 0.5f) / 1.4f, 0.0f, 1.0f);
    const float thighs = smoothstep01((g[kThighMuscles] - 0.5f) / 1.4f);
    // How light: dry and not broad.
    const float light = saturate((0.3f - fat) / 0.2f) * sq(1.0f - broad);
    const float old = smoothstep01((age - 45.0f) / 40.0f);
    const float belly = clampf(shape.fatPlace + 0.3f * female, -1.0f, 1.0f);      // -1 belly first, +1 hips first

    m.step     = -0.030f * stout + 0.035f * light - 0.080f * old - 0.020f * broad;
    m.width    = (0.230f + 0.030f * belly) * stout + 0.200f * thighs - 0.140f * light + 0.100f * old;
    m.stand    = 0.016f * stout + 0.022f * thighs - 0.006f * light + 0.004f * old;
    m.toeOut   = 0.065f * stout + 0.050f * thighs - 0.030f * light + 0.040f * old;
    m.lift     = -0.060f * stout + 0.080f * light - 0.200f * old;
    m.swing    = -0.070f * stout - 0.420f * broad + 0.030f * light - 0.260f * old;
    m.sway     = (0.060f + 0.006f * belly) * stout + 0.022f * broad + 0.012f * old;
    m.shift    = (0.0070f + 0.0020f * belly) * stout + 0.003f * thighs;
    // Kyphosis past that of thirty (the curve of BodyPlan's `stoop`), and the hips
    // and neck that bend with it.
    const auto kyphosis = [&](float a) { return lerpf(8.0f, 13.0f, female) * DEG2RAD * std::pow(std::max(a - 25.0f, 0.0f) / 40.0f, 1.3f); };
    m.stoop    = (age > 30.0f ? kyphosis(std::min(age, 90.0f)) - kyphosis(30.0f) : 0.0f) + 0.070f * old;
    m.leanBack = 0.018f * stout * (1.0f - 0.6f * belly);
    m.bend     = 0.014f * old + 0.002f * stout;
    m.spring   = 0.011f * light;
    m.armOut   = 0.150f * broad + 0.020f * stout + 0.030f * old + 0.015f * light;
    m.girdle   = 0.700f * broad;
    m.kneesOut = 0.120f * stout + 0.250f * thighs;
    m.heavy    = saturate(0.30f * stout + 0.35f * broad);
    m.care     = old;

    // Girths. Fat: the exponents BodyPlan measured on people, over the mass index
    // this much fat makes of the same lean body. Muscle: a share per unit.
    const float grown = std::log((1.0f - fatShareOf(0.3f, female)) / (1.0f - fatShareOf(fat, female)));
    const float place = shape.fatPlace;
    const auto thick = [&](float exponent, float muscle) { return std::exp(exponent * grown) * (1.0f + muscle) - 1.0f; };
    const float trunk = 0.17f * over(0.5f * (g[kChestMuscles] + g[kBackMuscles]));
    m.hipsX    = thick(0.40f + 0.10f * place, 0.06f * over(g[kGluteMuscles]));
    m.hipsZ    = thick(0.58f + 0.12f * place, 0.14f * over(g[kGluteMuscles]));
    m.bellyX   = thick(0.55f - 0.12f * place, 0.06f * over(g[kCoreMuscles]));
    m.bellyZ   = thick(0.85f - 0.20f * place, 0.06f * over(g[kCoreMuscles]));
    m.chestX   = thick(0.32f - 0.05f * place, trunk);
    m.chestZ   = thick(0.63f - 0.08f * place, trunk);
    m.upperArm = thick(0.65f, 0.33f * over(g[kUpperArmMuscles]));
    m.forearm  = thick(0.42f, 0.17f * over(g[kForearmMuscles]));
    m.thigh    = thick(0.60f + 0.15f * place, 0.18f * over(g[kThighMuscles]));
    m.shin     = thick(0.44f + 0.05f * place, 0.14f * over(g[kCalfMuscles]));
    m.neck     = thick(0.33f, 0.18f * over(g[kNeckMuscles]));
    m.legRoom  = std::max(0.120f * m.shin, 0.0f) - 0.012f * light;      // two half shins, 6 cm each
    return m;
}

void wearShape(BodyPlan& p, const FigureShape& shape, float female) {
    Physique who; who.female = female;
    const Manner m = mannerOf(shape, who);
    const auto wear = [&](BodyZone z, float x, float deep) {
        Vec3& f = p.at(z);
        f.x = std::min(f.x * (1.0f + x), 2.45f); f.z = std::min(f.z * (1.0f + deep), 2.45f);
    };
    wear(BodyZone::Pelvis, m.hipsX, m.hipsZ);
    wear(BodyZone::Belly, m.bellyX, m.bellyZ);
    wear(BodyZone::Waist, lerpf(m.bellyX, m.chestX, 0.65f), lerpf(m.bellyZ, m.chestZ, 0.65f));
    wear(BodyZone::Chest, m.chestX, m.chestZ);
    wear(BodyZone::Neck, m.neck, m.neck);
    wear(BodyZone::UpperArm, m.upperArm, m.upperArm);
    wear(BodyZone::Forearm, m.forearm, m.forearm);
    wear(BodyZone::Thigh, m.thigh, m.thigh);
    wear(BodyZone::Shin, m.shin, m.shin);
}

// ---------------------------------------------------------------------------
void Carriage::Soft::step(float to, float hz, float dt) {
    const float w = TWO_PI * hz, e = std::exp(-w * dt), y = x - to, c = (v + w * y) * dt;
    x = to + (y + c) * e;
    v = (v - w * c) * e;
}

void Carriage::reset() {
    m_load = m_stairs = Soft();
    m_allow = m_arms = m_low = 1.0f;
    m_open[0] = m_open[1] = Soft();
    m_planted[0] = m_planted[1] = 0.0f;
    m_now = m_to;
    for (int i = 0; i < Manner::kCount; ++i) { m_way[i].x = m_to.data()[i]; m_way[i].v = 0.0f; }
}

void Carriage::setManner(const Manner& m) {
    m_to = m;
    if (m_known) return;
    m_known = true;
    reset();
}

LocoConfig Carriage::gait(const LocoConfig& base) const {
    LocoConfig c = base;
    const Manner& m = m_now;
    c.strideBase     *= 1.0f + m.step;
    c.stridePerSpeed *= 1.0f + m.step;
    c.walkHalf       *= 1.0f + m.width;
    c.stanceMinHalf  *= 1.0f + 0.5f * m.width;
    c.stanceWidth    += m.stand;
    c.legClear       += m.legRoom;
    c.toeOutAngle    += m.toeOut;
    c.stepHeightMin  *= 1.0f + m.lift;
    c.armSwingGain   *= 1.0f + m.swing * m_low;      // in a crouch the hands keep to the gait's place
    return c;
}

MoveConfig Carriage::tune(const MoveConfig& base) const {
    MoveConfig c = base;
    const Manner& m = m_now;
    c.depart    *= 1.0f - 0.35f * m.heavy - 0.15f * m.care;
    c.departRun *= 1.0f - 0.35f * m.heavy - 0.15f * m.care;
    c.coast     *= 1.0f - 0.30f * m.heavy;
    const float turn = (1.0f - 0.22f * m.heavy) * (1.0f - 0.30f * m.care);
    c.turnRateStand *= turn; c.turnRateDash *= turn; c.turnRateWalk *= turn;
    c.turnRateJog   *= turn; c.turnRateRun  *= turn;
    c.turnAccel     *= turn; c.turnAccelRun *= turn;
    return c;
}

float Carriage::stairPace() const {
    return 1.0f - m_stairs.x * std::min(0.28f * m_now.care + 0.30f * m_now.heavy, 0.45f);
}

// ---------------------------------------------------------------------------
//  Metres a ball at `p` is in the trunk or in a thigh. The trunk is a flattened
//  tube from the hips to the collar, without the shoulders and the armpit an arm
//  always touches (TrunkClear.h has those), as thick as this shape or as the plan already is, whichever is more.
// ---------------------------------------------------------------------------
float Carriage::inside(const Pose& pose, const Vec3& p, float skin) const {
    const HumanRig& rig = *m_rig;
    const Manner& m = m_now;
    const float k = rig.scale;
    const auto wide = [&](BodyZone z, float x) { return std::max(rig.plan.at(z).x, k * (1.0f + x)); };
    const auto deep = [&](BodyZone z, float x) { return std::max(rig.plan.at(z).z, k * (1.0f + x)); };
    const int bone[5] = { rig.pelvis, rig.spine1, rig.spine2, rig.chest, rig.neck };
    const float waistX = lerpf(m.bellyX, m.chestX, 0.65f), waistZ = lerpf(m.bellyZ, m.chestZ, 0.65f);
    const float R[5] = { 0.120f * deep(BodyZone::Pelvis, m.hipsZ), 0.124f * deep(BodyZone::Belly, m.bellyZ),
                         0.140f * deep(BodyZone::Waist, waistZ), 0.135f * deep(BodyZone::Chest, m.chestZ),
                         0.100f * deep(BodyZone::Chest, m.chestZ) };
    const float W[5] = { 0.200f * wide(BodyZone::Pelvis, m.hipsX), 0.150f * wide(BodyZone::Belly, m.bellyX),
                         0.160f * wide(BodyZone::Waist, waistX), 0.160f * wide(BodyZone::Chest, m.chestX),
                         0.120f * wide(BodyZone::Chest, m.chestX) };
    float worst = 0.0f;
    for (int i = 0; i < 4; ++i) {
        const Vec3 a = pose.worldPos[(size_t)bone[i]], b = pose.worldPos[(size_t)bone[i + 1]], d = b - a;
        const float raw = dot(p - a, d) / std::max(lengthSq(d), 1e-6f), t = saturate(raw);
        if ((raw < 0.0f && i > 0) || (raw > 1.0f && i < 3)) continue;
        const Quat q = pose.worldRot[(size_t)bone[std::min(i, 3)]];
        const Vec3 e = rotate(conjugate(q), p - (a + d * t));
        const float r = lerpf(R[i], R[i + 1], t), h = std::max(lerpf(W[i], W[i + 1], t) - r, 0.0f);
        const float x = std::max(std::fabs(e.x) - h, 0.0f);
        worst = std::max(worst, r + skin - std::fabs(raw - t) * length(d) - std::sqrt(x * x + e.z * e.z));
    }
    const float thigh = 0.100f * std::max(wide(BodyZone::Thigh, m.thigh), deep(BodyZone::Thigh, m.thigh));
    for (int s = 0; s < 2; ++s) {
        const Vec3 a = pose.worldPos[(size_t)rig.thigh[s]], d = pose.worldPos[(size_t)rig.calf[s]] - a;
        const float t = saturate(dot(p - a, d) / std::max(lengthSq(d), 1e-6f));
        worst = std::max(worst, lerpf(thigh, 0.72f * thigh, t) + skin - length(p - (a + d * t)));
    }
    return worst;
}

// The upper arm opens until the elbow and the forearm pass; the forearm comes back
// towards the body by half of it, or a stout man would walk like a scarecrow.
void Carriage::arms(float w, float low, float dt, Pose& pose) {
    const HumanRig& rig = *m_rig;
    const Skeleton& sk = rig.skel;
    const Manner& m = m_now;
    const Vec3 forward = rotate(pose.worldRot[(size_t)rig.chest], Vec3(0, 0, 1));
    // Only what this body has more than the ordinary one asks for room: what the gait
    // lets an ordinary arm do is not this layer's business.
    const float more = std::max({ m.hipsX, m.hipsZ, m.bellyX, m.bellyZ, m.chestX, m.thigh, 0.6f * m.upperArm, 0.0f });
    const float asks = smoothstep01(more / 0.08f);
    const float ru = 0.050f * std::max(rig.plan.at(BodyZone::UpperArm).x, rig.scale * (1.0f + m.upperArm));
    const float rf = 0.044f * std::max(rig.plan.at(BodyZone::Forearm).x, rig.scale * (1.0f + m.forearm));
    const float rh = 0.032f * rig.plan.at(BodyZone::Hand).x;
    const float back = 0.50f;
    for (int i = 0; i < 2; ++i) {
        const float s = sideOf(i);
        const size_t u = (size_t)rig.upperarm[i], l = (size_t)rig.lowerarm[i], h = (size_t)rig.hand[i];
        const Vec3 S = pose.worldPos[u], E = pose.worldPos[l] - S, F = pose.worldPos[h] - pose.worldPos[l];
        const Vec3 H = rotate(pose.worldRot[h], Vec3(0, -0.150f * rig.handScale, 0));
        const auto at = [&](float open, int k, float& r) {
            const Quat q = Quat::axisAngle(forward, s * open), f = Quat::axisAngle(forward, s * open * (1.0f - back));
            const Vec3 e = S + rotate(q, E);
            if (k < 2) { r = ru; return S + rotate(q, E * (k ? 0.88f : 0.70f)); }
            if (k < 5) { r = k < 4 ? lerpf(ru, rf, 0.5f * (float)(k - 1)) : lerpf(rf, rh, 0.6f); return e + rotate(f, F * (0.5f * (float)(k - 2))); }
            r = rh; return e + rotate(f, F + H * (k == 5 ? 0.5f : 1.0f));
        };
        const float held = m.armOut * w * low;
        float need = 0.0f;
        for (int it = 0; it < 8 && asks > 0.0f; ++it) {
            float worst = 0.0f;
            for (int k = 0; k < 7; ++k) {
                float r = 0.0f;
                const Vec3 p = at(held + need, k, r);
                worst = std::max(worst, inside(pose, p, r) / std::max(length(p - S), 0.15f));
            }
            if (worst <= 0.002f) break;
            need = std::min(need + worst * 1.2f, 0.80f);
        }
        // Down on his heels the gait has the hands between and over the knees already;
        // opened from there they would go into the thighs.
        need *= asks * low;
        // An arm makes room as fast as an arm can and takes its time to come back:
        // after the first step it stays where the next one will want it.
        m_open[i].step(need, need > m_open[i].x ? 3.5f : 0.12f, dt);
        const float open = held + m_open[i].x * w * low;
        const Quat upper = Quat::axisAngle(forward, s * open) * pose.worldRot[u];
        const Quat lower = Quat::axisAngle(forward, s * open * (1.0f - back)) * pose.worldRot[l];
        pose.localRot[u] = conjugate(pose.worldRot[(size_t)sk.bones[u].parent]) * upper;
        pose.localRot[l] = conjugate(upper) * lower;
    }
}

// ---------------------------------------------------------------------------
void Carriage::update(const CarriageInput& in, const CharacterState& cs, const Locomotion& loco, float dt, Pose& pose) {
    if (!m_rig) return;
    dt = clampf(dt, 1.0e-4f, 0.1f);
    // Growing stout takes weeks. A figure changed in one frame is walked into over
    // some seconds, slowly enough for the sole that is down not to turn on the spot.
    for (int i = 0; i < Manner::kCount; ++i) {
        const float to = m_to.data()[i];
        float& x = m_now.data()[i];
        if (x == to && m_way[i].v == 0.0f) continue;
        m_way[i].step(to, 0.12f, dt);
        if (std::fabs(m_way[i].x - to) < 1.0e-5f && std::fabs(m_way[i].v) < 1.0e-5f) { m_way[i].x = to; m_way[i].v = 0.0f; }
        x = m_way[i].x;
    }
    m_allow = moveTowards(m_allow, in.allow > 0.5f ? 1.0f : 0.0f, dt / 0.15f);
    m_arms = moveTowards(m_arms, saturate(in.arms), dt / 0.15f);
    m_low = 1.0f - saturate(cs.crouch);

    // Whose turn it is to carry, and whether the feet stand on two heights.
    const float moving = smoothstep01(loco.gaitIntensity());
    const bool up[2] = { loco.legDebug(0).swinging, loco.legDebug(1).swinging };
    m_load.step(((up[0] ? 1.0f : 0.0f) - (up[1] ? 1.0f : 0.0f)) * moving, 1.8f, dt);
    for (int i = 0; i < 2; ++i) if (!up[i]) m_planted[i] = loco.legDebug(i).contact.y;
    m_stairs.step(moving * smoothstep01((std::fabs(m_planted[0] - m_planted[1]) / m_rig->legScale - 0.06f) / 0.08f), 0.8f, dt);

    if (m_now.ordinary()) { m_open[0] = m_open[1] = Soft(); return; }
    const float w = smoothstep01(m_allow);
    if (w <= 0.0f) { m_open[0] = m_open[1] = Soft(); return; }

    const HumanRig& rig = *m_rig;
    const Skeleton& sk = rig.skel;
    const Manner& m = m_now;
    const float k = rig.legScale, s = clampf(m_load.x, -1.0f, 1.0f), stairs = saturate(m_stairs.x);
    // A runner's weight stays over the line: there it sways about half as much.
    const float run = loco.running(), low = m_low;

    // ---- what must not move: the soles; and which way the knees look
    Vec3 ankle[2], knee[2]; Quat foot[2], armWas[2];
    for (int i = 0; i < 2; ++i) {
        ankle[i] = pose.worldPos[(size_t)rig.foot[i]];
        knee[i] = pose.worldPos[(size_t)rig.calf[i]] - pose.worldPos[(size_t)rig.thigh[i]];
        foot[i] = pose.worldRot[(size_t)rig.foot[i]];
        armWas[i] = pose.worldRot[(size_t)rig.upperarm[i]];
    }
    const Vec3 hipWas[2] = { pose.worldPos[(size_t)rig.thigh[0]], pose.worldPos[(size_t)rig.thigh[1]] };
    const Quat facing = pose.worldRot[(size_t)rig.root], unface = conjugate(facing);
    const Quat chestWas = pose.worldRot[(size_t)rig.chest], headWas = pose.worldRot[(size_t)rig.head];

    // ---- hips
    const float sway = m.sway * s * lerpf(1.0f, 0.55f, run) * (1.0f + 0.25f * stairs) * lerpf(0.3f, 1.0f, low) * w;
    Vec3& hips = pose.localPos[(size_t)rig.pelvis];
    hips.x += m.shift * k * s * lerpf(1.0f, 0.4f, run) * w;
    hips.y -= (m.bend * low + m.spring * moving * (1.0f - run) * (1.0f - s * s)) * k * w;
    pose.localRot[(size_t)rig.pelvis] = qLeanRight(0.35f * sway) * pose.localRot[(size_t)rig.pelvis];

    // ---- trunk: over the foot, bent with the years, leaning back against a belly;
    // the shoulders of a broad back turn with all of the chest
    const float climb = 0.10f * stairs * std::max(m.care, 0.5f * m.heavy);
    const float turnWas = clampf(quatYawOf(unface * chestWas), -0.35f, 0.35f);
    const float girdle = m.girdle * turnWas * saturate(cs.speed / 0.8f) * low * w;
    const float back = (climb - m.leanBack * low) * w, stoop = m.stoop * low * w;
    const int bones[3] = { rig.spine1, rig.spine2, rig.chest };
    const float bent[3] = { 0.10f, 0.45f, 0.45f };
    for (int i = 0; i < 3; ++i) {
        Quat& q = pose.localRot[(size_t)bones[i]];
        q = Quat::rotY(girdle / 3.0f) * qPitchFwd(back / 3.0f + stoop * bent[i]) * qLeanRight(0.65f / 3.0f * sway) * q;
    }

    // ---- legs, on the ankles they had
    const float L1 = rig.thighLen, L2 = rig.calfLen, most = (L1 + L2) * 0.9985f;
    pose.computeWorld(sk);
    for (int it = 0; it < 3; ++it) {
        float drop = 0.0f;
        for (int i = 0; i < 2; ++i) {
            // Never further than the gait itself had left this leg.
            const float room = std::max(most, length(ankle[i] - hipWas[i]));
            drop = std::max(drop, length(ankle[i] - pose.worldPos[(size_t)rig.thigh[i]]) - room);
        }
        if (drop <= 1.0e-5f) break;
        hips.y -= std::min(drop * 1.02f, 0.03f * k);
        pose.computeWorld(sk);
    }
    const Vec3 right = rotate(facing, Vec3(1, 0, 0)), ahead = rotate(facing, Vec3(0, 0, 1));
    for (int i = 0; i < 2; ++i) {
        const Vec3 hip = pose.worldPos[(size_t)rig.thigh[i]], to = ankle[i] - hip;
        const float d = clampf(length(to), 0.12f * (L1 + L2), most);
        const Vec3 u = normalizeSafe(to, Vec3(0, -1, 0));
        const Vec3 own = normalizeSafe(knee[i] - u * dot(knee[i], u), ahead) + right * (sideOf(i) * m.kneesOut * low * w);
        const Vec3 v = normalizeSafe(own - u * dot(own, u), ahead);
        const float c = clampf((L1 * L1 + d * d - L2 * L2) / (2.0f * L1 * d), -1.0f, 1.0f);
        const Vec3 bend = hip + u * (L1 * c) + v * (L1 * std::sqrt(std::max(0.0f, 1.0f - c * c)));
        pose.setWorldRot(sk, rig.thigh[i], boneLook(normalizeSafe(bend - hip, Vec3(0, -1, 0)), v));
        pose.setWorldRot(sk, rig.calf[i], boneLook(normalizeSafe(hip + u * d - bend, Vec3(0, -1, 0)), v));
        pose.setWorldRot(sk, rig.foot[i], foot[i]);
    }

    // ---- the face stays up and on the road: the neck gives back what the back took.
    // On a stair a careful man looks at his feet.
    {
        const Quat add = facing * qPitchFwd(0.12f * stoop + 0.22f * stairs * m.care * w) * qLeanRight(0.30f * sway) * unface;
        const Quat bend = conjugate(pose.worldRot[(size_t)rig.chest]) * add * headWas;
        const Quat neckWas = pose.localRot[(size_t)rig.neck], headLocal = pose.localRot[(size_t)rig.head];
        // What is new is shared by the two joints; what was there stays as it was shared.
        const Quat more = bend * conjugate(neckWas * headLocal);
        pose.localRot[(size_t)rig.neck] = slerp(Quat::identity(), more, 0.55f) * neckWas;
        pose.localRot[(size_t)rig.head] = conjugate(pose.localRot[(size_t)rig.neck]) * bend;
    }

    // ---- arms hang from where the shoulders are now, plumb and not along the stoop
    const float hold = smoothstep01(m_arms);
    if (hold > 0.0f) {
        const Quat turn = facing * Quat::rotY(girdle) * unface;
        for (int i = 0; i < 2; ++i) {
            Quat& q = pose.localRot[(size_t)rig.upperarm[i]];
            const Quat above = pose.worldRot[(size_t)rig.clav[i]];
            q = slerp(q, conjugate(above) * (turn * armWas[i]), hold);
        }
        pose.computeWorld(sk);
        arms(w * hold, low, dt, pose);
    }
    pose.computeWorld(sk);
}

} // namespace pm
