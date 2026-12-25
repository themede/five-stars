// trunk_bones.inl - spine, ribs, breastbone, pelvis. Included by trunk.h inside namespace anat::trunk.
// Sizes are from general anatomical knowledge (see docs/anatomy/trunk.md), fitted to the marks.

// ----------------------------------------------------------------- spine ---
// The middle of the bodies from the last neck bone to the top of the sacrum:
// bent back at the chest (deepest at T7), forward at the loin (L3-L4).
struct Spine {
    struct V { Vec3 c, up, fwd; float a, d, h; };        // centre, its frame, half width, depth and height of the body
    V v[17];                                             // T1..T12, L1..L5
    float disc[2];                                       // half the gap between two bodies: chest, loin
    explicit Spine(const TrunkForm& t) {
        const std::vector<Vec3> way = { {0,1.523f,-.008f}, {0,1.500f,-.014f}, {0,1.434f,-.036f}, {0,1.362f,-.046f}, {0,1.286f,-.039f}, {0,1.226f,-.022f}, {0,1.170f,-.007f}, {0,1.118f,.001f}, {0,1.056f,-.006f}, {0,1.026f,-.018f} };
        std::vector<Vec3> p; std::vector<float> s; const int n = 400; for (int i = 0; i <= n; ++i) { p.push_back(crv(way, (float)i/n)); s.push_back(i ? s.back()+length(p[i]-p[i-1]) : 0.f); }
        auto where = [&](float y) { int i = 0; while (i < n && p[i].y > y) ++i; return s[i]; }; const float s0 = where(1.500f), s1 = where(1.052f);
        auto on = [&](float d) { int i = 1; while (i < n && s[i] < d) ++i; return lerp(p[i-1], p[i], saturate((d-s[i-1])/std::max(1e-6f,s[i]-s[i-1]))); };
        static const float H[17] = { .0162f,.0170f,.0174f,.0178f,.0183f,.0189f,.0194f,.0199f,.0206f,.0216f,.0228f,.0242f, .0256f,.0262f,.0264f,.0262f,.0262f };   // heights of the bodies
        static const float A[17] = { .0150f,.0142f,.0138f,.0138f,.0141f,.0146f,.0151f,.0156f,.0163f,.0174f,.0188f,.0203f, .0213f,.0222f,.0231f,.0241f,.0252f };   // half widths
        static const float D[17] = { .0086f,.0092f,.0100f,.0108f,.0116f,.0124f,.0131f,.0137f,.0142f,.0147f,.0151f,.0154f, .0158f,.0163f,.0168f,.0170f,.0170f };   // half depths
        const float thin = 1 - .24f*t.old; disc[0] = .0021f*thin; disc[1] = .0044f*thin; float at[17]; at[0] = 0; for (int i = 1; i < 17; ++i) { const float disc = (i < 12 ? .0042f : .0088f)*thin; at[i] = at[i-1] + (H[i-1]+H[i])*.5f + disc; } const float k = (s1-s0)/at[16];
        for (int i = 0; i < 17; ++i) { const float d = s0 + at[i]*k; V& q = v[i]; q.c = on(d); q.up = normalizeSafe(on(d-.012f)-on(d+.012f), Vec3(0,1,0)); q.fwd = Vec3(0,-q.up.z,q.up.y); const float w = (t.fem ? .91f : 1.f)*lerpf(1.f,t.bone,.6f); q.a = A[i]*w; q.d = D[i]*w; q.h = H[i]*.5f*k; }
    }
    static Vec3 out(const V& q, const Vec3& l) { return q.c + Vec3(l.x,0,0) + q.up*l.y + q.fwd*l.z; }      // from the bone's own frame
    static Vec3 in(const V& q, const Vec3& p) { const Vec3 d = p - q.c; return Vec3(d.x, dot(d,q.up), dot(d,q.fwd)); }
};
inline float ellipsoid(const Vec3& p, const Vec3& r) { const Vec3 a(p.x/r.x,p.y/r.y,p.z/r.z), g(a.x/r.x,a.y/r.y,a.z/r.z); const float k = length(a), m = length(g); return m > 1e-6f ? k*(k-1)/m : -std::min(r.x,std::min(r.y,r.z)); }
inline float cone(const Vec3& p, const Vec3& a, const Vec3& b, float ra, float rb) { const Vec3 d = b-a; const float t = saturate(dot(p-a,d)/std::max(1e-12f,dot(d,d))); return length(p-a-d*t) - lerpf(ra,rb,t); }
// A flat blade from a to b: half height ha -> hb, half thickness r, standing in the middle plane.
inline float blade(const Vec3& p, const Vec3& a, const Vec3& b, float ha, float hb, float ra, float rb) {
    const Vec3 d = b-a; const float l2 = dot(d,d), t = saturate(dot(p-a,d)/l2); const Vec3 q = p-a-d*t, al = d*(1/std::sqrt(l2)); const Vec3 up = normalizeSafe(cross(al, Vec3(1,0,0)), Vec3(0,1,0));
    const float h = lerpf(ha,hb,t), r = lerpf(ra,rb,t), x = q.x, y = dot(q,up), z = dot(q,al); return length(Vec3(x, std::max(0.f,std::fabs(y)-(h-r)), z)) - r;
}
// i: 0..16 for T1..L5. l: a point in the bone's own frame, metres.
struct VShape { Vec3 tp, spine; };                       // tips of the side and of the back process, own frame
inline VShape processes(int i, const Spine::V& q, bool fem) {
    const float w = fem ? .93f : 1.f; VShape s;
    if (i < 12) { static const float X[12] = { .0370f,.0350f,.0338f,.0330f,.0325f,.0322f,.0318f,.0312f,.0302f,.0288f,.0240f,.0205f }, down[12] = { .012f,.018f,.022f,.026f,.031f,.034f,.035f,.033f,.027f,.018f,.012f,.010f }, back[12] = { .050f,.049f,.048f,.047f,.046f,.045f,.046f,.047f,.048f,.049f,.049f,.049f };
        s.tp = Vec3(X[i]*w, q.h*.25f, -q.d-.0235f); s.spine = Vec3(0, -down[i], -q.d-back[i]*w); }
    else { static const float X[5] = { .0370f,.0430f,.0475f,.0445f,.0460f }, back[5] = { .0465f,.0475f,.0475f,.0455f,.0380f }; const int k = i-12; s.tp = Vec3(X[k]*w, q.h*.22f, -q.d-.0145f); s.spine = Vec3(0, -.0085f, -q.d-back[k]*w); }
    return s;
}
inline Field vertebra(int i, const Spine::V q, bool fem, float old) {
    const VShape s = processes(i, q, fem); const bool loin = i >= 12; const float T = saturate(i/11.f), L = loin ? (i-12)/4.f : 0; (void)L;
    const float cx = loin ? .0125f : lerpf(.0100f,.0088f,saturate(i/5.f)), pr = loin ? .0062f : lerpf(.0040f,.0048f,T);         // half width of the canal, radius of the pedicle
    const float zl = -q.d - (loin ? .0215f : .0190f);                                                                       // where the arch closes behind
    return [=](const Vec3& P) {
        Vec3 p = Spine::in(q, P); p.x = std::fabs(p.x);
        // the body: narrower at its waist, hollow behind, rims at both ends
        const float y = p.y/q.h, waist = 1 - (loin ? .10f : .08f)*saturate(1-y*y) + .045f*old*sst(.70f,1.f,std::fabs(y)), a = q.a*waist, d = q.d*waist, back = p.z < 0 ? .90f : 1.f;
        const float e = std::pow(std::pow(p.x/a, 2.35f) + std::pow(std::fabs(p.z)/(d*back), 2.35f), 1/2.35f), side = e < 1e-4f ? -d : length(Vec3(p.x,0,p.z))*(1-1/e);
        float f = smax(side, std::fabs(p.y) - q.h, .003f); f = smax(f, -(length(Vec3(p.x, 0, p.z+q.d*.90f+.016f)) - .0162f), .003f);
        const float py = q.h*.38f; f = smin(f, cone(p, Vec3(cx+pr*.55f,py,-q.d*.62f), Vec3(cx+pr*.75f,py-.001f,-q.d-.011f), pr, pr*1.08f), .004f);          // pedicle
        const float lh = q.h*(loin ? .52f : .72f);                                                                                                // lamina: a plate from the pedicle to the back process
        { const Vec3 A(cx+pr*.55f, 0, -q.d-.0120f), B(0, -q.h*.28f, zl-.0015f), dd = B-A; const float t = saturate(dot(Vec3(p.x-A.x,0,p.z-A.z), Vec3(dd.x,0,dd.z))/(dd.x*dd.x+dd.z*dd.z)); const Vec3 c = A+dd*t; f = smin(f, length(Vec3(p.x-c.x, std::max(0.f,std::fabs(p.y-c.y)-lh), p.z-c.z)) - .0030f, .004f); }
        if (loin) {
            f = smin(f, blade(p, Vec3(0,-.0035f,zl), s.spine, .0105f, .0125f, .0030f, .0042f), .004f);                                                 // hatchet
            f = smin(f, cone(p, Vec3(cx+.004f,py,-q.d-.006f), s.tp, .0050f, .0036f), .005f);                                                       // rib-like side process
            f = smin(f, cone(p, Vec3(cx+.0055f,q.h*.45f,-q.d-.0175f), Vec3(cx+.0070f,q.h+.0075f,-q.d-.0215f), .0056f, .0060f), .006f);                 // upper joint
            f = smin(f, cone(p, Vec3(cx*.75f,-q.h*.5f,zl-.001f), Vec3(cx*.72f,-q.h-.0105f,-q.d-.0225f), .0050f, .0054f), .006f);                       // lower joint
        } else {
            const Vec3 k(0,-.002f,zl-.001f), m = lerp(k, s.spine, .55f) + Vec3(0,.0025f,-.0015f); f = smin(f, std::min(blade(p, k, m, .0085f, .0055f, .0030f, .0026f), blade(p, m, s.spine, .0055f, .0042f, .0026f, .0036f)), .004f);
            f = smin(f, cone(p, Vec3(cx+.0030f,py,-q.d-.0110f), s.tp, .0046f, .0040f), .004f); f = smin(f, length(p - s.tp) - lerpf(.0056f,.0046f,T), .003f);   // side process with its knob for the rib
            f = smin(f, cone(p, Vec3(cx+.0010f,q.h*.4f,-q.d-.0135f), Vec3(cx+.0005f,q.h+.0055f,-q.d-.0160f), .0036f, .0034f), .0025f);
            f = smin(f, cone(p, Vec3(cx*.85f,-q.h*.4f,zl+.001f), Vec3(cx*.85f,-q.h-.0045f,-q.d-.0195f), .0034f, .0034f), .0025f);
        }
        return f;
    };
}
inline void boxOf(const Spine::V& q, const VShape& s, Vec3& lo, Vec3& hi) {
    lo = Vec3(1e9f,1e9f,1e9f); hi = lo*-1.f; const float x = std::max(s.tp.x, q.a)+.011f;
    for (float y : { -q.h-.021f, q.h+.018f, s.spine.y-.016f }) for (float z : { q.d+.004f, s.spine.z-.009f }) { const Vec3 p = Spine::out(q, Vec3(0,y,z)); lo = minV(lo, p); hi = maxV(hi, p); } lo.x = -x; hi.x = x;
}

// ------------------------------------------------------------------ ribs ---
// Rib i (1..12) leaves the spine, turns at its angle and runs round the hull,
// sinking all the way. How far it comes round and how low is in the tables.
struct Cage {
    TrunkForm form; Hull hull; Spine spine; bool fem;
    float drop[13], endX[13], t0[13], t1[13], y0[13];
    explicit Cage(const TrunkForm& t) : form(t), hull(t), spine(t), fem(t.fem) {
        static const float D[13] = { 0, .046f,.066f,.080f,.090f,.099f,.108f,.120f,.133f,.148f,.158f,.138f,.066f };
        static const float X[13] = { 0, .034f,.046f,.055f,.062f,.069f,.077f,.087f,.100f,.108f,.111f,0,0 };
        const float w = fem ? .94f : 1.f;
        for (int i = 1; i <= 12; ++i) { const Spine::V& q = spine.v[i-1]; drop[i] = D[i]*(fem ? .95f : 1.f)*lerpf(1.f,form.slope,std::min(1.f,i/10.f)); endX[i] = X[i]*w*(1 + 1.7f*form.wide*i/10.f); y0[i] = (q.c + q.up*(q.h*.6f)).y - (i < 3 ? .003f : .005f); if (i >= 9) drop[i] = std::min(drop[i], y0[i]-1.100f); const float ys = y0[i] - drop[i]*.06f;
            t0[i] = hull.side(i == 1 ? .044f*w : i == 2 ? .052f*w : .056f*w, ys); if (i <= 10) endX[i] = std::min(endX[i], .94f*hull.sec(y0[i]-drop[i]).W); t1[i] = i <= 10 ? hull.front(endX[i], y0[i]-drop[i]) : i == 11 ? clampf(t1[10]-24.f, 88.f, 112.f) : 74.f; }
    }
    // height of rib i (may be a fraction: between two ribs) at angle th
    float height(float i, float th) const {
        const int a = std::clamp((int)i,1,11); const float k = i - a; auto h = [&](int n) { const float s = (th-t0[n])/(t1[n]-t0[n]); return y0[n] - drop[n]*(.05f + .95f*(s < 0 ? s*.5f : std::pow(s,1.12f))); }; return lerpf(h(a), h(a+1), k);
    }
    Vec3 on(float i, float th, float off = 0) const { return hull(th, height(i,th), off); }
    Vec3 end(int i) const { return on((float)i, t1[i], -.0036f); }
    Vec3 up(float th, float y) const { return normalizeSafe(hull.on(th,y+.005f)-hull.on(th,y-.005f), Vec3(0,1,0)); }
    Ribbon rib(int i) const {
        const Spine::V& q = spine.v[i-1]; const VShape s = processes(i-1, q, fem); std::vector<RKnot> k; const Vec3 up1(0,1,0); const float g = (fem ? .90f : 1.f)*form.bone, H = (i == 1 ? .0076f : i == 2 ? .0066f : i > 10 ? .0056f : .0068f)*g, R = (i == 1 ? .0033f : .0037f)*g;
        const float hy = i == 1 || i > 10 ? q.h*.25f : q.h*.80f;
        k.push_back({Spine::out(q, Vec3(q.a*.98f, hy, -q.d*.72f)), .0052f*g, .0046f*g, up1});                                                     // head
        k.push_back({Spine::out(q, Vec3(lerpf(q.a, s.tp.x, .50f), lerpf(hy, s.tp.y, .5f), -q.d-.0075f)), .0044f*g, .0034f*g, up1});                       // neck
        if (i <= 10) k.push_back({Spine::out(q, s.tp + Vec3(.0035f, -.0005f, .0090f)), .0058f*g, .0048f*g, up1});                                    // tubercle, on the side process
        const int n = i > 11 ? 5 : 9; for (int j = 0; j <= n; ++j) { const float u = (float)j/n, th = lerpf(t0[i], t1[i], u), y = height((float)i, th); const float tip = i > 10 ? 1-.45f*u*u : 1.f, swell = i <= 10 ? 1+.14f*sst(.85f,1.f,u) : 1.f;
            k.push_back({hull(th, y, -R), H*tip*swell, R*tip*swell, up(th,y)}); }
        return Ribbon(k, 5);
    }
};
// The breastbone, seen from the front: half width by height; its middle plane lies just under the front of the hull.
inline float sternumZ(const Hull& h, float y) { return h.sec(y).F - .0062f; }
// A woman's is a tenth shorter; the tables are the man's, so heights go through these two.
inline float sternumDown(float y, bool f) { return f ? 1.460f - (1.460f-y)*.90f : y; }
inline float sternumUp(float y, bool f) { return f ? 1.460f - (1.460f-y)/.90f : y; }
inline float notchY(int i) { static const float Y[8] = { 0, 1.4420f,1.4080f,1.3800f,1.3560f,1.3345f,1.3155f,1.3010f }; return Y[i]; }
inline float sternumW(float y, float g) {
    static const float Y[] = { 1.262f,1.270f,1.284f,1.294f,1.300f,1.316f,1.345f,1.380f,1.400f,1.4075f,1.414f,1.430f,1.444f,1.452f,1.4605f }, W[] = { .0022f,.0050f,.0066f,.0090f,.0135f,.0180f,.0178f,.0150f,.0138f,.0142f,.0165f,.0240f,.0285f,.0282f,.0215f };
    int i = 0; while (i < 13 && y > Y[i+1]) ++i; float w = lerpf(W[i], W[i+1], saturate((y-Y[i])/(Y[i+1]-Y[i]))); for (int n = 2; n <= 6; ++n) w -= .0016f*std::exp(-sq((y-notchY(n))/.0045f)); return w*g;
}

inline void spineAndRibs(Body& b) {
    const Cage c{TrunkForm(b.who)}; const HumanRig& r = b.rig;
    for (int i = 0; i < 17; ++i) { Vec3 lo, hi; const Spine::V& q = c.spine.v[i]; boxOf(q, processes(i,q,b.who.female), lo, hi);
        const int bone = q.c.y > b.at("j_chest").y ? r.chest : q.c.y > r.plan.spine2Y ? r.spine2 : q.c.y > r.plan.spine1Y ? r.spine1 : r.pelvis;
        b.add(i < 12 ? "vertebra_t"+std::to_string(i+1) : "vertebra_l"+std::to_string(i-11), Layer::Bone, bone, vertebra(i,q,b.who.female,c.form.old), lo, hi); }
    {   // discs, one part
        const Spine s = c.spine; Vec3 lo(-.034f,1.02f,-.080f), hi(.034f,1.505f,.034f);
        b.add("discs", Layer::Cartilage, r.spine1, [s](const Vec3& p) { float d = 1; for (int i = 0; i < 17; ++i) { const Spine::V& q = s.v[i]; if (std::fabs(p.y-q.c.y) > .05f) continue; const float g = s.disc[i < 11 ? 0 : 1]; const Vec3 l = Spine::in(q,p); const float y = l.y + q.h + g; const float e = std::sqrt(sq(l.x/(q.a*.97f)) + sq(l.z/(q.d*.97f))); d = std::min(d, smax(e < 1e-4f ? -q.d : length(Vec3(l.x,0,l.z))*(1-1/e), std::fabs(y)-(g+.0008f), .002f)); } return d; }, lo, hi);
    }
    const int two[2] = { r.chest, r.chest }, low[2] = { r.spine2, r.spine2 };
    for (int i = 1; i <= 12; ++i) { const Ribbon k = c.rib(i); Vec3 lo, hi; k.box(lo, hi); b.pair("rib_"+std::to_string(i), Layer::Bone, i <= 7 ? two : low, k, lo, hi); }
    // cartilages: 1-7 to the breastbone, 8-10 each to the one above
    const float g = (b.who.female ? .90f : 1.f)*lerpf(1.f,c.form.bone,.8f); const Hull& h = c.hull; std::vector<Vec3> path[11];
    for (int i = 1; i <= 10; ++i) {
        const Vec3 e = c.end(i), tang = normalizeSafe(e - c.on((float)i, c.t1[i]-5, -.0036f), Vec3(-1,0,0)); std::vector<Vec3> p; const float r0 = i < 8 ? .0062f*g : .0056f*g;
        auto f = [&](float x, float y) { return h.atFront(x, y, -.0040f); };
        p.push_back(e - tang*.002f);
        if (i <= 7) { const float y = sternumDown(notchY(i),b.who.female), x = sternumW(notchY(i), g) - .0005f; static const float sag[8] = { 0, 0, .002f, .004f, .009f, .014f, .020f, .026f }; const float yl = std::min(e.y, y);
            if (i >= 3) p.push_back(f(lerpf(e.x,x,.30f), lerpf(e.y, y, .16f) - sag[i]*.55f)); const Vec3 m = f(lerpf(e.x,x,.64f), i >= 5 ? lerpf(yl, y, .50f) - sag[i]*.10f : lerpf(e.y,y,.6f) - sag[i]*.4f); p.push_back(m); Vec3 q(x, y, sternumZ(h,y)); p.push_back(q); }
        else { const Vec3 to = crv(path[i-1], i == 8 ? .56f : .60f); p.push_back(f(lerpf(e.x,to.x,.26f), e.y-.0030f)); p.push_back(f(lerpf(e.x,to.x,.64f), lerpf(e.y,to.y-.0090f,.46f))); p.push_back(f(to.x-.002f, to.y-.0078f)); }
        path[i] = p;
        std::vector<RKnot> k; for (size_t j = 0; j < p.size(); ++j) { const float u = (float)j/(p.size()-1); k.push_back({p[j], r0*(i <= 7 ? 1-.12f*u : 1-.30f*u), .0038f*g, Vec3(0,1,0)}); }
        const Ribbon s(k, 6); Vec3 lo, hi; s.box(lo, hi); b.pair("costal_cartilage_"+std::to_string(i), Layer::Cartilage, i <= 7 ? two : low, s, lo, hi);
    }
    b.add("sternum", Layer::Bone, r.chest, [h,g,wo = b.who.female](const Vec3& P) {
        const Vec3 p(P.x, sternumUp(P.y,wo), P.z); const float y = clampf(p.y,1.262f,1.4605f), w = sternumW(y,g), xi = sst(1.300f,1.290f,p.y); float t = lerpf(.0052f,.0062f,sst(1.38f,1.44f,y)); t = lerpf(t,.0030f,xi); float z = p.z - sternumZ(h,sternumDown(y,wo)) - .002f*xi; z -= .0022f*std::exp(-sq((y-1.4075f)/.006f));
        float f = smax(std::fabs(p.x)-w, std::fabs(z)-t, .005f); const float top = p.y - (1.4600f - .0050f*std::exp(-sq(p.x/.010f))); f = smax(f, top, .004f); return smax(f, 1.2630f-p.y, .003f)*.9f; }, Vec3(-.044f,1.258f,sternumZ(h,1.4605f)-.016f), Vec3(.044f,1.466f,std::max(sternumZ(h,1.262f),sternumZ(h,1.30f))+.016f));
}

// ---------------------------------------------------------------- pelvis ---
inline void pelvis(Body& b) {
    const TrunkForm tf(b.who); const bool F = b.who.female; const HumanRig& r = b.rig; const float k = tf.bone, ro = tf.rough; const float g = F ? 1.07f : 1.f;
    {   // sacrum: a wedge bent back and then forward, five fused bones, holes at both sides of the middle
        const std::vector<Vec3> way = { {0,1.026f,-.018f}, {0,1.009f,-.035f}, {0,.990f,-.0505f}, {0,.971f,-.0600f}, {0,.952f,-.0625f}, {0,.937f,-.0600f} };
        struct S { Vec3 p, t; float s; }; std::vector<S> k; for (int i = 0; i <= 40; ++i) { const Vec3 p = crv(way, i/40.f); k.push_back({p, {}, i ? k.back().s+length(p-k.back().p) : 0.f}); } for (int i = 0; i <= 40; ++i) k[i].t = normalizeSafe(k[std::min(40,i+1)].p-k[std::max(0,i-1)].p, Vec3(0,-1,0)); const float len = k.back().s;
        b.add("sacrum_bone", Layer::Bone, r.pelvis, [k,len,g](const Vec3& P) {
            Vec3 p(std::fabs(P.x), P.y, P.z); float bd = 1e9f; int bi = 0; float bt = 0; for (int i = 0; i < 40; ++i) { const Vec3 d = k[i+1].p-k[i].p, q(0,p.y-k[i].p.y,p.z-k[i].p.z); const float t = saturate(dot(q,d)/dot(d,d)), e = lengthSq(q-d*t); if (e < bd) { bd = e; bi = i; bt = t; } }
            const Vec3 c = lerp(k[bi].p,k[bi+1].p,bt), t = normalizeSafe(lerp(k[bi].t,k[bi+1].t,bt), Vec3(0,-1,0)), fw(0,-t.y,t.z); const Vec3 q(0,p.y-c.y,p.z-c.z); const float z = dot(q, Vec3(0,t.z,-t.y)), s = lerpf(k[bi].s,k[bi+1].s,bt)/len, over = dot(q,t); (void)fw;
            // z > 0 is the hollow front. Wings at the top, narrow at the tip.
            static const std::vector<float> wide{.0500f,.0550f,.0515f,.0390f,.0285f,.0165f}, deep{.0165f,.0170f,.0135f,.0105f,.0080f,.0060f}; const float w = g*crv(wide, s), dz = crv(deep, s); const float x = p.x;
            const float wing = sst(.020f,.050f,x), thick = dz*(1-.36f*wing), mid = -.004f*wing - .0045f*(1-sq(saturate(x/std::max(.01f,w))))*sst(.05f,.35f,s);
            float f = smax(x - w, std::fabs(z-mid) - thick, .010f); f = smax(f, std::fabs(over) - .0005f, .003f);
            for (int i = 0; i < 4; ++i) { const float sy = (.285f+.185f*i), dx = x - g*(.0235f-.0022f*i), ds = (s-sy)*len, rr = .0048f-.0006f*i, hole = std::sqrt(dx*dx*.7f+ds*ds) - rr; f = smax(f, -smax(hole, -(std::fabs(z-mid)-thick*.35f), .002f), .003f); }  // holes, not through
            for (int i = 0; i < 5; ++i) { const float ds = (s-(.10f+.185f*i))*len; f = smin(f, length(Vec3(x*1.5f, ds*.75f, z+dz+.0005f)) - (.0062f-.0008f*i), .006f); f = smin(f, length(Vec3(x-g*(.0330f-.0045f*i), ds*.8f, z+dz*.72f)) - .0036f, .006f); }   // crests behind
            f = smin(f, cone(p, Vec3(.0225f,1.017f,-.050f), Vec3(.0205f,1.035f,-.0485f), .0075f, .0058f), .006f);                              // joints for L5
            return f*.85f; }, Vec3(-.064f,.925f,-.092f), Vec3(.064f,1.060f,.008f));
        const Vec3 tip = b.at("coccyx");
        b.add("coccyx_bone", Layer::Bone, r.pelvis, [tip](const Vec3& p) { const Vec3 a(0,.9350f,-.0600f); float d = 1; const float rr[4] = { .0095f,.0074f,.0058f,.0044f }; for (int i = 0; i < 4; ++i) { const float t = i/3.f; const Vec3 c = lerp(a, tip+Vec3(0,.0035f,.001f), t) + Vec3(0,0,-.0015f*std::sin(kPi*t)); d = smin(d, ellipsoid(p-c, Vec3(rr[i]*(i ? 1.15f : 1.6f), .0048f, rr[i]*.8f)), .003f); } return d; }, Vec3(-.020f,.908f,-.076f), Vec3(.020f,.947f,-.040f));
        b.add("symphysis_disc", Layer::Cartilage, r.pelvis, [](const Vec3& p) { return ellipsoid(p - Vec3(0,.9070f,.0510f), Vec3(.0045f,.0170f,.0075f)); }, Vec3(-.007f,.888f,.040f), Vec3(.007f,.926f,.060f));
    }
    // hip bone: the wing is a plate from the socket to the crest; below, two bars close a ring round the hole
    const Vec3 C = b.at("j_hip"), as = b.at("asis"), ps = b.at("psis"), cr = b.at("iliac_crest"), is = b.at("ischium"), pu = b.at("pubis"), ai = b.at("aiis"); const float top = cr.y;
    const Vec3 dx(F ? .003f : 0, 0, 0);
    Plate::Rows wr = {
        { Vec3(.0535f,.988f,-.0660f)+dx, Vec3(.0625f,.975f,-.0460f)+dx, Vec3(.0780f,.963f,-.0230f), Vec3(.0850f,.960f,-.0020f), Vec3(.0920f,.962f,.0150f), ai+Vec3(-.005f,-.004f,-.010f) },
        { Vec3(.0535f,1.002f,-.0700f)+dx, Vec3(.0700f,1.000f,-.0530f)+dx, Vec3(.0880f,.996f,-.0300f), Vec3(.1010f,.994f,-.0060f), Vec3(.1070f,.992f,.0180f), Vec3(.1110f,.990f,.0400f) },
        { Vec3(.0500f,1.018f,-.0710f)+dx, Vec3(.0760f,1.026f,-.0610f)+dx, Vec3(.1040f,1.029f,-.0370f), Vec3(.1230f,1.026f,-.0080f), Vec3(.1240f,1.016f,.0230f), Vec3(.1170f,1.002f,.0480f) },
        { ps+Vec3(.0020f,.002f,.0030f), tf.wing(Vec3(.0760f,top-.012f,-.0660f)+dx), Vec3(cr.x-.0240f,top-.001f,-.0420f), cr+Vec3(-.002f,-.004f,0), Vec3(cr.x-.0040f,top-.022f,.0300f), as+Vec3(-.003f,-.002f,-.003f) } };
    for (int i = 0; i < 3; ++i) for (Vec3& q : wr[i]) q = tf.wing(q);
    Plate wing(wr, 26, 34);
    auto heavy = [k](Ribbon s) { for (RKnot& q : s.k) { q.rx *= lerpf(1.f,k,.8f); q.rz *= k; } s.group(); return s; };
    wing.thick([k,ro](float u, float v) { const float crest = sst(.80f,.98f,u), base = sst(.35f,0.f,u), back = sst(.34f,.10f,v), tub = std::exp(-sq((v-.68f)/.07f)); return .0036f + (.0032f*k + .0011f*ro)*crest + .0062f*base*sst(0.f,.16f,v) + .0058f*back*sst(0.f,.10f,u+.6f*v) + .0018f*tub*crest - .0006f*std::exp(-sq((u-.55f)/.2f)-sq((v-.5f)/.2f)) + .0015f*sst(.92f,1.f,v); });
    Vec3 lo, hi; const Field w = wing.field(lo, hi); const Vec3 open = normalizeSafe(Vec3(.80f,-.42f,.42f), Vec3(1,0,0));
    const Ribbon back = heavy({{ {Vec3(.0790f,.955f,-.0220f),.0190f,.0130f,Vec3(1,0,.5f)}, {Vec3(.0740f,.925f,-.0290f)+dx,.0175f,.0125f,Vec3(1,0,.5f)}, {lerp(C,is,.70f)+Vec3(-.002f,.002f,-.007f),.0180f,.0125f,Vec3(.5f,0,1)}, {is+Vec3(0,.005f,.002f),.0165f,.0130f,Vec3(.35f,.35f,1)} }});
    const Ribbon ram = heavy({{ {is+Vec3(-.002f,-.001f,.006f),.0150f,.0095f,Vec3(0,1,.4f)}, {Vec3(is.x*.80f,.8650f,-.0130f),.0125f,.0062f,Vec3(.3f,1,0)}, {Vec3(is.x*.54f,.8775f,.0170f),.0105f,.0050f,Vec3(.3f,1,-.2f)}, {Vec3(.0150f,.8960f,.0420f),.0115f,.0062f,Vec3(.2f,1,-.3f)} }});
    const Ribbon sup = heavy({{ {Vec3(.0800f,.946f,.0190f),.0155f,.0120f,Vec3(0,1,0)}, {Vec3(.0600f,.9370f,.0360f),.0105f,.0082f,Vec3(0,1,0)}, {Vec3(.0380f,.9270f,.0490f),.0080f,.0068f,Vec3(0,1,0)}, {Vec3(.0170f,.9130f,.0530f),.0100f,.0068f,Vec3(0,1,0)} }});
    const Field hip = [=](const Vec3& p) {
        float f = w(p);
        // the cup: a thick shell round the joint, open outwards, forwards and down
        const Vec3 q = p - C; const float R = length(q); float cup = R - .0340f; cup = smax(cup, dot(q,open) - .0070f, .005f); f = smin(f, cup, .014f);
        f = smin(f, back(p), .014f); f = smin(f, sup(p), .012f); const float rm = ram(p); f = smin(f, rm, .010f);
        f = smin(f, ellipsoid(p - Vec3(.0120f,.9070f,.0510f), Vec3(.0100f,.0190f,.0085f)), .006f);
        f = smin(f, length(p - pu - Vec3(-.001f,-.001f,-.002f)) - .0048f, .005f);                                              // tubercle
        f = smin(f, cone(p, Vec3(.0970f,.958f,.0170f), ai+Vec3(-.002f,-.002f,-.006f), .0095f, .0062f), .012f);                      // lower front spine
        f = smin(f, length(p - as - Vec3(-.004f,-.002f,-.004f)) - (.0060f*k + .0008f*ro), .012f);                                              // upper front spine
        f = smin(f, cone(p, Vec3(.0680f,.930f,-.0330f)+dx, Vec3(F ? .0550f : .0480f,.9240f,-.0500f), .0070f, .0024f), .006f);                  // spine of the sit bone
        f = smax(f, -(R - .0275f), .002f); f = smax(f, -(length(q - open*.022f) - .0235f), .003f); f = smax(f, -smax(R - .0290f, length(q - dot(q,open)*open + Vec3(0,.012f,0)) - .011f, .002f), .002f);   // the ball's place and the pit at its bottom
        return smax(f, .0022f - p.x, .002f); };
    lo = minV(lo, Vec3(.001f, is.y-.022f, -.095f)); hi = maxV(hi, Vec3(.136f, top+.012f, .069f));
    const int both[2] = { r.pelvis, r.pelvis }; b.pair("hip_bone", Layer::Bone, both, hip, lo, hi);
}
