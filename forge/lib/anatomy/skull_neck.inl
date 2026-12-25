// skull_neck.inl - seven neck bones, their discs, hyoid, larynx, windpipe. Included by skull.h inside anat::skull. Owner: anat-skull.
// A bone is drawn in its own millimetres: origin in the middle of the body, y along the spine, z forward, x >= 0.
// Sizes: general anatomy of an adult man from memory; the woman's bones are 0.92 of them, a little more slender.
struct Vertebra {
    int n; float w, d, h, tp, px, spine, drop; bool split;       // half breadth, depth, height of the body; reach of the side process; pillar; spine tip back and down
    std::vector<Rod> r;
    Vertebra(int n_, float w_, float d_, float h_, float tp_, float px_, float spine_, float drop_, bool split_) : n(n_), w(w_), d(d_), h(h_), tp(tp_), px(px_), spine(spine_), drop(drop_), split(split_) {
        const Vec3 Y(0,1,0);
        if (n == 1) {                                                                        // atlas: a ring without a body
            r.emplace_back(std::vector<Knot>{{{0,0,10.5f},5,3.2f},{{8,0,9.5f},4.2f,2.8f},{{15,0,4},4,3.4f}}, Y);
            r.emplace_back(std::vector<Knot>{{{17,1,-8},3,3.2f},{{17.5f,1.5f,-18},2.8f,2.8f},{{12,1,-28},3,2.8f},{{0,0,-33.5f},4.4f,3.2f}}, Y);
            r.emplace_back(std::vector<Knot>{{{22,-1,1},3.6f,2.4f},{{30,-2,2},2.8f,2.2f},{{tp-3,-2.5f,-2},4,3.6f}}, Y);
            r.emplace_back(std::vector<Knot>{{{22,-1,-7},3,2.4f},{{30,-2,-8},2.8f,2.4f},{{tp-3,-2.5f,-3},4,3.6f}}, Y); return;
        }
        const bool axis = n == 2; const float back = axis ? -26.f : -24.f;
        r.emplace_back(std::vector<Knot>{{{px-1,0,-12},axis?6.f:5.2f,2.8f},{{px*.62f,-1.5f,-19},axis?6.5f:5.2f,2.8f},{{0,-3,back},axis?7.f:5.5f,3}}, Y);
        r.emplace_back(std::vector<Knot>{{{0,-3,back+1},axis?6.f:4.8f,3.4f},{{0,-3-drop*.55f,(back-spine)*.5f},n==7?4.6f:4.f,2.4f},{{0,-3-drop,-spine+(n==7?3.5f:2.5f)},n==7?4.8f:3.2f,n==7?4.f:2.8f}}, Y);
        if (split) r.emplace_back(std::vector<Knot>{{{0,-3-drop*.8f,-spine*.84f},2.6f,2.4f},{{axis?5.f:4.f,-4-drop,-spine+1.6f},axis?3.2f:2.4f,axis?2.8f:2.2f}}, Y);
        r.emplace_back(std::vector<Knot>{{{w*.72f,1.5f,-d*.4f},3.4f,2.6f},{{px-1,0,-9},4,3}}, Y);
        // two roots round the hole of the artery
        if (axis) r.emplace_back(std::vector<Knot>{{{13,-3,0},3.4f,2.6f},{{20,-4,-1},2.8f,2.2f},{{tp-2,-6,-5},2.4f,2.2f}}, Y);
        else r.emplace_back(std::vector<Knot>{{{w*.9f,0,2},2.8f,2.2f},{{w+7,-1,3.4f},2.6f,2.2f},{{std::min(tp-3,w+13),-2.f,2.5f},n==6?3.8f:2.6f,n==7?2.f:2.3f}}, Y);
        r.emplace_back(std::vector<Knot>{{{px-1,-1,-8},3.4f,2.6f},{{px+4,-1.5f,-6},2.8f,2.2f},{{tp-2.4f,-3,n==7?-6.f:-4.f},n==7?3.8f:2.6f,2.4f}}, Y);
        if (!axis && n != 7) r.emplace_back(std::vector<Knot>{{{w+12,-2.4f,2.6f},2,1.4f},{{tp-2.4f,-3.4f,-3.6f},2,1.4f}}, Y);
    }
    float operator()(const Vec3& s) const {
        const Vec3 p(std::fabs(s.x), s.y, s.z); float d0 = 1e3f; for (const Rod& q : r) d0 = smin(d0, q(p), 3);
        if (n == 1) {                                                                        // side masses: dished above for the skull, flat below for the axis
            float m = blob(p, Vec3(19,.5f,-1), Vec3(8,13,11.5f)); m = smax(m, p.y - (4.5f + .28f*(p.x-13)), 2); m = smax(m, -(p.y + 9.5f - .24f*(p.x-12)), 2); m = smax(m, -blob(p, Vec3(17.5f,13,1), Vec3(7,8,12)), 1.5f);
            return smin(d0, m, 3);
        }
        const float waist = 1.3f*(1 - sq(clampf(p.y/h,-1,1))), rx = w - waist, rz = this->d - waist; const float k = std::pow(std::pow(p.x/rx,2.6f) + std::pow(std::fabs(p.z)/rz,2.6f), 1/2.6f);
        float b = (k-1)*std::min(rx,rz); const float lip = n == 7 ? 1.2f : 2.6f, u = saturate(p.x/w);
        b = smax(b, p.y - (h + (n == 2 ? 0 : lip*u*u*u) - .10f*p.z), 1.6f); b = smax(b, -p.y - (h - 1.f*u*u + .12f*std::max(0.f,p.z)), 1.6f); float o = smin(d0, b, 2.5f);
        if (n == 2) {                                                                        // the tooth, and the shoulders the atlas turns on
            o = smin(o, sdCapsule(p, Vec3(0,2,0), Vec3(0,25,-.6f), 5.4f - .8f*sst(4,12,p.y)*(1-sst(14,20,p.y))), 4);
            float f = blob(p, Vec3(16.5f,3,-1), Vec3(9.5f,9,9)); f = smax(f, p.y - (9.4f - .30f*(p.x-12)), 1.2f); o = smin(o, f, 3);
            float g = blob(p, Vec3(px,-3,-10), Vec3(7,10,8)); g = smax(g, dot(p-Vec3(px,-3,-10), Vec3(0,-.71f,.71f)) - 4.6f, 1); return smin(o, g, 3);
        }
        // the pillar at the side: joint faces slope down and back
        const Vec3 q = p - Vec3(px,0,-11); const float s1 = n == 7 ? .80f : .71f, c1 = std::sqrt(1-s1*s1), a = s1*q.y - c1*q.z; float g = (std::sqrt(sq(q.x/6.6f) + sq((c1*q.y+s1*q.z)/7.6f)) - 1)*6.6f; g = smax(g, std::fabs(a) - 5.7f, 1);
        return smin(o, g, 2.5f);
    }
};
// millimetres of the drawing to millimetres of this person's neck bones
inline float neckSize(const Body& b) { return (b.who.female ? .92f : 1.f)*(1 + .035f*clampf(b.who.v.boneThick, -2.5f, 2.5f)); }
// where a neck bone stands: its middle in metres and how far its top looks forward (radians)
struct Seat { Vec3 c; float tilt; };
inline Seat seat(const Body& b, int n) {
    const HeadFrame h(b.who); static const float y[8] = {0,-40,-57.5f,-76.5f,-94,-111.2f,-128.2f,-145}, z[8] = {0,3,2.6f,3.2f,3.4f,1.6f,-2.4f,-8}, t[8] = {0,-4,-3,-2,4,9,14,17};
    const float top = h.toWorld(Vec3(0,-40,0)).y, u = (y[n]+40)/-105.f; return { Vec3(0, lerpf(top, 1.528f, u), z[n]*.001f), t[n]*kPi/180 };
}
inline Vec3 onBone(const Body& b, int n, const Vec3& mm) { const Seat s = seat(b,n); const float k = neckSize(b), c = std::cos(s.tilt), g = std::sin(s.tilt); return s.c + Vec3(mm.x, c*mm.y - g*mm.z, g*mm.y + c*mm.z)*(.001f*k); }
template<class F> inline void seated(Body& b, const std::string& name, Layer l, int bone, int n, F f, Vec3 lo, Vec3 hi) {
    const Seat s = seat(b,n); const float k = neckSize(b), c = std::cos(s.tilt), g = std::sin(s.tilt); Vec3 a(1e9f,1e9f,1e9f), e = a*-1.f;
    for (int i = 0; i < 8; ++i) { const Vec3 q = onBone(b, n, Vec3(i&1?hi.x:lo.x, i&2?hi.y:lo.y, i&4?hi.z:lo.z)); a = minV(a,q); e = maxV(e,q); }
    b.add(name, l, bone, [s,k,c,g,f](const Vec3& w) { const Vec3 p = (w - s.c)*(1000/k); return f(Vec3(p.x, c*p.y + g*p.z, c*p.z - g*p.y))*.001f*k; }, a, e);
}
inline void neck(Body& b) {
    static const std::shared_ptr<const std::vector<Vertebra>> V = std::make_shared<const std::vector<Vertebra>>(std::vector<Vertebra>{
        {1, 0,0,0, 39,0, 0,0, false}, {2, 8.5f,7.5f,8, 28,19, 41,7, true}, {3, 8.6f,7.6f,6.6f, 27.5f,20.5f, 37,4, true}, {4, 9.2f,7.8f,6.4f, 28.5f,21, 38,5, true},
        {5, 9.8f,8,6.3f, 30,21.5f, 40,6, true}, {6, 10.8f,8.2f,6.4f, 31.5f,22, 47,7, true}, {7, 12.2f,8.6f,7, 36,22, 0,0, false} });
    for (int n = 1; n <= 7; ++n) {
        std::shared_ptr<const Vertebra> v(V, &(*V)[n-1]);
        if (n == 7) {                                                                        // its spine is the bump at the root of the neck: it ends at the mark c7
            const Seat s = seat(b,7); const Vec3 q = (b.at("c7") - s.c)*(1000/neckSize(b)); const float c = std::cos(s.tilt), g = std::sin(s.tilt), y = c*q.y + g*q.z, z = c*q.z - g*q.y;
            v = std::make_shared<const Vertebra>(7, 12.2f, 8.6f, 7.f, 36.f, 22.f, -z, -y - 3 , false);
        }
        const float back = n == 1 ? 39 : v->spine + 4;
        seated(b, "vertebra_c" + std::to_string(n), Layer::Bone, n <= 2 ? b.rig.head : b.rig.neck, n, [v](const Vec3& p) { return (*v)(p); }, Vec3(-v->tp-3, -18.f - v->drop*.6f, -back), Vec3(v->tp+3, n == 2 ? 33.f : 15.f, 17));
        if (n >= 2) { const float w = v->w, d = v->d, h = v->h; seated(b, "disc_c" + std::to_string(n), Layer::Cartilage, b.rig.neck, n, [w,d,h](const Vec3& p) { const float k = std::sqrt(sq(p.x/(w-.4f)) + sq(p.z/(d-.3f))); return std::max((k-1)*std::min(w,d), std::fabs(p.y + h + 2.2f) - 2.9f); }, Vec3(-w-1,-h-6,-d-1), Vec3(w+1,-h+2,d+1)); }
    }
    // hyoid: a horseshoe hung under the jaw. Millimetres from the mark, z forward.
    const bool f = b.who.female; const float k = f ? .88f : 1.f; const Vec3 hy = b.at("hyoid"), la = b.at("larynx");
    auto local = [&](const std::string& n, Layer l, Vec3 o, std::vector<Rod> rods, float blend, std::function<float(const Vec3&, float)> more) {
        Vec3 lo(1e9f,1e9f,1e9f), hi = lo*-1.f; for (const Rod& q : rods) { lo = minV(lo,q.lo); hi = maxV(hi,q.hi); } lo.x = -hi.x; const Vec3 pad(2.5f,2.5f,2.5f);
        b.add(n, l, b.rig.neck, [o,k,rods,blend,more](const Vec3& w) { Vec3 p = (w-o)*(1000/k); p.x = std::fabs(p.x); float d = 1e3f; for (const Rod& q : rods) d = smin(d, q(p), blend); if (more) d = more(p, d); return d*.001f*k; }, o + (lo-pad)*(.001f*k), o + (hi+pad)*(.001f*k));
    };
    const Vec3 Y(0,1,0);
    local("hyoid_bone", Layer::Bone, hy, { Rod({{{0,0,-3},5.4f,3.2f},{{9,.5f,-5.5f},5,3},{{14,1.5f,-10},3.4f,2.2f},{{19,4,-20},2.4f,1.7f},{{22,7,-31},2.6f,2.2f}}, Y), Rod({{{12,3,-6},1.8f,1.8f},{{13.5f,8.5f,-8},1.2f,1.2f}}, Y) }, 3, nullptr);
    // shield cartilage: two plates that meet in front, sharper in a man; notch above, horns behind
    const float a = f ? .86f : .70f, dx = std::sin(a), dz = std::cos(a); auto q = [=](float s, float y) { return Vec3(dx*s, y, -3 - dz*s); };
    local("thyroid_cartilage", Layer::Cartilage, la, { Rod({{q(0,-8),9.5f,2.8f},{q(8,-7),12.5f,2.5f},{q(18,-7),13.5f,2.4f},{q(28,-8),13.5f,2.4f},{q(32,-8),12.5f,2.8f}}, Y), Rod({{q(33,3),3,2.4f},{q(34.5f,16),2.4f,2.2f},{q(33.5f,25),2,2}}, Vec3(0,0,1)), Rod({{q(32,-18),2.6f,2.2f},{q(31,-29),2.2f,2.2f}}, Vec3(0,0,1)) }, 2,
        [](const Vec3& p, float d) { return smax(d, -blob(p, Vec3(0,7,-4), Vec3(5,9,9)), 2); });
    local("cricoid", Layer::Cartilage, la + Vec3(0,-.028f,-.010f)*k, { Rod({{{0,0,-2},3.6f,2.4f},{{8,1.5f,-5},4.8f,2.8f},{{12.5f,4,-13},7,3.f},{{8,6,-22},9,2.8f},{{0,6.5f,-24.5f},9.5f,3}}, Y) }, 2, nullptr);
    local("windpipe", Layer::Cartilage, la + Vec3(0,-.034f,-.010f)*k, { Rod({{{0,0,-12},9.5f,8.5f},{{0,-30,-17},9.5f,8.5f},{{0,-62,-26},9.5f,8.5f}}) }, 1, [](const Vec3& p, float d) { return d + .5f*std::cos(p.y*2*kPi/5); });
}
