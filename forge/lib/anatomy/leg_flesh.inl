// leg_flesh.inl - muscles and tendons of thigh, calf and foot. Included by leg.h inside anat::leg.
// Origins, insertions and the order round the bone follow the anatomy books; the
// thickness is fitted to the girths of docs/anatomy/PLAN.md section 6.
// The sleeve: outline of the flesh of thigh and calf without fat. y, middle x z,
// radius outwards, inwards, front, back; `m` how much of the muscle knob it takes.
struct Cuff { float y, x, z, out, in, front, back, m; };
// Where a head of a muscle stands out when it is big or tense: height, angle, how tall, how wide (degrees), millimetres for both.
struct Swell { float y, deg, tall, wide, big, tense; };
inline Rings sleeveOf(const Body& b) {
    const Build B(b); const bool f = B.f;
    static const Cuff man[] = {
        {900, 90,-6,   76,  69,  86, 94, 1}, {830, 90,-5, 76, 73, 88, 95, 1}, {760, 94,-3, 74, 76, 85, 87, 1}, {700, 96,-1, 71, 73, 79, 78, 1}, {640, 96,1, 63, 65, 68, 67, .9f},
        {580, 95.5f,1, 56.5f,58.5f,58,58,.6f}, {540, 95,1, 51, 53, 55, 51, .3f}, {500, 95,-1, 47, 47, 56, 48, .2f}, {460, 95,-6, 47, 45, 46, 51, .3f}, {420, 95.5f,-14, 52, 50, 48, 58, .8f},
        {370, 95.5f,-18, 56, 54, 51, 59, 1}, {320, 94.5f,-17, 51, 50.5f, 48, 56, 1}, {270, 94,-13, 41.5f,41.5f,42,46,.9f}, {210, 93,-8.5f, 35, 34, 36, 39, .5f}, {150, 93,-5, 30.5f,30,34,37.5f,.2f}, {110, 94,-4, 31.5f,31.5f,33,40,.1f}, {80, 94.5f,-4, 34,33.5f,35,42,.1f} };
    static const Swell heads[] = {
        {735,0,75,24, 5,4}, {585,-52,42,34, 7,5}, {680,62,70,34, 6,4}, {720,158,80,30, 6,4}, {720,205,80,26, 5,3},        // rectus; the drop of the inner vastus; outer vastus; biceps; the inner hamstrings
        {385,214,52,32, 6,5}, {405,146,46,30, 5,4}, {380,40,60,26, 3,2.5f},                                              // the two heads of the calf; the front of the shin
        {285,185,34,60, 0,-2.5f}, {840,0,40,60, 0,-2}, {606,0,16,26, -2,-3} };                                          // a tense belly draws up from its tendon
    std::vector<Ring> r; for (const Cuff& c : man) {
        const float up = saturate((c.y - 560)/300.f), y = B.slide(c.y), top = Build::smooth(740, 880, c.y), big = B.big(c.y)*(1 - .7f*top), s = B.size(c.y), k = 1 + (s-1)*c.m*(s > 1 ? 1 - .5f*top - .35f*std::exp(-sq((c.y-425)/28)) : 1.f) - (f ? (1-c.m)*.035f : 0) + (B.bone-1)*(1-c.m)*.7f;
        const float dry = 2.f*B.old*(1-c.m); const float in = c.in + (f ? 7.f : 4.f)*std::exp(-sq((c.y-800)/75));      // the thighs nearly meet at the top
        Ring q{y, c.x + (f ? 4*up : 0) + 6*up*big, c.z - 2*up*big, {}};             // big thighs go outwards and back, not into each other
        for (int i = 0; i < 12; ++i) { const float a = i*kPi/6, x = std::sin(a), z = std::cos(a); q.r[i] = k/std::sqrt(sq(x/(x > 0 ? c.out : in)) + sq(z/(z > 0 ? c.front : c.back))) - dry;
            for (const Swell& w : heads) { float d = std::fabs(i*30.f - w.deg); while (d > 180) d = std::fabs(d - 360); q.r[i] += (w.big*big + w.tense*B.tense(c.y))*std::exp(-sq((c.y-w.y)/w.tall) - sq(d/w.wide)); }
            if (x < -.01f) q.r[i] = std::min(q.r[i], (q.x - kMidline)/-x); }
        r.push_back(q); }
    return Rings(r, 8.f);
}

inline void flesh(Body& b) {
    const Build B(b); const bool fem = B.f; Flesh F; F.a->ridge = [B](float y) { return (3.5f*B.big(y*1000) + 1.5f*B.tense(y*1000))*.001f; }; F.a->sleeve = std::make_unique<Rings>(sleeveOf(b)); F.a->sleeve->endless = true; F.a->top = .885f; F.a->low = .165f; const Rings& C = *F.a->sleeve;
    static const std::set<std::string> own = [] { std::set<std::string> o = {"femur","patella_bone","tibia","fibula","talus","calcaneus","navicular","cuboid"}; return o; }();
    for (const Part& p : b.parts) if (p.side == 1 && p.layer == Layer::Bone && (own.count(p.name) || !p.name.compare(0,4,"toe_") || !p.name.compare(0,10,"metatarsal") || !p.name.compare(0,9,"cuneiform") || p.name == "hip_bone")) F.a->bones.push_back(p);
    // grow: a bead of the typical leg made this person's: bellies thicken and move away from the middle of the limb, tendons only move.
    bool sliding = false; auto grow = [&](Bead q, float y, float wide, float thick) { const float w = Build::belly(std::min(wide,thick)), s = 1 + (B.size(y)-1)*w; q.rx = wide*.001f*s; q.rz = thick*.001f*s*(1 + .10f*B.big(y)*w); return q; };
    // W: a place on the limb by height, angle round the sleeve's middle and distance from it, broad side along the skin.
    auto W = [&](float y, float deg, float r, float wide, float thick) { if (sliding) y = B.slide(y); const Vec3 c = C.middle(y*.001f); const float a = deg*kPi/180, m = 1 + (B.size(y)-1)*Build::belly(std::min(wide,thick)); return grow(Bead{ c + Vec3(std::sin(a),0,std::cos(a))*(r*.001f*m), 0, 0, Vec3(std::cos(a),0,-std::sin(a)) }, y, wide, thick); };
    // D: the same by its depth under the sleeve.
    auto D = [&](float y, float deg, float depth, float wide, float thick) { if (sliding) y = B.slide(y); const Vec3 c = C.middle(y*.001f); const float a = deg*kPi/180; return Bead{ c + Vec3(std::sin(a),0,std::cos(a))*(C.reach(y*.001f, deg) - depth*.001f), wide*.001f, thick*.001f, Vec3(std::cos(a),0,-std::sin(a)) }; };
    // P: a place in space (millimetres); E: at a landmark plus a step.
    auto P = [&](float x, float y, float z, float wide, float thick, Vec3 w = kX) { if (fem && y < 120 && wide < 5) { wide *= .87f; thick *= .87f; }      // a woman's cords on the foot are finer
        if (sliding) y = B.slide(y);
        const float up = Build::smooth(70, 115, y), k = lerpf(B.foot, (fem ? .95f : 1.f)*(1 + (B.bone-1)*.8f), up); Vec3 p = mm(95+(x-95)*k, B.arch(x,y,z), z);
        if (y > 170) { const Vec3 c = C.middle(y*.001f); const float m = (std::max(1.f, B.size(y))-1)*.7f*Build::belly(std::min(wide,thick)); p.x += (p.x-c.x)*m; p.z += (p.z-c.z)*m; } return grow(Bead{ p, 0, 0, w }, y, wide, thick); };
    // Line: the rope through the beads. A tense belly gathers in its middle and leaves its ends, at the same volume.
    auto Line = [&](std::vector<Bead> k, bool flat = false) { float at = 0, sum = 0, V = 0, N = 0; auto fat = [](const Bead& q) { return Build::belly(std::min(q.rx,q.rz)*1000); };
        for (const Bead& q : k) { const float w = fat(q)*q.rx*q.rz; at += w*q.p.y; sum += w; } const float t = flat || sum <= 0 ? 0 : B.tense(at/sum*1000); if (t <= 0) return Rope(k, flat); at /= sum; float half = .03f; for (const Bead& q : k) if (fat(q) > .3f) half = std::max(half, std::fabs(q.p.y-at));
        const std::vector<Bead> was = k; for (size_t i = 0; i < k.size(); ++i) { const float w = fat(k[i]), s = 1 + t*w*(.13f - .34f*sq(saturate(std::fabs(k[i].p.y-at)/half))); k[i].rx *= s; k[i].rz *= s; }
        for (size_t i = 0; i + 1 < k.size(); ++i) { const float l = length(k[i+1].p-k[i].p); V += l*(was[i].rx*was[i].rz + was[i+1].rx*was[i+1].rz); N += l*(k[i].rx*k[i].rz + k[i+1].rx*k[i+1].rz); }
        const float even = std::sqrt(V/N); for (Bead& q : k) { const float s = 1 + (even-1)*fat(q); q.rx *= s; q.rz *= s; } return Rope(k); };
    auto E = [&](const char* m, float x, float y, float z, float wide, float thick, Vec3 w = kX) { return Bead{ b.at(m) + mm(x,y,z), wide*.001f, thick*.001f, w }; };
    // On: a bead laid on the bone nearest to it, its middle `lift` millimetres over the surface.
    auto On = [&](Bead q, float lift) { const Flesh::All& a = *F.a; for (int i = 0; i < 4; ++i) { const float d = Flesh::bone(a, q.p), h = 5e-4f; if (d > .019f) break; const Vec3 n = normalizeSafe(Vec3(Flesh::bone(a, q.p+Vec3(h,0,0))-Flesh::bone(a, q.p-Vec3(h,0,0)), Flesh::bone(a, q.p+Vec3(0,h,0))-Flesh::bone(a, q.p-Vec3(0,h,0)), Flesh::bone(a, q.p+Vec3(0,0,h))-Flesh::bone(a, q.p-Vec3(0,0,h))), kX); q.p = q.p + n*(lift*.001f - d); } return q; };
    const int *thigh = b.rig.thigh, *calf = b.rig.calf, *foot = b.rig.foot, *toe = b.rig.toe; const Vec3 side(0,0,1), slant = normalize(Vec3(1,0,1)), slantB = normalize(Vec3(1,0,-1)), slantUp = normalize(Vec3(0,1,1));

    // ---------------------------------------------------- front of the thigh
    F.add("rectus_femoris", calf, { Line({ (b.marks.count("aiis") ? E("aiis",0,0,2,6,4) : E("asis",0,-30,-12,6,4)), W(910,14,62,14,10), W(850,8,70,21,13), W(780,4,68,26,15), W(700,2,62,25,15), W(630,0,54,19,11), W(580,0,48,14,5), E("patella",0,30,-1,12,3) }) }, 7);
    F.add("quadriceps_tendon", calf, { Line({ W(603,0,52,9,2.4f), W(585,0,50.5f,13,2.8f), E("patella",0,28,2,15,3.2f), E("patella",0,15,5,14,2.8f) }, true) }, 0, false, Layer::Tendon);
    F.add("vastus_lateralis", calf, { Line({ E("trochanter",-4,-28,10,8,6,side), W(850,72,62,22,11), W(780,68,58,34,18), W(700,58,52,38,20), W(630,52,47,31,17), W(580,45,43,20,11), E("patella",19,16,0,8,4) }),
                                      Line({ E("gluteal_tuberosity",3,0,-1,6,5,side), W(780,102,56,22,14), W(700,100,50,24,15), W(630,92,44,20,13), W(585,76,42,14,9) }) }, 12);
    F.add("vastus_medialis", calf, { Line({ P(120,868,4,7,5), W(815,-12,42,15,11), W(765,-26,50,19,14), W(700,-36,50,22,17), W(630,-48,47,24,18), W(585,-52,44,24,16), W(550,-48,41,17,10), E("patella",-19,2,0,9,4) }) }, 12);
    F.add("vastus_intermedius", calf, { Line({ P(134,882,12,9,5), P(130,800,28,24,10), P(120,720,33,27,11), P(108,640,31,23,10), P(98,585,25,17,7), E("patella",0,22,-7,13,2.5f) }) }, 9);
    F.add("patellar_ligament", calf, { Line({ E("patella",0,-12,6,11,2.6f), E("patella",0,-24,4,12,2.8f), On(E("tibial_tuberosity",0,18,4,12,3),2.6f), On(E("tibial_tuberosity",0,0,1,10,2.8f),1.6f) }, true) }, 0, false, Layer::Tendon);
    F.add("iliotibial_tract", calf, { Line({ D(890,92,2,7,2.8f), D(868,92,1,14,3.1f), D(800,90,1,16,3.1f), D(700,88,1,15,3.1f), D(610,84,1,12,3.1f), D(550,76,1,9.5f,3.1f), D(505,64,1,8,3.1f), P(125,480,18,7,3,slantB), On(E("gerdy",0,0,1,6,3,slantB),2) }, true) }, 0, false, Layer::Tendon);
    F.add("knee_ligaments", calf, { Line({ E("femur_lat",-1,2,-3,4,2.5f,side), E("femur_lat",0,-20,-8,3.2f,2.5f,side), E("fibula_head",0,5,2,3,2.5f,side) }, true), Line({ E("femur_med",0,2,4,5,2.5f,side), E("femur_med",1,-20,4,5,2.5f,side), On(P(61,473,1,4.5f,2.5f,side),1.6f) }, true) }, 0, false, Layer::Tendon);
    F.add("sartorius", calf, { Line({ E("asis",0,-4,0,6,4), W(940,8,78,12,6), W(880,-14,80,17,8), W(810,-36,78,20,8), W(740,-58,73,20,9), W(670,-80,66,19,9), W(600,-98,58,18,9), W(540,-108,52,15,8), P(52,500,-15,10,4.5f,side), P(51.5f,486,-13,8,3.8f,side), On(P(56,472,-8,6.5f,3.4f,slantUp),3.4f), On(P(60.5f,466,5,6,2.8f,slantUp),2.8f), On(P(68.5f,456,12.5f,5,2.6f,kY),2.6f), On(E("pes_anserinus",0,5,1,4.4f,2.4f,kY),2.3f) }) }, 5);
    // ---------------------------------------------------- inner thigh
    F.add("gracilis", calf, { Line({ E("pubis",3,-12,-8,12,4,side), W(860,-94,66,20,7), W(800,-100,69,19,8), W(720,-106,67,16,8), W(640,-114,61,12,8), W(570,-120,55,7,6), P(51,510,-22,4.4f,3.6f,side), P(53,482,-19,4,3.2f,side), On(P(59,460,-5,4,2.8f,slantUp),2.8f), On(P(67,446,7,4,2.6f,kY),2.6f), On(E("pes_anserinus",-1,-5,0,4,2.4f,kY),2.3f) }) }, 5);
    F.add("adductors", thigh, { Line({ E("pubis",4,-3,0,8,6), W(860,-46,56,22,14), W(800,-60,48,26,17), W(750,-68,44,22,15), P(108,705,1,18,8,side), P(112,670,0,14,4,side) }),                                   // longus
                                Line({ E("pubis",3,-10,-10,8,6), W(850,-70,36,24,15), P(112,800,0,16,8,side), P(121,790,-4,14,4,side) }),                                     // brevis
                                Line({ E("ischium",-10,14,24,12,7,side), W(840,-112,46,28,18), W(780,-116,38,28,18), P(104,730,-8,22,14,slant), P(112,690,-4,16,6,side) }),             // magnus, the fan
                                Line({ E("ischium",-3,3,8,9,7), W(820,-134,48,22,16), W(740,-118,46,22,16), W(660,-108,42,18,13), W(590,-104,40,9,7), E("femur_med",4,18,-7,4,3.4f) }) }, 12);         // magnus, down to its tubercle
    // ---------------------------------------------------- back of the thigh
    F.add("biceps_femoris", calf, { Line({ E("ischium",3,0,-2,6,5), W(820,166,58,17,11), W(750,154,60,23,17), W(670,146,55,22,17), W(600,138,51,17,13), W(550,131,49,11,9), D(510,122,4-3.5f*B.thighT,5.5f,4.6f), E("fibula_head",3,8,-5,4.6f,3.6f,side), E("fibula_head",0,-2,-1,4,3,side) }),
                                    Line({ P(114,730,-8,8,6), W(660,138,34,15,10), W(600,134,42,15,11), W(550,130,46,10,8) }) }, 12);
    F.add("semitendinosus", calf, { Line({ E("ischium",0,-2,-5,6,5), W(820,192,61,18,11), W(750,190,67,19,14), W(680,192,62,16,12), W(620,198,58,9,8), D(565,206,5-3*B.thighT,4.4f,4), D(520,222,4.5f-3.5f*B.thighT,4,3.6f), P(54,484,-27,4,3.2f,side), P(56,460,-19,4,3.2f,side), On(P(61.5f,445,-6,4,2.8f,slantUp),2.8f), On(P(68,434,5,4,2.6f,kY),2.6f), On(E("pes_anserinus",-2,-15,-1,4,2.4f,kY),2.3f) }) }, 8);
    F.add("semimembranosus", calf, { Line({ E("ischium",3,1,2,6,4), W(820,206,50,16,9), W(750,212,50,21,14), W(680,212,52,25,17), W(610,212,50,25,17), W(560,214,48,18,13), W(520,219,46,10,8), P(69,484,-27,7,5), P(70,466,-23,6,3.4f) }) }, 12);

    // ---------------------------------------------------- calf
    sliding = true;                                                                                                                                 // a full calf reaches lower
    F.add("gastrocnemius", foot, { Line({ P(76,528,-29,8,4), W(490,204,42,13,9), W(440,214,46,20,14), W(390,216,47,26,16), W(340,214,45,25,14), W(296,207,44,19,9.5f), W(268,204,42,12,6), P(85,243,-46,6,3.4f) }),                                  // inner head, the lower one
                                   Line({ P(114,528,-29,8,4), W(490,157,41,12,9), W(445,148,45,18,13), W(400,144,47,23,15), W(355,147,46,20,12), W(328,158,44,14,7.4f), W(303,167,45,11,5.8f), P(100,281,-55.5f,6,3) }) }, 5);
    F.add("soleus", foot, { Line({ E("fibula_head",-4,-10,-8,7,5), P(116,420,-31,17,10), P(116,360,-37,24,13), P(110,300,-37,21,12), P(104,240,-33,16,10), P(98,180,-31,9,7), P(96,140,-31,5,4) }),
                            Line({ P(80,446,-18,10,7), P(66,395,-23,18,14,slantB), P(67,330,-28,21,15,slantB), P(77,270,-32,18,12), P(87,215,-32,13,9), P(93,165,-31,7,5) }) }, 9);
    Body plain; plain.who.female = fem; const Rings typical = sleeveOf(plain); auto Back = [&](float x, float y, float z, float wide, float thick) { Bead q = P(x,y,z,wide,thick); const float h = q.p.y; q.p.z -= std::max(-.004f, C.reach(h,180) - C.middle(h).z - typical.reach(h,180) + typical.middle(h).z); return q; };      // the upper end lies on the calf, however thick that is
    F.add("achilles", foot, { Line({ Back(99.5f,276,-54.5f,11,2.4f), Back(94.5f,240,-50.5f,12.5f,2.8f), Back(94.5f,190,-45.5f-2*B.calfT,9.5f,3.6f), P(94.5f,130,-41.5f-3*B.calfT,6.8f,4.2f), P(95,85,-46,7.5f,3.8f), On(P(95.5f,56,-55,8.5f,3),2.6f), On(E("heel",0,6,0,9.5f,2.8f),1.8f), On(E("heel",0,-3,0,9,2.4f),.4f) }, true) }, 0, false, Layer::Tendon);
    sliding = false;
    F.add("tibialis_anterior", foot, { Line({ P(114,458,14,6,4), P(114,425,16,13,10), P(110,370,16,15,13), P(106,310,16,13,12), P(100,250,17,10,9), P(91,190,21,6.4f,5.4f), P(83,130,25,4.6f,3.2f), P(76,96,33,4.6f,2.8f), P(67,63,50,4,2.4f), P(60.5f,42,63,4,2.4f,side), P(60,30,70,3.6f,2.4f,side) }) }, 7);
    F.add("extensor_digitorum_longus", toe, [&] { std::vector<Rope> r = { Line({ E("fibula_head",-3,-8,11,4,4), P(125,420,6,9,9,side), P(124,360,5,10,10,side), P(120,290,5,10,10,side), P(113,220,9,9,8), P(106,160,17,8,5.4f), P(102,120,25,7,3.4f), P(99,90,35,6,2.6f) }),
                                                                       Line({ P(113,300,6,6,5,side), P(106,230,8,7,6), P(98,170,18,6,4), P(90,120,27,4,3), P(85,92,35,3.4f,2.6f), P(74,64,64,3,2.4f), On(P(68,44,108,3,2.4f),2.2f), On(P(66,35.5f,142,3.4f,2.4f),2.2f), On(P(67.5f,30,162,3.6f,2.4f),2.1f), On(P(69.5f,25,182,3.4f,2.4f),1.9f) }) };      // the last one: extensor of the big toe
        for (int i = 1; i < 5; ++i) { const Vec3 *t = kToe[i], h = kMeta[i].b, m = kMeta[i].a; r.push_back(Line({ P(97.f+i,92,34,3,2.6f), P(lerpf(m.x,98,.4f),lerpf(m.y,70,.36f)+9,m.z-8,2.8f,2.5f), P((m.x+h.x)*.5f,(m.y+h.y)*.5f+10.5f,(m.z+h.z)*.5f,2.6f,2.4f), On(P(h.x,h.y+11,h.z-6,2.8f,2.4f),2.2f), On(P(t[0].x,t[0].y+8,t[0].z+8,2.8f,2.4f),2.2f), On(P(t[1].x,t[1].y+7,t[1].z,2.8f,2.4f),2.1f), On(P(t[2].x,t[2].y+6,t[2].z+1,2.8f,2.3f),1.9f) })); }
        return r; }(), 6);
    F.add("peroneus", foot, { Line({ E("fibula_head",0,-8,1,5,4,side), P(131.5f,420,-14,10,7,side), P(130.5f,350,-16,12,7.4f,side), P(127,280,-17,11,6.6f,side), P(123.5f,210,-19,8,5.6f,side), P(121.5f,150,-20,6,4.4f,side), P(120,105,-23,4.6f,3.6f,side), P(121.5f,72,-20,3.8f,3.2f,side), P(123.5f,50,-4,3.4f,2.8f,kY), P(128,36,22,3.2f,2.6f,kY), P(132.5f,30,47,3.4f,2.6f,kY) }),
                              Line({ P(121.5f,72,-20,3,2.8f,side), P(121,38,-2,3,2.6f,kY), P(125.5f,25,30,3,2.6f,kY), P(117,18.5f,45,3.6f,2.2f), P(95,20,56,3.6f,2.1f), P(74,22,70,4,2.2f) }) }, 6, false);           // the long one, under the foot
    F.add("tibialis_posterior", foot, { Line({ P(108,440,-12,7,4), P(108,380,-14,14,9), P(106,310,-16,14,9), P(103,250,-17,14,9), P(99,200,-19,13,9), P(94,150,-21,11,8), P(86,115,-23,7,5), P(73,95,-16,4.4f,3.4f,slantB), P(66.5f,75,-6,4,3,side), P(63.5f,58,14,4,2.8f,kY), P(59,45,34,4,2.6f,kY), P(58.5f,41,46,4,2.4f,kY) }),
                                       Line({ P(76,440,-12,8,6), P(68,385,-9,12,9,side), P(70,325,-9,12,9,side), P(76,260,-13,12,9), P(80,200,-17,10,7), P(78,150,-19,8,6), P(76,110,-21,5,4.4f), P(77,85,-24,4,3.4f), P(77,60,-15,4,3.2f), P(77,36,8,5,3.6f), P(84,29,40,6,3.6f) }) }, 7);              // the long flexors of the toes beside it, on into the sole

    // ---------------------------------------------------- foot
    F.add("extensor_brevis", toe, [&] { std::vector<Rope> r = { Line({ P(109,46,16,6,3), P(109,51,30,11,5), P(104,53,48,12,4.5f), P(98,53,64,10,3) }) };
        for (int i = 0; i < 4; ++i) { const Vec3 h = kMeta[i].b, t = kToe[i][0], m = kMeta[i].a; r.push_back(Line({ P(101-2.f*(3-i),54.5f,58,4,2.8f), P(lerpf(m.x,h.x,.3f)+(i ? 6.f : 7.f),lerpf(m.y,h.y,.3f)+(i ? 9.f : 11.f),lerpf(m.z,h.z,.3f),2.8f,2.4f), P(h.x+(i ? 6.f : 8.f),h.y+(i ? 8.f : 9.f),h.z-8,2.6f,2.4f), P(t.x+(i ? 3.f : 5.f),t.y+(i ? 7.f : 9.5f),t.z+7,2.5f,2.3f) })); }
        return r; }(), 3, false);
    F.add("foot_sole", toe, [&] { std::vector<Rope> r = {
            Line({ P(94,13,-38,9,2.6f), P(95,17,-12,11,5), P(99,22,22,12,6), P(100,21.5f,58,13,5), P(99,14.5f,95,18,3.8f), P(98,11,112,19,2.4f) }),                        // short flexor and the tough sheet over it
            Line({ P(84,17,-40,5,4), P(77,26,-16,7.5f,7), P(71,32,18,7,6.5f), P(67,31,52,6.5f,5.5f), P(62,22,95,6.5f,5.5f), P(58,17,130,4,4), P(59,16,152,3.6f,3.4f) }),       // along the inner edge to the big toe
            Line({ P(106,16,-40,5,4), P(114,18,-12,7,6), P(122,17,22,7,6.5f), P(130,15.5f,60,6,5.5f), P(134,13.5f,95,5,4.5f), P(135,14,122,3.4f,3.6f) }),                // along the outer edge to the little toe
            Line({ P(95,30,-14,8,6), P(94,31,18,11,7), P(93,29,45,12,6), P(94,24,75,14,6) }),                                                                    // quadratus, deep
            Line({ P(82,30,72,7,5), P(76,23,96,10,8), P(74,18,122,7,5), P(72,16,146,4,3.4f) }) };                                                                // short flexor and adductor of the big toe
        for (int i = 0; i < 5; ++i) { const Vec3 h = kMeta[i].b; r.push_back(Line({ P(98+(h.x-98)*.55f,12,98,5,2.6f), P(98+(h.x-98)*.85f,10,118,4.4f,2.8f), P(h.x,8,h.z-4,4,2.6f), P(kToe[i][0].x,8.4f,kToe[i][0].z+6,3.4f,2.4f) })); }      // its slips to the toes
        for (int i = 0; i < 4; ++i) { const Vec3 a = lerp(kMeta[i].a, kMeta[i+1].a, .5f), c = lerp(kMeta[i].b, kMeta[i+1].b, .5f); auto at = [&](float t, float up, float w, float h) { const Vec3 q = lerp(a,c,t); return P(q.x,q.y+up,q.z,h,w,kY); }; r.push_back(Line({ at(.18f,-2,3,5), at(.4f,0,5,7.5f), at(.62f,0,5,7), at(.86f,0,3,4) })); }        // between the metatarsals
        return r; }(), 3.5f, false);
    std::vector<Baked::Job> jobs = F.jobs();
    // ---------------------------------------------------- pads of fat that belong to the joints: behind the kneecap and in the hollow of the knee, before the achilles
    const Rings& c = C; auto pad = [&](const char* n, const int bone[2], float y0, float y1, float under, float front = 1.f) { Vec3 lo(1e9f,y0-.004f,1e9f), hi(-1e9f,y1+.004f,-1e9f); for (int i = 0; i <= 8; ++i) { const float y = lerpf(y0,y1,i/8.f); const Vec3 m = c.middle(y); float r = 0; for (int k = 0; k < 12; ++k) r = std::max(r, c.reach(y,k*30.f)); r += .004f; lo.x = std::min(lo.x,m.x-r); lo.z = std::min(lo.z,m.z-r); hi.x = std::max(hi.x,m.x+r); hi.z = std::max(hi.z,m.z+r); }
        jobs.push_back({n, Layer::Fat, bone, Flesh::rest(F.a, y0, y1, under, front), lo, hi, .002f, .0022f}); };
    pad("knee_pad", calf, .455f, .600f, .0100f); pad("achilles_pad", foot, .060f, .230f, .007f, -.012f);
    pad("thigh_septa", thigh, .600f, .800f, .012f); pad("calf_septa", calf, .230f, .462f, .010f, -.006f);                    // and the fat with the vessels between the bellies
    Baked::into(b, jobs);
}
