// arm_bones.inl - collarbone, shoulder blade, upper arm, forearm. Included by arm.h.

// The plane of the shoulder blade: u from the inner border outwards, v up, w away from the ribs.
struct Blade {
    Vec3 o, u, v, n;
    explicit Blade(const Body& b) { o = b.at("scapula_low"); const Vec3 t = b.at("scapula_top"), g(.148f,1.440f,-.010f); v = normalize(t - o); n = normalize(cross(t - o, g - o)); u = cross(n, v); }
    Vec3 at(float a, float c, float w = 0) const { return o + u*(a*.001f) + v*(c*.001f) + n*(w*.001f); }     // millimetres
    float bow(float a) const { return .0055f*std::sin(kPi*saturate(a/.095f)); }                                    // hollow towards the ribs
};
inline Shape humerusShape(const Size& z) {
    const float e = z.b.at("j_elbow").y, k = z.bone; const Vec3 j = z.b.at("j_shoulder"); auto P = [&](float x, float y, float d) { return z.B(x,y,d); };
    const Vec3 med = z.b.at("humerus_med"), lat = z.b.at("humerus_lat"); Shape s;
    s.add(Tube({ {P(.183f,j.y-.022f,-.001f),.0165f*k,.0160f*k}, {P(.1845f,j.y-.050f,0),.0128f*k,.0124f*k}, {P(.1845f,j.y-.100f,.001f),.0114f*k,.0110f*k}, {P(.182f,j.y-.160f,.001f),.0108f*k,.0106f*k},
                 {P(.178f,e+.062f,-.001f),.0128f*k,.0094f*k}, {P(.1755f,e+.036f,-.003f),.0190f*k,.0076f*k}, {P(.1745f,e+.018f,-.002f),.0255f*k,.0068f*k}, {P(.1745f,e+.006f,0),.0240f*k,.0066f*k} }));
    s.add(Tube({ {j,.0205f*k,.0205f*k}, {P(.184f,j.y-.022f,0),.0150f*k,.0145f*k} }), .006f);
    s.add(Lump(P(.1940f,j.y-.003f,-.004f), Vec3(.0095f,.0200f,.0155f)*k), .012f);                                   // greater tubercle
    s.add(Lump(P(.1850f,j.y-.009f,.0170f), Vec3(.0070f,.0140f,.0065f)*k), .010f);                                   // lesser tubercle
    s.add(Lump(j, Vec3(.0240f,.0240f,.0240f)*k), .0015f);
    s.cut(Tube({ {P(.1950f,j.y+.020f,.0155f),.0036f*k,.0036f*k}, {P(.1955f,j.y-.010f,.0165f),.0036f*k,.0036f*k}, {P(.1925f,j.y-.055f,.0140f),.0026f*k,.0026f*k} }), .003f);   // groove of the long head
    const float rough = .0010f*saturate(z.muscle(kShoulderMuscles) - 1);                                            // a strong muscle raises its crest
    s.add(Lump(z.b.at("deltoid_tuberosity") + Vec3(.0045f*k + rough,0,0), Vec3(.0040f,.0230f,.0055f)*k), .006f);
    s.add(Lump(med + Vec3(.0070f*k,.002f,0), Vec3(.0085f,.0075f,.0060f)*k), .010f);
    s.add(Lump(lat - Vec3(.0065f*k,-.003f,0), Vec3(.0065f,.0110f,.0060f)*k), .010f);
    s.cut(Lump(P(.1680f,e+.0180f,-.0140f), Vec3(.0110f,.0105f,.0100f)*k), .003f);                                   // fossa of the olecranon
    s.cut(Lump(P(.1680f,e+.0170f,.0115f), Vec3(.0085f,.0065f,.0065f)*k), .003f);                                    // and of the coronoid
    const Vec3 up(0,1,0);
    s.add(Tube({ {P(.1585f,e,.001f),.0104f*k,.0104f*k,up}, {P(.1615f,e,.001f),.0114f*k,.0114f*k,up}, {P(.1680f,e,.001f),.0086f*k,.0086f*k,up}, {P(.1750f,e,.001f),.0100f*k,.0100f*k,up}, {P(.1790f,e,.0015f),.0090f*k,.0090f*k,up} }), .003f);
    s.add(Lump(P(.1885f,e,.0040f), Vec3(.0102f,.0104f,.0104f)*k), .0025f);
    return s;
}
inline Shape ulnaShape(const Size& z, const Shape& humerus) {
    const float e = z.b.at("j_elbow").y, w = z.b.at("j_wrist").y, k = z.bone; auto P = [&](float x, float y, float d) { return z.B(x,y,d); }; Shape s;
    s.add(Tube({ {P(.1675f,e+.0130f,-.0165f),.0100f*k,.0085f*k}, {P(.1675f,e-.0020f,-.0180f),.0105f*k,.0090f*k}, {P(.1680f,e-.0200f,-.0105f),.0105f*k,.0115f*k}, {P(.1685f,e-.038f,-.0100f),.0088f*k,.0105f*k}, {P(.1690f,e-.070f,-.0150f),.0076f*k,.0086f*k},
                 {P(.1700f,e-.130f,-.0190f),.0066f*k,.0074f*k}, {P(.1720f,e-.190f,-.0200f),.0058f*k,.0060f*k}, {P(.1730f,w+.026f,-.0185f),.0054f*k,.0054f*k}, {P(.1730f,w+.0130f,-.0172f),.0078f*k,.0076f*k} }));
    s.add(Tube({ {P(.1680f,e-.036f,-.0060f),.0080f*k,.0085f*k}, {P(.1675f,e-.0230f,.0020f),.0094f*k,.0080f*k}, {P(.1675f,e-.0140f,.0095f),.0085f*k,.0046f*k} }), .004f);                                    // coronoid process
    s.add(Lump(P(.1675f,e+.0140f,-.0135f), Vec3(.0085f,.0050f,.0085f)*k), .003f);                                   // beak of the olecranon
    s.add(Tube({ {z.b.at("ulnar_styloid") + Vec3(0,.012f,.0035f*k),.0032f*k,.0032f*k}, {z.b.at("ulnar_styloid"),.0020f*k,.0020f*k} }), .003f);
    return s.fit(humerus, .0008f, .0030f);
}
inline Shape radiusShape(const Size& z, const Shape& humerus, const Shape& ulna, const Shape& wrist) {
    const float e = z.b.at("j_elbow").y, w = z.b.at("j_wrist").y, k = z.bone; const Vec3 Z(0,0,1); auto P = [&](float x, float y, float d) { return z.B(x,y,d); }; Shape s;
    s.add(Tube({ {P(.1890f,e-.0110f,.004f),.0108f*k,.0108f*k,Z}, {P(.1890f,e-.0205f,.004f),.0112f*k,.0112f*k,Z}, {P(.1890f,e-.0270f,.0045f),.0076f*k,.0076f*k,Z}, {P(.1890f,e-.0480f,.0070f),.0073f*k,.0073f*k,Z}, {P(.1925f,e-.095f,.0130f),.0084f*k,.0068f*k,Z},
                 {P(.1910f,e-.150f,.0155f),.0088f*k,.0066f*k,Z}, {P(.1850f,w+.052f,.0140f),.0100f*k,.0070f*k,Z}, {P(.1785f,w+.022f,.0100f),.0150f*k,.0088f*k,Z}, {P(.1765f,w+.0070f,.0090f),.0158f*k,.0098f*k,Z} }), .001f);
    s.add(Lump(P(.1830f,e-.0450f,.0060f), Vec3(.0048f,.0100f,.0058f)*k), .004f);                                    // tuberosity of the biceps
    s.add(Tube({ {z.b.at("radial_styloid") + Vec3(0,.017f,-.0035f*k),.0058f*k,.0062f*k}, {z.b.at("radial_styloid") + Vec3(0,.002f,-.0010f*k),.0036f*k,.0030f*k} }), .005f);
    s.add(Lump(P(.1868f,w+.012f,.0080f), Vec3(.0028f,.0090f,.0028f)*k), .003f);                                     // Lister's tubercle
    return s.fit(humerus, .0010f, .0014f).cut(Lump(P(.1890f,e-.0010f,.004f), Vec3(.0160f,.0125f,.0160f)*k), .0036f).fit(ulna, .0007f, .0025f).fit(wrist, .0012f, .0080f);
}
inline Shape scapulaShape(const Body& b, const Size& z) {
    const Blade q(b); const float k = z.bone; const Vec3 j = b.at("j_shoulder"), ac = b.at("acromion"); Shape s;
    // the plate: an outline in its own plane, thicker to the borders. Life has 2 mm in the middle; under 4.5 the viewer's grid tears it
    static const float line[][2] = { {2,-1},{-3,14},{-7,42},{-8,80},{-6,116},{-1,140},{6,150},{18,150},{45,141},{66,131},{73,129},{80,137},{92,147},{98,132},{94,117},{84,103},{62,70},{38,33},{22,8},{12,-3} };
    const int n = sizeof line/sizeof line[0]; Vec3 lo(1e9f,1e9f,1e9f), hi = lo*-1.f; for (auto& l : line) for (float w : { -6.f, 12.f }) { lo = minV(lo, q.at(l[0],l[1],w)); hi = maxV(hi, q.at(l[0],l[1],w)); }
    s.put(false, [q,n](const Vec3& p) {
        const Vec3 d = p - q.o; const float x = dot(d,q.u), y = dot(d,q.v), t = dot(d,q.n); float best = 1e9f; bool in = false;
        for (int i = 0, h = n-1; i < n; h = i++) { const float ax = line[h][0]*.001f, ay = line[h][1]*.001f, bx = line[i][0]*.001f, by = line[i][1]*.001f, ex = bx-ax, ey = by-ay, r = saturate(((x-ax)*ex+(y-ay)*ey)/(ex*ex+ey*ey));
            best = std::min(best, sq(x-ax-ex*r)+sq(y-ay-ey*r)); if ((ay > y) != (by > y) && x < ax + ex*(y-ay)/ey) in = !in; }
        const float edge = in ? -std::sqrt(best) : std::sqrt(best); return smax(edge, std::fabs(t - q.bow(x)) - .0023f, .003f); }, lo - Vec3(.004f,.004f,.004f), hi + Vec3(.004f,.004f,.004f), .002f);
    const Vec3 N = q.n;
    s.add(Tube({ {q.at(6,3,0),.0050f*k,.0046f*k,N}, {q.at(28,20,4),.0046f*k,.0044f*k,N}, {q.at(58,66,5),.0050f*k,.0050f*k,N}, {q.at(82,102,3),.0066f*k,.0058f*k,N}, {q.at(92,120,0),.0080f*k,.0070f*k,N} }), .010f);     // outer border: a pillar
    s.add(Tube({ {q.at(4,2,0),.0040f,.0036f,N}, {q.at(-5,44,0),.0030f,.0030f,N}, {q.at(-6,84,0),.0030f,.0030f,N}, {q.at(-4,118,0),.0034f,.0034f,N}, {q.at(6,148,0),.0036f,.0036f,N}, {q.at(40,141,4),.0026f,.0026f,N} }), .008f);
    // neck and socket
    const Vec3 dir = normalize(Vec3(-.80f,-.04f,-.60f)), G = j + dir*(.0275f*k);
    s.add(Tube({ {G + dir*.004f,.0145f*k,.0095f*k,q.v}, {q.at(86,131,1),.0130f*k,.0068f*k,q.v}, {q.at(70,124,4),.0100f,.0036f,q.v} }), .006f);
    s.add(Lump(G + q.v*-.0040f*k, Vec3(.0045f,.0155f,.0128f)*k, 2, dir, q.v), .004f); s.add(Lump(G + q.v*.0080f*k, Vec3(.0045f,.0125f,.0098f)*k, 2, dir, q.v), .004f);   // pear, wide end down
    s.cut(Lump(j, Vec3(.0256f,.0256f,.0256f)*k), .003f);
    // spine: a wall growing out of the blade, free at its outer edge, and the roof it carries
    auto wall = [&](float u, float v, float w) { const float low = q.bow(u*.001f)*1000 - .5f; return Sec{ q.at(u, v, .5f*(w + 2 + low)), .0005f*(w + 2 - low), .0025f, N }; };
    s.add(Tube({ wall(-3,119,5), wall(15,122,9), wall(35,127,17), wall(55,132,25), wall(74,138,33) }), .008f);
    const Vec3 tip = ac + Vec3(-.0050f,.0010f,.0120f), bend = ac + Vec3(-.0060f,-.0010f,-.0320f), out(.93f,.10f,.35f);
    s.add(Tube({ {q.at(-2,119,6),.0050f,.0030f,q.v}, {q.at(18,122.5f,12),.0042f,.0030f,q.v}, {q.at(42,129,22),.0052f,.0032f,q.v}, {q.at(66,137,32),.0058f*k,.0036f*k,q.v}, {lerp(q.at(74,140,36), bend, .5f),.0078f*k,.0040f*k,Vec3(-.2f,.7f,-.6f)}, {bend,.0112f*k,.0043f*k,Vec3(.75f,.25f,-.55f)}, {lerp(bend,tip,.55f) + Vec3(.0015f,.0015f,0),.0128f*k,.0042f*k,out}, {tip,.0088f*k,.0038f*k,out} }), .004f);
    // coracoid: up and forward from the neck, then bent out like a finger
    const Vec3 c = b.at("coracoid");
    s.add(Tube({ {q.at(86,139,1),.0085f*k,.0070f*k}, {lerp(q.at(88,146,0), c, .30f) + Vec3(-.003f,.0100f,0),.0072f*k,.0062f*k}, {lerp(q.at(88,146,0), c, .68f) + Vec3(-.002f,.0105f,0),.0064f*k,.0048f*k}, {c,.0062f*k,.0050f*k} }), .005f);
    return s;
}
inline Shape clavicleShape(const Body& b, const Size& z) {
    const Vec3 a = b.at("sc_joint"), e = b.at("ac_joint"); const float k = lerpf(1, z.bone, .8f); const Vec3 U(0,1,0); Shape s;
    auto P = [&](float t, float up, float fwd) { return lerp(a, e, t) + Vec3(0, up, fwd); };                         // S: bowed forward in the inner two thirds, back in the outer one
    s.add(Tube({ {P(.03f,0,.0005f),.0110f*k,.0100f*k,U}, {P(.11f,.0005f,.0065f),.0088f*k,.0082f*k,U}, {P(.25f,.0005f,.0150f),.0066f*k,.0066f*k,U}, {P(.45f,.0005f,.0160f),.0060f*k,.0062f*k,U}, {P(.62f,.0010f,.0070f),.0056f*k,.0070f*k,U}, {P(.78f,.0012f,-.0040f),.0050f*k,.0088f*k,U}, {P(.90f,.0005f,-.0050f),.0046f*k,.0098f*k,U}, {P(1,0,-.0005f),.0045f*k,.0082f*k,U} }));
    s.add(Lump(P(.74f,-.0040f,-.0060f), Vec3(.0075f,.0030f,.0040f)*k), .003f);                                       // conoid tubercle
    return s;
}
