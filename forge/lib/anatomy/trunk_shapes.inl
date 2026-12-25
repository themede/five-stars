// trunk_shapes.inl - what the trunk is made with: a tube whose flat side turns
// (ribs), a plate of varying thickness that can be draped over what lies under
// it (muscles, wing of the hip bone), and the hull of the chest and belly.
// Included by trunk.h inside namespace anat::trunk.

// A smooth curve through points, t = 0..1 over their numbers.
inline float crv(const std::vector<float>& v, float t) {
    const int n = (int)v.size() - 1; const float x = clampf(t, 0.f, 1.f)*n; const int i = std::min((int)x, n-1); auto g = [&](int k) { return v[std::clamp(k, 0, n)]; };
    return Loft::cr(g(i-1), g(i), g(i+1), g(i+2), x-i);
}
inline Vec3 crv(const std::vector<Vec3>& v, float t) {
    const int n = (int)v.size() - 1; const float x = clampf(t, 0.f, 1.f)*n; const int i = std::min((int)x, n-1); auto g = [&](int k) { return v[std::clamp(k, 0, n)]; };
    const Vec3 a = g(i-1), b = g(i), c = g(i+1), d = g(i+2); return Vec3(Loft::cr(a.x,b.x,c.x,d.x,x-i), Loft::cr(a.y,b.y,c.y,d.y,x-i), Loft::cr(a.z,b.z,c.z,d.z,x-i));
}

// ---------------------------------------------------------------- ribbon ---
// Like Strand, but every knot has its own flat direction, and far segments cost little.
struct RKnot { Vec3 p; float rx, rz; Vec3 wide; };
struct Ribbon {
    std::vector<RKnot> k;
    Ribbon(const std::vector<RKnot>& c, int per = 5) {
        std::vector<Vec3> p, w; std::vector<float> a, b; for (auto& q : c) { p.push_back(q.p); w.push_back(q.wide); a.push_back(q.rx); b.push_back(q.rz); }
        const int n = ((int)c.size()-1)*per; for (int i = 0; i <= n; ++i) { const float t = (float)i/n; k.push_back({crv(p,t), std::max(3e-4f,crv(a,t)), std::max(3e-4f,crv(b,t)), normalizeSafe(crv(w,t), Vec3(0,1,0))}); }
    }
    float operator()(const Vec3& p) const {
        float best = 1e9f;
        for (size_t i = 0; i + 1 < k.size(); ++i) {
            const Vec3 a = k[i].p, d = k[i+1].p - a; const float l2 = std::max(1e-12f, dot(d,d)), t = saturate(dot(p-a,d)/l2); const Vec3 q = p - a - d*t; const float len = length(q);
            const float rx = lerpf(k[i].rx,k[i+1].rx,t), rz = lerpf(k[i].rz,k[i+1].rz,t); if (len - std::max(rx,rz) > best) continue;
            const Vec3 along = d*(1/std::sqrt(l2)), w0 = lerp(k[i].wide,k[i+1].wide,t), w = normalizeSafe(w0 - along*dot(w0,along), Vec3(0,0,1));
            const float x = dot(q,w), rest = length(q - w*x), k0 = std::sqrt(sq(x/rx) + sq(rest/rz)), k1 = std::sqrt(sq(x/(rx*rx)) + sq(rest/(rz*rz)));
            best = std::min(best, k1 > 1e-6f ? k0*(k0-1)/k1 : -std::min(rx,rz));
        }
        return best;
    }
    void box(Vec3& lo, Vec3& hi, float pad = .004f) const { lo = Vec3(1e9f,1e9f,1e9f); hi = lo*-1.f; for (auto& q : k) { const float r = std::max(q.rx,q.rz)+pad; lo = minV(lo, q.p-Vec3(r,r,r)); hi = maxV(hi, q.p+Vec3(r,r,r)); } }
};

// ----------------------------------------------------------------- plate ---
// A sheet given by a grid of points on its middle surface: u runs along the
// fibres (origin to insertion), v across them. T is half the thickness; where T
// is negative there is nothing, which is how a toothed or notched edge is cut.
// The distance is to the triangles of the grid, found through a table of cells.
struct Plate {
    int nu = 0, nv = 0; std::vector<Vec3> P; std::vector<float> T;
    typedef std::vector<std::vector<Vec3>> Rows;         // rows[k]: a line across the fibres, from v = 0 to v = 1
    Plate(const Rows& rows, int alongN, int acrossN) : nu(alongN), nv(acrossN), P((nu+1)*(nv+1)), T(P.size(), .003f) {
        for (int j = 0; j <= nv; ++j) { std::vector<Vec3> way; for (auto& r : rows) way.push_back(crv(r, (float)j/nv)); for (int i = 0; i <= nu; ++i) P[at(i,j)] = crv(way, (float)i/nu); }
    }
    int at(int i, int j) const { return j*(nu+1)+i; }
    Plate& thick(const std::function<float(float,float)>& t) { for (int j = 0; j <= nv; ++j) for (int i = 0; i <= nu; ++i) T[at(i,j)] = t((float)i/nu, (float)j/nv); return *this; }
    Plate& move(const std::function<Vec3(const Vec3&,float,float)>& f) { for (int j = 0; j <= nv; ++j) for (int i = 0; i <= nu; ++i) P[at(i,j)] = f(P[at(i,j)], (float)i/nu, (float)j/nv); return *this; }
    // Pulls the fibres taut and lays them on `under` (negative inside), pushing along `out`. The two ends stay.
    Plate& drape(const Field& under, const std::function<Vec3(const Vec3&)>& out, int times = 40, float tight = .35f, float across = .12f) {
        for (int it = 0; it <= times; ++it) {
            if (it < times) { std::vector<Vec3> Q = P; for (int j = 0; j <= nv; ++j) for (int i = 1; i < nu; ++i) { const Vec3 u = (P[at(i-1,j)]+P[at(i+1,j)])*.5f; Vec3 q = lerp(P[at(i,j)], u, tight); if (j && j < nv) q = lerp(q, (P[at(i,j-1)]+P[at(i,j+1)])*.5f, across); Q[at(i,j)] = q; } P.swap(Q); }
            for (int j = 0; j <= nv; ++j) for (int i = 1; i < nu; ++i) { Vec3& p = P[at(i,j)]; const float t = std::max(T[at(i,j)], .001f); for (int s = 0; s < 3; ++s) { const float d = under(p); if (d >= t) break; p = p + out(p)*std::min(t-d, .02f); } }
        }
        return *this;
    }
    Field field(Vec3& lo, Vec3& hi) const {
        struct Tri { Vec3 a, b, c; float ta, tb, tc; };
        struct Cells { std::vector<Tri> t; std::vector<uint32_t> start; std::vector<std::pair<float,uint32_t>> list; Vec3 lo; int nx, ny, nz; float c; };
        auto g = std::make_shared<Cells>(); const float band = .024f; g->c = .010f; float tm = 0; lo = Vec3(1e9f,1e9f,1e9f); hi = lo*-1.f;
        for (size_t i = 0; i < P.size(); ++i) { const float r = std::max(T[i], 0.f)+.004f; tm = std::max(tm, T[i]); lo = minV(lo, P[i]-Vec3(r,r,r)); hi = maxV(hi, P[i]+Vec3(r,r,r)); }
        for (int j = 0; j < nv; ++j) for (int i = 0; i < nu; ++i) { const int a = at(i,j), b = at(i+1,j), c = at(i+1,j+1), d = at(i,j+1); if (std::max(std::max(T[a],T[b]),std::max(T[c],T[d])) <= 0) continue; g->t.push_back({P[a],P[b],P[c],T[a],T[b],T[c]}); g->t.push_back({P[a],P[c],P[d],T[a],T[c],T[d]}); }
        const float pad = band + g->c; g->lo = lo - Vec3(pad,pad,pad); const Vec3 e = hi - lo; g->nx = (int)((e.x+2*pad)/g->c)+1; g->ny = (int)((e.y+2*pad)/g->c)+1; g->nz = (int)((e.z+2*pad)/g->c)+1;
        auto one = [](const Tri& t, const Vec3& p) {             // closest point on a triangle (Ericson), minus the thickness there
            const Vec3 ab = t.b-t.a, ac = t.c-t.a, ap = p-t.a; const float d1 = dot(ab,ap), d2 = dot(ac,ap); float v, w;
            if (d1 <= 0 && d2 <= 0) { v = w = 0; } else { const Vec3 bp = p-t.b; const float d3 = dot(ab,bp), d4 = dot(ac,bp);
            if (d3 >= 0 && d4 <= d3) { v = 1; w = 0; } else { const float vc = d1*d4-d3*d2; if (vc <= 0 && d1 >= 0 && d3 <= 0) { v = d1/std::max(1e-14f,d1-d3); w = 0; } else { const Vec3 cp = p-t.c; const float d5 = dot(ab,cp), d6 = dot(ac,cp);
            if (d6 >= 0 && d5 <= d6) { v = 0; w = 1; } else { const float vb = d5*d2-d1*d6; if (vb <= 0 && d2 >= 0 && d6 <= 0) { v = 0; w = d2/std::max(1e-14f,d2-d6); } else { const float va = d3*d6-d5*d4;
            if (va <= 0 && d4-d3 >= 0 && d5-d6 >= 0) { w = (d4-d3)/std::max(1e-14f,(d4-d3)+(d5-d6)); v = 1-w; } else { const float q = 1/std::max(1e-20f,va+vb+vc); v = vb*q; w = vc*q; } } } } } }
            return length(ap - ab*v - ac*w) - (t.ta*(1-v-w) + t.tb*v + t.tc*w);
        };
        const int N = g->nx*g->ny*g->nz; std::vector<std::vector<std::pair<uint32_t,float>>> in(N); const float half = g->c*.8661f;
        for (uint32_t k = 0; k < g->t.size(); ++k) {
            const Tri& t = g->t[k]; const float r = band + std::max(0.f, std::max(t.ta, std::max(t.tb,t.tc))); const Vec3 l = minV(t.a,minV(t.b,t.c))-Vec3(r,r,r)-g->lo, h = maxV(t.a,maxV(t.b,t.c))+Vec3(r,r,r)-g->lo;
            for (int z = std::max(0,(int)(l.z/g->c)); z <= std::min(g->nz-1,(int)(h.z/g->c)); ++z) for (int y = std::max(0,(int)(l.y/g->c)); y <= std::min(g->ny-1,(int)(h.y/g->c)); ++y) for (int x = std::max(0,(int)(l.x/g->c)); x <= std::min(g->nx-1,(int)(h.x/g->c)); ++x)
                in[(z*g->ny+y)*g->nx+x].push_back({k, one(t, g->lo + Vec3(x+.5f,y+.5f,z+.5f)*g->c)});
        }
        g->start.push_back(0); for (auto& l : in) { float m = 1e9f; for (auto& q : l) m = std::min(m, q.second); const size_t s0 = g->list.size(); for (auto& q : l) if (q.second <= m + 3.4f*half) g->list.push_back({q.second, q.first}); std::sort(g->list.begin()+s0, g->list.end()); g->start.push_back((uint32_t)g->list.size()); }
        const Vec3 LO = lo, HI = hi;
        return [g, one, band, LO, HI](const Vec3& p) {
            const float away = length(maxV(maxV(LO-p, p-HI), Vec3(0,0,0))); if (away > band) return away;
            const Vec3 q = (p - g->lo)*(1/g->c); const int x = std::clamp((int)q.x,0,g->nx-1), y = std::clamp((int)q.y,0,g->ny-1), z = std::clamp((int)q.z,0,g->nz-1); const int i = (z*g->ny+y)*g->nx+x;
            const float slip = 1.6f*length(p - g->lo - Vec3(x+.5f,y+.5f,z+.5f)*g->c);     // nearest to the middle of the cell first: stop when none can be nearer (1.6: the thickness changes too)
            float d = band; for (uint32_t k = g->start[i]; k < g->start[i+1]; ++k) { if (g->list[k].first - slip > d) break; d = std::min(d, one(g->t[g->list[k].second], p)); } return d;
        };
    }
};
// Turns every triangle the way its neighbours go. surfaceNets turns each by its own normal, which goes wrong in the
// cells where a thin sheet has both faces; for the viewer, after the mesh is made (docs/anatomy/trunk.md, Wiring).
inline void windAlike(TriMesh& m) {
    std::unordered_map<uint64_t, std::vector<uint32_t>> by; const uint32_t n = (uint32_t)m.tris(); auto key = [](uint32_t a, uint32_t b) { if (a > b) std::swap(a,b); return ((uint64_t)a<<32)|b; };
    for (uint32_t t = 0; t < n; ++t) for (int q = 0; q < 3; ++q) by[key(m.i[t*3+q], m.i[t*3+(q+1)%3])].push_back(t);
    std::vector<char> seen(n, 0); auto goes = [&](uint32_t t, uint32_t a, uint32_t b) { for (int q = 0; q < 3; ++q) if (m.i[t*3+q] == a && m.i[t*3+(q+1)%3] == b) return true; return false; };
    for (uint32_t s = 0; s < n; ++s) if (!seen[s]) {
        std::vector<uint32_t> all(1, s); seen[s] = 1; for (size_t k = 0; k < all.size(); ++k) { const uint32_t t = all[k]; for (int q = 0; q < 3; ++q) { const uint32_t a = m.i[t*3+q], b = m.i[t*3+(q+1)%3]; const auto& l = by[key(a,b)]; if (l.size() != 2) continue; const uint32_t o = l[0] == t ? l[1] : l[0]; if (seen[o]) continue; seen[o] = 1; if (goes(o,a,b)) std::swap(m.i[o*3+1], m.i[o*3+2]); all.push_back(o); } }
        double way = 0; for (uint32_t t : all) { const FV &a = m.v[m.i[t*3]], &b = m.v[m.i[t*3+1]], &c = m.v[m.i[t*3+2]]; way += dot(cross(b.p-a.p, c.p-a.p), a.n+b.n+c.n); } if (way < 0) for (uint32_t t : all) std::swap(m.i[t*3+1], m.i[t*3+2]);
    }
}
inline void addPlate(Body& b, const std::string& n, Layer l, const int bone[2], const Plate& s) { Vec3 lo, hi; Field f = s.field(lo, hi); b.pair(n, l, bone, f, lo, hi); }
// Rounded off towards the edges: 1 in the middle, 0 at the rim. e: how much of the way the rounding takes.
inline float rim(float t, float e) { const float x = saturate(std::min(t, 1-t)/e); return std::sqrt(std::max(0.f, 1-sq(1-x))); }

// ------------------------------------------------------------------ hull ---
// The outside of the rib cage, and below it the inside of the belly wall, as
// one closed form: at every height a rounded section of half width W between a
// front z F and a back z B. th: angle from the back (0) over the side (90) to the front (180).
struct Hull {
    bool fem;
    struct Row { float y, W, F, B; };
    static const std::vector<Row>& rows(bool f) {
        static const std::vector<Row> m = { {.90f,.070f,.055f,-.050f}, {.95f,.100f,.072f,-.056f}, {1.00f,.114f,.082f,-.060f}, {1.05f,.107f,.085f,-.058f}, {1.10f,.103f,.084f,-.060f}, {1.14f,.115f,.092f,-.071f}, {1.19f,.132f,.098f,-.086f}, {1.24f,.140f,.098f,-.096f},
            {1.29f,.142f,.099f,-.103f}, {1.34f,.134f,.086f,-.102f}, {1.38f,.121f,.074f,-.096f}, {1.42f,.106f,.063f,-.086f}, {1.45f,.090f,.053f,-.073f}, {1.48f,.066f,.040f,-.055f}, {1.51f,.045f,.028f,-.036f} };
        static const std::vector<Row> w = { {.90f,.072f,.055f,-.050f}, {.95f,.102f,.070f,-.056f}, {1.00f,.112f,.078f,-.060f}, {1.05f,.099f,.076f,-.058f}, {1.10f,.079f,.066f,-.055f}, {1.14f,.094f,.077f,-.066f}, {1.19f,.111f,.085f,-.079f}, {1.24f,.121f,.087f,-.088f},
            {1.29f,.121f,.084f,-.092f}, {1.34f,.116f,.078f,-.092f}, {1.38f,.108f,.071f,-.089f}, {1.42f,.096f,.062f,-.081f}, {1.45f,.083f,.053f,-.070f}, {1.48f,.062f,.040f,-.054f}, {1.51f,.043f,.028f,-.036f} };
        return f ? w : m;
    }
    Row sec(float y) const {
        const auto& r = rows(fem); const int n = (int)r.size(); if (y <= r[0].y) return r[0]; if (y >= r[n-1].y) return r[n-1]; int i = 0; while (y > r[i+1].y) ++i; const float t = (y-r[i].y)/(r[i+1].y-r[i].y);
        auto g = [&](int k) -> const Row& { return r[std::clamp(k,0,n-1)]; }; auto q = [&](float Row::*m) { return Loft::cr(g(i-1).*m, g(i).*m, g(i+1).*m, g(i+2).*m, t); }; return {y, q(&Row::W), q(&Row::F), q(&Row::B)};
    }
    static constexpr float kE = .87f;                    // 2 / the exponent of the section: a little boxier than an ellipse
    Vec3 on(float th, float y) const { const Row r = sec(y); const float a = th*kPi/180, s = std::sin(a), c = std::cos(a); return Vec3(r.W*std::pow(std::max(0.f,s),kE), y, (r.F+r.B)*.5f - (r.F-r.B)*.5f*(c < 0 ? -1.f : 1.f)*std::pow(std::fabs(c),kE)); }
    Vec3 normal(float th, float y) const { const float t = clampf(th, 2.f, 178.f); return normalizeSafe(cross(on(t,y+.004f)-on(t,y-.004f), on(t+1,y)-on(t-1,y)), Vec3(1,0,0)); }
    Vec3 operator()(float th, float y, float off = 0) const { return on(th,y) + normal(th,y)*off; }
    float front(float x, float y) const { return 180 - side(x,y); }     // the angle of a point given by its x, in front
    float side(float x, float y) const { return std::asin(std::pow(clampf(x/sec(y).W,0.f,1.f), 1/kE))*180/kPi; }   // the same behind
    Vec3 atFront(float x, float y, float off = 0) const { return (*this)(front(x,y), y, off); }
    float dist(const Vec3& p) const { const Row r = sec(p.y); const Vec3 q(p.x, 0, p.z-(r.F+r.B)*.5f); const float n = 2/kE, m = std::pow(std::pow(std::fabs(q.x)/r.W,n) + std::pow(std::fabs(q.z)/((r.F-r.B)*.5f),n), 1/n); return m < 1e-4f ? -.08f : length(q)*(1-1/m); }
    static Vec3 out(const Vec3& p) { return normalizeSafe(Vec3(p.x, 0, p.z), Vec3(1,0,0)); }
};

// The point on the surface of a part nearest to p, if that part is there and near; otherwise p.
inline Vec3 snap(const Body& b, const std::string& part, const Vec3& p, float sink = .001f) {
    for (const Part& q : b.parts) if (q.name == part && q.side != 0) { const float d = q.f(p); if (std::fabs(d) > .045f) return p; const Vec3 s = project(q.f, p, 12); return std::fabs(q.f(s)) < .002f && length(s-p) < .06f ? s - normalOf(q.f, s)*sink : p; }
    return p;
}
