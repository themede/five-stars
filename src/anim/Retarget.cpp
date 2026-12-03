#include "Retarget.h"
#include <cmath>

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

} // namespace pm
