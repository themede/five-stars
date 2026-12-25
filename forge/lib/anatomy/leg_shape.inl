// leg_shape.inl - the tools the leg is made with. Included by leg.h inside anat::leg.
inline Vec3 mm(float x, float y, float z) { return Vec3(x*.001f, y*.001f, z*.001f); }
inline float boxFar(const Vec3& p, const Vec3& lo, const Vec3& hi) { return length(maxV(maxV(lo-p, p-hi), Vec3(0,0,0))); }

// ---------------------------------------------------------------- Rope ---
// A smooth tube of elliptic section whose wide side may turn along the way.
struct Bead { Vec3 p; float rx, rz; Vec3 w; };           // half width along w, half thickness across it
struct Rope {
    std::vector<Bead> k; Vec3 lo, hi; int per; bool band = false;      // band: a flat strap with full edges, for tendons
    struct Box { Vec3 lo, hi; }; std::vector<Box> span;      // of each stretch between two given beads
    explicit Rope(const std::vector<Bead>& c, bool flat = false, int per_ = 6) : per(per_), band(flat) {
        const int n = (int)c.size(); auto g = [&](int i) -> const Bead& { return c[std::clamp(i, 0, n-1)]; };
        auto q = [](float a, float b, float d, float e, float t) { return Loft::cr(a,b,d,e,t); };
        auto q3 = [&](const Vec3& a, const Vec3& b, const Vec3& d, const Vec3& e, float t) { return Vec3(q(a.x,b.x,d.x,e.x,t), q(a.y,b.y,d.y,e.y,t), q(a.z,b.z,d.z,e.z,t)); };
        for (int i = 0; i + 1 < n; ++i) for (int s = 0; s < per; ++s) {
            const Bead &a = g(i-1), &b = g(i), &d = g(i+1), &e = g(i+2); const float t = (float)s/per;
            k.push_back({ q3(a.p,b.p,d.p,e.p,t), std::max(6e-4f, q(a.rx,b.rx,d.rx,e.rx,t)), std::max(6e-4f, q(a.rz,b.rz,d.rz,e.rz,t)), normalizeSafe(lerp(b.w,d.w,t), b.w) });
        }
        k.push_back(c.back()); lo = Vec3(1e9f,1e9f,1e9f); hi = lo*-1.f;
        for (const Bead& b : k) { const float r = std::max(b.rx,b.rz) + .002f; lo = minV(lo, b.p-Vec3(r,r,r)); hi = maxV(hi, b.p+Vec3(r,r,r)); }
        for (int i = 0; i + 1 < n; ++i) { Box x{Vec3(1e9f,1e9f,1e9f), Vec3(-1e9f,-1e9f,-1e9f)}; for (int s = 0; s <= per; ++s) { const Bead& b = k[i*per+s]; const float r = std::max(b.rx,b.rz); x.lo = minV(x.lo, b.p-Vec3(r,r,r)); x.hi = maxV(x.hi, b.p+Vec3(r,r,r)); } span.push_back(x); }
    }
    // Swollen by up to `swell` (a thin tendon hardly at all). `u`: 0 on the surface, -1 on the axis, whatever the size; `r`: half thickness there.
    struct Hit { float d = 1.f, u = 1e3f, r = .01f; };
    Hit hit(const Vec3& p, float swell = 0, float reach = 9) const {      // nothing further than `reach` is looked at
        Hit o; for (size_t g = 0; g < span.size(); ++g) { const float away = boxFar(p, span[g].lo, span[g].hi) - swell; if (away > reach || away > std::max(o.d,0.f)*2 + .003f) continue; for (size_t i = g*per; i < (g+1)*per; ++i) {
            const Vec3 a = k[i].p, d = k[i+1].p - a; const float l2 = std::max(1e-12f, dot(d,d)), t = saturate(dot(p-a,d)/l2); const Vec3 q = p - a - d*t;
            float rx = lerpf(k[i].rx,k[i+1].rx,t), rz = lerpf(k[i].rz,k[i+1].rz,t); const float s = swell*saturate((std::min(rx,rz)-.0034f)/.006f); rx += s; rz += s; if (length(q) - std::max(rx,rz) > std::max(o.d,0.f)*2 + .003f) continue;
            const Vec3 along = d*(1/std::sqrt(l2)), w0 = lerp(k[i].w,k[i+1].w,t), w = normalizeSafe(w0 - along*dot(w0,along), Vec3(0,0,1));
            const float x = std::fabs(dot(q,w)), rest = length(q - w*std::fabs(dot(q,w))*(dot(q,w) < 0 ? -1.f : 1.f)), r = std::min(rx,rz), X = x/rx, Z = rest/rz; float k0, f;
            if (band) { k0 = std::sqrt(std::sqrt(sq(sq(X)) + sq(sq(Z)))); const float c = 1/std::max(1e-9f, k0*k0*k0); f = (k0-1)/std::max(1e-3f, std::sqrt(sq(X*X*X*c/rx) + sq(Z*Z*Z*c/rz))); }
            else { k0 = std::sqrt(X*X + Z*Z); f = k0 > 1 ? k0*(k0-1)/std::sqrt(sq(X/rx) + sq(Z/rz)) : 0; }
            if (k0 < 1) f = (k0-1)*r; o.d = std::min(o.d, f); if (k0-1 < o.u) { o.u = k0-1; o.r = r; }
        } }
        return o;
    }
    float operator()(const Vec3& p) const { return hit(p).d; }
};

// ---------------------------------------------------------------- Form ---
// Solids added and carved one after another, each with its own blend. Every
// step carries its box, so a femur of thirty steps costs three or four a sample.
struct Form {
    struct Op { Field f; Vec3 lo, hi; float k; bool cut; };
    std::shared_ptr<std::vector<Op>> ops = std::make_shared<std::vector<Op>>();
    Form& put(Field f, Vec3 lo, Vec3 hi, float k, bool cut = false) { ops->push_back({std::move(f), lo, hi, k, cut}); return *this; }
    // Ellipsoid: radii along X, Y and their cross. Millimetres.
    Form& egg(const Vec3& c, float rx, float ry, float rz, float k = 4, bool cut = false, Vec3 X = Vec3(1,0,0), Vec3 Y = Vec3(0,1,0)) {
        X = normalize(X); Y = normalize(Y - X*dot(X,Y)); const Vec3 Z = cross(X,Y), r = mm(rx,ry,rz);
        const Vec3 e(std::sqrt(sq(X.x*r.x)+sq(Y.x*r.y)+sq(Z.x*r.z)), std::sqrt(sq(X.y*r.x)+sq(Y.y*r.y)+sq(Z.y*r.z)), std::sqrt(sq(X.z*r.x)+sq(Y.z*r.y)+sq(Z.z*r.z)));
        return put([=](const Vec3& p) { const Vec3 q = p-c, a(dot(q,X)/r.x, dot(q,Y)/r.y, dot(q,Z)/r.z), g(a.x/r.x, a.y/r.y, a.z/r.z); const float k0 = length(a), k1 = length(g); return k1 > 1e-6f ? k0*(k0-1)/k1 : -minf(r.x, minf(r.y, r.z)); }, c-e, c+e, k*.001f, cut);
    }
    static float minf(float a, float b) { return a < b ? a : b; }
    // Rounded box: half sizes along X, Y and their cross, corner radius.
    Form& block(const Vec3& c, float hx, float hy, float hz, float round, float k = 3, Vec3 X = Vec3(1,0,0), Vec3 Y = Vec3(0,1,0)) {
        X = normalize(X); Y = normalize(Y - X*dot(X,Y)); const Vec3 Z = cross(X,Y), h = mm(hx,hy,hz); const float R = round*.001f, e = length(h);
        return put([=](const Vec3& p) { const Vec3 q = p-c; return sdBox(Vec3(dot(q,X),dot(q,Y),dot(q,Z)), h, R); }, c-Vec3(e,e,e), c+Vec3(e,e,e), k*.001f);
    }
    // Round bar whose radius changes from a to b.
    Form& bar(const Vec3& a, const Vec3& b, float ra, float rb, float k = 4, bool cut = false) {
        ra *= .001f; rb *= .001f; const float r = std::max(ra,rb); const Vec3 pad(r,r,r);
        return put([=](const Vec3& p) { const Vec3 ab = b-a; const float t = saturate(dot(p-a,ab)/dot(ab,ab)); return length(p-a-ab*t) - lerpf(ra,rb,t); }, minV(a,b)-pad, maxV(a,b)+pad, k*.001f, cut);
    }
    // Short cylinder round the axis A: a pulley, or the groove it runs in.
    Form& drum(const Vec3& c, Vec3 A, float r, float half, float round, float k = 2, bool cut = false) {
        A = normalize(A); r *= .001f; half *= .001f; round *= .001f; const float e = std::sqrt(r*r + half*half); const Vec3 pad(e,e,e);
        return put([=](const Vec3& p) { const Vec3 q = p-c; const float x = dot(q,A), y = length(q-A*x), dx = std::fabs(x)-half+round, dy = y-r+round; return std::sqrt(sq(std::max(dx,0.f))+sq(std::max(dy,0.f))) + std::min(std::max(dx,dy),0.f) - round; }, c-pad, c+pad, k*.001f, cut);
    }
    Form& rope(const std::vector<Bead>& c, float k = 4) { auto r = std::make_shared<Rope>(c); return put([r](const Vec3& p) { return (*r)(p); }, r->lo, r->hi, k*.001f); }
    Field field() const {
        auto o = ops; return [o](const Vec3& p) { float d = 1.f;
            for (const Op& q : *o) { const float away = boxFar(p, q.lo, q.hi);
                if (q.cut) { if (away > q.k - d) continue; d = smax(d, -q.f(p), q.k); }
                else { if (away > d + q.k) continue; d = d > .5f ? q.f(p) : smin(d, q.f(p), q.k); } }
            return d; };
    }
    void box(Vec3& lo, Vec3& hi) const { lo = Vec3(1e9f,1e9f,1e9f); hi = lo*-1.f; float k = 0; for (const Op& q : *ops) if (!q.cut) { lo = minV(lo,q.lo); hi = maxV(hi,q.hi); k = std::max(k,q.k); } const float e = .0015f + k*.35f; lo = lo-Vec3(e,e,e); hi = hi+Vec3(e,e,e); }
    void into(Body& b, const std::string& n, const int bone[2], Layer l = Layer::Bone) const { Vec3 lo, hi; box(lo,hi); b.pair(n, l, bone, field(), lo, hi); }
};

// --------------------------------------------------------------- Rings ---
// Sections one above the other, each a radius every 30 degrees round its own
// middle: 0 front, 90 outwards, 180 back, 270 inwards. From top to bottom.
struct Ring { float y, x, z; float r[12]; };
struct Rings {
    std::vector<Ring> k; Vec3 lo, hi; float round; std::vector<float> core; bool endless = false;      // endless: no caps, the last sections go on for ever
    explicit Rings(const std::vector<Ring>& c, float roundMm = 3) : k(c), round(roundMm*.001f) {
        lo = Vec3(1e9f,1e9f,1e9f); hi = lo*-1.f;
        for (Ring& q : k) { q.y *= .001f; q.x *= .001f; q.z *= .001f; float m = 0; for (float& v : q.r) { v *= .001f; m = std::max(m, v); } m *= 1.08f; lo = minV(lo, Vec3(q.x-m,q.y,q.z-m)); hi = maxV(hi, Vec3(q.x+m,q.y,q.z+m)); }
        for (size_t i = 0; i + 1 < k.size(); ++i) { float m = 1.f; for (int e = 0; e < 2; ++e) for (float v : k[i+e].r) m = std::min(m, v); core.push_back(m*.95f); }
    }
    void seg(float y, int& i, float& t) const { const int n = (int)k.size(); i = 0; while (i + 2 < n && y < k[i+1].y) ++i; t = saturate((k[i].y - y)/(k[i].y - k[i+1].y)); }
    template<class G> float along(int i, float t, G g) const {      // smooth through uneven steps in height
        const int n = (int)k.size(), a = std::max(0,i-1), d = std::min(n-1,i+2); const float h = k[i].y - k[i+1].y, b = g(k[i]), c = g(k[i+1]);
        const float m1 = (c - g(k[a]))/(k[a].y - k[i+1].y)*h, m2 = (g(k[d]) - b)/(k[i].y - k[d].y)*h, t2 = t*t, t3 = t2*t;
        return (2*t3-3*t2+1)*b + (t3-2*t2+t)*m1 + (3*t2-2*t3)*c + (t3-t2)*m2;
    }
    Vec3 middle(float y) const { int i; float t; seg(y, i, t); return Vec3(along(i,t,[](const Ring& q) { return q.x; }), y, along(i,t,[](const Ring& q) { return q.z; })); }
    float radius(int i, float t, float a, float* slope = nullptr) const {
        const int j = (int)std::floor(a); const float s = a - j; float v[4]; for (int c = 0; c < 4; ++c) { const int h = ((j-1+c)%12+12)%12; v[c] = along(i, t, [h](const Ring& q) { return q.r[h]; }); }
        if (slope) *slope = (Loft::cr(v[0],v[1],v[2],v[3],std::min(1.f,s+.05f)) - Loft::cr(v[0],v[1],v[2],v[3],std::max(0.f,s-.05f)))/(.1f*kPi/6); return Loft::cr(v[0],v[1],v[2],v[3],s);
    }
    float operator()(const Vec3& p) const {
        int i; float t; seg(p.y, i, t); const Vec3 c = middle(clampf(p.y, k.back().y, k.front().y)); const float x = p.x-c.x, z = p.z-c.z, rho = std::sqrt(x*x+z*z);
        if (endless && rho < core[i] - .016f) return rho - core[i];                                                  // deep inside: no need to be exact
        const float a = std::atan2(x,z)*(6/kPi);
        float sl; const float r = std::max(.001f, radius(i,t,a,&sl)), h = k[i].y - k[i+1].y, up = (radius(i,std::min(1.f,t+.05f),a) - radius(i,std::max(0.f,t-.05f),a))/(.1f*h);
        const float side = (rho - r)/std::sqrt(1 + sq(sl/r) + sq(up)); if (endless) return side; const float end = std::max(p.y - k.front().y, k.back().y - p.y); return smax(side, end, round);
    }
    // Radius at a height (m) and an angle (degrees).
    float reach(float y, float deg) const { int i; float t; seg(y, i, t); return radius(i, t, deg/30); }
};

// --------------------------------------------------------------- Baked ---
// A field sampled once on its own grid and read back as a smooth cubic spline:
// cheap to mesh and to unite (simplifying a mesh asks a field some millions of
// times). On the way feathers thinner than 2 * `thin` go
// (what stays is the union of all balls of that radius that fit inside), and so
// do loose crumbs: a mesh of 2.5 mm cells cannot show either.
struct Baked {
    Vec3 lo, hi; float h; int nx, ny, nz; std::vector<float> v;
    size_t at(int x, int y, int z) const { return ((size_t)z*ny + y)*nx + x; }
    Baked(const Field& f, Vec3 a, Vec3 b, float step, float thin) : h(step) {
        const Vec3 pad(2*h,2*h,2*h); lo = a - pad; nx = (int)std::ceil((b.x-a.x)/h) + 6; ny = (int)std::ceil((b.y-a.y)/h) + 6; nz = (int)std::ceil((b.z-a.z)/h) + 6; std::vector<float> g((size_t)nx*ny*nz);
        auto P = [&](float x, float y, float z) { return lo + Vec3(x*h, y*h, z*h); }; const int B = 4;
        for (int kz = 0; kz*B < nz; ++kz) { for (int ky = 0; ky*B < ny; ++ky) for (int kx = 0; kx*B < nx; ++kx) { const float d = f(P(kx*B+1.5f, ky*B+1.5f, kz*B+1.5f)); const bool away = std::fabs(d) > h*B*1.7f + std::max(thin, .002f);
            for (int z = kz*B; z < std::min(nz,kz*B+B); ++z) for (int y = ky*B; y < std::min(ny,ky*B+B); ++y) for (int x = kx*B; x < std::min(nx,kx*B+B); ++x) g[at(x,y,z)] = away ? d : f(P((float)x,(float)y,(float)z)); } }
        if (thin <= 0) v = g; else {      // thin 0: tendons and thin muscles are only read, not rounded
        const int R = (int)std::ceil((thin + 1.2f*h)/h); struct Ball { int x, y, z; float r; }; std::vector<Ball> near; for (int z = -R; z <= R; ++z) for (int y = -R; y <= R; ++y) for (int x = -R; x <= R; ++x) { const float r = std::sqrt((float)(x*x+y*y+z*z))*h; if (r <= thin + 1.2f*h) near.push_back({x,y,z,r}); }
        // true distances round the surface: from every grid node to the places where the grid lines cross it
        const float band = (R+1)*h; auto measure = [&] { std::vector<float> d(g.size(), band); const int S[3][3] = {{1,0,0},{0,1,0},{0,0,1}};
            for (int z = 0; z+1 < nz; ++z) for (int y = 0; y+1 < ny; ++y) for (int x = 0; x+1 < nx; ++x) { const float a = g[at(x,y,z)]; if (std::fabs(a) > band) continue; for (auto& s : S) { const float c = g[at(x+s[0],y+s[1],z+s[2])]; if ((a < 0) == (c < 0)) continue; const float t = a/(a-c), X = x+s[0]*t, Y = y+s[1]*t, Z = z+s[2]*t;
                for (int k = std::max(0,z-R); k <= std::min(nz-1,z+R+1); ++k) for (int j = std::max(0,y-R); j <= std::min(ny-1,y+R+1); ++j) for (int i = std::max(0,x-R); i <= std::min(nx-1,x+R+1); ++i) { float& o = d[at(i,j,k)]; const float r = sq(i-X)+sq(j-Y)+sq(k-Z); if (r*h*h < o*o) o = std::sqrt(r)*h; } } }
            for (size_t i = 0; i < g.size(); ++i) { const float m = d[i] < band ? d[i] : std::max(band, std::fabs(g[i])); g[i] = g[i] < 0 ? -m : m; } };
        measure(); v = g;
        for (int z = 0; z < nz; ++z) { for (int y = 0; y < ny; ++y) for (int x = 0; x < nx; ++x) { const float d = g[at(x,y,z)]; if (d < -thin || d > 3*h) continue; float o = .5f*thin + std::max(d,0.f);
            for (const Ball& q : near) { const int X = x+q.x, Y = y+q.y, Z = z+q.z; if (X < 0 || Y < 0 || Z < 0 || X >= nx || Y >= ny || Z >= nz) continue; const float e = g[at(X,Y,Z)]; if (e <= -thin) o = std::min(o, q.r + e); } v[at(x,y,z)] = std::max(d, o); } }
        // and the other way round: slits narrower than that are closed
        g = v; measure(); v = g; for (int z = 0; z < nz; ++z) for (int y = 0; y < ny; ++y) for (int x = 0; x < nx; ++x) { const float d = g[at(x,y,z)]; if (d > thin || d < -3*h) continue; float o = -.5f*thin + std::min(d,0.f);
            for (const Ball& q : near) { const int X = x+q.x, Y = y+q.y, Z = z+q.z; if (X < 0 || Y < 0 || Z < 0 || X >= nx || Y >= ny || Z >= nz) { o = 1; break; } const float e = g[at(X,Y,Z)]; if (e >= thin) o = std::max(o, e - q.r); } v[at(x,y,z)] = std::min(d, o); } }
        // crumbs
        std::vector<int> id(v.size(), 0); std::vector<std::vector<size_t>> lumps; std::vector<size_t> todo; size_t most = 0;
        for (size_t s = 0; s < v.size(); ++s) if (v[s] < 0 && !id[s]) { lumps.emplace_back(); auto& l = lumps.back(); const int n = (int)lumps.size(); id[s] = n; todo.assign(1, s);
            while (!todo.empty()) { const size_t c = todo.back(); todo.pop_back(); l.push_back(c); const int x = (int)(c%nx), y = (int)(c/nx%ny), z = (int)(c/nx/ny); const int N[6][3] = {{x-1,y,z},{x+1,y,z},{x,y-1,z},{x,y+1,z},{x,y,z-1},{x,y,z+1}};
                for (auto& q : N) if (q[0] >= 0 && q[1] >= 0 && q[2] >= 0 && q[0] < nx && q[1] < ny && q[2] < nz) { const size_t k = at(q[0],q[1],q[2]); if (v[k] < 0 && !id[k]) { id[k] = n; todo.push_back(k); } } }
            most = std::max(most, l.size()); }
        for (auto& l : lumps) if (l.size()*12 < most) for (size_t c : l) v[c] = .5f*h;
        // the box of what is left
        hi = lo*-1.f; Vec3 l(1e9f,1e9f,1e9f), t = l*-1.f; for (int z = 0; z < nz; ++z) for (int y = 0; y < ny; ++y) for (int x = 0; x < nx; ++x) if (v[at(x,y,z)] < h) { const Vec3 p = P((float)x,(float)y,(float)z); l = minV(l,p); t = maxV(t,p); }
        const Vec3 room(.004f,.004f,.004f); from = l - room; to = t + room; hi = P(nx-1.f, ny-1.f, nz-1.f);
    }
    Vec3 from, to;
    float operator()(const Vec3& p) const {
        const Vec3 in = minV(maxV(p, lo + Vec3(h,h,h)*1.01f), hi - Vec3(h,h,h)*2.01f), q = (in - lo)*(1/h); const float out = length(p - in); const int x = (int)q.x, y = (int)q.y, z = (int)q.z; float w[3][4]; const float fr[3] = { q.x-x, q.y-y, q.z-z };
        for (int a = 0; a < 3; ++a) { const float t = fr[a], u = 1-t; w[a][0] = u*u*u/6; w[a][1] = (3*t*t*t - 6*t*t + 4)/6; w[a][2] = (3*u*u*u - 6*u*u + 4)/6; w[a][3] = t*t*t/6; }
        float s = 0; for (int c = 0; c < 4; ++c) for (int b = 0; b < 4; ++b) { const float* r = &v[at(x-1, y-1+b, z-1+c)]; s += w[2][c]*w[1][b]*(r[0]*w[0][0] + r[1]*w[0][1] + r[2]*w[0][2] + r[3]*w[0][3]); }
        return s + out;
    }
    // Parts wait here and are sampled side by side, a processor core each; step 0: the field stays as it is.
    struct Job { std::string name; Layer layer; const int* bone; Field f; Vec3 lo, hi; float step, thin; };
    static void into(Body& b, const std::vector<Job>& jobs) {
        std::vector<std::shared_ptr<Baked>> g(jobs.size()); forge::parallelFor((int)jobs.size(), [&](int i) { const Job& j = jobs[i]; if (j.step > 0) g[i] = std::make_shared<Baked>(j.f, j.lo, j.hi, j.step, j.thin); });
        for (size_t i = 0; i < jobs.size(); ++i) { auto q = g[i]; if (!q) { b.pair(jobs[i].name, jobs[i].layer, jobs[i].bone, jobs[i].f, jobs[i].lo, jobs[i].hi); continue; } b.pair(jobs[i].name, jobs[i].layer, jobs[i].bone, [q](const Vec3& p) { return (*q)(p); }, q->from, q->to); }
    }
};

inline constexpr float kMidline = 4;                      // flesh of one leg stays this far from the middle of the body, mm: skin has to fit between
// --------------------------------------------------------------- Flesh ---
// Muscles as ropes that swell until they meet. Where two swollen neighbours want
// the same place the border runs half way between them; bones and tendons always
// win; the sleeve (fascia of thigh and calf) rounds the outside. So there are
// neither holes nor overlaps, and a muscle keeps the way its ropes give it.
struct Flesh {
    struct Meat { std::string name; Layer layer; const int* bone; std::vector<Rope> ropes; float swell; bool sleeve; Vec3 lo, hi; };
    struct All { std::vector<Meat> m; std::vector<Part> bones; std::unique_ptr<Rings> sleeve; float top = 0, low = 0; std::function<float(float)> ridge; };      // ridge: how far a big or tense belly may stand out of the sleeve
    std::shared_ptr<All> a = std::make_shared<All>();
    void add(const std::string& n, const int bone[2], std::vector<Rope> r, float swell = 5, bool sleeve = true, Layer l = Layer::Muscle) {
        Meat m{n, l, bone, std::move(r), swell*.001f, sleeve, Vec3(1e9f,1e9f,1e9f), Vec3(-1e9f,-1e9f,-1e9f)}; const float e = m.swell + .0035f;
        for (const Rope& q : m.ropes) { m.lo = minV(m.lo, q.lo-Vec3(e,e,e)); m.hi = maxV(m.hi, q.hi+Vec3(e,e,e)); } a->m.push_back(std::move(m));
    }
    static Rope::Hit raw(const Meat& m, const Vec3& p, float reach = 9) {
        Rope::Hit o; for (const Rope& r : m.ropes) { const float away = boxFar(p, r.lo, r.hi) - m.swell; if (away > reach || away > std::max(o.d,0.f)*2 + .02f) continue; const Rope::Hit h = r.hit(p, m.swell, reach); if (h.d > .9f) continue; o.d = o.d > .4f ? h.d : smin(o.d, h.d, .006f); if (h.u < o.u) { o.u = h.u; o.r = h.r; } }
        return o;
    }
    static float bone(const All& a, const Vec3& p, float d = .02f) { for (const Part& b : a.bones) if (boxFar(p, b.lo, b.hi) < d) d = std::min(d, b.f(p)); return d; }
    static float eval(const All& a, size_t i, const Vec3& p) {
        const Meat& m = a.m[i]; const Rope::Hit own = raw(m, p); if (own.d > .015f) return own.d; float d = own.d; const float soft = clampf(own.r*.35f, .0006f, .003f);      // a thin tendon is not rounded away
        if (m.layer != Layer::Tendon) { float cord = .03f;
            for (size_t j = 0; j < a.m.size(); ++j) if (j != i && boxFar(p, a.m[j].lo, a.m[j].hi) < .006f) { const Rope::Hit h = raw(a.m[j], p, .006f); if (h.d > .9f) continue;
                if (a.m[j].layer == Layer::Tendon) cord = std::min(cord, h.d); else d = smax(d, (own.u - h.u)*(own.r*h.r/(own.r + h.r)) + .00015f, clampf(own.r*.6f, .0012f, .006f)); }
            d = smax(d, .0002f - cord, soft); }
        d = smax(d, .0002f - bone(a, p, .0002f + std::max(.0035f, .0035f - d)), soft);
        if (m.sleeve) { const float past = std::max(std::max(p.y - a.top, a.low - p.y), 0.f), out = std::sqrt(past*past + 1e-4f) - .01f; d = smax(d, (*a.sleeve)(p) - a.ridge(p.y) + (m.layer == Layer::Tendon ? -.001f : 0.f) - out*.8f, .009f); }
        if (m.layer != Layer::Tendon) d = smax(d, (kMidline-.5f)*.001f - p.x, .003f);
        return d;
    }
    // What bones and muscles leave free under the sleeve, `under` metres deep, between two heights and behind `front`: pads of fat.
    static Field rest(std::shared_ptr<All> s, float y0, float y1, float under, float front) {
        return [=](const Vec3& p) { const float ends = std::max(std::max(y0 - p.y, p.y - y1), p.z - front); float d = smax((*s->sleeve)(p) + under, ends, .022f); if (d > .02f) return d;
            for (const Meat& m : s->m) if (boxFar(p, m.lo, m.hi) < .003f) d = smax(d, .0004f - std::min(.05f, raw(m, p, .006f).d), .005f); return smax(d, .0004f - bone(*s, p), .005f); };
    }
    // Thick bellies go through a grid, thin tendons too, but finer and unrounded.
    std::vector<Baked::Job> jobs() const { static const std::set<std::string> thick = {"rectus_femoris","vastus_lateralis","vastus_medialis","vastus_intermedius","adductors","biceps_femoris","semimembranosus","gastrocnemius","soleus"}; std::vector<Baked::Job> o; for (size_t i = 0; i < a->m.size(); ++i) { const Meat& m = a->m[i]; auto s = a; o.push_back({m.name, m.layer, m.bone, [s,i](const Vec3& p) { return eval(*s, i, p); }, m.lo, m.hi, thick.count(m.name) ? .0015f : .0011f, thick.count(m.name) ? .0015f : 0.f}); } return o; }
};
