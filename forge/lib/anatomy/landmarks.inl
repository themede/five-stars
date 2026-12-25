// landmarks.inl - where regions meet. Included by anatomy.h inside namespace anat.
// Joints come from the rig, so bones and animation cannot disagree. The rest are
// first values from general anatomical knowledge, fitted to a man of 1.79 m by the
// lead session on 2026-12-25: a region may correct a mark it owns (docs/anatomy/PLAN.md).
#include "skull_frame.inl"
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
#include "trunk_form.inl"
// Heavy or slender arm bones, broad or narrow hands, in standard deviations (arm.md says how much one is).
constexpr float kArmSpread = .06f;
inline float armHeavy(const Who& w) { return clampf(w.v.boneThick, -2.5f, 2.5f); }
inline float armHands(const Who& w) { return clampf(w.v.hands, -2.5f, 2.5f); }
inline void landmarks(Body& b) {
    const BodyPlan& p = b.rig.plan; const bool f = b.who.female;
    auto m = [&](const char* n, float x, float y, float z) { b.mark(n, Vec3(x,y,z)); };
    // joints
    const float elbow = p.shoulderY - p.upperArm, wrist = elbow - p.forearm;
    m("j_shoulder", p.shoulderX, p.shoulderY, 0); m("j_elbow", p.shoulderX, elbow, 0); m("j_wrist", p.shoulderX, wrist, 0);
    m("j_hip", p.hipX, p.hipY, 0); m("j_knee", p.hipX, p.kneeY, 0); m("j_ankle", p.hipX, p.ankleY, 0); m("j_ball", p.hipX, p.ballY, p.ballZ);
    m("j_neck", 0, p.neckY, 0); m("j_head", 0, p.headY, 0); m("j_chest", 0, p.chestY, 0); m("j_pelvis", 0, p.pelvisY, 0);
    // skull and neck (owner: skull). Points of BONE unless said otherwise, in head millimetres (skull_frame.inl), man; h() takes them to the world.
    const HeadFrame hf(b.who), usual(f); auto h = [&](const char* n, float x, float y, float z) { b.mark(n, hf.toWorld(Vec3(x,y,z))); };
    b.mark("eye", hf.toWorld(usual.toHead(f ? Vec3(.0303f, 1.690f, .0850f) : Vec3(.0315f, 1.690f, .0855f))));      // centre of the eyeball
    h("vertex", 0,123,-8); h("inion", 0,3,-78); h("mastoid", 53.5f, f ? -25.f : -29.f, -15); h("ear_canal", 62,-1,-6); h("euryon", 70.5f,52,-22);
    h("glabella", 0,34,(f ? 98.f : 102) + hf.v.brow*(f ? .7f : 1.2f)); h("nasion", 0,26,f ? 96.5f : 97.5f); h("rhinion", 0,4,108);                // rhinion: lower end of the nasal bones
    h("orbit_top", 31,36,f ? 93.f : 94.5f); h("orbit_low", 31,-1,86); h("orbit_in", 11,20,89); h("orbit_out", 50.5f,15,79);  // the rim of the socket
    h("orbit_top_in", 16,33,95.5f); h("orbit_top_out", 45,30,86.5f); h("orbit_low_in", 17,4,89); h("orbit_low_out", 45,4,81.5f);
    h("nose_top", 5,7,104); h("nose_side", 12.7f,-15,90); h("nose_low", 8,-24,91); h("nose_spine", 0,-24,96.5f);        // the nose opening
    h("prosthion", 0,-45,95); h("infradentale", 0,-62,91);                                                          // edge of the bone between the middle teeth
    h("bite_front", 0,-54,97); h("bite_canine", 19,-54,88); h("bite_premolar", 25.5f,-54,74); h("bite_molar", 28.5f,-54,56); h("bite_back", 29.5f,-53,44);  // where upper and lower teeth meet
    h("chin_front", 0,f ? -84.f : -87.f,f ? 92.9f : 94.8f); h("chin", 0,f ? -93.f : -96.f,87); h("jaw_angle", f ? 47.5f : 51.f, f ? -53.5f : -62.f, 7); h("jaw_condyle", 50,-4,7); h("jaw_coronoid", 46,-2,31); h("jaw_canal", 26,-77,72);
    h("malar", 52,-10,79); h("zygoma", 65.9f,-2,32);                                                                   // front of the cheekbone; widest point of its arch
    const float hang = .5f*(b.at("chin").y - usual.toWorld(Vec3(0,f ? -93.f : -96.f,87)).y);                                      // tongue bone and larynx go half the way with the chin
    m("hyoid", 0, (f ? 1.580f : 1.575f) + hang, .043f); m("larynx", 0, (f ? 1.560f : 1.555f) + hang, f ? .045f : .053f);              // front of the hyoid; the Adam's apple
    faceMarks(b);                                        // skin points of the face (owner: face), hung on the bones above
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
    m("ac_joint", f ? .162f : .168f, 1.489f, .004f); m("deltoid_tuberosity", f ? .186f : .188f, 1.325f, .004f); m("humerus_lat", f ? .201f : .205f, elbow+.006f, 0); m("humerus_med", f ? .147f : .143f, elbow+.006f, -.004f); m("olecranon", .168f, elbow+.008f, f ? -.023f : -.026f);
    m("radial_styloid", .177f, wrist-.004f, f ? .0205f : .0235f); m("ulnar_styloid", .172f, wrist+.004f, f ? -.0205f : -.0235f);
    { const float k = 1 + kArmSpread*armHeavy(b.who); for (const char* n : { "deltoid_tuberosity", "humerus_lat", "humerus_med", "olecranon", "radial_styloid", "ulnar_styloid" }) { Vec3& q = b.marks[n]; q.x = p.shoulderX + (q.x - p.shoulderX)*k; q.z *= k; } }
    // leg (owner: leg)
    m("trochanter", f ? .158f : .153f, .932f, -.014f); m("femur_lat", .136f, .512f, -.002f); m("femur_med", .054f, .512f, -.002f); m("patella", .095f, .518f, .046f);
    m("tibial_tuberosity", .095f, .455f, .036f); m("fibula_head", .131f, .468f, -.016f); m("malleolus_lat", .127f, .080f, -.010f); m("malleolus_med", .062f, .092f, .004f); m("heel", .095f, .032f, -.052f);
    m("deltoid_tuberosity", .188f, 1.325f, .004f); m("humerus_lat", .205f, elbow+.006f, 0); m("humerus_med", .143f, elbow+.006f, -.004f); m("olecranon", .173f, elbow+.008f, -.026f);
    m("radial_styloid", .177f, wrist+.004f, .025f); m("ulnar_styloid", .173f, wrist+.006f, -.025f);
    // leg (owner: leg; docs/anatomy/leg.md says what changed). Marks lie on the surface of the bone, `patella` in the middle of it.
    const float bt = vary(1, .05f, b.who.v.boneThick);                    // thick or slender bones; the middle of the joint stays
    m("trochanter", .095f + (f ? .063f : .058f)*(.4f + .6f*bt), .932f, -.014f); m("femur_lat", .095f + (f ? .037f : .041f)*bt, .512f, -.002f); m("femur_med", .095f - (f ? .037f : .041f)*bt, .512f, -.002f); m("patella", .095f, .518f, .046f);
    m("tibial_tuberosity", .095f, .452f, -.002f + .036f*bt); m("fibula_head", .095f + (f ? .032f : .036f)*bt, .468f, -.016f); m("malleolus_lat", .095f + (f ? .0302f : .0325f)*bt, .080f, -.010f); m("malleolus_med", .095f - (f ? .0307f : .033f)*bt, .092f, .004f); m("heel", .095f, .032f, -.054f);
    m("trochanter_minor", .110f, .872f, -.021f); m("gluteal_tuberosity", .095f + (f ? .047f : .043f)*(.6f + .4f*bt), .842f, -.011f); m("gerdy", .095f + (f ? .022f : .025f)*bt, .463f, .018f); m("pes_anserinus", .095f - .020f*bt, .444f, .013f);
}
