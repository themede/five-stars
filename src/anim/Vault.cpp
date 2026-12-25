// =============================================================================
//  Vault.cpp - what Space does at an edge, and the climb itself.
//
//  A move is planned once, when it begins: each foot, each hand and the hips
//  get their track of places against time (VaultTrack), in metres of this body
//  and in the frame of the edge. After that nothing is decided any more, every
//  frame only reads the tracks and then sees to it that what carries is
//  reached: a heel comes up first, then the hips give way.
// =============================================================================
#include "Vault.h"
#include <cmath>
#include <algorithm>

namespace pm {

static Vec3 yawFwd(float yaw)   { return Vec3(std::sin(yaw), 0.0f, std::cos(yaw)); }
static Vec3 yawRight(float yaw) { return Vec3(std::cos(yaw), 0.0f, -std::sin(yaw)); }
static Vec3 turned(const Vec3& v, float yaw) { return yawRight(yaw) * v.x + yawFwd(yaw) * v.z + Vec3(0, v.y, 0); }
static Vec3 unturned(const Vec3& v, float yaw) { return Vec3(dot(v, yawRight(yaw)), v.y, dot(v, yawFwd(yaw))); }

// 0 before a, 1 after b, soft at both ends.
static float ramp(float a, float b, float u) { return smoothstep01((u - a) / std::max(b - a, 1.0e-4f)); }

const char* spaceMoveName(SpaceMove m) {
    switch (m) {
    case SpaceMove::Walk: return "walk";
    case SpaceMove::Over: return "over";
    case SpaceMove::Onto: return "onto";
    case SpaceMove::Hang: return "hang";
    default:              return "jump";
    }
}

const char* vaultKindName(VaultKind k) {
    switch (k) {
    case VaultKind::Step:   return "step over";
    case VaultKind::Vault:  return "vault";
    case VaultKind::StepUp: return "step up";
    case VaultKind::Hand:   return "hand and foot";
    case VaultKind::Climb:  return "climb onto";
    case VaultKind::Leap:   return "leap onto";
    default:                return "none";
    }
}

const char* vaultStageName(VaultStage s) {
    switch (s) {
    case VaultStage::Plant: return "plant";
    case VaultStage::Hang:  return "hang";
    case VaultStage::Swing: return "swing";
    case VaultStage::Land:  return "land";
    default:                return "none";
    }
}

// ---------------------------------------------------------------------------
//  What Space does here
// ---------------------------------------------------------------------------
static bool overlapXZ(const Vec3& p, float radius, const VaultBox& b) {
    const Vec3 q = unturned(p - b.center, b.yaw);
    const float ox = std::max(std::fabs(q.x) - b.half.x, 0.0f);
    const float oz = std::max(std::fabs(q.z) - b.half.z, 0.0f);
    return (ox == 0.0f && oz == 0.0f) || ox * ox + oz * oz < radius * radius;
}

static bool blockedAt(const Vec3& p, float radius, float y0, float y1,
                      const VaultBox* boxes, int count, int skip) {
    for (int i = 0; i < count; ++i) {
        if (i == skip) continue;
        const VaultBox& b = boxes[i];
        if (b.half.x < 0.02f && b.half.z < 0.02f) continue;
        if (b.center.y + b.half.y < y0 || b.center.y - b.half.y > y1) continue;
        if (overlapXZ(p, radius, b)) return true;
    }
    return false;
}

VaultOffer decideSpace(const Vec3& feet, float yaw, float groundY, float speed,
                       float bodyHeight, const VaultBox* boxes, int count,
                       const VaultConfig& cfg,
                       float (*heightFn)(void*, float, float), void* heightUser) {
    VaultOffer best;
    if (!boxes || count <= 0 || bodyHeight < 0.8f) return best;

    const Vec3 F = yawFwd(yaw);
    const float k = bodyHeight / kRefHeight;
    const float bodyR = clampf(bodyHeight * 0.16f, 0.22f, 0.34f);
    const bool  run = speed >= cfg.runSpeed;
    const float reach = cfg.reach + cfg.reachPerSpeed * std::max(0.0f, speed - 1.5f);

    for (int i = 0; i < count; ++i) {
        const VaultBox& b = boxes[i];
        if (b.half.x < 0.02f && b.half.z < 0.02f) continue;
        const float top = b.center.y + b.half.y;
        // A roof you walk under, or something you are standing on.
        if (b.center.y - b.half.y > groundY + 0.38f) continue;
        const float height = top - groundY, share = height / bodyHeight;
        if (height < cfg.minHeight * 0.4f || share > cfg.hangFrac) continue;

        const Vec3 at = unturned(feet - b.center, b.yaw), look = unturned(F, b.yaw);
        for (int face = 0; face < 4; ++face) {
            const bool  ax = face < 2;
            const float sign = face & 1 ? -1.0f : 1.0f;
            const Vec3  n = ax ? Vec3(sign, 0, 0) : Vec3(0, 0, sign);
            const Vec3  along(-n.z, 0.0f, n.x);
            const float deep = 2.0f * (ax ? b.half.x : b.half.z), side = ax ? b.half.z : b.half.x;
            const float dist = dot(at, n) - deep * 0.5f;
            const float align = -dot(look, n);
            if (dist < 0.05f || dist > reach || align < cfg.minAlign) continue;
            const float slip = dot(at, along);
            if (std::fabs(slip) > side + cfg.maxSideSlip) continue;

            VaultOffer o;
            o.normal = turned(n, b.yaw);
            o.height = height;
            o.share = share;
            o.thickness = deep;
            o.width = 2.0f * side;
            o.align = align;
            o.dist = dist;
            o.box = i;
            o.id = b.id;
            const auto place = [&](float s, float x) {
                return b.center + turned(n * (deep * 0.5f - s) + along * x, b.yaw);
            };
            // Where he is aimed at, not where he stands: on a slant he goes on.
            const float drift = clampf(dot(look, along) / std::max(align, 0.5f) * dist, -0.4f, 0.4f);
            const float keep = std::max(side - 0.19f * k, 0.0f);
            const float x = clampf(slip + drift, -keep, keep);
            o.lip = place(0.0f, x);              o.lip.y = top;
            o.approach = place(-cfg.standGap, x);
            o.approach.y = heightFn ? heightFn(heightUser, o.approach.x, o.approach.z) : groundY;

            // Something else stands between him and it.
            bool behind = false;
            for (float w : { 0.35f, 0.7f, 1.0f }) {
                Vec3 q = lerp(feet, o.lip + o.normal * 0.12f, w);
                behind |= blockedAt(q, 0.09f, groundY + 0.18f, groundY + bodyHeight * 0.8f, boxes, count, i);
            }
            if (behind) continue;

            // ---- room on top: for the feet, and for the rest of him
            const bool feetFit = deep >= cfg.feetDeep * k && o.width >= cfg.feetWide * k;
            float in = 0.0f;
            bool  room = false;
            if (feetFit) {
                const float heel = 0.065f * k, toe = 0.20f * k;
                in = clampf(deep < 0.60f * k ? deep * 0.5f - 0.055f * k : 0.24f * k, heel, std::max(deep - toe, heel));
                if (run) in = std::max(in, std::min(0.24f * k + 0.09f * speed, deep - 0.30f * k));
                for (float back : { 0.0f, 0.5f, 1.0f }) {       // not so far in, if something stands there
                    const float s = lerpf(in, heel, back);
                    const Vec3 q = place(s, x);
                    if (blockedAt(q, 0.17f * k, top + 0.10f, top + bodyHeight * 0.96f, boxes, count, i)) continue;
                    room = true; in = s;
                    break;
                }
            }
            // ---- and the ground beyond
            const float strideMost = cfg.strideFrac * bodyHeight;
            Vec3 beyond = place(deep + cfg.standGap * k, x);
            beyond.y = heightFn ? heightFn(heightUser, beyond.x, beyond.z) : groundY;
            const bool overFits = deep <= cfg.overMost && share <= cfg.climbFrac && beyond.y < top + 0.05f &&
                groundY - beyond.y <= cfg.maxDrop && (height <= strideMost || o.width >= 0.30f) &&
                !blockedAt(beyond, bodyR, beyond.y + 0.18f, beyond.y + bodyHeight * 0.88f, boxes, count, i);

            if (height < cfg.minHeight || (share <= cfg.walkFrac && height < 0.02f + cfg.minHeight)) {
                o.move = SpaceMove::Walk;
            } else if (share > cfg.climbFrac) {
                if (o.width < 0.45f) continue;
                o.move = SpaceMove::Hang;
            } else if (overFits && (!room || (run && deep <= cfg.overThick))) {
                o.move = SpaceMove::Over;
                o.kind = height <= strideMost ? VaultKind::Step : VaultKind::Vault;
                o.land = beyond;
                o.ok = true;
            } else if (room) {
                o.move = SpaceMove::Onto;
                o.kind = share <= cfg.stepFrac ? VaultKind::StepUp
                       : share > cfg.handFrac  ? VaultKind::Climb
                       : run                   ? VaultKind::Leap : VaultKind::Hand;
                o.land = place(in, x);
                o.land.y = top;
                o.room = std::max(deep - in - 0.20f * k, 0.0f);
                o.ok = true;
            } else continue;

            // The nearest, then the one he is more aimed at.
            const bool better = best.box < 0 || o.dist < best.dist - 0.04f ||
                (std::fabs(o.dist - best.dist) <= 0.04f && o.align > best.align);
            if (better) best = o;
        }
    }
    return best;
}

VaultOffer findVault(const Vec3& feet, float yaw, float groundY, float bodyHeight,
                     const VaultBox* boxes, int count, const VaultConfig& cfg,
                     float (*heightFn)(void*, float, float), void* heightUser) {
    const VaultOffer o = decideSpace(feet, yaw, groundY, 0.0f, bodyHeight, boxes, count, cfg, heightFn, heightUser);
    return o.ok ? o : VaultOffer();
}

// ---------------------------------------------------------------------------
//  A track
// ---------------------------------------------------------------------------
template <int N> void VaultTrack<N>::key(float at, const float (&x)[N]) {
    if (n > 0 && at < t[n - 1] + 1.0e-3f) {
        if (n > 1 && at < t[n - 2] + 1.0e-3f) return;   // in the past: too late for it
        --n;
    }
    if (n == kMost) return;
    t[n] = at;
    for (int c = 0; c < N; ++c) v[n][c] = x[c];
    ++n;
}

template <int N> void VaultTrack<N>::sample(float at, float (&x)[N]) const {
    if (n < 1) { for (float& c : x) c = 0.0f; return; }
    if (at <= t[0] || n < 2) { for (int c = 0; c < N; ++c) x[c] = v[0][c]; return; }
    if (at >= t[n - 1]) { for (int c = 0; c < N; ++c) x[c] = v[n - 1][c]; return; }
    int i = 0;
    while (at >= t[i + 1]) ++i;
    const float h = t[i + 1] - t[i], u = (at - t[i]) / h, u2 = u * u, u3 = u2 * u;
    for (int c = 0; c < N; ++c) {
        // Monotone cubic (Fritsch and Carlson): between two equal keys it is a line,
        // at a turning point it is flat, and it never overshoots a key.
        const auto slope = [&](int j) {
            const float end = j == 0 ? in : out;
            if (j == 0 || j == n - 1) {
                if (c != 0) return 0.0f;
                const int a = j == 0 ? 0 : n - 2;
                const float d = (v[a + 1][c] - v[a][c]) / (t[a + 1] - t[a]);
                return d * end <= 0.0f ? 0.0f : signf(end) * std::min(std::fabs(end), 3.0f * std::fabs(d));
            }
            const float h0 = t[j] - t[j - 1], h1 = t[j + 1] - t[j];
            const float d0 = (v[j][c] - v[j - 1][c]) / h0, d1 = (v[j + 1][c] - v[j][c]) / h1;
            if (d0 * d1 <= 0.0f) return 0.0f;
            const float w0 = 2.0f * h1 + h0, w1 = h1 + 2.0f * h0;
            return (w0 + w1) / (w0 / d0 + w1 / d1);
        };
        x[c] = v[i][c] * (2 * u3 - 3 * u2 + 1) + v[i + 1][c] * (3 * u2 - 2 * u3) +
               h * (slope(i) * (u3 - 2 * u2 + u) + slope(i + 1) * (u3 - u2));
    }
}

// ---------------------------------------------------------------------------
void Vault::init(HumanRig* rig) {
    m_rig = rig;
    if (rig) m_height = rig->height;
    reset();
}

void Vault::reset() {
    m_offer = VaultOffer();
    m_stage = VaultStage::None;
    m_feet = m_leftover = Vec3();
    m_yaw = m_yaw0 = m_yaw1 = m_speed = 0.0f;
    m_t = m_u = m_clear = 0.0f;
    m_lead = 1; m_last = 0;
    m_finished = false;
    m_landing = Landing();
    for (int i = 0; i < 2; ++i) m_footHold[i] = m_handHold[i] = m_kneeW[i] = 0.0f;
}

void Vault::setBody(const Physique& p) {
    m_phys = p;
    m_height = p.height;
}

void Vault::setBody(float height, float mass) {
    m_height = height;
    m_phys.height = height;
    m_phys.mass = mass;
}

VaultOffer Vault::probe(const Vec3& feet, float yaw, float groundY,
                        const VaultBox* boxes, int count,
                        float (*heightFn)(void*, float, float),
                        void* heightUser, float speed) const {
    return decideSpace(feet, yaw, groundY, speed, m_height, boxes, count, cfg, heightFn, heightUser);
}

Vec3 Vault::world(float s, float x, float y) const { return m_at + m_ahead * s + m_side * x + Vec3(0, y, 0); }

Vec3 Vault::ballOf(const HumanRig& rig, const Pose& p, int side) {
    return p.worldPos[rig.foot[side]] + rotate(p.worldRot[rig.foot[side]], Vec3(0, -rig.ankleHeight, rig.plan.ballZ));
}

// The palm rests on its heel: this far along the hand and this far under the wrist.
static constexpr float kPalmOut = 0.070f, kPalmDown = 0.030f;
Vec3 Vault::palmOf(const HumanRig& rig, const Pose& p, int side) {
    const float k = rig.handScale;
    return p.worldPos[rig.hand[side]] + rotate(p.worldRot[rig.hand[side]], Vec3(side == 1 ? -kPalmDown * k : kPalmDown * k, -kPalmOut * k, 0));
}

bool Vault::begin(const VaultOffer& o, const Vec3& feet, float yaw, float speed, const Pose* now) {
    if (!m_rig || !o.ok || m_stage != VaultStage::None) return false;
    m_offer = o;
    m_speed = std::max(speed, 0.0f);
    m_yaw = m_yaw0 = wrapPi(yaw);
    m_yaw1 = std::atan2(-o.normal.x, -o.normal.z);      // he comes off it facing the way it was taken
    m_ahead = yawFwd(m_yaw1);
    m_side = yawRight(m_yaw1);
    m_at = Vec3(o.lip.x, feet.y, o.lip.z);
    m_feet = feet;
    m_t = m_u = m_clear = 0.0f;
    m_finished = false;
    m_stage = VaultStage::Plant;
    // A runner keeps most of his way, and on top as much as he can stop on.
    float keep = 0.0f;
    if (o.move == SpaceMove::Over) {
        const float own = 0.55f + 0.45f * saturate(m_speed);
        keep = std::max(own, (o.kind == VaultKind::Step ? 0.92f : 0.80f) * m_speed);
    } else if (m_speed > 0.8f) {
        keep = std::min((o.kind == VaultKind::Climb ? 0.25f : 0.62f) * m_speed, 0.5f + std::sqrt(7.0f * o.room));
    }
    m_leftover = m_ahead * keep;
    plan(now && (int)now->worldPos.size() > m_rig->foot[1] ? now : nullptr);
    writeLanding();
    return true;
}

void Vault::carry(const Vec3& d) {
    if (m_stage == VaultStage::None || lengthSq(d) < 1.0e-12f) return;
    m_offer.approach += d;
    m_offer.lip += d;
    m_offer.land += d;
    m_at += d;
    m_feet += d;
}

void Vault::writeLanding() {
    const VaultOffer& o = m_offer;
    m_landing = Landing();
    m_landing.kind = o.kind;
    m_landing.speed = lengthXZ(m_leftover);
    if (o.move != SpaceMove::Over) return;               // nothing fell
    m_landing.drop = std::max(0.0f, o.lip.y - o.land.y);
    m_landing.bank = std::max(0.0f, o.approach.y - o.land.y);
    const float frac = o.kind == VaultKind::Step ? 0.32f : 0.45f;
    m_landing.effective = m_landing.drop * frac + m_landing.bank * 0.50f;
    m_landing.landVy = m_landing.effective > 0.04f ? -std::sqrt(2.0f * 9.81f * m_landing.effective) : 0.0f;
}

float Vault::absorbDrop(float grip, float limp) const {
    // A healthy body catches about a shin-height drop on dry shoes.
    // Wet soles, a bad leg and leftover speed all shrink that.
    const Landing& L = m_landing;
    float a = 0.62f;
    a *= lerpf(0.42f, 1.0f, clampf(grip, 0.14f, 1.0f));
    a *= lerpf(1.0f, 0.52f, saturate(limp));
    a *= lerpf(1.0f, 0.68f, saturate((L.speed - 1.20f) / 2.40f));
    if (L.kind == VaultKind::Step) a += 0.16f;
    return std::max(a, 0.12f);
}

bool Vault::shouldTrip(float grip, float limp) const {
    return m_landing.effective > absorbDrop(grip, limp);
}

float Vault::tripStrength(float grip, float limp) const {
    const float over = std::max(0.0f, m_landing.effective - absorbDrop(grip, limp));
    return clampf(0.28f + over / 0.50f + 0.14f * m_landing.speed, 0.28f, 1.20f);
}

// ---------------------------------------------------------------------------
//  The plan
// ---------------------------------------------------------------------------
void Vault::body(float t, float s, float x, float y, float pitch, float bend,
                 float roll, float twist, float armL, float armR) {
    // He never goes back on his way.
    if (m_body.n > 0) s = std::max(s, m_body.v[m_body.n - 1][S]);
    const float v[BodyN] = { s, x, y, pitch, bend, roll, twist, armL, armR };
    m_body.key(t, v);
}

void Vault::still(int f, float until) {
    Foot& T = m_feetT[f];
    float v[FootN];
    for (int c = 0; c < FootN; ++c) v[c] = T.v[T.n - 1][c];
    if (until > T.t[T.n - 1] + 2.0e-3f) T.key(until, v);
}

void Vault::push(int f, float at, float toe) {
    Foot& T = m_feetT[f];
    still(f, at - 0.16f / m_pace);
    float v[FootN];
    for (int c = 0; c < FootN; ++c) v[c] = T.v[T.n - 1][c];
    v[Toe] = toe;
    if (at > T.t[T.n - 1] + 2.0e-3f) T.key(at, v);
}

void Vault::pass(int f, float t, float s, float x, float y, float toe) {
    Foot& T = m_feetT[f];
    const float v[FootN] = { s, x, y, toe, 0.5f * T.v[T.n - 1][Turn], 0.0f };
    T.key(t, v);
}

void Vault::put(int f, float t, float s, float x, float y) {
    const float v[FootN] = { s, x, y, 0.0f, 0.0f, 1.0f };
    m_feetT[f].key(t, v);
}

// On to the top: first up along the face, then in over the edge, then down.
void Vault::up(int f, float t0, float t1, float s, float x, float clear, float wide) {
    const Foot& T = m_feetT[f];
    const float s0 = T.v[T.n - 1][S], x0 = T.v[T.n - 1][X], d = t1 - t0;
    const float toe = 0.095f * m_k;                     // of the shoe, past the ball
    wide *= f ? 1.0f : -1.0f;
    pass(f, t0 + 0.46f * d, std::min(lerpf(s0, s, 0.30f), -toe), lerpf(x0, x, 0.5f) + wide, m_top + clear, 0.30f);
    pass(f, t0 + 0.76f * d, lerpf(std::min(s0, -toe), s, 0.80f), lerpf(x0, x, 0.9f) + 0.7f * wide, m_top + clear, -0.06f);
    put(f, t1, s, x, m_top);
}

void Vault::hold(int h, float from, float on, float off, float gone, float s, float x) {
    m_palmS[h] = s;
    m_palmX[h] = x;
    Hand& T = m_handT[h];
    T.clear();
    // An arm needs its time to get there, however quick the rest is.
    on = std::max(on, from + (m_speed > 1.0f ? 0.26f : 0.34f));
    off = std::max(off, on + 0.02f);
    gone = std::max(gone, off + 0.16f);
    T.key(from, { 0.0f });
    T.key(on, { 1.0f });
    T.key(off, { 1.0f });
    T.key(gone, { 0.0f });
}

void Vault::setTimes(float a, float b, float c) { m_cut[0] = a; m_cut[1] = b; m_cut[2] = c; }

void Vault::plan(const Pose* now) {
    const HumanRig& rig = *m_rig;
    const VaultOffer& o = m_offer;
    m_k = rig.scale;
    m_foot = rig.plan.ballZ;
    m_stand = rig.skel.bindWorldPos[rig.pelvis].y * 0.982f;
    m_top = o.lip.y - m_at.y;
    m_deep = o.thickness;
    const Vec3 land = o.land - m_at;
    m_end = dot(land, m_ahead);
    m_endX = dot(land, m_side);
    m_low = land.y;
    m_pace = lerpf(1.0f, 1.75f, saturate((m_speed - 1.0f) / 4.0f)) / lerpf(0.94f, 1.06f, saturate((m_height - 1.55f) / 0.40f));

    // ---- as he is now
    float start[2][FootN];
    for (int i = 0; i < 2; ++i) {
        Vec3 b;
        float toe = 0.0f, turn = wrapPi(m_yaw0 - m_yaw1);
        if (now) {
            b = ballOf(rig, *now, i);
            const Vec3 f = rotate(now->worldRot[rig.foot[i]], Vec3(0, 0, 1));
            toe = std::asin(clampf(-f.y, -0.9f, 0.9f));
            turn = wrapPi(std::atan2(f.x, f.z) - m_yaw1);
        } else {
            b = m_feet + yawRight(m_yaw0) * ((i ? 1.0f : -1.0f) * (rig.hipHalfWidth + 0.02f)) + yawFwd(m_yaw0) * m_foot;
        }
        b = b - m_at;
        const float y = b.y < 0.03f ? 0.0f : b.y;
        const float v[FootN] = { dot(b, m_ahead), dot(b, m_side), y, y > 0.0f ? toe : std::max(toe, 0.0f), turn, y > 0.0f ? 0.0f : 1.0f };
        for (int c = 0; c < FootN; ++c) start[i][c] = v[c];
        m_feetT[i].clear();
        m_feetT[i].key(0.0f, v);
        m_handT[i].clear();
        m_handT[i].key(0.0f, { 0.0f });
        for (float& c : m_knee[i]) c = -1.0f;
    }
    Vec3 hip = now ? now->worldPos[rig.pelvis] : m_feet + Vec3(0, m_stand, 0);
    hip = hip - m_at;
    m_body.clear();
    body(0.0f, dot(hip, m_ahead), dot(hip, m_side), hip.y, 0.04f, 0.04f);
    m_body.in = m_speed * std::max(dot(yawFwd(m_yaw0), m_ahead), 0.0f);
    m_body.out = lengthXZ(m_leftover);

    // ---- the foot he pushes from, and a step up to it if that is far
    static const float from[] = { 0, -0.22f, -0.31f, -0.21f, -0.23f, -0.27f, -0.30f };      // ball, by VaultKind
    float base = from[(int)o.kind] * m_k;
    if (o.kind == VaultKind::Leap) base -= 0.055f * m_speed;
    if (o.kind == VaultKind::Vault || o.kind == VaultKind::Step) base -= 0.035f * std::max(m_speed - 1.5f, 0.0f);
    // The one in the air is on its way to the ground; then the one behind.
    const float lift0 = start[0][Y], lift1 = start[1][Y];
    int pushes = lift0 > 0.02f || lift1 > 0.02f ? (lift1 > lift0 ? 1 : 0) : (start[1][S] < start[0][S] - 0.03f ? 1 : 0);
    const float behind = base - start[pushes][S];
    const bool walkIn = behind > 0.15f || start[pushes][Y] > 0.0f;
    if (!walkIn) pushes = 1 - pushes;                   // no step needed: the one behind goes up
    const int R = pushes, L = 1 - pushes;
    m_lead = L;
    m_last = R;
    float t0 = 0.0f;
    if (walkIn) {
        const float to = std::max(base, start[R][S]), way = to - start[R][S];
        const bool stops = o.kind == VaultKind::Hand || o.kind == VaultKind::Climb || o.kind == VaultKind::Vault;
        const float hipWay = to - m_foot - m_body.v[0][S];
        t0 = m_speed > 1.2f ? clampf(std::max(0.62f * way, (stops ? 1.30f : 1.0f) * hipWay) / m_speed, 0.10f, 0.36f) : clampf(0.20f + 0.26f * way, 0.20f, 0.44f);
        const float x = m_endX + (R ? 1.0f : -1.0f) * 0.10f * m_k;
        pass(R, 0.5f * t0, lerpf(start[R][S], to, 0.55f), lerpf(start[R][X], x, 0.5f), std::max(0.07f * m_k, 0.7f * start[R][Y]), 0.10f);
        put(R, t0, to, x, 0.0f);
        body(t0, to - m_foot - 0.03f * m_k, m_endX * 0.8f, m_stand - 0.035f * m_k, 0.10f, 0.08f);
        if (m_speed > 3.0f) m_feetT[L].v[0][Hold] = 0.9f;       // at a run it is leaving already
        // The other one is too far behind to stand on: it comes along, and
        // where he stops for the hands it comes down beside the first.
        if (start[L][S] < to - 0.42f * m_k) {
            const float near_ = to - 0.09f * m_k, lx = m_endX + (L ? 1.0f : -1.0f) * 0.10f * m_k;
            push(L, 0.22f * t0, 0.8f);
            pass(L, 0.85f * t0, lerpf(start[L][S], near_, 0.55f), lerpf(start[L][X], lx, 0.6f), 0.12f * m_k, 0.70f);
            if (o.kind == VaultKind::Vault || o.kind == VaultKind::Climb) put(L, t0 + 0.13f, near_, lx, 0.0f);
        }
    }
    switch (o.kind) {
    case VaultKind::Step:   if (m_deep > 0.24f * m_k) planAcross(t0); else planStride(t0); break;
    case VaultKind::Vault:  planVault(t0);  break;
    case VaultKind::Hand:   planHand(t0);   break;
    case VaultKind::Climb:  planClimb(t0);  break;
    case VaultKind::Leap:   planLeap(t0);   break;
    default:                planStepUp(t0); break;
    }
    m_T = m_body.t[m_body.n - 1];
    for (Vec3& v : m_lag) v = Vec3();
    planHands();
    planLag();
    planElbowsAndKnees();
}

float Vault::inside(const Vec3& p, float skin) const {
    const Vec3 d = p - m_at;
    const float s = dot(d, m_ahead);
    return std::min(std::min(s + skin, m_deep + skin - s), m_top + skin - d.y);
}

// The least turn about the line from root to end that keeps the joint between
// them out of the thing.
float Vault::turnOut(const Vec3& root, const Vec3& end, const Vec3& pole, float side,
                     float L1, float L2, float skin, bool shin) const {
    const float d = clampf(length(end - root), 0.05f, (L1 + L2) * 0.995f);
    const Vec3 u = normalizeSafe(end - root, Vec3(0, -1, 0));
    const Vec3 v = normalizeSafe(pole - u * dot(pole, u), m_ahead);
    const Vec3 r = cross(v, u) * side;
    const float ca = clampf((L1 * L1 + d * d - L2 * L2) / (2.0f * L1 * d), -1.0f, 1.0f), sa = std::sqrt(1.0f - ca * ca);
    float best = 0.0f, least = 1.0e9f, was = 0.0f;
    for (int i = 0; i <= 36; ++i) {
        const float a = 0.05f * i;
        const Vec3 mid = root + u * (L1 * ca) + (v * std::cos(a) + r * std::sin(a)) * (L1 * sa);
        float in = inside(mid, skin);
        if (shin) in = std::max(in, inside(lerp(mid, end, 0.45f), skin));
        if (in <= 0.0f) return i ? a - 0.05f + 0.05f * was / std::max(was - in, 1.0e-4f) : 0.0f;
        if (in < least - 1.0e-3f) { least = in; best = a; }
        was = in;
    }
    return best;
}

// A hand goes when the body rises out of its reach, not later: it would hold
// him down and then let him shoot up.
void Vault::planHands() {
    Pose p;
    p.init(m_rig->skel);
    const float t = m_t;
    const Vec3 feet = m_feet;
    m_loose = true;
    for (int h = 0; h < 2; ++h) {
        Hand& T = m_handT[h];
        if (T.n < 4) continue;
        const float on = T.t[1], off = T.t[2], gone = T.t[3];
        float last = off;
        for (int j = 0; j <= 30; ++j) {
            m_t = lerpf(on, off, j / 30.0f);
            buildPose(p);
            if (m_short[h] <= 0.015f * m_k) last = m_t;
        }
        if (last > off - 0.01f) continue;
        last = std::max(last, on + 0.06f);
        T.t[2] = last;
        T.t[3] = std::max(last + 0.16f, last + 0.8f * (gone - off));
    }
    m_loose = false;
    m_t = t;
    m_feet = feet;
}

void Vault::planLag() {
    Pose p;
    p.init(m_rig->skel);
    const float t = m_t;
    const Vec3 feet = m_feet;
    Vec3 raw[kOut + 1];
    for (Vec3& v : m_lag) v = Vec3();
    for (int j = 0; j <= kOut; ++j) {
        m_t = m_T * (float)j / kOut;
        buildPose(p);
        raw[j] = m_gave;
    }
    m_t = t;
    m_feet = feet;
    const float dt = m_T / kOut, fade = 0.30f;
    for (int j = 1; j <= kOut; ++j) {
        for (int n = j - 1; n >= 0 && (j - n) * dt < fade; --n) {
            const Vec3 v = raw[n] * (1.0f - smoothstep01((j - n) * dt / fade));
            if (lengthSq(v) > lengthSq(m_lag[j])) m_lag[j] = v;
        }
    }
}

void Vault::planElbowsAndKnees() {
    float raw[4][kOut + 1];
    Pose p;
    p.init(m_rig->skel);
    const float t = m_t;
    const Vec3 feet = m_feet;
    m_measure = true;
    for (int j = 0; j <= kOut; ++j) {
        m_t = m_T * (float)j / kOut;
        for (int i = 0; i < 4; ++i) m_need[i] = m_out[i][j] = 0.0f;
        buildPose(p);
        for (int i = 0; i < 4; ++i) raw[i][j] = m_need[i];
    }
    m_measure = false;
    m_t = t;
    m_feet = feet;
    const int w = std::max(1, (int)(0.11f / m_T * kOut + 0.5f));
    float most[kOut + 1];
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j <= kOut; ++j) {
            most[j] = 0.0f;
            for (int n = std::max(0, j - w); n <= std::min(kOut, j + w); ++n) most[j] = std::max(most[j], raw[i][n]);
        }
        for (int j = 0; j <= kOut; ++j) {
            float sum = 0.0f;
            for (int n = j - w; n <= j + w; ++n) sum += n < 0 ? 0.0f : most[std::min(n, kOut)];
            m_out[i][j] = sum / (2 * w + 1);
        }
    }
}

// One foot up, the weight over it, and up. Nothing else is needed.
void Vault::planStepUp(float t0) {
    const int L = m_lead, R = 1 - L;
    const float k = m_k, l = L ? 1.0f : -1.0f, high = saturate(m_top / (0.54f * k));
    const float q = lerpf(0.74f, 1.0f, high) / m_pace;
    const auto T = [&](float x) { return t0 + x * q; };
    const float w = 0.105f * k, ball = m_end + m_foot, x = m_endX;
    const float a = 0.55f;                               // arms go against the legs
    const auto arms = [&](float v, float& al, float& ar) { al = L ? v : -0.7f * v; ar = L ? -0.7f * v : v; };
    float al, ar;

    // He who came at a run runs on.
    const float on = clampf(0.55f * lengthXZ(m_leftover) * (T(1.12f) - T(0.66f)), 0.0f, 0.85f * m_offer.room);

    up(L, T(0.02f), T(0.42f), ball, x + l * w, 0.045f * k);
    const float run = saturate((m_speed - 1.5f) / 3.0f), off = lerpf(0.64f, 0.40f, run);
    push(R, T(off), 0.75f);
    up(R, T(off), T(lerpf(1.00f, 0.90f, run)), ball + 1.1f * on, x - l * w, 0.05f * k);

    arms(a * 0.6f, al, ar);
    body(T(0.20f), -0.40f * k, x - l * 0.045f * k, m_stand - 0.01f * k, 0.10f, 0.10f, 0, 0, al, ar);
    arms(a, al, ar);
    body(T(0.42f), m_end - lerpf(0.36f, 0.43f, high) * k, x - l * 0.02f * k, m_stand - 0.02f * k, lerpf(0.14f, 0.30f, high), 0.16f, 0, 0, al, ar);
    // The weight goes over the foot first, and only then up.
    arms(-0.2f * a, al, ar);
    body(T(0.66f), m_end - 0.09f * k, x + l * 0.055f * k, m_stand + 0.36f * m_top, lerpf(0.20f, 0.50f, high), 0.22f, 0, 0, al, ar);
    arms(-0.6f * a, al, ar);
    body(T(0.90f), m_end + 0.01f * k + 0.48f * on, x + l * 0.04f * k, m_top + m_stand * 0.965f, 0.12f, 0.10f, 0, 0, al, ar);
    body(T(1.12f), m_end + on, x, m_top + m_stand, 0.03f, 0.03f);
    setTimes(T(0.42f), T(0.66f), T(0.90f));
}

// A hand on the edge on the side of the leg that pushes, the other on the knee.
void Vault::planHand(float t0) {
    const int L = m_lead, R = 1 - L;
    const float k = m_k, l = L ? 1.0f : -1.0f, high = saturate((m_top / k - 0.54f) / 0.44f);
    const float q = lerpf(0.94f, 1.12f, high) / m_pace;
    const auto T = [&](float x) { return t0 + x * q; };
    const float w = 0.11f * k, ball = m_end + m_foot, x = m_endX;

    hold(R, T(0.02f), T(0.28f), T(0.86f), T(1.06f), std::min(0.045f * k, m_deep * 0.5f), x - l * 0.27f * k);
    m_knee[L][0] = T(0.46f); m_knee[L][1] = T(0.64f); m_knee[L][2] = T(0.98f); m_knee[L][3] = T(1.20f);

    up(L, T(0.12f), T(0.54f), ball, x + l * w, 0.05f * k, 0.16f * high * k);
    push(R, T(0.72f), 1.05f);
    up(R, T(0.72f), T(1.20f), ball, x - l * w, 0.05f * k, 0.06f * k);

    const float fwd = 0.5f;
    body(T(0.22f), -0.41f * k, x - l * 0.03f * k, m_stand - lerpf(0.05f, 0.11f, high) * k, 0.36f, 0.28f, 0, 0, L ? fwd : 0.0f, L ? 0.0f : fwd);
    body(T(0.38f), -0.40f * k, x - l * 0.03f * k, m_stand + lerpf(-0.04f, 0.05f, high) * k, 0.44f, 0.32f);
    body(T(0.52f), std::min(-0.30f * k, m_end - 0.44f * k), x - l * 0.02f * k, m_stand + lerpf(-0.03f, 0.10f, high) * k, 0.52f, 0.34f);
    // His weight is over the foot before he rises, and the hand has part of it.
    body(T(0.72f), m_end - 0.27f * k, x + l * 0.03f * k, std::max(m_stand + 0.06f * k, m_top + 0.36f * k), 0.76f, 0.38f);
    body(T(0.84f), m_end - 0.12f * k, x + l * 0.05f * k, m_top + 0.52f * k, 0.80f, 0.36f);
    body(T(1.02f), m_end - 0.02f * k, x + l * 0.055f * k, m_top + m_stand * 0.78f, 0.54f, 0.26f);
    body(T(1.30f), m_end + 0.005f * k, x + l * 0.02f * k, m_top + m_stand * 0.965f, 0.15f, 0.10f);
    body(T(1.54f), m_end, x, m_top + m_stand, 0.03f, 0.03f);
    setTimes(T(0.54f), T(0.80f), T(1.10f));
}

// Both hands, a push off the ground, a press on straight arms, one foot between
// the hands with the other still against the wall, and up over it.
void Vault::planClimb(float t0) {
    const int L = m_lead, R = 1 - L;
    const float k = m_k, l = L ? 1.0f : -1.0f, high = saturate((m_top / k - 0.98f) / 0.45f);
    const float q = lerpf(0.96f, 1.14f, high) / lerpf(1.0f, m_pace, 0.25f);
    const auto T = [&](float x) { return t0 + x * q; };
    const float w = 0.10f * k, x = m_endX;
    const float edge = std::min(0.045f * k, m_deep * 0.5f);
    const float near_ = clampf(m_end, 0.07f * k, 0.17f * k), ball = near_ + m_foot;     // the foot that carries him

    for (int h = 0; h < 2; ++h)
        hold(h, T(0.04f), T(0.30f), T(h == L ? 1.12f : 1.18f), T(h == L ? 1.28f : 1.36f), edge, x + (h ? 0.27f : -0.27f) * k);

    // Off the ground together, toes along the wall.
    const float lift = T(0.50f), wall = -0.055f * k;    // the ball of a shoe that stands against it
    push(R, lift, 0.95f);
    push(L, T(0.46f), 0.90f);
    pass(L, T(0.66f), -0.17f * k, x + l * w, m_top - 0.42f * k, 0.55f);
    pass(L, T(0.84f), -0.10f * k, x + l * w, m_top + 0.045f * k, 0.25f);
    pass(L, T(0.95f), 0.60f * ball, x + l * w, m_top + 0.045f * k, 0.0f);
    put(L, T(1.04f), ball, x + l * w, m_top);
    pass(R, T(0.72f), wall, x - l * w, m_top - 0.62f * k, -0.75f);
    pass(R, T(0.98f), wall, x - l * w, m_top - 0.60f * k, -0.70f);
    const float to = m_end + m_foot;
    pass(R, T(1.24f), -0.12f * k, x - l * w, m_top + 0.05f * k, 0.35f);
    pass(R, T(1.40f), lerpf(-0.12f * k, to, 0.75f), x - l * w, m_top + 0.045f * k, 0.0f);
    put(R, T(1.52f), to, x - l * w, m_top);

    body(T(0.28f), -0.40f * k, x, m_stand - lerpf(0.10f, 0.19f, high) * k, 0.34f, 0.24f, 0, 0, 1.3f, 1.3f);
    body(T(0.48f), -0.35f * k, x, std::max(m_stand + 0.07f * k, m_top - 0.42f * k), 0.18f, 0.16f);
    body(T(0.70f), -0.27f * k, x - l * 0.02f * k, m_top + 0.00f * k, 0.36f, 0.30f);
    body(T(0.90f), -0.27f * k, x - l * 0.03f * k, m_top + 0.27f * k, 0.86f, 0.34f, l * 0.08f);
    // The hips are the highest of him now, the shoulders over the hands.
    body(T(1.08f), -0.20f * k, x + l * 0.02f * k, m_top + 0.43f * k, 1.10f, 0.40f);
    body(T(1.24f), near_ - 0.09f * k, x + l * 0.05f * k, m_top + 0.58f * k, 0.98f, 0.38f);
    body(T(1.42f), near_ - 0.01f * k, x + l * 0.05f * k, m_top + m_stand * 0.79f, 0.62f, 0.30f);
    body(T(1.64f), lerpf(near_, m_end, 0.8f), x + l * 0.03f * k, m_top + m_stand * 0.95f, 0.20f, 0.14f);
    body(T(1.90f), m_end, x, m_top + m_stand, 0.03f, 0.03f);
    // The first foot stays where it stood up on: a hand's breadth behind is a stance.
    setTimes(T(0.50f), T(0.92f), T(1.40f));
}

// A runner does not stop for it: off one foot, on to the thing with the other.
void Vault::planLeap(float t0) {
    const int L = m_lead, R = 1 - L;
    const float k = m_k, l = L ? 1.0f : -1.0f, high = saturate((m_top / k - 0.54f) / 0.44f);
    const float q = lerpf(0.92f, 1.08f, high) * lerpf(1.12f, 0.92f, saturate((m_speed - 2.4f) / 3.5f));
    const auto T = [&](float x) { return t0 + x * q; };
    const float w = 0.09f * k, ball = m_end + m_foot, x = m_endX;
    const float off = m_feetT[R].v[m_feetT[R].n - 1][S] - m_foot;      // where the ankle that pushes stands

    push(R, T(0.17f), 0.85f);
    pass(L, T(0.24f), std::min(off + 0.40f * k, -0.12f * k), x + l * (w + (0.05f + 0.13f * high) * k), m_top + 0.05f * k, 0.25f);
    pass(L, T(0.34f), 0.60f * ball, x + l * w, m_top + 0.07f * k, -0.06f);
    put(L, T(0.43f), ball, x + l * w, m_top);
    pass(R, T(0.40f), lerpf(off, -0.13f * k, 0.8f), x - l * w, m_top + 0.02f * k, 0.70f);
    pass(R, T(0.58f), lerpf(-0.10f * k, ball, 0.65f), x - l * w, m_top + 0.08f * k, 0.20f);
    const float on = clampf(0.45f * lengthXZ(m_leftover) * (T(0.86f) - T(0.45f)), 0.0f, 0.85f * m_offer.room);
    put(R, T(0.78f), ball + std::max(1.1f * on, std::min(0.16f * k, m_offer.room)), x - l * w, m_top);

    const float a = 0.9f;
    const float al = L ? a : -0.6f * a, ar = L ? -0.6f * a : a;
    body(T(0.05f), off + 0.02f * k, x, m_stand - 0.10f * k, 0.12f, 0.12f, 0, 0, -0.5f * a, -0.5f * a);
    body(T(0.17f), off + 0.24f * k, x, m_stand + (0.06f + 0.10f * high) * k, 0.12f, 0.10f, 0, 0, al, ar);
    body(T(0.33f), lerpf(off + 0.26f * k, m_end - 0.22f * k, 0.72f), x, std::max(m_top + 0.70f * k, m_stand + 0.62f * m_top), 0.26f, 0.22f, 0, 0, al, ar);
    body(T(0.45f), m_end - 0.22f * k, x + l * 0.02f * k, m_top + 0.665f * k, 0.36f, 0.26f, 0, 0, 0.3f, 0.3f);
    body(T(0.62f), m_end - 0.02f * k + 0.40f * on, x + l * 0.03f * k, m_top + m_stand * 0.80f, 0.34f, 0.20f);
    body(T(0.86f), m_end + std::min(0.06f * k, m_offer.room) + on, x, m_top + m_stand * 0.985f, 0.08f, 0.06f);
    setTimes(T(0.17f), T(0.43f), T(0.66f));
}

// A leg over it, then the other.
void Vault::planStride(float t0) {
    const int L = m_lead, R = 1 - L;
    const float k = m_k, l = L ? 1.0f : -1.0f, high = saturate((m_top / k - 0.18f) / 0.45f);
    const float q = lerpf(0.80f, 1.08f, high) / m_pace;
    const auto T = [&](float x) { return t0 + x * q; };
    const float w = 0.10f * k, x = m_endX, heel = 0.215f * k, toe = 0.10f * k;
    const float to = m_deep + 0.24f * k + m_foot;       // the first foot down, close behind it
    const float last = m_end + m_foot + 0.10f * k;
    const float clear = m_top + 0.055f * k;

    const float s0 = m_feetT[L].v[m_feetT[L].n - 1][S];
    push(L, T(0.05f), 0.4f);
    pass(L, T(0.24f), std::min(lerpf(s0, -toe, 0.7f), -toe), x + l * w, clear, 0.25f);
    pass(L, T(0.40f), m_deep + heel, x + l * w, clear, -0.05f);
    put(L, T(0.56f), to, x + l * w, m_low);
    push(R, T(0.58f), 0.95f);
    // The one behind goes round with the knee out.
    pass(R, T(0.76f), -toe, x - l * (w + 0.20f * k), clear + 0.01f * k, 0.45f);
    pass(R, T(0.90f), m_deep + heel, x - l * (w + 0.12f * k), clear, 0.15f);
    put(R, T(1.08f), last, x - l * w, m_low);

    const float up_ = std::max(0.0f, m_top - 0.42f * k) + 0.25f * m_top * saturate((m_speed - 2.0f) / 3.0f);
    const float a = 0.5f, al = L ? a : -0.5f * a, ar = L ? -0.5f * a : a;
    const float mid = lerpf(m_stand, m_low + m_stand, 0.35f);
    body(T(0.18f), -0.33f * k, x - l * 0.04f * k, m_stand + 0.3f * up_, 0.12f, 0.12f, 0, 0, al, ar);
    body(T(0.44f), m_deep * 0.5f - 0.10f * k, x - l * 0.01f * k, mid + up_, 0.24f, 0.18f, l * 0.05f, 0, al, ar);
    body(T(0.62f), m_deep + 0.08f * k, x + l * 0.05f * k, std::max(m_low, 0.0f) * 0.5f + m_low * 0.5f + m_stand - 0.04f * k, 0.26f, 0.18f, 0, 0, 0.2f, 0.2f);
    body(T(0.86f), m_deep + 0.28f * k, x + l * 0.05f * k, m_low + m_stand - 0.01f * k, 0.16f, 0.12f, 0, 0, ar, al);
    body(T(1.12f), m_end, x, m_low + m_stand, 0.04f, 0.04f);
    setTimes(T(0.24f), T(0.58f), T(0.90f));
}

// Too wide for one stride: a foot on it, and the other goes on down.
void Vault::planAcross(float t0) {
    const int L = m_lead, R = 1 - L;
    const float k = m_k, l = L ? 1.0f : -1.0f, high = saturate((m_top / k - 0.18f) / 0.45f);
    const float q = lerpf(0.95f, 1.12f, high) / m_pace;
    const auto T = [&](float x) { return t0 + x * q; };
    const float w = 0.10f * k, x = m_endX, heel = 0.215f * k;
    const float on = std::min(0.5f * m_deep + 0.06f * k, m_deep - 0.03f * k), clear = 0.05f * k;
    m_last = L;
    up(L, T(0.02f), T(0.38f), on, x + l * w, clear);
    push(R, T(0.36f), 0.90f);
    pass(R, T(0.54f), -0.10f * k, x - l * (w + 0.05f * k), m_top + clear, 0.55f);
    pass(R, T(0.68f), m_deep + 0.9f * heel, x - l * w, m_top + 0.8f * clear, 0.0f);
    put(R, T(0.86f), m_deep + 0.27f * k + m_foot, x - l * w, m_low);
    push(L, T(0.76f), 0.90f);
    pass(L, T(0.92f), m_deep + heel, x + l * w, lerpf(m_low, m_top, 0.95f), 0.45f);
    put(L, T(1.14f), m_end + m_foot + 0.12f * k, x + l * w, m_low);

    const float a = 0.6f, al = L ? a : -0.6f * a, ar = L ? -0.6f * a : a;
    const float mid = on - m_foot;                      // over the foot that stands on it
    body(T(0.20f), -0.36f * k, x, m_stand - 0.01f * k, 0.12f, 0.10f, 0, 0, al, ar);
    body(T(0.40f), mid - 0.27f * k, x + l * 0.02f * k, m_stand + 0.30f * m_top, 0.24f, 0.16f, 0, 0, al, ar);
    body(T(0.60f), mid + 0.02f * k, x + l * 0.05f * k, lerpf(m_stand + 0.5f * m_top, m_top + 0.86f * m_stand, 0.5f), 0.26f, 0.18f, 0, 0, 0, 0);
    body(T(0.82f), m_deep + 0.12f * k, x, m_low + m_stand + 0.04f * k, 0.18f, 0.14f, 0, 0, ar, al);
    body(T(0.96f), m_deep + 0.28f * k, x - l * 0.03f * k, m_low + m_stand - 0.05f * k, 0.18f, 0.14f, 0, 0, 0.5f * ar, 0.5f * al);
    body(T(1.18f), m_end + 0.06f * k, x, m_low + m_stand, 0.04f, 0.04f);
    setTimes(T(0.38f), T(0.76f), T(0.90f));
}

// Hands on the top, both legs round one side of them, close over it, and the
// hand on the other side is the last thing to let go.
void Vault::planVault(float t0) {
    const int L = m_lead, R = 1 - L;                    // the legs go round on the side of L
    const float k = m_k, l = L ? 1.0f : -1.0f;
    const float high = saturate((m_top / k - 0.64f) / 0.70f);
    const float q = lerpf(0.88f, 1.12f, high) / lerpf(1.0f, m_pace, 0.75f - 0.35f * high);
    const auto T = [&](float x) { return t0 + x * q; };
    const float x = m_endX, w = 0.10f * k;
    const float grip = std::min(0.05f * k, m_deep * 0.5f), far_ = m_deep;

    const float thick = saturate((m_deep - 0.10f) / 0.40f);
    hold(R, T(0.02f), T(0.26f), T(1.00f - 0.20f * thick), T(1.18f - 0.18f * thick), lerpf(grip, std::min(0.5f * m_deep, 0.26f * k), thick), x - l * lerpf(0.16f, 0.05f, thick) * k);
    hold(L, T(0.02f), T(0.26f), T(0.62f), T(0.78f), grip, x + l * 0.24f * k);

    push(R, T(0.44f), 1.0f);
    push(L, T(0.36f), 0.85f);
    const float over = m_top + 0.20f * k;
    pass(L, T(0.60f), -0.36f * k, x + l * 0.60f * k, m_top - (0.02f + 0.0f * high) * k, 0.6f);
    pass(L, T(0.70f), -0.20f * k, x + l * 0.82f * k, m_top + 0.16f * k, 0.55f);
    pass(L, T(0.78f), far_ * 0.5f + 0.10f * k, x + l * 0.80f * k, over + 0.05f * k, 0.5f);
    pass(L, T(0.94f), far_ + 0.44f * k, x + l * 0.44f * k, lerpf(m_low, m_top, 0.62f), 0.35f);
    put(L, T(1.14f), m_end + m_foot, x + l * w, m_low);
    pass(R, T(0.66f), -0.36f * k, x + l * 0.34f * k, m_top - (0.08f + 0.0f * high) * k, 0.8f);
    pass(R, T(0.76f), -0.22f * k, x + l * 0.60f * k, m_top + 0.16f * k, 0.7f);
    pass(R, T(0.84f), far_ * 0.5f + 0.06f * k, x + l * 0.62f * k, over, 0.6f);
    pass(R, T(1.02f), far_ + 0.44f * k, x + l * 0.24f * k, lerpf(m_low, m_top, 0.50f), 0.4f);
    put(R, T(1.24f), m_end + m_foot + 0.10f * k, x - l * w, m_low);

    body(T(0.24f), -(0.44f + 0.06f * high) * k, x, m_stand - lerpf(0.10f, 0.17f, high) * k, 0.42f, 0.28f, 0, 0, 1.0f, 1.0f);
    body(T(0.42f), -(0.38f + 0.05f * high) * k, x + l * 0.03f * k, std::max(m_stand + 0.04f * k, m_top - 0.22f * k), 0.42f - 0.2f * high, 0.30f, l * 0.10f);
    body(T(0.62f), -(0.20f + 0.12f * high) * k, x + l * 0.16f * k, m_top + (0.17f + 0.06f * high) * k, 0.70f - 0.35f * high, 0.34f, l * 0.50f, 0, 0, 0);
    body(T(0.80f), far_ * 0.5f + (0.08f - 0.06f * high) * k, x + l * (0.25f - 0.07f * thick) * k, m_top + (0.35f + 0.03f * thick) * k, 0.44f, 0.30f, l * 0.74f, -l * 0.12f, L ? 0.0f : 0.5f, L ? 0.5f : 0.0f);
    body(T(0.98f), far_ + 0.26f * k, x + l * 0.15f * k, std::max(m_top + (0.06f + 0.13f * thick) * k, m_low + 0.86f * k), 0.24f, 0.20f, l * 0.36f, -l * 0.10f, 0.3f, 0.3f);
    body(T(1.16f), m_end - 0.05f * k, x + l * 0.04f * k, m_low + m_stand - 0.13f * k, 0.30f, 0.22f, l * 0.06f, 0, 0.2f, 0.2f);
    body(T(1.30f), m_end + 0.04f * k, x, m_low + m_stand - 0.12f * k, 0.32f, 0.22f);
    body(T(1.52f), m_end + 0.10f * k, x, m_low + m_stand, 0.05f, 0.05f);
    setTimes(T(0.44f), T(0.72f), T(1.12f));
}

// ---------------------------------------------------------------------------
//  The pose
// ---------------------------------------------------------------------------
static Quat palmFlat(int side, const Vec3& fingers, const Vec3& n) {
    // It hangs: fingers to -Y, the thumb to +Z, the palm looks at the other hand.
    const Vec3 f = normalizeSafe(fingers - n * dot(fingers, n), Vec3(0, 0, 1));
    const Vec3 bx = side == 1 ? n : -n, by = -f;
    return quatFromBasis(bx, by, cross(bx, by));
}

void Vault::buildPose(Pose& pose) {
    const HumanRig& rig = *m_rig;
    const Skeleton& sk = rig.skel;
    const float k = m_k;
    float b[BodyN], ft[2][FootN], hw[2];
    m_body.sample(m_t, b);
    for (int i = 0; i < 2; ++i) {
        m_feetT[i].sample(m_t, ft[i]);
        float h[1];
        m_handT[i].sample(m_t, h);
        hw[i] = h[0];
    }

    const float yaw = wrapPi(m_yaw + b[Twist]);
    const Quat  rootRot = Quat::rotY(m_yaw);
    const Vec3  fwd = yawFwd(yaw), right = yawRight(yaw), up(0, 1, 0);
    Vec3 hips = world(b[S], b[X], b[Y]);
    const Vec3 meant = hips;
    {
        const float at = clampf(m_t / m_T, 0.0f, 1.0f) * kOut;
        const int j = std::min((int)at, kOut - 1);
        hips += lerp(m_lag[j], m_lag[j + 1], at - j);
    }

    pose.resetToBind(sk);
    pose.localRot[rig.root] = rootRot;
    pose.localRot[rig.pelvis] = Quat::rotY(b[Twist]) * Quat::rotZ(b[Roll]) * Quat::rotX(b[Pitch]);
    pose.localRot[rig.spine1] = Quat::rotX(0.40f * b[Bend]);
    pose.localRot[rig.spine2] = Quat::rotX(0.34f * b[Bend]);
    pose.localRot[rig.chest]  = Quat::rotX(0.26f * b[Bend]);
    // He looks at where he is going: down on to the top, then ahead.
    const float nod = -0.34f * (b[Pitch] + b[Bend]), tilt = -0.30f * b[Roll];
    pose.localRot[rig.neck] = Quat::rotZ(tilt) * Quat::rotX(nod);
    pose.localRot[rig.head] = Quat::rotZ(tilt) * Quat::rotX(nod);
    for (int i = 0; i < 2; ++i) {
        const float s = i ? 1.0f : -1.0f, arm = b[ArmL + i];
        pose.localRot[rig.upperarm[i]] = Quat::rotX(0.12f - arm - 0.5f * (b[Pitch] + b[Bend])) * Quat::rotZ(s * (0.16f + 0.10f * std::fabs(arm)));
        pose.localRot[rig.lowerarm[i]] = Quat::rotX(-0.35f - 0.55f * std::fabs(arm));
    }
    const auto place = [&]() {
        m_feet = Vec3(hips.x, m_feet.y, hips.z);
        pose.localPos[rig.root] = m_feet;
        pose.localPos[rig.pelvis] = rotate(conjugate(rootRot), hips - m_feet);
        pose.computeWorld(sk);
    };
    place();

    // ---- what is held
    const float legMost = 0.985f * (rig.thighLen + rig.calfLen), legLeast = 0.30f * k;
    const float L1 = sk.boneLength(rig.lowerarm[0]), L2 = sk.boneLength(rig.hand[0]);
    const float armMost = 0.985f * (L1 + L2);
    Vec3 ankle[2], wrist[2], palm[2], fingers[2];
    Quat sole[2], flat[2];
    const float hk = rig.handScale;
    for (int i = 0; i < 2; ++i) {
        m_ball[i] = world(ft[i][S], ft[i][X], ft[i][Y]);
        m_footHold[i] = saturate(ft[i][Hold]);
        const float s = i ? 1.0f : -1.0f;
        fingers[i] = normalize(m_ahead + m_side * (s * 0.22f));
        palm[i] = world(m_palmS[i], m_palmX[i], m_top);
        flat[i] = palmFlat(i, fingers[i], up);
        wrist[i] = palm[i] - rotate(flat[i], Vec3(i ? -kPalmDown * hk : kPalmDown * hk, -kPalmOut * hk, 0));
        m_palm[i] = palm[i];
        m_handHold[i] = hw[i];
    }
    const auto ankleAt = [&](int i, float toe) {
        sole[i] = Quat::rotY(m_yaw1 + ft[i][Turn]) * Quat::rotX(toe);
        return m_ball[i] - rotate(sole[i], Vec3(0, -rig.ankleHeight, rig.plan.ballZ));
    };
    // How far a knee (0, 1) or an elbow (2, 3) is turned out now.
    const auto outNow = [&](int i) {
        const float at = clampf(m_t / m_T, 0.0f, 1.0f) * kOut;
        const int j = std::min((int)at, kOut - 1);
        return lerpf(m_out[i][j], m_out[i][j + 1], at - j);
    };
    const auto turned_ = [&](const Vec3& root, const Vec3& end, const Vec3& pole, float s, float a) {
        const Vec3 u = normalizeSafe(end - root, -up), v = normalizeSafe(pole - u * dot(pole, u), fwd);
        const Vec3 r = cross(v, u) * s;
        return v * std::cos(a) + r * std::sin(a);
    };
    for (int it = 0; it < 6; ++it) {
        Vec3 give;
        for (int i = 0; i < 2; ++i) {
            const Vec3 hip = pose.worldPos[rig.thigh[i]];
            float toe = ft[i][Toe];
            ankle[i] = ankleAt(i, toe);
            const float c = m_footHold[i];
            // The heel comes up before the hips come down.
            if (c > 0.0f && length(ankle[i] - hip) > legMost) {
                // No further than where the ankle is the nearest to the hip.
                const float t = m_yaw1 + ft[i][Turn];
                const Vec3 h = hip - m_ball[i];
                const float best = std::atan2(rig.ankleHeight, -rig.plan.ballZ) - std::atan2(h.y, dot(h, yawFwd(t)));
                float lo = toe, hi = clampf(best, toe, std::max(toe, 1.15f));
                if (length(ankleAt(i, hi) - hip) <= legMost) for (int j = 0; j < 14; ++j) {
                    const float mid = 0.5f * (lo + hi);
                    (length(ankleAt(i, mid) - hip) > legMost ? lo : hi) = mid;
                }
                ankle[i] = ankleAt(i, lerpf(toe, hi, c));
            }
            const Vec3 d = ankle[i] - hip;
            const float len = std::max(length(d), 1.0e-3f);
            if (len > legMost)  give += d * ((len - legMost) / len * c);
            if (len < legLeast) give += d * ((len - legLeast) / len * c);
        }
        for (int i = 0; i < 2; ++i) {
            const Vec3 d = wrist[i] - pose.worldPos[rig.upperarm[i]];
            const float len = length(d);
            m_short[i] = len - armMost;
            if (len > armMost && !m_loose) give += d * ((len - armMost) / len * sq(hw[i]) * hw[i]);
        }
        if (lengthSq(give) < 1.0e-9f) break;
        hips += give;
        place();
    }

    m_gave = hips - meant;

    // ---- legs
    for (int i = 0; i < 2; ++i) {
        const float s = i ? 1.0f : -1.0f;
        const Vec3 hip = pose.worldPos[rig.thigh[i]];
        const Vec3 leg = normalizeSafe(ankle[i] - hip, -up);
        // A knee is a hinge: ahead under a hanging leg, up over one held out.
        const float out = dot(leg, right);
        const Vec3 toes = rotate(sole[i], Vec3(0, 0, 1));
        // A leg in the air is not folded tighter than it goes.
        const float len = length(ankle[i] - hip), least = 0.34f * k;
        if (len < least) ankle[i] = hip + leg * lerpf(least - 0.5f * (least - len), len, m_footHold[i]);
        // The front of a hanging leg, carried along the shortest way to where it
        // points now: it does not turn over when the leg goes out and up.
        const Quat sway = Quat::rotY(yaw) * Quat::rotZ(b[Roll]);
        const Vec3 down = rotate(sway, Vec3(0, -1, 0)), front = rotate(sway, Vec3(0, 0, 1));
        const Vec3 ahead = front - (down + leg) * (dot(front, leg) / std::max(1.0f + dot(down, leg), 0.05f));
        Vec3 pole = ahead + Vec3(toes.x, 0, toes.z) * 0.25f + up * (0.9f * out * out) + right * (s * 0.16f);
        if (m_measure) m_need[i] = turnOut(hip, ankle[i], pole, s, rig.thighLen, rig.calfLen, 0.058f * k, true);
        else pole = turned_(hip, ankle[i], pole, s, outNow(i));
        solveTwoBoneIK(pose, sk, rig.thigh[i], rig.calf[i], ankle[i], pole, rig.thighLen, rig.calfLen, 1.0f);
        pose.localRot[rig.foot[i]] = conjugate(pose.worldRot[rig.calf[i]]) * sole[i];
        // Heel up, the toes stay flat on what they stand on.
        const float bent = std::asin(clampf(-rotate(sole[i], Vec3(0, 0, 1)).y, -1.0f, 1.0f));
        pose.localRot[rig.toe[i]] = Quat::rotX(-clampf(bent, 0.0f, 0.9f) * m_footHold[i]);
    }
    pose.computeWorld(sk);

    // ---- arms
    for (int i = 0; i < 2; ++i) {
        const float s = i ? 1.0f : -1.0f;
        const float* kn = m_knee[i];
        m_kneeW[i] = kn[3] > 0.0f ? ramp(kn[0], kn[1], m_t) * (1.0f - ramp(kn[2], kn[3], m_t)) : 0.0f;
        const float w = std::max(hw[i], m_kneeW[i]);
        Vec3 to = wrist[i];
        Quat rot = flat[i];
        if (m_kneeW[i] > hw[i]) {
            // On his own thigh, just above the knee.
            const Vec3 knee = pose.worldPos[rig.calf[i]], hip = pose.worldPos[rig.thigh[i]];
            const Vec3 bone = normalizeSafe(knee - hip, fwd);
            const Vec3 top = normalizeSafe(up - bone * dot(up, bone), up);
            rot = palmFlat(i, bone, top);
            to = lerp(knee, hip, 0.20f) + top * (0.075f * k)
               - rotate(rot, Vec3(i ? -kPalmDown * hk : kPalmDown * hk, -kPalmOut * hk, 0));
        }
        // The hand is led to its place, not the joints: half way between two sets
        // of joints an arm goes round the wrong way. On its way it comes from above.
        const Vec3 shoulder = pose.worldPos[rig.upperarm[i]], free = pose.worldPos[rig.hand[i]];
        const Quat freeRot = pose.worldRot[rig.hand[i]];
        const Vec3 bent = pose.worldPos[rig.lowerarm[i]] - lerp(shoulder, free, 0.5f);
        // Reaching up the elbow hangs, bearing down it goes out and back.
        const float low = saturate((to.y + 0.38f * k - shoulder.y) / (0.38f * k));
        const Vec3 pole = right * (s * lerpf(0.8f, 0.5f, low)) - fwd * 0.7f - up * lerpf(-0.1f, 0.6f, low);
        Vec3 at = lerp(free, to, w);
        at.y += 0.10f * k * std::sin(PI * w) * (1.0f - w);
        if (hw[i] > 0.0f && hw[i] < 1.0f) {
            // Up in front of the face and only then in over the edge; from a
            // fence behind him it comes off the far side.
            const Hand& H = m_handT[i];
            const float past = dot(at - m_at, m_ahead), room = 3.0f * std::max(at.y - m_at.y - m_top, 0.0f) - 0.045f * k;
            if (m_t < H.t[1]) at += m_ahead * (std::min(room - past, 0.0f) * (1.0f - ramp(0.80f, 1.0f, hw[i])));
            else if (!onto()) at += m_ahead * ((1.0f - ramp(0.10f, 0.40f, m_deep)) * std::max(m_deep - room - past, 0.0f) * (1.0f - ramp(0.70f, 1.0f, hw[i])));
        }
        Vec3 elbow = lerp(normalizeSafe(bent, pole), normalizeSafe(pole, up), w);
        if (m_measure) m_need[2 + i] = turnOut(shoulder, at, elbow, -s, L1, L2, 0.036f * k, false);
        else elbow = turned_(shoulder, at, elbow, -s, outNow(2 + i) * ramp(0.0f, 0.35f, w));
        solveTwoBoneIK(pose, sk, rig.upperarm[i], rig.lowerarm[i], at, elbow, L1, L2, 1.0f);
        pose.localRot[rig.hand[i]] = conjugate(pose.worldRot[rig.lowerarm[i]]) * slerp(freeRot, rot, w);
        pose.computeWorld(sk);
    }
}

void Vault::update(float dt, Pose& out) {
    if (!m_rig) return;
    if ((int)out.localRot.size() < m_rig->skel.count()) out.init(m_rig->skel);
    dt = clampf(dt, 1.0f / 480.0f, 1.0f / 15.0f);
    if (m_stage == VaultStage::None) return;

    m_t += dt;
    m_u = saturate(m_t / m_T);
    m_yaw = wrapPi(m_yaw0 + wrapPi(m_yaw1 - m_yaw0) * ramp(0.0f, 0.36f * m_T, m_t));
    m_stage = m_t < m_cut[0] ? VaultStage::Plant : m_t < m_cut[1] ? VaultStage::Hang
            : m_t < m_cut[2] ? VaultStage::Swing : VaultStage::Land;

    float b[BodyN];
    m_body.sample(m_t, b);
    // The feet the controller hears of: under the hips, and as high as the hips
    // are above a man standing there - or, over a thing, the ground on that side.
    if (onto()) m_feet.y = m_at.y + clampf(b[Y] - m_stand, 0.0f, m_top);
    else        m_feet.y = m_at.y + m_low * ramp(-0.05f, m_deep + 0.30f, b[S]);
    buildPose(out);
    m_clear = out.worldPos[m_rig->pelvis].y - m_offer.lip.y;

    if (m_t >= m_T) {
        // The move ends inside the frame; the rest of the frame is already the gait's.
        m_stage = VaultStage::None;
        m_finished = true;
        const Vec3 on = m_leftover * clampf(m_t - m_T, 0.0f, dt);
        m_feet = world(m_body.v[m_body.n - 1][S], m_body.v[m_body.n - 1][X], 0.0f) + on;
        m_feet.y = m_offer.land.y;
        for (int i = 0; i < 2; ++i) m_footHold[i] = m_handHold[i] = 0.0f;
    }
}

} // namespace pm
