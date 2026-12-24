// =============================================================================
//  Vault.cpp - a path over a box, not a teleport through it.
//
//  The probe is the whole of the intelligence: four faces, a height, a
//  thickness, and whether the far side is empty. The move itself is four
//  windows on one curve - plant, hang, swing, land - scaled by how high and
//  how thick the thing was and by how fast the body came. Something with a top
//  to stand on is gone over by a foot on it: the lead foot up, the other one
//  past it to the ground, the lead after. A thin rail has no such place, so the
//  hands take the weight and both legs go round the side.
//
//  The feet decide the path, not the other way round: a foot is over the top
//  before it is over the edge, and stays there until it is past the far one.
// =============================================================================
#include "Vault.h"
#include <cmath>
#include <algorithm>

namespace pm {

static Vec3 yawFwd(float yaw)   { return Vec3(std::sin(yaw), 0.0f, std::cos(yaw)); }
static Vec3 yawRight(float yaw) { return Vec3(std::cos(yaw), 0.0f, -std::sin(yaw)); }

// 0 before a, 1 after b, soft at both ends.
static float ramp(float a, float b, float u) { return smoothstep01((u - a) / std::max(b - a, 1.0e-4f)); }

const char* vaultKindName(VaultKind k) {
    switch (k) {
    case VaultKind::Step:   return "step";
    case VaultKind::Vault:  return "vault";
    case VaultKind::Mantle: return "mantle";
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

static bool overlapXZ(const Vec3& p, float radius, const VaultBox& b) {
    const float dx = std::fabs(p.x - b.center.x) - b.half.x;
    const float dz = std::fabs(p.z - b.center.z) - b.half.z;
    const float ox = std::max(dx, 0.0f);
    const float oz = std::max(dz, 0.0f);
    if (ox == 0.0f && oz == 0.0f) return true;
    return ox * ox + oz * oz < radius * radius;
}

static bool blockedAt(const Vec3& p, float radius, float y0, float y1,
                      const VaultBox* boxes, int count, int skip) {
    if (!boxes) return false;
    for (int i = 0; i < count; ++i) {
        if (i == skip) continue;
        const VaultBox& b = boxes[i];
        if (b.half.x < 0.02f && b.half.z < 0.02f) continue;
        const float top = b.center.y + b.half.y;
        const float bot = b.center.y - b.half.y;
        if (top < y0 || bot > y1) continue;
        if (overlapXZ(p, radius, b)) return true;
    }
    return false;
}

static VaultKind classify(float height, float thickness, const VaultConfig& cfg) {
    if (height <= cfg.stepHeight && thickness <= 0.70f) return VaultKind::Step;
    if (thickness <= cfg.vaultThick) return VaultKind::Vault;
    return VaultKind::Mantle;
}

VaultOffer findVault(const Vec3& feet, float yaw, float groundY,
                     float bodyHeight, const VaultBox* boxes, int count,
                     const VaultConfig& cfg,
                     float (*heightFn)(void*, float, float),
                     void* heightUser) {
    VaultOffer best;
    if (!boxes || count <= 0 || bodyHeight < 0.8f) return best;

    const Vec3 F = yawFwd(yaw);
    const float maxH = bodyHeight * cfg.maxHeightFrac;
    const float bodyR = clampf(bodyHeight * 0.16f, 0.22f, 0.34f);

    for (int i = 0; i < count; ++i) {
        const VaultBox& b = boxes[i];
        if (b.half.x < 0.02f && b.half.z < 0.02f) continue;

        const float top = b.center.y + b.half.y;
        const float bot = b.center.y - b.half.y;
        // A roof you walk under, or a kerb you walk over, is not a vault.
        if (bot > groundY + 0.38f) continue;
        const float height = top - groundY;
        if (height < cfg.minHeight || height > maxH) continue;

        struct Face { Vec3 n; float along, side; };
        const Face faces[4] = {
            { Vec3( 1, 0, 0), b.half.x, b.half.z },
            { Vec3(-1, 0, 0), b.half.x, b.half.z },
            { Vec3( 0, 0,  1), b.half.z, b.half.x },
            { Vec3( 0, 0, -1), b.half.z, b.half.x },
        };

        for (const Face& f : faces) {
            const float thickness = f.along * 2.0f;
            if (thickness > cfg.maxThickness) continue;

            const Vec3 faceXZ(b.center.x + f.n.x * f.along,
                              groundY,
                              b.center.z + f.n.z * f.along);
            const Vec3 toFeet = Vec3(feet.x - faceXZ.x, 0.0f, feet.z - faceXZ.z);
            const float dist = dot(toFeet, f.n);
            if (dist < 0.10f || dist > cfg.reach) continue;

            const Vec3 along(-f.n.z, 0.0f, f.n.x);
            const float side = dot(toFeet, along);
            if (std::fabs(side) > f.side + cfg.maxSideSlip) continue;

            const float align = dot(F, f.n * -1.0f);
            if (align < cfg.minAlign) continue;

            const float sideClamped = clampf(side, -f.side * 0.85f, f.side * 0.85f);
            const Vec3 slip = along * sideClamped;

            VaultOffer o;
            o.normal = f.n;
            o.height = height;
            o.thickness = thickness;
            o.align = align;
            o.dist = dist;
            o.box = i;
            o.approach = faceXZ + f.n * cfg.standGap + slip;
            o.land = faceXZ - f.n * (thickness + cfg.standGap) + slip;
            o.lip = Vec3(faceXZ.x, top, faceXZ.z) + slip;
            o.approach.y = heightFn ? heightFn(heightUser, o.approach.x, o.approach.z)
                                    : groundY;
            o.land.y = heightFn ? heightFn(heightUser, o.land.x, o.land.z)
                                : groundY;

            if (blockedAt(o.land, bodyR, o.land.y + 0.18f, o.land.y + bodyHeight * 0.88f,
                          boxes, count, i))
                continue;
            if (blockedAt(o.approach, bodyR * 0.70f, o.approach.y + 0.18f,
                          o.approach.y + 1.15f, boxes, count, i))
                continue;

            o.kind = classify(height, thickness, cfg);
            o.ok = true;

            // Nearest legal face, then the one you are more aimed at.
            const bool better = !best.ok ||
                o.dist < best.dist - 0.04f ||
                (std::fabs(o.dist - best.dist) <= 0.04f && o.align > best.align);
            if (better) best = o;
        }
    }
    return best;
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
    m_startFeet = Vec3();
    m_startStance[0] = m_startStance[1] = Vec3();
    m_landStance[0] = m_landStance[1] = Vec3();
    m_feet = Vec3();
    m_yaw = 0.0f;
    m_t = 0.0f;
    m_u = 0.0f;
    m_clear = 0.0f;
    m_leftover = Vec3();
    m_lead = 1;
    m_yaw0 = m_yaw1 = m_speed = 0.0f;
    m_finished = false;
    m_landing = Landing();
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
    // A runner has to decide earlier: a tenth of a second of his way more.
    VaultConfig c = cfg;
    c.reach += 0.11f * std::max(0.0f, speed - 1.5f);
    return findVault(feet, yaw, groundY, m_height, boxes, count, c,
                     heightFn, heightUser);
}

bool Vault::begin(const VaultOffer& o, const Vec3& feet, float yaw, float speed) {
    if (!m_rig || !o.ok || m_stage != VaultStage::None) return false;
    m_offer = o;
    m_startFeet = feet;
    m_yaw = m_yaw0 = wrapPi(yaw);
    m_speed = std::max(speed, 0.0f);
    // Lead with the foot that is already closer to the lip, so a body that
    // arrived off-centre does not cross its own legs on the way over.
    const Vec3 R = yawRight(m_yaw);
    m_lead = (dot(feet - o.approach, R) >= 0.0f) ? 1 : 0;
    m_startStance[0] = stanceFoot(feet, m_yaw, 0);
    m_startStance[1] = stanceFoot(feet, m_yaw, 1);
    // He comes off it facing the way it was gone over.
    m_yaw1 = std::atan2(-o.normal.x, -o.normal.z);
    m_landStance[0]  = stanceFoot(o.land, m_yaw1, 0);
    m_landStance[1]  = stanceFoot(o.land, m_yaw1, 1);
    m_feet = feet;
    m_t = 0.0f;
    m_u = 0.0f;
    m_clear = 0.0f;
    m_finished = false;
    m_stage = VaultStage::Plant;
    // The path's own XZ speed from a stand; a runner keeps most of his. The
    // gait inherits this.
    {
        const Vec3 d(o.land.x - feet.x, 0.0f, o.land.z - feet.z);
        const float path = lengthXZ(d) / std::max(moveTime(), 0.20f);
        const float keep = o.kind == VaultKind::Step ? 0.92f : o.kind == VaultKind::Vault ? 0.82f : 0.72f;
        m_leftover = normalizeSafe(d, o.normal * -1.0f) * std::max(path, keep * m_speed);
    }
    writeLanding();
    return true;
}

void Vault::carry(const Vec3& d) {
    if (m_stage == VaultStage::None) return;
    if (lengthSq(d) < 1.0e-12f) return;
    m_offer.approach += d;
    m_offer.lip += d;
    m_offer.land += d;
    m_startFeet += d;
    m_startStance[0] += d;
    m_startStance[1] += d;
    m_landStance[0] += d;
    m_landStance[1] += d;
    m_feet += d;
    writeLanding();
}

void Vault::writeLanding() {
    const VaultOffer& o = m_offer;
    m_landing.kind = o.kind;
    m_landing.drop = std::max(0.0f, o.lip.y - o.land.y);
    m_landing.bank = std::max(0.0f, o.approach.y - o.land.y);
    m_landing.speed = lengthXZ(m_leftover);
    // Hands take a vault. A step is planted. A mantle comes off a knee.
    // The far bank being lower is a real drop on top of that.
    float frac = 0.45f;
    if (o.kind == VaultKind::Step)   frac = 0.32f;
    if (o.kind == VaultKind::Mantle) frac = 0.82f;
    m_landing.effective = m_landing.drop * frac + m_landing.bank * 0.50f;
    m_landing.landVy = (m_landing.effective > 0.04f)
        ? -std::sqrt(2.0f * 9.81f * m_landing.effective) : 0.0f;
}

float Vault::absorbDrop(float grip, float limp) const {
    // A healthy body catches about a shin-height drop on dry shoes.
    // Wet soles, a bad leg and leftover speed all shrink that.
    const Landing& L = m_landing;
    float a = 0.55f;
    a *= lerpf(0.42f, 1.0f, clampf(grip, 0.14f, 1.0f));
    a *= lerpf(1.0f, 0.52f, saturate(limp));
    a *= lerpf(1.0f, 0.68f, saturate((L.speed - 1.20f) / 2.40f));
    if (L.kind == VaultKind::Step)   a += 0.16f;
    if (L.kind == VaultKind::Mantle) a -= 0.10f;
    return std::max(a, 0.12f);
}

bool Vault::shouldTrip(float grip, float limp) const {
    return m_landing.effective > absorbDrop(grip, limp);
}

float Vault::tripStrength(float grip, float limp) const {
    const float over = std::max(0.0f, m_landing.effective - absorbDrop(grip, limp));
    return clampf(0.28f + over / 0.50f + 0.14f * m_landing.speed, 0.28f, 1.20f);
}

float Vault::moveTime() const {
    float t = cfg.vaultTime;
    switch (m_offer.kind) {
    case VaultKind::Step:   t = cfg.stepTime;   break;
    case VaultKind::Mantle: t = cfg.mantleTime; break;
    default: break;
    }
    // Higher and thicker both cost time. Stature scales the fold: a long
    // body has further to go around the same rail.
    t *= lerpf(0.88f, 1.22f, saturate((m_offer.height - 0.25f) / 1.15f));
    t *= lerpf(1.00f, 1.14f, saturate((m_offer.thickness - 0.12f) / 1.00f));
    t *= lerpf(0.92f, 1.10f, saturate((m_height - 1.55f) / 0.40f));
    // A bench is not a wall: nobody hangs on it.
    if (m_offer.kind == VaultKind::Mantle)
        t *= lerpf(0.62f, 1.0f, saturate((m_offer.height - 0.40f) / 0.45f));
    // The run does part of the work.
    if (m_speed > 1.5f) {
        const float way = lengthXZ(m_offer.land - m_startFeet);
        const float least = m_offer.kind == VaultKind::Step ? 0.32f
                          : m_offer.kind == VaultKind::Vault ? 0.52f
                          : lerpf(0.56f, 0.92f, saturate((m_offer.height - 0.45f) / 0.65f));
        t = std::min(t, std::max(least, way / (0.68f * m_speed)));
    }
    return std::max(t, 0.28f);
}

float Vault::stageEnd() const {
    // Fractions of the whole move. A step spends almost no time hanging;
    // a mantle spends most of it with a knee on the lip.
    switch (m_offer.kind) {
    case VaultKind::Step:
        switch (m_stage) {
        case VaultStage::Plant: return 0.22f;
        case VaultStage::Hang:  return 0.40f;
        case VaultStage::Swing: return 0.72f;
        case VaultStage::Land:  return 1.00f;
        default: return 1.0f;
        }
    case VaultKind::Mantle:
        switch (m_stage) {
        case VaultStage::Plant: return 0.18f;
        case VaultStage::Hang:  return 0.48f;
        case VaultStage::Swing: return 0.78f;
        case VaultStage::Land:  return 1.00f;
        default: return 1.0f;
        }
    default:
        switch (m_stage) {
        case VaultStage::Plant: return 0.16f;
        case VaultStage::Hang:  return 0.42f;
        case VaultStage::Swing: return 0.74f;
        case VaultStage::Land:  return 1.00f;
        default: return 1.0f;
        }
    }
}

void Vault::advance() {
    switch (m_stage) {
    case VaultStage::Plant: m_stage = VaultStage::Hang;  break;
    case VaultStage::Hang:  m_stage = VaultStage::Swing; break;
    case VaultStage::Swing: m_stage = VaultStage::Land;  break;
    case VaultStage::Land:
        m_stage = VaultStage::None;
        m_feet = m_offer.land;
        writeLanding();
        m_finished = true;
        break;
    default:
        m_stage = VaultStage::None;
        break;
    }
}

Vec3 Vault::stanceFoot(const Vec3& at, float yaw, int side) const {
    const float w = m_rig ? (m_rig->hipHalfWidth + 0.02f) : 0.12f;
    return at + yawRight(yaw) * ((side == 0) ? -w : w);
}

// A foot from one place to another. Over the box it is over the top of it.
Vec3 Vault::footArc(const Vec3& a, const Vec3& b, float e, float clear) const {
    const VaultOffer& o = m_offer;
    e = saturate(e);
    // How far past the front face, metres.
    const auto past = [&](const Vec3& p) { return dot(Vec3(o.lip.x - p.x, 0.0f, o.lip.z - p.z), o.normal); };
    const float sa = past(a), sb = past(b);
    const auto along = [](float x) { return smoothstep01(x) * 0.5f + smootherstep01(x) * 0.5f; };
    // When it comes to the front edge, and when it is past the far one.
    float in = 0.0f, out = 1.0f;
    for (int i = 0; i <= 40; ++i) {
        const float x = i / 40.0f, s = lerpf(sa, sb, along(x));
        if (s < -0.16f) in = x;
        if (s < o.thickness + 0.09f) out = x;
    }
    in = clampf(in, 0.10f, 0.85f);
    out = clampf(out, in, 0.80f);
    const float ankle = m_rig ? m_rig->ankleHeight : 0.08f;
    const float top = o.lip.y + ankle;
    Vec3 p = lerp(a, b, along(e));
    const bool from = sa < -0.05f, to = sb > o.thickness + 0.05f;    // off the box at that end
    const float up = from ? a.y : top, down = to ? b.y : top;
    const float high = std::max(top, std::max(a.y, b.y)) + clear;
    p.y = e < out ? lerpf(up, high, std::sin(HALF_PI * saturate(e / in))) : high;
    p.y = lerpf(p.y, down, ramp(to ? out : 0.55f, 1.0f, e));
    return p;
}

void Vault::evaluate(Targets& t) const {
    const VaultOffer& o = m_offer;
    const float u = saturate(m_u), T = moveTime();
    const Vec3 ahead = o.normal * -1.0f;
    const Vec3 side = yawRight(m_yaw1);
    const float k = m_height / kRefHeight;
    const float hip = m_rig ? m_rig->hipHeight : m_height * 0.52f;
    const float ankle = m_rig ? m_rig->ankleHeight : 0.08f * k;
    const float top = o.lip.y, th = o.thickness;
    const bool rail = o.kind == VaultKind::Vault;

    // ---- the hips along the way: they come in and go out at their own speed
    const Vec3 way(o.land.x - m_startFeet.x, 0.0f, o.land.z - m_startFeet.z);
    const float d = std::max(lengthXZ(way), 0.05f);
    const float in = std::min(m_speed * T, 2.4f * d), out = std::min(lengthXZ(m_leftover) * T, 2.4f * d);
    const float u2 = u * u, u3 = u2 * u;
    float go = (in * (u3 - 2.0f * u2 + u) + out * (u3 - u2)) / d + (3.0f * u2 - 2.0f * u3);
    // A chest high crate has to be got up before it can be got over.
    const float climbs = rail ? 0.0f : saturate((o.height - 0.55f) / 0.45f);
    const float s0 = -dot(Vec3(m_startFeet.x - o.lip.x, 0.0f, m_startFeet.z - o.lip.z), o.normal);
    const float wait = saturate((-0.30f * k - s0) / d);
    const float held = wait * ramp(0.0f, 0.30f, u) + (1.0f - wait) * ramp(0.34f, 1.0f, u);
    go = lerpf(go, held, climbs);
    Vec3 at = m_startFeet + way * go;
    const float s = dot(Vec3(o.lip.x - at.x, 0.0f, o.lip.z - at.z), o.normal);

    // ---- and up
    const float ground = lerpf(m_startFeet.y, o.land.y, ramp(-0.05f, th + 0.30f, s));
    const float peak = rail ? top + 0.27f * k
                            : top + hip * lerpf(0.90f, 0.64f, saturate((o.height - 0.30f) / 0.70f));
    const float rise = lerpf(0.36f, 0.48f, climbs);
    const float over = ramp(0.0f, rise, u) * (1.0f - ramp(rail ? 0.62f : lerpf(0.66f, 0.71f, climbs), 1.0f, u));
    t.pelvis = Vec3(at.x, lerpf(ground + hip * 0.985f, std::max(peak, ground + hip * 0.80f), over), at.z);
    t.bodyRot = Quat::rotY(m_yaw);

    // ---- the feet
    const int lead = m_lead, trail = 1 - lead;
    const Vec3 lift(0.0f, ankle, 0.0f);
    const Vec3 a[2] = { m_startStance[0] + lift, m_startStance[1] + lift };
    const Vec3 b[2] = { m_landStance[0] + lift, m_landStance[1] + lift };
    const float sgn = lead == 0 ? -1.0f : 1.0f;
    const auto pitch = [&](int f, float from, float to) {
        const float e = saturate((u - from) / (to - from));
        t.pitch[f] = 0.55f * std::sin(PI * e) * (1.0f - 0.6f * e);
    };
    if (rail) {
        const float ends[2] = { 0.84f, 0.95f };
        for (int n = 0; n < 2; ++n) {
            const int f = n == 0 ? lead : trail;
            const float from = 0.05f + 0.07f * n, e = saturate((u - from) / (ends[n] - from));
            // Round the side of the hands, and nearly as high as the hips.
            t.foot[f] = footArc(a[f], b[f], e, 0.07f * k)
                      + side * (sgn * (n == 0 ? 0.40f : 0.46f) * k * std::sin(PI * e) * std::sin(PI * e));
            pitch(f, from, ends[n]);
        }
    } else if (th < 0.24f) {
        t.foot[lead]  = footArc(a[lead], b[lead], (u - 0.02f) / 0.66f, 0.06f * k);
        t.foot[trail] = footArc(a[trail], b[trail], (u - 0.26f) / 0.70f, 0.07f * k);
        pitch(lead, 0.02f, 0.68f);
        pitch(trail, 0.26f, 0.96f);
    } else {
        const Vec3 up = Vec3(o.lip.x, top + ankle, o.lip.z) + ahead * clampf(th * 0.45f, 0.10f, 0.45f)
                      + side * dot(b[lead] - Vec3(o.lip.x, 0, o.lip.z), side);
        const float on = lerpf(0.36f, 0.44f, climbs), off = 0.70f;
        // On to a high one the hips go first: a foot cannot be up beside them.
        const float start = 0.12f * climbs;
        t.foot[lead] = u < off ? footArc(a[lead], up, (u - start) / (on - start), 0.05f * k)
                               : footArc(up, b[lead], (u - off) / (1.0f - off), 0.05f * k);
        const float from = lerpf(0.30f, 0.34f, climbs), to = lerpf(0.90f, 0.84f, climbs);
        t.foot[trail] = footArc(a[trail], b[trail], (u - from) / (to - from), 0.07f * k);
        if (u < off) pitch(lead, start, on); else pitch(lead, off, 1.0f);
        pitch(trail, from, to);
    }
    // A leg folds only so far. Off the box the foot is lower down for it.
    if (!rail) for (int f = 0; f < 2; ++f) {
        const Vec3 h = t.pelvis + side * (dot(b[f] - b[1 - f], side) * 0.5f);
        const float r = 0.44f * k, flat = lengthXZ(t.foot[f] - h);
        const float s1 = dot(Vec3(o.lip.x - t.foot[f].x, 0.0f, o.lip.z - t.foot[f].z), o.normal);
        const float low = h.y - std::sqrt(std::max(r * r - flat * flat, 0.0f));
        if (flat < r) t.foot[f].y = lerpf(std::min(t.foot[f].y, std::max(low, ground + ankle)), t.foot[f].y, ramp(-0.34f, -0.16f, s1) * (1.0f - ramp(th + 0.09f, th + 0.24f, s1)));
    }
    t.poleOut = rail ? sgn * 0.9f * over : 0.0f;

    // ---- the trunk goes down to the hands, the hands hold the edge
    t.lean = rail ? 0.95f * over : lerpf(0.22f, 0.55f, climbs) * ramp(0.02f, 0.30f, u) * (1.0f - ramp(0.55f, 0.95f, u));
    t.roll = rail ? -sgn * 0.22f * over : 0.0f;
    const Vec3 edge = Vec3(o.lip.x, top + 0.035f * k, o.lip.z) + ahead * std::min(0.06f, th * 0.5f);
    t.hand[0] = edge - side * (0.21f * k);
    t.hand[1] = edge + side * (0.21f * k);
    const float touch = ramp(0.0f, 0.32f, u);
    if (rail) {
        // The legs need the room on their side: that hand goes first.
        t.handW[trail] = touch * (1.0f - ramp(0.62f, 0.86f, u));
        t.handW[lead] = touch * (1.0f - ramp(0.24f, 0.46f, u));
    } else if (o.height > 0.62f) {
        t.handW[0] = t.handW[1] = touch * (1.0f - ramp(0.44f, 0.62f, u));
    }
}

void Vault::buildPose(const Targets& t, Pose& pose) const {
    const HumanRig& rig = *m_rig;
    const Skeleton& sk = rig.skel;
    pose.resetToBind(sk);

    pose.localPos[rig.root] = m_feet;
    pose.localRot[rig.root] = t.bodyRot;
    const Vec3 hip = pose.localPos[rig.pelvis];
    pose.localPos[rig.pelvis] = rotate(conjugate(t.bodyRot), t.pelvis - m_feet);
    pose.localPos[rig.pelvis].x += hip.x;
    // Half of the lean is the hips folding, the rest goes up the spine.
    pose.localRot[rig.pelvis] = Quat::rotZ(t.roll) * Quat::rotX(0.40f * t.lean);
    pose.localRot[rig.spine1] = Quat::rotX(0.24f * t.lean);
    pose.localRot[rig.spine2] = Quat::rotX(0.20f * t.lean);
    pose.localRot[rig.chest]  = Quat::rotX(0.16f * t.lean);
    pose.localRot[rig.neck]   = Quat::rotX(-0.30f * t.lean);
    pose.localRot[rig.head]   = Quat::rotX(-0.36f * t.lean);
    pose.computeWorld(sk);

    const Vec3 up(0, 1, 0);
    const Vec3 fwd = rotate(t.bodyRot, Vec3(0, 0, 1));
    const Vec3 right = rotate(t.bodyRot, Vec3(1, 0, 0));

    for (int i = 0; i < 2; ++i) {
        // A knee is a hinge: forward under a hanging leg, up over one held out.
        const Vec3 leg = normalizeSafe(t.foot[i] - pose.worldPos[rig.thigh[i]], -up);
        const float out = dot(leg, right);
        const Vec3 pole = cross(leg, right) + up * (0.8f * out * out)
                        + right * ((i == 0 ? -0.16f : 0.16f) + t.poleOut);
        solveTwoBoneIK(pose, sk, rig.thigh[i], rig.calf[i], t.foot[i], pole,
                       rig.thighLen, rig.calfLen, 1.0f);
        const Quat footWorld = t.bodyRot * Quat::rotX(t.pitch[i]);
        pose.localRot[rig.foot[i]] = conjugate(pose.worldRot[rig.calf[i]]) * footWorld;
    }

    for (int i = 0; i < 2; ++i) {
        // Free, an arm hangs a little out and bent: it is balancing.
        const float s = (i == 0) ? -1.0f : 1.0f;
        pose.localRot[rig.upperarm[i]] = Quat::rotX(0.25f - 0.5f * t.lean) * Quat::rotZ(s * (0.30f + 0.35f * t.lean));
        pose.localRot[rig.lowerarm[i]] = Quat::rotX(-0.75f);
    }
    pose.computeWorld(sk);

    for (int i = 0; i < 2; ++i) {
        const float s = (i == 0) ? -1.0f : 1.0f;
        const Vec3 pole = up * -0.25f + right * (s * 0.55f) - fwd * 0.45f;
        // The hand is led to its place, not the joints: half way between two sets
        // of joints an arm goes round the wrong way.
        const Vec3 shoulder = pose.worldPos[rig.upperarm[i]], free = pose.worldPos[rig.hand[i]];
        const Vec3 bent = pose.worldPos[rig.lowerarm[i]] - lerp(shoulder, free, 0.5f);
        solveTwoBoneIK(pose, sk, rig.upperarm[i], rig.lowerarm[i], lerp(free, t.hand[i], t.handW[i]),
                       lerp(normalizeSafe(bent, pole), normalizeSafe(pole, up), t.handW[i]),
                       sk.boneLength(rig.lowerarm[i]), sk.boneLength(rig.hand[i]), 1.0f);
    }
    pose.computeWorld(sk);
}

void Vault::update(float dt, Pose& out) {
    if (!m_rig) return;
    if ((int)out.localRot.size() < m_rig->skel.count()) out.init(m_rig->skel);
    dt = clampf(dt, 1.0f / 480.0f, 1.0f / 15.0f);

    if (m_stage == VaultStage::None) return;

    const float T = moveTime();
    m_t += dt;
    m_u = saturate(m_t / T);

    int guard = 0;
    while (m_u + 1.0e-5f >= stageEnd() && m_stage != VaultStage::None && guard++ < 6)
        advance();

    if (m_stage == VaultStage::None) m_u = 1.0f;
    m_yaw = wrapPi(m_yaw0 + wrapPi(m_yaw1 - m_yaw0) * ramp(0.0f, 0.40f, m_u));

    Targets t;
    evaluate(t);
    // The published feet are the ground under the hips, on whichever bank that is.
    const float s = dot(Vec3(m_offer.lip.x - t.pelvis.x, 0.0f, m_offer.lip.z - t.pelvis.z), m_offer.normal);
    m_feet = Vec3(t.pelvis.x, lerpf(m_startFeet.y, m_offer.land.y, ramp(-0.05f, m_offer.thickness + 0.30f, s)), t.pelvis.z);
    m_clear = t.pelvis.y - m_offer.lip.y;
    if (m_stage == VaultStage::None) {
        // The move ends inside the frame; the rest of the frame is already the run.
        const Vec3 on = m_leftover * clampf(m_t - T, 0.0f, dt);
        m_feet = m_offer.land + on;
        t.pelvis += on;
    }
    buildPose(t, out);
}

} // namespace pm
