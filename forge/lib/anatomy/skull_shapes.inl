// skull_shapes.inl - the drawing tools of the skull. Included by skull.h inside anat::skull. Owner: anat-skull.
// Everything here works in millimetres, on the head ruler or in a bone's own frame.

// Solves a dense system in place (few tens of unknowns).
inline std::vector<double> solve(std::vector<std::vector<double>> a, std::vector<double> y) {
    const int n = (int)y.size();
    for (int c = 0; c < n; ++c) {
        int p = c; for (int r = c+1; r < n; ++r) if (std::fabs(a[r][c]) > std::fabs(a[p][c])) p = r;
        std::swap(a[c], a[p]); std::swap(y[c], y[p]); if (std::fabs(a[c][c]) < 1e-12) throw std::runtime_error("anatomy: two equal points in a star shape");
        for (int r = c+1; r < n; ++r) { const double k = a[r][c]/a[c][c]; if (k == 0) continue; for (int q = c; q < n; ++q) a[r][q] -= k*a[c][q]; y[r] -= k*y[c]; }
    }
    for (int r = n-1; r >= 0; --r) { for (int q = r+1; q < n; ++q) y[r] -= a[r][q]*y[q]; y[r] /= a[r][r]; }
    return y;
}
// A closed surface through given points, seen from a centre: the smoothest one
// (cubic radial functions over the directions) against an ellipsoid. Points are
// given for x >= 0; those off the midline are mirrored.
struct Star {
    Vec3 c, e; float slope; std::vector<Vec3> dir; std::vector<float> w; float a0 = 0; Vec3 a;
    std::vector<float> grid; int nu = 0, nv = 0;         // the radius, sampled over a half sphere of directions
    static constexpr float kEl = 3.14159265f;
    Star(Vec3 centre, Vec3 radii, const std::vector<Vec3>& pts, float smooth = 1e-3f, float k = .85f) : c(centre), e(radii), slope(k) {
        std::vector<Vec3> p; for (const Vec3& q : pts) { p.push_back(q); if (q.x > .5f) p.push_back(Vec3(-q.x,q.y,q.z)); }
        const int n = (int)p.size(); std::vector<double> rho; for (const Vec3& q : p) { const Vec3 d = q - c; dir.push_back(normalize(d)); rho.push_back(length(d)/ell(dir.back())); }
        std::vector<std::vector<double>> m(n+4, std::vector<double>(n+4, 0.0)); std::vector<double> y(n+4, 0.0);
        for (int i = 0; i < n; ++i) { y[i] = rho[i]; for (int j = 0; j < n; ++j) { const double r = length(dir[i]-dir[j]); m[i][j] = r*r*r; } m[i][i] += smooth; const double l[4] = {1, dir[i].x, dir[i].y, dir[i].z}; for (int q = 0; q < 4; ++q) m[i][n+q] = m[n+q][i] = l[q]; }
        const auto s = solve(m, y); for (int i = 0; i < n; ++i) w.push_back((float)s[i]); a0 = (float)s[n]; a = Vec3((float)s[n+1], (float)s[n+2], (float)s[n+3]);
        // polar axis along x, so that the pole is on the side of the head; the midline is the edge of the table
        const int U = 192, V = 48; std::vector<float> g((U+1)*(V+1));
        for (int v = 0; v <= V; ++v) for (int u = 0; u <= U; ++u) { const float t = kEl*.5f*v/V, o = 2*kEl*u/U; g[v*(U+1)+u] = exact(Vec3(std::sin(t), std::cos(t)*std::cos(o), std::cos(t)*std::sin(o))); }
        grid = std::move(g); nu = U; nv = V;
    }
    float ell(const Vec3& d) const { return 1/length(Vec3(d.x/e.x, d.y/e.y, d.z/e.z)); }
    float exact(const Vec3& d) const { float s = a0 + dot(a, d); for (size_t i = 0; i < dir.size(); ++i) { const float r = length(d - dir[i]); s += w[i]*r*r*r; } return s*ell(d); }
    float radius(const Vec3& d) const {                  // smooth lookup (cubic both ways)
        const float t = std::asin(clampf(std::fabs(d.x), 0, 1))/(kEl*.5f)*nv; float o = std::atan2(d.z, d.y)/(2*kEl); if (o < 0) o += 1; o *= nu;
        const int v = std::min((int)t, nv-1), u = std::min((int)o, nu-1); const float fv = t - v, fu = o - u;
        auto g = [&](int uu, int vv) { if (vv < 0) vv = -vv; if (vv > nv) { vv = 2*nv - vv; uu += nu/2; } return grid[vv*(nu+1) + ((uu % nu) + nu) % nu]; };
        auto row = [&](int vv) { return Loft::cr(g(u-1,vv), g(u,vv), g(u+1,vv), g(u+2,vv), fu); };
        return Loft::cr(row(v-1), row(v), row(v+1), row(v+2), fv);
    }
    float operator()(const Vec3& p) const { const Vec3 v = p - c; const float l = length(v); return l < 1e-3f ? -20.f : (l - radius(v/l))*slope; }
};
struct P2 { float x, y; };
inline std::vector<P2> curve(const std::vector<P2>& k, bool closed, int per) {
    std::vector<P2> o; const int n = (int)k.size(); auto g = [&](int i) { return closed ? k[(i % n + n) % n] : k[std::clamp(i, 0, n-1)]; };
    for (int i = 0; i < (closed ? n : n-1); ++i) for (int s = 0; s < per; ++s) { const float t = (float)s/per; o.push_back({Loft::cr(g(i-1).x,g(i).x,g(i+1).x,g(i+2).x,t), Loft::cr(g(i-1).y,g(i).y,g(i+1).y,g(i+2).y,t)}); }
    if (!closed) o.push_back(k.back());
    return o;
}
inline float polygon(const std::vector<P2>& v, float x, float y) {      // signed distance, negative inside
    float d = 1e9f; bool in = false; const size_t n = v.size();
    for (size_t i = 0, j = n-1; i < n; j = i++) {
        const float ex = v[j].x-v[i].x, ey = v[j].y-v[i].y, wx = x-v[i].x, wy = y-v[i].y, t = saturate((wx*ex+wy*ey)/std::max(1e-9f, ex*ex+ey*ey));
        d = std::min(d, sq(wx-ex*t) + sq(wy-ey*t)); if ((v[i].y > y) != (v[j].y > y) && x < ex*(y-v[i].y)/ey + v[i].x) in = !in;
    }
    return in ? -std::sqrt(d) : std::sqrt(d);
}
// A bone bent out of a flat plate, like the jaw: a path seen from above, an
// outline drawn on the unrolled plate, a thickness and a sideways lean.
// The outline is given with z of the path instead of its length, as one reads
// it off a side view.
struct Bent {
    std::vector<P2> path, out; std::vector<float> len;
    Bent(const std::vector<P2>& xz, const std::vector<P2>& zy) {
        path = curve(xz, false, 6); len.push_back(0); for (size_t i = 1; i < path.size(); ++i) len.push_back(len.back() + std::hypot(path[i].x-path[i-1].x, path[i].y-path[i-1].y));
        std::vector<P2> o; for (const P2& q : zy) o.push_back({along(q.x), q.y}); out = curve(o, true, 5);
    }
    float along(float z) const {                         // beyond the front end the plate runs on over the midline
        if (z >= path[0].y) return path[0].y - z; for (size_t i = 1; i < path.size(); ++i) if (path[i].y <= z) return lerpf(len[i-1], len[i], (path[i-1].y - z)/std::max(1e-4f, path[i-1].y - path[i].y)); return len.back() + path.back().y - z;
    }
    // s along the plate, n outwards; the ends run on straight
    void locate(const Vec3& p, float& s, float& n) const {
        float best = 1e9f; s = n = 0; const size_t last = path.size()-2;
        for (size_t i = 0; i <= last; ++i) {
            const float ex = path[i+1].x-path[i].x, ez = path[i+1].y-path[i].y, l2 = std::max(1e-9f, ex*ex+ez*ez), wx = p.x-path[i].x, wz = p.z-path[i].y; float t = (wx*ex+wz*ez)/l2;
            t = std::min(t, i == last ? 1e3f : 1.f); t = std::max(t, i == 0 ? -1e3f : 0.f); const float d = sq(wx-ex*t)+sq(wz-ez*t);
            if (d < best) { best = d; const float l = std::sqrt(l2); s = len[i] + t*l; n = (wz*ex - wx*ez)/l; if (t <= 0 || t >= 1) n = std::copysign(std::sqrt(d), n); }
        }
    }
    template<class H, class C> float eval(const Vec3& p, H half, C lean, float edge) const {
        float s, n; locate(p, s, n); const float h = half(s, p.y), m = n - lean(s, p.y); if (std::fabs(m) > h + 9) return std::fabs(m) - h; const float a = polygon(out, s, p.y) + edge, q = std::fabs(m) - (h - std::min(edge, h));
        const float r = std::min(edge, h); return std::hypot(std::max(a,0.f), std::max(q,0.f)) + std::min(std::max(a,q), 0.f) - r;
    }
};
inline float blob(const Vec3& p, const Vec3& c, const Vec3& r) { const Vec3 q = p - c; const float k0 = length(Vec3(q.x/r.x,q.y/r.y,q.z/r.z)), k1 = length(Vec3(q.x/(r.x*r.x),q.y/(r.y*r.y),q.z/(r.z*r.z))); return k1 > 1e-6f ? k0*(k0-1)/k1 : -std::min(r.x,std::min(r.y,r.z)); }
// a strand in millimetres (Strand's own limits are in metres)
struct Rod { std::vector<Knot> k; Vec3 wide, lo, hi;
    Rod(const std::vector<Knot>& c, Vec3 w = Vec3(1,0,0), int per = 5) : wide(w) {
        const int n = (int)c.size(); auto g = [&](int i) { return c[std::clamp(i,0,n-1)]; };
        for (int i = 0; i+1 < n; ++i) for (int s = 0; s < per; ++s) { Knot a = g(i-1), b = g(i), d = g(i+1), e = g(i+2); const float t = (float)s/per; auto q = [t](float x, float y, float z, float w) { return Loft::cr(x,y,z,w,t); };
            k.push_back({Vec3(q(a.p.x,b.p.x,d.p.x,e.p.x), q(a.p.y,b.p.y,d.p.y,e.p.y), q(a.p.z,b.p.z,d.p.z,e.p.z)), std::max(.2f,q(a.rx,b.rx,d.rx,e.rx)), std::max(.2f,q(a.rz,b.rz,d.rz,e.rz))}); }
        k.push_back(c.back()); lo = Vec3(1e9f,1e9f,1e9f); hi = lo*-1.f; for (const Knot& q : k) { const float r = std::max(q.rx,q.rz); lo = minV(lo, q.p-Vec3(r,r,r)); hi = maxV(hi, q.p+Vec3(r,r,r)); }
    }
    void grow(float t, Vec3 by = Vec3(0,0,0)) { for (Knot& q : k) { q.p += by; q.rx *= t; q.rz *= t; } lo = Vec3(1e9f,1e9f,1e9f); hi = lo*-1.f; for (const Knot& q : k) { const float r = std::max(q.rx,q.rz); lo = minV(lo, q.p-Vec3(r,r,r)); hi = maxV(hi, q.p+Vec3(r,r,r)); } }
    float operator()(const Vec3& p) const {
        const float away = length(maxV(maxV(lo-p, p-hi), Vec3(0,0,0))); if (away > 14) return away;
        float best = 1e9f;
        for (size_t i = 0; i+1 < k.size(); ++i) {
            const Vec3 a = k[i].p, d = k[i+1].p-a; const float l2 = std::max(1e-9f, dot(d,d)), t = saturate(dot(p-a,d)/l2); const Vec3 q = p-a-d*t, u = d*(1/std::sqrt(l2)), w = normalizeSafe(wide-u*dot(wide,u), Vec3(0,0,1));
            const float x = dot(q,w), y = length(q-w*x), rx = lerpf(k[i].rx,k[i+1].rx,t), rz = lerpf(k[i].rz,k[i+1].rz,t), k0 = std::sqrt(sq(x/rx)+sq(y/rz)), k1 = std::sqrt(sq(x/(rx*rx))+sq(y/(rz*rz)));
            best = std::min(best, k1 > 1e-6f ? k0*(k0-1)/k1 : -std::min(rx,rz));
        }
        return best;
    }
};
