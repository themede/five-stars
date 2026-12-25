#include "MuscleWork.h"
#include "BodyPlan.h"

namespace pm {

namespace {

const BellyPlace kPlaces[kBellies] = {
    { 9,  Vec3(-0.172f, 1.285f,  0.040f), Vec3(0.052f, 0.085f, 0.050f), kUpperArmMuscles, .0052f },
    { 14, Vec3( 0.172f, 1.285f,  0.040f), Vec3(0.052f, 0.085f, 0.050f), kUpperArmMuscles, .0052f },
    { 9,  Vec3(-0.178f, 1.310f, -0.042f), Vec3(0.055f, 0.095f, 0.050f), kUpperArmMuscles, .0040f },
    { 14, Vec3( 0.178f, 1.310f, -0.042f), Vec3(0.055f, 0.095f, 0.050f), kUpperArmMuscles, .0040f },
    { 10, Vec3(-0.176f, 1.075f,  0.010f), Vec3(0.060f, 0.080f, 0.060f), kForearmMuscles,  .0026f },
    { 15, Vec3( 0.176f, 1.075f,  0.010f), Vec3(0.060f, 0.080f, 0.060f), kForearmMuscles,  .0026f },
    { 9,  Vec3(-0.205f, 1.400f,  0.000f), Vec3(0.055f, 0.075f, 0.080f), kShoulderMuscles, .0035f },
    { 14, Vec3( 0.205f, 1.400f,  0.000f), Vec3(0.055f, 0.075f, 0.080f), kShoulderMuscles, .0035f },
    { 4,  Vec3(-0.090f, 1.345f,  0.095f), Vec3(0.085f, 0.080f, 0.070f), kChestMuscles,    .0036f },
    { 4,  Vec3( 0.090f, 1.345f,  0.095f), Vec3(0.085f, 0.080f, 0.070f), kChestMuscles,    .0036f },
    { 18, Vec3(-0.100f, 0.670f,  0.055f), Vec3(0.080f, 0.150f, 0.075f), kThighMuscles,    .0050f },
    { 22, Vec3( 0.100f, 0.670f,  0.055f), Vec3(0.080f, 0.150f, 0.075f), kThighMuscles,    .0050f },
    { 1,  Vec3(-0.080f, 0.930f, -0.090f), Vec3(0.090f, 0.100f, 0.080f), kGluteMuscles,    .0045f },
    { 1,  Vec3( 0.080f, 0.930f, -0.090f), Vec3(0.090f, 0.100f, 0.080f), kGluteMuscles,    .0045f },
    { 19, Vec3(-0.095f, 0.360f, -0.045f), Vec3(0.062f, 0.090f, 0.055f), kCalfMuscles,     .0046f },
    { 23, Vec3( 0.095f, 0.360f, -0.045f), Vec3(0.062f, 0.090f, 0.055f), kCalfMuscles,     .0046f },
    { 18, Vec3(-0.095f, 0.660f, -0.060f), Vec3(0.080f, 0.150f, 0.075f), kThighMuscles,    .0042f },
    { 22, Vec3( 0.095f, 0.660f, -0.060f), Vec3(0.080f, 0.150f, 0.075f), kThighMuscles,    .0042f },
    { 4,  Vec3(-0.125f, 1.230f, -0.065f), Vec3(0.070f, 0.130f, 0.080f), kBackMuscles,     .0042f },
    { 4,  Vec3( 0.125f, 1.230f, -0.065f), Vec3(0.070f, 0.130f, 0.080f), kBackMuscles,     .0042f },
};

constexpr float kGravity = 9.81f, kSmooth = .045f, kMostAccel = 260.0f, kCutSpeed = 18.0f;

bool finite(const Vec3& v) { return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z); }
Vec3 row(const Mat4& m, int i) { return Vec3(m.m[i][0], m.m[i][1], m.m[i][2]); }
float past(float v) { return std::max(v, 0.0f); }
// Thickness against effort: most of it comes in the first third (ultrasound, Hodges et al. 2003). Below a twelfth nothing shows.
float seen(float pull) { return (1.0f - std::exp(-3.5f * std::max(pull - .08f, 0.0f))) / .96f; }

} // namespace

// Muscle of a woman against a man of the same height and the same FigureShape, by group: Fitness.cpp, after Janssen 2000.
// What size alone explains is taken out, or it would count twice. Miller 1993: arms 52, legs 66 percent of his strength.
const float kHers[kMuscleGroups] = { .80f, .68f, .66f, .74f, .63f, .65f, .80f, .82f, .85f, .88f };

const BellyPlace& bellyPlace(int belly) { return kPlaces[belly]; }

// The acceleration of the smoothed speed: the same at any frame rate, and no single frame can spike it.
Vec3 MuscleWork::follow(Point& p, const Vec3& now, float dt) {
    p.speed = (now - p.at) / dt; p.at = now;
    if (m_seen == 1) p.slow = p.speed;
    const Vec3 gap = p.speed - p.slow;
    const Vec3 a = gap * ((1.0f - std::exp(-dt / kSmooth)) / dt);
    p.slow += a * dt;
    const float most = lengthSq(a);
    return most > sq(kMostAccel) ? a * (kMostAccel / std::sqrt(most)) : a;
}

void MuscleWork::update(const FigureShape& shape, const Mat4* bones, int count, float dt, const MuscleLoad& load, float female) {
    if (!(dt > 0.0f) || !bones || count <= 24) return;
    static const BodyPlan plan = referencePlan();
    const float elbowY = plan.shoulderY - plan.upperArm, wristY = elbowY - plan.forearm;
    Vec3 S[2], E[2], W[2], H[2], K[2], A[2], B[2];
    const Vec3 hip = transformPoint(bones[1], Vec3(0, plan.pelvisY, 0)), chest = transformPoint(bones[4], Vec3(0, plan.neckY, 0));
    bool good = finite(hip) && finite(chest), jumped = false;
    for (int i = 0; i < 2; ++i) {
        const float s = i ? 1.0f : -1.0f; const int arm = i ? 14 : 9, leg = i ? 22 : 18;
        S[i] = transformPoint(bones[arm], Vec3(s * plan.shoulderX, plan.shoulderY, 0));
        E[i] = transformPoint(bones[arm + 1], Vec3(s * plan.shoulderX, elbowY, 0));
        W[i] = transformPoint(bones[arm + 2], Vec3(s * plan.shoulderX, wristY, 0));
        H[i] = transformPoint(bones[leg], Vec3(s * plan.hipX, plan.hipY, 0));
        K[i] = transformPoint(bones[leg + 1], Vec3(s * plan.hipX, plan.kneeY, 0));
        A[i] = transformPoint(bones[leg + 2], Vec3(s * plan.hipX, plan.ankleY, 0));
        B[i] = transformPoint(bones[leg + 2], Vec3(s * plan.hipX, plan.ballY, plan.ballZ));
        good = good && finite(S[i]) && finite(E[i]) && finite(W[i]) && finite(H[i]) && finite(K[i]) && finite(A[i]) && finite(B[i]);
    }
    if (!good) return;
    if (m_seen > 1) jumped = !(lengthSq((hip - m_hip.at) / dt - m_hip.speed) < sq(kCutSpeed));
    if (dt > .25f || jumped || m_seen == 0) {
        reset();
        m_hip.at = hip; for (int i = 0; i < 2; ++i) { m_hand[i].at = W[i]; m_foot[i].at = B[i]; }
        m_seen = 1;
        return;
    }
    const Vec3 g(0, kGravity, 0), up(0, 1, 0);
    const Vec3 hipA = follow(m_hip, hip, dt);
    Vec3 handA[2], footA[2]; for (int i = 0; i < 2; ++i) { handA[i] = follow(m_hand[i], W[i], dt); footA[i] = follow(m_foot[i], B[i], dt); }
    const bool first = m_seen == 1;
    m_seen = 2;

    const float size = std::max(length(row(bones[1], 1)), .2f);
    const float she = saturate(female);
    const auto strong = [&](int group) { return (.7f + .6f * clampf(shape.muscle[group], 0, kMaxMuscle)) * lerpf(1.0f, kHers[group], she); };
    // Against what is ordinary for the height: a heavy man carries more on the same legs. And small limbs are weak.
    const float heavy = clampf(load.mass / (23.0f * sq(1.79f * size)), .6f, 2.2f), limb = clampf(size * size * size, .1f, 1.6f);
    float pull[kBellies] = {}, shorter[kBellies] = {};

    // The legs. A foot that does not travel carries; falling, nobody carries anything.
    const float weight = clampf((hipA.y + kGravity) / kGravity, 0.0f, 3.5f) * (1.0f - saturate(load.carried));
    const float slow = std::min(length(m_foot[0].slow), length(m_foot[1].slow)), low = std::min(A[0].y, A[1].y);
    const float stands = smoothstep01((hip.y - low - .20f * size) / (.25f * size));      // lying and sitting on the ground: no
    const Vec3 face = normalizeSafe(row(bones[1], 2) * Vec3(1, 0, 1), Vec3(0, 0, 1));
    float on[2]; for (int i = 0; i < 2; ++i) on[i] = 1.0f - .98f * smoothstep01((length(m_foot[i].slow) - slow - .5f) / 1.1f);
    for (int i = 0; i < 2; ++i) {
        const float bears = heavy * weight * stands * on[i] / (on[0] + on[1]);
        const float heel = saturate((A[i].y - B[i].y - (plan.ankleY - plan.ballY) * size) / (.07f * size));
        const Vec3 under = lerp(A[i], B[i], .45f + .55f * heel);
        pull[kQuadL + i]  = bears * past(dot(K[i] - under, face)) / (.28f * size * strong(kThighMuscles));
        pull[kGluteL + i] = bears * past(dot(under - H[i], face)) / (.34f * size * strong(kGluteMuscles));
        pull[kCalfL + i]  = bears * (.10f + .80f * heel) / strong(kCalfMuscles);
        shorter[kCalfL + i] = heel * stands;
        // The shin in the air: thrown forward by the front of the thigh, caught by the back of it (late swing).
        const Vec3 atKnee = cross((A[i] - K[i]) * .6f, (footA[i] * .6f + g) * (.061f * load.mass));       // de Leva 1996: shank with foot
        const float ext = -dot(atKnee, normalizeSafe(row(bones[i ? 23 : 19], 0), Vec3(1, 0, 0))) * (1.0f - on[i]) * (1.0f - .8f * saturate(load.carried));
        pull[kQuadL + i] += past(ext - 8.0f * limb) / (150.0f * limb * strong(kThighMuscles));
        pull[kHamL + i] = .65f * pull[kGluteL + i] + past(-ext - 8.0f * limb) / (90.0f * limb * strong(kThighMuscles));
    }

    // The arms: what the elbow and the shoulder must hold to move the hand as it moves.
    const Vec3 ahead = normalizeSafe(row(bones[4], 2), Vec3(0, 0, 1)), across = normalizeSafe(row(bones[4], 0), Vec3(1, 0, 0)), spine = normalizeSafe(row(bones[4], 1), up);
    for (int i = 0; i < 2; ++i) {
        const Vec3 fore = W[i] - E[i], whole = W[i] - S[i];
        const float bend = std::acos(clampf(dot(normalizeSafe(E[i] - S[i], up * -1.0f), normalizeSafe(fore, up * -1.0f)), -1.0f, 1.0f));
        const float foreMass = .022f * load.mass, armMass = .049f * load.mass;                    // de Leva 1996: forearm with hand, whole arm
        // Water holds a hand back by its speed: an open palm of .015 m2 with a drag of 1.5.
        Vec3 drag = m_hand[i].slow * (-11.0f * saturate(load.water) * length(m_hand[i].slow));
        if (lengthSq(drag) > sq(150.0f)) drag = normalize(drag) * 150.0f;
        const Vec3 inHand = (handA[i] + g * (1.0f - .9f * saturate(load.water))) * load.held[i] - load.push[i] - drag;
        const Vec3 atElbow = cross(fore * .6f, (handA[i] * .6f + g) * foreMass) + cross(fore * 1.25f, inHand);
        const Vec3 atShoulder = cross(whole * .5f, (handA[i] * .5f + g) * armMass) + cross(whole * 1.1f, inHand);
        const float flex = -dot(atElbow, normalizeSafe(row(bones[i ? 15 : 10], 0), Vec3(1, 0, 0)));    // about the hinge: + bends
        const float arm = limb * strong(kUpperArmMuscles);
        // A muscle that shortens fast has to be driven far harder than the load says (Hill): what throws a blow.
        const float opens = clampf((m_bend[i] - bend) / dt, -40.0f, 40.0f); m_bend[i] = bend;
        if (!first) m_open[i] += (opens - m_open[i]) * (1.0f - std::exp(-dt / .025f));
        pull[kBicepsL + i]  = past(flex) / (55.0f * arm) + past(-m_open[i] - 2.5f) / 16.0f;
        pull[kTricepsL + i] = past(-flex) / (45.0f * arm) + past(m_open[i] - 2.5f) / 16.0f;
        pull[kDeltoidL + i] = length(atShoulder) / (65.0f * limb * strong(kShoulderMuscles));
        const Vec3 drive = handA[i] * (.5f * armMass) + inHand;
        pull[kPecL + i] = past(.6f * dot(drive, ahead) + dot(drive, across) * (i ? -1.0f : 1.0f)) / (260.0f * limb * strong(kChestMuscles));
        // Pulled up on the hands: the broad muscle of the back brings the arm down to the side.
        pull[kLatL + i] = past(-dot(inHand, spine)) * smoothstep01((dot(W[i] - S[i], spine) + .15f * size) / (.3f * size)) / (420.0f * limb * strong(kBackMuscles));
        pull[kForearmL + i] = std::max({ .75f * saturate(load.grip[i]), .5f * saturate(pull[kBicepsL + i]), length(inHand) / 420.0f });
        shorter[kBicepsL + i] = smoothstep01((bend - .25f) / 1.9f);
    }
    // The trunk holds itself up when it leans.
    const Vec3 lean = chest - hip;
    const float core = saturate(length(lean - up * lean.y) / (.45f * size) * std::min(weight, 1.5f) * .7f + .25f * std::max(load.grip[0], load.grip[1]));

    // A muscle takes a twentieth of a second to tighten and longer to let go.
    const auto ease = [dt](float& v, float to) { v += (to - v) * (1.0f - std::exp(-dt / (to > v ? .05f : .14f))); };
    ease(m_core, core);
    // The same number on the scale of fat is more of it on her: as a man would have to be to carry the same share.
    const float fat = lerpf(shape.fat, .22f + 1.2f * shape.fat, she), over = 1.0f + .35f * past(shape.muscle[kUpperArmMuscles] - .5f), bare = 1.0f - .7f * saturate(fat / over / 1.3f);            // under fat it is felt more than seen
    for (int b = 0; b < kBellies; ++b) {
        const BellyPlace& p = kPlaces[b];
        ease(m_pull[b], saturate(pull[b])); ease(m_short[b], shorter[b]);
        const bool shortens = b <= kBicepsR || b == kCalfL || b == kCalfR;
        const float worked = seen(m_pull[b]), how = shortens ? .4f * m_short[b] + .6f * worked : worked;
        m_rise[b] = std::min(p.thick * std::sqrt(lerpf(1.0f, kHers[p.group], she)) * (.4f + 1.2f * clampf(shape.muscle[p.group], 0, kMaxMuscle)) * bare * how, kBulgeRange);
        m_pose.belly[b] = (uint8_t)(m_rise[b] / kBulgeRange * 255.0f + .5f);
    }
    m_zone[kBelly] = m_core;
    for (int i = 0; i < 2; ++i) {
        m_zone[kBreastL + i] = .4f * m_pull[kPecL + i];                    // it hangs in front of the muscle
        m_zone[kButtockL + i] = m_pull[kGluteL + i];
        m_zone[kThighL + i] = std::max(m_pull[kQuadL + i], m_pull[kHamL + i]);
        m_zone[kArmL + i] = std::max(m_pull[kBicepsL + i], m_pull[kTricepsL + i]);
    }
}

} // namespace pm
