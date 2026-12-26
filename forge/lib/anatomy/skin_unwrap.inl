// skin_unwrap.inl - the one unwrap every person shares. Part of skin.h.
//
// Islands are the cage's charts: front, back, arm, back of the hand, palm, five
// fingers, leg, foot, sole, five toes, head, crown and the pockets. An edge is a
// seam where two charts meet or where the cage names one: the inner side of arm
// and leg, the palm side of a finger, the middle of the nape.
//
// It is flattened ONCE (flatten(), run by `forge_test_anatomy_skin -bake`) on the
// mean of the default man and woman and kept in skin_uv.inl, in hundredths of a
// millimetre. From then on it does not move, whatever a body looks like.
struct Unwrap {                                          // of one level
    std::vector<Face4> corner;                           // for every face, its four places on the unwrap
    std::vector<int> vert, chart; std::vector<std::pair<float,float>> uv;                       // of a place: its vertex, its island, metres on the island
};
// Corners of faces that share an edge which is no seam are one place.
inline Unwrap placesOf(const GameMesh& g, int level) {
    const auto& F = g.f[level]; const auto& C = g.chart[level]; const size_t n = F.size(); std::set<uint64_t> cut; for (auto& e : g.seam[level]) cut.insert(edgeKey(e.first,e.second));
    std::vector<int> up(n*4); for (size_t i = 0; i < up.size(); ++i) up[i] = (int)i; auto root = [&](int x) { while (up[x] != x) x = up[x] = up[up[x]]; return x; };
    std::unordered_map<uint64_t,int> first; for (size_t i = 0; i < n; ++i) for (int k = 0; k < 4; ++k) { const int a = F[i][k], b = F[i][(k+1)%4]; const uint64_t e = edgeKey(a,b); auto r = first.insert({e,(int)(i*4+k)}); if (r.second) continue;
        const int o = r.first->second, oi = o/4, ok = o%4; if (C[oi] != C[i] || cut.count(e)) continue; const bool same = F[oi][ok] == a; up[root((int)i*4+k)] = root(oi*4 + (same ? ok : (ok+1)%4)); up[root((int)i*4+(k+1)%4)] = root(oi*4 + (same ? (ok+1)%4 : ok)); }
    Unwrap u; u.corner.resize(n); std::vector<int> id(n*4, -1); for (size_t i = 0; i < n; ++i) for (int k = 0; k < 4; ++k) { const int r = root((int)i*4+k); if (id[r] < 0) { id[r] = (int)u.vert.size(); u.vert.push_back(F[i][k]); u.chart.push_back(C[i]); } u.corner[i][k] = id[r]; }
    u.uv.assign(u.vert.size(), {0.f,0.f}); return u;
}
inline uint32_t shapeOf(const Unwrap& u) { uint32_t h = 2166136261u; for (auto& q : u.corner) for (int k : q) h = (h ^ (uint32_t)k)*16777619u; return h; }

// One island: round first (a drawing that cannot fold), then as rigid as it can be.
struct Island { std::vector<std::array<int,3>> t; size_t fine = 0;      // the first `fine` triangles make the net, the rest only keep it honest
    std::vector<Vec3> p; std::vector<double> x, y; };
inline void flattenIsland(Island& I) {
    const int n = (int)I.p.size(); std::map<std::pair<int,int>,int> he; for (size_t i = 0; i < I.fine; ++i) for (int k = 0; k < 3; ++k) he[{I.t[i][k],I.t[i][(k+1)%3]}] = 1;
    std::map<int,int> next; for (auto& e : he) if (!he.count({e.first.second,e.first.first})) next[e.first.first] = e.first.second;
    std::vector<std::vector<int>> loops; while (!next.empty()) { std::vector<int> l; int a = next.begin()->first; while (next.count(a)) { l.push_back(a); const int b = next[a]; next.erase(a); a = b; } loops.push_back(l); }
    auto len = [&](const std::vector<int>& l) { float s = 0; for (size_t i = 0; i < l.size(); ++i) s += length(I.p[l[i]]-I.p[l[(i+1)%l.size()]]); return s; };
    std::sort(loops.begin(), loops.end(), [&](const std::vector<int>& a, const std::vector<int>& b) { return len(a) > len(b); });
    std::vector<std::vector<int>> nb(n+loops.size()); for (auto& e : he) { nb[e.first.first].push_back(e.first.second); if (!he.count({e.first.second,e.first.first})) nb[e.first.second].push_back(e.first.first); }
    for (size_t k = 1; k < loops.size(); ++k) for (int v : loops[k]) { nb[v].push_back(n+(int)k); nb[n+k].push_back(v); }
    std::vector<double> x(nb.size(), 0), y(nb.size(), 0); std::vector<char> rim(nb.size(), 0); const float L = len(loops[0]), R = L/(2*kPi); float s = 0;
    for (size_t i = 0; i < loops[0].size(); ++i) { const int v = loops[0][i]; const float a = 2*kPi*s/L; x[v] = R*std::cos(a); y[v] = R*std::sin(a); rim[v] = 1; s += length(I.p[v]-I.p[loops[0][(i+1)%loops[0].size()]]); }
    for (int it = 0; it < 6000; ++it) { double most = 0; for (size_t v = 0; v < nb.size(); ++v) if (!rim[v] && !nb[v].empty()) { double a = 0, b = 0; for (int q : nb[v]) { a += x[q]; b += y[q]; } a = a/nb[v].size()-x[v]; b = b/nb[v].size()-y[v]; x[v] += 1.9*a; y[v] += 1.9*b; most = std::max(most, std::fabs(a)+std::fabs(b)); } if (most < 1e-8) break; }
    x.resize(n); y.resize(n);
    // symmetric Dirichlet energy, descended by a preconditioned gradient with a step that never lets a triangle turn over
    struct Rest { double a,b,c,d,area; }; std::vector<Rest> r; for (auto& t : I.t) { const Vec3 e = I.p[t[1]]-I.p[t[0]], f = I.p[t[2]]-I.p[t[0]]; const double l = std::max(1e-6f, length(e)), u = dot(e,f)/l, h = std::max(1e-5*1.0, std::sqrt(std::max(0.0, (double)lengthSq(f)-u*u))); r.push_back({1/l, -u/(l*h), 0, 1/h, .5*l*h}); }
    auto energy = [&](const std::vector<double>& X, const std::vector<double>& Y, std::vector<double>* gx, std::vector<double>* gy) { double E = 0; if (gx) { gx->assign(n,0); gy->assign(n,0); }
        for (size_t i = 0; i < I.t.size(); ++i) { const auto& t = I.t[i]; const Rest& q = r[i]; const double x1 = X[t[1]]-X[t[0]], x2 = X[t[2]]-X[t[0]], y1 = Y[t[1]]-Y[t[0]], y2 = Y[t[2]]-Y[t[0]];
            const double A = x1*q.a, B = x1*q.b+x2*q.d, C = y1*q.a, D = y1*q.b+y2*q.d, J = A*D-B*C; if (J <= 1e-9) return 1e300; const double S = A*A+B*B+C*C+D*D, k = 1+1/(J*J); E += q.area*S*k;
            if (gx) { const double m = -2*S/(J*J*J), a = q.area*(2*A*k+m*D), b = q.area*(2*B*k-m*C), c = q.area*(2*C*k-m*B), d = q.area*(2*D*k+m*A); const double g1 = a*q.a+b*q.b, g2 = b*q.d, h1 = c*q.a+d*q.b, h2 = d*q.d;
                (*gx)[t[1]] += g1; (*gx)[t[2]] += g2; (*gx)[t[0]] -= g1+g2; (*gy)[t[1]] += h1; (*gy)[t[2]] += h2; (*gy)[t[0]] -= h1+h2; } } return E; };
    { double a = 0, b = 0; for (size_t i = 0; i < I.t.size(); ++i) { const auto& t = I.t[i]; a += r[i].area; b += .5*((x[t[1]]-x[t[0]])*(y[t[2]]-y[t[0]])-(x[t[2]]-x[t[0]])*(y[t[1]]-y[t[0]])); } const double k = std::sqrt(a/std::fabs(b)); for (int i = 0; i < n; ++i) { x[i] *= k; y[i] *= k*(b < 0 ? -1 : 1); } }
    // the preconditioner: the cotangent Laplacian, kept positive, solved by conjugate gradients
    std::vector<std::map<int,double>> W(n); for (auto& t : I.t) for (int k = 0; k < 3; ++k) { const int a = t[k], b = t[(k+1)%3], c = t[(k+2)%3]; const Vec3 u = I.p[a]-I.p[c], v = I.p[b]-I.p[c]; const double w = clampf(dot(u,v)/std::max(1e-12f, length(cross(u,v))), .05f, 8.f); W[a][b] += w; W[b][a] += w; }
    std::vector<double> diag(n, 0); std::vector<std::vector<std::pair<int,double>>> K(n); for (int i = 0; i < n; ++i) for (auto& q : W[i]) { diag[i] += q.second; K[i].push_back(q); } for (double& d : diag) d *= 1+1e-6;
    auto solve = [&](const std::vector<double>& b) { std::vector<double> z(n,0), q = b, p(n), Ap(n), m(n); double rz = 0; for (int i = 0; i < n; ++i) { m[i] = q[i]/diag[i]; p[i] = m[i]; rz += q[i]*m[i]; } const double stop = rz*1e-8;
        for (int it = 0; it < 400 && rz > stop && rz > 1e-300; ++it) { double pa = 0; for (int i = 0; i < n; ++i) { double s_ = diag[i]*p[i]; for (auto& e : K[i]) s_ -= e.second*p[e.first]; Ap[i] = s_; pa += p[i]*s_; } const double al = rz/pa; double nz = 0; for (int i = 0; i < n; ++i) { z[i] += al*p[i]; q[i] -= al*Ap[i]; m[i] = q[i]/diag[i]; nz += q[i]*m[i]; } const double be = nz/rz; rz = nz; for (int i = 0; i < n; ++i) p[i] = m[i]+be*p[i]; } return z; };
    std::vector<double> gx, gy, X, Y; std::vector<std::vector<double>> ds, dg; std::vector<double> px, py, qx, qy; double E = energy(x,y,&gx,&gy); double step = 1;
    for (int it = 0; it < 400; ++it) {
        // L-BFGS over the preconditioner
        std::vector<double> ax = gx, ay = gy; std::vector<double> al(ds.size()/2+1); const int H = (int)ds.size()/2; auto in = [&](const std::vector<double>& a, const std::vector<double>& b, const std::vector<double>& c, const std::vector<double>& d) { double s_ = 0; for (int i = 0; i < n; ++i) s_ += a[i]*b[i]+c[i]*d[i]; return s_; };
        for (int h = H-1; h >= 0; --h) { al[h] = in(ds[2*h],ax,ds[2*h+1],ay)/in(ds[2*h],dg[2*h],ds[2*h+1],dg[2*h+1]); for (int i = 0; i < n; ++i) { ax[i] -= al[h]*dg[2*h][i]; ay[i] -= al[h]*dg[2*h+1][i]; } }
        ax = solve(ax); ay = solve(ay); for (int h = 0; h < H; ++h) { const double be = in(dg[2*h],ax,dg[2*h+1],ay)/in(ds[2*h],dg[2*h],ds[2*h+1],dg[2*h+1]); for (int i = 0; i < n; ++i) { ax[i] += (al[h]-be)*ds[2*h][i]; ay[i] += (al[h]-be)*ds[2*h+1][i]; } }
        const double slope = -in(gx,ax,gy,ay); if (slope >= 0) { if (ds.empty()) break; ds.clear(); dg.clear(); continue; } step = H ? 1 : .25; double N = 1e300; int tries = 0; X.resize(n); Y.resize(n);
        for (; tries < 40; ++tries, step *= .5) { for (int i = 0; i < n; ++i) { X[i] = x[i]-step*ax[i]; Y[i] = y[i]-step*ay[i]; } N = energy(X,Y,nullptr,nullptr); if (N < E+1e-4*step*slope) break; }
        if (tries == 40) { if (ds.empty()) break; ds.clear(); dg.clear(); continue; } px = gx; py = gy; energy(X,Y,&gx,&gy); std::vector<double> a(n), b(n), c(n), d(n); for (int i = 0; i < n; ++i) { a[i] = X[i]-x[i]; b[i] = Y[i]-y[i]; c[i] = gx[i]-px[i]; d[i] = gy[i]-py[i]; } x = X; y = Y; const bool done = E-N < 1e-6*E; E = N; if (in(a,c,b,d) > 0) { ds.push_back(a); ds.push_back(b); dg.push_back(c); dg.push_back(d); if (ds.size() > 16) { ds.erase(ds.begin(),ds.begin()+2); dg.erase(dg.begin(),dg.begin()+2); } } if (done) break;
    }
    // turned to fill its box, lying along
    double best = 1e300, turn = 0; for (int k = 0; k < 180; ++k) { const double a = kPi*k/180, c = std::cos(a), s_ = std::sin(a); double lx = 1e9, hx = -1e9, ly = 1e9, hy = -1e9; for (int i = 0; i < n; ++i) { const double u = c*x[i]-s_*y[i], v = s_*x[i]+c*y[i]; lx = std::min(lx,u); hx = std::max(hx,u); ly = std::min(ly,v); hy = std::max(hy,v); } if (hx-lx >= hy-ly && (hx-lx)*(hy-ly) < best*(1-1e-6)) { best = (hx-lx)*(hy-ly); turn = a; } }
    const double c = std::cos(turn), s_ = std::sin(turn); double lx = 1e9, ly = 1e9; for (int i = 0; i < n; ++i) { const double u = c*x[i]-s_*y[i], v = s_*x[i]+c*y[i]; x[i] = u; y[i] = v; lx = std::min(lx,u); ly = std::min(ly,v); } for (int i = 0; i < n; ++i) { x[i] -= lx; y[i] -= ly; } I.x = x; I.y = y;
}
// The unwrap of the middle level, on the mean of some people.
inline Unwrap flatten(const std::vector<const GameMesh*>& people) {
    const GameMesh& g = *people[0]; Unwrap u = placesOf(g, 1); std::vector<Vec3> p(g.count[1], Vec3(0,0,0)); for (auto* q : people) for (size_t i = 0; i < p.size(); ++i) p[i] = p[i] + q->open[i]*(1.f/people.size());
    forge::parallelFor(kCharts, [&](int c) { Island I; std::map<int,int> id; std::vector<int> back; auto at = [&](int k) { auto r = id.insert({k,(int)back.size()}); if (r.second) { back.push_back(k); I.p.push_back(p[u.vert[k]]); } return r.first->second; };
        for (size_t i = 0; i < u.corner.size(); ++i) if (g.chart[1][i] == c)      // cut both ways, so that every quad stays convex and can be halved
            { const auto& q = u.corner[i]; for (auto t : std::array<Face4,4>{{{0,1,2,0},{0,2,3,0},{0,1,3,0},{1,2,3,0}}}) I.t.push_back({at(q[t[0]]),at(q[t[1]]),at(q[t[2]])}); }
        for (size_t i = 0; i < g.f[2].size(); ++i) if (g.chart[2][i] == c) { int q[4]; for (int k = 0; k < 4; ++k) q[k] = at(u.corner[i*4+k][0]); I.t.push_back({q[0],q[1],q[2]}); I.t.push_back({q[0],q[2],q[3]}); }      // the cage lies on the same places and must not fold either
        I.fine = I.t.size() - 2*std::count(g.chart[2].begin(), g.chart[2].end(), (uint8_t)c); if (I.t.empty()) return; flattenIsland(I); for (size_t i = 0; i < back.size(); ++i) u.uv[back[i]] = {(float)I.x[i],(float)I.y[i]}; });
    return u;
}
#include "skin_uv.inl"
// The unwrap of all three levels; empty if the cage has been redrawn since the bake.
inline std::array<Unwrap,3> unwrapFrom(const GameMesh& g, const Unwrap& mid) {
    std::array<Unwrap,3> o = { placesOf(g,0), mid, placesOf(g,2) };
    for (size_t i = 0; i < o[2].corner.size(); ++i) for (int k = 0; k < 4; ++k) o[2].uv[o[2].corner[i][k]] = mid.uv[mid.corner[i*4+k][0]];
    auto mix = [](std::pair<float,float> a, std::pair<float,float> b) { return std::pair<float,float>{ .5f*(a.first+b.first), .5f*(a.second+b.second) }; };
    for (size_t i = 0; i < mid.corner.size(); ++i) { const Face4& q = mid.corner[i]; const auto c = mix(mix(mid.uv[q[0]],mid.uv[q[2]]), mix(mid.uv[q[1]],mid.uv[q[3]]));
        for (int k = 0; k < 4; ++k) { const Face4& f = o[0].corner[i*4+k]; const auto a = mid.uv[q[k]]; o[0].uv[f[0]] = a; o[0].uv[f[1]] = mix(a, mid.uv[q[(k+1)%4]]); o[0].uv[f[2]] = c; o[0].uv[f[3]] = mix(a, mid.uv[q[(k+3)%4]]); } }
    return o;
}
inline std::array<Unwrap,3> unwrapOf(const GameMesh& g) {
    Unwrap mid = placesOf(g, 1); if ((int)mid.uv.size() != kUvCount || shapeOf(mid) != kUvShape) return {}; for (size_t i = 0; i < mid.uv.size(); ++i) mid.uv[i] = { kUv[2*i]*1e-5f, kUv[2*i+1]*1e-5f }; return unwrapFrom(g, mid);
}
inline bool bakeUnwrap(const Unwrap& u, const char* path) {
    std::ofstream f(path, std::ios::binary); if (!f) return false; char b[400]; std::snprintf(b, sizeof b, "// skin_uv.inl - written by forge_test_anatomy_skin -bake, see skin_unwrap.inl. Hundredths of a millimetre.\nconstexpr int kUvCount = %d; constexpr uint32_t kUvShape = %uu;\ninline const int kUv[] = {", (int)u.uv.size(), shapeOf(u)); f << b;
    for (size_t i = 0; i < u.uv.size(); ++i) f << (i%16 ? "" : "\n") << std::lround(u.uv[i].first*1e5) << "," << std::lround(u.uv[i].second*1e5) << ","; f << "\n0};\n"; return (bool)f;
}
