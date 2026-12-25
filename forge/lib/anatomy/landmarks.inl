// landmarks.inl - where regions meet. Included by anatomy.h inside namespace anat.
// Joints come from the rig, so bones and animation cannot disagree. The rest are
// first values from general anatomical knowledge, fitted to a man of 1.79 m by the
// lead session on 2026-12-25: a region may correct a mark it owns (docs/anatomy/PLAN.md).
// Skin points of the face (owner: face). Each hangs on a mark of the skull, so it goes where that person's bones go.
// The second point is where that bone lies in the typical person; it serves only while the skull has not set the mark.
// What Who::v says about nose, mouth and ears comes on top in face::soft, which moves the marks once more.
inline void faceMarks(Body& b) {
    const bool f = b.who.female; auto on = [&](const char* bone, const Vec3& man, const Vec3& woman) { return b.marks.count(bone) ? b.at(bone) : f ? woman : man; }; auto V = [](float x, float y, float z) { return Vec3(x,y,z); };
    const Vec3 spine = on("nose_spine", V(0,1.6490f,.0965f), V(0,1.6504f,.0955f)), side = on("nose_side", V(.0127f,1.6580f,.0900f), V(.0120f,1.6589f,.0891f)), front = on("bite_front", V(0,1.6190f,.0970f), V(0,1.6228f,.0960f)), canine = on("bite_canine", V(.0190f,1.6190f,.0880f), V(.0180f,1.6228f,.0871f));
    b.mark("nose_root", on("nasion", V(0,1.6990f,.0975f), V(0,1.6980f,.0955f)) + V(0, f ? -.001f : -.002f, .007f));
    b.mark("subnasale", spine + (f ? V(0,-.0059f,.0105f) : V(0,-.0060f,.0110f))); b.mark("pronasale", spine + (f ? V(0,.0011f,.0290f) : V(0,.0015f,.0310f)));
    b.mark("alare", V(side.x*(f ? 1.317f : 1.402f), side.y - .0095f, side.z + (f ? .0139f : .0145f)));
    b.mark("stomion", front + (f ? V(0,-.0003f,.0085f) : V(0,.0020f,.0085f))); b.mark("cheilion", canine + (f ? V(.0058f,-.0008f,.0049f) : V(.0065f,.0013f,.0045f)));
    b.mark("tragion", on("ear_canal", V(.0620f,1.6720f,-.0060f), V(.0586f,1.6720f,-.0059f)) + V(.0104f,-.0040f,.0070f));
}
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
    faceMarks(b);                                        // skin points of the face (owner: face), hung on the bones above
    // trunk (owner: trunk)
    m("c7", 0, 1.518f, -.062f); m("sternal_notch", 0, 1.458f, .048f); m("sc_joint", .022f, 1.463f, .043f); m("xiphoid", 0, 1.272f, .092f);
    m("rib_low", f ? .112f : .125f, 1.135f, .030f); m("l4", 0, 1.062f, -.058f); m("sacrum", 0, 1.035f, -.070f); m("coccyx", 0, .925f, -.062f);
    m("iliac_crest", f ? .142f : .140f, 1.062f, -.008f); m("asis", f ? .124f : .122f, 1.008f, .058f); m("psis", .043f, 1.022f, -.082f);
    m("pubis", .022f, .915f, .056f); m("ischium", f ? .064f : .058f, .865f, -.042f);
    // shoulder girdle and arm (owner: arm)
    m("acromion", f ? .180f : .190f, 1.484f, -.008f); m("coracoid", .143f, 1.456f, .032f); m("scapula_low", .095f, 1.305f, -.096f); m("scapula_top", .072f, 1.450f, -.080f); m("scapula_spine", .080f, 1.425f, -.092f);
    m("deltoid_tuberosity", .188f, 1.325f, .004f); m("humerus_lat", .205f, elbow+.006f, 0); m("humerus_med", .143f, elbow+.006f, -.004f); m("olecranon", .173f, elbow+.008f, -.026f);
    m("radial_styloid", .177f, wrist+.004f, .025f); m("ulnar_styloid", .173f, wrist+.006f, -.025f);
    // leg (owner: leg)
    m("trochanter", f ? .158f : .153f, .932f, -.014f); m("femur_lat", .136f, .512f, -.002f); m("femur_med", .054f, .512f, -.002f); m("patella", .095f, .518f, .046f);
    m("tibial_tuberosity", .095f, .455f, .036f); m("fibula_head", .131f, .468f, -.016f); m("malleolus_lat", .127f, .080f, -.010f); m("malleolus_med", .062f, .092f, .004f); m("heel", .095f, .032f, -.052f);
}
