// wcloth.h - a sheet of cloth: cut from a field, sewn along lines, flattened to
// its pattern, draped by a small cloth solver, finished with edges.
//
//   Cloth c; c.fromField(f, lo, hi, h);        the garment before gravity
//   c.cutAway(neck); c.cutAway(hem);           open edges, cut exactly on the line
//   c.split(side); c.setPanels(panelOf);       seams: mesh edges run along them
//   c.drape(o);                                folds from weight, slack and the body
//   c.emit(out, ...);                          pattern coordinates, seam distances, turned edges
//
// Every vertex keeps `s`, its place on the stand before draping: seams, weights
// and pockets are measured there, `x` is where the drape has put it.
#pragma once
#include "wbody.h"

namespace wear {

typedef std::function<float(const Vec3&)> Line;             // < 0 on the side that stays
struct V2 { float x = 0, y = 0; };

// What the file is written from. sa: metres to the nearest sewn seam of the
// same panel, sb: to the nearest open edge.
struct OV { Vec3 s, p, n, t; float u = 0, v = 0, sa = .06f, sb = .06f, ao = 1, wr = 1; int slot = 0, stitch = 0, chart = 0; bool rigid = false, boot = false, laid = false; Vec3 anchor; int base = -1; bool held = false; };
struct Out { std::vector<OV> v; std::vector<uint32_t> i; int nextChart = 64; float skirt = .012f; bool boot = false; int headBone = -1; };

struct Drape {
    int steps = 420; float gap = .004f;                     // metres kept from the skin
    float along = 0, around = 0;                            // slack: how much longer the cloth is than its tube
    float sleeveAlong = 0, sleeveAround = 0; float legAlong = 0, legAround = 0;
    float bend = .10f;                                      // 0 silk .. 1 leather
    float noise = .0012f; float friction = .55f; float smooth = 2; float weight = 1;
    std::function<float(const Vec3&)> pin;                  // 1: stays, 0: free
    std::function<float(const Vec3&)> shrink;               // extra factor on the length round the body (ribs, waistbands)
};

struct Hit { bool ok = false; Vec3 s, p, n; int panel = 0; };

struct Cloth {
    std::vector<Vec3> s, x, n; std::vector<std::array<uint32_t,3>> t; std::vector<int> panel; Field field;
    struct Edge { uint32_t a, b; int t0, t1; };             // t1 -1: open edge
    std::vector<Edge> e;

    void fromField(const Field& f, Vec3 lo, Vec3 hi, float h) {
        field = f; TriMesh m; surfaceNets(f, lo, hi, h, m); s.clear(); t.clear();
        for (const FV& q : m.v) s.push_back(q.p); for (size_t k = 0; k + 2 < m.i.size(); k += 3) t.push_back({m.i[k], m.i[k+1], m.i[k+2]});
        panel.assign(t.size(), 0); largest();
    }
    void largest() {                                        // surface nets leave crumbs inside a fold: keep the big sheets
        std::vector<uint32_t> par(s.size()); for (uint32_t i = 0; i < par.size(); ++i) par[i] = i;
        auto f = [&](uint32_t a) { while (par[a] != a) a = par[a] = par[par[a]]; return a; };
        for (auto& q : t) { par[f(q[0])] = f(q[1]); par[f(q[1])] = f(q[2]); }
        std::unordered_map<uint32_t,int> c; int best = 0; for (auto& q : t) best = std::max(best, ++c[f(q[0])]);
        size_t k = 0; for (size_t i = 0; i < t.size(); ++i) if (c[f(t[i][0])]*12 > best) { t[k] = t[i]; panel[k++] = panel[i]; } t.resize(k); panel.resize(k);
    }
    static uint64_t ek(uint32_t a, uint32_t b) { if (a > b) std::swap(a, b); return ((uint64_t)a << 32) | b; }
    // Runs mesh edges along line = 0 wherever `where` holds.
    std::vector<float> split(const Line& line, const std::function<bool(const Vec3&)>& where = nullptr) {
        std::vector<float> d(s.size()), el(s.size(), 1e9f); std::vector<char> in(s.size(), 1);
        for (size_t i = 0; i < s.size(); ++i) { d[i] = line(s[i]); if (where) in[i] = where(s[i]); }
        auto cross_ = [&](uint32_t a, uint32_t b) { return in[a] && in[b] && (d[a] < 0) != (d[b] < 0); };
        for (auto& q : t) for (int k = 0; k < 3; ++k) { uint32_t a = q[k], b = q[(k+1)%3]; if (!cross_(a, b)) continue; float l = length(s[a] - s[b]); el[a] = std::min(el[a], l); el[b] = std::min(el[b], l); }
        for (size_t i = 0; i < s.size(); ++i) {             // near the line: move onto it, so no slivers
            if (el[i] > 1e8f) continue; const float h = 5e-4f; Vec3 p = s[i];
            for (int it = 0; it < 3; ++it) {
                Vec3 g(line(p+Vec3(h,0,0)) - line(p-Vec3(h,0,0)), line(p+Vec3(0,h,0)) - line(p-Vec3(0,h,0)), line(p+Vec3(0,0,h)) - line(p-Vec3(0,0,h))); g = g*(.5f/h);
                Vec3 nn = field ? normalOf(field, p) : Vec3(0,0,0); g = g - nn*dot(g, nn); float g2 = dot(g, g); if (g2 < 1e-6f) break; Vec3 q = p - g*(line(p)/g2); if (field) q = project(field, q, 2); p = q; }
            if (length(p - s[i]) < el[i]*.33f && std::fabs(line(p)) < 4e-4f) { s[i] = p; d[i] = 0; }
        }
        std::unordered_map<uint64_t,uint32_t> mid; const float eps = 1e-6f;
        auto cutE = [&](uint32_t a, uint32_t b) -> int {
            if (!in[a] || !in[b] || std::fabs(d[a]) <= eps || std::fabs(d[b]) <= eps || (d[a] < 0) == (d[b] < 0)) return -1;
            auto it = mid.find(ek(a, b)); if (it != mid.end()) return (int)it->second;
            float k = d[a]/(d[a] - d[b]); Vec3 p = lerp(s[a], s[b], k); for (int i = 0; i < 3; ++i) { float w = line(p); if ((w < 0) == (d[a] < 0)) k += (1-k)*.0f; }
            uint32_t id = (uint32_t)s.size(); s.push_back(field ? project(field, p, 2) : p); d.push_back(0); in.push_back(1); mid[ek(a, b)] = id; return (int)id; };
        std::vector<std::array<uint32_t,3>> nt; std::vector<int> np;
        auto put = [&](uint32_t a, uint32_t b, uint32_t c, int p) { if (a == b || b == c || a == c) return; nt.push_back({a, b, c}); np.push_back(p); };
        for (size_t k = 0; k < t.size(); ++k) {
            auto q = t[k]; int m[3]; int cnt = 0; for (int j = 0; j < 3; ++j) { m[j] = cutE(q[j], q[(j+1)%3]); cnt += m[j] >= 0; }
            if (!cnt) { put(q[0], q[1], q[2], panel[k]); continue; }
            if (cnt == 1) { int j = m[0] >= 0 ? 0 : m[1] >= 0 ? 1 : 2; uint32_t a = q[j], b = q[(j+1)%3], c = q[(j+2)%3], o = (uint32_t)m[j]; put(a, o, c, panel[k]); put(o, b, c, panel[k]); continue; }
            int j = m[0] < 0 ? 1 : m[1] < 0 ? 2 : 0;         // edges j and j+1 are cut: vertex j+1 is alone
            uint32_t a = q[j], b = q[(j+1)%3], c = q[(j+2)%3], u = (uint32_t)m[j], v = (uint32_t)m[(j+1)%3];
            put(u, b, v, panel[k]); if (length(s[a] - s[v]) < length(s[u] - s[c])) { put(a, u, v, panel[k]); put(a, v, c, panel[k]); } else { put(a, u, c, panel[k]); put(u, v, c, panel[k]); }
        }
        t.swap(nt); panel.swap(np); return d;
    }
    float sideOf(const std::vector<float>& d, const std::array<uint32_t,3>& q) const { float b = 0; for (uint32_t v : q) if (std::fabs(d[v]) > std::fabs(b)) b = d[v]; return b; }
    void cutAway(const Line& line, const std::function<bool(const Vec3&)>& where = nullptr) {
        std::vector<float> d = split(line, where); size_t k = 0;
        for (size_t i = 0; i < t.size(); ++i) { bool drop = sideOf(d, t[i]) > 0; if (drop && where) { Vec3 c = (s[t[i][0]] + s[t[i][1]] + s[t[i][2]])*(1/3.f); drop = where(c); } if (!drop) { t[k] = t[i]; panel[k++] = panel[i]; } }
        t.resize(k); panel.resize(k);
    }
    void setPanels(const std::function<int(const Vec3&)>& f) { for (size_t i = 0; i < t.size(); ++i) panel[i] = f((s[t[i][0]] + s[t[i][1]] + s[t[i][2]])*(1/3.f)); }
    void compact() {
        std::vector<int> id(s.size(), -1); std::vector<Vec3> q; for (auto& k : t) for (uint32_t& v : k) { if (id[v] < 0) { id[v] = (int)q.size(); q.push_back(s[v]); } v = (uint32_t)id[v]; } s.swap(q); x = s;
    }
    void edges() {
        e.clear(); std::unordered_map<uint64_t,int> m; m.reserve(t.size()*2);
        for (int k = 0; k < (int)t.size(); ++k) for (int j = 0; j < 3; ++j) { uint32_t a = t[k][j], b = t[k][(j+1)%3]; auto it = m.find(ek(a, b)); if (it == m.end()) { m[ek(a, b)] = (int)e.size(); e.push_back({a, b, k, -1}); } else e[it->second].t1 = k; }
    }
    void normals() {
        n.assign(x.size(), Vec3(0,0,0)); for (auto& q : t) { Vec3 g = cross(x[q[1]] - x[q[0]], x[q[2]] - x[q[0]]); for (uint32_t v : q) n[v] = n[v] + g; }
        for (Vec3& q : n) q = normalizeSafe(q, Vec3(0,1,0));
    }
    void ready() { compact(); edges(); normals(); size_t in = 0, all = 0; for (size_t i = 0; i < s.size(); i += 7) { ++all; if (dot(n[i], normalOf(field, s[i])) < 0) ++in; } if (in*2 > all) { for (auto& q : t) std::swap(q[1], q[2]); edges(); normals(); } }

    // ------------------------------------------------------------ drape ---
    void drape(const Drape& o) {
        const size_t N = x.size(); struct C { uint32_t a, b; float l, k; }; std::vector<C> con;
        std::vector<Carry> ca(N); std::vector<Vec3> down(N); std::vector<float> w(N, 1.f);
        for (size_t i = 0; i < N; ++i) {
            ca[i] = carryOf(s[i]); float sg = s[i].x < 0 ? -1.f : 1.f; Vec3 d(0,-1,0);
            if (ca[i].arm > 0) d = lerp(d, Vec3(sg*std::sin(kArmUp), -std::cos(kArmUp), 0), ca[i].arm);     // it will hang: weight runs down the sleeve
            if (ca[i].leg > 0) d = lerp(d, Vec3(sg*std::sin(LEGUP), -std::cos(LEGUP), 0), ca[i].leg);
            down[i] = normalizeSafe(d, Vec3(0,-1,0)); if (o.pin) w[i] = 1 - saturate(o.pin(s[i])); if (w[i] < .02f) w[i] = 0;
        }
        auto rest = [&](uint32_t a, uint32_t b) {
            Vec3 d = s[b] - s[a]; float l = length(d); if (l < 1e-7f) return l; float arm = .5f*(ca[a].arm + ca[b].arm), leg = .5f*(ca[a].leg + ca[b].leg);
            float c = std::fabs(dot(d, normalizeSafe(down[a] + down[b], Vec3(0,-1,0))))/l; c *= c;
            float al = lerpf(lerpf(o.along, o.legAlong, leg), o.sleeveAlong, arm), ar = lerpf(lerpf(o.around, o.legAround, leg), o.sleeveAround, arm);
            float sh = o.shrink ? o.shrink((s[a] + s[b])*.5f) : 1; return l*(1 + al*c + ar*(1-c))*lerpf(sh, 1.f, c); };
        for (const Edge& q : e) con.push_back({q.a, q.b, rest(q.a, q.b), 1.f});
        const size_t stretch = con.size();
        for (const Edge& q : e) if (q.t1 >= 0) { uint32_t c = 0, d = 0; for (uint32_t v : t[q.t0]) if (v != q.a && v != q.b) c = v; for (uint32_t v : t[q.t1]) if (v != q.a && v != q.b) d = v; if (c != d) con.push_back({c, d, rest(c, d), o.bend}); }
        for (size_t i = 0; i < N; ++i) if (w[i] > 0) { Vec3 P = s[i]; x[i] = x[i] + n[i]*(o.noise*(noise(P*55.f) - .5f + noise(P*23.f + Vec3(5,1,7)) - .5f)*2.f); }
        std::vector<Vec3> p = x; const float dt = 1.f/180, g = .22f*o.weight*dt*dt;       // a sheet that hardly stretches comes to rest the same under any weight; a small one needs fewer passes
        for (int st = 0; st < o.steps; ++st) {
            const float damp = st < o.steps*3/4 ? .985f : .94f;
            for (size_t i = 0; i < N; ++i) { if (w[i] <= 0) continue; Vec3 v = (x[i] - p[i])*damp; float l = length(v); if (l > .006f) v = v*(.006f/l); p[i] = x[i]; x[i] = x[i] + v + down[i]*g; }
            const size_t M = con.size();
            for (int it = 0; it < 3; ++it) { const bool rev = (st + it) & 1; for (size_t j = 0; j < M; ++j) {
                const C& c = con[rev ? M-1-j : j]; Vec3 d = x[c.b] - x[c.a]; float l2 = dot(d, d); if (l2 < 1e-12f) continue; float l = std::sqrt(l2), ws = w[c.a] + w[c.b]; if (ws <= 0) continue;
                float k = (c.k >= 1 ? (it < 2 ? 1.5f : 1.f) : c.k)*(l - c.l)/(l*ws); x[c.a] = x[c.a] + d*(k*w[c.a]); x[c.b] = x[c.b] - d*(k*w[c.b]);
            } }
            (void)stretch;
            for (size_t i = 0; i < N; ++i) {
                if (w[i] <= 0) continue; float d = BODY.at(x[i]) - o.gap; if (d >= 0) continue;
                Vec3 nn = normalizeSafe(BODY.grad(x[i]), n[i]); x[i] = x[i] - nn*d; Vec3 mv = x[i] - p[i]; Vec3 tg = mv - nn*dot(mv, nn); float tl = length(tg), lim = o.friction*(-d) + .00002f; x[i] = x[i] - tg*(tl > lim ? lim/tl : 1.f);
            }
        }
        // the solver's own grain, finer than a fold, is taken out
        std::vector<std::vector<uint32_t>> nb(N); for (const Edge& q : e) { nb[q.a].push_back(q.b); nb[q.b].push_back(q.a); }
        std::vector<char> open(N, 0); for (const Edge& q : e) if (q.t1 < 0) open[q.a] = open[q.b] = 1;
        for (int k = 0; k < (int)o.smooth; ++k) { std::vector<Vec3> y = x; for (size_t i = 0; i < N; ++i) { if (w[i] <= 0) continue; Vec3 m(0,0,0); int c = 0; for (uint32_t j : nb[i]) if (!open[i] || open[j]) { m = m + y[j]; ++c; } if (c) x[i] = lerp(y[i], m*(1.f/c), .5f); } }
        for (size_t i = 0; i < N; ++i) { float d = BODY.at(x[i]) - o.gap*.8f; if (d < 0) x[i] = x[i] - normalizeSafe(BODY.grad(x[i]), n[i])*d; }
        normals();
    }

    // First sheet met by a ray, measured on the undraped garment, given draped.
    Hit ray(const Vec3& o, const Vec3& d, bool last = false) const {
        Hit h; float best = last ? -1.f : 1e9f;
        for (size_t k = 0; k < t.size(); ++k) {
            const Vec3 &a = s[t[k][0]], e1 = s[t[k][1]] - a, e2 = s[t[k][2]] - a; Vec3 pv = cross(d, e2); float det = dot(e1, pv); if (std::fabs(det) < 1e-12f) continue; float inv = 1/det; Vec3 tv = o - a;
            float u = dot(tv, pv)*inv; if (u < -1e-4f || u > 1.0001f) continue; Vec3 qv = cross(tv, e1); float v = dot(d, qv)*inv; if (v < -1e-4f || u + v > 1.0001f) continue; float r = dot(e2, qv)*inv; if (r < 0 || (last ? r < best : r > best)) continue;
            best = r; h.ok = true; h.panel = panel[k]; const float w = 1-u-v; const uint32_t A = t[k][0], B = t[k][1], C = t[k][2];
            h.s = s[A]*w + s[B]*u + s[C]*v; h.p = x[A]*w + x[B]*u + x[C]*v; h.n = normalizeSafe(n[A]*w + n[B]*u + n[C]*v, Vec3(0,1,0));
        }
        return h;
    }

    // ------------------------------------------------------------- emit ---
    struct Finish {
        std::function<V2(const Vec3&, int)> flat;            // first guess of the pattern coordinates, metres
        std::function<int(int)> slot, stitch;                // by panel
        std::function<bool(const Vec3&)> hiddenSeam;         // a cut that is not a seam (a sleeve halved for unwrapping)
        std::function<float(const Vec3&)> wrinkle;           // how strong the small creases of the fabric are here
        std::function<float(const Vec3&)> extraSeam;         // more seam lines, as a distance (quilting)
        std::function<float(const Vec3&, int)> thick;        // metres; the edge is turned with it
        std::function<bool(const Vec3&)> covered;             // an edge something else is sewn over: left raw
        float tuck = .015f; int relax = 160; bool rim = true;
    };
    void emit(Out& out, const Finish& f) {
        const size_t N = x.size(); std::vector<int> ps = panel; std::sort(ps.begin(), ps.end()); ps.erase(std::unique(ps.begin(), ps.end()), ps.end());
        const int chart0 = out.nextChart; std::unordered_map<int,int> pi; for (int p : ps) pi[p] = (int)pi.size(); out.nextChart += (int)ps.size();
        std::vector<std::unordered_map<int,uint32_t>> wedge(N);                 // vertex -> panel -> output vertex
        struct Seg { Vec3 a, b; }; std::vector<std::vector<Seg>> seams(ps.size()), rims(ps.size());
        for (const Edge& q : e) { Seg g{s[q.a], s[q.b]}; int a = pi[panel[q.t0]]; if (q.t1 < 0) { rims[a].push_back(g); continue; } int b = pi[panel[q.t1]]; if (a == b || (f.hiddenSeam && f.hiddenSeam((g.a + g.b)*.5f))) continue; seams[a].push_back(g); seams[b].push_back(g); }
        auto distTo = [](const std::vector<Seg>& v, const Vec3& p) { float d = .16f*.16f; for (const Seg& g : v) { Vec3 ab = g.b - g.a; float u = saturate(dot(p - g.a, ab)/std::max(1e-12f, dot(ab, ab))); d = std::min(d, lengthSq(p - g.a - ab*u)); } return std::sqrt(d); };
        for (int pn : ps) {
            const int k = pi[pn]; std::vector<uint32_t> loc; std::unordered_map<uint32_t,uint32_t> id;
            for (size_t q = 0; q < t.size(); ++q) if (panel[q] == pn) for (uint32_t v : t[q]) if (id.emplace(v, (uint32_t)loc.size()).second) loc.push_back(v);
            // the pattern: the panel laid flat, edges brought back to their true lengths
            std::vector<V2> uv(loc.size()); for (size_t i = 0; i < loc.size(); ++i) uv[i] = f.flat(s[loc[i]], pn);
            struct L { uint32_t a, b; float l; }; std::vector<L> ls;
            for (const Edge& q : e) { bool a = panel[q.t0] == pn, b = q.t1 >= 0 && panel[q.t1] == pn; if (a || b) ls.push_back({id[q.a], id[q.b], length(s[q.a] - s[q.b])});
                if (a && b) { uint32_t c = 0, d = 0; for (uint32_t v : t[q.t0]) if (v != q.a && v != q.b) c = v; for (uint32_t v : t[q.t1]) if (v != q.a && v != q.b) d = v; ls.push_back({id[c], id[d], length(s[c] - s[d])}); } }
            V2 c0; for (const V2& q : uv) { c0.x += q.x; c0.y += q.y; }
            for (int it = 0; it < f.relax; ++it) for (size_t j = 0; j < ls.size(); ++j) { const L& l = ls[it & 1 ? ls.size()-1-j : j]; V2 &a = uv[l.a], &b = uv[l.b]; float dx = b.x - a.x, dy = b.y - a.y, d = std::sqrt(dx*dx + dy*dy); if (d < 1e-7f) continue; float m = .38f*(d - l.l)/d; a.x += dx*m; a.y += dy*m; b.x -= dx*m; b.y -= dy*m; }
            V2 c1; for (const V2& q : uv) { c1.x += q.x; c1.y += q.y; } for (V2& q : uv) { q.x += (c0.x - c1.x)/loc.size(); q.y += (c0.y - c1.y)/loc.size(); }
            std::vector<Vec3> tan(loc.size(), Vec3(0,0,0));
            for (size_t q = 0; q < t.size(); ++q) if (panel[q] == pn) { uint32_t A = id[t[q][0]], B = id[t[q][1]], C = id[t[q][2]]; Vec3 e1 = x[t[q][1]] - x[t[q][0]], e2 = x[t[q][2]] - x[t[q][0]]; float u1 = uv[B].x-uv[A].x, v1 = uv[B].y-uv[A].y, u2 = uv[C].x-uv[A].x, v2 = uv[C].y-uv[A].y, det = u1*v2 - u2*v1; if (std::fabs(det) < 1e-12f) continue; Vec3 g = (e1*v2 - e2*v1)*(1/det); g = normalizeSafe(g, Vec3(0,0,0)); for (uint32_t v : {A, B, C}) tan[v] = tan[v] + g; }
            for (size_t i = 0; i < loc.size(); ++i) {
                const uint32_t v = loc[i]; OV o; o.s = s[v]; o.p = x[v]; o.n = n[v]; o.t = normalizeSafe(tan[i] - n[v]*dot(tan[i], n[v]), normalizeSafe(cross(Vec3(0,1,0), n[v]), Vec3(1,0,0)));
                o.u = uv[i].x; o.v = uv[i].y; o.sa = distTo(seams[k], s[v]); o.sb = distTo(rims[k], s[v]); if (f.extraSeam) o.sa = std::min(o.sa, f.extraSeam(s[v]));
                o.slot = f.slot ? f.slot(pn) : 0; o.stitch = f.stitch ? f.stitch(pn) : 0; o.wr = f.wrinkle ? f.wrinkle(s[v]) : 1; o.chart = chart0 + k; o.boot = out.boot;
                wedge[v][pn] = (uint32_t)out.v.size(); out.v.push_back(o); }
        }
        for (size_t q = 0; q < t.size(); ++q) for (uint32_t v : t[q]) out.i.push_back(wedge[v][panel[q]]);
        if (!f.rim) return;
        // The open edges, turned under: out over the fold, in by the cloth's thickness and a little way back up inside.
        std::vector<Vec3> dirS(N, Vec3(0,0,0)); for (const Edge& q : e) if (q.t1 < 0) { Vec3 ed = s[q.b] - s[q.a]; uint32_t c = 0; for (uint32_t v : t[q.t0]) if (v != q.a && v != q.b) c = v; Vec3 m = (s[q.a] + s[q.b])*.5f - s[c]; m = normalizeSafe(m - ed*(dot(m, ed)/std::max(1e-12f, dot(ed, ed))), Vec3(0,0,0)); dirS[q.a] = dirS[q.a] + m; dirS[q.b] = dirS[q.b] + m; } for (Vec3& m : dirS) m = normalizeSafe(m, Vec3(0,0,0));
        std::vector<Vec3> dir(N, Vec3(0,0,0)); for (const Edge& q : e) if (q.t1 < 0) { Vec3 ed = x[q.b] - x[q.a]; uint32_t c = 0; for (uint32_t v : t[q.t0]) if (v != q.a && v != q.b) c = v; Vec3 m = (x[q.a] + x[q.b])*.5f - x[c]; m = m - ed*(dot(m, ed)/std::max(1e-12f, dot(ed, ed))); m = normalizeSafe(m, Vec3(0,0,0)); dir[q.a] = dir[q.a] + m; dir[q.b] = dir[q.b] + m; }
        std::vector<std::unordered_map<int,uint32_t>> ring(N); const int chart = out.nextChart++;
        auto rung = [&](uint32_t v, int pn) { auto it = ring[v].find(pn); if (it != ring[v].end()) return it->second; const OV b = out.v[wedge[v][pn]]; uint32_t r = (uint32_t)out.v.size(); ring[v][pn] = r;
            Vec3 o = normalizeSafe(dir[v] - b.n*dot(dir[v], b.n), Vec3(0,-1,0)); const float th = f.thick ? f.thick(b.s, pn) : .0016f;
            const float a[5] = {0, .5f, .5f, 0, 0}, d[5] = {0, .22f, .78f, 1, 1};
            for (int j = 0; j < 5; ++j) { OV q = b; q.p = b.p + o*(a[j]*th - (j == 4 ? f.tuck : 0)) - b.n*(d[j]*th + (j == 4 ? .0028f : 0)); q.n = normalizeSafe(j == 0 ? b.n : j == 1 ? o + b.n*.6f : j == 2 ? o - b.n*.6f : b.n*-1.f, b.n); q.t = normalizeSafe(cross(o, b.n), b.t); q.v = b.v + (j == 4 ? f.tuck : -a[j]*th); q.sa = b.sa; q.sb = j == 4 ? f.tuck : .001f; q.wr = 0; q.chart = chart + 0; q.ao = j == 4 ? .35f : j == 3 ? .6f : 1; if (j == 4) { float g = BODY.at(q.p) - .0012f; if (g < 0) { Vec3 m = normalizeSafe(BODY.grad(q.p), b.n)*-g; float up = dot(m, b.n), room = std::max(0.f, -dot(q.p - b.p, b.n) - .0012f); if (up > room) m = m*(room/up); q.p = q.p + m; } } 
                // the end of the turning lies under the cloth that is really there, however it bends
                if (j == 4) { const Vec3 aim = s[v] + dirS[v]*-f.tuck; size_t near = v; float best = 1e9f; for (size_t m = 0; m < N; ++m) { const float d2 = lengthSq(s[m] - aim); if (d2 < best) { best = d2; near = m; } } if (best < sq(.012f) && near != v) { q.p = x[near] - n[near]*(th + .0030f); q.n = n[near]*-1.f; } q.base = (int)wedge[near].begin()->second; }
                if (j < 4) q.base = (int)wedge[v][pn]; out.v.push_back(q); }
            return r; };
        for (const Edge& q : e) if (q.t1 < 0 && !(f.covered && f.covered((s[q.a] + s[q.b])*.5f))) { const int pn = panel[q.t0]; bool fwd = false; for (int j = 0; j < 3; ++j) if (t[q.t0][j] == q.a && t[q.t0][(j+1)%3] == q.b) fwd = true; uint32_t a = rung(q.a, pn), b = rung(q.b, pn); if (!fwd) std::swap(a, b);
            for (uint32_t j = 0; j < 4; ++j) for (uint32_t k : {a+j+1, b+j, a+j, a+j+1, b+j+1, b+j}) out.i.push_back(k); }
    }
};

} // namespace wear
