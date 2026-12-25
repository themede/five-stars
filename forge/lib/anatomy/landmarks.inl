// landmarks.inl - where regions meet. Included by anatomy.h inside namespace anat.
// Joints come from the rig, so bones and animation cannot disagree. The rest are
// first values from general anatomical knowledge, fitted to a man of 1.79 m by the
// lead session on 2026-12-25: a region may correct a mark it owns (docs/anatomy/PLAN.md).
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
    m("deltoid_tuberosity", .188f, 1.325f, .004f); m("humerus_lat", .205f, elbow+.006f, 0); m("humerus_med", .143f, elbow+.006f, -.004f); m("olecranon", .173f, elbow+.008f, -.026f);
    m("radial_styloid", .177f, wrist+.004f, .025f); m("ulnar_styloid", .173f, wrist+.006f, -.025f);
    // leg (owner: leg; docs/anatomy/leg.md says what changed). Marks lie on the surface of the bone, `patella` in the middle of it.
    const float bt = vary(1, .05f, b.who.v.boneThick);                    // thick or slender bones; the middle of the joint stays
    m("trochanter", .095f + (f ? .063f : .058f)*(.4f + .6f*bt), .932f, -.014f); m("femur_lat", .095f + (f ? .037f : .041f)*bt, .512f, -.002f); m("femur_med", .095f - (f ? .037f : .041f)*bt, .512f, -.002f); m("patella", .095f, .518f, .046f);
    m("tibial_tuberosity", .095f, .452f, -.002f + .036f*bt); m("fibula_head", .095f + (f ? .032f : .036f)*bt, .468f, -.016f); m("malleolus_lat", .095f + (f ? .0302f : .0325f)*bt, .080f, -.010f); m("malleolus_med", .095f - (f ? .0307f : .033f)*bt, .092f, .004f); m("heel", .095f, .032f, -.054f);
    m("trochanter_minor", .110f, .872f, -.021f); m("gluteal_tuberosity", .095f + (f ? .047f : .043f)*(.6f + .4f*bt), .842f, -.011f); m("gerdy", .095f + (f ? .022f : .025f)*bt, .463f, .018f); m("pes_anserinus", .095f - .020f*bt, .444f, .013f);
}
