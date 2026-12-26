#include "Hands.h"
#include <algorithm>
#include <cmath>

namespace pm {

namespace {

const Vec3 kPalmar(-1.0f, 0.0f, 0.0f);
const Vec3 kWristR(0.175f, 0.920f, 0.0f);

// One finger of the man's hand, millimetres: the knuckle's centre (towards the
// back of the hand, down, towards the thumb), three bones to the tip, how far it
// leans to the side in the bind pose.
struct FingerRow { float d, u, z, bone[3], lean; };
const FingerRow kRow[kFingers] = {
    { 0, 0, 0, { 0, 0, 0 }, 0 },
    { 3.0f, 88.0f,  29.0f, { 42.0f, 25.0f, 23.0f },  5.0f },
    { 5.0f, 91.0f,   8.0f, { 46.0f, 29.0f, 24.0f },  0.5f },
    { 3.0f, 86.0f, -12.5f, { 42.0f, 27.0f, 24.0f }, -4.5f },
    { -1.0f, 77.0f, -31.0f, { 33.0f, 20.0f, 21.0f }, -11.0f },
};
const float kThumbAt[4][3] = { { -7, 17, 22 }, { -16, 52, 45 }, { -23, 81, 55 }, { -28, 106, 59 } };

HandFrame makeFrame(bool woman) {
    HandFrame h;
    h.size    = woman ? 0.935f : 1.0f;
    h.girth   = woman ? 0.860f : 1.0f;
    h.breadth = woman ? 0.880f : 1.0f;
    const float mm = 0.001f;
    for (int j = 0; j < 4; ++j)
        h.joint[kThumb][j] = Vec3(kThumbAt[j][0] * h.breadth, -kThumbAt[j][1] * h.size, kThumbAt[j][2] * h.breadth) * mm;
    {
        // The nail of a hanging thumb looks forward and a little out.
        const Vec3 along = normalize(h.joint[kThumb][3] - h.joint[kThumb][1]);
        const Vec3 p(-0.42f, -0.05f, -0.90f);
        h.pulp[kThumb] = normalize(p - along * dot(p, along));
        h.flex[kThumb] = normalize(cross(along, h.pulp[kThumb]));
        for (float& b : h.bent[kThumb]) b = 0.0f;
    }
    for (int f = kIndex; f <= kLittle; ++f) {
        const FingerRow& r = kRow[f];
        const float lean = r.lean * DEG2RAD;
        const Vec3 along(0.0f, -std::cos(lean), std::sin(lean));
        h.pulp[f] = kPalmar;
        h.flex[f] = normalize(cross(along, kPalmar));
        const float more = 0.03f * (float)(f - kIndex);
        const float bent[3] = { 0.30f + more, 0.46f + more, 0.24f + more };
        Vec3 at = Vec3(r.d * h.breadth, -r.u * h.size, r.z * h.breadth) * mm;
        float a = 0.0f;
        h.joint[f][0] = at;
        for (int j = 0; j < 3; ++j) {
            h.bent[f][j] = bent[j];
            a += bent[j];
            at = at + (along * std::cos(a) + kPalmar * std::sin(a)) * (r.bone[j] * h.size * mm);
            h.joint[f][j + 1] = at;
        }
    }
    return h;
}

// Affine only, row vectors: a then b.
inline void mulAffine(const Mat4& a, const Mat4& b, Mat4& o) {
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 3; ++c)
            o.m[r][c] = a.m[r][0] * b.m[0][c] + a.m[r][1] * b.m[1][c] + a.m[r][2] * b.m[2][c];
        o.m[r][3] = 0.0f;
    }
    for (int c = 0; c < 3; ++c) o.m[3][c] += b.m[3][c];
    o.m[3][3] = 1.0f;
}

Mat4 turnAbout(const Quat& q, const Vec3& at) {
    return matFromQuatPos(q, at - rotate(q, at));
}

// The same movement seen in a mirror across the body.
Mat4 mirrored(const Mat4& a) {
    Mat4 o = a;
    o.m[0][1] = -a.m[0][1]; o.m[0][2] = -a.m[0][2];
    o.m[1][0] = -a.m[1][0]; o.m[2][0] = -a.m[2][0]; o.m[3][0] = -a.m[3][0];
    return o;
}

void fingersOf(const HandFrame& h, const HandPose& p, bool right, Mat4* out) {
    for (int f = 0; f < kFingers; ++f) {
        Mat4 parent = Mat4::identity();
        for (int j = 0; j < 3; ++j) {
            Quat q = Quat::axisAngle(h.flex[f], p.flex[f][j] - h.bent[f][j]);
            if (j == 0) {
                // Sideways about the way the soft side looks: with the bend done
                // first a closed finger hardly spreads, as in life.
                const float out_ = f == kThumb ? 1.0f : (f == kIndex ? 1.0f : (f == kMiddle ? 0.0f : -1.0f));
                const Vec3 side = f == kThumb ? h.pulp[f] * -1.0f : Vec3(-1.0f, 0.0f, 0.0f);
                q = Quat::axisAngle(side, out_ * p.spread[f]) * q;
                if (f == kThumb) {
                    const Vec3 along = normalize(h.joint[f][1] - h.joint[f][0]);
                    q = q * Quat::axisAngle(along, p.twist);
                }
            }
            Mat4 m;
            mulAffine(turnAbout(q, h.joint[f][j] + kWristR), parent, m);
            parent = m;
            out[f * 3 + j] = right ? m : mirrored(m);
        }
    }
}

HandPose make(const float (&deg)[kFingers][3], const float (&spread)[kFingers], float twist) {
    HandPose p;
    for (int f = 0; f < kFingers; ++f) {
        for (int j = 0; j < 3; ++j) p.flex[f][j] = deg[f][j] * DEG2RAD;
        p.spread[f] = spread[f] * DEG2RAD;
    }
    p.twist = twist * DEG2RAD;
    return p;
}

} // namespace

const HandFrame& handFrame(bool woman) {
    static const HandFrame k[2] = { makeFrame(false), makeFrame(true) };
    return k[woman ? 1 : 0];
}

HandPose lerp(const HandPose& a, const HandPose& b, float t) {
    HandPose o;
    for (int f = 0; f < kFingers; ++f) {
        for (int j = 0; j < 3; ++j) o.flex[f][j] = lerpf(a.flex[f][j], b.flex[f][j], t);
        o.spread[f] = lerpf(a.spread[f], b.spread[f], t);
    }
    o.twist = lerpf(a.twist, b.twist, t);
    return o;
}

const HandPose& handPose(HandShape shape) {
    // Degrees: thumb (base, knuckle, joint), then the fingers from the first to
    // the little one (knuckle, middle, end); how far apart; the thumb's turn. The
    // thumbs and the fingers round a bar are from `hand_pose solve`: found there so
    // that nothing runs through anything on either hand.
    static const HandPose k[(int)HandShape::Count] = {
        /* Relaxed */ make({ {  0,  4,  8 }, { 17, 26, 13 }, { 23, 31, 16 }, { 27, 35, 19 }, { 29, 35, 20 } }, { 0, -1, 0, -1, -3 }, 0),
        /* Walk    */ make({ {  3,  8, 12 }, { 20, 33, 17 }, { 27, 39, 21 }, { 31, 43, 24 }, { 34, 42, 24 } }, { 0, -2, 0, -2, -4 }, 4),
        /* Run     */ make({ { 10, 13, 40 }, { 42, 66, 34 }, { 48, 72, 38 }, { 51, 74, 40 }, { 52, 70, 38 } }, { 0, -3, 0, -3, -7 }, 15),
        /* Fist    */ make({ {  9,  2, 47 }, { 76, 98, 62 }, { 80, 100, 62 }, { 82, 100, 62 }, { 82, 96, 60 } }, { -20, -4, 0, -4, -9 }, 13),
        /* Grip    */ make({ {  9, 18, 58 }, { 53, 61, 43 }, { 58, 67, 47 }, { 50, 63, 45 }, { 35, 44, 31 } }, { -22, -2, 0, -2, -6 }, -11),
        /* Trigger */ make({ {  4, 36, 20 }, { 26, 46, 24 }, { 58, 66, 47 }, { 50, 63, 44 }, { 35, 43, 31 } }, { -29,  0, 0, -2, -6 }, 16),
        /* Wheel   */ make({ {  4,  6,  8 }, { 52, 61, 43 }, { 58, 67, 47 }, { 50, 63, 44 }, { 35, 44, 31 } }, { -29, -1, 0, -1, -5 }, 11),
        /* Flat    */ make({ { -8, -4, -6 }, { -6,  5,  2 }, { -6,  5,  2 }, { -5,  6,  2 }, { -3,  7,  2 } }, { -4,  3, 0,  3,  2 }, -8),
        /* Open    */ make({ { -12, -6, -4 }, {  2, 14,  6 }, {  4, 17,  8 }, {  6, 20, 10 }, {  4, 20, 10 } }, { -2,  9, 0,  8,  8 }, -6),
        /* Paddle  */ make({ {  6,  4,  4 }, {  8, 10,  5 }, {  9, 11,  6 }, { 10, 12,  6 }, { 12, 13,  6 } }, { 0, -4, 0, -4, -9 }, 4),
        /* Point   */ make({ { 22,  1, 27 }, {  3,  6,  4 }, { 72, 94, 56 }, { 78, 97, 58 }, { 80, 94, 58 } }, { -11,  0, 0, -4, -9 }, 5),
        /* Lap     */ make({ { -2,  4,  8 }, {  8, 26, 12 }, { 11, 29, 14 }, { 13, 31, 15 }, { 13, 31, 16 } }, { -4,  1, 0,  1, -1 }, -4),
    };
    const int i = (int)shape;
    return k[i >= 0 && i < (int)HandShape::Count ? i : 0];
}

void handPalette(const HandPose& left, const HandPose& right, HandPalette& out) {
    for (int w = 0; w < 2; ++w) {
        const HandFrame& h = handFrame(w == 1);
        Mat4* at = out.m + w * kFingerPerBody;
        fingersOf(h, left, false, at);
        fingersOf(h, right, true, at + kFingerPerHand);
    }
}

const HandPalette& relaxedHands() {
    static const HandPalette k = [] {
        HandPalette p;
        handPalette(handPose(HandShape::Relaxed), handPose(HandShape::Relaxed), p);
        return p;
    }();
    return k;
}

// ---------------------------------------------------------------------------
void handGoals(const HandCue& c, HandGoal out[2]) {
    const HandPose& rest = handPose(HandShape::Relaxed);
    for (int i = 0; i < 2; ++i) {
        HandGoal& g = out[i];
        const auto be = [&g](HandShape s, float rate, bool holds) { g.pose = handPose(s); g.rate = rate; g.holds = holds; };
        // On foot with nothing to do: the faster, the more closed.
        const float walk = saturate(c.speed / 1.4f), run = smoothstep01((c.speed - 2.4f) / 2.2f);
        g.pose = lerp(lerp(rest, handPose(HandShape::Walk), walk), handPose(HandShape::Run), run);
        g.rate = 7.0f;
        g.holds = false;
        if (c.talking)        be(HandShape::Open, 5.0f, false), g.pose = lerp(rest, g.pose, 0.55f);
        if (c.falling)        be(HandShape::Open, 14.0f, false);
        if (c.swimming)       be(HandShape::Paddle, 8.0f, false);
        if (c.climbing)       be(HandShape::Flat, 16.0f, false);
        if (c.push[i])        be(HandShape::Flat, 16.0f, false);
        if (c.point && i == 1) be(HandShape::Point, 12.0f, false);
        if (c.seated)         be(c.wheel ? HandShape::Wheel : HandShape::Lap, 10.0f, c.wheel);
        if (c.seated && c.wheel && c.loose[i] > 0.0f) {
            // Off to a new hold: a fifth of a second for all of it.
            g.pose = lerp(g.pose, handPose(HandShape::Open), saturate(c.loose[i]));
            g.rate = 34.0f;
        }
        // The right hand keeps the gun when the left lets go of it.
        const float gun = (i == 1 && c.armed) ? 1.0f : saturate(c.weapon);
        if (gun > 0.0f && !c.seated) {
            HandPose hold = handPose(i == 1 ? HandShape::Trigger : HandShape::Grip);
            if (i == 1 && c.firing) { hold.flex[kIndex][1] += 0.22f; hold.flex[kIndex][2] += 0.12f; }
            g.pose = lerp(g.pose, hold, gun);
            g.rate = 18.0f;
            g.holds = gun > 0.5f;
        }
        // Melee eases its fist itself, so it is only laid over.
        if (c.fist[i] > 0.0f && !g.holds) {
            g.pose = lerp(g.pose, handPose(HandShape::Fist), saturate(c.fist[i]));
            g.rate = 26.0f;
            g.holds = c.fist[i] > 0.5f;
        }
    }
}

void HandMotion::update(float dt, const HandGoal goal[2], const Mat4& left, const Mat4& right) {
    if (dt <= 0.0f) return;
    dt = std::min(dt, 0.1f);
    const Mat4* bone[2] = { &left, &right };
    m_time += dt;
    for (int i = 0; i < 2; ++i) {
        const Vec3 wrist(i ? kWristR.x : -kWristR.x, kWristR.y - 0.09f, 0.0f);
        const Vec3 at = transformPoint(*bone[i], wrist);
        const HandGoal& g = goal[i];
        if (!m_ready || lengthSq(at - m_was[i]) > sq(0.5f + 90.0f * dt)) {
            m_now[i] = g.pose;                          // a first frame or a teleport
            m_was[i] = at; m_vel[i] = Vec3(); m_lag[i] = m_lagV[i] = 0.0f;
        }
        // The back of the hand pushed into the air: fingers stay behind.
        const Vec3 vel = (at - m_was[i]) * (1.0f / dt), before = m_vel[i];
        m_was[i] = at;
        m_vel[i] = dampV(before, vel, 22.0f, dt);
        const Vec3 acc = (m_vel[i] - before) * (1.0f / dt);
        const Vec3 back = normalizeSafe(Vec3(bone[i]->m[0][0], bone[i]->m[0][1], bone[i]->m[0][2]), Vec3(1, 0, 0)) * (i ? 1.0f : -1.0f);
        const float want = g.holds ? 0.0f : clampf(dot(acc, back) * 0.010f, -0.22f, 0.22f);
        // Critically damped, solved exactly: any frame time is stable.
        const float w = 16.0f, e = std::exp(-w * dt), x = m_lag[i] - want, v = (m_lagV[i] + w * x) * dt;
        m_lagV[i] = (m_lagV[i] - w * v) * e;
        m_lag[i] = want + (x + v) * e;

        HandPose& n = m_now[i];
        HandPose show;
        const float alive = g.holds ? 0.25f : 1.0f;
        for (int f = 0; f < kFingers; ++f) {
            // A closing hand rolls in from the little finger, the thumb comes last.
            const float rate = g.rate * (f == kThumb ? 0.72f : 0.86f + 0.09f * (float)(f - kIndex));
            // Nobody's fingers are still: slow, small, never two alike.
            const float s = m_time * (0.55f + 0.11f * (float)f) + 1.9f * (float)f + 2.6f * (float)i;
            const float idle = alive * (0.026f * std::sin(s) + 0.014f * std::sin(2.3f * s + 0.8f));
            for (int j = 0; j < 3; ++j) {
                n.flex[f][j] = damp(n.flex[f][j], g.pose.flex[f][j], rate, dt);
                show.flex[f][j] = n.flex[f][j] + idle * (j == 0 ? 1.0f : 0.7f) + m_lag[i] * (j == 0 ? 0.8f : 0.5f) * (f == kThumb ? 0.3f : 1.0f);
            }
            n.spread[f] = damp(n.spread[f], g.pose.spread[f], rate, dt);
            show.spread[f] = n.spread[f] + alive * 0.010f * std::sin(0.8f * s + 1.0f);
        }
        n.twist = damp(n.twist, g.pose.twist, g.rate * 0.72f, dt);
        show.twist = n.twist;
        for (int w2 = 0; w2 < 2; ++w2)
            fingersOf(handFrame(w2 == 1), show, i == 1, m_out.m + w2 * kFingerPerBody + i * kFingerPerHand);
    }
    m_ready = true;
}

} // namespace pm
