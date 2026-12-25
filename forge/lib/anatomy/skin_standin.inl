// skin_standin.inl - STAND-IN bones and muscles, so that the skin could be built
// before the real regions. Not anatomy: only enough of it for a body's outline.
// Drop this file (and `real` in anatomy_skin.cpp) once the regions are merged.
// Included only by anatomy_skin.cpp and forge/tests/anatomy_skin.cpp, inside namespace anat.
namespace standin {
inline float mus(const Body& b, int g) { return b.who.shape.muscle[g] + .35f*b.who.tense[g]; }
inline Strand rod(std::vector<Knot> k, Vec3 wide = Vec3(1,0,0)) { return Strand(k, wide, 6); }
inline void ball(Body& b, const char* n, Layer l, int bone, Vec3 c, Vec3 r, bool two) {
    Field f = [c,r](const Vec3& p) { const Vec3 q = p-c, a(q.x/r.x,q.y/r.y,q.z/r.z), g(q.x/sq(r.x),q.y/sq(r.y),q.z/sq(r.z)); const float k = length(a), m = length(g); return m > 1e-6f ? k*(k-1)/m : -std::min(r.x,std::min(r.y,r.z)); };
    const Vec3 e(.003f,.003f,.003f); if (two) { const int s[2] = { bone, bone }; b.pair(n, l, s, f, c-r-e, c+r+e); } else b.add(n, l, bone, f, c-r-e, c+r+e);
}
inline void trunk(Body& b) {
    const bool f = b.who.female; const float k = lerpf(.80f,1.20f,mus(b,kChestMuscles))*(f ? .82f : 1.f), w = f ? .90f : 1.f, kb = lerpf(.80f,1.20f,mus(b,kBackMuscles))*(f ? .82f : 1.f), kc = lerpf(.80f,1.20f,mus(b,kCoreMuscles))*(f ? .82f : 1.f), kn = lerpf(.80f,1.20f,mus(b,kNeckMuscles))*(f ? .82f : 1.f), kg = lerpf(.80f,1.20f,mus(b,kGluteMuscles))*(f ? .82f : 1.f); const HumanRig& r = b.rig; const Layer B = Layer::Bone, M = Layer::Muscle; const float rx = vary(1,.03f,b.who.v.ribWidth), rz = vary(1,.03f,b.who.v.ribDepth);
    addStrand(b, "s_ribs", B, r.spine2, rod({{Vec3(0,1.455f,-.008f),.045f*w,.040f},{Vec3(0,1.42f,-.010f),.085f*w,.062f},{Vec3(0,1.36f,-.008f),.120f*w*rx,.080f*rz},{Vec3(0,1.28f,-.002f),.134f*w*rx,.089f*rz},{Vec3(0,1.20f,.000f),.130f*w*rx,.086f*rz},{Vec3(0,1.15f,.004f),.108f*w,.070f}}));
    addStrand(b, "s_spine", B, r.spine1, rod({{b.at("c7")+Vec3(0,0,.03f),.016f,.018f},{Vec3(0,1.30f,-.062f),.018f,.020f},{b.at("l4")+Vec3(0,0,.02f),.022f,.022f},{b.at("sacrum")+Vec3(0,-.03f,.012f),.040f,.018f},{b.at("coccyx"),.010f,.010f}}));
    const int hip[2] = {r.pelvis,r.pelvis}, tr[2] = {r.spine1,r.spine1}, ua[2] = {r.upperarm[0],r.upperarm[1]}, cl[2] = {r.clav[0],r.clav[1]}, th[2] = {r.thigh[0],r.thigh[1]};
    addStrand(b, "s_ilium", B, hip, rod({{b.at("psis"),.012f,.012f},{b.at("iliac_crest")+Vec3(-.012f,-.012f,-.012f),.010f,.018f},{b.at("asis")+Vec3(-.008f,0,-.010f),.010f,.012f},{b.at("pubis")+Vec3(.03f,.02f,-.006f),.014f,.016f},{b.at("pubis")+Vec3(-.012f,0,-.012f),.013f,.016f}}));
    addStrand(b, "s_ischium", B, hip, rod({{b.at("pubis")+Vec3(0,-.01f,-.02f),.012f,.012f},{b.at("ischium"),.016f,.016f},{b.at("j_hip")+Vec3(-.02f,0,-.02f),.03f,.03f}}));
    const float px = f ? .012f : .010f;
    for (int i = 0; i < 4; ++i) { const float t = i/3.f; const Vec3 a = i == 0 ? Vec3(.055f*w,1.448f,.040f) : Vec3(px+.006f,lerpf(1.455f,1.292f,t),lerpf(.052f,.090f,t)), c(.176f,1.372f-.008f*t,.022f), m = lerp(a,c,.42f)+Vec3(0,-.014f*t,.030f+.006f*t);
        addStrand(b, i==0?"pectoralis_major":i==1?"pectoralis_major_2":i==2?"pectoralis_major_3":"pectoralis_major_4", M, ua, belly({a,m,c}, .024f, .0125f*k, .38f, .005f, Vec3(0,1,0))); }
    addStrand(b, "rectus_abdominis", M, tr, belly({b.at("pubis")+Vec3(.004f,0,0), Vec3(.030f,1.02f,.088f), Vec3(.036f,1.14f,.092f), Vec3(.044f,1.27f,.094f)}, .032f*w, .012f*kc, .6f, .006f));
    addStrand(b, "s_flank", M, tr, rod({{Vec3(.060f*w,1.24f,.010f),.062f*w,.070f},{Vec3(.058f*w,1.14f,.008f),.062f*w,.070f},{Vec3(.066f,1.05f,.004f),.066f,.068f},{Vec3(.070f,.99f,.000f),.062f,.060f}}));
    addStrand(b, "erector_spinae", M, tr, rod({{Vec3(.022f,1.00f,-.070f),.016f,.012f*kb},{Vec3(.032f,1.09f,-.068f),.024f,.020f*kb},{Vec3(.032f,1.20f,-.080f),.024f,.018f*kb},{Vec3(.030f,1.34f,-.090f),.020f,.014f*kb},{Vec3(.022f,1.48f,-.066f),.016f,.012f*kb}}));
    for (int i = 0; i < 4; ++i) { const float t = i/3.f; const Vec3 a(lerpf(.030f,.075f,t),lerpf(1.24f,1.06f,t),lerpf(-.092f,-.068f,t)), m(.128f*w,lerpf(1.28f,1.19f,t),lerpf(-.066f,-.030f,t)), n(.158f*w,lerpf(1.345f,1.315f,t),-.030f);
        addStrand(b, i==0?"latissimus":i==1?"latissimus_2":i==2?"latissimus_3":"latissimus_4", M, ua, belly({a,m,n,Vec3(.172f,1.390f,.010f)}, .030f, .0105f*kb, .55f, .005f, Vec3(0,1,0))); }
    addStrand(b, "s_girdle", M, cl, rod({{Vec3(.050f,1.440f,-.020f),.050f,.048f},{Vec3(.110f*w,1.425f,-.022f),.044f,.044f*std::sqrt(kb)},{Vec3(.160f,1.440f,-.010f),.030f,.030f}}, Vec3(0,0,1)));
    addStrand(b, "scapula", B, cl, rod({{b.at("scapula_top"),.016f,.006f},{lerp(b.at("scapula_top"),b.at("scapula_low"),.45f)+Vec3(.022f,0,.0f),.036f,.009f},{b.at("scapula_low"),.012f,.007f}}));
    addStrand(b, "infraspinatus", M, ua, belly({Vec3(.080f,1.36f,-.094f), Vec3(.125f,1.40f,-.078f), Vec3(.182f,1.450f,-.030f)}, .036f, .013f*kb, .35f, .006f, Vec3(0,1,0)));
    addStrand(b, "trapezius", M, cl, belly({b.at("inion")+Vec3(.016f,-.02f,.018f), Vec3(.030f,1.560f,-.040f), Vec3(.078f,1.508f,-.030f), b.at("acromion")+Vec3(-.012f,-.004f,-.010f)}, .024f*kn, .015f*kn, .52f, .006f, Vec3(0,.5f,-1)));
    addStrand(b, "trapezius_mid", M, cl, belly({Vec3(.006f,1.42f,-.092f), Vec3(.060f,1.445f,-.090f), b.at("acromion")+Vec3(-.02f,-.01f,-.02f)}, .045f, .010f*kb, .35f, .005f, Vec3(0,1,0)));
    addStrand(b, "gluteus_maximus", M, th, belly({Vec3(.022f,.985f,-.076f), Vec3(.068f,.935f,-.092f), Vec3(.115f,.880f,-.050f), Vec3(.140f,.820f,-.018f)}, .056f, .036f*lerpf(.9f,1.1f,mus(b,kGluteMuscles)), .38f, .010f, Vec3(.4f,1,0)));
    addStrand(b, "gluteus_medius", M, th, belly({b.at("iliac_crest")+Vec3(-.016f,-.006f,-.012f), Vec3(.138f,.995f,-.012f), b.at("trochanter")}, .044f, .019f*kg, .4f, .008f, Vec3(0,0,1)));
    addStrand(b, "tensor_fasciae_latae", M, th, belly({b.at("asis"), Vec3(.142f,.930f,.036f), Vec3(.150f,.82f,.012f)}, .018f, .013f*kg, .4f, .005f, Vec3(0,0,1)));
    addStrand(b, "clavicle", B, cl, rod({{b.at("sc_joint"),.009f,.009f},{Vec3(.085f,1.474f,.040f),.0065f,.0065f},{Vec3(.140f,1.486f,.012f),.006f,.006f},{b.at("acromion")+Vec3(-.012f,.0f,.004f),.008f,.006f}}));
    addStrand(b, "s_acromion", B, cl, rod({{b.at("scapula_spine"),.006f,.006f},{b.at("acromion")+Vec3(-.010f,-.003f,-.010f),.010f,.007f}}));
}
inline void arm(Body& b) {
    const bool f = b.who.female; const float k = lerpf(.82f,1.18f,mus(b,kUpperArmMuscles))*(f ? .86f : 1.f), q = std::sqrt(k), ks = lerpf(.82f,1.18f,mus(b,kShoulderMuscles))*(f ? .86f : 1.f), kf = lerpf(.82f,1.18f,mus(b,kForearmMuscles))*(f ? .86f : 1.f); const HumanRig& r = b.rig; const Layer B = Layer::Bone, M = Layer::Muscle; const int* ua = r.upperarm, *la = r.lowerarm, *ha = r.hand;
    const Vec3 S = b.at("j_shoulder"), E = b.at("j_elbow"), W = b.at("j_wrist"); auto at = [&](float x, float y, float z) { return Vec3(S.x+x, y, z); };
    addStrand(b, "humerus", B, ua, rod({{S+Vec3(-.004f,.004f,0),.022f,.022f},{at(.004f,1.40f,0),.013f,.013f},{at(0,1.25f,0),.011f,.011f},{at(0,1.195f,0),.018f,.010f},{E+Vec3(0,.004f,0),.030f,.012f}}));
    addStrand(b, "ulna", B, la, rod({{E+Vec3(-.004f,.012f,-.016f),.011f,.010f},{at(-.004f,1.10f,-.012f),.008f,.008f},{W+Vec3(.004f,.006f,-.020f),.008f,.008f}}));
    addStrand(b, "radius", B, la, rod({{E+Vec3(.012f,-.012f,.004f),.010f,.010f},{at(.010f,1.05f,.008f),.008f,.008f},{W+Vec3(.001f,.006f,.012f),.011f,.014f}}));
    const char* dn[] = {"deltoid","deltoid_front","deltoid_back"}; const Vec3 da[] = {b.at("acromion")+Vec3(-.006f,-.002f,0), Vec3(.140f,1.478f,.022f), Vec3(.140f,1.458f,-.052f)}, dm[] = {at(.040f*q,1.425f,-.002f), at(.022f*q,1.420f,.034f), at(.018f*q,1.415f,-.034f)};
    for (int i = 0; i < 3; ++i) addStrand(b, dn[i], M, ua, belly({da[i], dm[i], b.at("deltoid_tuberosity")}, .036f*q, .023f*ks, .42f, .006f, i == 0 ? Vec3(0,0,1) : Vec3(1,0,.4f)));
    addStrand(b, "biceps", M, la, belly({at(-.012f,1.420f,.016f), at(-.004f,1.330f,.027f), at(-.002f,1.265f,.029f), E+Vec3(.004f,-.030f,.012f)}, .0245f*q, .0205f*k, .58f, .005f));
    addStrand(b, "brachialis", M, la, belly({at(.006f,1.330f,.006f), at(.004f,1.235f,.012f), E+Vec3(-.004f,-.030f,.004f)}, .026f*q, .015f*k, .6f, .006f));
    addStrand(b, "triceps", M, la, belly({at(-.016f,1.415f,-.020f), at(-.010f,1.310f,-.028f), at(-.004f,1.235f,-.022f), b.at("olecranon")}, .024f*q, .021f*k, .42f, .007f));
    addStrand(b, "triceps_lat", M, la, belly({at(.016f,1.390f,-.016f), at(.018f,1.310f,-.022f), at(.006f,1.230f,-.022f), b.at("olecranon")}, .019f*q, .018f*k, .4f, .006f));
    addStrand(b, "brachioradialis", M, la, belly({at(.022f,1.235f,.004f), at(.024f,1.160f,.018f), at(.014f,1.060f,.020f), W+Vec3(.003f,.02f,.018f)}, .0165f*q, .0165f*kf, .38f, .004f));
    addStrand(b, "flexor_digitorum", M, ha, belly({b.at("humerus_med")+Vec3(.004f,-.005f,.002f), at(-.022f,1.110f,.004f), at(-.012f,1.02f,.004f), W+Vec3(-.010f,0,.0f)}, .0215f*q, .018f*kf, .33f, .007f, Vec3(0,0,1)));
    addStrand(b, "flexor_carpi_ulnaris", M, ha, belly({b.at("humerus_med")+Vec3(.006f,-.006f,-.008f), at(-.012f,1.110f,-.022f), at(-.006f,1.02f,-.018f), W+Vec3(-.004f,0,-.016f)}, .015f*q, .0135f*kf, .35f, .005f, Vec3(0,0,1)));
    addStrand(b, "extensor_digitorum", M, ha, belly({b.at("humerus_lat")+Vec3(-.006f,-.006f,-.002f), at(.020f,1.110f,-.010f), at(.014f,1.02f,-.006f), W+Vec3(.012f,0,.0f)}, .0185f*q, .0155f*kf, .33f, .006f, Vec3(0,0,1)));
    // the hand stands on the joints the game's fingers turn about
    const pm::HandFrame& h = pm::handFrame(f); const float g = h.girth;
    const float rad[5][4] = {{.0120f,.0095f,.0086f,.0070f},{.0084f,.0078f,.0068f,.0058f},{.0086f,.0080f,.0070f,.0060f},{.0082f,.0075f,.0066f,.0057f},{.0070f,.0064f,.0057f,.0050f}};
    for (int i = 0; i < 5; ++i) {
        for (int j = 0; j < 3; ++j) addStrand(b, "phalanx_" + std::to_string(i+1) + "_" + std::to_string(j+1), B, ha, rod({{W+h.joint[i][j],rad[i][j]*g,rad[i][j]*g},{lerp(W+h.joint[i][j],W+h.joint[i][j+1],.5f)+h.pulp[i]*.0012f,(rad[i][j]+rad[i][j+1])*.485f*g,(rad[i][j]+rad[i][j+1])*.485f*g},{W+h.joint[i][j+1]-(j==2 ? normalize(h.joint[i][3]-h.joint[i][2])*rad[i][3]*g : Vec3(0,0,0)),rad[i][j+1]*g,rad[i][j+1]*g}}));
        if (i) addStrand(b, "metacarpal_" + std::to_string(i+1), B, ha, rod({{W+Vec3(.002f,-.012f,h.joint[i][0].z*.55f),.0105f,.0105f},{W+lerp(Vec3(.004f,-.012f,h.joint[i][0].z*.55f),h.joint[i][0],.6f),.0095f*g,.0095f*g},{W+h.joint[i][0]+Vec3(-.001f,0,0),.0100f*g,.0100f*g}}));
    }
    addStrand(b, "carpal", B, ha, rod({{W+Vec3(0,.010f,.002f),.013f*g,.022f*g},{W+Vec3(-.001f,-.022f,.004f),.013f*g,.024f*g}}));
    addStrand(b, "thenar", M, ha, belly({W+Vec3(-.010f,-.012f,.010f), W+lerp(h.joint[0][0],h.joint[0][1],.45f)+Vec3(-.006f,0,-.006f), W+h.joint[0][1]}, .0165f*g, .0135f*g, .42f, .006f));
    addStrand(b, "hypothenar", M, ha, belly({W+Vec3(-.010f,-.012f,-.018f), W+Vec3(-.013f,-.045f*h.size,-.026f*h.breadth), W+h.joint[4][0]+Vec3(-.004f,.006f,0)}, .012f*g, .012f*g, .45f, .005f));
    addStrand(b, "s_palm", M, ha, rod({{W+Vec3(-.004f,-.030f*h.size,.004f),.010f*g,.024f*g},{W+Vec3(-.004f,-.075f*h.size,.000f),.010f*g,.032f*g}}));
}
inline void leg(Body& b) {
    const bool f = b.who.female; const float k = lerpf(.90f,1.10f,mus(b,kThighMuscles))*(f ? .94f : 1.f), kc = lerpf(.90f,1.10f,mus(b,kCalfMuscles))*(f ? .94f : 1.f); const HumanRig& r = b.rig; const Layer B = Layer::Bone, M = Layer::Muscle; const int* th = r.thigh, *ca = r.calf, *fo = r.foot, *to = r.toe;
    const float X = b.at("j_hip").x; auto at = [&](float x, float y, float z) { return Vec3(X+x, y, z); };
    addStrand(b, "femur", B, th, rod({{b.at("j_hip"),.022f,.022f},{b.at("trochanter")+Vec3(-.012f,-.004f,.002f),.016f,.018f},{at(.030f,.82f,.004f),.014f,.014f},{at(.010f,.62f,.006f),.015f,.015f},{at(0,.54f,.002f),.034f,.024f},{at(0,.507f,-.004f),.041f,.029f}}));
    ball(b, "patella_bone", B, r.calf[1], b.at("patella")+Vec3(0,0,-.010f), Vec3(.021f,.023f,.012f), true);
    addStrand(b, "tibia", B, ca, rod({{at(0,.482f,-.004f),.038f,.026f},{at(0,.450f,.006f),.022f,.020f},{at(-.006f,.33f,.012f),.012f,.014f},{at(-.010f,.15f,.004f),.011f,.012f},{at(-.010f,.092f,.0f),.020f,.016f}}));
    addStrand(b, "fibula", B, ca, rod({{b.at("fibula_head")+Vec3(-.004f,0,0),.010f,.010f},{at(.028f,.28f,-.010f),.006f,.006f},{b.at("malleolus_lat")+Vec3(-.006f,0,0),.008f,.010f}}));
    addStrand(b, "rectus_femoris", M, ca, belly({b.at("asis")+Vec3(-.006f,-.03f,-.012f), at(.012f,.80f,.046f), at(.006f,.66f,.046f), b.at("patella")+Vec3(0,.02f,-.008f)}, .032f*k, .023f*k, .42f, .009f));
    addStrand(b, "vastus_lateralis", M, ca, belly({at(.052f,.885f,.004f), at(.046f,.76f,.014f), at(.040f,.63f,.022f), at(.016f,.535f,.030f)}, .034f*k, .029f*k, .45f, .009f, Vec3(0,0,1)));
    addStrand(b, "vastus_medialis", M, ca, belly({at(.000f,.80f,.020f), at(-.026f,.66f,.028f), at(-.034f,.575f,.024f), at(-.020f,.520f,.030f)}, .026f*k, .023f*k, .68f, .009f, Vec3(0,0,1)));
    addStrand(b, "adductors", M, th, belly({b.at("pubis")+Vec3(.004f,-.014f,-.020f), at(-.040f,.80f,-.004f), at(-.026f,.68f,-.006f), at(-.030f,.55f,-.012f)}, .042f, .031f*k, .28f, .010f, Vec3(0,0,1)));
    addStrand(b, "biceps_femoris", M, ca, belly({b.at("ischium")+Vec3(.010f,0,0), at(.018f,.74f,-.044f), at(.026f,.62f,-.036f), at(.034f,.49f,-.022f)}, .026f*k, .024f*k, .42f, .007f));
    addStrand(b, "semitendinosus", M, ca, belly({b.at("ischium"), at(-.018f,.74f,-.046f), at(-.022f,.62f,-.038f), at(-.032f,.47f,-.016f)}, .026f*k, .024f*k, .42f, .007f));
    addStrand(b, "gastrocnemius", M, fo, belly({at(-.018f,.515f,-.030f), at(-.022f,.395f,-.046f), at(-.012f,.29f,-.040f), at(-.002f,.18f,-.040f)}, .030f*kc, .024f*kc, .42f, .008f));
    addStrand(b, "gastrocnemius_lat", M, fo, belly({at(.018f,.515f,-.030f), at(.021f,.405f,-.043f), at(.012f,.31f,-.038f), at(0,.18f,-.040f)}, .027f*kc, .022f*kc, .42f, .008f));
    addStrand(b, "soleus", M, fo, belly({at(.006f,.44f,-.018f), at(.004f,.30f,-.024f), at(0,.13f,-.036f)}, .042f*kc, .024f*kc, .45f, .008f));
    addStrand(b, "achilles", Layer::Tendon, fo, rod({{at(0,.20f,-.040f),.012f,.007f},{at(0,.11f,-.042f),.007f,.006f},{at(0,.045f,-.054f),.011f,.008f}}));
    addStrand(b, "tibialis_anterior", M, fo, belly({at(.016f,.455f,.012f), at(.012f,.35f,.017f), at(.002f,.22f,.014f), at(-.012f,.085f,.030f)}, .018f*kc, .016f*kc, .3f, .005f));
    addStrand(b, "peroneus", M, fo, belly({b.at("fibula_head")+Vec3(0,-.01f,0), at(.034f,.34f,-.006f), at(.030f,.20f,-.012f), b.at("malleolus_lat")+Vec3(-.002f,0,-.010f)}, .015f*kc, .015f*kc, .35f, .005f, Vec3(0,0,1)));
    const float w = f ? .92f : 1.f;
    addStrand(b, "calcaneus", B, fo, rod({{at(0,.034f,-.046f),.022f*w,.022f},{at(.002f,.036f,-.010f),.022f*w,.024f},{at(0,.055f,.020f),.024f*w,.024f}}));
    addStrand(b, "s_talus", B, fo, rod({{at(0,.088f,.004f),.021f*w,.020f},{at(-.004f,.066f,.036f),.024f*w,.018f}}));
    addStrand(b, "s_instep", B, fo, rod({{at(-.004f,.052f,.030f),.028f*w,.018f},{at(.000f,.038f,.080f),.036f*w,.015f},{at(.000f,.024f,.128f),.041f*w,.012f}}));
    addStrand(b, "s_sole", M, fo, rod({{at(.004f,.022f,-.030f),.022f*w,.014f},{at(.006f,.026f,.030f),.026f*w,.014f},{at(0,.020f,.100f),.036f*w,.012f}}));
    addStrand(b, "s_outer_sole", M, fo, rod({{at(.012f,.018f,-.030f),.014f,.010f},{at(.024f,.014f,.040f),.014f,.010f},{at(.034f,.014f,.115f),.010f,.009f}}));
    addStrand(b, "s_ball", M, fo, rod({{at(-.028f,.018f,.105f),.014f,.013f},{at(-.030f,.017f,.138f),.014f,.013f}}));
    const float tx[5] = {-.031f,-.007f,.009f,.0235f,.037f}, tz[5] = {.198f,.197f,.189f,.179f,.166f}, tr[5] = {.0110f,.0062f,.0060f,.0058f,.0058f}, root[5] = {.140f,.146f,.142f,.134f,.124f};
    for (int i = 0; i < 5; ++i) { const float R = tr[i]; const Vec3 a = at(tx[i]*w,.020f+R*.3f,root[i]), c = at(tx[i]*w*1.02f,R+.006f+(i ? .005f : 0),lerpf(root[i],tz[i],.55f)), e = at(tx[i]*w,R+.0012f,tz[i]-R);
        addStrand(b, "toe_" + std::to_string(i+1) + "_1", B, to, rod({{a,R,R},{lerp(a,c,.6f),R*.92f,R*.92f},{c,R*.95f,R*.95f}})); addStrand(b, "toe_" + std::to_string(i+1) + (i ? "_3" : "_2"), B, to, rod({{c,R*.95f,R*.95f},{e,R*1.02f,R*.95f}})); }
}
inline void head(Body& b) {
    const bool f = b.who.female; const HumanRig& r = b.rig; const Layer B = Layer::Bone, M = Layer::Muscle, C = Layer::Cartilage, K = Layer::Skin; const int H = r.head, h2[2] = {H,H}, n2[2] = {r.neck,r.neck}; const float w = f ? .94f : 1.f;
    ball(b, "cranium", B, H, Vec3(0,1.722f,-.004f), Vec3(.0715f*w,.079f,.0935f), false);
    ball(b, "s_brow", B, H, Vec3(0,1.712f,.040f), Vec3(.056f*w,.034f,.052f), false);
    ball(b, "s_occiput", B, H, Vec3(0,1.690f,-.040f), Vec3(.058f*w,.050f,.052f), false); ball(b, "temporalis", M, H, Vec3(.050f*w,1.690f,.022f), Vec3(.019f,.034f,.036f), true);
    addStrand(b, "maxilla", B, H, rod({{Vec3(0,1.690f,.052f),.034f*w,.030f},{Vec3(0,1.650f,.058f),.036f*w,.034f},{Vec3(0,1.612f,.060f),.028f*w,.034f}}));
    addStrand(b, "zygomatic", B, h2, rod({{Vec3(.030f*w,1.662f,.074f),.012f,.010f},{Vec3(.050f*w,1.668f,.058f),.010f,.011f},{Vec3(.064f*w,1.668f,.020f),.006f,.008f}}));
    addStrand(b, "mandible", B, h2, rod({{Vec3(.058f*w,1.655f,.004f),.008f,.014f},{b.at("jaw_angle")+Vec3(-.004f,.008f,.004f),.008f,.013f},{Vec3(.034f*w,b.at("chin").y+.024f,.052f),.009f,.013f},{b.at("chin")+Vec3(.006f,.013f,-.014f),.013f,.012f}}));
    addStrand(b, "masseter", M, h2, belly({Vec3(.056f*w,1.664f,.034f), Vec3(.056f*w,1.636f,.024f), b.at("jaw_angle")+Vec3(0,.006f,.008f)}, .016f, .008f, .5f, .004f, Vec3(0,0,1)));
    addStrand(b, "buccinator", M, h2, rod({{Vec3(.046f*w,1.655f,.040f),.014f,.022f},{Vec3(.040f*w,1.620f,.046f),.014f,.024f},{Vec3(.026f*w,1.598f,.060f),.014f,.018f}}));
    ball(b, "eye_fat", Layer::Fat, H, Vec3(.034f,1.690f,.064f), Vec3(.024f,.022f,.0185f), true);
    ball(b, "cheek_fat", Layer::Fat, H, Vec3(.034f*w,1.638f,.058f), Vec3(.024f,.030f,.024f), true);
    addStrand(b, "s_floor", M, H, rod({{Vec3(0,1.600f,.066f),.030f*w,.016f},{Vec3(0,1.585f,.034f),.036f*w,.022f},{Vec3(0,1.575f,.000f),.040f*w,.035f}}));
    addStrand(b, "s_neck", B, r.neck, rod({{Vec3(0,1.44f,-.016f),.040f*w,.036f},{Vec3(0,1.52f,-.012f),.040f*w,.040f},{Vec3(0,1.59f,-.014f),.046f*w,.048f},{Vec3(0,1.64f,-.018f),.050f*w,.054f}}));
    addStrand(b, "s_throat", C, r.neck, rod({{b.at("sternal_notch")+Vec3(0,.006f,-.016f),.012f,.011f},{b.at("larynx")+Vec3(0,0,-.013f),.014f*w,.012f},{b.at("hyoid")+Vec3(0,.004f,-.012f),.016f,.012f}}));
    addStrand(b, "sternocleidomastoid", M, n2, belly({b.at("sc_joint")+Vec3(-.004f,0,0), lerp(b.at("sc_joint"),b.at("mastoid"),.5f)+Vec3(.006f,0,.004f), b.at("mastoid")+Vec3(-.004f,0,0)}, .014f*w, .010f*w, .55f, .005f));
    addStrand(b, "nose_septum", C, H, rod({{Vec3(0,1.694f,.086f),.0065f,.006f},{Vec3(0,1.676f,.096f),.0062f,.008f},{Vec3(0,1.658f,.1065f*(f ? .985f : 1)),.0066f,.0085f},{Vec3(0,1.6475f,.1125f*(f ? .985f : 1)),.0078f,.0070f}}));
    ball(b, "nose_wing", C, H, Vec3(.0100f*w,1.6455f,.1015f), Vec3(.0052f,.0062f,.0085f), true);
    const float lz = .0965f; addStrand(b, "upper_lip", K, H, Strand({{Vec3(-.024f,1.6145f,lz-.015f),.0020f,.0020f},{Vec3(-.012f,1.6180f,lz-.0045f),.0042f,.0050f},{Vec3(0,1.6176f,lz-.0005f),.0045f,.0058f},{Vec3(.012f,1.6180f,lz-.0045f),.0042f,.0050f},{Vec3(.024f,1.6145f,lz-.015f),.0020f,.0020f}}, Vec3(0,1,0)));
    addStrand(b, "lower_lip", K, H, Strand({{Vec3(-.023f,1.6125f,lz-.015f),.0020f,.0020f},{Vec3(-.011f,1.6085f,lz-.0055f),.0046f,.0052f},{Vec3(0,1.6080f,lz-.0025f),.0050f,.0060f},{Vec3(.011f,1.6085f,lz-.0055f),.0046f,.0052f},{Vec3(.023f,1.6125f,lz-.015f),.0020f,.0020f}}, Vec3(0,1,0)));
    const Vec3 e = b.at("eye"); ball(b, "eyeball", Layer::Eye, H, e, Vec3(.012f,.012f,.012f), true); ball(b, "upper_lid", K, H, e, Vec3(.0142f,.0142f,.0142f), true);
    // ear: a plate, its rim and the lobe
    const Vec3 c(.0700f*w,1.676f,-.006f); auto on = [&](float a, float u, float out) { return c + Vec3(out, std::sin(a)*.030f*u + 0, std::cos(a)*.0165f*u - std::sin(a)*.005f*u); };
    std::vector<Knot> rim; for (int i = 0; i <= 8; ++i) { const float a = lerpf(-.1f*kPi, 1.42f*kPi, i/8.f), back = .5f-.5f*std::cos(a); rim.push_back({on(a,.93f,.003f+.013f*back),.0030f,.0030f}); }
    addStrand(b, "ear", K, h2, Strand(rim)); ball(b, "ear_plate", K, H, c+Vec3(.0045f,-.002f,-.003f), Vec3(.0060f,.027f,.0140f), true); ball(b, "ear_lobe", K, H, c+Vec3(.0050f,-.0270f,.004f), Vec3(.0032f,.0075f,.0065f), true);
}
// Openings of the stand-in face, called where face::carve will be.
inline float carve(const Body& b, const Vec3& p, float d) {
    const Vec3 e = b.at("eye"), q = p-e; if (std::fabs(q.x) < .02f && std::fabs(q.y) < .02f && q.z > -.013f && q.z < .03f) {
        const float u = clampf((q.x+.0005f)/.0142f, -1.3f, 1.3f), up = .0056f*(1-u*u) + .0012f*u, lo = -.0044f*(1-u*u) + .0012f*u, slit = std::max(q.y-up, lo-q.y)*.85f, open = std::max(slit, -q.z+.001f); d = smax(d, -std::min(open, length(q)-.0124f), .0008f); }
    if (p.y > 1.60f && p.y < 1.625f && p.z > .06f) { const float line = std::max(std::fabs(p.y-(1.6130f-.6f*sq(p.x)))-.0004f, std::max(p.x-.0235f, .078f-p.z)); d = smax(d, -line, .0010f); }
    { const Vec3 n = p-Vec3(.0062f,1.6425f,.1035f); if (lengthSq(n) < 4e-4f) d = smax(d, -(length(Vec3(n.x*1.35f,n.y*.55f,n.z*.8f))-.0036f), .0016f); }
    return d;
}
// real: regions taken from the sessions instead (1 skull and face, 2 trunk, 4 arm, 8 leg).
inline Body person(const Who& w) { Body b; b.who = w; b.rig.build(); landmarks(b); head(b); trunk(b); arm(b); leg(b); return b; }
} // namespace standin
