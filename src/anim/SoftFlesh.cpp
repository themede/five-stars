#include "SoftFlesh.h"

namespace pm {

namespace {

// Bones by their fixed numbers (docs/skeleton/rig.md). Radii end where the flesh
// does, so that a vertex on the far side of the limb or the trunk stays put.
const FleshPlace kPlaces[kFleshZones] = {
    { 2,  Vec3( 0.000f, 0.985f,  0.095f), Vec3(0.170f, 0.220f, 0.140f) },
    { 4,  Vec3(-0.078f, 1.305f,  0.105f), Vec3(0.088f, 0.095f, 0.100f) },
    { 4,  Vec3( 0.078f, 1.305f,  0.105f), Vec3(0.088f, 0.095f, 0.100f) },
    { 1,  Vec3(-0.080f, 0.925f, -0.095f), Vec3(0.110f, 0.125f, 0.110f) },
    { 1,  Vec3( 0.080f, 0.925f, -0.095f), Vec3(0.110f, 0.125f, 0.110f) },
    { 18, Vec3(-0.095f, 0.740f,  0.000f), Vec3(0.150f, 0.180f, 0.150f) },
    { 22, Vec3( 0.095f, 0.740f,  0.000f), Vec3(0.150f, 0.180f, 0.150f) },
    { 9,  Vec3(-0.180f, 1.310f, -0.015f), Vec3(0.090f, 0.115f, 0.090f) },
    { 14, Vec3( 0.180f, 1.310f, -0.015f), Vec3(0.090f, 0.115f, 0.090f) },
    { 6,  Vec3(-0.047f, 1.634f,  0.060f), Vec3(0.032f, 0.036f, 0.042f) },
    { 6,  Vec3( 0.047f, 1.634f,  0.060f), Vec3(0.032f, 0.036f, 0.042f) },
};

constexpr float kGravity = 9.81f;
constexpr float kCutAccel = 160.0f;      // m/s^2: past this it is the picture that jumped, not the person
constexpr float kCutSpeed = 18.0f;       // m/s of change inside one frame: a teleport

Vec3 capped(const Vec3& v, float most) {
    const float d = lengthSq(v);
    return d > most * most ? v * (most / std::sqrt(d)) : v;
}

bool finite(const Vec3& v) { return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z); }

} // namespace

const FleshPlace& fleshPlace(int zone) { return kPlaces[zone]; }

Vec3 fromZone(const Vec3& at, const Vec3& r, const Vec3& p) {
    Vec3 d((p.x - at.x) / r.x, (p.y - at.y) / r.y, (p.z - at.z) / r.z);
    if (std::fabs(at.z) > .03f && at.y < 1.5f && d.z * at.z > 0) d.z = 0;
    // Thigh, arm, shoulder: past some way from the middle the reach round the limb does not count either, so a thick one moves whole.
    if (std::fabs(at.z) <= .03f && at.x != 0 && at.y < 1.5f) {
        const float out = std::sqrt(d.x * d.x + d.z * d.z), most = at.y < .9f ? .57f : at.y > 1.36f ? .35f : .5f;
        if (out > most) { d.x *= most / out; d.z *= most / out; }
    }
    if (at.x == 0 && d.y < 0) d.y *= 1.65f;                  // the belly: held above, free at its lower edge
    return d;
}

Vec3 zoneSlope(const Vec3& at, const Vec3& r, const Vec3& p) {
    const Vec3 d = fromZone(at, r, p), raw((p.x - at.x) / r.x, (p.y - at.y) / r.y, (p.z - at.z) / r.z);
    return Vec3(std::fabs(raw.x - d.x) < 1e-5f ? d.x / r.x : 0.0f, d.y / r.y * (at.x == 0 && d.y < 0 ? 1.65f : 1.0f), std::fabs(raw.z - d.z) < 1e-5f ? d.z / r.z : 0.0f);
}

uint32_t FleshPose::pack(const Vec3& m) {
    const auto ten = [](float v) { return (uint32_t)(512 + (int)std::lround(clampf(v / kFleshRange, -1.0f, 1.0f) * 511.0f)); };
    return ten(m.x) | (ten(m.y) << 10) | (ten(m.z) << 20);
}

Vec3 FleshPose::unpack(uint32_t b) {
    const auto metres = [](uint32_t v) { return ((float)(v & 1023u) - 512.0f) / 511.0f * kFleshRange; };
    return Vec3(metres(b), metres(b >> 10), metres(b >> 20));
}

FleshBody fleshBody(const FigureShape& s, float female, float hold, const float* tense, float age) {
    // man, woman: how much of the fat settles here; hips: and how that shifts with fatPlace. limit: the travel of a
    // very stout body, metres. ride: a limb and a head are thrown about harder than the trunk and hold their flesh tighter.
    struct Kind { float man, woman, hips, limit, ride; };
    static const Kind belly   = { 1.00f, 0.80f, -.45f, .034f, 1.0f },  breast = { 0.42f, 1.55f, -.05f, .039f, 1.0f },
                      buttock = { 0.75f, 1.10f,  .40f, .030f, .9f }, thigh  = { 0.60f, 0.85f,  .40f, .021f, .55f },
                      arm     = { 0.55f, 0.95f,  .00f, .015f, .40f }, cheek = { 0.70f, 0.75f, .00f, .0055f, .14f };
    static const Kind* const kinds[kFleshZones] = { &belly, &breast, &breast, &buttock, &buttock, &thigh, &thigh, &arm, &arm, &cheek, &cheek };
    const float old = smoothstep01((age - 50.0f) / 30.0f), girl = smoothstep01((age - 11.0f) / 6.0f);
    FleshBody b;
    for (int z = 0; z < kFleshZones; ++z) {
        const Kind& k = *kinds[z];
        const float own = clampf(s.fat, 0, kMaxFat) + .12f * old;
        // Hips and thighs of a lean woman are not those of a lean man: she keeps some there whatever she does.
        const float keeps = z >= kButtockL && z <= kThighR ? (z <= kButtockR ? .17f : .14f) * saturate(female) * girl * (1.0f - smoothstep01((own - .2f) / .4f)) : 0.0f;
        // A woman has breasts at any weight: gland and fat of their own, more of it when she is stout.
        const float hers = z == kBreastL || z == kBreastR ? saturate(female) * girl : 0.0f;       // hers never stops growing with her weight
        const float fat = z == kBreastL || z == kBreastR ? lerpf(own * k.man, own * lerpf(k.man, k.woman - .35f, girl) + .58f * girl, saturate(female))
                        : own * lerpf(k.man, k.woman, saturate(female)) * (1.0f + k.hips * clampf(s.fatPlace, -1, 1)) + keeps;
        const float soft = lerpf(saturate(fat / 1.5f), fat / (fat + .56f), hers);
        const float work = tense ? saturate(tense[z]) : 0.0f;
        const float free = (1.0f - .75f * saturate(hold)) * (1.0f - .8f * work * (1.0f - .6f * soft));
        // A trained trunk is a tight wall with much of the fat behind it: it goes along as one piece.
        const int under = z == kBelly ? kCoreMuscles : z == kButtockL || z == kButtockR ? kGluteMuscles : z == kThighL || z == kThighR ? kThighMuscles : kUpperArmMuscles;
        const float firm = z == kBreastL || z == kBreastR || z >= kCheekL ? 0.0f : (z == kBelly ? 1.0f : .5f) * saturate((s.muscle[under] - .6f) / 1.4f);
        FleshBody::Zone& o = b.zone[z];
        // Fat on a big muscle rides on something firm. 3 Hz is a heavy belly, 9 Hz a muscle.
        o.hertz = lerpf(9.0f, 3.1f, std::sqrt(soft)) * (z >= kCheekL ? 1.5f : 1.0f) * (1.0f + .35f * work + .25f * saturate(hold)) * (1.0f - .10f * old) * (1.0f + .35f * firm);
        o.damping = lerpf(.50f, .30f, soft) + .12f * saturate(hold);
        o.gain = k.ride * free * smoothstep01(fat / .9f) * (1.0f - .45f * firm);
        o.limit = k.limit * free * (.12f + .88f * lerpf(smoothstep01(fat / 1.4f), fat / (fat + .33f), hers)) * (1.0f - .35f * firm);
    }
    b.wide = 1.0f + .32f * smoothstep01((clampf(s.fat, 0, kMaxFat) - .5f) / 1.3f);
    return b;
}

void SoftFlesh::update(const FleshBody& body, const Mat4* bones, int count, float dt, float water) {
    if (!(dt > 0.0f) || !bones || count <= 22) return;
    const bool pause = dt > .25f;                                   // a hitch or a loading screen
    bool jumped = false;
    Vec3 now[kFleshZones], move[kFleshZones];
    for (int z = 0; z < kFleshZones; ++z) {
        now[z] = transformPoint(bones[kPlaces[z].bone], kPlaces[z].at);
        move[z] = (now[z] - m_mass[z].at) / dt;
        if (!finite(now[z])) return;                                // keep what we have: it is not ours to repair
        if (m_seen > 1 && !(lengthSq(move[z] - m_mass[z].move) < sq(kCutSpeed))) jumped = true;
    }
    if (pause || jumped || m_seen == 0) {
        reset();
        for (int z = 0; z < kFleshZones; ++z) m_mass[z].at = now[z];
        m_seen = 1;
        return;
    }
    const bool first = m_seen == 1;
    m_seen = 2;
    m_pose.on = 1u + (uint32_t)(1000.0f * clampf(body.wide - 1.0f, 0, 1));
    // Somebody who lies has something under him: his flesh rests on it and does not hang through it.
    const Vec3 trunk = normalizeSafe(Vec3(bones[2].m[1][0], bones[2].m[1][1], bones[2].m[1][2]), Vec3(0, 1, 0));
    const float pulls = (1.0f - saturate(water)) * (.15f + .85f * smoothstep01((std::fabs(trunk.y) - .15f) / .35f));
    for (int z = 0; z < kFleshZones; ++z) {
        const FleshBody::Zone& k = body.zone[z];
        Mass& m = m_mass[z];
        const Mat4& bone = bones[kPlaces[z].bone];
        Vec3 axis[3]; float size[3];
        for (int i = 0; i < 3; ++i) {
            axis[i] = Vec3(bone.m[i][0], bone.m[i][1], bone.m[i][2]);
            size[i] = std::max(length(axis[i]), 1e-4f);
            axis[i] = axis[i] / size[i];
        }
        // The bone changed its speed, the flesh did not.
        if (!first) m.speed -= capped(move[z] - m.move, kCutAccel * dt);
        m.move = move[z]; m.at = now[z];

        // It was modelled standing: only the change of the weight's direction pulls. Then the exact damped swing.
        const float w = TWO_PI * k.hertz, d = k.damping * w, f = std::sqrt(w * w - d * d);
        const Vec3 rest = (Vec3(0, -1, 0) + axis[1]) * (pulls * kGravity / (w * w));
        const float c = std::cos(f * dt), s = std::sin(f * dt) / f, decay = std::exp(-d * dt);
        const Vec3 x = m.lag - rest;
        m.lag = rest + (x * c + (m.speed + x * d) * s) * decay;
        m.speed = (m.speed * c - (m.speed * d + x * (w * w)) * s) * decay;
        // Flesh is held by skin: far out it stops for good, whatever hit it.
        const float most = kFleshRange * 1.6f;
        if (lengthSq(m.lag) > most * most) {
            const Vec3 out = normalize(m.lag);
            m.lag = out * most;
            m.speed -= out * std::max(0.0f, dot(m.speed, out));
        }
        Vec3 o = m.lag * k.gain;
        o = o * (k.limit / std::sqrt(std::max(k.limit * k.limit + lengthSq(o), 1e-12f)));
        m_out[z] = Vec3(dot(o, axis[0]) / size[0], dot(o, axis[1]) / size[1], dot(o, axis[2]) / size[2]);
        m_pose.zone[z] = FleshPose::pack(m_out[z]);
    }
}

} // namespace pm
