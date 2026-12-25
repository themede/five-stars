#include "Carriage.h"
#include <cmath>

namespace pm {

static inline Quat qPitchFwd(float a)  { return Quat::rotX(a); }   // + tips the up axis forward
static inline Quat qLeanRight(float a) { return Quat::rotZ(-a); }  // + tips the up axis to +X
static inline float sideOf(int i)      { return i == 0 ? -1.0f : 1.0f; }

// ---------------------------------------------------------------------------
//  From the body to the manner. Every line is 0 at muscle .5, fat .3, age 30.
//  Which numbers are measured and which are from memory: carriage.md.
// ---------------------------------------------------------------------------
static float over(float muscle) { return muscle - 0.5f; }

Manner mannerOf(const FigureShape& shape, const Physique& who, uint32_t seed) {
    Manner m;
    // Out of its scale is a fault of the caller; it must not grow a body without end.
    float g[kMuscleGroups];
    for (int i = 0; i < kMuscleGroups; ++i) g[i] = clampf(shape.muscle[i], 0.0f, kMaxMuscle);
    const float fat = clampf(shape.fat, 0.0f, kMaxFat), female = saturate(who.female), age = who.age;

    // How stout: 1 for a stout person, 2.4 at the end of the scale.
    const float stout = std::max(fat - 0.3f, 0.0f) / 0.7f;
    // How broad: 1 for a competition bodybuilder.
    const float broad = clampf(((g[kBackMuscles] + g[kShoulderMuscles] + g[kChestMuscles]) / 3.0f - 0.5f) / 1.4f, 0.0f, 1.0f);
    const float thighs = smoothstep01((g[kThighMuscles] - 0.5f) / 1.4f);
    // How light: dry and not broad.
    const float light = saturate((0.3f - fat) / 0.2f) * sq(1.0f - broad);
    // A spring in the step takes legs to make it: the starved are light and have none.
    const float springy = light * smoothstep01(0.5f * (g[kThighMuscles] + g[kCalfMuscles]) / 0.45f);
    const float old = smoothstep01((age - 38.0f) / 48.0f);
    const float belly = clampf(shape.fatPlace + 0.3f * female, -1.0f, 1.0f);      // -1 belly first, +1 hips first

    m.step     = -0.012f * stout + 0.035f * springy - 0.080f * old - 0.020f * broad;
    m.width    = (0.230f + 0.030f * belly) * stout + 0.200f * thighs - 0.140f * light + 0.100f * old - 0.060f * female;
    m.stand    = 0.012f * stout + 0.022f * thighs - 0.006f * light + 0.004f * old - 0.007f * female;
    m.toeOut   = 0.022f * stout + 0.050f * thighs - 0.030f * light + 0.030f * old - 0.020f * female;
    m.lift     = -0.060f * stout + 0.080f * springy - 0.200f * old;
    m.swing    = -0.070f * stout - 0.420f * broad + 0.030f * light - 0.260f * old + 0.060f * female * (1.0f - broad);
    m.sway     = (0.058f + 0.005f * belly) * stout + 0.022f * broad;
    m.shift    = (0.0070f + 0.0020f * belly) * stout + 0.003f * thighs;
    // Kyphosis past that of thirty (the curve of BodyPlan's `stoop`), and the hips
    // and neck that bend with it.
    const auto kyphosis = [&](float a) { return lerpf(8.0f, 11.0f, female) * DEG2RAD * std::pow(std::max(a - 25.0f, 0.0f) / 40.0f, 1.3f); };
    m.stoop    = (age > 30.0f ? kyphosis(std::min(age, 90.0f)) - kyphosis(30.0f) : 0.0f) + 0.040f * old;
    m.leanBack = 0.010f * stout * (1.0f - 0.6f * belly);
    m.bend     = 0.003f * old;
    m.spring   = 0.011f * springy;
    m.armOut   = 0.150f * broad + 0.010f * stout + 0.030f * old;
    m.girdle   = 0.700f * broad + 0.150f * female * (1.0f - broad);
    // Her pelvis tips and turns more with every step, her chest does not lean any more than his.
    m.hipDrop  = 0.018f * female * (1.0f - 0.4f * old) - 0.008f * old;
    m.hipTurn  = 0.250f * female * (1.0f - 0.4f * old);
    m.shuffle  = std::max(old, saturate(0.45f * (stout - 0.3f)));
    m.squat    = std::min(0.22f * stout + 0.15f * old, 0.55f);
    m.kneesOut = 0.060f * stout + 0.160f * thighs;
    m.heavy    = saturate(0.30f * stout + 0.35f * broad);
    m.care     = old;

    if (seed) {
        // Their own walk. One spread of each number is what tables give between people of one
        // kind (toes 5 deg, feet 25 mm, stride 5%), taken a little tighter, two spreads at most.
        uint32_t r = seed * 2654435761u + 77u;
        const auto one = [&] {
            float sum = 0;
            for (int i = 0; i < 3; ++i) { r ^= r << 13; r ^= r >> 17; r ^= r << 5; sum += (float)(r >> 8) / 16777215.0f; }
            return clampf((sum - 1.5f) * 2.0f, -2.0f, 2.0f);
        };
        const float room = 1.0f - 0.7f * saturate(stout);        // thick arms stand off enough
        struct Habit { float* of; float spread; bool more; };      // more: only upwards
        const Habit habits[] = {
            { &m.step, 0.035f, false }, { &m.width, 0.110f, false }, { &m.toeOut, 0.060f, false }, { &m.swing, 0.150f, false },
            { &m.stoop, 0.045f, false }, { &m.girdle, 0.180f, false }, { &m.sway, 0.014f, true }, { &m.armOut, 0.030f * room, true },
            { &m.lift, 0.080f, false }, { &m.hipTurn, 0.120f, false }, { &m.spring, 0.004f, true },
        };
        // One of the first eight is what their friends know them by from afar.
        r ^= r << 13; r ^= r >> 17; r ^= r << 5;
        const int plain = (int)((r >> 9) % 8u);
        for (int i = 0; i < 11; ++i) {
            float by = 0.8f * one();
            if (i == plain) by = by < 0.0f ? std::min(by, -0.4f) - 1.4f : std::max(by, 0.4f) + 1.4f;
            by = clampf(by, -2.2f, 2.2f);
            *habits[i].of += habits[i].spread * (habits[i].more ? (i == plain ? std::fabs(by) : std::max(by, 0.0f)) : by);
        }
        m.swing = std::max(m.swing, -0.85f);                   // never the wrong way round
    }

    // Girths, fitted to the bodies of forge/lib/anatomy (carriage_test girth): a power of
    // the mass this much fat makes of the same lean body, and a share per unit of muscle.
    // A woman's waist and ribs stay narrower.
    const float grown = std::log((1.0f - fatShareOf(0.3f, female)) / (1.0f - fatShareOf(fat, female)));
    const float place = clampf(shape.fatPlace, -1.0f, 1.0f), slim = female * std::min(stout, 1.0f);
    const auto thick = [&](float exponent, float muscle) { return std::exp(exponent * grown) * (1.0f + muscle) - 1.0f; };
    const float trunk = over(0.5f * (g[kChestMuscles] + g[kBackMuscles]));
    m.hipsX    = thick(0.46f + 0.10f * place, 0.0f);
    m.hipsZ    = thick(1.40f - 0.10f * place, 0.12f * over(g[kGluteMuscles]));
    m.bellyX   = thick(0.74f - 0.12f * place - 0.10f * slim, 0.04f * over(g[kCoreMuscles]));
    m.bellyZ   = thick(1.48f - 0.20f * place - 0.20f * slim, 0.13f * over(g[kCoreMuscles]));
    m.chestX   = thick(0.45f - 0.05f * place - 0.10f * slim, 0.11f * trunk);
    m.chestZ   = thick(0.67f - 0.08f * place - 0.15f * slim, 0.16f * trunk);
    m.upperArm = thick(0.90f, 0.35f * over(g[kUpperArmMuscles]));
    m.forearm  = thick(0.46f, 0.20f * over(g[kForearmMuscles]));
    m.thigh    = thick(0.78f + 0.15f * place, 0.18f * over(g[kThighMuscles]));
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
void Carriage::dropArms() {
    for (int i = 0; i < 2; ++i) { m_open[i] = m_fore[i] = Soft(); m_most[i] = m_mostFore[i] = 0.0f; }
    m_met = Soft();
}

void Carriage::Soft::step(float to, float hz, float dt) {
    const float w = TWO_PI * hz, e = std::exp(-w * dt), y = x - to, c = (v + w * y) * dt;
    x = to + (y + c) * e;
    v = (v - w * c) * e;
    if (!std::isfinite(x + v)) { x = std::isfinite(to) ? to : 0.0f; v = 0.0f; }     // one bad frame, not for good
}

void Carriage::reset() {
    m_load = m_stairs = Soft();
    m_allow = m_arms = m_low = 1.0f;
    dropArms();
    m_planted[0] = m_planted[1] = 0.0f;
    m_grounded = false;
    m_missed = 0;
    m_run = 0.0f;
    m_now = m_to;
    for (int i = 0; i < Manner::kCount; ++i) { m_way[i].x = m_to.data()[i]; m_way[i].v = 0.0f; }
}

void Carriage::setManner(const Manner& m) {
    // Said every frame, it also counts the frames somebody else had the body: update() did not come.
    if (m_missed < 1000) ++m_missed;
    for (int i = 0; i < Manner::kCount; ++i) if (!std::isfinite(m.data()[i])) return;      // the last good body stays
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
    // The old and the very heavy take one tread at a time.
    const float tread = 1.0f - 0.60f * oneTread();
    c.strideBase     *= tread;
    c.stridePerSpeed *= tread;
    c.strideMin      *= 1.0f - 0.40f * oneTread();
    const float flat = m.shuffle * m_run;
    c.strideBase     *= 1.0f - 0.18f * flat;
    c.stridePerSpeed *= 1.0f - 0.18f * flat;
    c.crouchDrop     *= 1.0f - m.squat;
    c.armSwingGain   *= (1.0f + m.swing * m_low) * (1.0f - 0.20f * flat);      // in a crouch the hands keep to the gait's place
    return c;
}

MoveConfig Carriage::tune(const MoveConfig& base) const {
    MoveConfig c = base;
    const Manner& m = m_now;
    c.depart    *= 1.0f - 0.35f * m.heavy - 0.15f * m.care;
    c.departRun *= 1.0f - 0.35f * m.heavy - 0.15f * m.care;
    c.coast     *= 1.0f - 0.30f * m.heavy;
    const float turn = (1.0f - 0.22f * m.heavy) * (1.0f - 0.20f * m.care);
    c.turnRateStand *= turn; c.turnRateDash *= turn; c.turnRateWalk *= turn;
    c.turnRateJog   *= turn; c.turnRateRun  *= turn;
    c.turnAccel     *= turn; c.turnAccelRun *= turn;
    return c;
}

float Carriage::stairPace() const {
    if (m_missed > 2) return 1.0f;                             // somebody else has the body: no stair known
    return 1.0f - 0.53f * oneTread() - 0.05f * saturate(m_stairs.x) * m_now.heavy;
}

float Carriage::oneTread() const {
    if (m_missed > 2) return 0.0f;
    return smoothstep01((m_now.care + 1.2f * m_now.heavy - 0.25f) / 0.55f) * saturate(m_stairs.x) * (1.0f - m_run);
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
    const float R[5] = { 0.108f * deep(BodyZone::Pelvis, m.hipsZ), 0.102f * deep(BodyZone::Belly, m.bellyZ),
                         0.128f * deep(BodyZone::Waist, waistZ), 0.120f * deep(BodyZone::Chest, m.chestZ),
                         0.090f * deep(BodyZone::Chest, m.chestZ) };
    const float W[5] = { 0.174f * wide(BodyZone::Pelvis, m.hipsX), 0.150f * wide(BodyZone::Belly, m.bellyX),
                         0.160f * wide(BodyZone::Waist, waistX), 0.144f * wide(BodyZone::Chest, m.chestX),
                         0.110f * wide(BodyZone::Chest, m.chestX) };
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
    const float thigh = 0.090f * std::max(wide(BodyZone::Thigh, m.thigh), deep(BodyZone::Thigh, m.thigh));
    for (int s = 0; s < 2; ++s) {
        const Vec3 a = pose.worldPos[(size_t)rig.thigh[s]], d = pose.worldPos[(size_t)rig.calf[s]] - a;
        // Only a thigh that hangs is in the way. On a stair it comes up before the hand, and
        // an arm that would go round it sideways ends at the height of the shoulder.
        const float hangs = smoothstep01((-d.y / std::max(length(d), 1e-3f) - 0.70f) / 0.20f);
        if (hangs <= 0.0f) continue;
        const float t = saturate(dot(p - a, d) / std::max(lengthSq(d), 1e-6f));
        worst = std::max(worst, (lerpf(thigh, 0.80f * thigh, t) + skin - length(p - (a + d * t))) * hangs);
    }
    return worst;
}

// The upper arm opens until it lies on the side of the chest and the elbow passes; the
// forearm hangs from there and opens only for what is in its own way. One angle for
// both walks like a scarecrow.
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
    const float soft = 0.022f * rig.scale * std::min(std::max(m.bellyZ, 0.0f), 1.0f);
    for (int i = 0; i < 2; ++i) {
        const float s = sideOf(i);
        const size_t u = (size_t)rig.upperarm[i], l = (size_t)rig.lowerarm[i], h = (size_t)rig.hand[i];
        const Vec3 S = pose.worldPos[u], E = pose.worldPos[l] - S, F = pose.worldPos[h] - pose.worldPos[l];
        const Vec3 H = rotate(pose.worldRot[h], Vec3(0, -0.150f * rig.handScale, 0));
        const auto at = [&](float open, float fore, int k, float& r) {
            const Quat q = Quat::axisAngle(forward, s * open), f = Quat::axisAngle(forward, s * fore);
            const Vec3 e = S + rotate(q, E);
            if (k < 2) { r = ru; return S + rotate(q, E * (k ? 0.88f : 0.70f)); }
            if (k < 5) { r = k < 4 ? lerpf(ru, rf, 0.5f * (float)(k - 1)) : lerpf(rf, rh, 0.6f); return e + rotate(f, F * (0.5f * (float)(k - 2))); }
            r = rh; return e + rotate(f, F + H * (k == 5 ? 0.5f : 1.0f));
        };
        const float held = m.armOut * w * low, heldFore = held * 0.5f;
        // An elbow the trunk has pushed aside lets the hand hang back in: the upper arm turns
        // inwards in its socket and the bent forearm goes across, until something is there.
        const float in01 = 0.70f, backMost = 0.22f;
        float need = 0.0f, fore = 0.0f, back = 0.0f;
        for (int it = 0; it < 14 && asks > 0.0f; ++it) {
            float up = 0.0f, down = 0.0f;
            for (int k = 0; k < 7; ++k) {
                float r = 0.0f;
                const Vec3 p = at(held + need, heldFore + fore, k, r);
                // Fat on fat gives way where the arm lies on the chest.
                const float in = inside(pose, p, r - (k < 3 ? soft : 0.0f));
                if (k < 3) up = std::max(up, in / std::max(length(p - S), 0.15f));
                else down = std::max(down, in / std::max(length(p - at(held + need, heldFore + fore, 2, r)), 0.12f));
            }
            if (up <= 0.002f && down <= 0.002f) break;
            // The elbow first: it takes the forearm along, and what is left is the forearm's own.
            if (up > 0.002f && need < 0.50f) {
                need = std::min(need + up * 1.1f, 0.50f);
                fore -= std::min(in01 * need, backMost) - back; back = std::min(in01 * need, backMost);
                continue;
            }
            fore += down * 0.8f;
            // A forearm does not point further out than its upper arm: then the elbow goes.
            const float over = heldFore + fore - (held + need);
            if (over > 0.0f) { fore -= over; need = std::min(need + 0.6f * over, 0.50f); }
        }
        // Down on his heels the gait has the hands between and over the knees already;
        // opened from there they would go into the thighs.
        need *= asks * low; fore *= asks * low;
        // An arm makes room as fast as an arm can and takes its time to come back:
        // after the first step it stays where the next one will want it.
        // The widest of the last step or two is kept, and one spring goes there: two springs of
        // different haste would hand each other their speed and throw the arm out.
        const float fades = std::exp(-0.5f * dt);
        m_most[i] = std::max(need, m_most[i] * fades); m_mostFore[i] = std::max(fore, lerpf(fore, m_mostFore[i], fades));
        m_open[i].step(m_most[i], 3.0f, dt);
        m_fore[i].step(m_mostFore[i], 3.0f, dt);
        const Quat upper = Quat::axisAngle(forward, s * (held + m_open[i].x * w * low)) * pose.worldRot[u];
        const Quat lower = Quat::axisAngle(forward, s * (heldFore + m_fore[i].x * w * low)) * pose.worldRot[l];
        pose.localRot[u] = conjugate(pose.worldRot[(size_t)sk.bones[u].parent]) * upper;
        pose.localRot[l] = conjugate(upper) * lower;
    }
}

// The wrist to `at`, the elbow on the side of `towards`. Both bones are turned the short
// way from where they were, so that no sleeve twists.
void Carriage::reach(int i, const Vec3& at, const Vec3& towards, Pose& pose) const {
    const HumanRig& rig = *m_rig;
    const Skeleton& sk = rig.skel;
    const Vec3 S = pose.worldPos[(size_t)rig.upperarm[i]], E = pose.worldPos[(size_t)rig.lowerarm[i]];
    const float L1 = length(E - S), L2 = length(pose.worldPos[(size_t)rig.hand[i]] - E), d = clampf(length(at - S), std::fabs(L1 - L2) + 0.01f, (L1 + L2) * 0.998f);
    const Vec3 u = normalizeSafe(at - S, Vec3(0, -1, 0)), pole = towards - S;
    const Vec3 v = normalizeSafe(pole - u * dot(pole, u), Vec3(0, 0, -1));
    const float c = clampf((L1 * L1 + d * d - L2 * L2) / (2.0f * L1 * d), -1.0f, 1.0f);
    const Vec3 e = S + u * (L1 * c) + v * (L1 * std::sqrt(std::max(0.0f, 1.0f - c * c)));
    const auto swing = [&](int bone, const Vec3& from, const Vec3& to) {
        const Vec3 a = normalizeSafe(from, Vec3(0, -1, 0)), b = normalizeSafe(to, a), x = cross(a, b);
        const float l = length(x);
        if (l > 1e-6f) pose.setWorldRot(sk, bone, Quat::axisAngle(x * (1.0f / l), std::atan2(l, dot(a, b))) * pose.worldRot[(size_t)bone]);
    };
    swing(rig.upperarm[i], E - S, e - S);
    pose.computeWorld(sk);
    const Vec3 el = pose.worldPos[(size_t)rig.lowerarm[i]];
    swing(rig.lowerarm[i], pose.worldPos[(size_t)rig.hand[i]] - el, S + u * d - el);
    pose.computeWorld(sk);
}

void Carriage::grow(float dt) {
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
}

// ---------------------------------------------------------------------------
void Carriage::update(const CarriageInput& in, const CharacterState& cs, const Locomotion& loco, float dt, Pose& pose) {
    if (!m_rig) return;
    dt = dt > 1.0e-4f ? std::min(dt, 0.1f) : 1.0e-4f;         // a NaN too
    grow(dt);
    // Back from a fall or a car: the manner comes in again, it is not there at once.
    if (m_missed > 2) { m_allow = 0.0f; m_stairs = m_load = Soft(); m_grounded = false; }
    m_missed = 0;
    m_allow = moveTowards(m_allow, in.allow > 0.5f ? 1.0f : 0.0f, dt / 0.15f);
    if (std::isfinite(in.arms)) m_arms = moveTowards(m_arms, saturate(in.arms), dt / 0.15f);
    if (std::isfinite(cs.crouch)) m_low = 1.0f - saturate(cs.crouch);

    // Whose turn it is to carry, and whether the feet stand on two heights.
    const float moving = smoothstep01(loco.gaitIntensity());
    const bool up[2] = { loco.legDebug(0).swinging, loco.legDebug(1).swinging };
    m_load.step(((up[0] ? 1.0f : 0.0f) - (up[1] ? 1.0f : 0.0f)) * moving, 2.4f, dt);
    if (std::isfinite(loco.running())) m_run = loco.running();
    // A foot not down yet since the start stands where the other one does.
    if (!m_grounded && !(up[0] && up[1])) { m_grounded = true; m_planted[0] = m_planted[1] = loco.legDebug(up[0] ? 1 : 0).contact.y; }
    for (int i = 0; i < 2; ++i) if (!up[i]) m_planted[i] = loco.legDebug(i).contact.y;
    const auto isStep = [&](float rise) { return smoothstep01((std::fabs(rise) / m_rig->legScale - 0.09f) / 0.05f); };
    float seen = isStep(m_planted[0] - m_planted[1]);
    if (m_height && moving > 0.0f && !m_now.ordinary()) {
        // From a foot behind to the plant after next, the way they go. Two steps are a stair;
        // one is a kerb and only looked at; a wall or a drop is neither.
        const Vec3 way(cs.velocity.x, 0.0f, cs.velocity.z);
        const Vec3 ahead = lengthSq(way) > 0.04f ? normalize(way) : rotate(Quat::rotY(cs.yaw), Vec3(0, 0, 1));
        const float from = -0.25f, each = 0.11f;
        float steps = 0.0f;
        float last = m_height(m_heightUser, cs.pos.x + ahead.x * from, cs.pos.z + ahead.z * from);
        for (int i = 1; i <= 12; ++i) {
            const float d = from + each * (float)i, y = m_height(m_heightUser, cs.pos.x + ahead.x * d, cs.pos.z + ahead.z * d);
            if (std::fabs(y - last) < 0.30f * m_rig->legScale) steps += isStep(y - last);
            last = y;
        }
        seen = steps <= 1.0f ? 0.25f * steps : saturate(0.25f + 0.75f * (steps - 1.0f));
    }
    seen *= moving;
    m_stairs.step(seen, seen > m_stairs.x ? 1.4f : 0.8f, dt);

    if (m_now.ordinary()) { dropArms(); return; }
    const float w = smoothstep01(m_allow);
    if (w <= 0.0f) { dropArms(); return; }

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

    // Hands that have met (a cuff pulled straight) stay together: seen from the chest.
    Vec3 wristIn[2], elbowIn[2]; Quat palmIn[2];
    for (int i = 0; i < 2; ++i) {
        const Quat in01 = conjugate(chestWas); const Vec3 c = pose.worldPos[(size_t)rig.chest];
        wristIn[i] = rotate(in01, pose.worldPos[(size_t)rig.hand[i]] - c); elbowIn[i] = rotate(in01, pose.worldPos[(size_t)rig.lowerarm[i]] - c);
        palmIn[i] = in01 * pose.worldRot[(size_t)rig.hand[i]];
    }
    // Known early and forgotten late: the way between the two is one of time, not of place.
    const float meeting = smoothstep01((0.62f - length(wristIn[1] - wristIn[0]) / rig.scale) / 0.12f) * smoothstep01((std::min(wristIn[0].z, wristIn[1].z) / rig.scale - 0.04f) / 0.10f);
    m_met.step(meeting * (1.0f - moving), meeting > m_met.x ? 4.0f : 1.8f, dt);
    const float met = saturate(m_met.x);

    // ---- hips
    const float sway = m.sway * s * lerpf(1.0f, 0.55f + 0.35f * m.shuffle, run) * (1.0f + 0.25f * stairs) * lerpf(0.3f, 1.0f, low) * w;
    Vec3& hips = pose.localPos[(size_t)rig.pelvis];
    hips.x += m.shift * k * s * lerpf(1.0f, 0.4f, run) * w;
    hips.y -= (m.bend * low + m.spring * moving * (1.0f - run) * (1.0f - s * s)) * k * w;
    const float tip = m.hipDrop * s * lerpf(1.0f, 1.2f, run) * low * w;
    const float turn = m.hipTurn * clampf(quatYawOf(unface * pose.worldRot[(size_t)rig.pelvis]), -0.25f, 0.25f) * saturate(cs.speed / 0.8f) * low * w;
    pose.localRot[(size_t)rig.pelvis] = Quat::rotY(turn) * qLeanRight(0.08f * sway - tip) * pose.localRot[(size_t)rig.pelvis];

    // ---- trunk: over the foot, bent with the years, leaning back against a belly;
    // the shoulders of a broad back turn with all of the chest
    const float climb = 0.10f * stairs * std::max(m.care, 0.5f * m.heavy);
    const float turnWas = clampf(quatYawOf(unface * chestWas), -0.35f, 0.35f);
    const float girdle = m.girdle * turnWas * saturate(cs.speed / 0.8f) * low * w;
    const float back = (climb - m.leanBack * low) * w, stoop = m.stoop * low * w;
    const int bones[3] = { rig.spine1, rig.spine2, rig.chest };
    const float bent[3] = { 0.10f, 0.45f, 0.45f }, level[3] = { 0.90f, 0.20f, -0.10f };      // the loins take up what the hips tip
    for (int i = 0; i < 3; ++i) {
        Quat& q = pose.localRot[(size_t)bones[i]];
        q = Quat::rotY((girdle - turn) / 3.0f) * qPitchFwd(back / 3.0f + stoop * bent[i]) * qLeanRight(0.92f / 3.0f * sway + tip * level[i]) * q;
    }

    // The old and the heavy jog without throwing their heels up: a foot in the air flies
    // lower by a share of the air under its sole, so it leaves and lands as it did.
    const float shuffle = 0.62f * m.shuffle * run * w;
    if (shuffle > 0.0f) for (int i = 0; i < 2; ++i)
        if (up[i]) ankle[i].y -= shuffle * std::max(loco.legDebug(i).contact.y - std::max(m_planted[0], m_planted[1]), 0.0f);

    // On a stair the foot of who takes them one by one clears the edge and no more: what the
    // gait lifts over a hand's breadth above the next tread is mostly left out.
    const float edge = oneTread() * w;
    if (edge > 0.0f) for (int i = 0; i < 2; ++i) if (up[i]) {
        const float over = loco.legDebug(i).contact.y - std::max(m_planted[0], m_planted[1]) - 0.245f * k;
        if (over > 0.0f) ankle[i].y -= edge * 0.85f * over * over / (over + 0.05f);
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
        const Quat add = facing * qPitchFwd(0.12f * stoop + 0.32f * stairs * m.care * w) * qLeanRight(0.30f * sway) * unface;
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
        const Quat swung = facing * Quat::rotY(girdle) * unface;
        for (int i = 0; i < 2; ++i) {
            Quat& q = pose.localRot[(size_t)rig.upperarm[i]];
            const Quat above = pose.worldRot[(size_t)rig.clav[i]];
            q = slerp(q, conjugate(above) * (swung * armWas[i]), hold);
        }
        pose.computeWorld(sk);
        arms(w * hold, low, dt, pose);
        pose.computeWorld(sk);
        if (met * hold > 0.0f) {
            const Quat chest = pose.worldRot[(size_t)rig.chest]; const Vec3 c = pose.worldPos[(size_t)rig.chest];
            const Vec3 out(0, 0, 0.110f * std::max(m.bellyZ, 0.0f) * rig.scale);        // in front of what is there
            for (int i = 0; i < 2; ++i) {
                const Vec3 to = c + rotate(chest, wristIn[i] + out);
                const Vec3 elbows = c + rotate(chest, elbowIn[i] + Vec3(sideOf(i) * 0.14f * std::max(m.chestX, 0.0f) * rig.scale, 0, 0));
                reach(i, lerp(pose.worldPos[(size_t)rig.hand[i]], to, met * hold), lerp(pose.worldPos[(size_t)rig.lowerarm[i]], elbows, met * hold), pose);
                pose.setWorldRot(sk, rig.hand[i], slerp(pose.worldRot[(size_t)rig.hand[i]], chest * palmIn[i], met * hold));
            }
        }
    }
    pose.computeWorld(sk);
}

// ---------------------------------------------------------------------------
//  Sitting. Thick thighs lie side by side and not in each other, a belly comes to rest
//  between them, and the hands lie on top of what is there now.
// ---------------------------------------------------------------------------
void Carriage::seat(float dt, Pose& pose) {
    if (!m_rig) return;
    dt = dt > 1.0e-4f ? std::min(dt, 0.1f) : 1.0e-4f;         // a NaN too
    grow(dt);
    m_missed = 0;
    m_allow = moveTowards(m_allow, 1.0f, dt / 0.15f);
    if (m_now.ordinary()) { dropArms(); return; }
    const HumanRig& rig = *m_rig;
    const Skeleton& sk = rig.skel;
    const Manner& m = m_now;
    const Quat facing = Quat::rotY(quatYawOf(pose.worldRot[(size_t)rig.pelvis]));
    const Vec3 right = rotate(facing, Vec3(1, 0, 0)), up(0, 1, 0);
    const float k = rig.scale, more = std::max(m.thigh, 0.0f), belly = std::max(m.bellyZ, 0.0f);
    float lies[2]; Vec3 hand[2], elbow[2]; Quat palm[2];
    for (int i = 0; i < 2; ++i) {
        const Vec3 d = pose.worldPos[(size_t)rig.calf[i]] - pose.worldPos[(size_t)rig.thigh[i]];
        lies[i] = smoothstep01((0.75f + d.y / std::max(length(d), 1e-3f)) / 0.55f);
        hand[i] = pose.worldPos[(size_t)rig.hand[i]]; elbow[i] = pose.worldPos[(size_t)rig.lowerarm[i]]; palm[i] = pose.worldRot[(size_t)rig.hand[i]];
    }
    // A seat of flesh is thicker: the bones sit higher and further from the back of the chair.
    Vec3 knee0[2], ankle0[2]; Quat sole[2];
    for (int i = 0; i < 2; ++i) { knee0[i] = pose.worldPos[(size_t)rig.calf[i]]; ankle0[i] = pose.worldPos[(size_t)rig.foot[i]]; sole[i] = pose.worldRot[(size_t)rig.foot[i]]; }
    const float on = std::min(lies[0], lies[1]);
    pose.localPos[(size_t)rig.root] += (up * (0.080f * more) + rotate(facing, Vec3(0, 0, 1)) * (0.070f * std::max(m.hipsZ, 0.0f))) * (k * on);
    pose.localRot[(size_t)rig.spine1] = pose.localRot[(size_t)rig.spine1] * Quat::rotX(0.28f * std::max(m.chestZ, 0.0f) * on);
    // An old back is as round on a chair as off it; the face looks ahead all the same.
    const float stoop = m.stoop * smoothstep01(m_allow);
    pose.localRot[(size_t)rig.spine2] = pose.localRot[(size_t)rig.spine2] * Quat::rotX(0.50f * stoop);
    pose.localRot[(size_t)rig.chest] = pose.localRot[(size_t)rig.chest] * Quat::rotX(0.50f * stoop);
    pose.localRot[(size_t)rig.neck] = pose.localRot[(size_t)rig.neck] * Quat::rotX(-0.20f * std::max(m.chestZ, 0.0f) * on - 0.50f * stoop);
    pose.localRot[(size_t)rig.head] = pose.localRot[(size_t)rig.head] * Quat::rotX(-0.38f * stoop);
    pose.computeWorld(sk);
    for (int i = 0; i < 2; ++i) {
        const Vec3 H = pose.worldPos[(size_t)rig.thigh[i]], A = ankle0[i], K = knee0[i];
        const Vec3 u = normalizeSafe(A - H, Vec3(0, -1, 0));
        const float L1 = length(pose.worldPos[(size_t)rig.calf[i]] - H), L2 = length(pose.worldPos[(size_t)rig.foot[i]] - pose.worldPos[(size_t)rig.calf[i]]);
        const float d = std::min(length(A - H), (L1 + L2) * 0.999f), c = clampf((L1 * L1 + d * d - L2 * L2) / (2.0f * L1 * std::max(d, 1e-3f)), -1.0f, 1.0f);
        const Vec3 mid = H + u * (L1 * c);
        const float r = L1 * std::sqrt(std::max(1.0f - c * c, 0.0f));
        // The knee goes round the line from hip to ankle by the flesh there is, and the foot stays.
        const float out = std::min((0.150f * more + 0.030f * belly) * k * lies[i], 0.5f * r);
        const Vec3 was = (K - H) - u * dot(K - H, u);
        const Vec3 v = normalizeSafe(normalizeSafe(was, up) * std::sqrt(std::max(r * r - out * out, 0.0f)) + (right - u * dot(right, u)) * (sideOf(i) * out), up);
        const Vec3 knee = mid + v * r;
        pose.setWorldRot(sk, rig.thigh[i], boneLook(normalizeSafe(knee - H, Vec3(0, -1, 0)), v));
        pose.setWorldRot(sk, rig.calf[i], boneLook(normalizeSafe(A - knee, Vec3(0, -1, 0)), v));
        pose.setWorldRot(sk, rig.foot[i], sole[i]);
        // The hand that lay on this thigh goes with it: out with the knee, up by the flesh.
        const float along = saturate(dot(hand[i] - H, K - H) / std::max(lengthSq(K - H), 1e-6f));
        hand[i] += (knee - K) * along + up * (0.060f * more * k * lies[i]);
    }
    pose.computeWorld(sk);
    // The arms hang by the trunk until the hands are down, then the hands say where they are.
    const float down = std::min(lies[0], lies[1]);
    arms(1.0f - down, 1.0f, dt, pose);
    pose.computeWorld(sk);
    if (down > 0.0f) for (int i = 0; i < 2; ++i) {
        const Vec3 at = lerp(pose.worldPos[(size_t)rig.hand[i]], hand[i], down);
        const Vec3 elbows = lerp(pose.worldPos[(size_t)rig.lowerarm[i]], elbow[i], down) + right * (sideOf(i) * 0.20f * (std::max(m.chestX, 0.0f) + 0.5f * std::max(m.bellyX, 0.0f)) * k * down);
        reach(i, at, elbows, pose);
        pose.setWorldRot(sk, rig.hand[i], palm[i]);
    }
    pose.computeWorld(sk);
}

} // namespace pm
