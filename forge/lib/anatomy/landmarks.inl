// landmarks.inl - where regions meet. Included by anatomy.h inside namespace anat.
// Joints come from the rig, so bones and animation cannot disagree. The rest are
// first values from general anatomical knowledge, fitted to a man of 1.79 m by the
// lead session on 2026-12-25: a region may correct a mark it owns (docs/anatomy/PLAN.md).
// Heavy or slender arm bones and broad or narrow hands: Who::v, or 0 while this branch has no such numbers (arm.md).
template <class W> auto armHeavy(const W& w, int) -> decltype(float(w.v.boneThick)) { return clampf(w.v.boneThick, -2.5f, 2.5f); }
template <class W> float armHeavy(const W&, long) { return 0; }
template <class W> auto armHands(const W& w, int) -> decltype(float(w.v.hands)) { return clampf(w.v.hands, -2.5f, 2.5f); }
template <class W> float armHands(const W&, long) { return 0; }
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
    m("rib_low", f ? .112f : .125f, 1.135f, .030f); m("l4", 0, 1.062f, -.058f); m("sacrum", 0, 1.035f, -.070f); m("coccyx", 0, .925f, -.062f);
    m("iliac_crest", f ? .142f : .140f, 1.062f, -.008f); m("asis", f ? .124f : .122f, 1.008f, .058f); m("psis", .043f, 1.022f, -.082f);
    m("pubis", .022f, .915f, .056f); m("ischium", f ? .064f : .058f, .865f, -.042f);
    // shoulder girdle and arm (owner: arm)
    m("acromion", f ? .180f : .190f, 1.484f, -.008f); m("coracoid", .143f, 1.456f, .032f); m("scapula_low", .095f, 1.305f, -.096f); m("scapula_top", .072f, 1.450f, -.080f); m("scapula_spine", .080f, 1.425f, -.092f);
    m("ac_joint", f ? .162f : .168f, 1.489f, .004f); m("deltoid_tuberosity", f ? .186f : .188f, 1.325f, .004f); m("humerus_lat", f ? .201f : .205f, elbow+.006f, 0); m("humerus_med", f ? .147f : .143f, elbow+.006f, -.004f); m("olecranon", .168f, elbow+.008f, f ? -.023f : -.026f);
    m("radial_styloid", .177f, wrist-.004f, f ? .0205f : .0235f); m("ulnar_styloid", .172f, wrist+.004f, f ? -.0205f : -.0235f);
    { const float k = 1 + .045f*armHeavy(b.who, 0); for (const char* n : { "deltoid_tuberosity", "humerus_lat", "humerus_med", "olecranon", "radial_styloid", "ulnar_styloid" }) { Vec3& q = b.marks[n]; q.x = p.shoulderX + (q.x - p.shoulderX)*k; q.z *= k; } }
    // leg (owner: leg)
    m("trochanter", f ? .158f : .153f, .932f, -.014f); m("femur_lat", .136f, .512f, -.002f); m("femur_med", .054f, .512f, -.002f); m("patella", .095f, .518f, .046f);
    m("tibial_tuberosity", .095f, .455f, .036f); m("fibula_head", .131f, .468f, -.016f); m("malleolus_lat", .127f, .080f, -.010f); m("malleolus_med", .062f, .092f, .004f); m("heel", .095f, .032f, -.052f);
}
