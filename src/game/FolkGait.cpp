#include "FolkGait.h"
#include "FolkBody.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {
constexpr float kStance = 0.61f;           // of each stride a foot is on the ground
constexpr float kAhead = 0.235f;           // of a stride: where it lands, ahead of the hips
constexpr float kBall = 0.135f, kHeel = 0.055f, kAnkle = 0.09f;     // the reference foot
constexpr float kStrike = -0.26f, kPush = 0.80f;                    // toes up at the landing, heel up at the end

// A stride (two steps) grows with the root of the speed.
float strideFor(float speed, float scale) { return scale * clampf(1.17f * std::sqrt(std::max(speed, 0.05f) / 1.15f), 0.50f, 1.45f); }
Vec3 heading(float yaw) { return Vec3(std::sin(yaw), 0, std::cos(yaw)); }
}

// The ankle over a foot whose flat place is `at`: it goes round the ball or the heel.
static Vec3 ankleOver(const Vec3& at, float yaw, float pitch, float scale) {
    const float pivot = pitch > 0 ? kBall : -kHeel;
    const float y = kAnkle * std::cos(pitch) + pivot * std::sin(pitch), z = pivot + kAnkle * std::sin(pitch) - pivot * std::cos(pitch);
    return at + heading(yaw) * (z * scale) + Vec3(0, y * scale, 0);
}

void FolkFeet::place(const Vec3& pos, float yaw, float scale, uint32_t seed) {
    m_pos = pos; m_yaw = yaw; m_y = pos.y; m_scale = scale; m_speed = 0; m_walking = false; m_turn = 0; m_slope = 0; m_hips = 1.1f * scale;
    m_phase = 0;
    m_wide = 0.065f + 0.025f * folk::unit(seed, 401);
    for (int i = 0; i < 2; ++i) {
        m_foot[i] = Foot();
        m_foot[i].at = rest(i, pos, yaw);
        m_foot[i].yaw = yaw + folk::Body::sign(i) * 0.12f;
    }
}

Vec3 FolkFeet::rest(int side, const Vec3& pos, float yaw) const {
    const Vec3 f = heading(yaw), r(f.z, 0, -f.x);
    return pos + r * (folk::Body::sign(side) * (m_wide + 0.02f) * m_scale);
}

float FolkFeet::ground(const Vec3& at, float yaw, const Floor& floor) const {
    const Vec3 f = heading(yaw), b = at + f * (kBall * m_scale), h = at - f * (kHeel * m_scale);
    return std::max(floor.under(b.x, b.z, m_y), floor.under(h.x, h.z, m_y));
}

void FolkFeet::step(float dt, const Vec3& pos, float yaw, const Vec3& vel, const Floor& floor) {
    const float speed = lengthXZ(vel);
    m_turn = damp(m_turn, dt > 0 ? clampf(wrapPi(yaw - m_yaw) / dt, -2.0f, 2.0f) : 0.0f, 6.0f, dt);
    m_pos = pos; m_yaw = yaw; m_speed = speed;
    const Vec3 dir = speed > 0.05f ? Vec3(vel.x / speed, 0, vel.z / speed) : heading(yaw), right(dir.z, 0, -dir.x);
    // On stairs a stride is two treads, whatever the hurry.
    const Vec3 fore = pos + dir * 0.30f, aft = pos - dir * 0.30f;
    const float yf = floor.under(fore.x, fore.z, m_y), ya = floor.under(aft.x, aft.z, m_y);
    m_slope = damp(m_slope, speed > 0.05f ? (yf - ya) / 0.6f : 0.0f, 10.0f, dt);
    const float stride = lerpf(strideFor(speed, m_scale), 0.62f * m_scale, saturate(std::fabs(m_slope) * 3.0f - 0.3f));

    if (speed > 0.12f && !m_walking) {
        // Off with the foot that is further back.
        const bool a0 = m_foot[0].air, a1 = m_foot[1].air;
        const int first = a0 ? 0 : a1 ? 1 : dot(m_foot[0].at - m_foot[1].at, dir) < 0.0f ? 0 : 1;
        Foot& f = m_foot[first];
        if (!f.air) lift(f, false);
        f.own = false;
        m_phase = wrap01(kStance + f.u * (1.0f - kStance) - (first ? 0.5f : 0.0f));
        m_walking = true;
    }
    if (m_walking) {
        // Somebody who stops with a foot in the air still puts it down.
        const bool up = m_foot[0].air || m_foot[1].air;
        m_phase = wrap01(m_phase + std::max(speed * dt / stride, up ? 0.55f * dt : 0.0f));
        if (speed <= 0.12f && !up) m_walking = false;
    }
    for (int i = 0; i < 2; ++i) {
        Foot& f = m_foot[i];
        const float side = folk::Body::sign(i);
        if (m_walking && !f.own) {
            const float p = phaseOf(i);
            if (!f.air && p >= kStance && speed > 0.12f) lift(f, false);
            if (f.air) {
                const float before = f.u;
                f.u = p >= kStance ? (p - kStance) / (1.0f - kStance) : before > 0.3f ? 1.0f : before;
                const float left = p >= kStance ? (1.0f - p) * stride : 0.0f, ahead = kAhead * stride * saturate(speed / 0.5f);
                f.to = pos + dir * (left * saturate(speed / 0.3f) + ahead) + right * (side * m_wide * m_scale);
            }
        } else if (!f.air) {
            // Standing: beside the other, when it has been left too far away or turned from.
            const Vec3 r = rest(i, pos, yaw);
            const float off = lengthXZ(f.at - r), turned = std::fabs(wrapPi(f.yaw - yaw - side * 0.12f));
            if (!m_foot[1 - i].air && (off > 0.075f || turned > 0.30f)) lift(f, true);
        }
        if (!f.air) continue;
        if (f.own) { f.u = std::min(1.0f, f.u + dt / 0.36f); f.to = rest(i, pos, yaw); }
        const float want = (f.own || speed < 0.12f) ? yaw + side * 0.12f : std::atan2(dir.x, dir.z) + side * 0.07f;
        // Up a step: up first, then along. Down a step: the other way round.
        const float y0 = f.from.y;
        f.to.y = ground(f.to, want, floor);
        const float dy = f.to.y - y0, climb = saturate(std::fabs(dy) * 10.0f);
        const float e = smoothstep01(dy > 0 ? invlerp(0.22f * climb, 1.0f, f.u) : f.u / (1.0f - 0.18f * climb));
        f.at = lerp(f.from, f.to, e);
        f.at.y = lerpf(y0, f.to.y, smoothstep01(dy > 0 ? f.u * 3.0f : invlerp(0.45f, 1.0f, f.u)));
        f.yaw = f.fromYaw + wrapPi(want - f.fromYaw) * e;
        if (f.u >= 1.0f) { f.air = false; f.own = false; f.at = f.to; f.yaw = want; }
    }
    // On a stair the body goes with the slope between the feet, and never by jumps.
    float on[2];
    for (int i = 0; i < 2; ++i) { const Foot& f = m_foot[i]; on[i] = f.air ? lerpf(f.from.y, f.to.y, f.u) : f.at.y; }
    const float low = std::min(on[0], on[1]), high = std::max(on[0], on[1]);
    m_y = std::fabs(pos.y - m_y) > 1.5f ? pos.y : damp(m_y, clampf(0.5f * (yf + ya), low, high), 7.0f, dt);

    // The hips go down with a leg that is stretched far, but they come up in their own
    // time: without this they hop at every push.
    const float leg = 0.990f * folkRig().legReach * m_scale;
    float room = 1.1f * m_scale;
    for (int i = 0; i < 2; ++i) {
        const Vec3 a = ankleOver(m_foot[i].at, m_foot[i].yaw, pitch(i), m_scale) - m_pos;
        room = std::min(room, a.y + pos.y - m_y + std::sqrt(std::max(leg * leg - a.x * a.x - a.z * a.z, 0.04f)));
    }
    m_hips = std::min(room, m_hips + 0.45f * dt);
}

float FolkFeet::pitch(int side) const {
    const Foot& f = m_foot[side];
    const float k = m_walking ? smoothstep01(m_speed / 0.8f) : 0.0f;
    if (f.air) {
        if (f.own) return 0.45f * std::sin(PI * f.u) * (1.0f - f.u);
        // From the push over a hanging foot to toes up.
        return k * (lerpf(kPush, kStrike, smoothstep01(f.u / 0.75f)));
    }
    if (!m_walking) return 0.0f;
    const float v = phaseOf(side) / kStance;
    if (v < 0.16f) return k * kStrike * (1.0f - smoothstep01(v / 0.16f));
    return k * kPush * sq(saturate((v - 0.52f) / 0.48f));
}

bool FolkFeet::contact(int side, Vec3& p) const {
    const Foot& f = m_foot[side];
    if (f.air) return false;
    p = f.at + heading(f.yaw) * ((pitch(side) >= 0 ? kBall : -kHeel) * m_scale);
    return true;
}

void FolkFeet::stride(FolkStride& o) const {
    const Vec3 fwd = heading(m_yaw), right(fwd.z, 0, -fwd.x);
    for (int i = 0; i < 2; ++i) {
        const Foot& f = m_foot[i];
        o.pitch[i] = pitch(i);
        o.yaw[i] = wrapPi(f.yaw - m_yaw);
        Vec3 a = ankleOver(f.at, f.yaw, o.pitch[i], m_scale);
        if (f.air) a.y += m_scale * (f.own ? 0.045f : 0.050f * saturate(m_speed / 0.6f) + 0.015f) * std::sin(PI * f.u) + 0.25f * std::fabs(f.to.y - f.from.y) * sq(std::sin(PI * f.u));
        const Vec3 d = a - at();
        o.ankle[i] = Vec3(dot(d, right), d.y, dot(d, fwd));
    }
    o.phase = m_phase;
    o.going = m_walking ? saturate(m_speed / 1.15f) : 0.0f;
    o.turn = m_turn;
    o.hips = m_hips;
}

// ---- the body over those feet -----------------------------------------------------
void folkWalk(const FolkStride& s, FolkCarry carry, float t, const FolkWho& who, FolkPose& out) {
    static const FolkFit kNone;
    folk::Body b(out, t, who, kNone);
    const HumanRig& r = b.r;
    const Vec3 a[2] = { b.m(s.ankle[0]), b.m(s.ankle[1]) };
    const float w = TWO_PI * s.phase, c = std::cos(w), g = s.going;
    // Over the foot that carries: the left from a little after its landing.
    const float over = -std::sin(w - 0.35f) * g;
    const Quat q = Quat::rotY(-0.085f * c * g) * Quat::rotX(0.035f * g) * Quat::rotZ(0.035f * over - 0.03f * s.turn * g);
    Vec3 h(lerpf(0.5f * (a[0].x + a[1].x), 0.0f, g) + 0.020f * over, 0, lerpf(0.5f * (a[0].z + a[1].z), 0.012f, g));
    const float nominal = r.hipHeight + 0.05f - g * (0.030f + 0.016f * std::cos(2.0f * w)) - 0.012f;
    h.y = std::min(nominal, std::min(b.hipsOver(h, q, a[0], a[1], 0.990f), b.m(s.hips) + b.r.skel.bindWorldPos[(size_t)r.pelvis].y - r.hipHeight));
    b.pelvis(h, q);
    for (int i = 0; i < 2; ++i) {
        const float y = s.yaw[i];
        b.leg(i, a[i], s.pitch[i], y, Vec3(std::sin(y) + 0.05f * folk::Body::sign(i), 0.15f, std::cos(y)));
    }
    const bool loaded = carry == FolkCarry::Bag || carry == FolkCarry::Case;
    b.spine(0.035f + 0.03f * g, 0.15f * c * g + 0.05f * s.turn, -0.045f * over + (loaded ? 0.035f : 0.0f));
    // Eyes ahead, into the bend, or on whatever there is to see.
    float yaw = 0.16f * s.turn + 0.30f * (1.0f - 0.5f * g) * folk::drift(t, who.seed + 410, 5.0f, 1.0f), pitch = 0.05f;
    if (lengthSq(s.look) > 0.01f) { yaw = clampf(std::atan2(s.look.x, s.look.z), -1.1f, 1.1f); pitch = clampf(-std::atan2(s.look.y, lengthXZ(s.look)), -0.5f, 0.5f); }

    const float habit = 0.30f + 0.14f * folk::unit(who.seed, 411);
    auto swing = [&](int i, float k = 1.0f) {
        const float f = (i ? c : -c) * habit * g * k;
        b.hang(i, 0.04f + f, 0.105f, 0.20f + 0.22f * g * (0.5f + 0.5f * f / habit));
    };
    swing(0);
    switch (carry) {
    case FolkCarry::Phone: {
        const Vec3 p(0.070f, 1.250f + 0.008f * std::cos(2 * w) * g, 0.320f);
        b.lookAt(p, 0.92f, yaw, pitch);
        b.reach(1, p, Vec3(-0.62f, 0.55f, 0.55f), normalize(b.eyes() - p), b.easy(1) + Vec3(0, 0, 0.25f));
        b.inHand(FolkProp::Phone, 1, 0.85f, Vec3(0, 0.02f, 0.012f));
        return;
    }
    case FolkCarry::Bag: case FolkCarry::Case: {
        const float f = 0.12f * c * g;
        b.reach(1, b.at(r.upperarm[1]) + Vec3(0.090f, -0.590f, 0.02f + 0.5f * f), Vec3(0, -1, 0.05f), Vec3(-1, 0, 0), b.easy(1));
        FolkItem& it = b.item(carry == FolkCarry::Bag ? FolkProp::Bag : FolkProp::Case, b.palm(1), Quat::rotX(-0.6f * f) * Quat::rotY(HALF_PI), 2);
        it.grip[1] = it.pos;
        break;
    }
    case FolkCarry::Cup:
        b.grip(1, Vec3(0.165f, 1.165f + 0.006f * std::cos(2 * w) * g, 0.265f), Vec3(0, 1, 0.05f), b.easy(1) + Vec3(0, 0, 0.3f));
        b.inHand(FolkProp::Cup, 1);
        break;
    case FolkCarry::Paper: {
        // A book under the arm, the hand round its lower edge.
        const Vec3 at = b.chest(Vec3(0.205f, -0.235f, 0.055f));
        const Quat bq = Quat::rotY(HALF_PI) * Quat::rotX(0.0f);
        b.reach(1, at + Vec3(0.022f, -0.085f, 0.075f), Vec3(-0.15f, -0.75f, 0.65f), Vec3(-1, 0, 0), b.easy(1) + Vec3(0.3f, 0, -0.4f));
        FolkItem& it = b.item(FolkProp::Carton, at, bq, 2);
        it.grip[1] = b.palm(1) * out.scale;
        break;
    }
    case FolkCarry::Tray: {
        const Vec3 p(0.300f, 1.330f, 0.255f);
        b.reach(1, p, Vec3(0.45f, 0.0f, 0.9f), Vec3(0, 1, 0), Vec3(0.5f, -1.0f, -0.1f));
        b.item(FolkProp::Tray, p + Vec3(0, 0.012f, 0), Quat::rotY(0.3f), 2);
        break;
    }
    case FolkCarry::Umbrella: {
        const Vec3 p(0.115f, 1.235f + 0.006f * std::cos(2 * w) * g, 0.250f);
        b.grip(1, p, normalize(Vec3(-0.05f, 1.0f, 0.02f)), b.easy(1));
        b.item(FolkProp::Umbrella, b.palm(1), folk::upAlong(normalize(Vec3(-0.05f, 1.0f, 0.02f))), 2);
        break;
    }
    default: swing(1); break;
    }
    b.head(yaw, pitch, 0.02f * over);
}

} // namespace pm
