// skin_cage.inl - our own control mesh of a person, drawn once in code: which
// quads there are, where each corner looks for the skin, its bones and its chart
// of the unwrap. The same numbers for every person. Part of skin.h.
//
// Everything is quads and one closed surface. Rings run round the trunk (32),
// the arms (16), the legs (20), fingers and toes (6 or 8); holes in a ring's side
// are blocks of quads taken out, and the edge of the block is the first ring of
// what grows there: arm, thumb, eye, mouth, ear, navel. So loops lie round every
// joint and opening by construction.
enum Fit : uint8_t { kRay, kRayMeat, kNear, kFixed };    // first or last crossing along a ray; the same without lips and ears; nearest; as given
enum { cFront = 0, cBack, cArm, cArmL, cHandBack, cHandBackL, cPalm, cPalmL, cLeg, cLegL, cFoot, cFootL, cSole, cSoleL, cHead, cCrown, cEar, cEarL, cEye, cEyeL, cMouth, cNostril, cNostrilL, cFinger, cToe = cFinger+10, kCharts = cToe+10 };      // a digit: the right hand's five, then the left's
constexpr bool headChart(int c) { return c >= cHead && c < cFinger; }
constexpr int kBonesHere = 26 + 30;                      // the rig's, then the fingers: left 15, right 15
constexpr int fingerHere(int side, int f, int j) { return 26 + side*15 + f*3 + j; }
typedef std::array<float,kBonesHere> Shares;
typedef std::array<int,4> Face4;
struct CageVert { Vec3 p, o; Fit fit = kRay; bool last = false; Shares w{}; float loose = 0; int digit = 0; bool web = false; float beyond = 0; Vec3 even; };      // beyond: metres past p the ray may go before it is taken to have run into the arm; p, o in the open pose; last: outermost crossing; loose: how freely it slides
struct Cage {
    std::vector<CageVert> v; std::vector<Face4> f; std::vector<uint8_t> chart; std::vector<std::pair<int,int>> seam, crease;
    std::vector<int> armRing, legRing;                                                              // some rings, for the tests
};
typedef std::vector<int> Ring;

struct Drawer {
    const Flesh& s; const Body& b; const HumanRig& g; Cage c; int side = 1, now = 0;                 // side being drawn, 1 is +x; the digit being drawn
    explicit Drawer(const Flesh& f) : s(f), b(f.b), g(f.b.rig) {}
    static float ease(float a, float z, float x) { return smoothstep01((x-a)/(z-a)); }

    int putAs(const Vec3& even, Vec3 p, Vec3 o, Fit fit, bool last, const Shares& w, float loose = 0) { const int i = put(p, o, fit, last, w, loose); c.v[i].even = Vec3(side ? even.x : -even.x, even.y, even.z); return i; }      // `even`: where the weights think it lies, the same for every person
    int put(Vec3 p, Vec3 o, Fit fit, bool last, const Shares& w, float loose = 0) { if (!side) { p.x = -p.x; o.x = -o.x; } CageVert q; q.p = p; q.even = p; q.o = o; q.fit = fit; q.last = last; q.w = w; q.loose = loose; q.digit = now; float t = 0; for (float& x : q.w) { x = std::max(0.f, x); t += x; } for (float& x : q.w) x /= std::max(1e-6f, t); c.v.push_back(q); return (int)c.v.size()-1; }
    void quad(int a, int b_, int d, int e, int chart) { if (!side) std::swap(b_, e); c.f.push_back({a,b_,d,e}); c.chart.push_back((uint8_t)chart); }
    int chartHere(int base) const { return side ? base : base+1; }
    // Quads between a ring and the next one outwards along the limb.
    void tube(const Ring& a, const Ring& n, const std::function<int(int)>& chart) { const int m = (int)a.size(); for (int k = 0; k < m; ++k) quad(n[k], n[(k+1)%m], a[(k+1)%m], a[k], chart(k)); }
    void tube(const Ring& a, const Ring& n, int chart) { tube(a, n, [chart](int) { return chart; }); }
    // Fills a ring as a grid of m by n quads; the ring starts at a corner and runs along m first.
    void cap(const Ring& L, int m, int n, int chart, const std::function<int(float,float)>& mid) {
        std::vector<Ring> G(n+1, Ring(m+1)); for (int i = 0; i <= m; ++i) { G[n][i] = L[i]; G[0][i] = L[(2*m+n-i)%(2*m+2*n)]; } for (int i = 0; i <= n; ++i) { G[n-i][m] = L[m+i]; G[i][0] = L[(2*m+n+i)%(2*m+2*n)]; }
        for (int r = 1; r < n; ++r) for (int i = 1; i < m; ++i) G[r][i] = mid(2.f*i/m-1, 2.f*r/n-1);
        for (int r = 0; r < n; ++r) for (int i = 0; i < m; ++i) quad(G[r][i], G[r][i+1], G[r+1][i+1], G[r+1][i], chart);
    }
    // Place of ring vertex i of an m by n block on the unit disc.
    static std::pair<float,float> disc(float u, float v) { return { u*std::sqrt(1-.5f*v*v), v*std::sqrt(1-.5f*u*u) }; }
    static std::pair<float,float> onRing(int i, int m, int n) { i %= 2*m+2*n; if (i <= m) return disc(2.f*i/m-1, 1); if (i <= m+n) return disc(1, 1-2.f*(i-m)/n); if (i <= 2*m+n) return disc(1-2.f*(i-m-n)/m, -1); return disc(-1, 2.f*(i-2*m-n)/n-1); }

    // --------------------------------------------------------------- shares ---
    Shares one(int bone) const { Shares w{}; w[bone] = 1; return w; }
    Shares trunkShares(const Vec3& p) const {
        Shares w{}; const float y = p.y, ax = std::fabs(p.x);
        const float a = ease(1.03f,1.17f,y), c1 = ease(1.17f,1.31f,y), d = ease(1.31f,1.43f,y), n = ease(1.465f,1.555f,y - .25f*std::max(0.f,-p.z)); 
        w[g.pelvis] = 1-a; w[g.spine1] = a*(1-c1); w[g.spine2] = a*c1*(1-d); w[g.chest] = a*c1*d*(1-n); w[g.neck] = a*c1*d*n;
        const int R = p.x >= 0 ? 1 : 0;
        const float ua = s.open.armShare(Vec3(ax,y,0))*ease(.150f,.075f,length(Vec3(ax-s.open.S.x,(y-s.open.S.y)*.8f,0)))*ease(.085f,.140f,ax), cl = (1-ua)*.7f*ease(.040f,.105f,ax)*ease(1.385f,1.455f,y)*(1-n);
        for (float& x : w) x *= 1-ua-cl; w[g.upperarm[R]] += ua; w[g.clav[R]] += cl;
        const float s0 = ease(.985f,.855f, y + (p.z < 0 ? .020f : 0))*lerpf(.45f,1.f,ease(.0f,.05f,ax)), r = ease(-.03f,.03f,p.x);
        for (float& x : w) x *= 1-s0; w[g.thigh[1]] += s0*r; w[g.thigh[0]] += s0*(1-r); return w;
    }
    Shares armShares(float t, float near_ = 1, float back = 0) const {                 // t: metres below the shoulder joint; near_: the share right at it; back: metres behind the bone, where the point of the elbow goes with the forearm
        Shares w{}; const float u = lerpf(near_, 1.f, ease(.02f,.115f,t)), e = ease(.252f,.308f,t + .45f*back), h = ease(.508f,.550f,t);
        w[g.clav[side]] = 1-u; w[g.upperarm[side]] = u*(1-e); w[g.lowerarm[side]] = u*e*(1-h); w[g.hand[side]] = u*e*h; return w;
    }
    Shares legShares(const Vec3& q) const {                       // q in the leg's bind frame
        Shares w{}; const float y = q.y, t = ease(.965f,.845f, y + (q.z < 0 ? .015f : 0)), k = ease(.545f,.455f, y), a = ease(.118f,.066f, y - .25f*std::max(0.f,q.z)), o = ease(.112f,.152f,q.z)*ease(.09f,.06f,y);
        w[g.pelvis] = 1-t; w[g.thigh[side]] = t*(1-k); w[g.calf[side]] = t*k*(1-a); w[g.foot[side]] = t*k*a*(1-o); w[g.toe[side]] = t*k*a*o; return w;
    }

    // ---------------------------------------------------------------- trunk ---
    static constexpr int N = 32; std::vector<Ring> row;          // trunk, neck and head share their columns
    int col(int j) const { return side ? ((j%N)+N)%N : (((N-j)%N)+N)%N; }          // counted from the front midline towards the side that is drawn
    int at(int r, int j) const { return row[r][col(j)]; }
    Ring block(int r0, int r1, int c0, int c1) const { Ring L; for (int j = c0; j < c1; ++j) L.push_back(at(r1,j)); for (int r = r1; r > r0; --r) L.push_back(at(r,c1)); for (int j = c1; j > c0; --j) L.push_back(at(r0,j)); for (int r = r0; r < r1; ++r) L.push_back(at(r,c0)); return L; }
    std::set<std::pair<int,int>> hole;                           // (row, column) of quads left out
    void cut(int r0, int r1, int c0, int c1) { for (int s_ = 0; s_ < 2; ++s_) for (int r = r0; r < r1; ++r) for (int j = c0; j < c1; ++j) hole.insert({r, s_ ? ((j%N)+N)%N : (((-j-1)%N)+N)%N}); }
    static float fsb(float phi, float f, float s_, float k) { const float q = sq(std::sin(phi)); return lerpf(std::cos(phi) >= 0 ? f : k, s_, q); }
    int kYoke = 0, kNeck = 0, kCut = 0, kHead = 0;
    static constexpr float kAz[17] = {0,4.5f,12,20.5f,30,41,52,64,76,87,98,109,121,135,150,165,180};
    static float azimuth(int j) { const int q = j <= 16 ? j : 32-j; return (j <= 16 ? kAz[q] : 360-kAz[q])*kPi/180; }

    void trunk() {
        side = 1; const bool f = b.who.female;
        struct R { float f, s, k, a, d; };
        const R rows[] = { {.893f,.935f,.895f,.172f,.110f},{.925f,.958f,.925f,.172f,.112f},{.960f,.985f,.960f,.168f,.108f},{1.002f,1.014f,1.002f,.158f,.102f},{1.044f,1.046f,1.044f,.146f,.098f},{1.074f,1.075f,1.074f,.140f,.096f},{1.104f,1.104f,1.104f,.138f,.096f},{1.140f,1.140f,1.140f,.140f,.098f},{1.178f,1.178f,1.178f,.144f,.102f},{1.215f,1.215f,1.215f,.150f,.106f},{1.250f,1.250f,1.250f,.156f,.110f},{1.285f,1.287f,1.285f,.160f,.112f},{1.320f,1.324f,1.320f,.162f,.112f},{1.352f,1.360f,1.352f,.163f,.108f},{1.382f,1.394f,1.382f,.163f,.102f},{1.410f,1.428f,1.410f,.163f,.092f},{1.434f,1.460f,1.440f,.162f,.082f},{1.453f,1.488f,1.470f,.156f,.068f} };
        const int n = (int)(sizeof rows/sizeof rows[0]); row.clear();
        for (int r = 0; r < n; ++r) { row.push_back({}); for (int j = 0; j < N; ++j) { const float ph = 2*kPi*j/N; const R& q = rows[r]; Vec3 p(q.a*std::sin(ph), fsb(ph,q.f,q.s,q.k), q.d*std::cos(ph)-.003f), o(p.x*.35f, p.y, 0);
            if (r >= 11 && r < n-1) o.x = p.x*lerpf(.35f,.92f,ease(.070f,.125f,std::fabs(p.x))*ease(.15f,.35f,std::fabs(std::cos(ph))));      // straight out through the breast, not slanting into the armpit
            if (r >= 13 && r < 17 && std::fabs(p.x) > .145f) p.z *= 1.25f; if (r == n-1) { o = Vec3(p.x*.75f, p.y-.06f, -.010f); if (std::fabs(p.x) < .09f) o = Vec3(p.x*.5f, p.y-.02f, -.010f); }
            row.back().push_back(put(p, o, kRay, false, trunkShares(p), r > 12 || r < 2 ? .5f : 0)); if (r >= 10 && r < 16 && std::fabs(p.x) > .10f) c.v.back().beyond = .022f+.055f*s.w.over; } }
        // shoulders up to the neck
        const float na = f ? .052f : .057f, nw = .057f; auto neck = [&](int j, float yf, float ys, float yb, float a, float d, float turn) { const float ph = lerpf(2*kPi*j/N, azimuth(j), turn); return Vec3(a*std::sin(ph), fsb(ph,yf,ys,yb), -.012f + d*std::cos(ph)); };
        kYoke = n; const Ring last = row.back();
        for (float t : {.36f,.70f,1.f}) { row.push_back({}); for (int j = 0; j < N; ++j) { const Vec3 a = c.v[last[j]].p; auto on = [&](float r) { return lerp(a, neck(j, 1.470f,1.524f,1.530f, r+.006f,.062f, 0), t) + Vec3(0,.010f*4*t*(1-t)*sq(std::sin(2*kPi*j/N)),0); }; const Vec3 p = on(na), q = on(nw); row.back().push_back(putAs(q, p, Vec3(p.x*.62f, p.y-.045f, -.012f), kRay, false, trunkShares(q), .5f)); } }
        kNeck = (int)row.size();
        const float ny[4][3] = {{1.492f,1.543f,1.549f},{1.515f,1.560f,1.568f},{1.537f,1.575f,1.586f},{1.555f,1.588f,1.600f}};
        for (int i = 0; i < 4; ++i) { row.push_back({}); for (int j = 0; j < N; ++j) { const Vec3 p = neck(j, ny[i][0],ny[i][1],ny[i][2], na,.056f, (i+1)/5.f), q = neck(j, ny[i][0],ny[i][1],ny[i][2], nw,.056f, (i+1)/5.f); Shares w = trunkShares(q); if (i >= 2) { w = one(g.neck); w[g.head] = i == 2 ? .18f : .45f; w[g.neck] = 1-w[g.head]; } row.back().push_back(putAs(q, p, Vec3(0,p.y,-.012f), kRay, true, w, .3f)); } }
        kCut = kNeck+1; kHead = (int)row.size();
    }

    // ----------------------------------------------------------------- head ---
    // Head rows 0..18: height in front, at the side, behind.
    static constexpr float kFace[19][3] = {{1.571f,1.603f,1.612f},{1.578f,1.616f,1.626f},{1.586f,1.628f,1.640f},{1.595f,1.639f,1.653f},{1.604f,1.650f,1.666f},{1.613f,1.661f,1.678f},{1.622f,1.672f,1.690f},{1.631f,1.683f,1.702f},{1.638f,1.694f,1.713f},{1.647f,1.705f,1.723f},{1.657f,1.714f,1.733f},{1.668f,1.722f,1.741f},{1.679f,1.730f,1.749f},{1.690f,1.738f,1.756f},{1.701f,1.746f,1.762f},{1.712f,1.754f,1.768f},{1.724f,1.762f,1.773f},{1.738f,1.770f,1.778f},{1.754f,1.778f,1.783f}};
    static constexpr int kMouth0 = 3, kMouth1 = 7, kNose0 = 8, kEye0 = 11, kEye1 = 15, kEar0 = 4, kEar1 = 9;
    Vec3 mark(const char* n, const Vec3& usual) const { const auto i = b.marks.find(n); return i == b.marks.end() ? usual : i->second; }
    // The heights above are of one face; this carries them to another: chin, mouth, wings of the nose, eyes, crown.
    float faceY(float y) const {
        const float was[] = { 1.574f, 1.6130f, 1.6450f, 1.690f, 1.805f }, is[] = { b.at("chin").y, mark("stomion", Vec3(0,1.6130f,0)).y, mark("alare", Vec3(0,1.6450f,0)).y, b.at("eye").y, b.at("vertex").y };
        if (y <= was[0]) return y + is[0]-was[0]; for (int i = 0; i < 4; ++i) if (y <= was[i+1]) return lerpf(is[i], is[i+1], (y-was[i])/(was[i+1]-was[i])); return y + is[4]-was[4];
    }
    int frontRay(float x, float y, Fit fit, float loose = 0) { return put(Vec3(x,y,.092f), Vec3(x*.55f,y,.030f), fit, true, one(g.head), loose); }
    void head() {
        side = 1;
        for (int r = 0; r < 19; ++r) { row.push_back({}); for (int j = 0; j < N; ++j) {
            const float az = azimuth(j), q = std::min(az, 2*kPi-az)*180/kPi; float y = q < 45 ? kFace[r][0] : q < 100 ? lerpf(kFace[r][0],kFace[r][1],smoothstep01((q-45)/50)) : lerpf(kFace[r][1],kFace[r][2],smoothstep01((q-100)/80)); y = lerpf(y, faceY(y), y < 1.70f ? smoothstep01((100-q)/50) : 1.f);
            const float shrink = std::sqrt(std::max(.1f, 1-sq(std::max(0.f,y-1.700f)/.118f))), R = shrink/std::sqrt(sq(std::sin(az)/.075f)+sq(std::cos(az)/(std::cos(az) > 0 ? .100f : .098f)));
            Vec3 o(0, clampf(y,1.590f,1.715f), -.004f); if (r == 0) o.y = y+.050f; if (r == 1) o.y = y+.012f; if (r < 3 && q > 100) o.y = y;
            const Vec3 p(R*std::sin(az)*(r == 0 ? .88f : 1.f), y, o.z + R*std::cos(az)*(r == 0 ? .74f : 1.f)); const bool ear = q > 70 && q < 115 && r >= kEar0-1 && r <= kEar1+1;
            Shares w = one(g.head); const float k = r == 0 ? .75f : r == 1 ? .92f : 1, back = ease(110,160,q)*(r < 4 ? (4-r)*.12f : 0); w[g.head] = k-back; w[g.neck] = 1-w[g.head];
            row.back().push_back(put(p, o, ear ? kRayMeat : kRay, true, w, r < 3 ? .3f : 0)); } }
    }
    void eye() {
        const int first = kHead; const Ring L = block(first+kEye0, first+kEye1, 1, 5); const Vec3 e = b.at("eye"); const int C = chartHere(cEye);
        auto ring = [&](float hw, float up, float lo) { Ring q; for (int i = 0; i < 16; ++i) { const auto d = onRing(i,4,4); q.push_back(frontRay(e.x+d.first*hw, e.y+d.second*(d.second > 0 ? up : lo), kRay)); } return q; };
        const Ring a = ring(.0225f,.0155f,.0150f), k = ring(.0188f,.0100f,.0088f); tube(L,a,cHead); tube(a,k,cHead);
        // the lid's edge: where the opening ends, looked for on a ball a little larger than the eye's
        const float r = .0133f; auto on = [&](float x, float y, float R) { return Vec3(e.x+x, e.y+y, e.z + R*std::sqrt(std::max(.07f, 1-sq(x/(R*1.24f))-sq(y/R)))); };
        const bool open = s(on(0,0,r)) > 0; std::vector<Vec3> rim; for (int i = 0; i < 16; ++i) { const auto d = onRing(i,4,4); float x = d.first*.0148f, y = d.second*(d.second > 0 ? .0054f : .0043f);
            if (open && std::fabs(d.second) < .2f) { float far_ = 0; const float sx = d.first > 0 ? 1.f : -1.f; for (float yy = -.0035f; yy <= .0035f; yy += .0005f) { float X = .006f; if (s(on(sx*X,yy,r)) < 0) continue; while (X < .0165f && s(on(sx*X,yy,r)) > 0) X += .0002f; if (X > far_+.0003f) { far_ = X; y = yy; } } if (far_ > 0) x = sx*(far_+.0009f); }      // a corner is where the slit ends, at whatever height
            else if (open) { const float X = d.first*.0155f, Y = d.second*(std::fabs(d.second) < .2f ? .003f : .0110f); for (float t = .1f; t <= 1; t += .01f) if (s(on(X*t,Y*t,r)) < 0) { x = X*t; y = Y*t; break; } } Vec3 q = on(x,y,r); for (float z = e.z+.030f; z > q.z; z -= .0004f) if (s(Vec3(e.x+x*(std::fabs(d.second) < .2f ? 1.04f : 1.10f),e.y+y*(std::fabs(d.second) < .2f ? 1.f : 1.25f),z)) < 0) { q.z = std::max(q.z, std::min(z, e.z+r)-.0006f); break; } rim.push_back(q); }
        for (int k = 0; k < 3; ++k) { const auto a_ = rim; for (int i = 0; i < 16; ++i) if (i != 6 && i != 14) rim[i].z = .5f*a_[i].z + .25f*(a_[(i+1)%16].z+a_[(i+15)%16].z); }
        const auto w = one(g.head); Ring m, in, eq, far_; for (int i = 0; i < 16; ++i) { m.push_back(put(rim[i], e, kFixed, false, w)); const Vec3 d = rim[i]-e; in.push_back(put(e + Vec3(d.x*(std::fabs(d.x) > .012f ? .965f : 1.01f),d.y*1.04f,0) + Vec3(0,0,std::max(.0030f, d.z-.0014f)), e, kFixed, false, w)); }
        for (int i = 0; i < 16; ++i) { const auto d = onRing(i,4,4); eq.push_back(put(e+Vec3(d.first*.0127f,d.second*.0127f,.0010f), e, kFixed, false, w)); far_.push_back(put(e+Vec3(d.first*.0092f,d.second*.0092f,-.0090f), e, kFixed, false, w)); }
        tube(k,m,cHead); tube(m,in,C); tube(in,eq,C); tube(eq,far_,C); cap(far_,4,4,C,[&](float u, float v) { const auto d = disc(u,v); return put(e+Vec3(d.first*.0092f,d.second*.0092f,-.0128f), e, kFixed, false, w); });
        for (int i = 0; i < 16; ++i) c.crease.push_back({m[i],m[(i+1)%16]});
    }
    void mouth() {
        side = 1; const Ring L = block(kHead+kMouth0, kHead+kMouth1, -3, 3); const auto w = one(g.head);
        // the line between the lips: the deepest place of the profile
        auto skin_ = [&](float x, float y) { for (float z = .125f; z > .05f; z -= .0005f) if (s(Vec3(x,y,z)) < 0) return z; return .05f; };
        const Vec3 st = mark("stomion", Vec3(0,1.6130f,.0965f)), co = mark("cheilion", Vec3(.0245f,1.6130f-.6f*sq(.0245f),.0820f)); const float wide = co.x/.0245f; float line = st.y, deep = 1; for (float y = st.y-.006f; y < st.y+.008f; y += .0005f) { const float z = skin_(.004f,y); if (z < deep) { deep = z; line = y; } } if (deep > .5f*(skin_(.004f,line+.005f)+skin_(.004f,line-.005f)) - .0004f) line = st.y; const float droop = (st.y-co.y)/sq(co.x), bend = b.marks.count("cheilion") ? std::max(4.f, .8f*(st.z-co.z)/sq(co.x)) : 9.5f;
        const float lipZ = std::max(skin_(.004f,line+.005f), skin_(.004f,line-.005f));
        auto ring = [&](float hw, float up, float lo) { Ring q; for (int i = 0; i < 20; ++i) { const auto d = onRing(i,6,4); const float x = d.first*hw*wide; q.push_back(frontRay(x, line+d.second*(d.second > 0 ? up : lo)-droop*x*x, kRay)); } return q; };
        const Ring a = ring(.0305f,.0125f,.0130f), k = ring(.0265f,.0088f,.0095f), l = ring(.0252f,.0040f,.0045f); tube(L,a,cHead); tube(a,k,cHead); tube(k,l,cHead);
        auto fixed = [&](float hw, float up, float back) { Ring q; for (int i = 0; i < 20; ++i) { const auto d = onRing(i,6,4); const float x = d.first*hw*wide, bow = bend*x*x; q.push_back(put(Vec3(x, line+d.second*up-droop*x*x, lipZ-back-bow), Vec3(0,line,0), kFixed, false, w)); } return q; };
        const Ring m = fixed(.0242f,.0005f,.0045f), in = fixed(.0236f,.0014f,.0085f), bag = fixed(.0225f,.0100f,.0170f), far_ = fixed(.0170f,.0090f,.0330f);
        tube(l,m,cHead); tube(m,in,cMouth); tube(in,bag,cMouth); tube(bag,far_,cMouth); cap(far_,6,4,cMouth,[&](float u, float v) { const auto d = disc(u,v); return put(Vec3(d.first*.017f, line+d.second*.009f, lipZ-.040f), Vec3(0,line,0), kFixed, false, w); });
        for (int i = 0; i < 20; ++i) c.crease.push_back({m[i],m[(i+1)%20]});
    }
    void nostril() {
        const Ring L = block(kHead+kNose0, kHead+kNose0+1, 0, 1); const auto w = one(g.head); const int C = chartHere(cNostril);
        // it opens downwards on the lower side of the nose; the rim is laid on the skin there
        const Vec3 up = normalize(Vec3(.05f,.93f,-.35f)), X0(1,0,0); Vec3 X = X0, Z = normalize(cross(X,up)); float hx0 = 1, hz0 = 1; Vec3 m(.0066f,1.640f,.1045f); if (b.marks.count("alare")) { const Vec3 al = b.at("alare"), sn = b.at("subnasale"); m = Vec3(.455f*al.x, sn.y-.0005f, lerpf(sn.z, b.at("pronasale").z, .27f)); Z = normalize(Vec3(-.42f,.25f,.87f))*-1.f; X = normalize(cross(up,Z)); if (X.x < 0) X = X*-1.f; hx0 = .86f; hz0 = 1.12f; }
        const bool real_ = hx0 != 1; if (!real_) for (int i = 0; i < 60 && s(m) > 0; ++i) m = m + up*.0003f; auto ring = [&](float hx, float hz, float h, Fit fit) { Ring q; for (int i = 0; i < 4; ++i) { const auto d = onRing(i,1,1); Vec3 c_ = m + X*(d.first*hx*hx0*1.35f) + Z*(d.second*hz*hz0*1.35f*(real_ ? -1.f : 1.f)) + up*h; if (real_ && h < .001f) { Vec3 t = c_ - up*.006f; int i_ = 0; for (; i_ < 50 && s(t) > 0; ++i_) t = t + up*.00025f; if (i_ < 50) c_ = t + up*.0003f; } q.push_back(put(c_, m, fit, false, w)); } return q; };
        const Ring a = ring(.0036f,.0050f,.0004f,kFixed), k = ring(.0030f,.0042f,.0030f,kFixed), l = ring(.0024f,.0034f,.0085f,kFixed); tube(L,a,cHead); tube(a,k,C); tube(k,l,C); cap(l,1,1,C,[](float,float) { return 0; });
    }
    void ear() {
        const Ring L = block(kHead+kEar0, kHead+kEar1, 8, 11); const auto w = one(g.head); const int C = chartHere(cEar);
        Vec3 lo(1e9f,1e9f,1e9f), hi = lo*-1.f; for (const Part& p : b.parts) if (p.side == 1 && p.name.compare(0,3,"ear") == 0) { lo = minV(lo,p.lo); hi = maxV(hi,p.hi); } const bool have = lo.x < hi.x, trag = b.marks.count("tragion") > 0; const float es = 1+.06f*clampf(b.who.v.earSize,-2.5f,2.5f); if (trag) { const Vec3 o = b.at("tragion"); lo = o+Vec3(-.007f,-.0315f*es,-.0240f*es); hi = o+Vec3(.018f,.0320f*es,.0085f*es); }
        const Vec3 m = have ? (lo+hi)*.5f : Vec3(.077f,1.676f,-.006f); const float H = have ? .5f*(hi.y-lo.y)-.003f : .031f, D = have ? .5f*(hi.z-lo.z)-.003f : .017f, x0 = have ? lo.x+.004f : .070f, wide = have ? hi.x-lo.x-.007f : .018f;
        // m runs over 3 columns front to back, n over 5 rows; the front edge stays at the head, the back one stands off
        auto ring = [&](float k, float out0, float out1, Fit fit) { Ring q; for (int i = 0; i < 16; ++i) { const auto d = onRing(i,3,5); const float back = .5f+.5f*d.first, y = d.second*H*k; q.push_back(put(Vec3(x0 + wide*lerpf(out0,out1,back), m.y+y, m.z - d.first*D*k + -.10f*y), Vec3(x0-.02f, m.y+y*.5f, m.z), fit, false, w)); } return q; };
        const Ring a = ring(.78f,.00f,.10f,kRayMeat), k = ring(.92f,.20f,.55f,kNear), h = ring(1.0f,.35f,.92f,kNear), t = ring(.86f,.42f,1.02f,kNear), u = ring(.66f,.30f,.62f,kNear), v = ring(.42f,.18f,.34f,kNear);
        tube(L,a,cHead); tube(a,k,C); tube(k,h,C); tube(h,t,C); tube(t,u,C); tube(u,v,C); cap(v,3,5,C,[&](float x, float y) { const auto d = disc(x,y); return put(Vec3(x0+wide*lerpf(.12f,.28f,.5f+.5f*d.first), m.y+d.second*H*.42f, m.z-d.first*D*.42f-.10f*d.second*H*.42f), Vec3(x0-.02f,m.y,m.z), kNear, false, w); });
    }
    void crown() { side = 1; Ring L; const Ring& t = row.back(); for (int k = 0; k < N; ++k) L.push_back(t[(4-k+N)%N]); const auto w = one(g.head);
        // the corner (-1, 1) is column 4, front on +x; u runs from +x to -x, v from back to front
        cap(L,8,8,cCrown,[&](float u, float v) { const auto d = disc(u,v); const Vec3 o(0,1.700f,-.004f), dir = normalize(Vec3(-d.first*.062f, .088f*std::sqrt(std::max(.02f,1.05f-sq(d.first)-sq(d.second)))+.030f, d.second*.080f)); return put(o+dir*.09f, o, kRay, true, w); }); }
    // Small rings let into the trunk's front: navel, nipple.
    void inset(const Ring& L, const Vec3& m, const Vec3& usual, std::vector<float> radii) {
        Ring was = L; auto on = [&](float x, float y) { const Vec3 p(m.x+x, m.y+y, m.z+.01f), q(usual.x+x, usual.y+y, usual.z); return putAs(q, p, Vec3(p.x*.8f,p.y,std::max(0.f,m.z-.05f)), kRay, false, trunkShares(q)); };
        for (float r : radii) { Ring q; for (int i = 0; i < 8; ++i) { const auto d = onRing(i,2,2); q.push_back(on(d.first*r, d.second*r)); } tube(was,q,cFront); was = q; } cap(was,2,2,cFront,[&](float,float) { return on(0,0); });
    }

    // ---------------------------------------------------- fingers and toes ---
    // Splits a ring into digits, two columns each: T along the back of the hand,
    // B along the palm (T and B share their ends), W one vertex in each web.
    struct Digit { Ring ring; std::vector<float> angle; int m, n; };      // the ring starts at the corner its cap wants; angle: 0 the first side, 90 the back
    static int palmSide(const std::vector<float>& a) { int m = 0; for (size_t i = 0; i < a.size(); ++i) if (std::fabs(a[i]-270) < std::fabs(a[m]-270)) m = (int)i; return m; }      // where the seam runs
    static std::vector<Digit> digits(const Ring& T, const Ring& B, const Ring& W) {
        std::vector<Digit> o; const int k = (int)W.size()+1; for (int d = 0; d < k; ++d) { const int a = 2*d;
            if (d == 0) o.push_back({{B[1],T[0],T[1],T[2],W[0],B[2]},{290,0,70,130,180,230},2,1});
            else if (d == k-1) o.push_back({{T[a+1],T[a+2],B[a+1],B[a],W[d-1],T[a]},{110,180,250,310,0,50},2,1});
            else o.push_back({{T[a],T[a+1],T[a+2],W[d],B[a+2],B[a+1],B[a],W[d-1]},{40,90,140,180,220,270,320,0},2,2}); }
        return o;
    }
    void hand(Ring prev) {
        const HandFrame& h = pm::handFrame(b.who.female); const Vec3 J = b.at("j_wrist"); const Open& o = s.open; const float br = h.breadth, gi = h.girth;
        auto palmar = [this](int k) { return k >= 8 ? chartHere(cPalm) : chartHere(cHandBack); };
        // z of the nine lines along the hand, thumb side first, at the knuckles
        const float zk[9] = {h.joint[1][0].z+.0125f*br, h.joint[1][0].z, .5f*(h.joint[1][0].z+h.joint[2][0].z), h.joint[2][0].z, .5f*(h.joint[2][0].z+h.joint[3][0].z), h.joint[3][0].z, .5f*(h.joint[3][0].z+h.joint[4][0].z), h.joint[4][0].z, h.joint[4][0].z-.0110f*br};
        float arc[9]; for (int d = 0; d < 9; ++d) { const int f = std::min(4, 1+d/2); arc[d] = d%2 ? h.joint[f][0].y : d == 0 ? h.joint[1][0].y : d == 8 ? h.joint[4][0].y : .5f*(h.joint[f][0].y+h.joint[f-1][0].y); }
        std::vector<Ring> rows; const float at_[6] = {.21f,.44f,.68f,.86f,1.02f,1.24f};
        for (int r = 0; r < 6; ++r) { const float t = at_[r], wide = r == 0 ? .74f : r == 1 ? .88f : r == 2 ? .96f : 1.f; Ring q; for (int k = 0; k < 16; ++k) { const int d = k <= 8 ? k : 16-k; const bool mid = d > 0 && d < 8; const float z = zk[d]*wide, y = arc[d]*t, x = !mid ? -.001f : k < 8 ? .0125f*gi : -.0140f*gi, zc = mid ? z : z - (d ? -1 : 1)*.0085f*br;
                Shares w = one(g.hand[side]); const int f = std::min(4, 1+d/2), f0 = d%2 || d == 0 || d == 8 ? f : f-1; const float u = r == 4 ? .30f : r == 5 ? .72f : 0; if (u > 0) { w[g.hand[side]] = 1-u; w[fingerHere(side,f,0)] += u*.5f; w[fingerHere(side,f0,0)] += u*.5f; }
                const float th = (r == 0 ? .22f : r == 1 ? .50f : r == 2 ? .32f : 0)*std::max(0.f, 1-(k > 8 ? .22f : .42f)*std::fabs((float)(k > 8 ? 16-k : k))); if (th > 0) { for (float& a : w) a *= 1-th; w[fingerHere(side,0,0)] += th; }
                q.push_back(put(o.armOut(J+Vec3(x,y,z)), o.armOut(J+Vec3(mid ? -.0005f : -.001f,y,zc)), kRay, false, w, r < 4 ? .35f : 0)); } rows.push_back(q); }
        tube(prev, rows[0], palmar);
        for (int r = 0; r+1 < 6; ++r) for (int k = 0; k < 16; ++k) { if (r < 2 && (k == 15 || k == 0)) continue; quad(rows[r+1][k], rows[r+1][(k+1)%16], rows[r][(k+1)%16], rows[r][k], palmar(k)); }
        auto digit = [&](int f, const Digit& q, std::vector<float> us, const Vec3& first, int turnOver) {
            const float rad[5][4] = {{.0135f,.0115f,.0100f,.0085f},{.0095f,.0092f,.0080f,.0070f},{.0097f,.0094f,.0082f,.0072f},{.0093f,.0089f,.0078f,.0068f},{.0082f,.0078f,.0068f,.0060f}}; Ring was = q.ring; (void)turnOver; now = 1+f;
            for (size_t i = 0; i <= us.size(); ++i) { const bool tip = i == us.size(); const float u = tip ? 2.97f : us[i]; const int a = std::min(2,(int)u); const Vec3 A = J+h.joint[f][a], B = J+h.joint[f][a+1], C = lerp(A,B,u-a); Vec3 ax = normalize(B-A); if (a > 0 && u-a < .3f) ax = normalize(lerp(normalize(J+h.joint[f][a]-J-h.joint[f][a-1]), ax, .5f+(u-a)/.6f)); if (a < 2 && a+1-u < .3f) ax = normalize(lerp(normalize(h.joint[f][a+2]-h.joint[f][a+1]), ax, .5f+(a+1-u)/.6f));
                Vec3 side0 = first - ax*dot(first,ax); side0 = normalize(side0); Vec3 dorsal = cross(side0, ax); if (dot(dorsal, h.pulp[f]) > 0 && f) dorsal = dorsal*-1.f; if (!f && dorsal.x < 0) dorsal = dorsal*-1.f;
                const float R = lerpf(rad[f][a],rad[f][a+1],u-a)*gi*(tip ? .55f : 1); Shares w{}; const float j1 = ease(.80f,1.20f,u), j2 = ease(1.80f,2.20f,u); w[fingerHere(side,f,0)] = 1-j1; w[fingerHere(side,f,1)] = j1*(1-j2); w[fingerHere(side,f,2)] = j1*j2;
                Ring n; for (size_t k = 0; k < q.ring.size(); ++k) { const float an = q.angle[k]*kPi/180; const Vec3 d = side0*std::cos(an) + dorsal*std::sin(an); n.push_back(put(o.armOut(C+d*R), o.armOut(tip ? C-ax*.005f : C), kRay, false, w)); }
                tube(was, n, cFinger + (side ? 0 : 5) + f); const int cut_ = palmSide(q.angle); c.seam.push_back({was[cut_], n[cut_]}); was = n; }
            const Vec3 T = J+h.joint[f][3], ax = normalize(T-(J+h.joint[f][2])); Shares w = one(fingerHere(side,f,2)); cap(was, q.m, q.n, cFinger + (side ? 0 : 5) + f, [&](float,float) { return put(o.armOut(T), o.armOut(T-ax*.008f), kRay, false, w); }); now = 0; };
        // thumb: the block on the front edge of the palm
        const Ring L = { rows[0][15], rows[0][0], rows[0][1], rows[1][1], rows[2][1], rows[2][0], rows[2][15], rows[1][15] };
        digit(0, {L,{-45,0,45,90,135,180,225,270},2,2}, {.98f,1.22f,1.55f,1.84f,2.0f,2.16f,2.46f,2.72f,2.89f}, Vec3(-.15f,.1f,1), 0);
        Ring T, B, W; for (int d = 0; d <= 8; ++d) { T.push_back(rows[5][d]); B.push_back(rows[5][(16-d)%16]); }
        for (int d = 2; d < 8; d += 2) { const Vec3 p = J+Vec3(-.001f, arc[d]*1.24f-.004f, zk[d]); Shares w{}; w[fingerHere(side,d/2,0)] = w[fingerHere(side,d/2+1,0)] = .36f; w[g.hand[side]] = .28f; W.push_back(put(o.armOut(p), o.armOut(p+Vec3(0,.022f,0)), kRay, false, w)); c.v.back().web = true; }
        const auto D = digits(T,B,W); for (int f = 1; f <= 4; ++f) digit(f, D[f-1], {.64f,.84f,1.0f,1.16f,1.5f,1.84f,2.0f,2.16f,2.44f,2.70f,2.88f}, Vec3(0,0,1), 0);
    }
    void arm() {
        const Ring L = block(13,17,6,10); Ring was(16); for (int k = 0; k < 16; ++k) was[k] = L[(k+14)%16]; const Vec3 S = b.at("j_shoulder"); const Open& o = s.open; const int C = chartHere(cArm);
        const float st[][2] = {{.066f,.000f},{.084f,.040f},{.104f,.080f},{.128f,.117f},{.156f,.152f},{.186f,.186f},{.216f,.216f},{.243f,.243f},{.263f,.263f},{.280f,.280f},{.297f,.297f},{.318f,.318f},{.345f,.345f},{.380f,.380f},{.415f,.415f},{.450f,.450f},{.484f,.484f},{.510f,.510f},{.529f,.529f},{.545f,.545f}};
        c.seam.push_back({was[12], -1}); int over = was[12]; c.seam.pop_back();
        for (size_t i = 0; i < sizeof st/sizeof st[0]; ++i) { Ring q; for (int k = 0; k < 16; ++k) { const float a = 2*kPi*k/16, t = lerpf(st[i][0],st[i][1],.5f+.5f*std::sin(a)), r = i > 16 ? .028f : .048f; const Vec3 ax(S.x, S.y-t, i > 16 ? .002f : 0); q.push_back(put(o.armOut(ax+Vec3(std::sin(a)*r,0,std::cos(a)*r)), o.armOut(ax + Vec3(0, i < 3 ? .012f : 0, 0)), kRay, false, armShares(t, i < 5 ? o.armShare(o.armOut(ax+Vec3(std::sin(a)*r,0,std::cos(a)*r))) : 1, std::max(0.f,-std::cos(a)*r)), i < 3 ? .5f : 0)); }
            tube(was,q,C); c.seam.push_back({over,q[12]}); over = q[12]; was = q; if (side && (i == 6 || i == 13)) c.armRing.insert(c.armRing.end(), q.begin(), q.end()); }
        hand(was);
    }
    void leg(const Ring& crotch) {                                // crotch: front, middle, back, on the midline
        Ring was; for (int j = 0; j <= 16; ++j) was.push_back(at(0,j)); was.push_back(crotch[2]); was.push_back(crotch[1]); was.push_back(crotch[0]);
        const Vec3 H = b.at("j_hip"); const Open& o = s.open; const int C = chartHere(cLeg);
        const float st[][4] = {{.868f,.900f,.838f,.852f},{.838f,.858f,.812f,.820f},{.803f,.812f,.790f,.795f},{.765f,.765f,.765f,.765f},{.728f,.728f,.728f,.728f},{.690f,.690f,.690f,.690f},{.652f,.652f,.652f,.652f},{.615f,.615f,.615f,.615f},{.580f,.580f,.580f,.580f},{.550f,.550f,.550f,.550f},{.526f,.526f,.526f,.526f},{.503f,.503f,.503f,.503f},{.480f,.480f,.480f,.480f},{.455f,.455f,.455f,.455f},{.425f,.425f,.425f,.425f},{.390f,.390f,.390f,.390f},{.352f,.352f,.352f,.352f},{.312f,.312f,.312f,.312f},{.272f,.272f,.272f,.272f},{.232f,.232f,.232f,.232f},{.192f,.192f,.192f,.192f},{.155f,.155f,.155f,.155f},{.124f,.124f,.124f,.124f},{.103f,.100f,.104f,.100f}};     // front, side, back, inside
        int over = was[18];
        for (size_t i = 0; i < sizeof st/sizeof st[0]; ++i) { Ring q; for (int k = 0; k < 20; ++k) { const float a = (-54+18*k)*kPi/180, sn = std::sin(a), cs = std::cos(a), y = lerpf(cs > 0 ? st[i][0] : st[i][2], sn > 0 ? st[i][1] : st[i][3], sn*sn), r = y > .6f ? .085f : y > .2f ? .055f : .036f; const Vec3 ax(H.x,y,y < .2f ? -.004f : 0), p = ax+Vec3(sn*r,0,cs*r); q.push_back(put(o.legOut(p), o.legOut(ax), kRay, false, legShares(p), i < 3 ? .5f : 0)); }
            tube(was,q,C); c.seam.push_back({over,q[18]}); over = q[18]; was = q; if (side && (i == 3 || i == 16)) c.legRing.insert(c.legRing.end(), q.begin(), q.end()); }
        // the foot: rings swing round from level to upright; front (z,y), heel or sole (z,y), half width
        const float ft[][5] = {{.047f,.086f,-.054f,.083f,.032f},{.054f,.078f,-.064f,.055f,.032f},{.063f,.071f,-.062f,.024f,.032f},{.075f,.064f,-.042f,.003f,.033f},{.090f,.057f,-.004f,.001f,.035f},{.105f,.051f,.038f,.003f,.039f},{.120f,.045f,.078f,.002f,.043f},{.134f,.039f,.110f,.001f,.046f},{.148f,.032f,.138f,.001f,.047f}};
        const float w = b.who.female ? .93f : 1.f; auto part = [this](int k) { return k >= 8 && k < 18 ? chartHere(cSole) : chartHere(cFoot); };
        for (size_t i = 0; i < sizeof ft/sizeof ft[0]; ++i) { const float* e = ft[i]; const Vec3 F(H.x,e[1],e[0]), D(H.x,e[3],e[2]), m = (F+D)*.5f; Ring q; for (int k = 0; k < 20; ++k) { const float a = (-54+18*k)*kPi/180; const Vec3 p = m + (F-m)*std::cos(a) + Vec3(std::sin(a)*e[4]*w,0,0), even = m + (F-m)*std::cos(a) + Vec3(std::sin(a)*e[4],0,0), c0 = m + Vec3(std::sin(a)*e[4]*w*(i > 5 ? .55f : .25f),0,0); q.push_back(putAs(o.legOut(even), o.legOut(p), o.legOut(c0), kRay, false, legShares(even), .35f)); } tube(was,q,part); was = q; }
        // toes
        struct Toe { Vec3 a, e; float r; }; std::vector<Toe> toes; const float tx[5] = {-.031f,-.007f,.009f,.0235f,.037f}, tz[5] = {.198f,.197f,.189f,.179f,.166f}, tr[5] = {.0125f,.0080f,.0076f,.0074f,.0074f}, tb[5] = {.152f,.156f,.152f,.145f,.135f};
        for (int t = 0; t < 5; ++t) { Toe q{ Vec3(H.x+tx[t]*w,.018f,tb[t]), Vec3(H.x+tx[t]*w,tr[t]+.001f,tz[t]-.002f), tr[t] };
            Vec3 lo(1e9f,1e9f,1e9f), hi = lo*-1.f; const std::string n = "toe_" + std::to_string(t+1) + "_"; for (const Part& p : b.parts) if (p.side == 1 && p.name.compare(0,n.size(),n) == 0) { lo = minV(lo,p.lo); hi = maxV(hi,p.hi); }
            if (lo.x < hi.x) { const Part* tip = nullptr, *root = nullptr; for (const Part& p : b.parts) if (p.side == 1 && p.name.compare(0,n.size(),n) == 0) { if (!tip || p.hi.z > tip->hi.z) tip = &p; if (!root || p.lo.z < root->lo.z) root = &p; } const Vec3 T = (tip->lo+tip->hi)*.5f, R = (root->lo+root->hi)*.5f; q.e = Vec3(T.x,T.y,tip->hi.z-.003f); q.a = Vec3(lerpf(T.x,R.x,.8f), lerpf(T.y,R.y,.7f), std::min(tb[t], hi.z-.022f)); q.r = std::max(tr[t]*.8f, .5f*(tip->hi.x-tip->lo.x)-.002f); }
            if (side) s.digit[6+t] = {q.a-Vec3(0,0,.02f), q.a, q.e}; toes.push_back(q); }
        Ring T, B, W; for (int i = 0; i <= 10; ++i) { T.push_back(was[(18+i)%20]); B.push_back(was[18-i]); }
        for (int t = 0; t < 4; ++t) { Vec3 p = (toes[t].a+toes[t+1].a)*.5f + Vec3(0,0,.004f); const float ex = (toes[t].a.x+toes[t].r + toes[t+1].a.x-toes[t+1].r)*.5f; p.x = ex; Shares sh{}; sh[g.toe[side]] = .75f; sh[g.foot[side]] = .25f; W.push_back(put(o.legOut(p), o.legOut(p-Vec3(0,0,.022f)), kRay, false, sh)); c.v.back().web = true; }
        const auto D = digits(T,B,W);
        for (int t = 0; t < 5; ++t) { const Toe& q = toes[t]; Ring ring = D[t].ring; const Vec3 ax = normalize(q.e-q.a); Shares sh = one(g.toe[side]); now = 6+t;
            for (float u : {.30f,.55f,.80f,.95f}) { const float y = u < .9f ? 1.f : .62f; Ring n; const Vec3 C0 = lerp(q.a,q.e,u); for (float an : D[t].angle) { const float r = an*kPi/180; const Vec3 d(-std::cos(r),std::sin(r),0); n.push_back(put(o.legOut(C0+d*(q.r*y)), o.legOut(u > .9f ? C0-ax*.004f : C0), kRay, false, sh)); }
                const int cut_ = palmSide(D[t].angle); tube(ring, n, cToe + (side ? 0 : 5) + t); c.seam.push_back({ring[cut_], n[cut_]}); ring = n; }
            cap(ring, D[t].m, D[t].n, cToe + (side ? 0 : 5) + t, [&](float,float) { return put(o.legOut(q.e+ax*.002f), o.legOut(q.e-ax*.008f), kRay, false, sh); }); now = 0; }
    }
    Cage draw() {
        trunk(); head();
        cut(13,17,6,10); cut(4,6,-1,1); cut(10,12,2,4); cut(kHead+kEye0,kHead+kEye1,1,5); cut(kHead+kEar0,kHead+kEar1,8,11); cut(kHead+kMouth0,kHead+kMouth1,-3,3); cut(kHead+kNose0,kHead+kNose0+1,0,1);
        side = 1; for (int r = 0; r+1 < (int)row.size(); ++r) for (int j = 0; j < N; ++j) if (!hole.count({r,j})) quad(row[r][j], row[r][(j+1)%N], row[r+1][(j+1)%N], row[r+1][j], r >= kCut ? cHead : j < 8 || j >= 24 ? cFront : cBack);
        for (int r = kCut; r+1 < (int)row.size(); ++r) c.seam.push_back({row[r][16],row[r+1][16]});
        crown(); mouth(); inset(block(4,6,-1,1), s.navel, Vec3(0,s.navel.y,.11f), {.0105f,.0055f});
        Ring crotch; for (float z : {.034f,.000f,-.036f}) { const Vec3 p(0,.864f,z); crotch.push_back(put(p, Vec3(0,.945f,z*.7f), kRay, false, trunkShares(p), .5f)); }
        for (side = 1; side >= 0; --side) { inset(block(10,12,2,4), s.bust, Vec3(.102f,1.300f,.12f), {.0150f,.0070f,.0036f}); arm(); leg(crotch); eye(); nostril(); ear(); }
        side = 1; std::vector<int> id(c.v.size(), -1); std::vector<CageVert> v; for (auto& q : c.f) for (int& k : q) { if (id[k] < 0) { id[k] = (int)v.size(); v.push_back(c.v[k]); } k = id[k]; }      // corners inside the blocks taken out are nobody's
        for (auto* l : {&c.seam,&c.crease}) for (auto& e : *l) { e.first = id[e.first]; e.second = id[e.second]; } for (auto* l : {&c.armRing,&c.legRing}) for (int& k : *l) k = id[k]; c.v.swap(v); return c;
    }
};
