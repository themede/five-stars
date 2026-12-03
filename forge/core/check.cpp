// check.cpp - see check.h.
#include "check.h"
#include <cstdarg>
#include <unordered_map>

void Report::add(const char* name, int level, const char* fmt, ...) {
    char b[600]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a);
    CheckLine l; l.name = name; l.level = level; l.text = b; lines.push_back(l);
}
int Report::count(int level) const { int n = 0; for (const CheckLine& l : lines) if (l.level == level) ++n; return n; }
int Report::worst() const { int w = kOk; for (const CheckLine& l : lines) w = std::max(w, l.level); return w; }
const char* Report::levelName(int l) { return l == kNA ? "n/a" : l == kOk ? "ok" : l == kWarn ? "warn" : "FAIL"; }

Soup soupOf(int atlas, float minArea) {
    Soup s;
    for (const Piece& P : PCS) {
        if ((atlas >= 0 && P.atlas != atlas) || (minArea > 0 && P.W*P.H < minArea)) continue;
        uint32_t base = (uint32_t)s.p.size();
        for (const Vtx& q : P.v) s.p.push_back(q.p);
        for (uint32_t i : P.ix) s.ix.push_back(base + i);
    }
    return s;
}

// ------------------------------------------------------------------ weld ---
// Every piece has its own vertices; seams and piece borders repeat positions.
// Welding by position (10 micrometre grid) gives the surface as one mesh.
namespace {
struct Key { int32_t x, y, z; bool operator==(const Key& o) const { return x == o.x && y == o.y && z == o.z; } };
struct KeyHash { size_t operator()(const Key& k) const { return ((size_t)(uint32_t)k.x * 73856093u) ^ ((size_t)(uint32_t)k.y * 19349663u) ^ ((size_t)(uint32_t)k.z * 83492791u); } };
struct WTri { int piece; uint32_t v[3]; int w[3]; };
struct WEdge { int a, b, tri; int8_t dir; };
struct Weld {
    std::vector<Vec3> p; std::vector<WTri> tris; std::vector<WEdge> edges;   // edges sorted by (a,b), degenerate triangles left out
    std::vector<char> degen;
    Weld() {
        const float q = 1e-5f; std::unordered_map<Key, int, KeyHash> id; id.reserve(65536);
        std::vector<std::vector<int>> map(PCS.size());
        for (size_t k = 0; k < PCS.size(); ++k) { const Piece& P = PCS[k]; map[k].resize(P.v.size());
            for (size_t i = 0; i < P.v.size(); ++i) { const Vec3& v = P.v[i].p; Key K{ (int32_t)std::lround(v.x/q), (int32_t)std::lround(v.y/q), (int32_t)std::lround(v.z/q) };
                auto it = id.find(K); if (it == id.end()) { it = id.emplace(K, (int)p.size()).first; p.push_back(v); } map[k][i] = it->second; } }
        for (size_t k = 0; k < PCS.size(); ++k) { const Piece& P = PCS[k];
            for (size_t t = 0; t + 2 < P.ix.size(); t += 3) { WTri T; T.piece = (int)k; for (int s = 0; s < 3; ++s) { T.v[s] = P.ix[t+s]; T.w[s] = map[k][T.v[s]]; } tris.push_back(T); } }
        degen.assign(tris.size(), 0);
        for (size_t t = 0; t < tris.size(); ++t) { const WTri& T = tris[t];
            if (T.w[0] == T.w[1] || T.w[1] == T.w[2] || T.w[0] == T.w[2]) { degen[t] = 1; continue; }
            Vec3 a = p[T.w[0]], b = p[T.w[1]], c = p[T.w[2]]; float A2 = length(cross(b-a, c-a));
            float L = std::max(length(b-a), std::max(length(c-b), length(a-c)));
            if (A2 < 1e-14f || A2 / L < 1e-6f) { degen[t] = 1; continue; }   // twice the area over the longest edge: the smallest height
            for (int s = 0; s < 3; ++s) { int x = T.w[s], y = T.w[(s+1)%3]; WEdge e; e.a = std::min(x,y); e.b = std::max(x,y); e.tri = (int)t; e.dir = x < y ? 1 : -1; edges.push_back(e); } }
        std::sort(edges.begin(), edges.end(), [](const WEdge& l, const WEdge& r) { return l.a != r.a ? l.a < r.a : l.b != r.b ? l.b < r.b : l.tri < r.tri; });
    }
    Vec3 faceN(int t) const { const WTri& T = tris[t]; return normalizeSafe(cross(p[T.w[1]]-p[T.w[0]], p[T.w[2]]-p[T.w[0]]), Vec3(0,1,0)); }
};
int findRoot(std::vector<int>& u, int x) { while (u[x] != x) { u[x] = u[u[x]]; x = u[x]; } return x; }
}

// ------------------------------------------------------------------ mesh ---
// FAIL: a closed part with negative volume is inside out (it shades dark and
// culls wrong), and an edge both neighbours walk the same way means a flipped
// triangle. warn: degenerate triangles (smallest height under 1 micrometre),
// edges shared by three or more triangles, and holes: a part that is nearly
// closed (open edges at most 2% of its edges) is a hole, a part that is mostly
// open (a plane, a tube end) is a surface made open on purpose.
void checkMesh(Report& r) {
    Weld W; size_t nt = W.tris.size(), degen = 0; for (char d : W.degen) degen += d;
    std::vector<int> uf(W.p.size()); for (size_t i = 0; i < uf.size(); ++i) uf[i] = (int)i;
    for (size_t t = 0; t < nt; ++t) if (!W.degen[t]) { const WTri& T = W.tris[t]; int a = findRoot(uf, T.w[0]); uf[findRoot(uf, T.w[1])] = a; uf[findRoot(uf, T.w[2])] = a; }
    struct Comp { size_t tris = 0, edges = 0, open = 0, nonman = 0; double vol = 0; Vec3 at, openAt; };
    std::unordered_map<int, Comp> comps;
    for (size_t t = 0; t < nt; ++t) if (!W.degen[t]) { const WTri& T = W.tris[t]; Comp& c = comps[findRoot(uf, T.w[0])]; if (!c.tris++) c.at = W.p[T.w[0]];
        c.vol += dot(W.p[T.w[0]], cross(W.p[T.w[1]], W.p[T.w[2]])) / 6.0; }
    size_t winding = 0, open = 0, nonman = 0; Vec3 flipAt, degenAt; bool fa = false;
    for (size_t t = 0; t < nt; ++t) if (W.degen[t]) { const WTri& T = W.tris[t]; degenAt = W.p[T.w[0]]; break; }
    for (size_t i = 0; i < W.edges.size();) { size_t j = i; while (j < W.edges.size() && W.edges[j].a == W.edges[i].a && W.edges[j].b == W.edges[i].b) ++j;
        Comp& c = comps[findRoot(uf, W.edges[i].a)]; ++c.edges; size_t n = j - i;
        Vec3 mid = (W.p[W.edges[i].a] + W.p[W.edges[i].b]) * .5f;
        if (n == 1) { if (!c.open++) c.openAt = mid; ++open; } else if (n == 2) { if (W.edges[i].dir == W.edges[i+1].dir) { if (!winding++) flipAt = mid; fa = true; } } else { ++c.nonman; ++nonman; }
        i = j; }
    size_t closed = 0, inside = 0, holes = 0; Vec3 insideAt, holeAt;
    for (auto& kv : comps) { const Comp& c = kv.second;
        if (c.open == 0 && c.nonman == 0) { ++closed; if (c.vol < -1e-12 && !inside++) insideAt = c.at; }
        else if (c.open > 0 && c.edges > 30 && c.open * 50 <= c.edges) { if (!holes++) holeAt = c.openAt; } }
    int lv = (inside || winding) ? kFail : (degen || holes || nonman) ? kWarn : kOk;
    auto where = [](size_t n, const Vec3& p) { char b[64]; if (!n) return std::string(); snprintf(b, sizeof b, " (one at %.3f %.3f %.3f)", p.x, p.y, p.z); return std::string(b); };
    (void)fa;
    r.add("mesh", lv, "%zu tris, %zu parts (%zu closed), inside out %zu%s, flipped edges %zu%s, degenerate %zu%s, holes %zu%s, open edges %zu, edges of 3+ tris %zu",
          nt, comps.size(), closed, inside, where(inside, insideAt).c_str(), winding, where(winding, flipAt).c_str(), degen, where(degen, degenAt).c_str(), holes, where(holes, holeAt).c_str(), open, nonman);
}

// -------------------------------------------------------------- coverage ---
std::vector<uint8_t> coverage(int atlas) {
    int N = AT[atlas].N; std::vector<uint8_t> c((size_t)N*N, 0); if (!N) return c;
    std::vector<int> ids; for (size_t i = 0; i < PCS.size(); ++i) if (PCS[i].atlas == atlas && PCS[i].inst < 0) ids.push_back((int)i);
    // Pieces own disjoint rectangles, so they can be filled in parallel.
    forge::parallelFor((int)ids.size(), [&](int k) {
        const Piece& P = PCS[ids[k]];
        for (size_t t = 0; t + 2 < P.ix.size(); t += 3) {
            float x[3], y[3]; for (int s = 0; s < 3; ++s) { const Vtx& q = P.v[P.ix[t+s]]; x[s] = texX(P, q); y[s] = texY(P, q); }
            float area = (x[1]-x[0])*(y[2]-y[0]) - (x[2]-x[0])*(y[1]-y[0]); if (std::fabs(area) < 1e-12f) continue;
            float sg = area > 0 ? 1.f : -1.f;
            int x0 = std::max(0, (int)std::floor(std::min(x[0], std::min(x[1], x[2])))), x1 = std::min(N-1, (int)std::ceil(std::max(x[0], std::max(x[1], x[2]))));
            int y0 = std::max(0, (int)std::floor(std::min(y[0], std::min(y[1], y[2])))), y1 = std::min(N-1, (int)std::ceil(std::max(y[0], std::max(y[1], y[2]))));
            for (int py = y0; py <= y1; ++py) for (int px = x0; px <= x1; ++px) {
                float X = px + .5f, Y = py + .5f; bool in = true;
                for (int s = 0; s < 3 && in; ++s) {
                    // the edge in a fixed order of its two end points, so both triangles on it compute the very same number
                    int a = s, b = (s+1)%3; bool fwd = x[a] < x[b] || (x[a] == x[b] && y[a] < y[b]); int p0 = fwd ? a : b, p1 = fwd ? b : a;
                    float e = (x[p1]-x[p0])*(Y-y[p0]) - (y[p1]-y[p0])*(X-x[p0]); float m = sg * (fwd ? 1.f : -1.f); float v = m * e;
                    in = v > 0 || (v == 0 && m > 0);
                }
                if (in) { uint8_t& o = c[(size_t)py*N + px]; if (o < 255) ++o; }
            }
        }
    });
    return c;
}

// Texels per metre of one triangle in its two principal directions.
static void triStretch(const Piece& P, const Vtx& A, const Vtx& B, const Vtx& C, float& s1, float& s2, float& area3) {
    Vec3 e1 = B.p - A.p, e2 = C.p - A.p; Vec3 n = cross(e1, e2); area3 = .5f * length(n); s1 = s2 = 0;
    float l1 = length(e1); if (area3 < 1e-12f || l1 < 1e-9f) return;
    Vec3 u = e1 * (1/l1), v = normalizeSafe(cross(normalizeSafe(n, Vec3(0,1,0)), u), Vec3(0,0,1));
    float q1x = l1, q2x = dot(e2, u), q2y = dot(e2, v);                  // triangle in its own plane, metres
    float t1x = texX(P,B)-texX(P,A), t1y = texY(P,B)-texY(P,A), t2x = texX(P,C)-texX(P,A), t2y = texY(P,C)-texY(P,A);
    float det = q1x*q2y; if (std::fabs(det) < 1e-14f) return;
    // J = [t1 t2] * inverse([q1 q2]); q1 = (q1x, 0), q2 = (q2x, q2y)
    float a = t1x/q1x, c = t1y/q1x, b = (t2x - a*q2x)/q2y, d = (t2y - c*q2x)/q2y;
    float S = a*a + b*b + c*c + d*d, D = std::fabs(a*d - b*c), disc = std::sqrt(std::max(0.f, S*S - 4*D*D));
    s1 = std::sqrt(std::max(0.f, (S + disc) * .5f)); s2 = std::sqrt(std::max(0.f, (S - disc) * .5f));
}

// ---------------------------------------------------------------- unwrap ---
// overlap: FAIL over 0.5% of covered texels (a visible doubled pattern), warn
// over 0.01% (a few texels where folds touch). blurry: area that gets under half
// the atlas's texels per metre in some direction, FAIL over 5% of the area, warn
// over 1%. squeezed: texels twice as long one way as the other but nowhere under
// half (a loft's narrow end; the projection charts of field shapes reach 1.7x by
// design): paint in 3D does not mind, lettering laid on the unwrap does, warn
// over 5%. dense: over twice the texels per metre, memory wasted, never fails.
// gap: the packer leaves 5 texels round every piece; under 4 texels between two
// pieces the first mip already mixes them (FAIL), under 8 the second does (warn).
void checkUnwrap(Report& r, int atlases, const std::vector<std::vector<uint8_t>>& cover, const std::vector<int>& shippedSize) {
    for (int k = 0; k < atlases; ++k) {
        const Atlas& A = AT[k]; size_t covered = 0, over = 0; for (uint8_t c : cover[k]) { covered += c >= 1; over += c >= 2; }
        double total = 0, bad = 0, squeezed = 0, dense = 0; size_t collapsed = 0; float dmin = 1e9f, dmax = 0; std::vector<const Piece*> pcs;
        for (const Piece& P : PCS) { if (P.atlas != k || P.inst >= 0) continue; pcs.push_back(&P); dmin = std::min(dmin, P.dens); dmax = std::max(dmax, P.dens);
            float target = A.ppm * P.dens;
            for (size_t t = 0; t + 2 < P.ix.size(); t += 3) { float s1, s2, a3; triStretch(P, P.v[P.ix[t]], P.v[P.ix[t+1]], P.v[P.ix[t+2]], s1, s2, a3); if (a3 < 1e-12f) continue;
                total += a3; if (s2 <= 1e-6f) { ++collapsed; bad += a3; continue; }
                if (s2/target < .5f) bad += a3; else if (s1/s2 > 2) squeezed += a3; else if (s1/target > 2) dense += a3; } }
        int gap = 1 << 20;
        for (size_t i = 0; i < pcs.size(); ++i) for (size_t j = i+1; j < pcs.size(); ++j) { const Piece &a = *pcs[i], &b = *pcs[j];
            int dx = std::max(a.px, b.px) - std::min(a.px + a.pw, b.px + b.pw), dy = std::max(a.py, b.py) - std::min(a.py + a.ph, b.py + b.ph);
            gap = std::min(gap, std::max(0, std::max(dx, dy))); }
        if (pcs.size() < 2) gap = 99;
        double ovp = covered ? 100.0 * over / covered : 0, stp = total > 0 ? 100.0 * bad / total : 0, dnp = total > 0 ? 100.0 * dense / total : 0, sqp = total > 0 ? 100.0 * squeezed / total : 0;
        int lv = (ovp > .5 || stp > 5 || gap < 4) ? kFail : (ovp > .01 || stp > 1 || sqp > 5 || gap < 8) ? kWarn : kOk;
        char nm[16]; snprintf(nm, sizeof nm, k ? "unwrap %d" : "unwrap", k);
        r.add(nm, lv, "atlas %d at %d px (ships %d): %.0f texels/m, fill %.0f%%, overlap %.3f%%, blurry %.2f%% of area (%zu collapsed tris), squeezed %.1f%%, dense %.1f%%, density x%.2f..%.2f by design, gap %d px",
              k, A.N, k < (int)shippedSize.size() ? shippedSize[k] : A.N, A.ppm, A.fill*100, ovp, stp, collapsed, sqp, dnp, dmin, dmax, gap);
    }
}

// ---------------------------------------------------------------- colour ---
// Albedo of real non-metals lies between about 0.02 (coal, tyre rubber) and
// 0.85 (fresh snow) in linear luminance; a metal's colour is its reflectance,
// 0.3 and up. A metalness between 0.2 and 0.8 is a material that is neither.
// These are warnings: a painted sign may want a value outside, but should mean it.
static float lin(float c) { return c <= .04045f ? c/12.92f : std::pow((c+.055f)/1.055f, 2.4f); }
void checkColour(Report& r, int atlases, const std::vector<std::vector<uint8_t>>& cover) {
    for (int k = 0; k < atlases; ++k) {
        const Atlas& A = AT[k]; size_t n = 0, dark = 0, bright = 0, mn = 0, dmet = 0, half = 0;
        for (size_t i = 0; i < A.c.size(); ++i) { if (!cover[k][i]) continue; ++n;
            float L = .2126f*lin(A.c[i].x) + .7152f*lin(A.c[i].y) + .0722f*lin(A.c[i].z), m = A.m[i];
            if (m > .2f && m < .8f) ++half;
            if (m >= .5f) { ++mn; if (L < .30f) ++dmet; } else { if (L < .02f) ++dark; if (L > .85f) ++bright; } }
        auto pc = [&](size_t a) { return n ? 100.0 * a / n : 0.0; };
        int lv = (pc(dark) > 5 || pc(bright) > 1 || pc(dmet) > 5 || pc(half) > 5) ? kWarn : kOk;
        char nm[16]; snprintf(nm, sizeof nm, k ? "colour %d" : "colour", k);
        r.add(nm, lv, "too dark %.1f%%, too bright %.1f%%, metal %.1f%% of which dark %.1f%%, metalness 0.2..0.8 %.1f%%", pc(dark), pc(bright), pc(mn), mn ? 100.0*dmet/mn : 0.0, pc(half));
    }
}

// ------------------------------------------------------------------ skin ---
// FAIL: a weight on a bone the skeleton does not have, a negative weight, or
// weights summing more than 1% away from one (the mesh writer rescales to 255,
// but a sum that far off means the weight function is wrong).
void checkSkin(Report& r, int bones, const bool rigid[kMaxAtlases], int atlases) {
    if (bones <= 0) { r.add("skin", kNA, "nothing is skinned"); return; }
    size_t nv = 0, badBone = 0, neg = 0; float worst = 0;
    for (const Piece& P : PCS) { if (P.atlas >= atlases || rigid[P.atlas]) continue;
        for (const Vtx& q : P.v) { ++nv; float s = 0; for (int i = 0; i < 4; ++i) { s += q.w.w[i]; if (q.w.w[i] < 0) ++neg; if (q.w.w[i] > 0 && (q.w.b[i] < 0 || q.w.b[i] >= bones)) ++badBone; } worst = std::max(worst, std::fabs(s - 1)); } }
    r.add("skin", (badBone || neg || worst > .01f) ? kFail : kOk, "%zu skinned vertices on %d bones: unknown bones %zu, negative weights %zu, worst sum off by %.4f", nv, bones, badBone, neg, worst);
}

// ----------------------------------------------------------------- seams ---
// Where the unwrap is cut but the surface goes on smoothly (faces within 35
// degrees), the colour on both sides of the cut should match. At four points
// along every such edge the colour 1 texel in on each side is compared, and the
// difference is taken against the texture's own: the colour 1 and 3 texels in
// on the same side, the same distance apart. Fine grain (wood rings, fibres)
// differs from texel to texel anyway; only what the cut adds on top is a seam.
// warn when more than 5% of the seam length jumps by more than 20 of 255 above that.
void checkSeams(Report& r, int atlases) {
    Weld W; double len = 0, jumpLen = 0, crossSum = 0, baseSum = 0; size_t edges = 0, samples = 0; float worst = 0; Vec3 worstAt(0,0,0);
    // bilinear colour `k` texels in from the edge (wa,wb) of triangle T, at t along it
    auto sample = [&](const Piece& P, const WTri& T, int wa, int wb, float t, float k) {
        int sa = 0, sb = 0, sc = 0; for (int s = 0; s < 3; ++s) { if (T.w[s] == wa) sa = s; else if (T.w[s] == wb) sb = s; else sc = s; }
        const Vtx &A = P.v[T.v[sa]], &B = P.v[T.v[sb]], &C = P.v[T.v[sc]];
        float ax = texX(P,A), ay = texY(P,A), bx = texX(P,B), by = texY(P,B), cx = texX(P,C), cy = texY(P,C);
        float x = ax + (bx-ax)*t, y = ay + (by-ay)*t, ex = bx-ax, ey = by-ay, nx = -ey, ny = ex, nl = std::sqrt(nx*nx + ny*ny); if (nl < 1e-6f) return Vec3(-1,-1,-1);
        nx /= nl; ny /= nl; if ((cx-x)*nx + (cy-y)*ny < 0) { nx = -nx; ny = -ny; }
        const Atlas& At = AT[P.atlas]; float fx = x + nx*k - .5f, fy = y + ny*k - .5f; int X = (int)std::floor(fx), Y = (int)std::floor(fy); float u = fx - X, v = fy - Y;
        auto at = [&](int i, int j) { i = std::min(At.N-1, std::max(0, i)); j = std::min(At.N-1, std::max(0, j)); return At.c[(size_t)j*At.N + i]; };
        return (at(X,Y)*(1-u) + at(X+1,Y)*u)*(1-v) + (at(X,Y+1)*(1-u) + at(X+1,Y+1)*u)*v;
    };
    auto diff = [](const Vec3& a, const Vec3& b) { return std::max(std::fabs(a.x-b.x), std::max(std::fabs(a.y-b.y), std::fabs(a.z-b.z))) * 255; };
    for (size_t i = 0; i < W.edges.size();) { size_t j = i; while (j < W.edges.size() && W.edges[j].a == W.edges[i].a && W.edges[j].b == W.edges[i].b) ++j;
        if (j - i == 2) { const WTri &T1 = W.tris[W.edges[i].tri], &T2 = W.tris[W.edges[i+1].tri]; const Piece &P1 = PCS[T1.piece], &P2 = PCS[T2.piece];
            int a = W.edges[i].a, b = W.edges[i].b;
            auto local = [&](const WTri& T, int w) { for (int s = 0; s < 3; ++s) if (T.w[s] == w) return T.v[s]; return T.v[0]; };
            bool cut = &P1 != &P2;
            if (!cut) { const Vtx &a1 = P1.v[local(T1,a)], &a2 = P2.v[local(T2,a)], &b1 = P1.v[local(T1,b)], &b2 = P2.v[local(T2,b)];
                cut = std::fabs(texX(P1,a1)-texX(P2,a2)) + std::fabs(texY(P1,a1)-texY(P2,a2)) + std::fabs(texX(P1,b1)-texX(P2,b2)) + std::fabs(texY(P1,b1)-texY(P2,b2)) > .02f; }
            if (cut && P1.atlas == P2.atlas && P1.atlas < atlases && dot(W.faceN(W.edges[i].tri), W.faceN(W.edges[i+1].tri)) > .82f) {
                float d = 0; int ns = 0;
                for (float t : {.2f, .4f, .6f, .8f}) { Vec3 c1 = sample(P1, T1, a, b, t, 1), c2 = sample(P2, T2, a, b, t, 1), c1b = sample(P1, T1, a, b, t, 3), c2b = sample(P2, T2, a, b, t, 3);
                    if (c1.x < 0 || c2.x < 0) continue; float cr = diff(c1, c2), base = .5f*(diff(c1, c1b) + diff(c2, c2b));
                    crossSum += cr; baseSum += base; ++samples; d += std::max(0.f, cr - base); ++ns; }
                if (ns) { d /= ns; float L = length(W.p[a] - W.p[b]); len += L; ++edges; if (d > worst) { worst = d; worstAt = (W.p[a] + W.p[b]) * .5f; } if (d > 20) jumpLen += L; }
            } }
        i = j; }
    if (!edges) { r.add("seams", kOk, "no unwrap seams on smooth surface"); return; }
    double pc = 100.0 * jumpLen / len;
    r.add("seams", pc > 5 ? kWarn : kOk, "%zu seam edges, %.2f m: across a seam %.1f/255 against %.1f within the texture; %.1f%% of the length jumps 20/255 more, worst %.0f at (%.3f %.3f %.3f)",
          edges, len, crossSum/std::max<size_t>(1,samples), baseSum/std::max<size_t>(1,samples), pc, worst, worstAt.x, worstAt.y, worstAt.z);
}

// ------------------------------------------------------------------- lod ---
static void fillTri(std::vector<uint8_t>& m, int W, int H, float x0, float y0, float x1, float y1, float x2, float y2) {
    float area = (x1-x0)*(y2-y0) - (x2-x0)*(y1-y0); if (std::fabs(area) < 1e-9f) return;
    int ix0 = std::max(0, (int)std::floor(std::min(x0, std::min(x1, x2)))), ix1 = std::min(W-1, (int)std::ceil(std::max(x0, std::max(x1, x2))));
    int iy0 = std::max(0, (int)std::floor(std::min(y0, std::min(y1, y2)))), iy1 = std::min(H-1, (int)std::ceil(std::max(y0, std::max(y1, y2))));
    for (int y = iy0; y <= iy1; ++y) for (int x = ix0; x <= ix1; ++x) { float X = x+.5f, Y = y+.5f;
        float b1 = ((X-x0)*(y2-y0) - (x2-x0)*(Y-y0)) / area, b2 = ((x1-x0)*(Y-y0) - (X-x0)*(y1-y0)) / area;
        if (b1 >= 0 && b2 >= 0 && b1 + b2 <= 1) m[(size_t)y*W + x] = 1; }
}
// Each level against level 0, from eight sides (every 45 degrees, 15 degrees up),
// drawn at the size the thing has on a 1080 pixel high screen with the game's
// lens at the distance the level takes over. A pixel counts as different when
// the other level has nothing within a pixel of it. FAIL over 5% of the
// silhouette's pixels (the outline visibly jumps when the level switches), warn over 2%.
void checkLods(Report& r, const std::vector<Soup>& L, const float dist[3], float fovY) {
    if (L.size() < 2) { r.add("lod", kNA, "one level only"); return; }
    std::string txt; int lv = kOk;
    for (size_t k = 1; k < L.size(); ++k) { if (dist[k] <= 0) continue;
        float ppm = 1080.f / (2 * dist[k] * std::tan(fovY * .5f)); float worst = 0; int worstPx = 0, silPx = 0;
        for (int d = 0; d < 8; ++d) { float yaw = d * kPi / 4, pitch = .26f;
            Vec3 fw(-std::sin(yaw)*std::cos(pitch), -std::sin(pitch), -std::cos(yaw)*std::cos(pitch)), rg = normalizeSafe(cross(Vec3(0,1,0), fw), Vec3(1,0,0)), up = cross(fw, rg);
            float lx = 1e9f, hx = -1e9f, ly = 1e9f, hy = -1e9f; for (const Vec3& p : L[0].p) { float x = dot(p, rg), y = dot(p, up); lx = std::min(lx, x); hx = std::max(hx, x); ly = std::min(ly, y); hy = std::max(hy, y); }
            int W = std::min(4096, (int)std::ceil((hx-lx)*ppm) + 3), H = std::min(4096, (int)std::ceil((hy-ly)*ppm) + 3); if (W < 2 || H < 2) continue;
            auto draw = [&](const Soup& s) { std::vector<uint8_t> m((size_t)W*H, 0);
                for (size_t t = 0; t + 2 < s.ix.size(); t += 3) { float x[3], y[3]; for (int q = 0; q < 3; ++q) { const Vec3& p = s.p[s.ix[t+q]]; x[q] = (dot(p, rg) - lx) * ppm + 1; y[q] = (hy - dot(p, up)) * ppm + 1; }
                    fillTri(m, W, H, x[0], y[0], x[1], y[1], x[2], y[2]); }
                return m; };
            std::vector<uint8_t> a = draw(L[0]), b = draw(L[k]); int x = 0, u = 0, s0 = 0;
            // a pixel counts only if the other level has nothing within one pixel of it: a straight
            // edge that moves a fraction of a pixel flips a whole row, and that is no jump
            auto near = [&](const std::vector<uint8_t>& m, int px, int py) { for (int j = std::max(0, py-1); j <= std::min(H-1, py+1); ++j) for (int i = std::max(0, px-1); i <= std::min(W-1, px+1); ++i) if (m[(size_t)j*W + i]) return true; return false; };
            for (int py = 0; py < H; ++py) for (int px = 0; px < W; ++px) { size_t i = (size_t)py*W + px; u += a[i] | b[i]; s0 += a[i]; if (a[i] != b[i] && !near(a[i] ? b : a, px, py)) ++x; }
            if (getenv("FORGE_DEBUG_LOD")) { Image im(W, H, 3, 0); for (size_t i = 0; i < a.size(); ++i) { im.px[i*3] = a[i] ? 200 : 0; im.px[i*3+1] = b[i] ? 200 : 0; im.px[i*3+2] = 40; } char f[64]; snprintf(f, sizeof f, "lod%zu_dir%d.png", k, d); writePng(f, im); }
            float f = u ? (float)x / u : 0; if (f >= worst) { worst = f; worstPx = x; silPx = s0; } }
        if (worst > .05f) lv = kFail; else if (worst > .02f && lv < kWarn) lv = kWarn;
        char b[160]; snprintf(b, sizeof b, "%slevel %zu (%zu tris) from %.0f m: %.1f%% of the silhouette changes by more than a pixel (%d of %d px)", txt.empty() ? "" : "; ", k, L[k].tris(), dist[k], worst*100, worstPx, silPx); txt += b; }
    r.add("lod", lv, "%s", txt.c_str());
}

// ---------------------------------------------------------------- budget ---
void checkBudget(Report& r, const Budget& b, const size_t tris[3], int levels, double texBytes) {
    bool any = b.texMB > 0; for (int i = 0; i < 3; ++i) any |= b.tris[i] > 0;
    if (!any) { r.add("budget", kNA, "no budget set: they stay parameters until the open world's numbers are fixed"); return; }
    std::string t; int lv = kOk; char s[96];
    for (int i = 0; i < levels && i < 3; ++i) if (b.tris[i] > 0) { bool over = tris[i] > (size_t)b.tris[i]; if (over) lv = kFail; snprintf(s, sizeof s, "%slevel %d %zu of %d tris%s", t.empty() ? "" : ", ", i, tris[i], b.tris[i], over ? " OVER" : ""); t += s; }
    if (b.texMB > 0) { double mb = texBytes / 1048576.0; bool over = mb > b.texMB; if (over) lv = kFail; snprintf(s, sizeof s, "%stextures %.1f of %.1f MB%s", t.empty() ? "" : ", ", mb, b.texMB, over ? " OVER" : ""); t += s; }
    r.add("budget", lv, "%s", t.c_str());
}

// ----------------------------------------------------------------- tiles ---
Image wireImage(const Soup& s, const ViewShot& v, int w, int h) {
    int W = w*2, H = h*2; Image im(W, H, 3, 0); std::vector<float> zb((size_t)W*H, 1e30f);
    for (size_t i = 0; i < im.px.size(); i += 3) { im.px[i] = 226; im.px[i+1] = 228; im.px[i+2] = 232; }
    Vec3 foc(v.fx, v.fy, v.fz), dir(std::sin(v.yaw)*std::cos(v.pitch), std::sin(v.pitch), std::cos(v.yaw)*std::cos(v.pitch)), eye = foc + dir*v.dist;
    Vec3 fw = normalizeSafe(foc - eye, Vec3(0,0,1)), rg = normalizeSafe(cross(Vec3(0,1,0), fw), Vec3(1,0,0)), up = cross(fw, rg), ld = normalizeSafe(rg*-.45f + up*.8f - fw*.4f, Vec3(0,1,0));
    float th = std::tan(v.fov * .5f * DEG2RAD), asp = (float)W / H, nearZ = .02f;
    std::vector<float> sx(s.p.size()), sy(s.p.size()), sz(s.p.size());
    for (size_t i = 0; i < s.p.size(); ++i) { Vec3 q = s.p[i] - eye; float z = dot(q, fw); sz[i] = z; if (z < nearZ) continue; sx[i] = (dot(q, rg) / (z*th*asp) * .5f + .5f) * W; sy[i] = (.5f - dot(q, up) / (z*th) * .5f) * H; }
    for (size_t t = 0; t + 2 < s.ix.size(); t += 3) {
        uint32_t i0 = s.ix[t], i1 = s.ix[t+1], i2 = s.ix[t+2]; if (sz[i0] < nearZ || sz[i1] < nearZ || sz[i2] < nearZ) continue;
        float x0 = sx[i0], y0 = sy[i0], x1 = sx[i1], y1 = sy[i1], x2 = sx[i2], y2 = sy[i2]; float area = (x1-x0)*(y2-y0) - (x2-x0)*(y1-y0); if (std::fabs(area) < 1e-6f) continue;
        Vec3 n = normalizeSafe(cross(s.p[i1]-s.p[i0], s.p[i2]-s.p[i0]), Vec3(0,1,0)); if (dot(n, eye - s.p[i0]) < 0) n = n * -1.f;
        float sh = .42f + .55f * std::max(0.f, dot(n, ld)); uint8_t g = (uint8_t)clampf(196*sh, 0, 255), gb = (uint8_t)clampf(204*sh, 0, 255);
        int ix0 = std::max(0, (int)std::floor(std::min(x0, std::min(x1, x2)))), ix1 = std::min(W-1, (int)std::ceil(std::max(x0, std::max(x1, x2))));
        int iy0 = std::max(0, (int)std::floor(std::min(y0, std::min(y1, y2)))), iy1 = std::min(H-1, (int)std::ceil(std::max(y0, std::max(y1, y2))));
        float iz0 = 1/sz[i0], iz1 = 1/sz[i1], iz2 = 1/sz[i2];
        for (int y = iy0; y <= iy1; ++y) for (int x = ix0; x <= ix1; ++x) { float X = x+.5f, Y = y+.5f;
            float b1 = ((X-x0)*(y2-y0) - (x2-x0)*(Y-y0)) / area, b2 = ((x1-x0)*(Y-y0) - (X-x0)*(y1-y0)) / area, b0 = 1-b1-b2; if (b0 < 0 || b1 < 0 || b2 < 0) continue;
            float z = 1 / (b0*iz0 + b1*iz1 + b2*iz2); size_t o = (size_t)y*W + x; if (z >= zb[o]) continue; zb[o] = z; im.px[o*3] = g; im.px[o*3+1] = g; im.px[o*3+2] = gb; }
    }
    for (size_t t = 0; t + 2 < s.ix.size(); t += 3) for (int e = 0; e < 3; ++e) {
        uint32_t a = s.ix[t+e], b = s.ix[t+(e+1)%3]; if (sz[a] < nearZ || sz[b] < nearZ) continue;
        float dx = sx[b]-sx[a], dy = sy[b]-sy[a]; int n = std::max(1, (int)std::ceil(std::max(std::fabs(dx), std::fabs(dy)))); if (n > 4*W) continue;
        for (int i = 0; i <= n; ++i) { float f = (float)i/n; int x = (int)(sx[a] + dx*f), y = (int)(sy[a] + dy*f); if (x < 0 || y < 0 || x >= W || y >= H) continue;
            float z = 1 / ((1-f)/sz[a] + f/sz[b]); size_t o = (size_t)y*W + x; if (z > zb[o]*1.004f + 1e-4f) continue; im.px[o*3] = 38; im.px[o*3+1] = 48; im.px[o*3+2] = 70; }
    }
    return resized(im, w, h);
}

Image unwrapImage(int atlas, int size, const std::vector<uint8_t>& cover) {
    const Atlas& A = AT[atlas]; int N = A.N; Image full(N, N, 3, 0); for (size_t i = 0; i < full.px.size(); i += 3) { full.px[i] = 30; full.px[i+1] = 32; full.px[i+2] = 37; }
    std::vector<int> ids; for (size_t i = 0; i < PCS.size(); ++i) if (PCS[i].atlas == atlas && PCS[i].inst < 0) ids.push_back((int)i);
    forge::parallelFor((int)ids.size(), [&](int k) { const Piece& P = PCS[ids[k]]; float target = A.ppm * P.dens;
        for (size_t t = 0; t + 2 < P.ix.size(); t += 3) { const Vtx &a = P.v[P.ix[t]], &b = P.v[P.ix[t+1]], &c = P.v[P.ix[t+2]]; float s1, s2, a3; triStretch(P, a, b, c, s1, s2, a3);
            float dev = s2 > 1e-6f ? std::max(std::max(s1/target, target/s2), s1/s2) : 9.f; uint8_t col[3];
            if (s2 > 1e-6f && s1/target < .8f && s1/s2 < 1.5f) { col[0] = 70; col[1] = 110; col[2] = 215; }
            else if (s2 >= .5f*target && s1/s2 <= 2 && s1 > 1.5f*target) { col[0] = 150; col[1] = 95; col[2] = 205; }     // more texels than needed: memory, not quality
            else { float f = saturate((dev - 1) / 1.f); Vec3 g(60,170,80), y(225,200,60), rr(225,60,50); Vec3 q = f < .5f ? lerp(g, y, f*2) : lerp(y, rr, f*2-1); col[0] = (uint8_t)q.x; col[1] = (uint8_t)q.y; col[2] = (uint8_t)q.z; }
            float x0 = texX(P,a), y0 = texY(P,a), x1 = texX(P,b), y1 = texY(P,b), x2 = texX(P,c), y2 = texY(P,c); float area = (x1-x0)*(y2-y0) - (x2-x0)*(y1-y0); if (std::fabs(area) < 1e-9f) continue;
            int ix0 = std::max(0, (int)std::floor(std::min(x0, std::min(x1, x2)))), ix1 = std::min(N-1, (int)std::ceil(std::max(x0, std::max(x1, x2))));
            int iy0 = std::max(0, (int)std::floor(std::min(y0, std::min(y1, y2)))), iy1 = std::min(N-1, (int)std::ceil(std::max(y0, std::max(y1, y2))));
            for (int y = iy0; y <= iy1; ++y) for (int x = ix0; x <= ix1; ++x) { float X = x+.5f, Y = y+.5f;
                float b1 = ((X-x0)*(y2-y0) - (x2-x0)*(Y-y0)) / area, b2 = ((x1-x0)*(Y-y0) - (X-x0)*(y1-y0)) / area; if (b1 < -.02f || b2 < -.02f || b1 + b2 > 1.02f) continue;
                uint8_t* o = full.at(x, y); o[0] = col[0]; o[1] = col[1]; o[2] = col[2]; } } });
    for (size_t i = 0; i < cover.size(); ++i) if (cover[i] >= 2) { full.px[i*3] = 235; full.px[i*3+1] = 40; full.px[i*3+2] = 235; }
    Image o = resized(full, size, size); float sc = (float)size / N; const uint8_t edge[3] = {120,124,134};
    for (int id : ids) { const Piece& P = PCS[id]; int x0 = (int)(P.px*sc), y0 = (int)(P.py*sc), x1 = (int)((P.px+P.pw)*sc), y1 = (int)((P.py+P.ph)*sc);
        for (int x = x0; x <= x1 && x < size; ++x) for (int y : {y0, y1}) if (y < size) memcpy(o.at(x, y), edge, 3);
        for (int y = y0; y <= y1 && y < size; ++y) for (int x : {x0, x1}) if (x < size) memcpy(o.at(x, y), edge, 3); }
    return o;
}

Image mapsImage(int atlas, int w, int h, const std::vector<uint8_t>& cover) {
    const Atlas& A = AT[atlas]; int N = A.N; Image o(w, h, 3, 24); int cw = w/2, chh = h/3, side = std::max(8, std::min(cw, chh) - 16);
    const char* names[6] = {"COLOUR", "NORMAL", "ROUGHNESS", "METAL", "OCCLUSION", "COVERAGE"}; const uint8_t white[3] = {210,210,210};
    for (int m = 0; m < 6; ++m) { int ox = (m%2)*cw + (cw-side)/2, oy = (m/2)*chh + 12;
        forge::parallelFor(side, [&](int y) { for (int x = 0; x < side; ++x) {
            int sx0 = x*N/side, sx1 = std::max(sx0+1, (x+1)*N/side), sy0 = y*N/side, sy1 = std::max(sy0+1, (y+1)*N/side); float acc[3] = {0,0,0}; int n = 0;
            for (int j = sy0; j < sy1; ++j) for (int i = sx0; i < sx1; ++i) { size_t q = (size_t)j*N + i; float c[3];
                switch (m) { case 0: c[0] = A.c[q].x; c[1] = A.c[q].y; c[2] = A.c[q].z; break;
                    case 1: c[0] = A.nx[q]*.5f+.5f; c[1] = A.ny[q]*.5f+.5f; c[2] = std::sqrt(saturate(1 - A.nx[q]*A.nx[q] - A.ny[q]*A.ny[q]))*.5f+.5f; break;
                    case 2: c[0] = c[1] = c[2] = A.r[q]; break; case 3: c[0] = c[1] = c[2] = A.m[q]; break; case 4: c[0] = c[1] = c[2] = A.ao[q]; break;
                    default: if (cover[q] >= 2) { c[0] = .92f; c[1] = .15f; c[2] = .92f; } else if (cover[q]) { c[0] = c[1] = c[2] = .85f; } else { c[0] = .12f; c[1] = .12f; c[2] = .14f; } }
                if (m < 5 && !cover[q]) { c[0] *= .22f; c[1] *= .22f; c[2] *= .22f; }      // the bake fills empty texels from their neighbours; dimmed so the pieces show
                acc[0] += c[0]; acc[1] += c[1]; acc[2] += c[2]; ++n; }
            uint8_t* d = o.at(ox + x, oy + y); for (int c = 0; c < 3; ++c) d[c] = (uint8_t)clampf(acc[c]/n*255 + .5f, 0, 255); } });
        label(o, names[m], ox, oy - 10, 1, white); }
    return o;
}
