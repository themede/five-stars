// leg_foot.inl - the 26 bones of the foot. Included by leg.h inside anat::leg.
// Placed bone by bone from the shape of a foot 26.5 cm long: heel and the heads of
// the metatarsals carry, the inner arch stands high (navicular 40 mm up), the
// bases of the metatarsals form the cross arch. The bones stop 10 mm above the
// floor: the pad of the sole and the skin are under them.
struct Foot {
    float g; const Build* w;                              // breadth; the arch comes from the person
    Vec3 p(float x, float y, float z) const { return mm(95 + (x-95)*g, w->arch(x,y,z), z); }
    Vec3 p(const Vec3& a) const { return p(a.x, a.y, a.z); }
};
// Long bone from a to b (joint faces): base, waist, head. Radii: across, through.
inline void ray(Form& q, const Vec3& a, const Vec3& b, float bx, float bz, float waist, float hx, float hz, float arch = 0) {
    const float len = length(b-a)*1000; const Vec3 d = (b-a)*(1000/len), up = normalize(cross(d, kX)*-1.f); const Vec3 u = up.y < 0 ? up*-1.f : up;
    const float lb = std::min(bz*.85f, len*.24f), lh = std::min(hz*.95f, len*.24f);
    q.egg(a + d*(lb*.001f), bx, lb, bz, 5, false, kX, d); q.egg(b - d*(lh*.001f), hx, lh, hz, 5, false, kX, d);
    const Vec3 m = lerp(a,b,.52f) + u*(arch*.001f); const float w = waist*.001f;
    q.rope({ {a + d*(lb*.0011f), bx*.00078f, bz*.00078f, kX}, {lerp(a,b,.32f) + u*(arch*.0008f), w*1.22f, w*1.22f, kX}, {m, w, w, kX}, {lerp(a,b,.75f) + u*(arch*.0006f), w*1.16f, w*1.14f, kX}, {b - d*(lh*.0011f), hx*.00078f, hz*.00078f, kX} }, 6);
}
struct RayAt { Vec3 a, b; float bx, bz, waist, hx, hz; };
// Joint faces of the five metatarsals and of the toes, millimetres.
inline const RayAt kMeta[5] = {
    { {69,39,74},    {65.5f,23,147},  9.2f,13, 6.4f, 10.2f,10 },
    { {84.5f,48.5f,69.5f}, {85.5f,18.5f,153}, 7,9.5f, 4.1f, 6.2f,8 },
    { {98,45,71.5f}, {101,18,147.5f}, 6.6f,9.5f, 3.9f, 6,7.8f },
    { {110.5f,36,58.5f}, {115.5f,17.5f,137}, 6.6f,8.6f, 3.8f, 5.9f,7.6f },
    { {122.5f,28,56},    {129.5f,17,123},  7.6f,7.6f, 4.0f, 5.9f,7 },
};
inline const Vec3 kToe[5][4] = {                         // joints of each toe, from the metatarsal to the tip
    { {65.5f,21,148.5f}, {68.5f,18.5f,176}, {70.5f,15,198}, {0,0,0} },
    { {85.8f,19.5f,154.5f}, {87,22.5f,178}, {87.5f,17,190}, {87.7f,11.5f,200} },
    { {101.2f,19,149}, {102,21.5f,171}, {102,16,181.5f}, {101.8f,11.5f,191} },
    { {115.5f,18.5f,138.5f}, {115.3f,20.5f,159}, {114.5f,15.5f,168.5f}, {113.8f,11.5f,177.5f} },
    { {129.3f,17.5f,124.5f}, {127.6f,18,143.5f}, {126.4f,14.5f,152}, {125.2f,11.5f,160.5f} },
};
inline void footBones(Body& b) {
    const Build B(b); const float D = B.deep; const Foot F{ B.foot, &B }; const float g = F.g; const int* foot = b.rig.foot; const int* toe = b.rig.toe;
    const Vec3 headX = normalize(Vec3(.93f,0,.36f));     // the head of the talus looks forwards and inwards
    {   // ---- talus: pulley, neck, head
        const Foot F{ (B.f ? .93f : 1.f)*lerpf(B.bone, B.foot/(B.f ? .93f : 1.f), .3f), &B }; const float g = F.g;       // it sits in the fork of the ankle, so it goes with the shin
        Form q; q.drum(F.p(94,75,2), kX, 19.6f, 15.4f*g, 4.5f, 4); q.egg(F.p(94,61.5f,0), 18*g, 11.5f, 21, 5);
              q.egg(F.p(111,62,1), 7*g, 6.5f, 9, 5); q.egg(F.p(90,60.5f,-21), 7, 4.5f, 6, 5);                              // outer and hind process
        q.bar(F.p(90,64,15), F.p(83,57,29), 12, 10.5f, 6); q.egg(F.p(81.5f,55,33), 13.2f*g, 11.2f, 10, 4, false, headX);
        q.egg(F.p(104,51,20), 8, 8, 10, 6, true); q.into(b, "talus", foot);
    }
    {   // ---- calcaneus: tuber behind, neck in front, shelf on the inside
        Form q; auto k = [&](float x, float y, float z, float rx, float rz) { return Bead{F.p(x,y,z), rx*.001f*g, rz*.001f, kX}; };
        q.rope({ k(96.5f,36.5f,-37,13,17.5f), k(97.5f,35.5f,-24,11.5f,15.5f), k(100.5f,34.5f,-4,11.5f,14), k(106,33,9,11.5f,11.5f) }, 4);
        q.egg(F.p(96,35,-42), 13*g, 20.5f, 13, 6); q.egg(F.p(89.5f,19,-40), 9*g, 8.5f, 14, 10); q.egg(F.p(103.5f,19.5f,-40), 7*g, 7.5f, 12, 10);
        q.egg(F.p(100.5f,43.5f,-3), 12*g, 6.5f, 13, 5, false, kX, normalize(Vec3(0,.90f,.43f)));                     // the face under the talus slopes forward
        q.bar(F.p(92,43,8), F.p(77.5f,44.5f,10), 5.5f, 4.6f, 5);                                                      // sustentaculum
        q.block(F.p(107.5f,33,12), 11.5f*g, 11.5f, 9.8f, 7, 8); q.egg(F.p(113.5f,33,-4), 3.5f, 4, 4, 4);                // face for the cuboid; peroneal tubercle
        q.egg(F.p(83,26,-14), 7, 10, 24, 6, true); q.into(b, "calcaneus", foot);
    }
    {   // ---- navicular: a boat, hollow behind, with its knob on the inside
        Form q; q.egg(F.p(79.5f,49.5f,46.5f), 18.5f*g, 13.5f, 7.6f, 3, false, headX); q.egg(F.p(65,43.5f,42.5f), 7, 8, 7.5f, 7);
        q.egg(F.p(81.5f,55,33), 14.4f*g, 12.4f, 11.2f, 2, true, headX); q.into(b, "navicular", foot);
    }
    {   // ---- cuneiforms: three wedges, the first broad below, the others broad above
        Form a; a.block(F.p(69.5f,39,63), 8*g, 14, 10, 6, 3); a.egg(F.p(68,29.5f,63), 8.6f*g, 8.5f, 10, 7); a.into(b, "cuneiform_1", foot);
        Form c; c.block(F.p(84.2f,51.5f,61.6f), 6.7f*g, 7, 7.2f, 4, 3); c.block(F.p(84.8f,44,61.6f), 4.2f*g, 8, 6.8f, 3.4f, 6); c.into(b, "cuneiform_2", foot);
        Form d; d.block(F.p(98,49,61.2f), 6.4f*g, 7, 9.6f, 4, 3); d.block(F.p(97.6f,41,61), 4.4f*g, 8, 8.6f, 3.6f, 7); d.into(b, "cuneiform_3", foot);
    }
    {   // ---- cuboid: long inside, short outside, a groove below for the peroneal tendon
        Form q; q.block(F.p(113.5f,34,40.5f), 11.5f*g, 11.5f, 17, 7, 3); q.egg(F.p(114,25.5f,37), 10*g, 5, 9, 5);
        q.egg(F.p(127,34,53), 5, 14, 9, 4, true); q.bar(F.p(130,21,43), F.p(100,19,51), 3.4f, 3.4f, 3, true); q.into(b, "cuboid", foot);
    }
    for (int i = 0; i < 5; ++i) {
        const RayAt& r = kMeta[i]; const std::string n = std::to_string(i+1); Form q; ray(q, F.p(r.a), F.p(r.b), r.bx*g, r.bz*D, r.waist*g, r.hx*g, r.hz*D, i ? 2.f : 1.2f);
        if (!i) { q.egg(F.p(60.5f,14.6f,136), 4.4f*g, 4.2f, 6, 2.5f); q.egg(F.p(70.5f,14.6f,136), 4.2f*g, 4.2f, 5.6f, 2.5f); }      // sesamoids
        else q.egg(F.p(r.b) + mm(0,-3.5f,-9), 5*g, 4.6f, 6.5f, 4);                                                  // the head reaches back under the bone
        if (i == 4) q.bar(F.p(125.5f,26.5f,63), F.p(130,24.5f,50), 6.6f*g, 4.8f*g, 7);                                           // knob on the outer edge
        q.into(b, "metatarsal_" + n, foot);
        const int joints = i ? 3 : 2; static const float W[5] = { 9.4f, 5.8f, 5.5f, 5.3f, 5.1f }; const float w = W[i]*g;
        for (int j = 0; j < joints; ++j) {
            const Vec3 A = F.p(kToe[i][j]), B_ = F.p(kToe[i][j+1]), d = normalize(B_-A), a = A + d*(j ? .0007f : 0.f), c = B_ - d*.0007f; Form t; const float s = j == 0 ? 1.f : j == 1 && i ? .88f : (i ? .74f : .95f);
            if (j + 1 < joints) ray(t, a, c, w*s, w*s*.92f, w*s*(i ? .66f : .74f), w*s*.88f, w*s*.76f, j ? 0.f : .8f);
            else { ray(t, a, c, w*s, w*s*.78f, w*s*.5f, w*s*.62f, w*s*.42f); t.egg(c - d*(w*s*.00036f), w*s*.80f, w*s*.40f, w*s*.36f, 2, false, kX, d); }      // the tip spreads under the nail
            t.into(b, "toe_" + n + "_" + std::to_string(j+1), toe);
        }
    }
}
