// =============================================================================
//  FallKit.cpp - poses in words, and the side of the trunk the ground is on.
// =============================================================================
#include "FallKit.h"
#include "Probe.h"
#include "Dive.h"
#include "../phys/Static.h"

namespace pm {
namespace fallkit {

namespace {

constexpr int kShapeFloats = (int)(sizeof(Shape) / sizeof(float));

// Where a joint sits in its parent part, from the bind pose: the part's
// centre is where the solver keeps it, so everything hangs off that.
Vec3 bindCentre(const HumanRig& r, Part p) {
    const std::vector<Vec3>& b = r.skel.bindWorldPos;
    switch (p) {
    case Part::Pelvis: return b[(size_t)r.pelvis];
    case Part::Chest:  return (b[(size_t)r.spine2] + b[(size_t)r.neck]) * 0.5f;
    default:           return (b[(size_t)partBone(r, p)] + b[(size_t)partEndBone(r, p)]) * 0.5f;
    }
}

Vec3 jointIn(const HumanRig& r, const BodySense& s, Part parent, int bone, Vec3* offset) {
    const PartSense& p = s.at(parent);
    const Vec3 o = rotate(p.rot, r.skel.bindWorldPos[(size_t)bone] - bindCentre(r, parent));
    if (offset) *offset = o;
    return p.pos + o;
}

} // namespace

Shape mix(const Shape& a, const Shape& b, float t) {
    Shape o;
    const float* pa = (const float*)&a;
    const float* pb = (const float*)&b;
    float* po = (float*)&o;
    for (int i = 0; i < kShapeFloats; ++i) po[i] = lerpf(pa[i], pb[i], t);
    return o;
}

void addScaled(Shape& sum, const Shape& s, float w) {
    const float* ps = (const float*)&s;
    float* po = (float*)&sum;
    for (int i = 0; i < kShapeFloats; ++i) po[i] += ps[i] * w;
}

void writeShape(const Shape& s, const HumanRig& rig, Pose& pose) {
    if ((int)pose.localRot.size() != rig.skel.count()) pose.init(rig.skel);
    const auto set = [&](int bone, const Quat& q) { pose.localRot[(size_t)bone] = q; };
    const auto trunk = [&](float k) {
        return Quat::rotX(s.bend * k) * Quat::rotZ(s.lean * k) * Quat::rotY(s.twist * k);
    };
    set(rig.spine1, trunk(0.40f));
    set(rig.spine2, trunk(0.30f));
    set(rig.chest,  trunk(0.30f));
    const auto neck = [&](float k) {
        return Quat::rotX(s.nod * k) * Quat::rotZ(s.tip * k) * Quat::rotY(s.turn * k);
    };
    set(rig.neck, neck(0.45f));
    set(rig.head, neck(0.55f));
    for (int i = 0; i < 2; ++i) {
        const float side = i == 0 ? -1.0f : 1.0f;
        set(rig.clav[i], Quat::identity());
        set(rig.upperarm[i], Quat::rotX(-s.raise[i]) * Quat::rotZ(side * s.spread[i]) *
                             Quat::rotY(-side * s.roll[i]));
        set(rig.lowerarm[i], Quat::rotX(-s.elbow[i]));
        set(rig.hand[i], Quat::identity());
        set(rig.thigh[i], Quat::rotX(-s.hip[i]) * Quat::rotZ(side * s.splay[i]) * Quat::rotY(side * s.turnout[i]));
        set(rig.calf[i], Quat::rotX(s.knee[i]));
        set(rig.foot[i], Quat::rotX(s.ankle[i]));
        set(rig.toe[i], Quat::identity());
    }
}

// ---------------------------------------------------------------------------
void Ease::begin(const HumanRig& rig, const BodySense& s) {
    m_rot.assign((size_t)rig.skel.count(), Quat::identity());
    const auto rel = [&](Part parent, Part child) {
        return normalize(conjugate(s.at(parent).rot) * s.at(child).rot);
    };
    const auto put = [&](int bone, const Quat& q) { m_rot[(size_t)bone] = q; };
    put(rig.spine1, rel(Part::Pelvis, Part::Belly));
    const Quat half = slerp(Quat::identity(), rel(Part::Belly, Part::Chest), 0.5f);
    put(rig.spine2, half);
    put(rig.chest, half);
    const Quat nod = slerp(Quat::identity(), rel(Part::Chest, Part::Head), 0.5f);
    put(rig.neck, nod);
    put(rig.head, nod);
    for (int i = 0; i < 2; ++i) {
        put(rig.upperarm[i], rel(Part::Chest, sided(Part::UpperArmL, i)));
        put(rig.lowerarm[i], rel(sided(Part::UpperArmL, i), sided(Part::ForearmL, i)));
        put(rig.hand[i],     rel(sided(Part::ForearmL, i), sided(Part::HandL, i)));
        put(rig.thigh[i],    rel(Part::Pelvis, sided(Part::ThighL, i)));
        put(rig.calf[i],     rel(sided(Part::ThighL, i), sided(Part::ShinL, i)));
        put(rig.foot[i],     rel(sided(Part::ShinL, i), sided(Part::FootL, i)));
    }
}

void Ease::towards(const Pose& want, float rate, float dt) {
    const float k = 1.0f - std::exp(-rate * std::max(dt, 0.0f));
    const size_t n = std::min(m_rot.size(), want.localRot.size());
    for (size_t i = 0; i < n; ++i) m_rot[i] = slerp(m_rot[i], want.localRot[i], k);
}

void Ease::write(Pose& out) const {
    const size_t n = std::min(m_rot.size(), out.localRot.size());
    for (size_t i = 1; i < n; ++i) out.localRot[i] = m_rot[i];   // the root is not ours
}

void poseFromSense(const HumanRig& rig, const BodySense& s, Pose& out) {
    if ((int)out.localRot.size() != rig.skel.count()) out.init(rig.skel);
    out.resetToBind(rig.skel);
    Ease e;
    e.begin(rig, s);
    e.write(out);
    // The root stays under the body on the ground, the pelvis carries the rest.
    const PartSense& pel = s.at(Part::Pelvis);
    out.localPos[(size_t)rig.root] = Vec3(pel.pos.x, s.groundY, pel.pos.z);
    out.localRot[(size_t)rig.root] = Quat::identity();
    out.localPos[(size_t)rig.pelvis] = Vec3(0, pel.pos.y - s.groundY, 0);
    out.localRot[(size_t)rig.pelvis] = pel.rot;
    out.computeWorld(rig.skel);
}

// ---------------------------------------------------------------------------
Vec3 shoulderPos(const HumanRig& r, const BodySense& s, int side) {
    return jointIn(r, s, Part::Chest, r.upperarm[side], nullptr);
}
Vec3 shoulderVel(const HumanRig& r, const BodySense& s, int side) {
    Vec3 o;
    jointIn(r, s, Part::Chest, r.upperarm[side], &o);
    const PartSense& c = s.at(Part::Chest);
    return c.vel + cross(c.spin, o);
}
Vec3 hipPos(const HumanRig& r, const BodySense& s, int side) {
    return jointIn(r, s, Part::Pelvis, r.thigh[side], nullptr);
}
float armLength(const HumanRig& r) {
    return r.skel.boneLength(r.lowerarm[0]) + r.skel.boneLength(r.hand[0]);
}

// ---------------------------------------------------------------------------
float groundUnder(const BodySense& s, const Vec3& p, Vec3* normal) {
    if (s.world) {
        SurfaceHit h;
        if (probeWorld(*s.world, p, p - Vec3(0, 40.0f, 0), h) && h.normal.y > 0.05f) {
            if (normal) *normal = h.normal;
            // The ray goes in steps of 2 cm and stops inside: back out again.
            return h.point.y + std::min(h.depth / std::max(h.normal.y, 0.2f), 0.021f);
        }
    }
    if (normal) *normal = s.groundN;
    const Vec3& n = s.groundN;
    return s.groundY - (n.x * (p.x - s.com.x) + n.z * (p.z - s.com.z)) / std::max(n.y, 0.2f);
}

float lowestAlong(const BodySense& s, const Vec3& dir) {
    float y = groundUnder(s, s.com);
    for (float a : { -0.6f, 0.6f, 1.2f }) y = std::min(y, groundUnder(s, s.com + dir * a));
    return y;
}

Side2 groundSide(const BodySense& s, float ahead) {
    // Towards the ground, without the part along the trunk: for a body
    // tipping over it points out of the side that will land, and it is as
    // long as the sine of how far over the body is.
    const Vec3 down = -s.groundN;
    Vec3 g = down - s.up * dot(down, s.up);
    // ... and how the trunk is turning over right now says where that side
    // is going to be, before the lean itself is big enough to tell.
    const Vec3 d = s.at(Part::Chest).pos - s.at(Part::Pelvis).pos;
    const Vec3 dv = s.at(Part::Chest).vel - s.at(Part::Pelvis).vel;
    const float len = std::max(length(d), 0.10f);
    g += (dv - s.up * dot(dv, s.up)) * (ahead / len);
    // The body keeps turning about its own length: the side that is down when
    // it lands is not the side that is down now.
    const float own = clampf(dot(s.at(Part::Chest).spin, s.up) * ahead, -1.2f, 1.2f);
    const Vec3 local = rotate(conjugate(s.at(Part::Chest).rot), rotate(Quat::axisAngle(s.up, -own), g));
    Side2 o;
    o.x = local.x;
    o.z = local.z;
    const float l = std::sqrt(o.x * o.x + o.z * o.z);
    if (l > 1.0f) { o.x /= l; o.z /= l; }
    return o;
}

float timeToChest(const BodySense& s) {
    const PartSense& c = s.at(Part::Chest);
    // A trunk going over its feet falls the slower the more upright it still is.
    const float si = std::sin(std::min(tiltOf(s), HALF_PI));
    const float g = s.supported ? kGravity * clampf(1.3f * si, 0.12f, 1.0f) : kGravity;
    const float v = -c.vel.y;
    // On the ground where it comes down: down a staircase that is steps lower.
    float t = 0.0f;
    for (int it = 0; it < 3; ++it) {
        const Vec3 at = c.pos + Vec3(c.vel.x, 0, c.vel.z) * std::min(t, 0.5f);
        const float gap = std::max(c.pos.y - groundUnder(s, at) - 0.11f * s.height / kRefHeight, 0.0f);
        t = (-v + std::sqrt(std::max(v * v + 2.0f * g * gap, 0.0f))) / g;
    }
    return t;
}

float ability(const BodySense& s) {
    if (!s.conscious || !s.alive) return 0.0f;
    return (0.30f + 0.70f * saturate(s.health / 100.0f)) * (1.0f - 0.45f * saturate(s.strain));
}

} // namespace fallkit

// ---------------------------------------------------------------------------
void ImpactLog::reset() {
    clock = 0.0f;
    for (int i = 0; i < kPartCount; ++i) {
        impulse[i] = speed[i] = energy[i] = 0.0f;
        first[i] = -1.0f;
    }
}

void ImpactLog::add(const BodySense& s, float dt) {
    clock += dt;
    for (int i = 0; i < kPartCount; ++i) {
        const PartSense& p = s.part[i];
        if (p.touching && first[i] < 0.0f) first[i] = clock;
        impulse[i] += p.hit;
        speed[i] = std::max(speed[i], p.hitSpeed);
        energy[i] += 0.5f * p.hit * p.hitSpeed;    // what an inelastic stop turns into heat
    }
}

void ImpactLog::merge(const ImpactLog& o) {
    for (int i = 0; i < kPartCount; ++i) {
        impulse[i] += o.impulse[i];
        speed[i] = std::max(speed[i], o.speed[i]);
        energy[i] += o.energy[i];
        if (first[i] < 0.0f && o.first[i] >= 0.0f) first[i] = clock + o.first[i];
    }
    clock += o.clock;
}

// How far the lowest corner of a sole is off the ground: a foot on its toes has
// its ankle high up and still stands.
static float soleGap(const HumanRig& rig, const BodySense& s, const Vec3& ankle, const Quat& q) {
    float g = 9.0f;
    for (float z : { -0.05f, 0.19f }) {
        const Vec3 c = ankle + rotate(q, Vec3(0, -rig.ankleHeight, z * rig.footScale));
        g = std::min(g, c.y - fallkit::groundUnder(s, c));
    }
    return g;
}

void fallkit::freeHeels(const HumanRig& rig, const BodySense& s, Pose& p, float most) {
    for (int i = 0; i < 2; ++i) {
        const size_t foot = (size_t)rig.foot[i], shin = (size_t)rig.calf[i], hip = (size_t)rig.thigh[i];
        const Vec3 tip(0, -rig.ankleHeight, 0.19f * rig.footScale);
        const Vec3 end = p.worldPos[foot] + rotate(p.worldRot[foot], tip);
        const float deep = groundUnder(s, end) - end.y;
        if (deep > 0.004f && deep < 0.25f) {
            const Quat world = p.worldRot[foot];
            const Vec3 mid = lerp(p.worldPos[hip], p.worldPos[foot], 0.5f);
            acro::leg(rig, p, i, p.worldPos[foot] + Vec3(0, deep, 0), normalizeSafe(p.worldPos[shin] - mid, Vec3(0, 1, 0)));
            p.localRot[foot] = conjugate(p.worldRot[shin]) * world;
            p.computeWorld(rig.skel);
        }
        // Over the very end of the sole: over the ball the toes would go down.
        const Vec3 ball = p.worldPos[foot] + rotate(p.worldRot[foot], tip);
        const auto bent = [&] {
            const Vec3 f = rotate(p.localRot[foot], Vec3(0, 0, 1));
            return std::atan2(f.y, std::max(f.z, 1.0e-3f));
        };
        const float gap = soleGap(rig, s, p.worldPos[foot], p.worldRot[foot]);
        float up = bent(), tipped = 0.0f;
        for (int turn = 0; turn < 6 && up > most + 0.01f && tipped < 0.85f; ++turn) {
            const Quat was[3] = { p.localRot[hip], p.localRot[shin], p.localRot[foot] };
            // The foot tips over its ball by what is too much, which lifts the
            // ankle, which stands the shin up: so a little at a time.
            const float tip1 = std::min(0.7f * (up - most), 0.85f - tipped);
            const Quat world = p.worldRot[foot] * Quat::rotX(tip1);
            Vec3 ankle = ball - rotate(world, tip);
            ankle.y -= soleGap(rig, s, ankle, world) - gap;      // on a slope the end of the sole may hang over it
            const Vec3 mid = lerp(p.worldPos[hip], p.worldPos[foot], 0.5f);
            const Vec3 ahead = rotate(world, Vec3(0, 0, 1));
            const Vec3 pole = normalizeSafe(p.worldPos[shin] - mid, Vec3(ahead.x, 0, ahead.z));
            acro::leg(rig, p, i, ankle, pole);
            p.localRot[foot] = conjugate(p.worldRot[shin]) * world;
            p.computeWorld(rig.skel);
            // With the hips very low the shin goes down as fast as the heel
            // comes up: then it is no help, and the foot stays where it was.
            const float now = bent();
            if (now > up - 0.35f * tip1) {
                p.localRot[hip] = was[0]; p.localRot[shin] = was[1]; p.localRot[foot] = was[2];
                p.computeWorld(rig.skel);
                break;
            }
            up = now;
            tipped += tip1;
        }
    }
}

// Axis and angle of a turn, the short way round.
static float turnOf(const Quat& q, Vec3& axis) {
    const float sign = q.w < 0.0f ? -1.0f : 1.0f;
    const Vec3 v = Vec3(q.x, q.y, q.z) * sign;
    axis = normalizeSafe(v, Vec3(1, 0, 0));
    return 2.0f * std::atan2(length(v), q.w * sign);
}

void fallkit::easeTrunk(const HumanRig& rig, const BodySense& s, Pose& p, float most) {
    const size_t pe = (size_t)rig.pelvis, ch = (size_t)rig.chest, ro = (size_t)rig.root;
    Vec3 axis;
    const float a = turnOf(conjugate(p.worldRot[pe]) * p.worldRot[ch], axis);
    if (a <= most) return;
    const float k = rig.trunkScale;
    // 1 = rolling on the shoulders: they are under the hips, and nearly down.
    const Vec3 sh = p.worldPos[ch];
    const float w = smoothstep01((p.worldPos[pe].y - sh.y + 0.15f * k) / (0.60f * k)) *
                    (1.0f - smoothstep01((sh.y - groundUnder(s, sh) - 0.25f * k) / (0.35f * k)));
    const Vec3 held = lerp(p.worldPos[pe], p.worldPos[ch], w);
    const Quat pelvis = p.worldRot[pe] * Quat::axisAngle(axis, (a - most) * w);
    p.localRot[pe] = conjugate(p.worldRot[ro]) * pelvis;
    p.localRot[(size_t)rig.spine1] = Quat::axisAngle(axis, most * 0.42f);
    p.localRot[(size_t)rig.spine2] = Quat::axisAngle(axis, most * 0.29f);
    p.localRot[ch] = Quat::axisAngle(axis, most * 0.29f);
    p.computeWorld(rig.skel);
    acro::shift(p, rig, held - lerp(p.worldPos[pe], p.worldPos[ch], w));
}

void fallkit::easeHips(const HumanRig& rig, Pose& p, float most) {
    const size_t pe = (size_t)rig.pelvis, ch = (size_t)rig.chest;
    const Quat was = p.worldRot[pe], chest = p.worldRot[ch];
    float over = 0.0f;
    Vec3 ankle[2], pole[2];
    Quat foot[2];
    for (int i = 0; i < 2; ++i) {
        const Vec3 hip = p.worldPos[(size_t)rig.thigh[i]], knee = p.worldPos[(size_t)rig.calf[i]];
        ankle[i] = p.worldPos[(size_t)rig.foot[i]];
        foot[i] = p.worldRot[(size_t)rig.foot[i]];
        pole[i] = normalizeSafe(knee - lerp(hip, ankle[i], 0.5f), Vec3(0, 1, 0));
        const Vec3 d = rotate(conjugate(was), knee - hip);
        float up = std::atan2(d.z, -d.y);                      // 0 standing, half a turn: the knee over the hip in front
        if (up < -HALF_PI) up += TWO_PI;
        over = std::max(over, up - most);
    }
    const Vec3 u = rotate(conjugate(was) * chest, Vec3(0, 1, 0));
    if (over <= 0.0f) return;
    over = std::max(std::min(over, 1.10f - std::atan2(u.z, u.y)), 0.0f);       // what the back has left
    p.localRot[pe] = conjugate(p.worldRot[(size_t)rig.root]) * was * Quat::rotX(-over);
    p.localRot[(size_t)rig.spine1] = p.localRot[(size_t)rig.spine1] * Quat::rotX(over * 0.42f);
    p.localRot[(size_t)rig.spine2] = p.localRot[(size_t)rig.spine2] * Quat::rotX(over * 0.29f);
    p.computeWorld(rig.skel);
    p.localRot[ch] = conjugate(p.worldRot[(size_t)rig.spine2]) * chest;
    p.computeWorld(rig.skel);
    for (int i = 0; i < 2; ++i) {
        acro::leg(rig, p, i, ankle[i], pole[i]);
        // Still too much: the body has gone over a foot it left far in front.
        // The thigh stays at its stop and the foot comes along the ground.
        const Vec3 hip = p.worldPos[(size_t)rig.thigh[i]], knee = p.worldPos[(size_t)rig.calf[i]];
        const Quat pq = p.worldRot[pe];
        const Vec3 d = rotate(conjugate(pq), knee - hip);
        float up = std::atan2(d.z, -d.y);
        if (up < -HALF_PI) up += TWO_PI;
        if (up > most + 0.01f) {
            const Vec3 k1 = hip + rotate(pq * Quat::rotX(up - most), d);
            const float shin = length(ankle[i] - knee), dy = clampf(ankle[i].y - k1.y, -shin, shin);
            // A bent leg folds on, a straight one stays out in front.
            const float bent = std::acos(clampf(dot(normalizeSafe(knee - hip, Vec3(0, -1, 0)), normalizeSafe(ankle[i] - knee, Vec3(0, -1, 0))), -1.0f, 1.0f));
            Vec3 along = rotate(p.worldRot[pe], Vec3(1, 0, 0));
            along = normalizeSafe(Vec3(-along.z, 0, along.x), Vec3(0, 0, 1)) * (bent > 1.0f ? -1.0f : 1.0f);
            const Vec3 a1 = k1 + Vec3(0, dy, 0) + along * std::sqrt(std::max(shin * shin - dy * dy, 0.0f));
            acro::leg(rig, p, i, a1, normalizeSafe(k1 - lerp(hip, a1, 0.5f), Vec3(0, 1, 0)));
        }
        p.localRot[(size_t)rig.foot[i]] = conjugate(p.worldRot[(size_t)rig.calf[i]]) * foot[i];
        p.computeWorld(rig.skel);
    }
}

// An ankle turns some 45 degrees any way; beyond that the foot goes with the shin.
static void easeAnkles(const HumanRig& rig, Pose& p, float most) {
    for (int i = 0; i < 2; ++i) {
        Vec3 axis;
        Quat& q = p.localRot[(size_t)rig.foot[i]];
        if (turnOf(q, axis) > most) q = Quat::axisAngle(axis, most);
    }
    p.computeWorld(rig.skel);
}

void fallkit::withinReason(const HumanRig& rig, const BodySense& s, Pose& p) {
    easeHips(rig, p);
    easeTrunk(rig, s, p);
    easeNeck(rig, p);
    freeHeels(rig, s, p);
    easeKnees(rig, s, p);
    freeHeels(rig, s, p);
    easeKnees(rig, s, p);
    easeAnkles(rig, p, 0.78f);
}

void fallkit::easeKnees(const HumanRig& rig, const BodySense& s, Pose& p, float most) {
    float up = 0.0f;
    Vec3 ankle[2], pole[2];
    Quat foot[2];
    bool redo[2] = { false, false };
    float stands[2];
    for (int i = 0; i < 2; ++i) {
        const Vec3 hip = p.worldPos[(size_t)rig.thigh[i]], knee = p.worldPos[(size_t)rig.calf[i]];
        ankle[i] = p.worldPos[(size_t)rig.foot[i]];
        stands[i] = 1.0f - smoothstep01((soleGap(rig, s, ankle[i], foot[i]) - 0.05f) / 0.12f);
        foot[i] = p.worldRot[(size_t)rig.foot[i]];
        pole[i] = normalizeSafe(knee - lerp(hip, ankle[i], 0.5f), Vec3(0, 1, 0));
        const float a = length(knee - hip), b = length(ankle[i] - knee);
        const float least = std::sqrt(std::max(a * a + b * b + 2.0f * a * b * std::cos(most), 1.0e-4f));
        const Vec3 d = ankle[i] - hip;
        const float len = length(d);
        if (len >= least) continue;
        redo[i] = true;
        // 1 = it stands on this foot.
        const float on = stands[i] * smoothstep01((hip.y - ankle[i].y) / 0.10f);
        const float flat = d.x * d.x + d.z * d.z;
        up = std::max(up, on * (std::sqrt(std::max(least * least - flat, 0.0f)) - (hip.y - ankle[i].y)));
        ankle[i] = lerp(hip + normalizeSafe(d, Vec3(0, -1, 0)) * least, ankle[i], on);
    }
    if (!redo[0] && !redo[1]) return;
    acro::shift(p, rig, Vec3(0, up, 0));
    for (int i = 0; i < 2; ++i) {
        if (!redo[i] && up <= 0.0f) continue;
        // A foot in the air goes up with the body, one on the ground stays.
        const float air = redo[i] ? 0.0f : 1.0f - stands[i];
        acro::leg(rig, p, i, ankle[i] + Vec3(0, up * air, 0), pole[i]);
        p.localRot[(size_t)rig.foot[i]] = conjugate(p.worldRot[(size_t)rig.calf[i]]) * foot[i];
        p.computeWorld(rig.skel);
    }
}

void fallkit::easeNeck(const HumanRig& rig, Pose& p, float most) {
    Vec3 axis;
    const float a = turnOf(conjugate(p.worldRot[(size_t)rig.chest]) * p.worldRot[(size_t)rig.head], axis);
    if (a <= most) return;
    // The same way, only less of it, half from each of the two bones.
    const Quat want = Quat::axisAngle(axis, most), half = Quat::axisAngle(axis, 0.5f * most);
    p.localRot[(size_t)rig.neck] = conjugate(p.worldRot[(size_t)rig.chest]) * p.worldRot[(size_t)rig.chest] * half;
    p.localRot[(size_t)rig.head] = conjugate(half) * want;
    p.computeWorld(rig.skel);
}

float ImpactLog::worstSpeed() const {
    float v = 0.0f;
    for (float x : speed) v = std::max(v, x);
    return v;
}

Part ImpactLog::worst() const {
    int b = 0;
    for (int i = 1; i < kPartCount; ++i) if (energy[i] > energy[b]) b = i;
    return (Part)b;
}

Part ImpactLog::earliest() const {
    int b = -1;
    for (int i = 0; i < kPartCount; ++i)
        if (first[i] >= 0.0f && (b < 0 || first[i] < first[b])) b = i;
    return b < 0 ? Part::Count : (Part)b;
}

} // namespace pm
