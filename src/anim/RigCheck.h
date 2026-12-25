// =============================================================================
//  RigCheck.h - is this rig a person, and if not, what exactly is wrong?
//
//  A pure function over a finished HumanRig: nothing is drawn, posed or
//  remembered. Header only, so a test that builds rigs includes it and adds
//  nothing to its cl line:
//
//      #include "../src/anim/RigCheck.h"
//      const RigReport r = checkRig(rig);
//      check(r.ok(), r.text().c_str(), (double)r.faults.size());
//
//  What is looked at, in this order:
//      List        26 deform bones, then sockets and locators, by name and parent
//      Number      every place is a finite number
//      Bind        offsets, inverse bind and cached lengths agree with the places
//      Length      no bone shorter than a bone can be
//      Order       floor < ball < ankle < knee < hip < spine < neck < head < eyes < crown,
//                  shoulder over elbow over wrist over fingertips
//      Mirror      left is right with x turned round
//      Floor       the soles' contact is at y = 0, under the foot
//      Crown       head_end is at the stature
//      Flesh       a zone is stretched along its bone as far as the bone is long
//      OffBody     a socket or a locator is not where it is on the reference body
//      Shape       it all holds together, but no person is built like that
//
//  Tolerances are shares of the body, not metres: 1 cm is nothing on an adult
//  and a finger's width on a child.
// =============================================================================
#pragma once
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>
#include "Skeleton.h"

namespace pm {

enum class RigFaultKind { List, Number, Bind, Length, Order, Mirror, Floor, Crown, Flesh, OffBody, Shape };

inline const char* rigFaultName(RigFaultKind k) {
    static const char* const n[] = { "list", "number", "bind", "length", "order", "mirror",
                                     "floor", "crown", "flesh", "off body", "shape" };
    return n[(int)k];
}

struct RigFault {
    RigFaultKind kind;
    int         bone;              // the bone or marker it was found on, -1 = the rig
    float       got, want;         // metres, or the ratio the text names
    std::string what;
};

struct RigReport {
    std::vector<RigFault> faults;
    bool ok() const { return faults.empty(); }
    bool has(RigFaultKind k) const {
        for (const RigFault& f : faults) if (f.kind == k) return true;
        return false;
    }
    // One line per fault; "sound" when there is none.
    std::string text() const {
        if (ok()) return "sound";
        std::string s;
        for (const RigFault& f : faults) {
            char b[64];
            std::snprintf(b, sizeof(b), " (%.4f, wanted %.4f)", f.got, f.want);
            if (!s.empty()) s += "; ";
            s += std::string(rigFaultName(f.kind)) + ": " + f.what + b;
        }
        return s;
    }
};

inline RigReport checkRig(const HumanRig& r) {
    RigReport out;
    const Skeleton& s = r.skel;
    const auto fault = [&](RigFaultKind k, int bone, const std::string& what, float got, float want) {
        out.faults.push_back({ k, bone, got, want, what });
    };
    const auto name = [&](int b) { return std::string(humanBone(b).name); };

    // ---- the list ----
    if (s.count() != kHumanBoneCount || s.skinCount() != kHumanSkinBoneCount ||
        (int)s.bindWorldPos.size() != kHumanBoneCount || (int)s.invBind.size() != kHumanBoneCount) {
        fault(RigFaultKind::List, -1, "number of bones", (float)s.count(), (float)kHumanBoneCount);
        return out;                                     // nothing below can be asked
    }
    for (int i = 0; i < kHumanBoneCount; ++i) {
        const HumanBone& h = humanBone(i);
        const Bone& b = s.bones[(size_t)i];
        if (b.name != h.name || b.parent != h.parent || b.socket != h.socket || b.locator != h.locator)
            fault(RigFaultKind::List, i, "row " + std::to_string(i) + " is " + b.name + ", not " + h.name, 0, 0);
    }
    if (!out.ok()) return out;

    const std::vector<Vec3>& at = s.bindWorldPos;
    const auto P = [&](int b) -> const Vec3& { return at[(size_t)b]; };
    const float H = r.height;
    const float k = H / kRefHeight;

    // ---- numbers ----
    for (int i = 0; i < kHumanBoneCount; ++i)
        if (!(std::fabs(P(i).x) + std::fabs(P(i).y) + std::fabs(P(i).z) < 10.0f))
            fault(RigFaultKind::Number, i, name(i) + " is nowhere", P(i).y, 0);
    if (!(H > 0.3f && H < 3.0f)) fault(RigFaultKind::Number, r.headEnd, "stature", H, kRefHeight);
    if (!out.ok()) return out;

    // ---- the parts of the rig that repeat the places ----
    for (int i = 0; i < kHumanBoneCount; ++i) {
        const int par = s.bones[(size_t)i].parent;
        const Vec3 off = par >= 0 ? P(i) - P(par) : P(i);
        const float e = length(off - s.bones[(size_t)i].bindLocalPos);
        if (e > 1.0e-5f) fault(RigFaultKind::Bind, i, name(i) + " offset from its parent", e, 0);
        const float m = length(transformPoint(s.invBind[(size_t)i], P(i)));
        if (m > 1.0e-5f) fault(RigFaultKind::Bind, i, name(i) + " inverse bind", m, 0);
    }
    {
        const struct { float got, want; const char* what; } len[] = {
            { r.thighLen, length(P(r.calf[0]) - P(r.thigh[0])), "thighLen" },
            { r.calfLen, length(P(r.foot[0]) - P(r.calf[0])), "calfLen" },
            { r.legReach, r.thighLen + r.calfLen, "legReach" },
            { r.hipHeight, P(r.thigh[0]).y, "hipHeight" },
            { r.ankleHeight, P(r.foot[0]).y, "ankleHeight" },
            { r.hipHalfWidth, std::fabs(P(r.thigh[0]).x), "hipHalfWidth" },
            { r.upperArmLen, length(P(r.lowerarm[0]) - P(r.upperarm[0])), "upperArmLen" },
            { r.forearmLen, length(P(r.hand[0]) - P(r.lowerarm[0])), "forearmLen" },
            { r.armReach, r.upperArmLen + r.forearmLen, "armReach" },
            { r.plan.height, H, "plan.height" },
            { r.scale, k, "scale" },
            { r.legScale, r.legReach / 0.84f, "legScale" },
            { r.armScale, r.armReach / 0.53f, "armScale" },
        };
        for (const auto& l : len)
            if (std::fabs(l.got - l.want) > 1.0e-5f) fault(RigFaultKind::Bind, -1, l.what, l.got, l.want);
        if (r.version == 0) fault(RigFaultKind::Bind, -1, "version", 0, 1);
    }

    // ---- lengths: none may be under a third of its share on the reference ----
    for (int i = r.spine1; i < kHumanSkinBoneCount; ++i) {
        const HumanBone& a = humanBone(i), &p = humanBone(a.parent);
        const float ref = length(Vec3(a.x - p.x, a.y - p.y, a.z - p.z));
        const float got = s.boneLength(i);
        if (got < 0.33f * ref * k) fault(RigFaultKind::Length, i, name(i) + " bone", got, ref * k);
    }

    // ---- order ----
    const auto over = [&](int hi, int lo) {
        if (P(hi).y <= P(lo).y)
            fault(RigFaultKind::Order, hi, name(hi) + " is not over " + name(lo), P(hi).y, P(lo).y);
    };
    const int column[] = { r.toe[0], r.foot[0], r.calf[0], r.thigh[0], r.pelvis, r.spine1, r.spine2,
                           r.chest, r.neck, r.head, r.sockEye[0], r.headEnd };
    for (int i = 1; i < (int)(sizeof(column) / sizeof(column[0])); ++i) over(column[i], column[i - 1]);
    if (P(r.toe[0]).y <= 0.0f) fault(RigFaultKind::Order, r.toe[0], "ball of the foot is not over the floor", P(r.toe[0]).y, 0);
    over(r.upperarm[0], r.lowerarm[0]); over(r.lowerarm[0], r.hand[0]); over(r.hand[0], r.handEnd[0]);
    over(r.neck, r.upperarm[0]); over(r.upperarm[0], r.spine2);
    over(r.sockHat, r.sockEye[0]); over(r.headEnd, r.sockHat);
    if (P(r.toe[1]).z <= P(r.foot[1]).z) fault(RigFaultKind::Order, r.toe[1], "toes do not point ahead", P(r.toe[1]).z, 0);
    if (P(r.upperarm[1]).x <= P(r.clav[1]).x)
        fault(RigFaultKind::Order, r.upperarm[1], "shoulder is inside the collar bone", P(r.upperarm[1]).x, P(r.clav[1]).x);

    // ---- left and right ----
    for (int i = 0; i < kHumanBoneCount; ++i) {
        const std::string n = name(i);
        if (n.size() < 3 || n.compare(n.size() - 2, 2, "_l") != 0) {
            const bool right = n.size() > 2 && n.compare(n.size() - 2, 2, "_r") == 0;
            if (!right && i != r.sockSling && P(i).x != 0.0f)
                fault(RigFaultKind::Mirror, i, n + " is off the midline", P(i).x, 0);
            continue;
        }
        const int j = s.find((n.substr(0, n.size() - 1) + "r").c_str());
        const Vec3 d = j < 0 ? Vec3(9.0f) : Vec3(P(i).x + P(j).x, P(i).y - P(j).y, P(i).z - P(j).z);
        if (length(d) > 1.0e-6f) fault(RigFaultKind::Mirror, i, n + " against its right one", length(d), 0);
        if (P(i).x >= 0.0f) fault(RigFaultKind::Mirror, i, n + " is not on the left (-X)", P(i).x, 0);
    }

    // ---- the floor and the crown ----
    for (int i = 0; i < 2; ++i) {
        const Vec3& c = P(r.locPlant[i]);
        if (std::fabs(c.y) > 1.0e-4f) fault(RigFaultKind::Floor, r.locPlant[i], name(r.locPlant[i]) + " height", c.y, 0);
        if (std::fabs(c.x - P(r.foot[i]).x) > 0.01f * k || c.z < P(r.foot[i]).z || c.z > P(r.toe[i]).z)
            fault(RigFaultKind::Floor, r.locPlant[i], name(r.locPlant[i]) + " is not under the foot", c.z, 0.4f * P(r.toe[i]).z);
    }
    if (length(P(r.root)) > 1.0e-6f) fault(RigFaultKind::Floor, r.root, "root is not at the origin", length(P(r.root)), 0);
    if (std::fabs(P(r.headEnd).y - H) > 1.0e-4f) fault(RigFaultKind::Crown, r.headEnd, "crown against the stature", P(r.headEnd).y, H);

    // ---- the flesh follows the bones, or two zones of the mesh part ----
    {
        const auto span = [&](BodyZone z, int a, int b, bool deep) {
            const HumanBone& ra = humanBone(a), &rb = humanBone(b);
            const float ref = deep ? std::fabs(rb.z - ra.z) : std::fabs(rb.y - ra.y);
            const float got = deep ? std::fabs(P(b).z - P(a).z) : std::fabs(P(b).y - P(a).y);
            const float want = got / ref, f = deep ? r.plan.at(z).z : r.plan.at(z).y;
            if (std::fabs(f - want) > 0.03f * want)
                fault(RigFaultKind::Flesh, a, "stretch along " + name(a), f, want);
        };
        span(BodyZone::Pelvis, r.pelvis, r.spine1, false);
        span(BodyZone::Belly, r.spine1, r.spine2, false);
        span(BodyZone::Waist, r.spine2, r.chest, false);
        span(BodyZone::Chest, r.chest, r.neck, false);
        span(BodyZone::Neck, r.neck, r.head, false);
        span(BodyZone::Head, r.head, r.headEnd, false);
        span(BodyZone::UpperArm, r.upperarm[0], r.lowerarm[0], false);
        span(BodyZone::Forearm, r.lowerarm[0], r.hand[0], false);
        span(BodyZone::Thigh, r.thigh[0], r.calf[0], false);
        span(BodyZone::Shin, r.calf[0], r.foot[0], false);
        span(BodyZone::Foot, r.foot[0], r.toe[0], true);
        // hand_end is a mark at the knuckles and goes with the hand that is drawn.
        const float knuckles = (humanBone(r.hand[0]).y - humanBone(r.handEnd[0]).y) * r.handScale;
        if (std::fabs(P(r.hand[0]).y - P(r.handEnd[0]).y - knuckles) > 1.0e-4f)
            fault(RigFaultKind::Flesh, r.handEnd[0], "knuckles against the size of the hand", P(r.hand[0]).y - P(r.handEnd[0]).y, knuckles);
        if (r.plan.hand < knuckles - 1.0e-4f)
            fault(RigFaultKind::Flesh, r.hand[0], "fingertips short of the knuckles", r.plan.hand, knuckles);
        if (std::fabs(r.headScale - r.plan.headSize) > 1.0e-4f)
            fault(RigFaultKind::Flesh, r.head, "headScale against plan.headSize", r.headScale, r.plan.headSize);
        for (int z = 0; z < kBodyZoneCount; ++z) {
            const Vec3& f = r.plan.flesh[z];
            const float lo = std::min(f.x, std::min(f.y, f.z)), hi = std::max(f.x, std::max(f.y, f.z));
            if (!(lo > 0.15f && hi < 2.5f)) fault(RigFaultKind::Flesh, -1, "zone " + std::to_string(z) + " stretch", lo, k);
        }
    }

    // ---- markers: undo the stretch of the flesh and see where on the
    //      reference body each one is. Two centimetres is the width of the thing
    //      it marks. The ones that are not on the skin are asked for below. ----
    for (int i = kHumanSkinBoneCount; i < kHumanBoneCount; ++i) {
        if (i == r.locCom || i == r.locLook || i == r.locSit || i == r.locPoleKnee[0] || i == r.locPoleKnee[1] ||
            i == r.locPoleElbow[0] || i == r.locPoleElbow[1]) continue;
        // A holster hangs on the thigh, whatever the hips above it do.
        const bool holster = i == r.sockHolster[0] || i == r.sockHolster[1];
        const HumanBone& h = humanBone(i);
        const int on = holster ? r.thigh[i == r.sockHolster[1]] : h.parent;
        const HumanBone& p = humanBone(on);
        const Vec3& f = r.plan.at(zoneOfBone(on));
        const Vec3 off = P(i) - P(on);
        Vec3 back(p.x + off.x / f.x, p.y + off.y / f.y, p.z + off.z / f.z);
        if (h.parent == r.hand[0] || h.parent == r.hand[1]) back.y = p.y + off.y / r.handScale;
        // The skin of a hip starts at the middle of the hips.
        if (holster) back.x = P(i).x / r.plan.at(BodyZone::Pelvis).x;
        // Over a collarbone the skin is the chest's, and rises with it.
        if (h.parent == r.clav[0] || h.parent == r.clav[1]) {
            const float ribs = humanBone(r.neck).y - humanBone(r.chest).y;
            back.y = humanBone(r.chest).y + (P(i).y - P(r.chest).y) * ribs / std::max(P(r.neck).y - P(r.chest).y, 1.0e-3f);
        }
        if (h.parent == r.head) {
            // A child's eyes are lower in the head, and what is on a face or on
            // a crown goes by the eye line and not by the head as a whole.
            const float eye = r.plan.eyeY, eyeRef = humanBone(r.sockEye[1]).y, up = P(i).y - eye;
            const float top = P(r.head).y + kSkullTop * r.plan.headSize;
            back.y = eyeRef + (up > 0.0f ? up * (p.y + kSkullTop - eyeRef) / std::max(top - eye, 1.0e-3f)
                                         : up * (eyeRef - p.y) / std::max(eye - P(r.head).y, 1.0e-3f));
        }
        const float e = length(back - Vec3(h.x, h.y, h.z));
        if (e > 0.020f) fault(RigFaultKind::OffBody, i, name(i) + " has slid along the reference body", e, 0);
    }
    if (std::fabs(P(r.sockEye[1]).y - r.plan.eyeY) > 1.0e-4f)
        fault(RigFaultKind::OffBody, r.sockEye[1], "eyes against plan.eyeY", P(r.sockEye[1]).y, r.plan.eyeY);
    if (std::fabs(P(r.locLook).y - r.plan.eyeY) > 1.0e-4f || P(r.locLook).z < P(r.sockFace).z)
        fault(RigFaultKind::OffBody, r.locLook, "look is not ahead of the eyes", P(r.locLook).y, r.plan.eyeY);
    // Long legs under a short trunk have it a little under the hip joints.
    if (P(r.locCom).y < P(r.thigh[0]).y - 0.04f * H || P(r.locCom).y > P(r.spine2).y)
        fault(RigFaultKind::OffBody, r.locCom, "centre of mass is not in the belly", P(r.locCom).y, 0.55f * H);
    if (P(r.locSit).y >= P(r.thigh[0]).y || P(r.locSit).z >= 0.0f)
        fault(RigFaultKind::OffBody, r.locSit, "seat is not under and behind the hips", P(r.locSit).y, P(r.thigh[0]).y);
    if (P(r.locPoleKnee[0]).y != P(r.calf[0]).y || P(r.locPoleKnee[0]).z < 0.3f * r.thighLen)
        fault(RigFaultKind::OffBody, r.locPoleKnee[0], "knee pole is not ahead of the knee", P(r.locPoleKnee[0]).z, 0.5f * r.thighLen);
    if (std::fabs(P(r.locPoleElbow[0]).y - P(r.lowerarm[0]).y) > 1.0e-5f || P(r.locPoleElbow[0]).z > -0.3f * r.upperArmLen)
        fault(RigFaultKind::OffBody, r.locPoleElbow[0], "elbow pole is not behind the elbow", P(r.locPoleElbow[0]).z, -0.6f * r.upperArmLen);

    // ---- a person: wide limits, past any living two year old or giant ----
    {
        const auto share = [&](float got, float lo, float hi, int bone, const char* what) {
            if (!(got >= lo && got <= hi)) fault(RigFaultKind::Shape, bone, what, got, got < lo ? lo : hi);
        };
        share(r.hipHeight / H, 0.38f, 0.60f, r.thigh[0], "hip height over stature");
        share((H - P(r.head).y) / H, 0.075f, 0.20f, r.head, "head over stature");
        share((r.armReach + r.plan.hand) / H, 0.30f, 0.48f, r.hand[0], "arm over stature");
        share(r.thighLen / r.calfLen, 0.80f, 1.35f, r.calf[0], "thigh over shin");
        share(r.upperArmLen / r.forearmLen, 0.90f, 1.45f, r.lowerarm[0], "upper arm over forearm");
        share(P(r.upperarm[1]).x / H, 0.075f, 0.130f, r.upperarm[1], "half shoulder width over stature");
        share(r.hipHalfWidth / H, 0.035f, 0.080f, r.thigh[1], "hip joint from the midline over stature");
        share(P(r.toe[0]).z / H, 0.055f, 0.105f, r.toe[0], "ankle to ball over stature");
        share((P(r.sockEye[0]).y - P(r.head).y) / (H - P(r.head).y), 0.12f, 0.60f, r.sockEye[0], "eyes, up the head bone");
        share((P(r.hand[0]).y - r.plan.hand) / P(r.calf[0]).y, 1.0f, 2.2f, r.handEnd[0], "fingertips over the knee");
    }
    return out;
}

} // namespace pm
