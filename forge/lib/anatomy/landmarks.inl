// landmarks.inl - where regions meet. Included by anatomy.h inside namespace anat.
// Joints come from the rig, so bones and animation cannot disagree. The rest are
// first values from general anatomical knowledge, fitted to a man of 1.79 m by the
// lead session on 2026-12-25: a region may correct a mark it owns (docs/anatomy/PLAN.md).
#include "trunk_form.inl"
inline void landmarks(Body& b) {
    const BodyPlan& p = b.rig.plan; const bool f = b.who.female;
    auto m = [&](const char* n, float x, float y, float z) { b.mark(n, Vec3(x,y,z)); };
    // joints
    const float elbow = p.shoulderY - p.upperArm, wrist = elbow - p.forearm;
    m("j_shoulder", p.shoulderX, p.shoulderY, 0); m("j_elbow", p.shoulderX, elbow, 0); m("j_wrist", p.shoulderX, wrist, 0);
    m("j_hip", p.hipX, p.hipY, 0); m("j_knee", p.hipX, p.kneeY, 0); m("j_ankle", p.hipX, p.ankleY, 0); m("j_ball", p.hipX, p.ballY, p.ballZ);
    m("j_neck", 0, p.neckY, 0); m("j_head", 0, p.headY, 0); m("j_chest", 0, p.chestY, 0); m("j_pelvis", 0, p.pelvisY, 0);
    // skull and neck (owner: skull)
    m("eye", .0315f, 1.690f, .0855f); m("vertex", 0, 1.805f, 0); m("inion", 0, 1.672f, -.092f); m("mastoid", .055f, 1.645f, -.018f);
    m("jaw_angle", f ? .047f : .052f, 1.612f, .010f); m("chin", 0, f ? 1.580f : 1.574f, .092f); m("zygoma", f ? .062f : .066f, 1.665f, .055f);
    m("hyoid", 0, 1.548f, .042f); m("larynx", 0, 1.525f, f ? .044f : .052f);
    // trunk (owner: trunk)
    m("c7", 0, 1.518f, -.062f); m("sternal_notch", 0, 1.458f, .048f); m("sc_joint", .022f, 1.463f, .043f); m("xiphoid", 0, 1.272f, .092f);
    m("rib_low", f ? .100f : .110f, 1.140f, .052f); m("l4", 0, 1.078f, -.062f); m("sacrum", 0, 1.035f, -.070f); m("coccyx", 0, .920f, -.054f);
    m("iliac_crest", f ? .143f : .140f, f ? 1.054f : 1.062f, -.008f); m("asis", f ? .126f : .122f, f ? 1.002f : 1.008f, .058f); m("psis", f ? .046f : .043f, 1.022f, -.082f);
    m("pubis", f ? .025f : .022f, .915f, .056f); m("ischium", f ? .066f : .058f, .865f, -.042f);
    m("aiis", f ? .105f : .103f, .974f, .037f); m("symphysis", 0, .908f, .058f); m("xiphoid_joint", 0, 1.296f, .086f); m("navel", 0, 1.075f, .100f);
    { const TrunkForm t(b.who); for (const char* n : { "sternal_notch", "sc_joint", "xiphoid", "xiphoid_joint", "rib_low", "navel" }) { Vec3& q = b.marks[n]; q = t.cageMark(q); }
      b.marks["rib_low"].y += .11f*(1 - t.slope); for (const char* n : { "iliac_crest", "asis", "psis" }) { Vec3& q = b.marks[n]; q = t.wing(q); } }
    // shoulder girdle and arm (owner: arm)
    m("acromion", f ? .180f : .190f, 1.484f, -.008f); m("coracoid", .143f, 1.456f, .032f); m("scapula_low", .095f, 1.305f, -.096f); m("scapula_top", .072f, 1.450f, -.080f); m("scapula_spine", .080f, 1.425f, -.092f);
    m("deltoid_tuberosity", .188f, 1.325f, .004f); m("humerus_lat", .205f, elbow+.006f, 0); m("humerus_med", .143f, elbow+.006f, -.004f); m("olecranon", .173f, elbow+.008f, -.026f);
    m("radial_styloid", .177f, wrist+.004f, .025f); m("ulnar_styloid", .173f, wrist+.006f, -.025f);
    // leg (owner: leg)
    m("trochanter", f ? .158f : .153f, .932f, -.014f); m("femur_lat", .136f, .512f, -.002f); m("femur_med", .054f, .512f, -.002f); m("patella", .095f, .518f, .046f);
    m("tibial_tuberosity", .095f, .455f, .036f); m("fibula_head", .131f, .468f, -.016f); m("malleolus_lat", .127f, .080f, -.010f); m("malleolus_med", .062f, .092f, .004f); m("heel", .095f, .032f, -.052f);
}
