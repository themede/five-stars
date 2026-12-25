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
struct CageVert { Vec3 p, o; Fit fit = kRay; bool last = false; Shares w{}; float loose = 0; int digit = 0; bool web = false; float beyond = 0; Vec3 even; float lip = 0; };      // lip: 1 upper, -1 lower, 0 the corner and everywhere else; beyond: metres past p the ray may go before it is taken to have run into the arm; p, o in the open pose; last: outermost crossing; loose: how freely it slides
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
            row.back().push_back(put(p, o, kRay, false, trunkShares(p), r > 12 || r < 2 ? .5f : 0)); if (r >= 10 && r < 16 && std::fabs(p.x) > .10f) c.v.back().beyond = (.022f+.055f*s.w.over)*(1+1.6f*s.w.over*sq(p.z-o.z)/std::max(1e-6f, lengthSq(p-o))); } }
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
    // Head rows 0..20: height in front, at the side, behind.
    static constexpr int kRows = 21;
    static constexpr float kFace[kRows][3] = {{1.571f,1.603f,1.612f},{1.578f,1.616f,1.626f},{1.586f,1.628f,1.640f},{1.595f,1.639f,1.653f},{1.604f,1.650f,1.666f},{1.613f,1.661f,1.678f},{1.622f,1.672f,1.690f},{1.631f,1.683f,1.702f},{1.637f,1.690f,1.709f},{1.643f,1.697f,1.716f},{1.649f,1.704f,1.722f},{1.655f,1.710f,1.729f},{1.661f,1.716f,1.735f},{1.668f,1.722f,1.741f},{1.679f,1.730f,1.749f},{1.690f,1.738f,1.756f},{1.701f,1.746f,1.762f},{1.712f,1.754f,1.768f},{1.724f,1.762f,1.773f},{1.738f,1.770f,1.778f},{1.754f,1.778f,1.783f}};
    static constexpr int kMouth0 = 3, kMouth1 = 7, kNose0 = 7, kNose1 = 13, kEye0 = 13, kEye1 = 17, kEar0 = 4, kEar1 = 10;
    Vec3 mark(const char* n, const Vec3& usual) const { const auto i = b.marks.find(n); return i == b.marks.end() ? usual : i->second; }
    // The heights above are of one face; this carries them to another: chin, mouth, wings of the nose, eyes, crown.
    float faceY(float y) const {
        const float was[] = { 1.574f, 1.6130f, 1.6450f, 1.690f, 1.805f }, is[] = { b.at("chin").y, mark("stomion", Vec3(0,1.6130f,0)).y, mark("alare", Vec3(0,1.6450f,0)).y, b.at("eye").y, b.at("vertex").y };
        if (y <= was[0]) return y + is[0]-was[0]; for (int i = 0; i < 4; ++i) if (y <= was[i+1]) return lerpf(is[i], is[i+1], (y-was[i])/(was[i+1]-was[i])); return y + is[4]-was[4];
    }
    // Straight in from the front: x and y stay as drawn.
    int frontRay(float x, float y, Fit fit = kRay, float loose = 0) { return put(Vec3(x,y,.130f), Vec3(x,y,.010f), fit, true, one(g.head), loose); }
    // From a place inside the flesh to the skin on that side.
    Vec3 land(const Vec3& o, const Vec3& way) const { const Vec3 u = normalize(way); float t = 0; while (t < .008f && s(o+u*t) > 0) t += .0002f; if (t >= .008f) return o; float was = s(o+u*t); for (; t < .030f; t += .0002f) { const float v = s(o+u*t); if (v > 0) return o+u*(t - .0002f*v/std::max(1e-7f, v-was)); was = v; } return o; }
    static constexpr float kStiff = -1;                        // `loose` of what must keep its place when the net is evened out
    void head() {
        side = 1;
        for (int r = 0; r < kRows; ++r) { row.push_back({}); for (int j = 0; j < N; ++j) {
            const float az = azimuth(j), q = std::min(az, 2*kPi-az)*180/kPi; float y = q < 45 ? kFace[r][0] : q < 100 ? lerpf(kFace[r][0],kFace[r][1],smoothstep01((q-45)/50)) : lerpf(kFace[r][1],kFace[r][2],smoothstep01((q-100)/80)); y = lerpf(y, faceY(y), y < 1.70f ? smoothstep01((100-q)/50) : 1.f);
            const float shrink = std::sqrt(std::max(.1f, 1-sq(std::max(0.f,y-1.700f)/.118f))), R = shrink/std::sqrt(sq(std::sin(az)/.075f)+sq(std::cos(az)/(std::cos(az) > 0 ? .100f : .098f)));
            Vec3 o(0, clampf(y,1.590f,1.715f), -.004f); if (r == 0) o.y = y+.050f; if (r == 1) o.y = y+.012f; if (r < 3 && q > 100) o.y = y;
            const Vec3 p(R*std::sin(az)*(r == 0 ? .88f : 1.f), y, o.z + R*std::cos(az)*(r == 0 ? .74f : 1.f)); const bool ear = q > 70 && q < 115 && r >= kEar0-1 && r <= kEar1+1;
            Shares w = one(g.head); const float k = r == 0 ? .75f : r == 1 ? .92f : 1, back = ease(110,160,q)*(r < 4 ? (4-r)*.12f : 0); w[g.head] = k-back; w[g.neck] = 1-w[g.head];
            row.back().push_back(put(p, o, ear ? kRayMeat : kRay, true, w, r < 3 ? .3f : 0)); } }
    }
    // Loops round the slit of the lids: the edge of the lid, the middle of the lid, its fold, the rim of the socket. The lines are the face's own.
    void eye(const face::Eye& E) {
        const Ring L = block(kHead+kEye0, kHead+kEye1, 1, 5); const Vec3 e = E.c; const int C = chartHere(cEye); const auto w = one(g.head);
        auto on = [](const face::Line& l, float u) { const float x = saturate(u)*(l.size()-1); const int i = std::min((int)x, (int)l.size()-2); return lerp(l[i], l[i+1], x-i); };
        struct P { float u; bool top; float in; }; P at_[16]; for (int k = 0; k <= 8; ++k) { const float x = k/8.f, u = lerpf(x, .5f-.5f*std::cos(kPi*x), .55f), in = 1-sq(2*x-1); at_[(14+k)%16] = {u,true,in}; if (k) at_[(6+k)%16] = {1-u,false,in}; }      // 14 the inner corner, 6 the outer one
        const float mid = .5f*(E.en.x+E.ex.x), half = .5f*(E.ex.x-E.en.x); auto ring = [&](float side_, float up, float share, float down) { Ring q; for (const P& p : at_) { const Vec3 r = on(p.top ? E.upper : E.lower, p.u), f = on(E.crease, p.u); const float x = mid+(r.x-mid)*(1+side_/half); q.push_back(frontRay(x, p.top ? lerpf(r.y, f.y, share)+up*(.35f+.65f*p.in) : r.y-down*(.35f+.65f*p.in), kRay, kStiff)); } return q; };
        const Ring a = ring(.0085f,.0075f,1.f,.0100f), k = ring(.0042f,.0016f,1.f,.0052f), l = ring(.0018f,.0002f,.55f,.0021f); tube(L,a,cHead); tube(a,k,cHead); tube(k,l,cHead);
        // the edge itself is as thick as the lid: its front, then its back on the ball
        Ring m, in, eq, far_; for (int i = 0; i < 16; ++i) { const P& p = at_[i]; const Vec3 r = on(p.top ? E.upper : E.lower, p.u), n = normalizeSafe(r-e, Vec3(0,0,1)); const float thick = lerpf(.0007f,.0016f,saturate(p.in*2.5f)); Vec3 q = r + n*thick + Vec3(0,p.top ? .0004f : -.0003f,0)*saturate(p.in*3); m.push_back(put(q, e, kFixed, false, w, kStiff)); in.push_back(put(r + n*.00015f + Vec3((mid-r.x)/half*-.0002f,p.top ? .0002f : -.0002f,0), e, kFixed, false, w, kStiff)); }
        for (int i = 0; i < 16; ++i) { const auto d = onRing(i,4,4); eq.push_back(put(e+Vec3(d.first*.0127f,d.second*.0127f,.0010f), e, kFixed, false, w)); far_.push_back(put(e+Vec3(d.first*.0092f,d.second*.0092f,-.0090f), e, kFixed, false, w)); }
        tube(l,m,cHead); tube(m,in,C); tube(in,eq,C); tube(eq,far_,C); cap(far_,4,4,C,[&](float u, float v) { const auto d = disc(u,v); return put(e+Vec3(d.first*.0092f,d.second*.0092f,-.0128f), e, kFixed, false, w); });
        for (int i = 0; i < 16; ++i) c.crease.push_back({m[i],m[(i+1)%16]});
    }
    // Loops round the slit of the lips: round the mouth, the border of the red, the middle of the red, the slit; then a pocket behind it, wide enough to open.
    void mouth(const face::Mouth& M) {
        side = 1; const Ring L = block(kHead+kMouth0, kHead+kMouth1, -3, 3); const auto w = one(g.head);
        struct P { float x; bool top; }; P at_[20]; for (int k = 0; k <= 10; ++k) { const float x = k/5.f-1, v = lerpf(x, std::sin(.5f*kPi*x), .5f); at_[(18+k)%20] = {v,true}; if (k) at_[(8+k)%20] = {-v,false}; }      // 18 and 8 the corners
        auto ring = [&](float side_, float share, float up, float down) { Ring q; for (const P& p : at_) { const float ax = std::fabs(p.x)*M.ch.x, x = p.x*(M.ch.x+side_), y0 = M.slitY(ax), in = std::sqrt(std::max(0.f, 1-sq(p.x))); q.push_back(frontRay(x, p.top ? y0+share*M.upH(ax)+up*in : y0-share*M.loH(ax)-down*in, kRay, kStiff)); } return q; };
        const Ring a = ring(.0085f,1.f,.0045f,.0070f), k = ring(.0022f,1.02f,.0002f,.0003f), l = ring(.0008f,.45f,.0002f,.0002f); tube(L,a,cHead); tube(a,k,cHead); tube(k,l,cHead);
        auto fixed = [&](float side_, float open_, float back) { Ring q; for (const P& p : at_) { const float ax = std::fabs(p.x)*M.ch.x, in = std::sqrt(std::max(0.f, 1-sq(p.x))); q.push_back(put(Vec3(p.x*(M.ch.x+side_), M.slitY(ax)+(p.top ? open_ : -open_)*in, M.sagZ(ax)-back), Vec3(0,M.st.y,0), kFixed, false, w, kStiff)); } return q; };
        const Ring m = fixed(-.0003f,.00022f,.0004f), in = fixed(-.0012f,.0004f,.0060f), bag = fixed(-.0020f,.0090f,.0120f); Ring far_; for (int i = 0; i < 20; ++i) { const auto d = onRing(i,6,4); far_.push_back(put(Vec3(d.first*.0170f, M.st.y+d.second*.0090f, M.st.z-.0330f), Vec3(0,M.st.y,0), kFixed, false, w)); }
        tube(l,m,cHead); tube(m,in,cMouth); tube(in,bag,cMouth); tube(bag,far_,cMouth); cap(far_,6,4,cMouth,[&](float u, float v) { const auto d = disc(u,v); return put(Vec3(d.first*.017f, M.st.y+d.second*.009f, M.st.z-.040f), Vec3(0,M.st.y,0), kFixed, false, w); });
        for (const Ring* q : std::initializer_list<const Ring*>{ &k, &l, &m, &in, &bag, &far_ }) for (int i = 0; i < 20; ++i) c.v[(*q)[i]].lip = std::fabs(at_[i].x) > .999f ? 0.f : (at_[i].top ? 1.f : -1.f)*std::sqrt(1-sq(at_[i].x));
        for (int i = 0; i < 20; ++i) c.crease.push_back({m[i],m[(i+1)%20]});
    }
    // The nose: a loop in the furrow round it, one on the wings, and a net of six by six over
    // tip, bridge and under side, with a nostril let in on either side. i runs over the face from -x to +x, r from the lip up to the bridge.
    void nose(const face::Nose& N) {
        side = 1; const Ring L = block(kHead+kNose0, kHead+kNose1, -3, 3); const auto w = one(g.head); const Vec3 T = N.tip, sn = N.sn, al = N.al; const float mm = .001f;
        auto at_ = [&](float k, float dy, float z) { return Vec3(al.x*k, al.y+dy*mm, lerpf(al.z, T.z, z)); };
        const Vec3 W2 = at_(.66f,2.5f,.42f), W3(al.x-2.6f*mm, al.y+.9f*mm, al.z+2.6f*mm), W4(al.x-3*mm, al.y-.4f*mm, al.z-2.4f*mm), W5(al.x*.72f, al.y-2.6f*mm, al.z-4.2f*mm);
        auto front = [&](float x, float y) { for (float z = .135f; z > .05f; z -= .0004f) if (s(Vec3(x,y,z)) < 0) return Vec3(x,y,z); return Vec3(x,y,.09f); };
        // which: 0 the furrow, 1 the wing's height and what goes on from it, 2 inside
        auto place = [&](int which, int i, int r) -> Vec3 { const float ty = T.y;
            if (which == 0) { static const float side_[7] = {2.5f,3.6f,3.8f,3.4f,2.2f,.4f,-2.6f}, up[7] = {-5.0f,-2.2f,1.2f,4.4f,7.6f,10.6f,0}; if (r == 6) { static const float x[4] = {0,.30f,.58f,.84f}; return front(x[i-3]*al.x, ty+(15.5f-.5f*(i-3))*mm); } if (r == 0 && i < 6) return front((i-3)*(al.x*.34f), sn.y-(4.0f+.3f*(i-3))*mm); return front(al.x+side_[r]*mm, al.y+up[r]*mm); }
            if (which == 1) { if (r == 6) { static const float x[4] = {0,.27f,.50f,.70f}; return front(x[i-3]*al.x, ty+(10.5f-.2f*(i-3))*mm); }
                if (i == 6) switch (r) { case 0: return land(W5, Vec3(.35f,-1,.15f)); case 1: return land(W4, Vec3(1,-.05f,-.15f)); case 2: return land(W3, Vec3(1,.05f,.10f)); case 3: return land(lerp(W3,W2,.55f), Vec3(1,.10f,.25f)); case 4: return land(W2+Vec3(0,1.5f*mm,-1*mm), Vec3(1,.55f,.35f)); default: return land(at_(.40f,7.5f,.38f), Vec3(1,.45f,.40f)); }
                return front((i-3)*al.x*.27f, sn.y-.8f*mm); }
            if (i == 3) switch (r) { case 1: return land(Vec3(0,sn.y+4*mm,lerpf(sn.z,T.z,.12f)), Vec3(0,-1,.1f)); case 2: return land(Vec3(0,sn.y+5*mm,lerpf(sn.z,T.z,.36f)), Vec3(0,-1,.05f)); case 3: return land(Vec3(0,ty+1*mm,T.z-8*mm), Vec3(0,-1,.12f)); case 4: return land(Vec3(0,ty,T.z-7*mm), Vec3(0,-.12f,1)); default: return land(Vec3(0,ty+1*mm,T.z-9*mm), Vec3(0,.85f,1)); }
            if (i == 4) switch (r) { case 1: return land(Vec3(1.6f*mm,sn.y+4*mm,lerpf(sn.z,T.z,.10f)), Vec3(.33f,-1,0)); case 2: return land(Vec3(1.5f*mm,sn.y+5*mm,lerpf(sn.z,T.z,.34f)), Vec3(.24f,-1,0)); case 3: return land(Vec3(3.0f*mm,ty+1*mm,T.z-8*mm), Vec3(.12f,-1,0)); case 4: return land(Vec3(1.5f*mm,ty,T.z-7*mm), Vec3(.62f,-.10f,1)); default: return land(Vec3(1.5f*mm,ty+1*mm,T.z-9*mm), Vec3(.50f,.85f,.85f)); }
            switch (r) { case 1: return land(W4+Vec3(-1*mm,0,0), Vec3(-.45f,-1,0)); case 2: return land(W3+Vec3(-.3f*mm,1*mm,0), Vec3(-.42f,-1,.0f)); case 3: return land(W2+Vec3(-1*mm,1*mm,0), Vec3(-.12f,-1,0)); case 4: return land(W2+Vec3(-2.5f*mm,1.5f*mm,1*mm), Vec3(.75f,.15f,1)); default: return land(at_(.30f,6.5f,.55f), Vec3(.85f,.75f,.75f)); } };
        auto vert = [&](int which, int i, int r) { const bool left = i < 3; Vec3 p = place(which, left ? 6-i : i, r); if (i == 3) p.x = 0; if (left) p.x = -p.x; return put(p, Vec3(0,p.y,p.z-.03f), kNear, false, w, kStiff); };
        auto round = [&](int which) { Ring q; for (int i = 0; i < 6; ++i) q.push_back(vert(which,i,6)); for (int r = 6; r > 0; --r) q.push_back(vert(which,6,r)); for (int i = 6; i > 0; --i) q.push_back(vert(which,i,0)); for (int r = 0; r < 6; ++r) q.push_back(vert(which,0,r)); return q; };
        const Ring a = round(0), k = round(1); tube(L,a,cHead); tube(a,k,cHead);
        int G[7][7]; for (int i = 0; i < 6; ++i) { G[6][i] = k[i]; G[6-i][6] = k[6+i]; G[0][6-i] = k[12+i]; G[i][0] = k[18+i]; } for (int r = 1; r < 6; ++r) for (int i = 1; i < 6; ++i) G[r][i] = vert(2,i,r);
        for (int r = 0; r < 6; ++r) for (int i = 0; i < 6; ++i) if (!((r == 1 || r == 2) && (i == 1 || i == 4))) quad(G[r][i], G[r][i+1], G[r+1][i+1], G[r+1][i], cHead);
        for (int s_ = 0; s_ < 2; ++s_) { const int i = s_ ? 4 : 1, C = s_ ? cNostril : cNostrilL; const float sx = s_ ? 1.f : -1.f; const Ring rim = { G[3][i],G[3][i+1],G[2][i+1],G[1][i+1],G[1][i],G[2][i] };
            static const float e[6][2] = {{-.6f,.8f},{.6f,.8f},{1,0},{.6f,-.8f},{-.6f,-.8f},{-1,0}}; const Vec3 o(al.x*.455f, sn.y-.5f*mm, lerpf(sn.z,T.z,.27f)), lng = normalize(Vec3(-.42f,.25f,.87f)), out = normalize(Vec3(.90f,.05f,.42f));
            auto ring = [&](const Vec3& c0, float a_, float b_) { Ring q; for (auto& d : e) { Vec3 p = o + c0*mm + out*(d[0]*sx*b_*mm) + lng*(d[1]*a_*mm); if (!s_) p.x = -p.x; q.push_back(put(p, o, kFixed, false, w, kStiff)); } return q; };
            const Ring in = ring(Vec3(-.3f,3.6f,-1.0f),3.9f,2.0f), deep = ring(Vec3(-1.1f,9,-5),3.2f,1.8f); tube(rim,in,C); tube(in,deep,C); cap(deep,1,2,C,[](float,float) { return 0; }); }
    }
    // The ear in the frame of its own plate (u to the front, v up, millimetres): the root on the head, the back of the plate, the edge,
    // the rolled rim, the groove behind it, the inner fold, and down into the shell. In front it runs over into the cheek.
    void ear(const face::Ear& E) {
        const Ring L = block(kHead+kEar0, kHead+kEar1, 8, 11); const auto w = one(g.head); const int C = chartHere(cEar); const face::Line out = face::Ear::outline(), shell = face::Ear::concha(); struct Q { float u, v; }; const Q c0{-6.5f,-1.f};
        auto reach = [&](const face::Line& l, Q d) { float best = 0; for (size_t i = 0; i < l.size(); ++i) { const Vec3 a = l[i], b_ = l[(i+1)%l.size()]; const float ax = a.x-c0.u, ay = a.y-c0.v, ex = b_.x-a.x, ey = b_.y-a.y, D = d.u*ey-d.v*ex; if (std::fabs(D) < 1e-9f) continue; const float t = (ax*ey-ay*ex)/D, k = (ax*d.v-ay*d.u)/D; if (t > 0 && k >= -1e-4f && k <= 1.0001f) best = std::max(best, t); } return best; };
        struct Way { Q o, i; float front; }; std::vector<Way> W; for (int i = 0; i < 18; ++i) { const auto d = onRing(i,3,6); Q q{-d.first*15.f, d.second*32.f}; const float a = reach(out,q), b_ = reach(shell,q); Way x; x.o = {c0.u+q.u*a, c0.v+q.v*a}; x.i = {c0.u+q.u*b_, c0.v+q.v*b_}; x.front = smoothstep01((x.o.u-1.f)/5.f)*(1-smoothstep01((x.o.v-11)/8))*(1-smoothstep01((-x.o.v-22)/7)); W.push_back(x); }
        auto on = [&](Q q, float h, float loose = kStiff) { const Vec3 p = E.at(q.u,q.v,E.w(q.u,q.v)+h); return put(p, p, kNear, false, w, loose); };
        auto back = [&](Q q) { return put(E.at(q.u,q.v,E.w(q.u,q.v)-3.4f), Vec3(0,0,0), kFixed, false, w, kStiff); };      // a little thicker than drawn: nobody sees it, and front and back never meet
        auto head_ = [&](Q q, Fit fit) { const Vec3 p = E.at(q.u,q.v,2.f); return put(p, Vec3(.012f,p.y,p.z), fit, true, w, fit == kRay ? kStiff : 0); };
        auto mix = [](Q a, Q b_, float t) { return Q{lerpf(a.u,b_.u,t), lerpf(a.v,b_.v,t)}; }; auto away = [&](Q q, float k, float d) { const float x = q.u-c0.u, y = q.v-c0.v, l = std::max(1e-3f, std::sqrt(x*x+y*y)); return Q{c0.u+x*k+d*x/l, c0.v+y*k+d*y/l}; };
        Ring a, k, h, r, t, u, v; for (const Way& x : W) { const bool f = x.front > .5f;
            a.push_back(head_(mix(away(x.o,.74f,0), away(x.o,1,5.5f), x.front), f ? kRay : kRayMeat)); k.push_back(f ? head_(away(x.o,1,2.6f), kRay) : back(away(x.o,.88f,0)));
            h.push_back(on(away(x.o,1,.6f), f ? 1.2f : .2f)); r.push_back(on(away(x.o,.93f,0), 2.8f)); t.push_back(on(mix(x.o,x.i,.45f), 1.9f)); u.push_back(on(mix(x.o,x.i,.92f), 1.9f)); v.push_back(on(away(x.i,.66f,0), 1.9f)); }
        tube(L,a,cHead); tube(a,k,C); tube(k,h,C); tube(h,r,C); tube(r,t,C); tube(t,u,C); tube(u,v,C); cap(v,3,6,C,[&](float x, float y) { const auto d = disc(x,y); Q q{-d.first*15.f, d.second*32.f}; const float b_ = .66f*reach(shell,Q{q.u+1e-4f,q.v}); return on(Q{c0.u+q.u*b_, c0.v+q.v*b_}, 1.9f); });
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
        cut(13,17,6,10); cut(4,6,-1,1); cut(10,12,2,4); cut(kHead+kEye0,kHead+kEye1,1,5); cut(kHead+kEar0,kHead+kEar1,8,11); cut(kHead+kMouth0,kHead+kMouth1,-3,3); cut(kHead+kNose0,kHead+kNose1,-3,0); cut(kHead+kNose0,kHead+kNose1,0,3);
        side = 1; for (int r = 0; r+1 < (int)row.size(); ++r) for (int j = 0; j < N; ++j) if (!hole.count({r,j})) quad(row[r][j], row[r][(j+1)%N], row[r+1][(j+1)%N], row[r+1][j], r >= kCut ? cHead : j < 8 || j >= 24 ? cFront : cBack);
        for (int r = kCut; r+1 < (int)row.size(); ++r) c.seam.push_back({row[r][16],row[r+1][16]});
        const face::Form* F = face::formOf(b); crown(); mouth(F->mouth); nose(F->nose); inset(block(4,6,-1,1), s.navel, Vec3(0,s.navel.y,.11f), {.0105f,.0055f});
        Ring crotch; for (float z : {.034f,.000f,-.036f}) { const Vec3 p(0,.864f,z); crotch.push_back(put(p, Vec3(0,.945f,z*.7f), kRay, false, trunkShares(p), .5f)); }
        for (side = 1; side >= 0; --side) { inset(block(10,12,2,4), s.bust, Vec3(.102f,1.300f,.12f), {.0150f,.0070f,.0036f}); arm(); leg(crotch); eye(F->eye); ear(F->ear); }
        side = 1; std::vector<int> id(c.v.size(), -1); std::vector<CageVert> v; for (auto& q : c.f) for (int& k : q) { if (id[k] < 0) { id[k] = (int)v.size(); v.push_back(c.v[k]); } k = id[k]; }      // corners inside the blocks taken out are nobody's
        for (auto* l : {&c.seam,&c.crease}) for (auto& e : *l) { e.first = id[e.first]; e.second = id[e.second]; } for (auto* l : {&c.armRing,&c.legRing}) for (int& k : *l) k = id[k]; c.v.swap(v); return c;
    }
};
