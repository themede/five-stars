#include "Retarget.h"
#include <algorithm>
#include <cmath>
#include <utility>

namespace pm {

static Vec3 matPos(const Mat4& m) {
    return Vec3(m.m[3][0], m.m[3][1], m.m[3][2]);
}

static Quat matRot(const Mat4& m) {
    const Vec3 bx(m.m[0][0], m.m[0][1], m.m[0][2]);
    const Vec3 by(m.m[1][0], m.m[1][1], m.m[1][2]);
    const Vec3 bz(m.m[2][0], m.m[2][1], m.m[2][2]);
    return quatFromBasis(normalizeSafe(bx, Vec3(1, 0, 0)),
                         normalizeSafe(by, Vec3(0, 1, 0)),
                         normalizeSafe(bz, Vec3(0, 0, 1)));
}

static Mat4 invertXform(const Mat4& m) {
    return invertRigid(matRot(m), matPos(m));
}

BoneRemap mapForeignToHuman(const ForeignSkeleton& src, const HumanRig& dst) {
    std::vector<std::string> names;
    names.reserve(src.joints.size());
    for (const ForeignJoint& j : src.joints) names.push_back(j.name);
    return mapJointsToHuman(names, dst);
}

ForeignSkeleton foreignFromHuman(const HumanRig& rig) {
    ForeignSkeleton out;
    const Skeleton& s = rig.skel;
    const int n = s.skinCount();
    out.joints.resize((size_t)n);
    for (int i = 0; i < n; ++i) {
        ForeignJoint& j = out.joints[(size_t)i];
        j.name = s.bones[(size_t)i].name;
        j.parent = s.bones[(size_t)i].parent;
        if (j.parent >= n) j.parent = -1;
        j.bindWorld = matFromQuatPos(s.bindWorldRot[(size_t)i], s.bindWorldPos[(size_t)i]);
        j.bindLocal = matFromQuatPos(s.bones[(size_t)i].bindLocalRot, s.bones[(size_t)i].bindLocalPos);
        j.inverseBind = s.invBind[(size_t)i];
    }
    return out;
}

void transformForeignSkeleton(ForeignSkeleton& sk, const Mat4& xform) {
    for (ForeignJoint& j : sk.joints)
        j.bindWorld = j.bindWorld * xform;
    for (size_t i = 0; i < sk.joints.size(); ++i) {
        ForeignJoint& j = sk.joints[i];
        if (j.parent < 0)
            j.bindLocal = j.bindWorld;
        else {
            const Mat4& pw = sk.joints[(size_t)j.parent].bindWorld;
            j.bindLocal = j.bindWorld * invertXform(pw);
        }
        j.inverseBind = invertXform(j.bindWorld);
    }
}

void foreignSkinningMatrices(const HumanRig& src, const Pose& srcPose,
                             const ForeignSkeleton& dst, const BoneRemap& map,
                             std::vector<Mat4>& out) {
    const int n = (int)dst.joints.size();
    out.assign((size_t)n, Mat4::identity());
    std::vector<Quat> wrot((size_t)n, Quat::identity());
    std::vector<Vec3> wpos((size_t)n, Vec3());

    for (int i = 0; i < n; ++i) {
        const ForeignJoint& j = dst.joints[(size_t)i];
        const Quat bindR = matRot(j.bindWorld);
        const Vec3 bindLocalP = matPos(j.bindLocal);
        const Quat bindLocalR = matRot(j.bindLocal);

        Quat parentR = Quat::identity();
        Vec3 parentP;
        if (j.parent >= 0 && j.parent < n) {
            parentR = wrot[(size_t)j.parent];
            parentP = wpos[(size_t)j.parent];
        }

        // Keep the foreign bind translation so the imported shape stays itself.
        wpos[(size_t)i] = parentP + rotate(parentR, bindLocalP);

        const int srcBone = (i < (int)map.srcToDst.size()) ? map.srcToDst[(size_t)i] : -1;
        if (srcBone >= 0 && srcBone < src.skel.skinCount() &&
            srcBone < (int)srcPose.worldRot.size()) {
            // Engine bind rotations are identity, so the pose world rot IS the
            // animation delta. Compose it onto this joint's own bind frame.
            wrot[(size_t)i] = bindR * srcPose.worldRot[(size_t)srcBone];
        } else {
            wrot[(size_t)i] = parentR * bindLocalR;
        }

        out[(size_t)i] = j.inverseBind * matFromQuatPos(wrot[(size_t)i], wpos[(size_t)i]);
    }
}

bool retargetToRig(const ForeignSkeleton& src, const HumanRig& dst, BoneRemap& map) {
    map = mapForeignToHuman(src, dst);
    if (map.mapped < 6) return false;
    // A usable human has a spine and at least one arm or one leg mapped.
    bool spine = false, limb = false;
    for (int d : map.srcToDst) {
        if (d == dst.pelvis || d == dst.spine1 || d == dst.spine2 || d == dst.chest)
            spine = true;
        if (d == dst.upperarm[0] || d == dst.upperarm[1] ||
            d == dst.thigh[0] || d == dst.thigh[1])
            limb = true;
    }
    return spine && limb;
}

// ---------------------------------------------------------------------------
//  One person's pose on another person.
// ---------------------------------------------------------------------------
namespace {

size_t ix(int b) { return (size_t)b; }

// The sole in the foot's own frame: heel, under the ankle, middle, ball. The
// heel is behind the ankle by the 6 cm the shoe of the reference body has.
struct Sole { Vec3 p[4]; };
Sole soleOf(const HumanRig& r) {
    const float down = -r.ankleHeight, ball = r.plan.ballZ;
    return { { Vec3(0, down, -0.46f * ball), Vec3(0, down, 0), Vec3(0, down, 0.41f * ball), Vec3(0, down, ball) } };
}

float lowest(const Sole& s, const Quat& foot) {
    float y = 1.0e9f;
    for (const Vec3& p : s.p) y = std::min(y, rotate(foot, p).y);
    return y;                                           // against the ankle
}

// The short way from one direction to the other. fromTo() in Math.h calls
// anything under 0.08 degrees nothing, and at the end of a leg that is a
// millimetre of floor.
Quat shortWay(const Vec3& a, const Vec3& b) {
    const Vec3 u = normalize(a), v = normalize(b);
    const float d = dot(u, v);
    if (d < -0.9999f) return fromTo(a, b);
    const Vec3 c = cross(u, v);
    return normalize(Quat(c.x, c.y, c.z, 1.0f + d));
}

// Bend a two bone limb so that its end comes to `target`, changing as little
// as possible: the joint opens or closes in the plane it is already bent in,
// then the whole limb swings the short way. A limb that is there already is
// not touched, and its twist is whatever the animator gave it - which is what
// solveTwoBoneIK, made to replace a limb, does not promise.
// `straight`: how much of its length it may use, 1 = like a stick.
void reachTo(Pose& pose, const Skeleton& sk, int a, int b, int c, const Vec3& target, float L1, float L2,
             float hinge, float straight) {
    const Vec3 root = pose.worldPos[ix(a)];
    const Vec3 want = target - root;
    const float least = std::max(ikMinReach(L1, L2), std::fabs(L1 - L2) * 1.02f);
    const float d = clampf(length(want), least, (L1 + L2) * straight);

    const Quat qa = pose.worldRot[ix(a)], qb = pose.worldRot[ix(b)];
    const Vec3 u1 = normalizeSafe(pose.worldPos[ix(b)] - root, Vec3(0, -1, 0));
    const Vec3 u2 = normalizeSafe(pose.worldPos[ix(c)] - pose.worldPos[ix(b)], Vec3(0, -1, 0));
    // A straight limb has no plane of its own; the joint's hinge says which way.
    const Vec3 axis = normalizeSafe(cross(u1, u2) + rotate(qa, Vec3(hinge, 0, 0)) * 0.01f, Vec3(1, 0, 0));
    // Both angles by their tangent: an arc cosine is a millimetre wrong near a
    // straight limb, which is where people stand.
    const float now = std::atan2(length(cross(u1, u2)), dot(u1, u2));
    const float bend = 2.0f * std::atan2(std::sqrt(std::max(0.0f, (L1 + L2 - d) * (L1 + L2 + d))),
                                         std::sqrt(std::max(1.0e-12f, (d - (L1 - L2)) * (d + (L1 - L2)))));
    // A nearly straight limb turns a micrometre of length into a third of a
    // millimetre of knee, so a length that is right already is left alone.
    const bool there = std::fabs(length(pose.worldPos[ix(c)] - root) - d) < 5.0e-7f;
    const Quat close = there ? Quat::identity() : Quat::axisAngle(axis, bend - now);

    const Vec3 end = u1 * L1 + rotate(close, u2) * L2;
    const Quat swing = shortWay(end, want);
    const int pa = sk.bones[ix(a)].parent;
    pose.worldRot[ix(a)] = normalize(swing * qa);
    pose.localRot[ix(a)] = conjugate(pose.worldRot[ix(pa)]) * pose.worldRot[ix(a)];
    pose.worldRot[ix(b)] = normalize(swing * close * qb);
    pose.localRot[ix(b)] = conjugate(pose.worldRot[ix(a)]) * pose.worldRot[ix(b)];
    pose.worldPos[ix(b)] = root + rotate(pose.worldRot[ix(a)], pose.localPos[ix(b)]);
    pose.worldPos[ix(c)] = pose.worldPos[ix(b)] + rotate(pose.worldRot[ix(b)], pose.localPos[ix(c)]);
}

// What a hand can rest on, and how thick it is there on the reference body:
// half width and half depth of the part between a bone and the next one.
// The trunk is one body and not four: `below` and `above` are the parts it goes
// over into, and it is as thick at the joint as the two together make it.
struct BodyPart { int bone, next; float wide, deep; int side; int below, above; };
constexpr int kParts = 18;
void bodyParts(const HumanRig& r, BodyPart (&out)[kParts]) {
    int n = 0;
    const auto add = [&](int bone, int next, float wide, float deep, int side, int below = -1, int above = -1) {
        out[n++] = { bone, next, wide, deep, side, below, above };
    };
    add(r.pelvis, r.spine1, 0.150f, 0.110f, -1, -1, r.spine1);
    add(r.spine1, r.spine2, 0.142f, 0.105f, -1, r.pelvis, r.spine2);
    add(r.spine2, r.chest, 0.158f, 0.112f, -1, r.spine1, r.chest);
    add(r.chest, r.neck, 0.160f, 0.105f, -1, r.spine2, -1);
    add(r.neck, r.head, 0.055f, 0.055f, -1);
    add(r.head, r.headEnd, 0.080f, 0.095f, -1);
    for (int s = 0; s < 2; ++s) {
        add(r.clav[s], r.upperarm[s], 0.045f, 0.050f, s + 2);     // the yoke: not for its own hand
        add(r.upperarm[s], r.lowerarm[s], 0.054f, 0.054f, s + 2);
        add(r.lowerarm[s], r.hand[s], 0.044f, 0.044f, s + 2);
        add(r.thigh[s], r.calf[s], 0.088f, 0.090f, s);
        add(r.calf[s], r.foot[s], 0.064f, 0.068f, s);
        add(r.foot[s], r.toe[s], 0.048f, 0.045f, s);
    }
}

// The flesh of a part `t` of the way along it.
Vec3 fleshAt(const BodyPlan& plan, const BodyPart& p, float t) {
    const Vec3& own = plan.at(zoneOfBone(p.bone));
    const int other = t < 0.5f ? p.below : p.above;
    return other < 0 ? own : lerp(own, plan.at(zoneOfBone(other)), std::fabs(t - 0.5f));
}

// From one end of a part to the other, in the frame of its bone. A skull is as
// tall as it is, wherever its rig has put the mark at the end of the bone.
Vec3 axisOf(const HumanRig& r, const BodyPart& p) {
    const Vec3 a = r.skel.bindWorldPos[ix(p.next)] - r.skel.bindWorldPos[ix(p.bone)];
    return p.bone == r.head ? a * (r.headScale / r.plan.at(BodyZone::Head).y) : a;
}

// How much a part of the body has to say about a palm this far from its skin:
// everything while they touch (the middle of a hand is 2 cm from what it
// touches), as much as the arm itself at `reach` further, soon nothing.
float nearness(float gap, float reach) {
    const float u = std::max(gap, 0.0f) / reach, q = u * u;
    // Nothing at all from twice the reach on: an arm that swings freely is not
    // solved again for the sake of a tenth of a millimetre.
    const float some = 1.0f / (q * q + 2.0e-4f) - 0.0625f;
    return some > 0.0f ? some * some / (some + 0.1f) : 0.0f;
}

// How surely a sole this high stands: a centimetre at adult size is standing.
float onFloor(float up, float k) { return 1.0f - smoothstep01((up - 0.010f * k) / (0.030f * k)); }

} // namespace

float soleHeight(const HumanRig& rig, const Pose& pose, int side) {
    return pose.worldPos[ix(rig.foot[side])].y + lowest(soleOf(rig), pose.worldRot[ix(rig.foot[side])]);
}

float footPlanted(const HumanRig& rig, const Pose& pose, int side, float groundY) {
    return onFloor(soleHeight(rig, pose, side) - groundY, rig.legScale);
}

void transferPose(const HumanRig& from, const Pose& src, const HumanRig& to, Pose& dst, const PoseTransfer& how) {
    const Skeleton& A = from.skel;
    const Skeleton& B = to.skel;
    const float leg = to.legReach / std::max(from.legReach, 1.0e-3f);
    const float all = to.height / std::max(from.height, 1.0e-3f);

    // ---- what is needed of the source, before dst (maybe the same) is written ----
    // Worked out around the root and not around the world: a hundred metres out
    // a float is ten micrometres coarse, which is two millimetres of a knee
    // that is nearly straight. So the floor is at 0 from here on.
    const Vec3 origin(src.localPos[ix(from.root)].x, how.groundY, src.localPos[ix(from.root)].z);
    constexpr float G = 0.0f;
    Vec3 wasAt[kHumanSkinBoneCount];
    Quat wasQ[kHumanSkinBoneCount];
    for (int i = 0; i < kHumanSkinBoneCount; ++i) {
        const int up = A.bones[ix(i)].parent;
        const Vec3& lp = src.localPos[ix(i)];
        wasAt[i] = up < 0 ? lp - origin : wasAt[up] + rotate(wasQ[up], lp);
        wasQ[i] = up < 0 ? src.localRot[ix(i)] : normalize(wasQ[up] * src.localRot[ix(i)]);
    }
    const Vec3 hipsWere = wasAt[from.pelvis];
    const Vec3 rootWas = wasAt[from.root], pelvisWas = src.localPos[ix(from.pelvis)];
    const Sole soleWas = soleOf(from), sole = soleOf(to);
    BodyPart part[kParts];
    bodyParts(from, part);
    // How far a body is over the floor, feet and arms not counted. Next to
    // nothing means it lies, kneels or crawls, and the feet do not carry it.
    const auto clear = [&](const BodyPlan& plan, const auto& at) {
        float gap = 1.0e9f;
        for (const BodyPart& p : part) {
            if (p.bone == from.foot[0] || p.bone == from.foot[1] || p.side >= 2) continue;
            const Vec3& f = plan.at(zoneOfBone(p.bone));
            const float r = std::min(p.wide, p.deep) * std::min(f.x, f.z);
            const bool calf = p.bone == from.calf[0] || p.bone == from.calf[1];      // its end is a foot
            gap = std::min(gap, (calf ? at(p.bone).y : std::min(at(p.bone).y, at(p.next).y)) - G - r);
        }
        return gap;
    };
    const float gapWas = clear(from.plan, [&](int b) { return wasAt[b]; });
    const float upright = smoothstep01((gapWas - 0.003f) / 0.010f);
    float planted[2], touch[2], soleUp[2];
    for (int i = 0; i < 2; ++i) {
        const float up = wasAt[from.foot[i]].y + lowest(soleWas, wasQ[from.foot[i]]);
        touch[i] = onFloor(up, from.legScale);
        planted[i] = how.holdFeet && !how.seated ? touch[i] * upright : 0.0f;
        soleUp[i] = lerpf(up * leg, up, planted[i]);    // 0 stays 0; a swing foot swings as high as the leg is long
    }

    if (dst.localPos.size() != B.bones.size()) dst.init(B);
    for (size_t i = 0; i < B.bones.size(); ++i) {
        dst.localRot[i] = src.localRot[i];
        // An offset an animation added to a joint is a length of that body.
        dst.localPos[i] = B.bones[i].bindLocalPos + (src.localPos[i] - A.bones[i].bindLocalPos) * all;
    }

    // ---- hips ----
    // Lengths on the floor are taken from here: from the root, or from the feet
    // that must not move.
    const float hold = std::max(planted[0], planted[1]);
    Vec3 centre(rootWas.x, G, rootWas.z);
    if (hold > 0.0f) {
        const float sum = planted[0] + planted[1];
        const Vec3 feet = (wasAt[from.foot[0]] * planted[0] + wasAt[from.foot[1]] * planted[1]) / sum;
        centre = lerp(Vec3(hipsWere.x, G, hipsWere.z), Vec3(feet.x, G, feet.z), hold);
    } else if (how.holdFeet) {
        centre = Vec3(hipsWere.x, G, hipsWere.z);
    }
    Vec3 hips;
    {
        // The hip joints, and not the pelvis bone, are what the legs hold up.
        const Quat turn = wasQ[from.pelvis];
        const Vec3 jointWas = hipsWere + rotate(turn, Vec3(0, from.hipHeight - from.plan.pelvisY, 0));
        Vec3 joint = centre + (jointWas - centre) * leg;
        joint.y = G + to.ankleHeight + (jointWas.y - G - from.ankleHeight) * leg;
        if (how.holdFeet) joint.y = lerpf(jointWas.y, joint.y, hold);      // in the air: from where it is
        hips = joint - rotate(turn, Vec3(0, to.hipHeight - to.plan.pelvisY, 0));
    }

    // Either the root is on the floor and the pelvis hangs over it, or the root
    // is at the hips and the pelvis at zero (seated, vaulting, diving).
    const int ro = to.root, pe = to.pelvis;
    const bool rootAtHips = length(pelvisWas) < 0.25f * from.plan.pelvisY;
    const auto putHips = [&](const Vec3& at) {
        if (rootAtHips) {
            dst.localPos[ix(pe)] = pelvisWas * all;
            dst.localPos[ix(ro)] = at - rotate(dst.localRot[ix(ro)], dst.localPos[ix(pe)]);
        } else {
            dst.localPos[ix(ro)] = rootWas;
            dst.localPos[ix(pe)] = rotate(conjugate(dst.localRot[ix(ro)]), at - rootWas);
        }
    };
    putHips(hips);
    dst.computeWorld(B);

    // Lying, kneeling, sitting on the floor: it is the body that rests on it.
    if (!how.holdFeet || hold <= 0.0f) {
        const float gap = clear(to.plan, [&](int b) { return dst.worldPos[ix(b)]; });
        float lift = std::max(std::min(gapWas, 0.0f) * all - gap, 0.0f);
        // Who lies or crawls stays on the floor, be they thinner or thicker.
        if (!how.seated) lift = lerpf(gapWas * all - gap, lift, upright);
        if (lift != 0.0f) { hips.y += lift; putHips(hips); dst.computeWorld(B); }
    }

    // ---- feet ----
    Vec3 ankle[2];
    float tooHigh = 0.0f, straight[2];
    for (int i = 0; i < 2; ++i) {
        const Quat footQ = wasQ[from.foot[i]];
        const Vec3 was = wasAt[from.foot[i]];
        // What keeps its place on the floor: the heel, or the ball once the
        // heel is off it.
        const Vec3 heelUp = rotate(footQ, soleWas.p[1]) - rotate(footQ, soleWas.p[3]);
        const float onBall = smoothstep01((heelUp.y / std::max(from.plan.ballZ, 0.01f) - 0.03f) / 0.40f);
        const Vec3 keepWas = rotate(footQ, lerp(soleWas.p[1], soleWas.p[3], onBall));
        const Vec3 keep = rotate(footQ, lerp(sole.p[1], sole.p[3], onBall));
        // Added to where it was, so that a foot that stays does so to the bit.
        ankle[i] = was + ((was + keepWas - centre) * ((leg - 1.0f) * (1.0f - planted[i])) + (keepWas - keep));
        ankle[i].y = G + soleUp[i] - lowest(sole, footQ);
        const float stands = how.holdFeet ? planted[i] : upright;
        if (stands < 1.0f) {
            // The leg of somebody who lies, sits or falls keeps its bend and
            // its direction. If the foot is on the floor it goes on being so and
            // is never under it; from a seat it comes off the floor when the
            // knee is over it and the shin gets too short.
            const Vec3 joint = dst.worldPos[ix(to.thigh[i])];
            Vec3 way = (was - wasAt[from.thigh[i]]) * leg;
            const float ground = G + std::min(soleUp[i], 0.0f) - lowest(sole, footQ) - joint.y;
            const float rest = ankle[i].y - joint.y, reach = lengthSq(way);
            const float flat = lengthXZ(way);
            const float hang = how.seated ? -std::sqrt(std::max(reach - sq(std::min(flat, to.thighLen)), 0.0f)) : -1.0e9f;
            const float down = std::max(lerpf(way.y, std::max(rest, hang), touch[i]), ground);
            const float left = std::sqrt(std::max(reach - down * down, 0.0f));
            if (flat > 1.0e-5f) way = Vec3(way.x * left / flat, down, way.z * left / flat);
            ankle[i] = lerp(joint + way, ankle[i], stands);
        }
        if (planted[i] > 0.0f) {
            // The stride of an adult is the splits for a child. Feet stay where
            // they are until the legs are some 25 degrees apart from upright,
            // then come closer more and more and hold it at 30.
            const Vec3 joint = dst.worldPos[ix(to.thigh[i])], out = ankle[i] - joint;
            const float wide = lengthXZ(out) / to.legReach;
            const float before = lengthXZ(was - wasAt[from.thigh[i]]) / std::max(from.legReach, 1.0e-3f);
            if (wide > before && wide > 0.0f) {
                const float now = std::min(wide - (wide - before) * smoothstep01((before - 0.40f) / 0.12f),
                                           std::max(before, 0.52f));
                ankle[i].x = joint.x + out.x * (now / wide);
                ankle[i].z = joint.z + out.z * (now / wide);
            }
        }
    }
    float extent[2];                                    // how straight each leg was
    for (int i = 0; i < 2; ++i)
        extent[i] = length(wasAt[from.foot[i]] - wasAt[from.thigh[i]]) / std::max(from.legReach, 1.0e-3f);
    if (hold > 0.0f) {
        // The same person grows out of their feet: with the feet where they are,
        // the hips are as high as keeps the knee that bends less just as bent.
        float up = 1.0e9f;
        for (int i = 0; i < 2; ++i) {
            if (planted[i] <= 0.0f) continue;
            const Vec3 d = dst.worldPos[ix(to.thigh[i])] - ankle[i];
            up = std::min(up, (std::sqrt(std::max(sq(extent[i] * to.legReach) - sq(d.x) - sq(d.z), 0.0f)) - d.y) * planted[i]);
        }
        hips.y += up;
        putHips(hips);
        dst.computeWorld(B);
    }
    for (int i = 0; i < 2; ++i) {
        // A foot high in the air goes where the knee is just as bent as it was. A
        // straight leg's knee is quick: half a percent more reach and it snaps.
        // It comes in over the height of a step, a foot leaves the floor in a frame.
        const float rise = wasAt[from.foot[i]].y + lowest(soleWas, wasQ[from.foot[i]]);
        const float air = how.holdFeet ? 0.0f : smoothstep01((rise / from.legScale - 0.030f) / 0.200f) * upright;
        if (air > 0.0f) {
            const Vec3 joint = dst.worldPos[ix(to.thigh[i])], out = ankle[i] - joint;
            const float far = length(out);
            if (far > 1.0e-4f) ankle[i] = joint + out * lerpf(1.0f, extent[i] * to.legReach / far, air);
        }
        // A leg need not be straighter than it was, or than 0.985; a third of
        // a percent more is let through, or a walk hits this limit at every step.
        // Step after step on one body that would add up.
        straight[i] = clampf(extent[i] + (how.holdFeet ? 0.0f : 0.0035f), 0.985f, 1.0f);
        const Vec3 d = dst.worldPos[ix(to.thigh[i])] - ankle[i];
        const float most = straight[i] * to.legReach, flat = lengthXZ(d);
        const float up = most > flat ? std::sqrt(most * most - flat * flat) : 0.0f;
        const float low = 1.0f - smoothstep01(soleUp[i] / (0.05f * to.legScale));
        // A leg in the air comes up to that limit and leaves it again at every step
        // of a run. Met square, the knee jerks twice; so it bends off a little early.
        const float full = length(d), room = (most - full) / (0.0015f * to.legReach);
        const float free = (how.holdFeet ? 0.0f : 1.0f - low) * upright;
        if (free > 0.0f && full > 1.0e-4f && room < 9.0f) {
            const float soft = most - 0.0015f * to.legReach * std::log1p(std::exp(clampf(room, -40.0f, 9.0f)));
            ankle[i] = dst.worldPos[ix(to.thigh[i])] - d * lerpf(1.0f, soft / full, free);
        }
        tooHigh = std::max(tooHigh, (d.y - up) * low);
    }
    // Only feet that hold the body pull it down; from a seat they just dangle.
    if (how.seated) tooHigh = 0.0f;
    if (tooHigh > 0.0f) { hips.y -= tooHigh; putHips(hips); dst.computeWorld(B); }
    for (int i = 0; i < 2; ++i) {
        const Quat footQ = wasQ[from.foot[i]];
        reachTo(dst, B, to.thigh[i], to.calf[i], to.foot[i], ankle[i], to.thighLen, to.calfLen, 1.0f, straight[i]);
        dst.localRot[ix(to.foot[i])] = conjugate(dst.worldRot[ix(to.calf[i])]) * footQ;
    }
    const auto done = [&] {
        dst.localPos[ix(ro)] += origin;
        dst.computeWorld(B);
    };
    if (!how.hands) { done(); return; }
    dst.computeWorld(B);

    // ---- hands ----
    Vec3 palm[2], palmWas[2];
    Quat handQ[2];
    float busy[2] = { 0.0f, 0.0f }, straightArm[2];
    const BodyPart* on[2] = { nullptr, nullptr };       // what the palm lies on
    float floor[2] = { 0.0f, 0.0f };                    // 1 = the floor
    const float skin = 0.020f * from.handScale, reach = 0.045f * from.scale;
    for (int i = 0; i < 2; ++i) {
        handQ[i] = wasQ[from.hand[i]];
        const Vec3 half = from.skel.bones[ix(from.handEnd[i])].bindLocalPos * 0.5f;
        palmWas[i] = wasAt[from.hand[i]] + rotate(handQ[i], half);
        const Vec3 freePalm = dst.worldPos[ix(to.hand[i])] + rotate(handQ[i], B.bones[ix(to.handEnd[i])].bindLocalPos * 0.5f);

        // An arm that just hangs, or swings in a walk, is beside the hip and
        // not on it: nearly straight, and down along the trunk.
        const Vec3 arm = wasAt[from.hand[i]] - wasAt[from.upperarm[i]];
        const float reached = length(arm) / std::max(from.armReach, 1.0e-3f);
        const float down = -dot(normalize(arm), rotate(wasQ[from.chest], Vec3(0, 1, 0)));
        const float hang = smoothstep01((reached - 0.69f) / 0.14f) *
                           smoothstep01((down - 0.50f) / 0.30f);

        // Every part near the palm says where it would have it. The nearest one
        // counts most: a hand on the belly is not a hand on the hips next to it,
        // and those may have grown quite differently.
        Vec3 says[kParts];
        float gaps[kParts], nearest = 1.0e9f;
        for (int k = 0; k < kParts; ++k) {
            const BodyPart& p = part[k];
            gaps[k] = 1.0e9f;
            if (p.side == i + 2) continue;              // its own arm
            const Vec3 off = rotate(conjugate(wasQ[p.bone]), palmWas[i] - wasAt[p.bone]);
            const Vec3 axis = axisOf(from, p);
            const float along = dot(off, axis) / std::max(dot(axis, axis), 1.0e-6f), t = saturate(along);
            const Vec3 flesh = fleshAt(from.plan, p, t);
            const Vec3 side = off - axis * t;
            // Which half width counts: across the bone, not along it.
            const float hx = p.wide * flesh.x, hz = p.deep * flesh.z;
            const float n = std::sqrt(sq(side.x / hx) + sq(side.z / hz) + sq(side.y / std::min(hx, hz)));
            gaps[k] = (n - 1.0f) * std::min(hx, hz) - skin;
            // Past the end of a part that goes over into the next, that one has the say.
            if ((along < 0.0f && p.below >= 0) || (along > 1.0f && p.above >= 0)) gaps[k] += std::fabs(along - t) * length(axis);
            nearest = std::min(nearest, gaps[k]);
            // Along the part it goes by the bone, off it by the flesh.
            const Vec3 grown = fleshAt(to.plan, p, t);
            const Vec3 newAxis = axisOf(to, p);
            const float rx = grown.x / flesh.x, rz = grown.z / flesh.z;
            const Vec3 there = newAxis * t + Vec3(side.x * rx, side.y * std::min(rx, rz), side.z * rz);
            says[k] = dst.worldPos[ix(p.bone)] + rotate(dst.worldRot[ix(p.bone)], there);
        }
        Vec3 sum = freePalm;
        float w = 1.0f, most = 0.0f;
        for (int k = 0; k < kParts; ++k) {
            const BodyPart& p = part[k];
            if (gaps[k] > 1.0e8f) continue;
            float close = nearness(gaps[k], reach) / (1.0f + sq(sq((gaps[k] - nearest) / (0.008f * from.scale))));
            if (p.bone < from.neck || p.bone >= from.thigh[0]) {
                const float share = (1.0f - hang) * close / (1.0f + close);
                close = share / (1.0f - share);
            }
            sum += says[k] * close;
            w += close;
            if (close > most) { most = close; on[i] = &p; }
        }
        if (most < 20.0f) on[i] = nullptr;
        {   // The floor is a part too: crawling, getting up, a hand put down behind.
            const float up = palmWas[i].y - G, k = to.handScale / std::max(from.handScale, 1.0e-3f);
            const float close = nearness(up - skin, reach);
            sum += Vec3(freePalm.x, G + up * k, freePalm.z) * close;
            w += close;
            floor[i] = close / (close + 20.0f);
        }
        palm[i] = sum / w;
        busy[i] = 1.0f - 1.0f / w;
        straightArm[i] = clampf(reached, 0.985f, 1.0f);
    }
    {   // One hand on the other: whatever they do to the body, they meet.
        const Vec3 apart = palmWas[1] - palmWas[0];
        const float n = nearness(length(apart) - 2.0f * skin, reach);
        const float w = n / (n + 1.0f + 4.0f * std::max(busy[0], busy[1]));
        const Vec3 err = (palm[1] - palm[0]) - apart * (to.handScale / std::max(from.handScale, 1.0e-3f));
        palm[0] += err * (0.5f * w);
        palm[1] -= err * (0.5f * w);
    }
    // A hand put down on a knee or on the floor carries the shoulders. Where
    // the arm is too short for that the back bends to it, as a back does.
    for (int k = 0; k < 2; ++k) {
        Vec3 give;
        for (int i = 0; i < 2; ++i) {
            const bool low = on[i] && on[i]->bone >= to.thigh[0];
            const float rests = std::max(floor[i], low ? busy[i] : 0.0f);
            const Vec3 d = palm[i] - rotate(handQ[i], B.bones[ix(to.handEnd[i])].bindLocalPos * 0.5f) -
                           dst.worldPos[ix(to.upperarm[i])];
            const float far_ = length(d), over = far_ - straightArm[i] * to.armReach;
            if (over > 0.0f) give += d * (rests * over / far_ * (rests > 0.0f && busy[1 - i] > 0.5f ? 0.5f : 1.0f));
        }
        if (lengthSq(give) < 1.0e-10f) break;
        const Vec3 yoke = (dst.worldPos[ix(to.upperarm[0])] + dst.worldPos[ix(to.upperarm[1])]) * 0.5f - dst.worldPos[ix(to.spine1)];
        const Quat turn = shortWay(yoke, yoke + give);
        const Quat q = normalize(turn * dst.worldRot[ix(to.spine1)]);
        dst.localRot[ix(to.spine1)] = conjugate(dst.worldRot[ix(to.pelvis)]) * q;
        dst.computeWorld(B);
    }
    for (int i = 0; i < 2; ++i) {
        const Vec3 half = rotate(handQ[i], B.bones[ix(to.handEnd[i])].bindLocalPos * 0.5f);
        // A small child cannot reach the top of their head. The palm then goes
        // as far as the arm does, round the part and not through it.
        const Vec3 shoulder = dst.worldPos[ix(to.upperarm[i])];
        const float arm = straightArm[i] * to.armReach;
        if (on[i] && length(palm[i] - half - shoulder) > arm) {
            const BodyPart& p = *on[i];
            const Quat q = dst.worldRot[ix(p.bone)];
            const Vec3 base = dst.worldPos[ix(p.bone)];
            const Vec3 axis = axisOf(to, p);
            const Vec3& flesh = to.plan.at(zoneOfBone(p.bone));
            const float hx = p.wide * flesh.x, hz = p.deep * flesh.z, hy = std::min(hx, hz);
            const auto round = [&](const Vec3& at) {    // how far out of the part, 1 = its skin
                const Vec3 off = rotate(conjugate(q), at - base);
                const float t = saturate(dot(off, axis) / std::max(dot(axis, axis), 1.0e-6f));
                const Vec3 side = off - axis * t;
                return std::make_pair(Vec3(axis * t), side);
            };
            const auto level = [&](const Vec3& s) { return std::sqrt(sq(s.x / hx) + sq(s.y / hy) + sq(s.z / hz)); };
            const float keep = level(round(palm[i]).second);
            for (int k = 0; k < 12; ++k) {
                const Vec3 wrist = palm[i] - half;
                palm[i] = shoulder + normalize(wrist - shoulder) * std::min(length(wrist - shoulder), arm) + half;
                const auto r = round(palm[i]);
                const float now = level(r.second);
                if (now < keep && now > 1.0e-4f) palm[i] = base + rotate(q, r.first + r.second * (keep / now));
            }
        }
        const Vec3 wrist = palm[i] - half;
        reachTo(dst, B, to.upperarm[i], to.lowerarm[i], to.hand[i], wrist, to.upperArmLen, to.forearmLen, -1.0f, straightArm[i]);
        dst.localRot[ix(to.hand[i])] = conjugate(dst.worldRot[ix(to.lowerarm[i])]) * handQ[i];
    }
    done();
}

} // namespace pm
