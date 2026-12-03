#include "AnimalRig.h"

namespace pm {

void AnimalRig::build(const AnimalProportions& p, float sizeScale) {
    prop  = p;
    scale = clampf(sizeScale, 0.45f, 2.20f);

    Skeleton& s = skel;
    s = Skeleton();

    const float k = scale;
    const float h = p.shoulderHeight * k;    // withers height
    const float L = p.bodyLength * k;
    const float w = p.bodyHalfWidth * k;

    shoulderHeight = h;
    bodyLength     = L;
    halfWidth      = w;
    stanceHalfWidth = p.stanceHalfWidth * k;

    // The spine line. The back dips a little in the middle - a perfectly
    // straight spine is the one thing that makes a procedural animal read as
    // a toy.
    const float backY = h * 0.985f;
    const float sagY  = h * 0.955f;

    root    = s.addBone("root",     -1,      Vec3(0, 0, 0));
    pelvis  = s.addBone("pelvis",   root,    Vec3(0, h * p.hipYF, -L * 0.50f));
    loin    = s.addBone("loin",     pelvis,  Vec3(0, sagY,        -L * 0.18f));
    chest   = s.addBone("chest",    loin,    Vec3(0, sagY,         L * 0.16f));
    withers = s.addBone("withers",  chest,   Vec3(0, backY,        L * 0.48f));
    bodyMidY = backY;

    // Neck and head are laid along a direction rather than at hand placed
    // points, so the near vertical neck of a deer and the near horizontal one
    // of a cat are the same two lines with one number changed.
    const Vec3 withersPos = s.bindWorldPos[withers];
    const Vec3 neckDir = normalize(Vec3(0, p.neckRise, 1.0f - 0.35f * p.neckRise));
    const float neckLen = p.neckLength * k;
    const Vec3 neckAPos = withersPos + neckDir * (neckLen * 0.45f);
    const Vec3 neckBPos = withersPos + neckDir * neckLen;
    neckA = s.addBone("neck_01", withers, neckAPos);
    neckB = s.addBone("neck_02", neckA,   neckBPos);

    const Vec3 headDir = normalize(Vec3(0, p.headRise, 1.0f));
    const float headLen = p.headLength * k;
    head = s.addBone("head",     neckB, neckBPos + headDir * (headLen * 0.30f));
    nose = s.addBone("head_end", head,  neckBPos + headDir * headLen);

    const Vec3 headPos = s.bindWorldPos[head];
    const float earLen = p.earLength * k;
    for (int i = 0; i < 2; ++i) {
        float sx = (i == 0) ? -1.0f : 1.0f;
        ear[i] = s.addBone(i == 0 ? "ear_l" : "ear_r", head,
                           headPos + Vec3(sx * (w * 0.45f + earLen * p.earSpread),
                                          earLen, -headLen * 0.12f));
    }

    // Tail: four bones down one line, so the spring chain in the gait has
    // something to lag through. The droop grows towards the tip - the rise in
    // the table is the carriage of the BASE.
    const Vec3 pelvisPos = s.bindWorldPos[pelvis];
    const Vec3 tailDir = normalize(Vec3(0, p.tailRise, -1.0f));
    const float tailLen = p.tailLength * k;
    const char* tailName[4] = { "tail_01", "tail_02", "tail_03", "tail_04" };
    int parent = pelvis;
    for (int i = 0; i < 4; ++i) {
        float t = (float)(i + 1) / 4.0f;
        Vec3 dir = normalize(tailDir - Vec3(0, p.tailRise * t * 0.9f, 0));
        tail[i] = s.addBone(tailName[i], parent, pelvisPos + dir * (tailLen * t));
        parent = tail[i];
    }

    const char* sideL[2] = { "_l", "_r" };
    const float stance = p.stanceHalfWidth * k;
    const float pawY   = h * p.pawYF;

    // Fold one leg out of three segments and a set of angles. The lengths come
    // out of the fold: given the drop from the joint to the paw, a segment at
    // angle a only contributes cos(a) of its length downwards, so the whole
    // leg is longer than the drop by exactly as much as it is bent.
    struct Seg { float len; float dy; float dz; };
    auto foldLeg = [](float drop, const float seg[3], const float ang[3],
                      const int zsign[3], Seg out[3]) {
        float fall = 0.0f;
        for (int i = 0; i < 3; ++i) fall += seg[i] * std::cos(ang[i]);
        float total = drop / std::max(fall, 0.05f);
        for (int i = 0; i < 3; ++i) {
            out[i].len = total * seg[i];
            out[i].dy  = -out[i].len * std::cos(ang[i]);
            out[i].dz  = (float)zsign[i] * out[i].len * std::sin(ang[i]);
        }
        return total;
    };
    // Elbow back, wrist forward; stifle forward, hock back. The two knees of a
    // quadruped point opposite ways and that is the silhouette.
    const int frontZ[3] = { -1, +1, -1 };
    const int hindZ[3]  = { +1, -1, +1 };
    Seg fseg[3], hseg[3];
    const float shoulderYw = h * p.shoulderYF;
    const float hipYw      = h * p.hipYF;
    frontReach = foldLeg(shoulderYw - pawY, p.frontSeg, p.frontAng, frontZ, fseg);
    hindReach  = foldLeg(hipYw - pawY,      p.hindSeg,  p.hindAng,  hindZ,  hseg);
    frontDrop  = shoulderYw - pawY;
    hindDrop   = hipYw - pawY;

    // ---- front limb ----
    for (int i = 0; i < 2; ++i) {
        float sx = (i == 0) ? -1.0f : 1.0f;
        std::string sn = sideL[i];
        if (p.winged) {
            // A wing: the same four joints, opened out along X instead of
            // hanging down Y. The hand bone carries the primaries, which is
            // where most of the span lives.
            const float span  = p.wingSpan * k * 0.5f;
            const float chord = p.wingChord * k;
            scapula[i]  = s.addBone(("wing_root" + sn).c_str(), withers,
                                    Vec3(sx * w * 0.55f, backY + chord * 0.10f, L * 0.30f));
            upperarm[i] = s.addBone(("wing_arm" + sn).c_str(), scapula[i],
                                    Vec3(sx * span * 0.30f, backY + chord * 0.06f, L * 0.24f));
            forearm[i]  = s.addBone(("wing_fore" + sn).c_str(), upperarm[i],
                                    Vec3(sx * span * 0.62f, backY + chord * 0.02f, L * 0.12f));
            fcannon[i]  = s.addBone(("wing_hand" + sn).c_str(), forearm[i],
                                    Vec3(sx * span, backY, -L * 0.06f));
            fpaw[i] = ftoe[i] = -1;
        } else {
            const float sz = L * p.shoulderZF;
            Vec3 j0(sx * stance, shoulderYw, sz);
            Vec3 j1 = j0 + Vec3(0, fseg[0].dy, fseg[0].dz);
            Vec3 j2 = j1 + Vec3(0, fseg[1].dy, fseg[1].dz);
            Vec3 j3 = j2 + Vec3(0, fseg[2].dy, fseg[2].dz);
            scapula[i]  = s.addBone(("scapula" + sn).c_str(), withers,
                                    Vec3(sx * w * 0.60f, h * 0.94f, sz - L * 0.04f));
            upperarm[i] = s.addBone(("humerus" + sn).c_str(), scapula[i], j0);
            forearm[i]  = s.addBone(("radius" + sn).c_str(), upperarm[i], j1);
            fcannon[i]  = s.addBone(("fcannon" + sn).c_str(), forearm[i], j2);
            fpaw[i]     = s.addBone(("fpaw" + sn).c_str(), fcannon[i], j3);
            ftoe[i]     = s.addBone(("ftoe" + sn).c_str(), fpaw[i],
                                    Vec3(sx * stance, 0.004f * k, j3.z + p.footLength * k));
            if (i == 0) frontPawZ = j3.z;
        }
    }

    // ---- hind limb ----
    for (int i = 0; i < 2; ++i) {
        float sx = (i == 0) ? -1.0f : 1.0f;
        std::string sn = sideL[i];
        const float hz = L * p.hipZF;
        Vec3 j0(sx * stance, hipYw, hz);
        Vec3 j1 = j0 + Vec3(0, hseg[0].dy, hseg[0].dz);
        Vec3 j2 = j1 + Vec3(0, hseg[1].dy, hseg[1].dz);
        Vec3 j3 = j2 + Vec3(0, hseg[2].dy, hseg[2].dz);
        femur[i]   = s.addBone(("femur" + sn).c_str(), pelvis, j0);
        tibia[i]   = s.addBone(("tibia" + sn).c_str(), femur[i], j1);
        hcannon[i] = s.addBone(("hcannon" + sn).c_str(), tibia[i], j2);
        hpaw[i]    = s.addBone(("hpaw" + sn).c_str(), hcannon[i], j3);
        htoe[i]    = s.addBone(("htoe" + sn).c_str(), hpaw[i],
                               Vec3(sx * stance, 0.004f * k, j3.z + p.footLength * k));
        if (i == 0) hindPawZ = j3.z;
    }

    // Attach sockets after the deform chain so an exported coat or a saddle
    // keeps the same skinning indices the procedural mesh already uses.
    auto sock = [&](const char* name, int parent, const Vec3& world) {
        return s.addBone(name, parent, world, true, false);
    };
    auto loc = [&](const char* name, int parent, const Vec3& world) {
        if (parent < 0) return -1;
        return s.addBone(name, parent, world, false, true);
    };
    const Vec3 loinPos    = s.bindWorldPos[loin];
    const Vec3 withersAt  = s.bindWorldPos[withers];
    const Vec3 chestPos   = s.bindWorldPos[chest];
    const Vec3 nosePos    = s.bindWorldPos[nose];
    sockSaddle  = sock("socket_saddle",  loin,    loinPos   + Vec3(0,  h * 0.10f,  0));
    sockRider   = sock("socket_rider",   loin,    loinPos   + Vec3(0,  h * 0.22f,  0));
    sockPack    = sock("socket_pack",    withers, withersAt + Vec3(0,  h * 0.08f, -L * 0.08f));
    sockHarness = sock("socket_harness", chest,   chestPos  + Vec3(0, -h * 0.04f,  L * 0.04f));
    sockMouth   = sock("socket_mouth",   head,    nosePos   + Vec3(0, -h * 0.02f,  0));

    // Contact plants, look and COM. Locator bones, after the deform chain -
    // a coat weighted to the original indices does not notice them.
    auto plantAt = [&](const char* name, int parent) {
        if (parent < 0) return -1;
        const Vec3 p = s.bindWorldPos[parent];
        return loc(name, parent, Vec3(p.x, 0.0f, p.z));
    };
    const char* plantName[4] = { "plant_fl", "plant_fr", "plant_hl", "plant_hr" };
    for (int leg = 0; leg < LegCount; ++leg) {
        int contact = -1;
        switch (leg) {
            case LegFL: contact = (ftoe[0] >= 0) ? ftoe[0] : fpaw[0]; break;
            case LegFR: contact = (ftoe[1] >= 0) ? ftoe[1] : fpaw[1]; break;
            case LegHL: contact = (htoe[0] >= 0) ? htoe[0] : hpaw[0]; break;
            default:    contact = (htoe[1] >= 0) ? htoe[1] : hpaw[1]; break;
        }
        sockPlant[leg] = plantAt(plantName[leg], contact);
    }
    const Vec3 headAt = s.bindWorldPos[head];
    sockLook = loc("look", head, lerp(headAt, nosePos, 0.45f));
    Vec3 comPos = (loinPos + chestPos) * 0.5f;
    comPos.y -= h * 0.12f;
    sockCom = loc("com", loin, comPos);
    if (p.winged) {
        sockWingtip[0] = loc("wingtip_l", fcannon[0], s.bindWorldPos[fcannon[0]]);
        sockWingtip[1] = loc("wingtip_r", fcannon[1], s.bindWorldPos[fcannon[1]]);
    }

    s.finalize();

    // Read the rig back out of itself: from here on the gait and the mesh ask
    // the bones how long they are instead of recomputing the table.
    if (!p.winged) {
        upperLen   = s.boneLength(forearm[0]);
        foreLen    = s.boneLength(fcannon[0]);
        fcannonLen = s.boneLength(fpaw[0]);
        fpawLen    = s.boneLength(ftoe[0]);
        shoulderY  = s.bindWorldPos[upperarm[0]].y;
        shoulderZ  = s.bindWorldPos[upperarm[0]].z;
        frontReach = upperLen + foreLen + fcannonLen;
    }
    femurLen   = s.boneLength(tibia[0]);
    tibiaLen   = s.boneLength(hcannon[0]);
    hcannonLen = s.boneLength(hpaw[0]);
    hpawLen    = s.boneLength(htoe[0]);
    hipY       = s.bindWorldPos[femur[0]].y;
    hipZ       = s.bindWorldPos[femur[0]].z;
    hindReach  = femurLen + tibiaLen + hcannonLen;
    withersY   = backY;
    if (p.winged) {
        shoulderY  = hipY;
        shoulderZ  = s.bindWorldPos[scapula[0]].z;
        frontPawZ  = hindPawZ;
        frontReach = hindReach;
        frontDrop  = hindDrop;
        upperLen = femurLen; foreLen = tibiaLen; fcannonLen = hcannonLen;
    }

    // How far a foot may travel fore and aft of its own joint before the leg
    // is straight. Pythagoras on the folded leg, with a margin so the IK never
    // works at full extension - that is where a knee pops.
    auto excursion = [](float reach, float drop) {
        float r = reach * 0.97f;
        return (r > drop) ? std::sqrt(r * r - drop * drop) : 0.02f;
    };
    frontExcursion = excursion(frontReach, frontDrop);
    hindExcursion  = excursion(hindReach, hindDrop);
}

int AnimalRig::pawBone(int leg) const {
    switch (leg) {
        case LegFL: return fpaw[0];
        case LegFR: return fpaw[1];
        case LegHL: return hpaw[0];
        default:    return hpaw[1];
    }
}

int AnimalRig::limbRoot(int leg) const {
    switch (leg) {
        case LegFL: return upperarm[0];
        case LegFR: return upperarm[1];
        case LegHL: return femur[0];
        default:    return femur[1];
    }
}

int AnimalRig::contactBone(int leg) const {
    switch (leg) {
        case LegFL: return (ftoe[0] >= 0) ? ftoe[0] : fpaw[0];
        case LegFR: return (ftoe[1] >= 0) ? ftoe[1] : fpaw[1];
        case LegHL: return (htoe[0] >= 0) ? htoe[0] : hpaw[0];
        default:    return (htoe[1] >= 0) ? htoe[1] : hpaw[1];
    }
}

} // namespace pm
