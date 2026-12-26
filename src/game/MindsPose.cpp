// Arms, heads and running legs over what FolkPose and FolkGait already do. Lengths are on
// the reference body: eyes 1.70 m up, shoulders 1.45, elbows 1.17, hips 0.93.
#include "MindsPose.h"
#include "FolkBody.h"
#include <algorithm>
#include <cmath>

namespace pm {
using folk::Body;
using folk::spell;
using folk::unit;
using folk::wander;
namespace {
constexpr float kBlend = 0.36f;                   // seconds from one thing to the next

bool ownLegs(MindGesture g) { return g == MindGesture::Crouch || g == MindGesture::Duck || g == MindGesture::Bend; }

// Into the body's own axes: x to the right, z ahead.
Vec3 local(const Vec3& d, float yaw) {
    const Vec3 f(std::sin(yaw), 0, std::cos(yaw));
    return Vec3(d.x * f.z - d.z * f.x, d.y, d.x * f.x + d.z * f.z);
}

// The arm along a direction, as far as it goes without locking the elbow.
void show(Body& b, int side, const Vec3& dir, float far_ = 0.545f) {
    const Vec3 u = normalizeSafe(dir, Vec3(0, 0, 1));
    b.reach(side, b.at(b.r.upperarm[side]) + u * far_, u, normalizeSafe(Vec3(0, -1, 0) - u * -u.y, Vec3(0, -1, 0)), Vec3(Body::sign(side) * 0.7f, -1.0f, -0.2f));
}
} // namespace

void mindMix(const FolkPose& a, const FolkPose& b, float t, FolkPose& out) {
    // Held things change hands half way: a phone does not fade.
    const FolkPose& near_ = t < 0.5f ? a : b;
    FolkPose r = near_;
    r.scale = lerpf(a.scale, b.scale, t);
    for (size_t i = 0; i < r.pose.worldPos.size(); ++i) {
        r.pose.worldPos[i] = lerp(a.pose.worldPos[i], b.pose.worldPos[i], t);
        r.pose.worldRot[i] = nlerp(a.pose.worldRot[i], b.pose.worldRot[i], t);
    }
    // ... but it stays in the hand that is on its way.
    for (int i = 0; i < r.items; ++i) {
        FolkItem& it = r.item[i];
        for (int h = 0; h < 2; ++h) {
            if (it.hands != 1 << h) continue;
            const Vec3 was = folkPalm(near_, h), now = folkPalm(r, h);
            it.pos += now - was; it.grip[h] += now - was;
        }
    }
    out = r;
}

int MindFigure::kindOf(const MindBody& b) {
    if (b.gesture == MindGesture::Run) return 1;
    // What only the arms do goes over whatever the legs are at.
    if (b.gesture != MindGesture::None) return 100 + (int)b.gesture;
    if (b.walks) return 2;
    return 200 + (int)b.act;
}

void MindFigure::step(float dt, const MindBody& b, const FolkFeet::Floor& floor) {
    const bool afoot = b.walks || (b.gesture != MindGesture::None && !ownLegs(b.gesture));
    if (!m_on || lengthXZ(b.pos - m_at) > 1.2f) {
        m_feet.place(b.pos, b.yaw, b.scale, b.seed);
        m_on = true;
        m_stride = unit(b.seed, 903);
        if (m_kind < 0) m_blend = 1.0f;
    } else if (b.gesture == MindGesture::Run) {
        // Strides of a run get longer with the speed rather than quicker.
        const float hz = (1.22f + 0.055f * b.speed) / std::sqrt(std::max(b.scale, 0.5f));
        m_stride = wrap01(m_stride + hz * dt);
        m_feet.place(b.pos, b.yaw, b.scale, b.seed);
    } else if (afoot) m_feet.step(dt, b.pos, b.yaw, b.vel, floor);
    else m_feet.place(b.pos, b.yaw, b.scale, b.seed);
    m_at = b.pos;
}

// Both feet off the ground twice in a stride. What is on the ground goes back as fast as
// the body goes on, so it stands still in the world.
void MindFigure::run(const MindBody& b, const FolkWho& who, float t, FolkPose& out) const {
    static const FolkFit kNone;
    Body k(out, t, who, kNone);
    const HumanRig& r = k.r;
    const float v = std::max(k.m(b.speed), 1.4f), hz = (1.22f + 0.055f * b.speed) / std::sqrt(std::max(b.scale, 0.5f));
    const float down = clampf(0.46f - 0.045f * b.speed, 0.26f, 0.38f), length_ = v * down / hz;      // share of the stride on the ground, and how far the body goes in it
    Vec3 a[2];
    float pitch[2];
    bool on[2];
    for (int i = 0; i < 2; ++i) {
        const float u = wrap01(m_stride + 0.5f * (float)i), s = Body::sign(i);
        on[i] = u < down;
        a[i].x = s * 0.055f;
        if (on[i]) {
            const float w = u / down;
            a[i].z = length_ * (0.40f - w);
            pitch[i] = lerpf(-0.10f, 0.0f, saturate(w / 0.2f)) + 0.75f * sq(saturate((w - 0.5f) / 0.5f));
            a[i].y = r.ankleHeight + 0.105f * std::sin(std::max(pitch[i], 0.0f));       // over the ball, not into the ground
        } else {
            const float w = (u - down) / (1.0f - down), e = smoothstep01(w);
            a[i].z = lerpf(-0.60f, 0.40f, e) * length_;
            a[i].y = r.ankleHeight + 0.07f * (1.0f - w) + (0.20f + 0.05f * std::min(v, 4.0f)) * std::sin(PI * std::pow(w, 0.78f));
            pitch[i] = lerpf(0.95f, -0.10f, smoothstep01(w * 1.15f));
        }
    }
    // relief: up or down the hill, foot by foot.
    const float rise = b.hill.x * std::sin(b.yaw) + b.hill.z * std::cos(b.yaw);
    for (int i = 0; i < 2; ++i) a[i].y += rise * a[i].z;
    const float c = std::cos(TWO_PI * m_stride), lift = std::cos(2.0f * TWO_PI * (m_stride - 0.5f * down));
    const Quat q = Quat::rotY(-0.13f * std::sin(TWO_PI * (m_stride + 0.12f))) * Quat::rotX(0.10f) * Quat::rotZ(0.03f * c);
    Vec3 h(0.0f, r.hipHeight + 0.02f - 0.035f * lift - 0.02f, 0.02f);
    for (int i = 0; i < 2; ++i) if (on[i]) h.y = std::min(h.y, k.hipsOver(h, q, a[i], a[i], 0.985f));
    k.pelvis(h, q);
    for (int i = 0; i < 2; ++i) k.leg(i, a[i], pitch[i], 0.0f, Vec3(0.06f * Body::sign(i), 0.25f, 1.0f));
    const float sw = std::sin(TWO_PI * (m_stride + 0.12f));
    k.spine(0.13f, 0.22f * sw, 0.0f, 0.02f);
    k.head(0.0f, 0.04f);
    for (int i = 0; i < 2; ++i) {
        // The arm goes with the other leg, its elbow bent all the while.
        const float s = Body::sign(i), f = (i ? 1.0f : -1.0f) * sw;
        const Vec3 o = k.at(r.upperarm[i]);
        k.reach(i, o + Vec3(-s * (0.015f + 0.055f * std::max(f, 0.0f)), -0.235f + 0.09f * f, 0.13f + 0.20f * f), normalize(Vec3(-s * 0.20f, 0.20f + 0.45f * f, 1.0f)), Vec3(-s, 0.0f, 0.1f),
                Vec3(s * 0.35f, -0.55f, -1.0f));
    }
}

// Whatever of it is only arms and a head goes over the legs that are there.
void MindFigure::gesture(const MindBody& b, const MindMate& mate, const FolkWho& who, float t, const Vec3& look, FolkPose& out) {
    FolkItem had[FolkPose::kItems];
    int      n = out.items, busy = 0;
    for (int i = 0; i < n; ++i) { had[i] = out.item[i]; busy |= had[i].hands; }
    Body k(out, t, who, b.fit);
    const HumanRig& r = k.r;
    const uint32_t seed = b.seed;
    const float s = b.since;
    int keep = busy;                                          // hands that go on holding what they have
    // The right one, unless it is taken; left-handed people are left-handed for life.
    int one = unit(seed, 911) < 0.12f ? 0 : 1;
    if (busy & 1 << one) one = 1 - one;
    if (b.bags > 0 && !(busy & 2)) one = 1;
    const float e = Body::sign(one);
    auto free_ = [&](int side) { keep &= ~(1 << side); };
    auto face = [&](float yaw, float pitch, float roll = 0.0f) { k.head(yaw, pitch, roll); };
    const float ly = clampf(std::atan2(look.x, look.z), -1.15f, 1.15f), lp = clampf(-std::atan2(look.y, lengthXZ(look)), -0.5f, 0.6f);
    const Vec3 to = local(mate.pos - b.pos, b.yaw);

    switch (b.gesture) {
    case MindGesture::Wave: {
        free_(one);
        const float w = std::sin(t * 9.5f) * (0.75f + 0.25f * std::sin(t * 1.3f));
        k.reach(one, Vec3(e * (0.345f + 0.055f * w), 1.620f, 0.235f), Vec3(e * (0.08f + 0.30f * w), 1.0f, 0.12f), Vec3(0, 0.05f, 1), Vec3(e * 0.8f, -1.0f, -0.2f));
        face(ly, lp - 0.05f);
        break;
    }
    case MindGesture::Shake: {
        // Both hands are where both can have them: half way between two people.
        free_(1);
        const float mid = 0.5f * lengthXZ(to), high = 0.50f * 1.09f * (b.scale + mate.scale), shake = s < 1.7f ? 0.022f * std::sin(s * 13.0f) : 0.0f;
        const Vec3 u = normalizeSafe(Vec3(to.x, 0, to.z), Vec3(0, 0, 1)), side(u.z, 0, -u.x);
        const Vec3 p = k.m(u * mid + Vec3(0, high + shake + (lengthSq(b.hill) > 0.0f ? 0.5f * to.y : 0.0f), 0)) + side * 0.014f;
        k.reach(1, k.within(1, p), Vec3(u.x, 0.02f, u.z), side * -1.0f, k.easy(1) + Vec3(0.1f, 0, 0));
        face(ly, lp + 0.03f * std::sin(s * 6.0f));
        break;
    }
    case MindGesture::Hug: {
        free_(0); free_(1);
        const float in = smoothstep01(s / 0.7f), gap = k.m(lengthXZ(to)), over = b.part ? 1.0f : 0.0f;
        k.spine(0.03f + 0.10f * in, 0.0f, 0.06f * (over ? 1.0f : -1.0f) * in);
        face(over ? -0.35f : 0.35f, 0.12f, over ? 0.16f : -0.16f);
        for (int i = 0; i < 2; ++i) {
            const float d = Body::sign(i), high = (i == b.part) ? 1.34f : 1.12f, pat = i == b.part ? 0.02f * std::max(0.0f, std::sin(t * 11.0f)) : 0.0f;
            const Vec3 back(d * 0.065f, high * mate.scale / std::max(b.scale, 0.3f), std::min(gap + 0.135f + pat, 0.50f));
            k.reach(i, k.within(i, lerp(Vec3(d * 0.34f, 1.12f, 0.28f), back, in), 0.55f), Vec3(-d * 0.85f, 0.25f, 0.25f), Vec3(-d * 0.10f, 0, -1), Vec3(d * 1.0f, -0.55f, 0.1f));
        }
        break;
    }
    case MindGesture::Smoke: {
        free_(one);
        // Up, a pull, down; and what was pulled goes out again after it.
        const float each = 8.0f + 5.0f * unit(seed, 912), u = std::fmod(t + 20.0f * unit(seed, 913), each);
        const float up = smoothstep01(u / 0.8f) * (1.0f - smoothstep01((u - 2.1f) / 0.9f));
        const Vec3 lips = k.mouth() + Vec3(e * 0.030f, -0.020f, 0.055f), low(e * 0.235f, 0.985f, 0.185f);
        k.reach(one, lerp(low, lips, up) + Vec3(e * 0.10f, 0, 0.06f) * (4.0f * up * (1.0f - up)), lerp(Vec3(-e * 0.10f, -0.55f, 0.8f), Vec3(-e * 0.45f, 0.85f, -0.15f), up),
                lerp(Vec3(-e, 0, -0.2f), Vec3(-e * 0.35f, 0.1f, -1.0f), up), k.easy(one) + Vec3(e * 0.4f * up, 0, 0.3f * up));
        if (!(busy & 1 << (1 - one))) k.pocket(1 - one);
        const float out_ = saturate((u - 2.4f) / 1.8f);
        smokes = one; ember = up > 0.95f ? 1.0f : 0.25f;
        puff = u > 2.4f && u < 5.4f ? (u - 2.4f) / 3.0f : -1.0f;
        face(ly * 0.6f + 0.35f * folk::drift(t, seed + 914, 6.0f, 1.2f), 0.02f - 0.16f * std::sin(PI * out_));
        break;
    }
    case MindGesture::Point: {
        // There, and round a corner; to them again; and there. With the arm on that side.
        if (std::fabs(look.x) > 0.25f && !(busy & 1 << (look.x > 0 ? 1 : 0))) one = look.x > 0 ? 1 : 0;
        const float h = Body::sign(one);
        free_(one);
        const float back = spell(t, seed + 915, 3.4f, 0.32f, 0.4f);
        const float beat = 0.04f * std::sin(t * 4.0f);
        Vec3 d = normalizeSafe(Vec3(look.x, 0, look.z), Vec3(0, 0, 1));
        if (d.x * h < -0.45f) d = normalize(Vec3(-h * 0.45f, 0, std::max(d.z, 0.5f)));       // not through one's own chest
        if (d.z < -0.15f) d = normalize(Vec3(d.x, 0, -0.15f));
        show(k, one, Vec3(d.x, 0.06f + beat, d.z));
        const Vec3 m = mate.on ? to : Vec3(0, 0, 1);
        const float my = clampf(std::atan2(m.x, m.z), -1.1f, 1.1f);
        face(lerpf(ly, my, back), 0.02f + 0.06f * back * std::sin(t * 6.0f));
        break;
    }
    case MindGesture::Tip: {
        free_(one);
        const float give = smoothstep01(s / 0.7f) * (1.0f - smoothstep01((s - 1.5f) / 0.8f));
        const Vec3 rest(e * 0.25f, 0.92f, 0.12f), at(e * 0.10f, 1.035f, 0.470f);
        k.reach(one, lerp(rest, at, give), Vec3(-e * 0.15f, 0.05f, 1.0f), lerp(Vec3(-e, 0, 0), Vec3(-e * 0.2f, 1, 0), give), k.easy(one));
        face(ly, 0.10f + 0.28f * give);
        break;
    }
    case MindGesture::Hail: {
        free_(one);
        const float w = 0.03f * std::sin(t * 7.0f);
        k.reach(one, k.at(r.upperarm[one]) + Vec3(e * (0.14f + w), 0.505f, 0.155f), Vec3(e * (0.10f + 2.0f * w), 1.0f, 0.25f), Vec3(0, -0.15f, 1), Vec3(e * 1.0f, -0.2f, -0.1f));
        face(ly * 0.7f + 0.55f * folk::drift(t, seed + 916, 3.0f, 0.7f), 0.0f);
        break;
    }
    case MindGesture::Scold: {
        // The one says it with a finger, the other with both palms.
        free_(0); free_(1);
        const float turn = 0.5f + 0.5f * clampf(3.0f * folk::drift(t, (b.pair ? b.pair : seed) + 90u, 3.4f, 0.5f), -1.0f, 1.0f), say = b.part ? 1.0f - turn : turn;
        const float beat = std::sin(t * 8.0f) * say;
        k.spine(0.05f + 0.10f * say, 0.10f * wander(t, seed, 0.7f), 0.0f, 0.03f);
        if (unit(seed, 917) < 0.5f) {
            k.reach(one, Vec3(e * 0.17f, lerpf(1.02f, 1.300f, say) + 0.045f * beat, lerpf(0.22f, 0.400f, say)), Vec3(-e * 0.15f, 0.40f + 0.6f * beat, 1.0f), Vec3(-e, 0.0f, 0.1f), k.easy(one));
            k.hip(1 - one);
        } else for (int i = 0; i < 2; ++i) {
            const float d = Body::sign(i);
            k.reach(i, lerp(Vec3(d * 0.25f, 0.94f, 0.12f), Vec3(d * (0.31f + 0.03f * beat), 1.15f + 0.05f * beat, 0.31f), say), lerp(Vec3(0, -1, 0.3f), Vec3(d * 0.35f, 0.25f, 1.0f), say),
                    lerp(Vec3(-d, 0, 0), Vec3(-d * 0.2f, 1.0f, 0), say), k.easy(i));
        }
        face(ly + 0.10f * (1.0f - say) * std::sin(t * 5.0f), lp - 0.04f * say, 0.06f * wander(t, seed + 3, 0.5f));
        break;
    }
    case MindGesture::HoldDoor: {
        free_(one);
        k.reach(one, k.at(r.upperarm[one]) + Vec3(e * 0.36f, -0.20f, 0.30f), Vec3(e * 0.35f, 0.75f, 0.55f), Vec3(e * 0.75f, 0, 0.65f), Vec3(e * 0.6f, -1.0f, -0.4f));
        face(clampf(ly, -0.9f, 0.9f), 0.03f + 0.05f * spell(t, seed + 918, 3.0f, 0.3f, 0.3f));
        break;
    }
    case MindGesture::Watch: {
        const int w = busy & 1 ? 1 : 0;
        free_(w);
        const float d = Body::sign(w), on = smoothstep01(s / 0.5f);
        const Vec3 wrist(d * 0.03f, 1.225f, 0.275f), down = k.at(r.upperarm[w]) + Vec3(d * 0.095f, -0.560f, 0.075f);
        k.reach(w, lerp(down, wrist, on), lerp(Vec3(-d * 0.05f, -1, 0.15f), Vec3(-d, 0.10f, 0.12f), on), lerp(Vec3(-d, 0, -0.3f), Vec3(0, -0.8f, -0.6f), on), Vec3(d * 0.75f, -0.9f, -0.15f));
        k.lookAt(wrist, on);
        break;
    }
    case MindGesture::Beckon: {
        free_(one);
        const float w = 0.5f - 0.5f * std::cos(t * 7.5f);
        k.reach(one, Vec3(e * 0.23f, 1.22f + 0.04f * w, 0.36f - 0.05f * w), Vec3(-e * 0.15f, 0.55f + 0.5f * w, 0.8f - 0.9f * w), Vec3(0, 0.6f, -0.8f), k.easy(one));
        face(ly, lp);
        break;
    }
    case MindGesture::Nod: {
        const float yes = spell(t, seed + 919, 2.8f, 0.45f, 0.25f) * std::sin(t * 9.0f);
        // Listens to them, then looks where they point.
        const Vec3 m = mate.on ? to : look;
        const float there = mate.on ? spell(t, seed + 920, 3.6f, 0.4f, 0.4f) : 1.0f;
        face(lerpf(clampf(std::atan2(m.x, m.z), -1.1f, 1.1f), ly, there), 0.05f + 0.09f * yes, 0.05f * wander(t, seed, 0.3f));
        break;
    }
    case MindGesture::Map: {
        free_(0); free_(1);
        n = 0;
        const Vec3 c(0.0f, 1.175f, 0.385f);
        const Quat q = Quat::rotX(0.80f + 0.03f * wander(t, seed, 0.2f));
        const float up = spell(t, seed + 921, 7.0f, 0.3f, 0.5f);
        k.lookAt(c + Vec3(0.08f * wander(t, seed + 1, 0.2f), 0.04f, 0), 1.0f - up, ly, -0.05f);
        const Vec3 l(-0.285f, -0.06f, -0.004f), g(0.285f, -0.06f, -0.004f), y = rotate(q, Vec3(0, 1, 0));
        k.item(FolkProp::Paper, c, q, 3, l, g);
        k.grip(0, k.on(c, q, l), y, k.easy(0)); k.grip(1, k.on(c, q, g), y, k.easy(1));
        return;
    }
    case MindGesture::HandsUp:
        free_(0); free_(1); n = 0;
        for (int i = 0; i < 2; ++i) {
            const float d = Body::sign(i);
            k.reach(i, Vec3(d * 0.315f, 1.690f + 0.008f * wander(t, seed + (uint32_t)i, 1.3f), 0.150f), Vec3(d * 0.10f, 1, 0.05f), Vec3(0, 0, 1), Vec3(d * 1.0f, -0.8f, 0.0f));
        }
        face(ly, lp);
        break;
    case MindGesture::Lift:
        free_(0); free_(1); n = 0;
        k.spine(0.24f, 0.0f, 0.0f, 0.04f);
        for (int i = 0; i < 2; ++i) { const float d = Body::sign(i); k.grip(i, Vec3(d * 0.21f, 0.845f, 0.370f), Vec3(-d, 0, 0), Vec3(d * 0.6f, -0.6f, -1.0f)); }
        face(ly * 0.5f, 0.35f);
        break;
    case MindGesture::Pram: {
        free_(0); free_(1); n = 0;
        // The bar is as high as it is, whoever pushes it.
        const float rise = b.hill.x * std::sin(b.yaw) + b.hill.z * std::cos(b.yaw);
        for (int i = 0; i < 2; ++i) { const float d = Body::sign(i); k.grip(i, k.within(i, k.m(Vec3(d * 0.17f, 1.02f + 0.44f * rise, 0.44f)), 0.555f), Vec3(-d, 0, 0), Vec3(d * 0.7f, -1.0f, -0.4f)); }
        const float in = spell(t, seed + 922, 9.0f, 0.25f, 0.6f);
        face(ly * (1.0f - in), lerpf(0.06f, 0.50f, in));
        break;
    }
    case MindGesture::HoldHand: {
        // The hand between them: nearer to the taller one, and no higher than the small one gets.
        const int side = to.x > 0 ? 1 : 0;
        if (busy & 1 << side) break;
        free_(side);
        const float d = Body::sign(side);
        const bool tall = b.scale >= mate.scale;
        const float small_ = std::min(b.scale, mate.scale), high = std::min(0.80f * std::max(b.scale, mate.scale) + 0.03f, 1.34f * small_);
        const float share = std::fabs(b.scale - mate.scale) < 0.12f ? 0.5f : tall ? 0.42f : 0.58f;
        const float dy = lengthSq(b.hill) > 0.0f ? to.y * share : b.pos.y > mate.pos.y ? -0.06f : 0.0f;       // relief: on a hill both stand as they stand
        const Vec3 p = k.m(Vec3(to.x * share, high + dy, to.z * share + 0.03f)) + Vec3(-d * 0.012f, 0, 0);
        k.reach(side, k.within(side, p, 0.560f), tall ? Vec3(d * 0.25f, -1.0f, 0.12f) : Vec3(d * 0.25f, 0.70f, 0.25f), tall ? Vec3(-d * 0.15f, 0, -1.0f) : Vec3(-d * 0.10f, 0, 1.0f), k.easy(side));
        break;
    }
    case MindGesture::Lead: {
        const int side = busy & 2 ? 0 : 1;
        if (busy & 1 << side) break;
        free_(side);
        const float d = Body::sign(side);
        k.reach(side, k.at(r.upperarm[side]) + Vec3(d * 0.07f, -0.435f, 0.225f + 0.02f * wander(t, seed + 923, 0.5f)), Vec3(0, -0.35f, 1.0f), Vec3(-d, 0, 0), k.easy(side));
        break;
    }
    default: break;
    }
    // What the busy hands have, they still have.
    for (int i = 0; i < n; ++i) if ((had[i].hands & ~keep) == 0 && out.items < FolkPose::kItems) out.item[out.items++] = had[i];
}

namespace {
// Down on the heels before a child or a dog; or down behind something with the arms over the head.
void crouch(Body& k, bool afraid, const Vec3& look, float t) {
    const HumanRig& r = k.r;
    const Quat q = Quat::rotX(afraid ? 0.55f : 0.22f);
    const Vec3 a[2] = { Vec3(-0.095f, r.ankleHeight, 0.115f), Vec3(0.105f, r.ankleHeight + 0.085f, -0.165f) };
    k.pelvis(Vec3(0.0f, afraid ? 0.44f : 0.40f, -0.175f), q);
    k.leg(0, a[0], 0.0f, -0.12f, Vec3(-0.22f, 0.4f, 1.0f));
    k.leg(1, a[1], 0.80f, 0.12f, Vec3(0.30f, 0.2f, 1.0f));
    k.spine(afraid ? 1.00f : 0.30f, 0.0f, 0.0f, afraid ? 0.10f : 0.0f);
    if (afraid) {
        k.head(0.0f, 1.05f + 0.03f * wander(t, k.seed, 2.0f));
        for (int i = 0; i < 2; ++i) {
            const float s = Body::sign(i);
            const Quat h = k.rot(r.head);
            k.reach(i, k.at(r.head) + rotate(h, Vec3(s * 0.045f, 0.165f, -0.055f)), rotate(h, Vec3(-s * 0.75f, 0.1f, -0.65f)), rotate(h, Vec3(0, -1, 0.1f)), Vec3(s * 0.8f, -0.6f, 0.9f));
        }
        return;
    }
    k.head(clampf(std::atan2(look.x, std::max(look.z, 0.05f)), -0.8f, 0.8f), 0.12f);
    k.reach(1, Vec3(0.10f, 0.60f + 0.03f * std::sin(t * 4.0f), 0.42f), Vec3(-0.1f, -0.25f, 1.0f), Vec3(-0.2f, -1, 0.1f), k.easy(1));
    k.lap(0, 0.85f);
}

// Down with a straight back to somebody on the ground, or a dropped glove.
void bend(Body& k, float t) {
    const HumanRig& r = k.r;
    const float g = 0.5f + 0.5f * folk::drift(t, k.seed + 930, 3.0f, 0.8f);
    const Vec3 a[2] = { Vec3(-0.13f, r.ankleHeight, 0.10f), Vec3(0.13f, r.ankleHeight, -0.13f) };
    const Quat q = Quat::rotX(0.55f);
    Vec3 h(0, 0, -0.17f);
    h.y = std::min(k.hipsOver(h, q, a[0], a[1], 0.94f), 0.86f);
    k.pelvis(h, q);
    for (int i = 0; i < 2; ++i) k.leg(i, a[i], 0.0f, 0.12f * Body::sign(i), Vec3(0.10f * Body::sign(i), 0.1f, 1));
    k.spine(0.62f, 0.05f * wander(t, k.seed, 0.4f));
    k.head(0.1f * wander(t, k.seed + 1, 0.3f), 0.55f);
    for (int i = 0; i < 2; ++i) {
        const float s = Body::sign(i);
        k.reach(i, k.within(i, Vec3(s * 0.13f, 0.62f + 0.08f * g * (float)i, 0.46f), 0.55f), Vec3(-s * 0.1f, -0.75f, 0.65f), Vec3(-s * 0.7f, 0.3f, -0.2f), k.easy(i));
    }
}

// Those who are on their feet with nothing before their eyes may turn them somewhere.
bool turnsHead(FolkAct a) {
    switch (a) {
    case FolkAct::Stand: case FolkAct::ArmsFolded: case FolkAct::Pockets: case FolkAct::OnHips: case FolkAct::Bags: case FolkAct::Lean: case FolkAct::Talk: case FolkAct::Clap:
    case FolkAct::Gaze: case FolkAct::Sit: case FolkAct::SitCrossed: case FolkAct::SitTalk: return true;
    default: return false;
    }
}
} // namespace

void MindFigure::pose(const MindBody& b, const MindMate& mate, float t, FolkPose& out, Mat4& place) {
    const FolkWho who{ b.seed, b.scale, b.pair, b.part };
    const float dt = clampf(t - m_was, 0.0f, 0.25f);
    m_was = t;
    // Two who are at one thing have one clock between them; everybody else a rhythm of their own.
    if (!b.pair) t += 900.0f * unit(b.seed, 61);
    const int kind = kindOf(b);
    if (kind != m_kind) {
        if (m_kind >= 0) { m_from = m_last; m_blend = 0.0f; } else m_blend = 1.0f;
        m_kind = kind;
    }
    // Heads turn; they do not jump from one thing to the next.
    Vec3 look = b.looks ? normalizeSafe(local(b.look - (b.pos + Vec3(0, 1.6f * b.scale, 0)), b.yaw), Vec3(0, 0, 1)) : Vec3(0, 0, 1);
    if (look.z < -0.25f && b.walks) look = normalize(Vec3(look.x > 0 ? 1.0f : -1.0f, look.y, 0.25f));       // over the shoulder is far enough
    m_gaze = damp(m_gaze, b.looks ? 1.0f : 0.0f, 5.0f, dt);
    m_look = lengthSq(m_look) < 0.1f ? look : normalizeSafe(lerp(m_look, look, 1.0f - std::exp(-6.5f * dt)), look);

    hand[0] = hand[1] = true;
    smokes = -1; puff = -1.0f; ember = 0.0f;
    Vec3 at = b.pos;
    float yaw = b.yaw;
    if (b.gesture == MindGesture::Run) run(b, who, t, out);
    else if (ownLegs(b.gesture)) {
        Body k(out, t, who, b.fit);
        if (b.gesture == MindGesture::Bend) bend(k, t); else crouch(k, b.gesture == MindGesture::Duck, m_look, t);
    } else if (b.walks || b.gesture != MindGesture::None) {
        FolkStride s;
        m_feet.stride(s);
        if (m_gaze > 0.05f) s.look = lerp(Vec3(0.16f * s.turn, -0.05f, 1.0f), m_look, m_gaze);
        folkWalk(s, b.carry, t, who, out);
        at = m_feet.at(); yaw = m_feet.yaw();
        if (b.gesture != MindGesture::None) gesture(b, mate, who, t, m_look, out);
    } else {
        folkPose(b.act, t, who, b.fit, out);
        if (m_gaze > 0.05f && turnsHead(b.act)) {
            const int n = out.items;
            const Quat h = out.pose.worldRot[(size_t)folkRig().head];
            const Vec3 f = rotate(h, Vec3(0, 0, 1));
            Body k(out, t, who, b.fit);
            const Vec3 d = normalizeSafe(lerp(f, m_look, 0.85f * m_gaze), f);
            k.head(clampf(std::atan2(d.x, d.z), -1.15f, 1.15f), clampf(-std::atan2(d.y, lengthXZ(d)), -0.5f, 0.6f));
            out.items = n;
        }
    }
    if (m_blend < 1.0f) {
        m_blend = std::min(1.0f, m_blend + dt / kBlend);
        if (m_blend < 1.0f) mindMix(m_from, out, smoothstep01(m_blend), out);
    }
    m_last = out;
    place = matFromQuatPos(Quat::rotY(yaw), at);

    const HumanRig& r = folkRig();
    const Quat turn = Quat::rotY(yaw);
    for (int i = 0; i < out.items; ++i) for (int h = 0; h < 2; ++h) if (out.item[i].hands & 1 << h) hand[h] = false;
    if (b.gesture == MindGesture::Pram || b.gesture == MindGesture::Lift) hand[0] = hand[1] = false;
    for (int h = 0; h < 2; ++h) {
        palm[h] = at + rotate(turn, folkPalm(out, h));
        grip[h] = turn * out.pose.worldRot[(size_t)r.hand[h]];
    }
    mouth = at + rotate(turn, out.joint(r.head) + rotate(out.pose.worldRot[(size_t)r.head], Vec3(0, 0.01f, 0.13f)) * out.scale);
}

} // namespace pm
