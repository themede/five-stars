// arm_hand.inl - the 27 bones of the hand. Included by arm.h.
// Everything hangs on handFrame() (src/anim/Hands.h): the centre of every knuckle
// is the joint the game bends the finger about. Millimetres here: d towards the
// back of the hand (+X), u down from the wrist joint, z towards the thumb.
struct Hand {
    const HandFrame& h; Vec3 wrist; float r, knob, gnarl;                                                                       // r: thickness against the man's
    explicit Hand(const Size& z) : h(handFrame(z.b.who.female)), wrist(z.b.at("j_wrist")), r(z.hand), knob(1 + .27f*z.old), gnarl(clampf(.7f*(z.b.who.v.boneThick - z.b.who.v.hands), -2, 2)) {}                 // knob: worn joints grow at their rims
    Vec3 at(float d, float u, float z) const { return wrist + Vec3(d*h.breadth, -u*h.size, z*h.breadth)*.001f; }
    Vec3 joint(int f, int j) const { return wrist + h.joint[f][j]; }
    Vec3 along(int f, int j) const { return normalize(h.joint[f][j+1] - h.joint[f][j]); }
    // away from the soft side, square to the bone that starts at joint j
    Vec3 back(int f, int j) const { return normalize(cross(along(f, j), h.flex[f])); }
    float thick(int f) const { static const float k[5] = { 1.12f, 1.f, 1.03f, .95f, .84f }; return k[f]*r; }
};
struct Wrist { std::vector<Lump> k; Shape all; };
inline Wrist wristOf(const Hand& a) {
    Wrist w; auto put = [&](float d, float u, float z, float rx, float ry, float rz, float lean, float e = 2.8f) { const float t = lean*DEG2RAD; w.k.emplace_back(a.at(d,u,z), Vec3(rx,ry,rz)*(.001f*a.r), e, Vec3(1,0,0), Vec3(0,std::cos(t),std::sin(t))); w.all.add(w.k.back(), .0005f); };
    put(-.5f,  5.5f,  9.0f, 7.6f, 7.2f, 9.0f, -30);     // 1 scaphoid
    put( .5f,  4.0f, -2.5f, 8.2f, 7.4f, 7.4f,   0);     // 2 lunate
    put( .0f,  9.5f,-13.5f, 6.6f, 7.4f, 6.8f,  20);     // 3 triquetrum
    put(-9.8f, 9.5f,-14.5f, 4.6f, 6.4f, 5.2f,   0, 2);  // 4 pisiform, a pea in front of it
    put(-6.0f,13.0f, 19.0f, 7.6f, 7.0f, 8.0f, -32);     // 5 trapezium, saddle for the thumb
    put( 1.5f,20.5f, 12.5f, 7.6f, 7.0f, 6.2f,   0);     // 6 trapezoid
    put( .8f, 18.0f,  2.2f, 8.6f,11.5f, 6.8f,   0);     // 7 capitate, the biggest
    put( .5f, 20.5f, -9.5f, 7.6f, 9.0f, 7.4f,  12);     // 8 hamate
    return w;
}
// A long bone of the hand from joint to joint: wide base, waist, two-knuckled head.
inline Shape longBone(Vec3 a, Vec3 c, Vec3 wide, Vec3 back, float base, float waist, float head, float arch, bool two) {
    const Vec3 d = normalize(c - a); const float l = length(c - a); auto P = [&](float t, float up) { return a + d*(l*t) + back*up; }; Shape s;
    s.add(Tube({ {P(0,0),base*.94f,base*.80f,wide}, {P(.10f,0),base,base*.82f,wide}, {P(.26f,.0004f+.4f*arch),lerpf(base,waist,.75f),lerpf(base,waist,.75f)*.84f,wide}, {P(.50f,.0006f+arch),waist,waist*.82f,wide}, {P(.74f,.0004f+.7f*arch),lerpf(waist,head,.45f),lerpf(waist,head,.45f)*.80f,wide}, {P(.93f,0),head*.88f,head*.70f,wide} }, 6), .001f);
    if (two) { for (float q : { -1.f, 1.f }) s.add(Tube({ {c + wide*(q*head*.36f) - back*.0003f,head*.70f,head*.70f,d}, {c + wide*(q*head*.46f) - back*.0003f,head*.67f,head*.67f,d} }, 2), .0012f); }   // a hinge: two wheels, a groove between
    else s.add(Lump(c, Vec3(head*.98f, head*1.02f, head*1.02f), 2, wide, d), .0015f);                              // a ball
    return s;
}
inline void handBones(Body& b, const Size& z, const Wrist& w) {
    const Hand a(z); const int* on = b.rig.hand; const float mm = .001f;
    // Neighbours meet halfway: each wrist bone gets the flat facets of its place in the mosaic.
    for (int i = 0; i < 8; ++i) { const auto k = std::make_shared<std::vector<Lump>>(w.k); const Lump& m = w.k[i]; const float r = m.reach(); Shape s;
        s.put(false, [k,i](const Vec3& p) { const float f = (*k)[i](p); float d = f; for (int j = 0; j < 8; ++j) if (j != i) d = smax(d, .5f*(f - (*k)[j](p)) + .00035f, .0020f); return d; }, m.c-Vec3(r,r,r), m.c+Vec3(r,r,r), .0005f);
        if (i == 7) s.add(Tube({ {a.at(-5,22,-9),.0042f*a.r,.0030f*a.r,Vec3(0,1,0)}, {a.at(-11,23,-7.5f),.0038f*a.r,.0024f*a.r,Vec3(0,1,0)} }), .002f);     // hook of the hamate
        s.give(b, "carpal_" + std::to_string(i+1), Layer::Bone, on); }
    static const float base[5][3] = { {0,0,0}, {2.5f,31.5f,14.5f}, {3.5f,32.5f,3.5f}, {1.5f,32,-7.0f}, {-1.5f,31,-16.0f} };
    std::vector<Shape> row;
    for (int f = 0; f < 5; ++f) {
        const float t = a.thick(f)*mm, kn = 1 + .5f*(a.knob - 1), kf = a.knob; const Vec3 from = f ? a.at(base[f][0], base[f][1], base[f][2]) : a.joint(0,0) + a.along(0,0)*(.004f*a.r), to = a.joint(f, f ? 0 : 1);
        const Vec3 d = normalize(to - from), bk = f ? normalize(Vec3(1,0,0) - d*d.x) : a.back(0,0), wide = normalize(cross(d, bk));
        Shape s = longBone(from, to, wide, bk, (f ? 6.1f : 7.0f)*t, (f ? 4.0f : 5.2f)*t, (f ? 7.3f : 7.0f)*t*kn, f ? .0012f : .0008f, false);
        if (f) s.add(Lump(from - d*(.001f*a.r), Vec3(7.2f,4.5f,5.3f)*t, 3, bk, d), .002f);                          // the base is a block
        s.fit(w.all, .0006f, .0030f); if (f > 1) s.fit(row.back(), .0005f, .0020f); row.push_back(s);
        s.give(b, "metacarpal_" + std::to_string(f+1), Layer::Bone, on);
        const int first = f ? 0 : 1, count = f ? 3 : 2; const float headOf = (f ? 7.3f : 7.0f)*t*kn; Shape last = s; float r0 = headOf;
        for (int n = 0; n < count; ++n) {
            const int j = first + n; const bool end = n == count-1; const Vec3 A = a.joint(f,j), C = a.joint(f,j+1), q = normalize(C - A), up = a.back(f,j), side = normalize(cross(q, up));
            const float bs = (n == 0 ? 7.2f*kn : (n == 1 ? 6.3f : 5.0f)*kf)*t, ws = (n == 0 ? 4.6f : 3.8f)*t, hd = (n == 0 ? 5.8f : 4.7f)*t*kf; Shape p;
            if (!end) p = longBone(A + q*(r0*.92f), C, side, up, bs, ws, hd, .0010f, true);
            else { const float bw = (f ? 5.1f : 6.4f)*t, bj = bw*kf; const Vec3 e = C - q*(.0030f*a.r);                           // the skin's tip is past the bone's
                p.add(Tube({ {A + q*(r0*.92f),bj,bj*.74f,side}, {A + q*(r0*.92f + .0028f),bj*.98f,bj*.70f,side}, {lerp(A,e,.56f),bw*.64f,bw*.48f,side}, {lerp(A,e,.76f),bw*.58f,bw*.40f,side}, {e - q*(bw*.55f),bw*.74f,bw*.36f,side}, {e - q*(bw*.28f),bw*.62f,bw*.28f,side} }, 6)); }
            p.fit(last, .0006f, .0034f); p.give(b, "phalanx_" + std::to_string(f+1) + "_" + std::to_string(n+1), Layer::Bone, on); last = p; r0 = hd*.72f;
        }
    }
}
