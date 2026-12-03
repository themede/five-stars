// =============================================================================
//  Vault.cpp - a path over a box, not a teleport through it.
//
//  The probe is the whole of the intelligence: four faces, a height, a
//  thickness, and whether the far side is empty. The move itself is four
//  windows on one curve - plant, hang, swing, land - scaled by how high and
//  how thick the thing was. Hands go to the lip because the lip is where the
//  weight is; the feet never both leave the world at once on a step, and
//  both clear together only on a thin rail, which is what a vault is.
// =============================================================================
#include "Vault.h"
#include <cmath>
#include <algorithm>

namespace pm {

static Vec3 yawFwd(float yaw)   { return Vec3(std::sin(yaw), 0.0f, std::cos(yaw)); }
static Vec3 yawRight(float yaw) { return Vec3(std::cos(yaw), 0.0f, -std::sin(yaw)); }

static Vec3 swingArc(const Vec3& a, const Vec3& b, float u, float lift) {
    Vec3 p = lerp(a, b, smootherstep01(u));
    p.y += 4.0f * u * (1.0f - u) * lift;
    return p;
}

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
                        void* heightUser) const {
    return findVault(feet, yaw, groundY, m_height, boxes, count, cfg,
                     heightFn, heightUser);
}

bool Vault::begin(const VaultOffer& o, const Vec3& feet, float yaw) {
    if (!m_rig || !o.ok || m_stage != VaultStage::None) return false;
    m_offer = o;
    m_startFeet = feet;
    m_yaw = wrapPi(yaw);
    // Lead with the foot that is already closer to the lip, so a body that
    // arrived off-centre does not cross its own legs on the way over.
    const Vec3 R = yawRight(m_yaw);
    m_lead = (dot(feet - o.approach, R) >= 0.0f) ? 1 : 0;
    m_startStance[0] = stanceFoot(feet, m_yaw, 0);
    m_startStance[1] = stanceFoot(feet, m_yaw, 1);
    m_landStance[0]  = stanceFoot(o.land, m_yaw, 0);
    m_landStance[1]  = stanceFoot(o.land, m_yaw, 1);
    m_feet = feet;
    m_t = 0.0f;
    m_u = 0.0f;
    m_clear = 0.0f;
    m_finished = false;
    m_stage = VaultStage::Plant;
    // The path's own XZ speed, not a dead stop and not the sprint you
    // arrived with: hanging on the lip spent that. The gait inherits this.
    {
        const Vec3 d(o.land.x - feet.x, 0.0f, o.land.z - feet.z);
        m_leftover = d * (1.0f / std::max(moveTime(), 0.20f));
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

float Vault::hipY(float groundY) const {
    const float h = m_rig ? m_rig->hipHeight : m_height * 0.52f;
    return groundY + h;
}

Vec3 Vault::stanceFoot(const Vec3& at, float yaw, int side) const {
    const float w = m_rig ? (m_rig->hipHalfWidth + 0.02f) : 0.12f;
    return at + yawRight(yaw) * ((side == 0) ? -w : w);
}

void Vault::evaluate(Targets& t) const {
    const VaultOffer& o = m_offer;
    const float u = saturate(m_u);
    const float gy = o.approach.y;
    const Vec3 N = o.normal;
    const Vec3 along = yawFwd(m_yaw);

    const Vec3 standP(m_startFeet.x, hipY(gy), m_startFeet.z);
    const Vec3 landP (o.land.x,      hipY(o.land.y), o.land.z);

    // How high the pelvis has to rise to clear the lip. A step barely lifts;
    // a vault goes over; a mantle sits on the top and then drops.
    float over = 0.10f;
    if (o.kind == VaultKind::Step)        over = 0.04f;
    else if (o.kind == VaultKind::Mantle) over = 0.16f;

    const Vec3 hangP = o.lip + N * 0.10f + Vec3(0.0f, over, 0.0f);
    const Vec3 overP = o.lip - N * 0.08f + Vec3(0.0f, over + 0.02f, 0.0f);

    float crouch = 0.0f;
    float lean = 0.0f;
    float handW = 0.0f;
    Vec3 pelvis = standP;

    if (u < 0.22f) {
        const float s = smootherstep01(u / 0.22f);
        pelvis = lerp(standP, hangP, s * 0.35f);
        crouch = s * 0.22f;
        lean = s * 0.18f;
        handW = s;
    } else if (u < 0.50f) {
        const float s = smootherstep01((u - 0.22f) / 0.28f);
        pelvis = lerp(lerp(standP, hangP, 0.35f), hangP, s);
        crouch = lerpf(0.22f, 0.55f, s);
        lean = lerpf(0.18f, 0.42f, s);
        handW = 1.0f;
    } else if (u < 0.78f) {
        const float s = smootherstep01((u - 0.50f) / 0.28f);
        pelvis = lerp(hangP, overP, s);
        crouch = lerpf(0.55f, 0.28f, s);
        lean = lerpf(0.42f, 0.08f, s);
        handW = lerpf(1.0f, 0.35f, s);
    } else {
        const float s = smootherstep01((u - 0.78f) / 0.22f);
        pelvis = lerp(overP, landP, s);
        crouch = lerpf(0.28f, 0.0f, s);
        lean = lerpf(0.08f, 0.0f, s);
        handW = lerpf(0.35f, 0.0f, s);
    }

    t.pelvis = pelvis;
    t.bodyRot = Quat::rotY(m_yaw) * Quat::rotX(-lean);
    t.crouch = crouch;
    t.lean = lean;
    t.handW = handW;

    const int lead = m_lead;
    const int trail = 1 - lead;
    const float lift = (o.kind == VaultKind::Step) ? 0.10f
                     : (o.kind == VaultKind::Mantle) ? 0.22f : 0.28f;

    // Lead foot goes first and lands first. Trail stays planted until the
    // hang, then clears - that is the difference between stepping over a
    // crate and skating through it.
    if (u < 0.20f) {
        const float s = saturate(u / 0.20f);
        t.foot[lead]  = swingArc(m_startStance[lead],
                                 Vec3(o.lip.x, gy + o.height * 0.55f, o.lip.z) + N * 0.04f,
                                 s, lift);
        t.foot[trail] = m_startStance[trail];
    } else if (u < 0.55f) {
        const float s = saturate((u - 0.20f) / 0.35f);
        const Vec3 midLead = Vec3(o.lip.x, o.lip.y + 0.04f, o.lip.z) - N * 0.02f;
        t.foot[lead]  = swingArc(Vec3(o.lip.x, gy + o.height * 0.55f, o.lip.z) + N * 0.04f,
                                 midLead, s, lift * 0.4f);
        t.foot[trail] = swingArc(m_startStance[trail],
                                 Vec3(o.lip.x, gy + o.height * 0.45f, o.lip.z) + N * 0.02f,
                                 s * 0.55f, lift);
    } else if (u < 0.82f) {
        const float s = saturate((u - 0.55f) / 0.27f);
        t.foot[lead]  = swingArc(Vec3(o.lip.x, o.lip.y + 0.04f, o.lip.z) - N * 0.02f,
                                 m_landStance[lead], s, lift * 0.55f);
        t.foot[trail] = swingArc(Vec3(o.lip.x, gy + o.height * 0.45f, o.lip.z) + N * 0.02f,
                                 m_landStance[trail], s, lift);
    } else {
        const float s = saturate((u - 0.82f) / 0.18f);
        t.foot[lead]  = lerp(m_landStance[lead],  m_landStance[lead],  s);
        t.foot[trail] = lerp(m_landStance[trail], m_landStance[trail], s);
        // Plant hard on the far side so the last frames are a stance, not a
        // hover, and the gait can take over without a pop.
        t.foot[lead]  = m_landStance[lead];
        t.foot[trail] = m_landStance[trail];
    }

    const Vec3 handL = o.lip + yawRight(m_yaw) * -0.11f + along * 0.02f;
    const Vec3 handR = o.lip + yawRight(m_yaw) *  0.11f + along * 0.02f;
    t.hand[0] = handL;
    t.hand[1] = handR;
}

void Vault::buildPose(const Targets& t, Pose& pose) const {
    const HumanRig& rig = *m_rig;
    const Skeleton& sk = rig.skel;
    pose.resetToBind(sk);

    pose.localPos[rig.root] = t.pelvis;
    pose.localRot[rig.root] = t.bodyRot;
    pose.localPos[rig.pelvis] = Vec3();
    pose.localRot[rig.pelvis] = Quat::rotX(-0.08f - t.crouch * 0.28f);

    pose.localRot[rig.spine1] = Quat::rotX(0.10f + t.lean * 0.35f);
    pose.localRot[rig.spine2] = Quat::rotX(0.06f + t.lean * 0.20f);
    pose.localRot[rig.chest]  = Quat::rotX(0.04f);
    pose.localRot[rig.neck]   = Quat::rotX(-t.lean * 0.15f);
    pose.localRot[rig.head]   = Quat::rotX(-t.lean * 0.10f);
    pose.computeWorld(sk);

    const Vec3 up  = rotate(t.bodyRot, Vec3(0, 1, 0));
    const Vec3 fwd = rotate(t.bodyRot, Vec3(0, 0, 1));
    const Vec3 right = rotate(t.bodyRot, Vec3(1, 0, 0));

    for (int i = 0; i < 2; ++i) {
        const Vec3 pole = up * 0.80f + fwd * 0.35f + right * ((i == 0) ? -0.28f : 0.28f);
        solveTwoBoneIK(pose, sk, rig.thigh[i], rig.calf[i], t.foot[i], pole,
                       rig.thighLen, rig.calfLen, 1.0f);
        const Quat footWorld = Quat::rotY(m_yaw) * Quat::rotX(0.10f + t.crouch * 0.25f);
        pose.localRot[rig.foot[i]] = conjugate(pose.worldRot[rig.calf[i]]) * footWorld;
    }

    for (int i = 0; i < 2; ++i) {
        const float side = (i == 0) ? -1.0f : 1.0f;
        pose.localRot[rig.upperarm[i]] = Quat::rotX(-0.10f) * Quat::rotZ(side * 0.12f);
        pose.localRot[rig.lowerarm[i]] = Quat::rotX(-0.20f);
    }
    pose.computeWorld(sk);

    if (t.handW > 0.02f) {
        for (int i = 0; i < 2; ++i) {
            const float s = (i == 0) ? -1.0f : 1.0f;
            const Vec3 pole = up * -0.55f + right * (s * 0.55f) + fwd * 0.15f;
            const float L1 = sk.boneLength(rig.lowerarm[i]);
            const float L2 = sk.boneLength(rig.hand[i]);
            solveTwoBoneIK(pose, sk, rig.upperarm[i], rig.lowerarm[i],
                           t.hand[i], pole, L1, L2, t.handW);
        }
        pose.computeWorld(sk);
    }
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

    if (m_stage == VaultStage::None) {
        Targets t;
        t.pelvis = Vec3(m_offer.land.x, hipY(m_offer.land.y), m_offer.land.z);
        t.bodyRot = Quat::rotY(m_yaw);
        t.foot[0] = m_landStance[0];
        t.foot[1] = m_landStance[1];
        m_feet = m_offer.land;
        m_clear = 0.0f;
        buildPose(t, out);
        return;
    }

    Targets t;
    evaluate(t);
    m_feet = Vec3(t.pelvis.x, m_offer.approach.y, t.pelvis.z);
    // During the hang the body is over the box: keep the published feet on
    // the path rather than on the lip, so a collision resolve cannot shove
    // the climb back to the approach side.
    if (m_u > 0.50f)
        m_feet = lerp(m_offer.approach, m_offer.land, smootherstep01((m_u - 0.50f) / 0.50f));
    m_clear = t.pelvis.y - m_offer.lip.y;
    buildPose(t, out);
}

} // namespace pm
