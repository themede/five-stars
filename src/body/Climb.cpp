#include "Climb.h"
#include <algorithm>
#include <cmath>

namespace pm {

using namespace acro;

static constexpr float D = PI / 180.0f;
static constexpr float kG = 9.81f;

const char* climbStageName(ClimbStage s) {
    switch (s) {
    case ClimbStage::Leap:  return "leap";
    case ClimbStage::Hang:  return "hang";
    case ClimbStage::Pull:  return "pull";
    case ClimbStage::Turn:  return "turn";
    case ClimbStage::Lower: return "lower";
    default:                return "none";
    }
}

const char* climbEndName(ClimbEnd e) {
    switch (e) {
    case ClimbEnd::Top:     return "top";
    case ClimbEnd::LetGo:   return "let go";
    case ClimbEnd::Slipped: return "slipped";
    default:                return "none";
    }
}

void Climb::Sizes::from(const HumanRig& r) {
    k = r.trunkScale; ka = r.armScale; kl = r.legScale; kf = r.footScale;
    Pose p;
    p.init(r.skel);
    p.computeWorld(r.skel);
    auto at = [&](int b) { return p.worldPos[(size_t)b]; };
    reach = r.skel.boneLength(r.lowerarm[1]) + r.skel.boneLength(r.hand[1]);
    up = at(r.upperarm[1]).y - at(r.pelvis).y;
    wide = std::fabs(at(r.upperarm[1]).x);
    hip = at(r.pelvis).y;
    ankle = at(r.foot[1]).y;
    stand = r.hipHalfWidth + 0.056f * r.hipScale;
    stagger = 0.063f * r.legScale;
    const Vec3 b = at(r.toe[1]) - at(r.foot[1]);
    toe = Vec3(0, b.y, b.z);
    ball = Vec3(0, -ankle, std::max(b.z, 0.08f * kf));
}

// ---------------------------------------------------------------------------
//  Looking for a lip
// ---------------------------------------------------------------------------
struct Face { Vec3 n; float d; float half; Vec3 mid; };

// The four sides of a box: outward normal, half its length, middle of its top edge.
static void facesOf(const VaultBox& b, Face f[4]) {
    const float top = b.center.y + b.half.y;
    f[0] = { Vec3(1, 0, 0),  2.0f * b.half.x, b.half.z, Vec3(b.center.x + b.half.x, top, b.center.z) };
    f[1] = { Vec3(-1, 0, 0), 2.0f * b.half.x, b.half.z, Vec3(b.center.x - b.half.x, top, b.center.z) };
    f[2] = { Vec3(0, 0, 1),  2.0f * b.half.z, b.half.x, Vec3(b.center.x, top, b.center.z + b.half.z) };
    f[3] = { Vec3(0, 0, -1), 2.0f * b.half.z, b.half.x, Vec3(b.center.x, top, b.center.z - b.half.z) };
}

// Is any other box in this piece of space? Given in the frame of a lip.
static bool taken(const AcroWorld& w, int self, const Vec3& lip, const Vec3& right, const Vec3& n,
                  const Vec3& lo, const Vec3& hi) {
    const Vec3 a = lip + right * lo.x + n * lo.z, b = lip + right * hi.x + n * hi.z;
    const Vec3 mn(std::min(a.x, b.x), lip.y + lo.y, std::min(a.z, b.z));
    const Vec3 mx(std::max(a.x, b.x), lip.y + hi.y, std::max(a.z, b.z));
    for (int i = 0; i < w.count; ++i) {
        if (i == self) continue;
        const VaultBox& o = w.boxes[i];
        if (mx.x <= o.center.x - o.half.x || mn.x >= o.center.x + o.half.x) continue;
        if (mx.y <= o.center.y - o.half.y || mn.y >= o.center.y + o.half.y) continue;
        if (mx.z <= o.center.z - o.half.z || mn.z >= o.center.z + o.half.z) continue;
        return true;
    }
    return false;
}

// The edge goes on where the next box is flush with this one.
static void follow(const AcroWorld& w, LedgeOffer& o, const Vec3& right) {
    for (int pass = 0; pass < 8; ++pass) {
        bool more = false;
        for (int i = 0; i < w.count; ++i) {
            if (i == o.box) continue;
            Face f[4];
            facesOf(w.boxes[i], f);
            for (const Face& a : f) {
                if (dot(a.n, o.normal) < 0.99f) continue;
                const Vec3 q = a.mid - o.lip;
                if (std::fabs(q.y) > 0.03f || std::fabs(dot(q, o.normal)) > 0.03f) continue;
                const float m = dot(q, right), lo = m - a.half, hi = m + a.half;
                if (lo <= o.right + 0.02f && hi > o.right + 0.01f) { o.right = hi; more = true; }
                if (hi >= -o.left - 0.02f && lo < -o.left - 0.01f) { o.left = -lo; more = true; }
            }
        }
        if (!more) break;
    }
}

static bool lipFree(const AcroWorld& w, const LedgeOffer& o, const Vec3& right, float k) {
    // Nothing stacked on the lip where the hands go, nothing where the body hangs.
    return !taken(w, o.box, o.lip, right, o.normal, Vec3(-0.25f * k, 0.02f, -0.16f * k), Vec3(0.25f * k, 0.28f * k, 0.05f)) &&
           !taken(w, o.box, o.lip, right, o.normal, Vec3(-0.22f * k, -0.90f * k, 0.06f), Vec3(0.22f * k, 0.10f, 0.46f * k));
}

LedgeOffer findLedge(const Vec3& feet, float yaw, float groundY, float speed,
                     const HumanRig& rig, const Physique& phys, const AcroWorld& w,
                     const ClimbFitness& fit, const ClimbConfig& cfg) {
    LedgeOffer best;
    Climb::Sizes z;
    z.from(rig);
    const Vec3 fwd = yawFwd(yaw);
    const float H = rig.height;
    // What the legs can still throw the body up at, m/s. The arms then have to
    // take it at full stretch.
    const float legs = 0.5f * (fit.leg[0] + fit.leg[1]) * 0.45f + 0.55f;
    const float vy = 3.55f * phys.strengthPerKg() * legs * (1.0f - 0.20f * saturate(fit.strain)) *
                     (1.0f + 0.06f * saturate(speed / 4.0f));
    const float apex = vy * vy / (2.0f * kG);
    const float stretch = z.hip + z.up + 0.97f * z.reach + 0.07f * z.kf + apex;
    const float most = std::min(cfg.maxHeightFrac * H, stretch);
    const float away = (cfg.reach + 0.0f) * z.kl + cfg.reachPerSpeed * std::max(speed, 0.0f);
    for (int i = 0; i < w.count; ++i) {
        const VaultBox& b = w.boxes[i];
        const float top = b.center.y + b.half.y;
        const float h = top - groundY;
        if (h < cfg.minHeightFrac * H || h > most) continue;
        if (b.center.y - b.half.y > groundY + h - 0.12f) continue;
        Face f[4];
        facesOf(b, f);
        for (const Face& a : f) {
            if (dot(fwd, a.n) > -cfg.minAlign) continue;
            const Vec3 q = feet - a.mid;
            const float dist = dot(q, a.n);
            if (dist < 0.02f || dist > away || dist >= best.dist) continue;
            const Vec3 right = cross(Vec3(0, 1, 0), -a.n);
            const float need = std::min(0.32f * z.k, a.half);
            if (a.half < 0.21f * z.k) continue;             // no room for two hands
            const float at = dot(q, right), in = clampf(at, -(a.half - need), a.half - need);
            if (std::fabs(at - in) > 0.38f * z.k) continue;
            LedgeOffer o;
            o.ok = true;
            o.box = i;
            o.normal = a.n;
            o.lip = a.mid + right * in;
            o.height = h;
            o.dist = dist;
            o.left = in + a.half;
            o.right = a.half - in;
            o.depth = a.d;
            o.below = top - 2.0f * b.half.y < groundY + 0.25f ? 99.0f : 2.0f * b.half.y;
            if (!lipFree(w, o, right, z.k)) continue;
            o.top = !taken(w, i, o.lip, right, a.n, Vec3(-0.22f * z.k, 0.06f, -std::min(0.55f * z.k, a.d + 0.02f)),
                           Vec3(0.22f * z.k, 0.92f * H, -0.12f * z.k));
            follow(w, o, right);
            best = o;
        }
    }
    return best;
}

LedgeOffer findLowering(const Vec3& feet, float yaw, float groundY, const HumanRig& rig,
                        const AcroWorld& w, const ClimbConfig& cfg) {
    LedgeOffer best;
    Climb::Sizes z;
    z.from(rig);
    const Vec3 fwd = yawFwd(yaw);
    for (int i = 0; i < w.count; ++i) {
        const VaultBox& b = w.boxes[i];
        const float top = b.center.y + b.half.y;
        if (std::fabs(top - groundY) > 0.10f) continue;
        if (std::fabs(feet.x - b.center.x) > b.half.x + 0.05f || std::fabs(feet.z - b.center.z) > b.half.z + 0.05f) continue;
        Face f[4];
        facesOf(b, f);
        for (const Face& a : f) {
            // Looking over it, or already with the back to it.
            if (std::fabs(dot(fwd, a.n)) < cfg.minAlign) continue;
            const Vec3 q = feet - a.mid;
            const float dist = -dot(q, a.n);
            if (dist > (dot(fwd, a.n) > 0.0f ? 0.80f : 0.45f) * z.kl || dist >= best.dist) continue;
            const Vec3 right = cross(Vec3(0, 1, 0), -a.n);
            if (a.half < 0.21f * z.k || a.d < 0.30f * z.k) continue;
            const float need = std::min(0.32f * z.k, a.half);
            const float in = clampf(dot(q, right), -(a.half - need), a.half - need);
            LedgeOffer o;
            o.ok = o.lower = true;
            o.box = i;
            o.normal = a.n;
            o.lip = a.mid + right * in;
            o.dist = std::max(dist, 0.0f);
            o.left = in + a.half;
            o.right = a.half - in;
            o.depth = a.d;
            o.below = 2.0f * b.half.y;
            const Vec3 out = o.lip + a.n * (0.30f * z.k);
            o.height = top - w.floorAt(out.x, out.z, top - 0.05f);
            if (o.below > o.height - 0.25f) o.below = 99.0f;
            // Lower than a hang it is simply stepped off.
            if (o.height < 0.95f * rig.height || !lipFree(w, o, right, z.k)) continue;
            follow(w, o, right);
            best = o;
        }
    }
    return best;
}

// ---------------------------------------------------------------------------
void Climb::init(const HumanRig* rig, const Physique& phys) {
    m_rig = rig;
    m_phys = phys;
    m_z.from(*rig);
    m_shape.build(*rig);
    m_from.init(rig->skel);
    m_work.init(rig->skel);
    reset();
}

void Climb::reset() {
    m_stage = ClimbStage::None;
    m_end = ClimbEnd::None;
    m_finished = false;
    m_t = 0.0f;
}

void Climb::jolt(const Vec3& vel) {
    if (m_stage != ClimbStage::Hang && m_stage != ClimbStage::Pull && m_stage != ClimbStage::Lower) return;
    const float most = 0.5f * m_z.k;
    m_outV += clampf(dot(vel, m_offer.normal), -most, most);
    m_sideV += clampf(dot(vel, m_right), -most, most);
    m_sagV -= 0.25f * m_z.k;
}

bool Climb::canPull() const {
    if (cfg.steady) return m_offer.top;
    const float force = m_phys.strengthPerKg() * 0.5f * (m_fit.arm[0] + m_fit.arm[1]) * (1.0f - 0.55f * saturate(m_fit.strain));
    return m_offer.top && force > 0.52f && std::min(m_fit.arm[0], m_fit.arm[1]) > 0.20f;
}

// 0 the fingers are hooked over the edge .. 1 the palm is on the top.
float Climb::regrip(int side, float s) const {
    if (m_flat) return 1.0f;
    const float from = side == m_lead ? 0.43f : 0.32f;
    return saturate((s - from) / 0.13f);
}

bool Climb::gripping(int side) const {
    if (m_stage == ClimbStage::Hang) return m_handLift[side] <= 0.0f;
    if (m_stage == ClimbStage::Pull || m_stage == ClimbStage::Lower) {
        const float u = regrip(side, m_s);
        return m_s < 0.62f && (u <= 0.0f || u >= 1.0f);
    }
    return false;
}

Vec3 Climb::feet() const {
    return m_hipWas - Vec3(0, m_z.hip, 0);
}

// The hand is one rigid paddle. It lies over the edge with the middle of the
// palm on the corner, more or less tipped up.
Vec3 Climb::wristAt(const Vec3& hold, float tilt, float in) const {
    const float c = std::cos(tilt), s = std::sin(tilt), t = 0.030f * m_z.ka, d = (0.055f - in) * m_z.ka;
    return hold + Vec3(0, c * t - s * d, s * t + c * d);
}

// ---------------------------------------------------------------------------
//  The way up, from the hang to standing. The rows are moments:
//    hang, chin at the lip, chest over it, arms pressed straight, a knee over
//    the top, coming up on that leg, standing.
//  Written for the reference body; every length is taken to this one's.
// ---------------------------------------------------------------------------
static constexpr int kUp = 7;
static const float kS[kUp] = { 0.00f, 0.30f, 0.47f, 0.62f, 0.77f, 0.89f, 1.00f };

float Climb::hipYAt(float s) const {
    const float k = m_z.k, kl = m_z.kl;
    const float v[kUp] = { m_hipHang, -0.60f * k, -0.20f * k, 0.10f * k, 0.38f * kl, 0.70f * kl, m_z.hip - 0.02f * kl };
    return track(kS, v, kUp, s);
}

// Ankles under the hips in the hang: all but straight, one higher than the other.
static const float kFootOut = 0.20f;                   // to the side, on the wall
static const float kHangFoot[2] = { 0.74f, 0.83f };    // the leading leg, the other

// Out from the wall, an ankle whose toes stand against it.
bool Climb::legsHang() const { return !braced(m_hipHang - (kHangFoot[1] + 0.08f) * m_z.kl); }

float Climb::wallOut() const {
    return -m_z.ball.y * std::cos(45 * D) + m_z.ball.z * std::sin(45 * D) + 0.045f * m_z.kf;
}

Climb::Frame Climb::pathAt(float s) const {
    const float k = m_z.k, kl = m_z.kl, in = m_inTop;
    Frame f;
    // It ends as the gait stands, so that nothing has to be moved afterwards.
    const float side = m_lead ? 1.0f : -1.0f;
    const float z1 = -(m_lead ? 0.225f : 0.17f) * kl * in;             // the leading foot, the hips, the other foot
    const float zh = z1 + side * m_z.stagger, z2 = zh + side * m_z.stagger;
    const float oz[kUp] = { 0.40f * k, 0.40f * k, 0.335f * k, 0.19f * k, 0.03f * k, 0.80f * zh, zh };
    const float pi[kUp] = { 18 * D, 10 * D, 28 * D, 40 * D, 46 * D, 26 * D, 5 * D };
    const float cu[kUp] = { 4 * D, 8 * D, 22 * D, 14 * D, 20 * D, 14 * D, 4 * D };
    const float lo[kUp] = { -28 * D, -16 * D, -30 * D, -34 * D, -40 * D, -26 * D, -4 * D };
    f.hip = Vec3(0, hipYAt(s), track(kS, oz, kUp, s));
    f.pitch = track(kS, pi, kUp, s);
    const bool hangs = legsHang();
    if (hangs) {
        // No wall to stand off from: he hangs down plumb under his hands.
        const float u = smoothstep01(s / 0.40f);
        f.hip.z = lerpf(0.24f * k, f.hip.z, u);
        f.pitch = lerpf(5.0f * D, f.pitch, u);
    }
    f.curl = track(kS, cu, kUp, s);
    f.look = track(kS, lo, kUp, s);

    // A body hangs from its fingers and is pressed up on its palms: one hand
    // after the other lets go for a moment and comes down flat on the top.
    for (int i = 0; i < 2; ++i) {
        const float u = regrip(i, s), q = smootherstep01((u - 0.10f) / 0.80f);
        f.tilt[i] = lerpf(72.0f * D, 0.0f, q);
        f.handIn[i] = lerpf(-0.010f, 0.080f, q);
        f.hand[i].y = 0.050f * m_z.ka * std::sin(PI * u);
        f.press = smoothstep01((s - 0.50f) / 0.14f);
        f.elbowUp[i] = lerpf(0.30f * smoothstep01(s / 0.35f), 1.0f, q);
    }

    // Feet. One after the other they walk up the wall under the hips, never far
    // under them: a leg that is folded pushes nothing. Then the leading one comes
    // up at the side and over the lip, and the other, straight by now, trails.
    const float wall = wallOut();
    const float a = m_z.ankle;
    const int L = m_lead, R = 1 - m_lead;
    struct Hold { float from, on, y; };                // lets go, is on again, where
    const auto walk = [&](const Hold* h, int n, float start, float& y, float& off) {
        y = start; off = 0.0f;
        for (int i = 0; i < n && s > h[i].from; ++i) {
            const float u = saturate((s - h[i].from) / (h[i].on - h[i].from));
            // Off the wall first, then up, then on: a sole does not scrape.
            y = lerpf(y, h[i].y, smootherstep01((u - 0.12f) / 0.76f));
            off = 0.055f * kl * smoothstep01(std::min(u, 1.0f - u) / 0.45f);
        }
    };
    {
        const Hold h[2] = { { 0.075f, 0.215f, -1.39f * kl }, { 0.295f, 0.435f, -0.92f * kl } };
        float y0, off;
        walk(h, 2, m_hipHang - kHangFoot[0] * kl, y0, off);
        // Up at the side, wide of the hip: a leg folds no further than it folds.
        const float T[7]  = { 0.50f, 0.53f, 0.60f, 0.69f, 0.765f, 0.815f, 1.0f };
        const float y[7]  = { y0, y0 + 0.01f * kl, -0.36f * kl, 0.14f * kl, a + 0.08f * kl, a, a };
        const float o[7]  = { wall + off, wall + 0.09f * kl, 0.30f * kl, 0.20f * kl, 0.88f * z1, z1, z1 };
        const float r[7]  = { kFootOut, 0.23f, 0.40f, 0.48f, 0.31f, m_z.stand / kl, m_z.stand / kl };
        const float t[7]  = { 1, 0.9f, 0.55f, 0.1f, 0, 0, 0 };
        const float K[5]  = { 0.50f, 0.59f, 0.70f, 0.80f, 0.92f };
        const float n[5]  = { 0.50f, 0.25f, 0.30f, 0.65f, 1 };
        f.foot[L] = Vec3((L ? 1.0f : -1.0f) * track(T, r, 7, s) * kl, track(T, y, 7, s), track(T, o, 7, s));
        f.toe[L] = track(T, t, 7, s);
        f.knee[L] = track(K, n, 5, s);
    }
    {
        const Hold h[3] = { { 0.0f, 0.11f, -1.58f * kl }, { 0.19f, 0.325f, -1.13f * kl }, { 0.40f, 0.54f, -0.66f * kl } };
        float y0, off;
        walk(h, 3, m_hipHang - kHangFoot[1] * kl, y0, off);
        // Clear of the wall before it goes up, high over the edge, and down once.
        const float T[9]  = { 0.61f, 0.65f, 0.71f, 0.79f, 0.875f, 0.93f, 0.972f, 0.99f, 1.0f };
        const float y[9]  = { y0, y0 + 0.01f * kl, -0.55f * kl, -0.36f * kl, 0.02f * kl, 0.22f * kl, a + 0.040f * kl, a, a };
        const float o[9]  = { wall + off, wall + 0.10f * kl, 0.38f * kl, 0.46f * kl, 0.45f * kl, 0.09f * kl, z2, z2, z2 };
        const float r[9]  = { kFootOut, 0.19f, 0.17f, 0.14f, 0.13f, 0.13f, m_z.stand / kl, m_z.stand / kl, m_z.stand / kl };
        const float t[9]  = { 1, 0.7f, 0.2f, -0.3f, -0.3f, 0.1f, 0, 0, 0 };
        const float n[9]  = { 0.50f, 0.6f, 0.7f, 0.9f, 1, 1, 1, 1, 1 };
        f.foot[R] = Vec3((R ? 1.0f : -1.0f) * track(T, r, 9, s) * kl, track(T, y, 9, s), track(T, o, 9, s));
        f.toe[R] = track(T, t, 9, s);
        f.knee[R] = track(T, n, 9, s);
    }
    const float ground = -m_offer.height + a + 0.02f;
    for (int i = 0; i < 2; ++i) {
        f.foot[i].y = std::max(f.foot[i].y, ground);
        // Nothing there to stand against: the legs hang until they come up over the lip.
        if (hangs) f.footW[i] = smootherstep01(i == L ? (s - 0.36f) / 0.33f : (s - 0.56f) / 0.33f);
        f.thigh[i] = (i == L ? 14.0f : 6.0f) * D;
        f.calf[i] = (i == L ? 27.0f : 15.0f) * D;
    }
    // The hands stay as long as the arms reach, then swing free.
    for (int i = 0; i < 2; ++i) {
        // Caught late on the way, they first come to rest.
        const float off = std::max(i == L ? 0.64f : 0.70f, m_s0 + (i == L ? 0.03f : 0.08f));
        f.handW[i] = 1.0f - smootherstep01((s - off) / 0.16f);
        f.armUp[i] = lerpf(46.0f, i == L ? -14.0f : 18.0f, smoothstep01((s - 0.76f) / 0.24f)) * D;
        f.armBend[i] = lerpf(52.0f, 26.0f, smoothstep01((s - 0.76f) / 0.24f)) * D;
    }
    return f;
}

// ---------------------------------------------------------------------------
void Climb::build(const Frame& f, Pose& p) const {
    const HumanRig& r = *m_rig;
    auto rot = [&](int b, const Quat& q) { p.localRot[(size_t)b] = q; };
    p.resetToBind(r.skel);
    p.localPos[(size_t)r.root] = world(f.hip);
    rot(r.root, Quat::rotY(m_yaw + f.turn) * Quat::rotX(f.pitch - 0.35f * f.curl) * Quat::rotZ(f.roll));
    p.localPos[(size_t)r.pelvis] = Vec3();
    rot(r.pelvis, Quat::identity());
    rot(r.spine1, Quat::rotX(0.30f * f.curl));
    rot(r.spine2, Quat::rotX(0.36f * f.curl));
    rot(r.chest,  Quat::rotX(0.34f * f.curl) * Quat::rotZ(-0.35f * f.roll));
    rot(r.neck, Quat::rotX(0.45f * f.look) * Quat::rotY(0.4f * f.glance));
    rot(r.head, Quat::rotX(0.55f * f.look) * Quat::rotY(0.6f * f.glance));
    p.computeWorld(r.skel);

    const Vec3 n = m_offer.normal, up(0, 1, 0);
    // Reaching up lifts the shoulder with the arm.
    for (int i = 0; i < 2; ++i) {
        const float hy = world(f.hand[i]).y - p.worldPos[(size_t)r.upperarm[i]].y;
        const float lift = 20.0f * D * smoothstep01((hy / m_z.reach - 0.2f) / 0.7f) * f.handW[i];
        rot(r.clav[i], Quat::rotZ(i == 1 ? lift : -lift));
    }
    p.computeWorld(r.skel);
    for (int i = 0; i < 2; ++i) {
        const float sgn = i == 1 ? 1.0f : -1.0f;
        LimbSet free;
        free.up = Quat::rotZ(sgn * 10.0f * D) * Quat::rotX(-f.armUp[i]);
        free.fore = Quat::rotX(-f.armBend[i]);
        free.end = Quat::identity();
        if (f.handW[i] > 0.0f) {
            const Vec3 side = m_right * sgn;
            const Vec3 pole = lerp(side * 0.75f + n * 0.45f - up * 0.65f, lerp(side * 0.80f + n * 0.40f + up * 0.95f, side * 0.45f + n * 1.0f + up * 0.10f, f.press), f.elbowUp[i]);
            const float tilt = lerpf(f.tilt[i], 84.0f * D, f.air[i]);
            Vec3 to = world(lerp(wristAt(f.hand[i], f.tilt[i], f.handIn[i]), f.wrist[i], f.air[i]));
            if (f.air[i] > 0.0f) {
                // Reaching for what is still too far, the elbow does not slam straight.
                const Vec3 sh = p.worldPos[(size_t)r.upperarm[i]], away = to - sh;
                const float x0 = 0.86f, x1 = 0.985f, far_ = length(away) / m_z.reach;
                if (far_ > x0) to = to - away * (f.air[i] * (1.0f - (x0 + (x1 - x0) * (1.0f - std::exp(-(far_ - x0) / (x1 - x0)))) / far_));
            }
            arm(r, p, i, to, pole);
            const float c = std::cos(tilt), s = std::sin(tilt);
            handRot(r, p, i, palmOn(i, -n * c + up * s, up * c + n * s));
            free = mix(free, armSet(r, p, i), f.handW[i]);
        }
        setArm(r, p, i, free);
    }
    for (int i = 0; i < 2; ++i) {
        const float sgn = i == 1 ? 1.0f : -1.0f;
        LimbSet set;
        set.up = Quat::rotZ(sgn * 5.0f * D) * Quat::rotX(-f.thigh[i]);
        set.fore = Quat::rotX(f.calf[i]);
        set.end = Quat::rotX(18.0f * D);
        if (f.footW[i] > 0.0f) {
            // The knee goes with the foot and the hips both.
            const Quat about = Quat::rotY(0.5f * (f.turn + f.footTurn[i]));
            const Vec3 side = rotate(about, m_right) * sgn;
            const Vec3 ahead = rotate(about, -n);
            const Vec3 pole = lerp(ahead * 0.30f + side * 0.95f + up * 0.30f, ahead + side * 0.12f, f.knee[i]);
            leg(r, p, i, world(f.foot[i]), pole);
            const float al = f.toe[i] * 45.0f * D;             // toes up
            const float open = lerpf(i ? 4.0f : 7.4f, 16.0f, saturate(f.toe[i])) * D * sgn;
            const Vec3 fw = rotate(Quat::rotY(open), rotate(Quat::rotY(f.footTurn[i]), -n) * std::cos(al) + up * std::sin(al));
            const Vec3 ux = normalizeSafe(up - fw * dot(up, fw), up);
            footRot(r, p, i, quatFromBasis(cross(ux, fw), ux, fw));
            set = mix(set, legSet(r, p, i), f.footW[i]);
        }
        setLeg(r, p, i, set);
    }
    p.computeWorld(r.skel);
}

// ---------------------------------------------------------------------------
bool Climb::begin(const LedgeOffer& o, const Pose& pose, const Vec3& vel) {
    if (!o.ok || !m_rig || active()) return false;
    m_offer = o;
    m_drift = Vec3();
    m_end = ClimbEnd::None;
    m_finished = false;
    m_right = cross(Vec3(0, 1, 0), -o.normal);
    m_yaw = std::atan2(-o.normal.x, -o.normal.z);
    m_from = pose;
    m_t = 0.0f;
    m_haveHip = false;
    m_out = m_outV = m_sag = m_sagV = m_side = m_sideV = 0.0f;
    m_mid = m_midV = m_glance = 0.0f;
    m_step = 0;
    m_footSide = -1;
    m_wantUp = false;
    m_try = -1.0f;
    m_legT = -1.0f;
    const float half = std::min(m_z.wide + 0.05f * m_z.k, std::min(o.left, o.right) - 0.04f);
    m_hand[0] = -half; m_hand[1] = half;
    m_half = half;
    m_handLift[0] = m_handLift[1] = m_footLift[0] = m_footLift[1] = 0.0f;
    m_inTop = std::min(1.0f, 0.5f * o.depth / (0.30f * m_z.k));
    const float arms = std::min(m_fit.arm[0], m_fit.arm[1]) * 0.6f + std::max(m_fit.arm[0], m_fit.arm[1]) * 0.4f;
    m_hold = cfg.hold * m_phys.strengthPerKg() * sq(arms) * (1.0f - 0.8f * saturate(m_fit.strain));

    // Hanging still, the arms are all but straight: the hips are where that
    // puts them.
    m_hipHang = -1.0f;
    {
        Frame f = pathAt(0.0f);
        f.hand[0] = Vec3(m_hand[0], 0, 0); f.hand[1] = Vec3(m_hand[1], 0, 0);
        for (int pass = 0; pass < 4; ++pass) {
            f.hip.y = m_hipHang;
            build(f, m_work);
            const Vec3 sh = local(m_work.worldPos[(size_t)m_rig->upperarm[1]]);
            const Vec3 wr = wristAt(f.hand[1], f.tilt[1], f.handIn[1]);
            const float flat = sq(sh.x - wr.x) + sq(sh.z - wr.z);
            m_hipHang += wr.y - std::sqrt(std::max(sq(0.965f * m_z.reach) - flat, 0.01f)) - sh.y;
        }
    }

    m_hip0 = local(pose.worldPos[(size_t)m_rig->pelvis]);
    m_v0 = Vec3(dot(vel, m_right), vel.y, dot(vel, o.normal));
    const Vec3 pf = rotate(pose.worldRot[(size_t)m_rig->pelvis], Vec3(0, 0, 1));
    m_yaw0 = wrapPi(std::atan2(pf.x, pf.z) - m_yaw);
    const Vec3 fl = pose.worldPos[(size_t)m_rig->foot[0]], fr = pose.worldPos[(size_t)m_rig->foot[1]];
    m_plant[0] = local(fl); m_plant[1] = local(fr);
    for (int i = 0; i < 2; ++i) {
        const Vec3 d = pose.worldPos[(size_t)m_rig->toe[i]] - pose.worldPos[(size_t)m_rig->foot[i]];
        m_footYaw[i] = m_yaw0 + wrapPi(std::atan2(d.x, d.z) - (i ? 4.0f : -7.4f) * D - m_yaw - m_yaw0);
    }

    if (o.lower) {
        m_flat = false;
        m_lead = 1;
        m_stage = ClimbStage::Turn;
        m_tCatch = 0.34f + 0.42f * std::fabs(m_yaw0) / PI;
        return true;
    }

    // --- the leap -----------------------------------------------------------
    const float in = std::max(-m_v0.z, 0.0f);
    const bool run = in > 1.5f;
    // The leg that is on the ground pushes, the other one goes to the wall.
    m_lead = fl.y < fr.y ? 1 : 0;
    m_planted[0] = m_planted[1] = true;
    if (run) m_planted[m_lead] = false;
    if (hipYAt(0.25f) < m_z.hip - o.height) m_planted[m_lead] = false;      // so low it is a stride
    const float feetY = -o.height + m_z.ankle;
    m_tDip = run ? 0.07f : 0.15f;
    m_dip = (!m_planted[m_lead] ? 0.05f : 0.15f) * m_z.kl;
    m_yOff = -o.height + m_z.hip + 0.07f * m_z.kf;
    for (Vec3& q : m_plant) { q.y = std::max(q.y, feetY); q.z = std::max(q.z, m_z.ball.z + 0.11f * m_z.kf); }

    // How far up the way the hands come on. A high lip is caught at the end of
    // the arms; a low one is already at the chest, and the push goes straight on.
    m_s0 = 0.0f;
    m_flat = false;
    const float hop = m_z.hip - o.height;
    if (hop > m_hipHang) {
        float a = 0.0f, b = 0.68f;
        for (int i = 0; i < 24; ++i) { const float m = 0.5f * (a + b); (hipYAt(m) < hop ? a : b) = m; }
        m_s0 = a;
    }
    const bool canHang = o.height + m_hipHang > 0.62f * m_z.kl;
    if (canHang) m_s0 = 0.0f;
    m_flat = m_s0 > 0.30f;                              // straight onto the palms
    m_hip1 = pathAt(m_s0).hip;
    if (m_s0 <= 0.0f) m_hip1.y += 0.045f * m_z.ka;     // caught a little bent, then let down
    const float vy1 = m_s0 > 0.0f ? 0.7f : -0.55f;
    const float up = m_hip1.y - m_yOff;
    m_vyOff = std::sqrt(std::max(vy1 * vy1 + 2.0f * kG * up, 0.0f));
    float fly;
    const float least = m_s0 > 0.0f ? 1.0f : 1.3f;
    if (m_vyOff < least) {
        m_vyOff = least;
        fly = (m_vyOff + std::sqrt(std::max(m_vyOff * m_vyOff - 2.0f * kG * up, 0.0f))) / kG;
    } else {
        fly = (m_vyOff - vy1) / kG;
    }
    m_tOff = m_tDip + clampf(1.9f * (m_dip + m_yOff - std::min(m_hip0.y, m_yOff)) / m_vyOff, 0.07f, 0.24f);
    m_tCatch = m_tOff + fly;
    // Towards the wall: as fast as it comes, but not through it.
    const float gap = std::max(m_hip0.z - m_hip1.z, 0.0f);
    m_tBrake = m_tCatch;
    m_vz1 = -clampf(1.3f * gap / m_tCatch, 0.80f, 1.3f);    // some of it goes on into the swing
    if (in * m_tCatch > 2.6f * gap) {
        m_tBrake = clampf(2.6f * std::max(gap, 0.05f) / std::max(in, 0.1f), 0.065f, m_tCatch);
        m_vz1 = 0.0f;
    }
    if (legsHang()) {
        // Nothing under the lip to stop the legs: the run goes into the swing.
        m_tBrake = m_tCatch;
        m_vz1 = -std::min(0.75f * in, 1.5f * m_z.k);
    }
    m_foot[0] = -kFootOut * m_z.kl;
    m_foot[1] = kFootOut * m_z.kl;
    m_stage = ClimbStage::Leap;
    return true;
}

// Elbows and knees keep out of the wall: hand and foot stay where they are and
// the joint between turns about the line from one end of the limb to the other.
void Climb::clearJoints(Pose& p, float arms) const {
    const HumanRig& r = *m_rig;
    // A wall that ends above the feet stops nothing under its lower edge.
    const bool ends = legsHang();
    auto there = [&](float y) { return ends ? smoothstep01((y + m_offer.below) / (0.10f * m_z.k) + 1.0f) : 1.0f; };
    // How far along `d` a ball has to go to be out of the corner of the wall.
    auto out = [&](const Vec3& c, float rad, const Vec3& d) {
        const float ez = rad - c.z, ey = rad - c.y;
        if (ez <= 0.0f || ey <= 0.0f) return 0.0f;
        const float tz = d.z > 0.05f ? ez / d.z : 1.0e9f, ty = d.y > 0.05f ? ey / d.y : 1.0e9f;
        // Round the edge itself the way is round too.
        const float q = sq(c.y) + sq(c.z) - sq(rad), b = c.y * d.y + c.z * d.z;
        if (c.y > 0.0f && c.z > 0.0f && q >= 0.0f) return 0.0f;
        float t = std::min(tz, ty);
        if (q < 0.0f) {
            const float tc = -b + std::sqrt(b * b - q);
            if (c.y + d.y * tc >= 0.0f && c.z + d.z * tc >= 0.0f) t = std::min(t, tc);
        }
        return t * there(c.y);
    };
    // Toes first: a foot on its way to the wall stops at it.
    for (int i = 0; i < 2; ++i) {
        const Vec3 an = p.worldPos[(size_t)r.foot[i]];
        const Quat q = p.worldRot[(size_t)r.foot[i]];
        const Vec3 tip = local(an + rotate(q, Vec3(0, m_z.ball.y * 0.6f, m_z.ball.z + 0.055f * m_z.kf)));
        const float in = 0.022f * m_z.kf - tip.z;
        if (in <= 0.0f || tip.y > -0.02f) continue;
        nudgeLeg(r, p, i, an + m_offer.normal * (in * saturate((-0.02f - tip.y) / 0.10f) * there(tip.y)));
    }
    for (int pass = 0; pass < 8; ++pass)
        for (int limb = 0; limb < 4; ++limb) {
            const int i = limb & 1;
            const bool isArm = limb >= 2;
            if (isArm && arms <= 0.0f) continue;
            const int b0 = isArm ? r.upperarm[i] : r.thigh[i], b1 = isArm ? r.lowerarm[i] : r.calf[i], b2 = isArm ? r.hand[i] : r.foot[i];
            const Vec3 a = local(p.worldPos[(size_t)b0]), k = local(p.worldPos[(size_t)b1]), e = local(p.worldPos[(size_t)b2]);
            const float w = smoothstep01(a.y / (0.36f * m_z.k) + 0.5f);
            const Vec3 d = normalize(Vec3(0, w, 1.0f - 0.8f * w));
            const float s = isArm ? m_z.ka : m_z.kl;
            float need = std::max(out(k, (isArm ? 0.048f : 0.088f) * s, d), 2.0f * out((a + k) * 0.5f, (isArm ? 0.045f : 0.090f) * s, d));
            if (!isArm) need = std::max(need, 1.35f * out(a + (k - a) * 0.74f, 0.088f * s, d));
            need = std::max(need, 2.0f * out((k + e) * 0.5f, (isArm ? 0.040f : 0.055f) * s, d));
            if (need <= 0.0f) continue;
            // The joint can only go round a circle; the part of the way that is
            // along its radius does not count.
            const Vec3 u = normalizeSafe(e - a, Vec3(0, -1, 0)), mid = a + u * dot(k - a, u);
            const Vec3 ray = normalizeSafe(k - mid, d);
            const float gain = std::max(1.0f - sq(dot(ray, d)) - sq(dot(u, d)), 0.35f);
            const Vec3 to = k + (d * (std::min(need, 0.25f * s) / gain) + Vec3((i ? 0.4f : -0.4f) * need, 0, 0)) * (isArm ? arms : 1.0f);
            const Quat end = p.worldRot[(size_t)b2];
            Vec3 way = to - mid;
            if (!isArm) {
                // A knee goes out to the side, never round to the back.
                const float R = std::max(length(way), 1.0e-4f), lim = 0.10f * R;
                if (way.z > lim) {
                    const float spare = std::sqrt(std::max(sq(way.z) - sq(lim), 0.0f));
                    way = Vec3(way.x + (i ? spare : -spare), way.y, lim);
                }
            }
            const Vec3 pole = world(mid + way) - world(a);
            if (isArm) { arm(r, p, i, world(e), pole); handRot(r, p, i, end); }
            else       { leg(r, p, i, world(e), pole); footRot(r, p, i, end); }
            p.computeWorld(r.skel);
        }
}

// How far a leg is from its swing to its place on the wall, t from the start.
// A leg takes as long as it takes: after a short hop it arrives after the hands.
float Climb::legOnWall(int i, float t) const {
    const bool first = i == m_lead && !m_planted[i];
    const float a = first ? m_tDip + 0.35f * (m_tCatch - m_tDip) : m_tOff + 0.35f * (m_tCatch - m_tOff);
    const float b = std::max(first ? m_tCatch : m_tCatch + 0.06f, a + 0.26f);
    return smootherstep01((t - a) / (b - a));
}

// A leg that is too short for its place hangs clear of the wall, it is not
// dragged up it.
void Climb::letGoOfWall(Frame& f) const {
    if (m_s > 0.05f) return;
    const float most = 0.985f * (m_rig->thighLen + m_rig->skel.boneLength(m_rig->foot[0]));
    for (int i = 0; i < 2; ++i) {
        const Vec3 d = f.foot[i] - f.hip - Vec3((i ? 0.09f : -0.09f) * m_z.k, -0.06f * m_z.k, 0);
        const float over = length(d) - most;
        if (over > 0.0f) f.foot[i].z = std::max(f.foot[i].z, wallOut() + std::min(3.0f * over, 0.07f * m_z.kl));
    }
}

// The hips go down before a foot is out of the way.
void Climb::aboveGround(Pose& p) const {
    const float ground = m_offer.lip.y - m_offer.height;
    for (int i = 0; i < 2; ++i) {
        const size_t fb = (size_t)m_rig->foot[i], tb = (size_t)m_rig->toe[i];
        const Vec3 an = p.worldPos[fb];
        const float sole = m_z.ball.y - m_z.toe.y;
        const float heel = (an + rotate(p.worldRot[fb], Vec3(0, m_z.ball.y, -0.05f * m_z.kf))).y;
        const float ball = (p.worldPos[tb] + rotate(p.worldRot[tb], Vec3(0, sole, 0))).y;
        const float tip = (p.worldPos[tb] + rotate(p.worldRot[tb], Vec3(0, sole, 0.07f * m_z.kf))).y;
        const float in = ground - std::min(heel, std::min(ball, tip));
        if (in > 0.0f) nudgeLeg(*m_rig, p, i, an + Vec3(0, in, 0));
    }
}

void Climb::leap(float dt, const ClimbInput& in, Pose& out) {
    (void)dt;
    const HumanRig& r = *m_rig;
    const float t = m_t;
    Frame f = pathAt(m_s0);
    f.hand[0] = Vec3(m_hand[0], 0, 0); f.hand[1] = Vec3(m_hand[1], 0, 0);
    f.hip.x = hermite(m_hip0.x, m_v0.x, 0.0f, 0.0f, m_tCatch, t);
    f.hip.z = t < m_tBrake ? hermite(m_hip0.z, m_v0.z, m_hip1.z, m_vz1, m_tBrake, t) : m_hip1.z;
    if (t < m_tDip) f.hip.y = hermite(m_hip0.y, m_v0.y, std::min(m_hip0.y, m_yOff) - m_dip, 0.0f, m_tDip, t);
    else if (t < m_tOff) f.hip.y = hermite(std::min(m_hip0.y, m_yOff) - m_dip, 0.0f, m_yOff, m_vyOff, m_tOff - m_tDip, t - m_tDip);
    else { const float u = t - m_tOff; f.hip.y = m_yOff + m_vyOff * u - 0.5f * kG * u * u; }

    const float fly = std::max(m_tCatch - m_tOff, 0.05f);
    const float u = saturate((t - m_tOff) / fly);               // of the flight
    const float on = smootherstep01(u);
    const Frame g = f;
    f.pitch = lerpf(lerpf(0.0f, 16.0f * D, smoothstep01(t / m_tDip)), g.pitch, smoothstep01((t - m_tDip) / (m_tCatch - m_tDip)));
    if (t > m_tDip) f.pitch -= 16.0f * D * std::sin(PI * saturate((t - m_tDip) / (m_tCatch - m_tDip))) * 0.6f;
    f.curl = lerpf(8.0f * D, g.curl, on);
    f.look = lerpf(-20.0f * D, g.look, on);

    // Arms: back with the dip, then up past the chest and the face, a shoulder's
    // width apart, to over the edge, and down on it. In the air a wrist is where
    // the shoulder has it; the last of the way it belongs to the lip.
    {
        const Quat lean = Quat::rotY(m_yaw) * Quat::rotX(0.6f * f.pitch);
        const Vec3 mid = f.hip + local(m_offer.lip + rotate(lean, Vec3(0, m_z.up, 0.02f * m_z.k)));
        const float t0 = 0.75f * m_tDip, t1 = std::max(m_tOff - 0.02f, t0 + 0.06f), t2 = std::max(m_tCatch, t1 + 0.12f);
        const float T[4] = { t0, t1, t1 + 0.50f * (t2 - t1), t2 };
        const float up[4]  = { -0.30f, 0.02f, 0.40f, 0.52f };
        const float fore[4] = { 0.26f, 0.32f, 0.24f, 0.16f };
        const float arr = saturate((t - T[1]) / (T[3] - T[1]));
        for (int i = 0; i < 2; ++i) {
            const float sgn = i ? 1.0f : -1.0f;
            f.armUp[i] = -34.0f * D * smoothstep01(t / t0) + f.pitch;
            f.armBend[i] = lerpf(20.0f, 46.0f, smoothstep01(t / t0)) * D;
            f.handW[i] = smootherstep01((t - 0.6f * t0) / std::max(t1 - 0.6f * t0, 0.10f));
            f.wrist[i] = mid + Vec3(sgn * (m_z.wide + 0.05f * m_z.ka), track(T, up, 4, t) * m_z.ka, -track(T, fore, 4, t) * m_z.ka);
            // Over the edge and not through it.
            const Vec3 over = wristAt(f.hand[i], f.tilt[i], f.handIn[i]) + Vec3(0, 0.13f, 0.05f) * (m_z.ka * (1.0f - smoothstep01((arr - 0.55f) / 0.45f)));
            f.wrist[i] = lerp(f.wrist[i], over, smootherstep01((arr - 0.15f) / 0.60f));
            // No higher than it takes to come down on it.
            const float half = 0.09f * m_z.ka;
            if (f.wrist[i].y > half) f.wrist[i].y = 2.0f * half - half * std::exp(1.0f - f.wrist[i].y / half);
            // A lip at the chest: in front of the wall until they are over it.
            const float under = 1.0f - smoothstep01((f.wrist[i].y - 0.05f * m_z.ka) / (0.10f * m_z.ka));
            f.wrist[i].z = std::max(f.wrist[i].z, lerpf(f.wrist[i].z, 0.15f * m_z.ka, under));
            f.air[i] = 1.0f - smoothstep01((arr - 0.70f) / 0.30f);
            f.wrist[i] = lerp(over, f.wrist[i], std::min(1.0f, 4.0f * f.air[i]));
        }
    }
    for (int i = 0; i < 2; ++i) f.foot[i].z += 0.18f * m_z.kl * std::sqrt(saturate(1.0f - legOnWall(i, t)));    // straight at the wall, not along it
    build(f, m_work);

    // Legs: on the ground until it is out of reach, then bent, then to the wall.
    for (int i = 0; i < 2; ++i) {
        const LimbSet wall = legSet(r, m_work, i);
        LimbSet free;
        const float sgn = i == 1 ? 1.0f : -1.0f;
        const float splay = (i == m_lead ? lerpf(8.0f, 34.0f, smoothstep01(t / m_tOff)) : lerpf(6.0f, 14.0f, on)) * D;
        float hipA = (i == m_lead ? lerpf(30.0f, 56.0f, smoothstep01(t / m_tOff)) : lerpf(-4.0f, 26.0f, on)) * D;
        const float kneeA = (i == m_lead ? 96.0f : lerpf(14.0f, 52.0f, on)) * D;
        // No higher than there is room for the knee in front of the wall.
        const float room = (f.hip.z - 0.16f * m_z.kl) / (m_rig->thighLen * std::cos(splay));
        hipA = std::min(hipA, std::asin(clampf(room, 0.05f, 0.98f)));
        free.up = Quat::rotZ(sgn * splay) * Quat::rotX(-hipA - f.pitch);
        free.fore = Quat::rotX(kneeA);
        free.end = Quat::rotX(12.0f * D);
        LimbSet s = free;
        if (m_planted[i]) {
            // Up on the ball of the foot as it pushes.
            const float rise = 58.0f * D * smoothstep01((t - 0.6f * m_tDip) / std::max(m_tOff - 0.6f * m_tDip, 0.05f));
            const Vec3 up1 = rotate(Quat::rotX(rise), m_z.toe);
            Vec3 an = m_plant[i] + Vec3(0, m_z.toe.y - up1.y, up1.z - m_z.toe.z);
            // The knee does not slam straight: the foot is drawn up a little first.
            const Vec3 away = an - local(m_work.worldPos[(size_t)r.thigh[i]]);
            const float full = r.thighLen + r.skel.boneLength(r.foot[i]), x0 = 0.945f, far_ = length(away) / full;
            if (far_ > x0) an = an - away * (1.0f - (x0 + (0.995f - x0) * (1.0f - std::exp(-(far_ - x0) / (0.995f - x0)))) / far_);
            // Close to the wall there is only room for the knee at the side.
            const float x = clampf((0.5f * (f.hip.z + an.z) - 0.10f * m_z.kl) / (0.30f * m_z.kl), 0.05f, 0.98f);
            leg(r, m_work, i, world(an), yawFwd(m_yaw) * x + m_right * (sgn * std::sqrt(1.0f - x * x)));
            footRot(r, m_work, i, Quat::rotY(m_yaw) * Quat::rotX(rise));
            const float hold = 1.0f - smoothstep01((t - m_tOff) / 0.14f);
            s = mix(free, legSet(r, m_work, i), hold);
            m_work.localRot[(size_t)r.toe[i]] = Quat::rotX(-rise * hold);      // the toes stay flat
        }
        m_legFree[i] = s;
        setLeg(r, m_work, i, mix(s, wall, legOnWall(i, t)));
    }
    m_work.computeWorld(r.skel);
    aboveGround(m_work);
    clearJoints(m_work, 1.0f);

    const float w = smootherstep01(t / std::max(1.6f * m_tDip, 0.18f));
    if (w < 1.0f) {
        blend(r, m_from, m_work, w, out);
        aboveGround(out);
        clearJoints(out, w);
    } else {
        out = m_work;
    }
    (void)in;
}

// ---------------------------------------------------------------------------
//  Hanging: a body on a pair of springs - the arms, and the legs against the
//  wall - or a pendulum where there is no wall.
// ---------------------------------------------------------------------------
void Climb::swing(float dt) {
    const bool wall = !legsHang();
    const float L = -m_hipHang + 0.1f;
    const float wo = wall ? 8.0f : std::sqrt(kG / L), zo = wall ? 0.30f : 0.17f;
    const float wy = 12.0f, zy = 0.50f;
    const float ws = wall ? 6.5f : std::sqrt(kG / L), zs = wall ? 0.26f : 0.13f;
    const int n = std::max(1, (int)std::ceil(dt * 480.0f));
    const float h = dt / (float)n;
    for (int i = 0; i < n; ++i) {
        m_outV += (-wo * wo * m_out - 2.0f * zo * wo * m_outV) * h;   m_out += m_outV * h;
        m_sagV += (-wy * wy * m_sag - 2.0f * zy * wy * m_sagV) * h;   m_sag += m_sagV * h;
        m_sideV += (-ws * ws * m_side - 2.0f * zs * ws * m_sideV) * h; m_side += m_sideV * h;
        // The body goes along the lip after the hands.
        const float goal = 0.5f * (m_hand[0] + m_hand[1]);
        const float a = 90.0f * (goal - m_mid) - 17.0f * m_midV;
        m_midV += a * h;
        m_mid += m_midV * h;
        m_sideV -= 0.28f * a * h;
    }
    // The legs may swing in under the lip, the chest may not.
    const float stop = wall ? -0.13f * m_z.k : m_offer.below > 0.40f * m_z.k ? -0.20f * m_z.k : -0.45f * m_z.k;
    if (m_out < stop) { m_out = stop; m_outV = std::max(m_outV, 0.0f); }
}

void Climb::footwork(float dt) {
    for (int i = 0; i < 2; ++i) m_footLift[i] = 0.0f;
    const float T = 0.17f;
    if (m_footSide < 0) {
        float worst = 0.070f * m_z.kl;
        for (int i = 0; i < 2; ++i) {
            const float home = m_mid + (i ? kFootOut : -kFootOut) * m_z.kl, e = home - m_foot[i];
            if (std::fabs(e) > worst) {
                worst = std::fabs(e);
                m_footSide = i; m_footT = 0.0f; m_footFrom = m_foot[i];
                m_footTo = home + clampf(m_midV * 0.20f, -0.14f, 0.14f) * m_z.kl;
            }
        }
    }
    if (m_footSide >= 0) {
        m_footT += dt / T;
        const int i = m_footSide;
        m_foot[i] = lerpf(m_footFrom, m_footTo, smootherstep01((m_footT - 0.12f) / 0.76f));
        m_footLift[i] = smoothstep01(std::min(m_footT, 1.0f - m_footT) / 0.42f);
        if (m_footT >= 1.0f) { m_footLift[i] = 0.0f; m_footSide = -1; }
    }
}

void Climb::hang(float dt, const ClimbInput& in) {
    if (!cfg.steady) m_hold -= dt * (m_step ? 1.6f : 1.0f);
    // Hand after hand. The one on the side it goes to first, then the other.
    float left = dt;
    const float T = cfg.shimmyTime / std::max(0.55f, 0.5f + 0.5f * (m_fit.arm[0] + m_fit.arm[1]) * 0.5f);
    for (int guard = 0; guard < 4 && left > 0.0f; ++guard) {
        if (m_step == 0) {
            if (std::fabs(in.along) < 0.25f || m_wantUp) break;
            const int side = in.along > 0.0f ? 1 : 0;
            const float dir = side ? 1.0f : -1.0f;
            const float edge = side ? m_offer.right - 0.05f : -(m_offer.left - 0.05f);
            const float to = dir * std::min(dir * (m_hand[side] + dir * cfg.shimmyStep * m_z.ka), dir * edge);
            if (dir * (to - m_hand[side]) < 0.05f) break;
            m_step = 1; m_stepSide = side; m_stepT = 0.0f; m_stepFrom = m_hand[side]; m_stepTo = to;
        }
        const float use = std::min(left, T * (1.0f - m_stepT));
        m_stepT += use / T;
        left -= use;
        m_hand[m_stepSide] = lerpf(m_stepFrom, m_stepTo, smootherstep01(m_stepT));
        m_handLift[m_stepSide] = std::sin(PI * saturate(m_stepT));
        if (m_stepT >= 0.9999f) {
            m_handLift[m_stepSide] = 0.0f;
            m_hand[m_stepSide] = m_stepTo;
            if (m_step == 1) {
                const float dir = m_stepSide ? 1.0f : -1.0f;
                const int other = 1 - m_stepSide;
                m_step = 2; m_stepT = 0.0f; m_stepFrom = m_hand[other]; m_stepTo = m_stepTo - dir * 2.0f * m_half;
                m_stepSide = other;
            } else {
                m_step = 0;
            }
        }
    }
    footwork(dt);
}

float Climb::ease(float s) const {
    // The pull is slow where the arms are at their weakest: chest to the lip.
    return lerpf(1.0f, 0.72f, std::exp(-sq((s - 0.33f) / 0.10f))) * lerpf(1.0f, 0.75f, smoothstep01((s - 0.82f) / 0.08f));
}

void Climb::finish(ClimbEnd e) {
    m_stage = ClimbStage::None;
    m_end = e;
    m_finished = true;
}

void Climb::update(float dt, const ClimbInput& in, Pose& out) {
    if (!active() || dt <= 0.0f) return;
    m_t += dt;
    if (lengthSq(m_drift) > 0.0f) { shift(m_from, *m_rig, m_drift); m_hipWas += m_drift; m_drift = Vec3(); }
    m_wantUp = m_wantUp || in.up;
    Frame f;
    bool done = false;

    if (m_stage == ClimbStage::Leap) {
        if (m_t < m_tCatch) {
            leap(dt, in, out);
        } else {
            // Both hands are on. What the body still had goes into the swing.
            const float vy = m_s0 > 0.0f ? 0.7f : m_vyOff - kG * (m_tCatch - m_tOff);
            const float late = m_t - m_tCatch;
            m_legT = m_tCatch;
            // The hands stop, the hips go on in under them.
            m_outV = m_s0 > 0.0f ? m_vz1 : std::min(m_vz1, (legsHang() ? -1.0f : -0.45f) * m_z.k);
            // One leg pushed, so he comes on a little aslant.
            m_sideV = m_s0 > 0.0f ? 0.0f : (m_lead ? 0.30f : -0.30f) * m_z.k;
            m_out = 0.0f;
            m_sag = m_s0 > 0.0f ? 0.0f : 0.045f * m_z.ka;
            m_sagV = m_s0 > 0.0f ? 0.0f : vy;
            m_s = m_s0;
            m_stage = ClimbStage::Hang;
            if (m_s0 > 0.0f) {
                const float e = 0.01f;
                const float slope = (hipYAt(m_s0 + e) - hipYAt(m_s0)) / e;
                m_rate = clampf(vy / std::max(slope, 0.1f), 0.5f / cfg.pullTime, 2.2f / cfg.pullTime);
                m_stage = ClimbStage::Pull;
            }
            m_t = late;
            dt = std::max(late, 1.0e-5f);
        }
    }

    if (m_stage == ClimbStage::Hang) {
        hang(dt, in);
        const bool still = m_step == 0;
        if (m_try >= 0.0f) {
            // Tried, and not strong enough: a few inches up and down again.
            m_try += dt / 1.1f;
            m_s = 0.17f * sq(std::sin(PI * saturate(m_try)));
            if (m_try >= 1.0f) { m_try = -1.0f; m_s = 0.0f; m_hold -= 5.0f; }
        } else if (m_wantUp && still) {
            m_wantUp = false;
            if (canPull()) { m_stage = ClimbStage::Pull; m_s = 0.0f; m_rate = 0.0f; }
            else if (m_offer.top) m_try = 0.0f;
        }
        if (in.drop) { done = true; m_end = ClimbEnd::LetGo; }
        else if (m_hold <= 0.0f && !cfg.steady) { done = true; m_end = ClimbEnd::Slipped; }
    } else if (m_stage == ClimbStage::Pull) {
        const float want = 1.0f / (cfg.pullTime / clampf(m_phys.strengthPerKg() * (1.0f - 0.35f * saturate(m_fit.strain)), 0.6f, 1.15f));
        m_rate += (want - m_rate) * (1.0f - std::exp(-9.0f * dt));
        m_s = std::min(1.0f, m_s + m_rate * ease(m_s) * dt);
    } else if (m_stage == ClimbStage::Lower) {
        m_rate += (1.0f / cfg.lowerTime - m_rate) * (1.0f - std::exp(-7.0f * dt));
        m_s = std::max(0.0f, m_s - m_rate * dt);
        if (m_s <= 0.0f) { m_stage = ClimbStage::Hang; m_sagV = -0.12f; m_wantUp = false; }
    }

    if (m_stage == ClimbStage::Hang || m_stage == ClimbStage::Pull || m_stage == ClimbStage::Lower) {
        swing(dt);
        f = pathAt(m_s);
        const float loose = 1.0f - smoothstep01(m_s / 0.40f);
        // Nobody hangs still: he sways, and breathes with the arms over the head.
        const float idle = m_stage == ClimbStage::Hang ? smoothstep01((m_t - 0.6f) / 1.5f) * loose : 0.0f;
        f.hip.x += 0.011f * m_z.k * std::sin(1.65f * m_t) * idle;
        f.hip.z += 0.010f * m_z.k * std::sin(1.10f * m_t + 0.7f) * idle;
        f.hip.y += 0.005f * m_z.k * std::sin(2.30f * m_t) * idle;
        f.roll += 0.8f * D * std::sin(1.65f * m_t + 0.5f) * idle;
        f.hip.x += m_mid + m_side * loose;
        f.hip.z += m_out * loose;
        f.hip.y += 0.5f * sq(m_out) / -m_hipHang * loose * (f.footW[0] < 0.5f ? 1.0f : 0.0f);
        f.hip.y += std::max(m_sag, -0.022f * m_z.ka) * loose;
        // Hips in, the trunk leans back: it all turns about the hands.
        const float lean = m_out / (0.1f - m_hipHang);
        // Swung in, the arms are stopped by the slab and only what is under them goes on.
        const float free = lean * lerpf(1.0f, 1.8f, smoothstep01(-m_out / (0.12f * m_z.k)));
        f.pitch += (legsHang() ? free : 0.50f * m_out / m_z.up) * loose;
        f.roll += -0.9f * m_side / m_z.up * loose;
        for (int i = 0; i < 2; ++i) {
            f.hand[i] = Vec3(m_hand[i], f.hand[i].y + 0.055f * m_z.ka * m_handLift[i], 0.0f);
            // The foot's own place on the wall, then the way up's.
            const float home = f.foot[i].x + m_mid;
            // It changes over with its first step up, in the air.
            const float step = i == m_lead ? (m_s - 0.075f) / 0.14f : m_s / 0.11f;
            f.foot[i].x = lerpf(m_foot[i], home, smootherstep01((step - 0.12f) / 0.76f));
            f.foot[i].z += 0.05f * m_z.kl * m_footLift[i];
            f.foot[i].y += 0.02f * m_z.kl * m_footLift[i];
            if (f.footW[i] < 1.0f) { f.thigh[i] -= 0.35f * lean * loose; f.calf[i] += 0.4f * std::fabs(lean) * loose; }
        }
        if (m_legT >= 0.0f)
            for (int i = 0; i < 2; ++i) f.foot[i].z += 0.18f * m_z.kl * std::sqrt(saturate(1.0f - legOnWall(i, m_legT + dt)));
        const float go = m_step ? (m_stepTo > m_stepFrom ? 1.0f : -1.0f) : 0.0f;
        m_glance += (go * 34.0f * D - m_glance) * (1.0f - std::exp(-7.0f * dt));
        f.glance = m_glance;
        // The last of the strength: the arms shake.
        if (m_stage == ClimbStage::Hang && m_hold < 3.0f && !cfg.steady)
            f.hip.y += 0.004f * m_z.ka * std::sin(m_hold * 58.0f) * (1.0f - m_hold / 3.0f);
        letGoOfWall(f);
        build(f, out);
        // An arm does not get longer. With the hands far apart the body is
        // higher under them.
        for (int pass = 0; pass < 2 && m_s < 0.5f; ++pass) {
            float over = 0.0f;
            for (int i = 0; i < 2; ++i) {
                const Vec3 q = local(out.worldPos[(size_t)m_rig->upperarm[i]]), wr = wristAt(f.hand[i], f.tilt[i], f.handIn[i]);
                const float d = length(wr - q);
                over = std::max(over, (d - 0.985f * m_z.reach) * d / std::max(wr.y - q.y, 0.2f * d));
            }
            if (over <= 0.0f) break;
            f.hip.y += over;
            letGoOfWall(f);
            build(f, out);
        }
        if (m_legT >= 0.0f) {
            m_legT += dt;
            bool there = true;
            for (int i = 0; i < 2; ++i) {
                const float w = legOnWall(i, m_legT);
                if (w >= 1.0f) continue;
                there = false;
                setLeg(*m_rig, out, i, mix(m_legFree[i], legSet(*m_rig, out, i), w));
            }
            if (there) m_legT = -1.0f;
            else out.computeWorld(m_rig->skel);
        }
        clearJoints(out, 1.0f - smoothstep01((m_s - 0.60f) / 0.15f));
        if (m_stage == ClimbStage::Pull && m_s >= 1.0f) { done = true; m_end = ClimbEnd::Top; }
    } else if (m_stage == ClimbStage::Turn) {
        // Round on the feet, one after the other, with the back to the drop.
        const float u = saturate(m_t / m_tCatch), e = smootherstep01(u);
        f = pathAt(1.0f);
        const Vec3 end = f.hip;
        f.hip.x = hermite(m_hip0.x, m_v0.x, 0.0f, 0.0f, m_tCatch, m_t);
        f.hip.z = hermite(m_hip0.z, m_v0.z, end.z, 0.0f, m_tCatch, m_t);
        f.hip.y = lerpf(m_hip0.y, end.y, e) - 0.05f * m_z.kl * std::sin(PI * u);
        f.turn = m_yaw0 * (1.0f - e);
        f.hand[0] = Vec3(m_hand[0], 0, 0); f.hand[1] = Vec3(m_hand[1], 0, 0);
        const int first = m_yaw0 > 0.0f ? 0 : 1;
        for (int i = 0; i < 2; ++i) {
            const float v = saturate(i == first ? u / 0.55f : (u - 0.45f) / 0.55f), g = smootherstep01((v - 0.14f) / 0.64f);
            f.foot[i] = lerp(m_plant[i], f.foot[i], g) + Vec3(0, 0.07f * m_z.kl * smoothstep01(std::min(v, 1.0f - v) / 0.42f), 0);
            // It stays as it stands, and turns in the air.
            f.footTurn[i] = m_footYaw[i] * (1.0f - g);
            f.knee[i] = 1.0f;
        }
        build(f, m_work);
        const float w = smootherstep01(m_t / 0.16f);
        if (w < 1.0f) blend(*m_rig, m_from, m_work, w, out);
        else out = m_work;
        if (u >= 1.0f) {
            m_stage = ClimbStage::Lower;
            m_s = 1.0f;
            m_rate = 0.0f;
            m_foot[0] = -kFootOut * m_z.kl;
            m_foot[1] = kFootOut * m_z.kl;
        }
    }

    const Vec3 hip = out.worldPos[(size_t)m_rig->pelvis];
    if (m_haveHip && dt > 1.0e-4f) m_vel = (hip - m_hipWas) / dt;
    m_hipWas = hip;
    m_haveHip = true;
    if (done) {
        const ClimbEnd e = m_end;
        if (e == ClimbEnd::Top) m_vel = m_offer.depth < 0.55f * m_z.k ? -m_offer.normal * 1.6f : Vec3();
        else if (e == ClimbEnd::LetGo) m_vel += m_offer.normal * 0.55f + Vec3(0, -0.2f, 0);
        finish(e);
    }
}

} // namespace pm
