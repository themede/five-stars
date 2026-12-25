// leg_bones.inl - femur, kneecap, tibia, fibula. Included by leg.h inside anat::leg.
// Sizes: a man of 1.79 m, the common ranges of the anatomy books, from memory:
// femoral head 47 mm across, neck at 125 degrees and turned 12 degrees forward,
// width over the condyles 82 mm, plateau 76 x 50, kneecap 44 x 45 x 20, width
// over the ankles 66. A woman's are about a tenth thinner for the same length.
inline const Vec3 kX(1,0,0), kY(0,1,0), kZ(0,0,1);
inline float slim(const Body& b) { return (b.who.female ? .91f : 1.f)*Build(b).bone; }

inline void longBones(Body& b) {
    const Build B(b); const bool f = B.f; const float g = slim(b);
    // ---- femur
    {
        const Vec3 H = b.at("j_hip"), T = b.at("trochanter"), L = b.at("femur_lat"), M = b.at("femur_med"), m0 = b.at("trochanter_minor"); const float o = T.x*1000 - 153;   // how much further out the shaft starts
        auto R = [&](float y, float x, float z, float w, std::array<float,12> r) { Ring q{y,x + o*w,z,{}}; for (int i = 0; i < 12; ++i) q.r[i] = r[i]*g; if (y > 610 && y < 870) q.r[6] += B.crest; return q; };
        // the shaft: bowed forwards, the rough line as a corner behind, which parts above the knee and leaves the flat hollow between
        auto shaft = std::make_shared<Rings>(std::vector<Ring>{
            R(920,137,-11, 1,   {13,14,15,15,15,14,13,14,15,15,15,14}),
            R(893,135,-8,  1,   {16,16.5f,17,17,17,16.5f,16,16.5f,17,17,17,16.5f}),
            R(845,130.5f,1,.9f, {14.6f,14.6f,14.6f,14.8f,15.4f,16.6f,16,14.4f,14.3f,14.5f,14.6f,14.6f}),
            R(785,124,9,   .7f, {13.8f,13.8f,13.6f,13.4f,13,13.6f,16.8f,13.4f,13,13.4f,13.6f,13.8f}),
            R(720,117,13,  .5f, {13.6f,13.7f,13.6f,13.3f,12.9f,13.6f,17.4f,13.6f,12.9f,13.3f,13.6f,13.7f}),
            R(650,109.5f,12,.3f,{13.8f,14,14,13.8f,13.6f,15,16,15,13.6f,13.8f,14,14}),
            R(600,103.5f,7,.15f,{14.5f,15,15.8f,16.6f,17.6f,16.8f,13.6f,16.8f,18,17,16,15}),
            R(565,99.5f,2.5f,0, {16.5f,18,20.5f,23.5f,25,20,14.5f,20,26,24.5f,21,18}),
            R(540,97,-1,   0,   {20,23,27.5f,31,30.5f,23,16.5f,23,31.5f,32,28.5f,23.5f}),
            R(518,95.5f,-3,0,   {24,28,33.5f,36.5f,34,26,18,26,34,37,34,28}),
            R(500,95,-4,   0,   {22,26,31,33,30,23,15,23,30,33,31,26}) }, 8.f);
        Form q; q.put([shaft](const Vec3& p) { return (*shaft)(p); }, shaft->lo, shaft->hi, .005f);
        q.egg(H, 23.6f*g, 23.6f*g, 23.6f*g, 3);
        const Vec3 N = T + mm(-19,-18,6); q.bar(lerp(H,N,.22f), N, 16.2f*g, 17.5f*g, 8); q.bar(lerp(H,N,.55f), mm(129+o,884,-6), 13*g, 14*g, 10);                               // neck
        q.egg(T + mm(-13.2f*g,-10,0), 14*g, 26, 18*g, 9);                                                             // greater trochanter
        q.egg(T + mm(-15*g,6,-6), 8*g, 11, 11*g, 6);                                                                  // its tip leans back over the neck
        q.egg(m0 + mm(6,0,7), 10*g, 14, 10*g, 9);                                                                     // lesser trochanter
        q.bar(T + mm(-14,-6,-9), m0 + mm(7,6,8), 7*g, 6*g, 9);                                                        // crest between the trochanters, behind
        q.bar(T + mm(-15,-6,10), mm(124+o,872,3), 5*g, 4*g, 9);                                                       // line between them, in front
        q.egg(T + mm(-25,-3,-11), 5, 8, 5, 6, true);                                                                  // hollow behind the neck
        q.egg(H + mm(-24*g,-3,-3), 3.4f, 4.4f, 4.4f, 3, true);                                                       // pit in the head
        // knee end: two runners, longer behind than in front, the outer one standing further forward
        for (int s = 0; s < 2; ++s) { const float e = s ? 1.f : -1.f, x = 95 + e*22.5f*g;                            // s 1: outer
            q.egg(mm(x,506.5f,-10), 14.5f*g, 24, 26*g, 7); q.egg(mm(x - e*1.5f,512,-22), 13.5f*g, 22, 20*g, 7);      // under, behind
            q.egg(mm(95 + e*(s ? 15.f : 14.f)*g,518, s ? 13.f : 11.f), 13*g, 25, (s ? 23.f : 21.f)*g, 8); }           // flange of the kneecap's groove
        q.egg(L + mm(-8.5f,1,0), 8.6f, 15, 15, 9); q.egg(M + mm(8.5f,1,0), 8.6f, 16, 16, 9);                         // epicondyles
        q.egg(M + mm(6.5f,16,-7), 4.5f, 7, 6, 7);                                                                     // adductor tubercle
        q.bar(mm(95.5f,552,46), mm(95.5f,512,43.5f), 12, 12.5f, 8, true); q.bar(mm(95.5f,512,43.5f), mm(95,482,30), 12.5f, 10, 8, true);        // groove for the kneecap
        q.egg(mm(95,486,-24), 9.5f*g, 25, 27, 5, true);                                                              // notch between the condyles
        q.into(b, "femur", b.rig.thigh);
    }
    // ---- kneecap: a heart point down, ridge behind
    {
        const Vec3 P = b.at("patella"); Form q;
        q.egg(P + mm(0,4,1), 21.5f*g, 17, 8.8f, 3); q.egg(P + mm(0,-9,1), 13.5f*g, 13, 7.2f, 7); q.egg(P + mm(0,13,-1), 16*g, 8, 8, 5);
        q.egg(P + mm(0,4,-4.5f), 10, 13, 6.5f, 8); q.into(b, "patella_bone", b.rig.calf);
    }
    // ---- tibia: sections; the shin edge is the corner in front, the flat inner face lies right under the skin
    {
        auto R = [&](float y, float x, float z, std::array<float,12> r) { Ring q{y,x,z,{}}; for (int i = 0; i < 12; ++i) q.r[i] = r[i]*g; return q; };
        auto rings = std::make_shared<Rings>(std::vector<Ring>{
            R(480.5f,95,-4, {23,27,35,38,36,29,20,29,36,38,35,27}),
            R(470,95,-4,   {26,28,35,38,36,30,22,30,36,38,35,28}),
            R(459,95,-3.5f,{33,28,30,33,31,26,20,26,32,34,30,28}),
            R(446,95,-2,   {35,25,24,26,25,21,17,22,27,28,24,26}),
            R(425,94,1,    {33,21,18,20,20,17.5f,15.5f,18.5f,22,22,18.5f,21}),
            R(390,92.5f,7, {25,16,13,14.5f,16,14,13,15,17.5f,16.5f,14,17}),
            R(330,91,11,   {19,13,10.5f,11.5f,13.5f,11.5f,11,12.5f,14.5f,13,11.5f,13.5f}),
            R(260,89.5f,9, {17,12,10,11,12.5f,11,10.5f,11.5f,13,12,11,13}),
            R(190,88,6,    {14.5f,12,11,12,12.5f,11.5f,11,12,12.5f,12,11.5f,12.5f}),
            R(145,88.5f,3.5f,{14.5f,14.5f,14.5f,15,15,13.5f,13,14.5f,16,16,15,14}),
            R(116,89.5f,1.5f,{18,19,20,20,19.5f,18.5f,17,19.5f,22.5f,23,21,18.5f}),
            R(96,90.5f,1,  {20,21,22,21,21,20.5f,18.5f,21,24,25,23,20}) }, 7.f);
        Form q; q.put([rings](const Vec3& p) { return (*rings)(p); }, rings->lo, rings->hi, .004f);
        const Vec3 U = b.at("tibial_tuberosity"), D = b.at("gerdy"), A = b.at("malleolus_med");
        q.egg(U + mm(0,0,-7), 10*g, 15, 8, 10); q.egg(D + mm(-5,0,-5.5f), 9, 10, 8, 10);
        q.egg(mm(90,479.5f,-6), 4.4f, 5.2f, 9, 6); q.egg(mm(100,479.5f,-6), 4.2f, 4.8f, 8, 6);                          // the two points between the runners
        for (float e : {-1.f, 1.f}) q.egg(mm(95 + e*22.5f*g,498,-7), 17*g, 19.4f, 27, 4, true);                      // shallow dishes
        q.egg(A + mm(6.2f,-1,-1), 6.2f*g, 14, 12, 6); q.egg(A + mm(6.6f,-13,1), 4.8f*g, 8, 7.5f, 5);                 // inner ankle
        q.drum(mm(94,75,2), kX, 21.3f, 17.8f*g, 2, 2, true);                                                         // roof of the ankle joint
        q.into(b, "tibia", b.rig.calf);
    }
    // ---- fibula
    {
        const Vec3 F = b.at("fibula_head"), A = b.at("malleolus_lat"); auto k = [&](float x, float y, float z, float rx, float rz) { return Bead{mm(95+(x-95)*(f ? .955f : 1.f)*(1 + (B.bone-1)*.9f),y,z), rx*.001f*g, rz*.001f*g, kX}; };
        Form q; q.egg(F + mm(-10*g,-3,0), 10*g, 11, 12*g, 4); q.egg(F + mm(-8*g,6,-3), 6*g, 7, 7*g, 8);
        q.rope({ k(122,460,-16,8,9), k(122,442,-16,6,6.6f), k(120.5f,400,-17,6.2f,7), k(119,320,-16,6.2f,7.2f), k(117.5f,240,-13,5.8f,7), k(117,170,-10.5f,5.6f,6.6f), k(118.5f,125,-9.5f,6.6f,8), k(119.5f,100,-9,7,10) }, 5);
        q.egg(A + mm(-6.9f*g,4,1), 6.9f*g, 19, 11.5f, 5); q.egg(A + mm(-6*g,-9,0), 5*g, 9, 7, 5);
        q.egg(A + mm(-13*g,-12,-10), 5, 6, 5, 3, true); q.into(b, "fibula", b.rig.calf);
    }
}
