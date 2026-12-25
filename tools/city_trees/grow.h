// grow.h - the plants themselves: skeletons by space colonisation over a hand
// laid scaffold, radii by the pipe model, lofted bark, leaf cards with bent
// normals and a sky visibility baked through the crown's own leaf density.
#pragma once
#include "bark.h"
#include "leaf.h"

// ------------------------------------------------------------------ output --
#pragma pack(push, 1)
struct GV { float pos[3]; int8_t nrm[4]; int8_t tan[4]; float uv[2]; uint8_t a[4]; uint8_t b[4]; };
#pragma pack(pop)
static_assert(sizeof(GV) == 36, "vertex");
struct Part { std::vector<GV> v; std::vector<uint32_t> i; };
enum { gPlane = 0, gElm, gLocust, gGinkgo, gHedge, gBush, gTuft, gFlower, gBeach, gReed, gGroups };
struct MeshB { std::string name; int group = 0; float height = 1, radius = 1, trunk = 0; Part bark[3], leaf[3]; };

static int8_t s8(float x) { return (int8_t)clampf(x * 127 + (x < 0 ? -.5f : .5f), -127, 127); }
// What every vertex of one card or tube shares.
struct VA { int slice = 0; float sway = 0, phase = 0, flutter = 0, rnd = 0, hue = .5f, stat = 0, crown = 1; };
static GV mk(const Vec3& p, const Vec3& n, const Vec3& t, float tw, float u, float v, float ao, const VA& a) {
    GV g; g.pos[0] = p.x; g.pos[1] = p.y; g.pos[2] = p.z; Vec3 nn = normalizeSafe(n, Vec3(0, 1, 0)), tt = normalizeSafe(t, Vec3(1, 0, 0));
    g.nrm[0] = s8(nn.x); g.nrm[1] = s8(nn.y); g.nrm[2] = s8(nn.z); g.nrm[3] = s8(saturate(ao)); g.tan[0] = s8(tt.x); g.tan[1] = s8(tt.y); g.tan[2] = s8(tt.z); g.tan[3] = tw < 0 ? -127 : 127; g.uv[0] = u; g.uv[1] = v;
    g.a[0] = (uint8_t)a.slice; g.a[1] = u8(saturate(a.sway)); g.a[2] = u8(fr(a.phase)); g.a[3] = u8(saturate(a.flutter)); g.b[0] = u8(fr(a.rnd)); g.b[1] = u8(saturate(a.hue)); g.b[2] = u8(a.stat); g.b[3] = u8(saturate(a.crown)); return g;
}
static Vec3 perp(const Vec3& d) { return normalize(std::fabs(d.y) < .9f ? cross(d, Vec3(0, 1, 0)) : cross(d, Vec3(1, 0, 0))); }
// geometric cross(e1,e2) points out of the solid: emit a,b,d / a,d,c and flip when the normal disagrees
static void tri(Part& P, uint32_t a, uint32_t b, uint32_t c) {
    auto pv = [&](uint32_t k) { return Vec3(P.v[k].pos[0], P.v[k].pos[1], P.v[k].pos[2]); }; auto nv = [&](uint32_t k) { return Vec3(P.v[k].nrm[0], P.v[k].nrm[1], P.v[k].nrm[2]); };
    Vec3 g = cross(pv(b) - pv(a), pv(c) - pv(a)); if (lengthSq(g) < 1e-16f) return; if (dot(g, nv(a) + nv(b) + nv(c)) < 0) std::swap(b, c); P.i.push_back(a); P.i.push_back(b); P.i.push_back(c);
}

// --------------------------------------------------------------- skeleton ---
struct Node { Vec3 p, d; int par = -1; float r = 0, tip = 0, root = 0; int limb = 0; bool scaf = false; std::vector<int> kid; };
struct Species {
    int group; const char* name; float H, trunkR; int barkSlice, leafSlice; float clear;
    std::function<float(const Vec3&, float)> env;        // >0 inside, value = how deep (0..1)
    Vec3 boxLo, boxHi; int attract; float step, infl, kill; Vec3 tropism; float gnarl;
    float cardLen, cardAspect; float perTip, perSide; float upBias, rndBias, droop; float leafR; float shell;
    std::function<void(std::vector<Node>&, Rng&, const Species&)> scaffold;
};
static int addNode(std::vector<Node>& N, int par, const Vec3& p, int limb, bool scaf) { Node n; n.p = p; n.par = par; n.limb = limb; n.scaf = scaf; n.d = par >= 0 ? normalizeSafe(p - N[par].p, Vec3(0, 1, 0)) : Vec3(0, 1, 0); if (par >= 0) n.root = N[par].root + length(p - N[par].p); N.push_back(n); int id = (int)N.size() - 1; if (par >= 0) N[par].kid.push_back(id); return id; }
static int shootFrom(std::vector<Node>& N, Rng& g, int from, Vec3 dir, float len, float step, Vec3 pull, float gn, int limb) {
    int cur = from; float s = 0; Vec3 w(g.r(0, 99), g.r(0, 99), g.r(0, 99));
    while (s < len) { dir = normalize(dir + pull * step + Vec3(noise3(w + Vec3(s * 1.1f, 0, 0)), noise3(w + Vec3(0, s * 1.1f, 7)) * .6f, noise3(w + Vec3(5, 3, s * 1.1f))) * gn); cur = addNode(N, cur, N[cur].p + dir * step, limb, true); s += step; }
    return cur;
}

static std::vector<Node> grow(const Species& S, uint32_t seed) {
    Rng g(seed); std::vector<Node> N; S.scaffold(N, g, S);
    std::vector<Vec3> A; float lump = g.r(0, 50);
    for (int k = 0; k < S.attract * 60 && (int)A.size() < S.attract; ++k) {
        Vec3 p(g.r(S.boxLo.x, S.boxHi.x), g.r(S.boxLo.y, S.boxHi.y), g.r(S.boxLo.z, S.boxHi.z));
        float e = S.env(p, noise3(p * .55f + Vec3(lump, 3, lump * .7f))); if (e <= 0) continue; if (g.f() > mixf(1.f, saturate(1.15f - e), S.shell)) continue; A.push_back(p);
    }
    std::vector<int> near(A.size(), 0); std::vector<float> nd(A.size(), 1e9f); size_t seen = 0; std::vector<uint8_t> dead(A.size(), 0);
    for (int it = 0; it < 120; ++it) {
        for (size_t a = 0; a < A.size(); ++a) { if (dead[a]) continue; for (size_t n = seen; n < N.size(); ++n) { float d = lengthSq(N[n].p - A[a]); if (d < nd[a]) { nd[a] = d; near[a] = (int)n; } } if (nd[a] < S.kill * S.kill) dead[a] = 1; }
        seen = N.size(); std::vector<Vec3> dir(N.size(), Vec3(0, 0, 0)); std::vector<int> cnt(N.size(), 0);
        for (size_t a = 0; a < A.size(); ++a) { if (dead[a] || nd[a] > S.infl * S.infl) continue; if (N[near[a]].p.y < S.clear * .92f) continue; dir[near[a]] += normalize(A[a] - N[near[a]].p); cnt[near[a]]++; }
        int made = 0; size_t n0 = N.size();
        for (size_t n = 0; n < n0; ++n) {
            if (!cnt[n] || N[n].kid.size() >= 4) continue; Vec3 d = normalizeSafe(dir[n], N[n].d); Vec3 rd = g.dir(); float out = saturate(N[n].root / (S.H * .8f));
            d = normalize(d + N[n].d * .45f + rd * S.gnarl + S.tropism * out); Vec3 p = N[n].p + d * S.step; bool dup = false; for (int k : N[n].kid) if (lengthSq(N[k].p - p) < sqr(S.step * .45f)) dup = true; if (dup) continue;
            addNode(N, (int)n, p, N[n].limb ? N[n].limb : 100 + (int)n, false); ++made;
        }
        if (!made) break;
    }
    // smooth what the colonisation left jagged
    for (int k = 0; k < 2; ++k) { std::vector<Vec3> q(N.size()); for (size_t n = 0; n < N.size(); ++n) { q[n] = N[n].p; if (N[n].scaf || N[n].par < 0 || N[n].kid.empty()) continue; Vec3 m(0, 0, 0); for (int c : N[n].kid) m += N[c].p; m = m * (1.f / N[n].kid.size()); q[n] = N[n].p * .5f + (N[N[n].par].p + m) * .25f; } for (size_t n = 0; n < N.size(); ++n) N[n].p = q[n]; }
    for (size_t n = 1; n < N.size(); ++n) N[n].d = normalizeSafe(N[n].p - N[N[n].par].p, N[n].d);
    for (int n = (int)N.size() - 1; n >= 0; --n) { float t = 0; for (int c : N[n].kid) t = std::max(t, N[c].tip + length(N[c].p - N[n].p)); N[n].tip = t; }
    // pipe model, exponent solved so the trunk comes out at the asked radius
    float lo = 1.4f, hi = 3.6f; const float r0 = .0040f;
    for (int it = 0; it < 24; ++it) { float e = (lo + hi) * .5f; for (int n = (int)N.size() - 1; n >= 0; --n) { double s = 0; for (int c : N[n].kid) s += std::pow((double)N[c].r, (double)e); N[n].r = N[n].kid.empty() ? r0 : (float)std::pow(s, 1.0 / e) + .00012f; } if (N[0].r > S.trunkR) lo = e; else hi = e; }
    return N;
}

// ------------------------------------------------------------- leaf cards ---
struct Card { Vec3 p, d, n; float len, w, sway, phase, rnd, hue, ao, crown; int var; int slice; };
struct Grid { Vec3 lo, sz; int n = 26; std::vector<float> d; float cell;
    void build(const std::vector<Card>& C, float leafArea) { lo = Vec3(1e9f, 1e9f, 1e9f); Vec3 hi = lo * -1; for (const Card& c : C) { lo = minV(lo, c.p); hi = maxV(hi, c.p); } lo = lo - Vec3(.6f, .6f, .6f); hi = hi + Vec3(.6f, .6f, .6f); sz = hi - lo; float m = std::max(sz.x, std::max(sz.y, sz.z)); sz = Vec3(m, m, m); cell = m / n; d.assign(n * n * n, 0); for (const Card& c : C) { Vec3 q = c.p + c.d * (c.len * .5f); int x = (int)((q.x - lo.x) / cell), y = (int)((q.y - lo.y) / cell), z = (int)((q.z - lo.z) / cell); if (x >= 0 && y >= 0 && z >= 0 && x < n && y < n && z < n) d[(z * n + y) * n + x] += c.len * c.w * leafArea / (cell * cell * cell); } }
    float at(const Vec3& p) const { int x = (int)((p.x - lo.x) / cell), y = (int)((p.y - lo.y) / cell), z = (int)((p.z - lo.z) / cell); if (x < 0 || y < 0 || z < 0 || x >= n || y >= n || z >= n) return 0; return d[(z * n + y) * n + x]; }
    float vis(const Vec3& p, const Vec3& dir) const { float s = 0, t = cell * .9f; for (int k = 0; k < 14; ++k) { s += at(p + dir * t) * cell; t += cell; } return std::exp(-.5f * s); }
    float sky(const Vec3& p) const { float s = 0, w = 0; for (int k = 0; k < 24; ++k) { float y = 1 - (k + .5f) / 24 * 1.25f, a = k * 2.399963f, q = std::sqrt(std::max(0.f, 1 - y * y)); float ww = .35f + .65f * saturate(y); s += ww * vis(p, Vec3(q * std::cos(a), y, q * std::sin(a))); w += ww; } return s / w; }
};
static void emitCard(Part& P, const Card& c, int nl, int nw, float bend, float fold, float scale, float bentMix, const Vec3& centre, const Vec3& crownR, float u0, float u1, float v0, float v1) {
    float L = c.len * scale, W = c.w * scale; Vec3 w = normalize(cross(c.d, c.n)), n = normalize(cross(w, c.d)); uint32_t base = (uint32_t)P.v.size();
    Vec3 radial = c.p + c.d * (c.len * .5f) - centre; radial = Vec3(radial.x / crownR.x, radial.y / crownR.y, radial.z / crownR.z); radial = normalizeSafe(radial, Vec3(0, 1, 0));
    VA a; a.slice = c.slice; a.sway = c.sway; a.phase = c.phase; a.rnd = c.rnd; a.hue = c.hue; a.crown = c.crown;
    for (int j = 0; j <= nl; ++j) for (int i = 0; i <= nw; ++i) {
        float t = j / (float)nl, s = i / (float)nw * 2 - 1; float ang = bend * t; Vec3 dd = c.d * std::cos(ang) - n * std::sin(ang), nn = n * std::cos(ang) + c.d * std::sin(ang);
        Vec3 p = c.p + (c.d * (std::fabs(bend) > .01f ? std::sin(ang) / bend : t) - n * (std::fabs(bend) > .01f ? (1 - std::cos(ang)) / bend : 0)) * L + w * (s * W * .5f) - nn * (std::fabs(s) * fold * W * .5f);
        Vec3 cn = normalize(nn + w * (s * fold * .9f)); if (dot(cn, radial) < -.15f) cn = cn * -1.f; Vec3 bn = normalize(cn * (1 - bentMix) + radial * bentMix + Vec3(0, .12f, 0));
        a.flutter = t; float u = mixf(u0, u1, i / (float)nw), v = mixf(v1, v0, t); (void)dd;
        // T along +u is w; B along +v is towards the base (-d)
        float tw = dot(cross(bn, w), c.d * -1.f) < 0 ? -1.f : 1.f; P.v.push_back(mk(p, bn, w, tw, u, v, c.ao, a));
    }
    for (int j = 0; j < nl; ++j) for (int i = 0; i < nw; ++i) { uint32_t q = base + j * (nw + 1) + i, b = q + 1, e = q + nw + 1, f = e + 1; for (uint32_t k : { q, b, f, q, f, e }) P.i.push_back(k); }
}

// --------------------------------------------------------------- the tube ---
struct Ring { Vec3 p; float r, s; int node; };
static void loft(Part& P, const std::vector<Ring>& R, int segs, const VA& base, const std::function<float(float, float, float)>& shape, float ao0, float ao1, float uScale, const std::vector<float>& sway, float vStart = 0) {
    if (R.size() < 2) return; uint32_t b0 = (uint32_t)P.v.size(); Vec3 T = normalize(R[1].p - R[0].p), X = perp(T); float v = vStart; int tiles = std::max(1, (int)(2 * kPi * R[0].r * uScale / kTileU + .5f));
    std::vector<Vec3> Xs(R.size()), Ys(R.size()), Ts(R.size());
    for (size_t k = 0; k < R.size(); ++k) { Vec3 t = normalize(R[std::min(k + 1, R.size() - 1)].p - R[k ? k - 1 : 0].p); X = normalizeSafe(X - t * dot(X, t), perp(t)); Xs[k] = X; Ys[k] = cross(t, X); Ts[k] = t; }
    auto point = [&](size_t k, float u) { float a = 2 * kPi * u; Vec3 o = Xs[k] * std::cos(a) + Ys[k] * std::sin(a); float r = R[k].r * (shape ? shape(u, R[k].s, R[k].r) : 1.f); return R[k].p + o * r; };
    for (size_t k = 0; k < R.size(); ++k) {
        if (k) { float rr = std::max(.5f * (R[k].r + R[k - 1].r), R[0].r * .30f); v -= length(R[k].p - R[k - 1].p) * tiles / (2 * kPi * rr * uScale) * (kTileU / kTileV) * uScale; }
        float tt = k / (float)(R.size() - 1); VA a = base; a.sway = sway.empty() ? base.sway : sway[k];
        for (int i = 0; i <= segs; ++i) {
            float u = i / (float)segs; Vec3 p = point(k, fr(u)); Vec3 o = Xs[k] * std::cos(2 * kPi * u) + Ys[k] * std::sin(2 * kPi * u);
            size_t ka = k ? k - 1 : 0, kb = std::min(k + 1, R.size() - 1); Vec3 du = point(k, fr(u + .5f / segs)) - point(k, fr(u - .5f / segs + 1)), dv = point(kb, fr(u)) - point(ka, fr(u)); Vec3 n = cross(du, dv); if (dot(n, o) < 0) n = n * -1.f; n = normalizeSafe(n, o);
            Vec3 t = normalizeSafe(du - n * dot(du, n), perp(n)); float tw = dot(cross(n, t), dv * -1.f) < 0 ? -1.f : 1.f;
            P.v.push_back(mk(p, n, t, tw, u * tiles, v, mixf(ao0, ao1, tt), a));
        }
    }
    for (size_t k = 0; k + 1 < R.size(); ++k) for (int i = 0; i < segs; ++i) { uint32_t q = b0 + (uint32_t)k * (segs + 1) + i, b = q + 1, e = q + segs + 1, f = e + 1; tri(P, q, b, f); tri(P, q, f, e); }
}
static void boxB(Part& P, const Vec3& c, const Vec3& h, const Quat& q, int slice, float ao) {
    static const Vec3 nn[6] = { Vec3(1,0,0), Vec3(-1,0,0), Vec3(0,1,0), Vec3(0,-1,0), Vec3(0,0,1), Vec3(0,0,-1) }; VA a; a.slice = slice; a.stat = 1;
    for (int f = 0; f < 6; ++f) { Vec3 n = nn[f], u = perp(n), w = cross(n, u); float hu = std::fabs(u.x) * h.x + std::fabs(u.y) * h.y + std::fabs(u.z) * h.z, hw = std::fabs(w.x) * h.x + std::fabs(w.y) * h.y + std::fabs(w.z) * h.z, hn = std::fabs(n.x) * h.x + std::fabs(n.y) * h.y + std::fabs(n.z) * h.z; uint32_t b = (uint32_t)P.v.size(); Vec3 N = rotate(q, n), T = rotate(q, u), W = rotate(q, w); for (int k = 0; k < 4; ++k) { float s = (k & 1) ? 1.f : -1.f, t = (k & 2) ? 1.f : -1.f; float tw = dot(cross(N, T), W) < 0 ? -1.f : 1.f; P.v.push_back(mk(c + rotate(q, n * hn + u * (s * hu) + w * (t * hw)), N, T, tw, s * hu / kTileU + .5f, t * hw / kTileV + .5f, ao, a)); } tri(P, b, b + 1, b + 3); tri(P, b, b + 3, b + 2); }
}
// a low mound of mulch with a ragged rim that sinks into the ground
static void mulch(Part& P, float rad, float top, int rings, int segs, uint32_t seed, float hole = 0) {
    uint32_t b = (uint32_t)P.v.size(); VA a; a.slice = bMulch; a.stat = 1; for (int j = 0; j <= rings; ++j) for (int i = 0; i <= segs; ++i) { float t = j / (float)rings, an = 2 * kPi * (i % segs) / segs; float rr = mixf(hole, rad * (1 + .16f * noise3(Vec3(std::cos(an) * 2.2f, std::sin(an) * 2.2f, seed * 3.1f)) + .07f * noise3(Vec3(std::cos(an) * 7, std::sin(an) * 7, seed * 1.7f))), t); Vec3 p(std::cos(an) * rr, top * (1 - t * t) - .035f * sst(.80f, 1.f, t) + .012f * noise3(Vec3(std::cos(an) * rr * 9, std::sin(an) * rr * 9, seed * 1.f)) * (1 - t), std::sin(an) * rr); Vec3 n = normalize(Vec3(std::cos(an) * top * 1.6f * t / rad, 1, std::sin(an) * top * 1.6f * t / rad)); P.v.push_back(mk(p, n, Vec3(1, 0, 0), dot(cross(n, Vec3(1, 0, 0)), Vec3(0, 0, 1)) < 0 ? -1.f : 1.f, p.x / kTileU, p.z / kTileV, mixf(.55f, 1.f, sst(0, .5f, t)), a)); }
    for (int j = 0; j < rings; ++j) for (int i = 0; i < segs; ++i) { uint32_t q = b + j * (segs + 1) + i, e = q + segs + 1; tri(P, q, q + 1, e + 1); tri(P, q, e + 1, e); }
}
static void cellUV(int cell, float& u0, float& u1, float& v0, float& v1, int grid = 4) { float s = 1.f / grid, pad = .004f; u0 = (cell % grid) * s + pad; u1 = (cell % grid + 1) * s - pad; v0 = (cell / grid) * s + pad; v1 = (cell / grid + 1) * s - pad; }
// single leaves lying about
static void litter(Part& P, Rng& g, int n, float rad, const std::vector<int>& cells, float size, float inner) {
    for (int k = 0; k < n; ++k) { float r = std::sqrt(mixf(sqr(inner / rad), 1.f, g.f())) * rad, a = g.r(0, 2 * kPi); Card c; c.p = Vec3(std::cos(a) * r, .014f + .010f * g.f() + (r < .9f ? .06f * (1 - sqr(r / .95f)) : 0), std::sin(a) * r); float b = g.r(0, 2 * kPi); c.d = normalize(Vec3(std::cos(b), g.r(-.05f, .22f), std::sin(b))); c.n = normalize(Vec3(g.r(-.25f, .25f), 1, g.r(-.25f, .25f))); c.len = size * g.r(.75f, 1.25f); c.w = c.len; c.sway = 0; c.phase = 0; c.rnd = g.f(); c.hue = g.r(.35f, .65f); c.ao = .85f; c.crown = 1; c.slice = sLitter; float u0, u1, v0, v1; cellUV(cells[g.next() % cells.size()], u0, u1, v0, v1); size_t from = P.v.size(); emitCard(P, c, 1, 2, g.r(-.3f, .5f), g.r(-.15f, .35f), 1, .6f, c.p - Vec3(0, 1, 0), Vec3(1, 1, 1), u0, u1, v0, v1); for (size_t q = from; q < P.v.size(); ++q) { P.v[q].b[2] = 255; P.v[q].a[3] = 0; } }
}

// ------------------------------------------------------------------- tree ---
static MeshB buildTree(const Species& S, uint32_t seed, int ivy, bool mulchRing) {
    MeshB M; M.name = S.name; M.group = S.group; Rng g(seed * 77 + 5); std::vector<Node> N = grow(S, seed);
    Vec3 lo(1e9f, 1e9f, 1e9f), hi(-1e9f, -1e9f, -1e9f); for (Node& n : N) if (n.p.y > S.clear) { lo = minV(lo, n.p); hi = maxV(hi, n.p); } Vec3 cen((lo.x + hi.x) * .5f, mixf(lo.y, hi.y, .42f), (lo.z + hi.z) * .5f), cr((hi.x - lo.x) * .5f + .4f, (hi.y - lo.y) * .55f + .3f, (hi.z - lo.z) * .5f + .4f);
    auto swayOf = [&](const Node& n) { return saturate((n.root - N[0].root - S.clear) / (S.H * .75f)) * saturate(1.15f - n.r * 5); };
    auto phaseOf = [&](const Node& n) { return hashf(n.limb, 3, (int)seed); };

    // ---- cards
    std::vector<Card> C;
    auto place = [&](const Node& n, Vec3 d, float sz) {
        Card c; c.p = n.p - n.d * .02f; Vec3 rad = normalizeSafe(Vec3((n.p.x - cen.x) / cr.x, (n.p.y - cen.y) / cr.y, (n.p.z - cen.z) / cr.z), Vec3(0, 1, 0)); c.d = normalize(d + Vec3(0, -S.droop, 0) + rad * .25f); Vec3 pref = normalize(Vec3(0, S.upBias, 0) + rad * .55f + g.dir() * S.rndBias); if (std::fabs(dot(pref, c.d)) > .95f) pref = perp(c.d); c.n = normalize(cross(normalize(cross(c.d, pref)), c.d)); if (dot(c.n, pref) < 0) c.n = c.n * -1.f;
        c.len = S.cardLen * sz * g.r(.80f, 1.18f); c.w = c.len * S.cardAspect; c.sway = swayOf(n); c.phase = phaseOf(n); c.rnd = g.f(); c.hue = saturate(.5f + .26f * g.g() + .10f * noise3(n.p * .8f + Vec3(seed * 1.f, 0, 0))); c.var = (int)(g.next() & 1); c.slice = S.leafSlice; c.ao = 1; c.crown = 1; C.push_back(c);
    };
    for (size_t k = 0; k < N.size(); ++k) {
        const Node& n = N[k]; if (n.p.y < S.clear || n.r > S.leafR) continue; float depth = S.env(n.p, 0); if (depth > .80f && g.f() < .45f) continue;
        if (n.kid.empty()) { int c = (int)(S.perTip + g.f()); for (int j = 0; j < c; ++j) { Vec3 sd = normalize(n.d + g.dir() * (j ? .85f : .25f)); place(n, sd, j ? .85f : 1.f); } }
        else if (g.f() < S.perSide) { Vec3 sd = cross(n.d, g.dir()); sd = normalizeSafe(sd, perp(n.d)); place(n, normalize(n.d * .45f + sd), .88f); }
    }
    Grid G; G.build(C, .42f); float mxy = 0, mr = 0;
    for (Card& c : C) { Vec3 q = c.p + c.d * (c.len * .55f); c.ao = saturate(.10f + 1.12f * G.sky(q)); Vec3 e((q.x - cen.x) / cr.x, (q.y - cen.y) / cr.y, (q.z - cen.z) / cr.z); c.crown = saturate(length(e)); mxy = std::max(mxy, q.y + c.len * .3f); mr = std::max(mr, std::sqrt(q.x * q.x + q.z * q.z)); }
    M.height = mxy; M.radius = mr; M.trunk = S.trunkR;
    // ---- chains
    std::vector<std::vector<int>> chains; std::vector<std::pair<int, int>> todo = { { 0, -1 } };
    while (!todo.empty()) { auto q = todo.back(); todo.pop_back(); std::vector<int> ch; if (q.second >= 0) ch.push_back(q.second); int cur = q.first; for (;;) { ch.push_back(cur); if (N[cur].kid.empty()) break; int best = -1; for (int c : N[cur].kid) if (best < 0 || N[c].r * (1 + .25f * dot(N[c].d, N[cur].d)) > N[best].r * (1 + .25f * dot(N[best].d, N[cur].d))) best = c; for (int c : N[cur].kid) if (c != best) todo.push_back({ c, cur }); cur = best; } chains.push_back(ch); }
    float flare = .85f + .25f * hashf((int)seed, 1, 1), lobeA[7]; int lobes = 5 + (seed & 1); for (int k = 0; k < 7; ++k) lobeA[k] = (k + .6f * hashf((int)seed, k, 4)) / lobes;
    auto trunkShape = [&](float u, float s, float r) { float a = 2 * kPi * u, fl = std::exp(-std::max(0.f, s) / (S.trunkR * 1.05f + .03f)), lb = 0; for (int k = 0; k < lobes; ++k) { float d = fr(u - lobeA[k] + .5f) - .5f; lb = std::max(lb, std::exp(-sqr(d * lobes * 1.9f))); } Vec3 q(std::cos(a) * 1.3f, s * .9f, std::sin(a) * 1.3f); float flute = .045f * std::sin(a * 3 + seed + s * .35f) + .03f * std::sin(a * 5 + seed * 2.f - s * .2f); (void)r; return 1 + flare * fl * (.30f + .95f * lb) + flute * saturate(1.2f - s * .12f) + .055f * noise3(q * 1.6f + Vec3(seed * 2.f, 0, 0)) + .025f * noise3(q * 5.f + Vec3(0, 0, seed * 3.f)); };
    for (int L = 0; L < 3; ++L) {
        for (size_t ci = 0; ci < chains.size(); ++ci) {
            const std::vector<int>& ch = chains[ci]; float rs = ci == 0 ? S.trunkR : N[ch[std::min<size_t>(1, ch.size() - 1)]].r; float cut = L == 0 ? .0062f : L == 1 ? .012f : .034f; if (rs < cut) continue;
            std::vector<Ring> R; std::vector<float> sw; float s = 0, spc = L == 0 ? 1.f : L == 1 ? 1.8f : 3.4f;
            // resample through the nodes
            for (size_t k = 0; k + 1 < ch.size(); ++k) {
                const Node &a = N[ch[k]], &b = N[ch[k + 1]]; float ra = k == 0 && ci ? std::min(rs * 1.15f, a.r) : a.r, rb = b.r, sl = length(b.p - a.p); Vec3 pa = k ? N[ch[k - 1]].p : a.p * 2 - b.p, pd = k + 2 < ch.size() ? N[ch[k + 2]].p : b.p * 2 - a.p;
                float want = ci == 0 && s < 1.8f ? (L == 0 ? .055f : L == 1 ? .12f : .35f) : clampf(std::max(ra * 1.3f, .10f) * spc, .05f, .9f); int sub = std::max(1, (int)(sl / want + .5f)); if (!R.empty() && k + 2 < ch.size() && sl + (s - R.back().s) < want * .7f) { s += sl; continue; }
                for (int j = R.empty() ? 0 : 1; j <= sub; ++j) { float t = j / (float)sub; auto cr4 = [&](float A0, float B0, float C0, float D0) { float m1 = (C0 - A0) * .5f, m2 = (D0 - B0) * .5f, t2 = t * t, t3 = t2 * t; return (2 * t3 - 3 * t2 + 1) * B0 + (t3 - 2 * t2 + t) * m1 + (-2 * t3 + 3 * t2) * C0 + (t3 - t2) * m2; }; Ring q; q.p = Vec3(cr4(pa.x, a.p.x, b.p.x, pd.x), cr4(pa.y, a.p.y, b.p.y, pd.y), cr4(pa.z, a.p.z, b.p.z, pd.z)); q.r = mixf(ra, rb, t); q.s = s + sl * t; q.node = ch[k]; if (ci) { float rp = N[ch[0]].r; q.r *= 1 + .75f * std::exp(-q.s / std::max(.01f, rp * 1.15f)); q.r = std::min(q.r, rp * .95f + q.s * 2); } R.push_back(q); sw.push_back(mixf(swayOf(a), swayOf(b), t)); }
                s += sl;
            }
            // no shoulder where the pipe model drops a whole limb at one node
            { float win = ci == 0 ? .85f : rs * 5; std::vector<float> rr(R.size()); for (size_t k = 0; k < R.size(); ++k) { float s0 = 0, w0 = 0; for (size_t j = 0; j < R.size(); ++j) { float w = std::max(0.f, 1 - std::fabs(R[j].s - R[k].s) / win); if (ci == 0 && R[j].s < .6f) w *= .3f; s0 += R[j].r * w; w0 += w; } rr[k] = w0 > 0 ? s0 / w0 : R[k].r; } for (size_t k = 0; k < R.size(); ++k) if (ci == 0 || R[k].s > rs * 3) R[k].r = rr[k]; }
            if (R.size() < 2) continue; R.back().r = std::min(R.back().r, .003f); int segs = L == 0 ? (ci == 0 ? 36 : rs > .14f ? 18 : rs > .07f ? 12 : rs > .03f ? 8 : rs > .016f ? 5 : 3) : L == 1 ? (ci == 0 ? 18 : rs > .10f ? 9 : rs > .04f ? 6 : 4) : (ci == 0 ? 8 : rs > .08f ? 5 : 3);
            if (ci == 0) { R[0].p.y = -.18f; }
            VA a; a.slice = S.barkSlice; a.phase = phaseOf(N[ch[std::min<size_t>(1, ch.size() - 1)]]); a.hue = .5f; float ao1 = 0, ao0 = 0; { Vec3 q = N[ch[0]].p; ao0 = ci == 0 ? .85f : G.sky(q); ao1 = G.sky(N[ch.back()].p); } a.crown = ci == 0 ? 1.f : 0.f;
            size_t from = M.bark[L].v.size(); loft(M.bark[L], R, segs, a, ci == 0 ? std::function<float(float, float, float)>(trunkShape) : nullptr, std::max(.25f, ao0), std::max(.30f, ao1), rs > .1f ? 1.f : 1.f, sw);
            for (size_t v = from; v < M.bark[L].v.size(); ++v) { GV& q = M.bark[L].v[v]; Vec3 p(q.pos[0], q.pos[1], q.pos[2]); if (ci == 0) { float k = p.y < S.clear ? mixf(.55f, .92f, sst(-.05f, .35f, p.y)) : mixf(.92f, G.sky(p), saturate((p.y - S.clear) * .6f)); q.nrm[3] = s8(saturate(k)); } }
        }
        // ---- leaves
        float keep = L == 0 ? 1.f : L == 1 ? .52f : .21f, sc = L == 0 ? 1.f : L == 1 ? 1.34f : 1.95f;
        for (size_t k = 0; k < C.size(); ++k) { Card c = C[k]; if (hashf((int)k, 17, 5) > keep) continue; float u0 = c.var * .5f, u1 = u0 + .5f; Rng q((uint32_t)k * 31 + 7); float bend = q.r(.15f, .75f), fold = q.r(.10f, .38f); emitCard(M.leaf[L], c, L == 0 ? 3 : L == 1 ? 2 : 1, L == 0 ? 2 : 1, L == 2 ? 0 : bend, L == 0 ? fold : 0, sc, .62f, cen, cr, u0, u1, 0, 1); }
        if (ivy && L < 2) {
            Rng q(seed + 9); int n = L == 0 ? 46 : 20; for (int k = 0; k < n; ++k) { float y = sqr(q.f()) * 3.0f, u = .15f + .12f * q.g() + y * .03f + (k % 3) * .10f; float an = 2 * kPi * u; Card c; float sz = q.r(.45f, .75f) * (L ? 1.35f : 1.f); (void)an; uint32_t b = (uint32_t)M.leaf[L].v.size(); int var = q.next() & 1; VA a; a.slice = sIvy; a.rnd = q.f(); a.hue = q.r(.35f, .65f); a.crown = 1; int nl = 3, nw = 4; float tilt = q.r(-.35f, .35f), off = q.r(.015f, .05f);
                for (int j = 0; j <= nl; ++j) for (int i = 0; i <= nw; ++i) { float t = j / (float)nl, sx = (i / (float)nw - .5f); float yy = y + t * sz, r0 = S.trunkR * mixf(1.f, .8f, saturate(yy / S.clear)), uu = u + (sx * sz * .5f + (t - .5f) * sz * tilt) / (2 * kPi * r0), aa = 2 * kPi * uu; float r = r0 * trunkShape(fr(uu), yy, r0) + off + .03f * std::fabs(sx) * t; Vec3 o(std::cos(aa), 0, std::sin(aa)); Vec3 p = o * r + Vec3(0, yy, 0); { int nn = 0; while (nn + 1 < (int)chains[0].size() && N[chains[0][nn + 1]].p.y < yy) ++nn; const Vec3 &pa = N[chains[0][nn]].p, &pb = N[chains[0][std::min<size_t>(nn + 1, chains[0].size() - 1)]].p; float tt = saturate((yy - pa.y) / std::max(.01f, pb.y - pa.y)); p.x += mixf(pa.x, pb.x, tt); p.z += mixf(pa.z, pb.z, tt); } Vec3 T(-std::sin(aa), 0, std::cos(aa)); a.flutter = t * .5f; Vec3 nrm = normalize(o + Vec3(0, .3f, 0)); float tw = dot(cross(nrm, T), Vec3(0, -1, 0)) < 0 ? -1.f : 1.f; M.leaf[L].v.push_back(mk(p, nrm, T, tw, var * .5f + (i / (float)nw) * .5f, 1 - t, mixf(.45f, .9f, sst(0, .6f, yy)), a)); }
                for (int j = 0; j < nl; ++j) for (int i = 0; i < nw; ++i) { uint32_t w = b + j * (nw + 1) + i, e = w + nw + 1; for (uint32_t z : { w, w + 1, e + 1, w, e + 1, e }) M.leaf[L].i.push_back(z); } }
        }
        if (mulchRing && L < 2) { mulch(M.bark[L], 1.02f, .075f, L == 0 ? 7 : 3, L == 0 ? 40 : 16, seed); }
        if (mulchRing && L == 0) { Rng q(seed + 3); std::vector<int> cells = S.group == gPlane ? std::vector<int>{ 0, 1, 2, 3, 2, 3, 15, 12, 13 } : S.group == gElm ? std::vector<int>{ 4, 5, 6, 5, 6, 12 } : std::vector<int>{ 10, 11, 11, 12, 6 }; litter(M.leaf[0], q, 70, 2.6f, cells, S.group == gPlane ? .155f : S.group == gElm ? .095f : .16f, .35f); }
    }
    return M;
}

// ---------------------------------------------------------------- species ---
static Species planeSp() {
    Species S; S.group = gPlane; S.name = "plane"; S.H = 11.5f; S.trunkR = .30f; S.barkSlice = bPlane; S.leafSlice = sPlane; S.clear = 3.1f;
    S.env = [](const Vec3& p, float n) { float ex = p.x / 4.0f, ey = (p.y - 7.1f) / 4.35f, ez = p.z / 4.0f; float d = 1 - std::sqrt(ex * ex + ey * ey + ez * ez) + .22f * n; return p.y < 3.25f ? -1.f : d; };
    S.boxLo = Vec3(-4.6f, 3.2f, -4.6f); S.boxHi = Vec3(4.6f, 11.8f, 4.6f); S.attract = 2100; S.step = .23f; S.infl = 1.9f; S.kill = .40f; S.tropism = Vec3(0, -.12f, 0); S.gnarl = .16f; S.cardLen = .88f; S.cardAspect = .5f; S.perTip = 1.9f; S.perSide = .62f; S.upBias = .55f; S.rndBias = .80f; S.droop = .28f; S.leafR = .012f; S.shell = .55f;
    S.scaffold = [](std::vector<Node>& N, Rng& g, const Species& S) { int c = addNode(N, -1, Vec3(0, 0, 0), 0, true); Vec3 d = normalize(Vec3(g.r(-.06f, .06f), 1, g.r(-.06f, .06f))); std::vector<int> tr = { c }; while (N[c].p.y < 6.6f) { d = normalize(d + Vec3(g.r(-.06f, .06f), .10f, g.r(-.06f, .06f)) * (N[c].p.y < 2.4f ? .5f : 1.3f)); c = addNode(N, c, N[c].p + d * .25f, 0, true); tr.push_back(c); } float az = g.r(0, 6.28f); int limb = 1; for (float h = 2.9f; h < 6.4f; h += g.r(.36f, .56f)) { int at = 0; for (int k : tr) if (N[k].p.y <= h) at = k; az += 2.39996f + g.r(-.35f, .35f); float t = (h - 2.9f) / 3.5f, el = mixf(.42f, .95f, t) + g.r(-.1f, .12f); Vec3 dir(std::cos(az) * std::cos(el), std::sin(el), std::sin(az) * std::cos(el)); shootFrom(N, g, at, dir, mixf(2.6f, 1.5f, t) * g.r(.85f, 1.15f), .25f, Vec3(0, .16f, 0), .13f, limb++); } (void)S; };
    return S;
}
static Species elmSp() {
    Species S; S.group = gElm; S.name = "elm"; S.H = 12.5f; S.trunkR = .33f; S.barkSlice = bElm; S.leafSlice = sElm; S.clear = 3.2f;
    S.env = [](const Vec3& p, float n) { float y = p.y, R = y < 9.2f ? mixf(1.0f, 4.35f, sst(3.2f, 9.6f, y)) : 4.35f * std::sqrt(std::max(0.f, 1 - sqr((y - 9.2f) / 3.5f))); float r = std::sqrt(p.x * p.x + p.z * p.z); return y < 3.6f ? -1.f : (R - r) / std::max(R, .5f) * 1.1f + .25f * n; };
    S.boxLo = Vec3(-4.9f, 3.6f, -4.9f); S.boxHi = Vec3(4.9f, 12.9f, 4.9f); S.attract = 2100; S.step = .23f; S.infl = 1.9f; S.kill = .41f; S.tropism = Vec3(0, -.30f, 0); S.gnarl = .14f; S.cardLen = .86f; S.cardAspect = .5f; S.perTip = 2.0f; S.perSide = .66f; S.upBias = .65f; S.rndBias = .70f; S.droop = .48f; S.leafR = .012f; S.shell = .50f;
    S.scaffold = [](std::vector<Node>& N, Rng& g, const Species&) { int c = addNode(N, -1, Vec3(0, 0, 0), 0, true); Vec3 d = normalize(Vec3(g.r(-.05f, .05f), 1, g.r(-.05f, .05f))); while (N[c].p.y < 3.1f) { d = normalize(d + Vec3(g.r(-.03f, .03f), .05f, g.r(-.03f, .03f))); c = addNode(N, c, N[c].p + d * .25f, 0, true); } float az = g.r(0, 6.28f); int n = 5; int from = c; for (int k = 0; k < n; ++k) { az += 2 * kPi / n + g.r(-.3f, .3f); float el = g.r(1.02f, 1.24f); Vec3 dir(std::cos(az) * std::cos(el), std::sin(el), std::sin(az) * std::cos(el)); int e = shootFrom(N, g, from, dir, g.r(2.0f, 2.7f), .25f, Vec3(std::cos(az) * .03f, .03f, std::sin(az) * .03f), .09f, k + 1); for (int j = 0; j < 2; ++j) { float a2 = az + (j ? .55f : -.5f) + g.r(-.15f, .15f), el2 = g.r(.85f, 1.1f); Vec3 d2(std::cos(a2) * std::cos(el2), std::sin(el2), std::sin(a2) * std::cos(el2)); shootFrom(N, g, e, d2, g.r(2.0f, 3.0f), .25f, Vec3(std::cos(a2) * .14f, -.03f, std::sin(a2) * .14f), .10f, (k + 1) * 10 + j); } } };
    return S;
}
static Species locustSp() {
    Species S; S.group = gLocust; S.name = "locust"; S.H = 10.2f; S.trunkR = .24f; S.barkSlice = bLocust; S.leafSlice = sLocust; S.clear = 3.0f;
    S.env = [](const Vec3& p, float n) { float ex = p.x / 4.2f, ey = (p.y - 6.9f) / 3.3f, ez = p.z / 4.2f; return p.y < 3.6f ? -1.f : 1 - std::sqrt(ex * ex + ey * ey + ez * ez) + .34f * n; };
    S.boxLo = Vec3(-4.8f, 3.6f, -4.8f); S.boxHi = Vec3(4.8f, 10.6f, 4.8f); S.attract = 1500; S.step = .24f; S.infl = 2.1f; S.kill = .47f; S.tropism = Vec3(0, -.05f, 0); S.gnarl = .26f; S.cardLen = .84f; S.cardAspect = .5f; S.perTip = 2.2f; S.perSide = .75f; S.upBias = .9f; S.rndBias = .75f; S.droop = .22f; S.leafR = .012f; S.shell = .35f;
    S.scaffold = [](std::vector<Node>& N, Rng& g, const Species&) { int c = addNode(N, -1, Vec3(0, 0, 0), 0, true); Vec3 d = normalize(Vec3(g.r(-.10f, .10f), 1, g.r(-.10f, .10f))); std::vector<int> tr = { c }; while (N[c].p.y < 4.6f) { d = normalize(d + Vec3(g.r(-.09f, .09f), .08f, g.r(-.09f, .09f))); c = addNode(N, c, N[c].p + d * .25f, 0, true); tr.push_back(c); } float az = g.r(0, 6.28f); for (int k = 0; k < 7; ++k) { float h = 2.8f + k * .28f; int at = 0; for (int q : tr) if (N[q].p.y <= h) at = q; az += 2.39996f + g.r(-.3f, .3f); float el = g.r(.55f, .95f); Vec3 dir(std::cos(az) * std::cos(el), std::sin(el), std::sin(az) * std::cos(el)); shootFrom(N, g, at, dir, g.r(2.0f, 3.2f), .25f, Vec3(0, .02f, 0), .20f, k + 1); } };
    return S;
}
static Species ginkgoSp() {
    Species S; S.group = gGinkgo; S.name = "ginkgo"; S.H = 4.6f; S.trunkR = .046f; S.barkSlice = bGinkgo; S.leafSlice = sGinkgo; S.clear = 1.45f;
    S.env = [](const Vec3& p, float n) { float t = saturate((p.y - 1.5f) / 3.1f), R = mixf(1.02f, .16f, std::pow(t, 1.15f)) * sst(-.10f, .16f, t); float r = std::sqrt(p.x * p.x + p.z * p.z); return p.y < 1.5f || p.y > 4.6f ? -1.f : (R - r) / std::max(.2f, R) + .25f * n; };
    S.boxLo = Vec3(-1.2f, 1.45f, -1.2f); S.boxHi = Vec3(1.2f, 4.65f, 1.2f); S.attract = 420; S.step = .11f; S.infl = .75f; S.kill = .18f; S.tropism = Vec3(0, .10f, 0); S.gnarl = .12f; S.cardLen = .46f; S.cardAspect = .5f; S.perTip = 1.8f; S.perSide = .62f; S.upBias = .4f; S.rndBias = .85f; S.droop = .05f; S.leafR = .0095f; S.shell = .3f;
    S.scaffold = [](std::vector<Node>& N, Rng& g, const Species&) { int c = addNode(N, -1, Vec3(0, 0, 0), 0, true); Vec3 d(0, 1, 0); std::vector<int> tr = { c }; while (N[c].p.y < 4.35f) { d = normalize(d + Vec3(g.r(-.045f, .045f), .10f, g.r(-.045f, .045f))); c = addNode(N, c, N[c].p + d * .12f, 0, true); tr.push_back(c); } float az = g.r(0, 6.28f); int limb = 1; for (float h = 1.55f; h < 4.0f; h += g.r(.15f, .24f)) { int at = 0; for (int q : tr) if (N[q].p.y <= h) at = q; az += 2.39996f + g.r(-.4f, .4f); float t = (h - 1.55f) / 2.5f, el = mixf(.45f, .85f, t); Vec3 dir(std::cos(az) * std::cos(el), std::sin(el), std::sin(az) * std::cos(el)); shootFrom(N, g, at, dir, mixf(.62f, .18f, t), .11f, Vec3(0, .25f, 0), .08f, limb++); } };
    return S;
}
static void youngExtras(MeshB& M, uint32_t seed, bool grille) {
    Rng g(seed + 99);
    for (int L = 0; L < 2; ++L) {
        Part& P = M.bark[L];
        for (int k = 0; k < 2; ++k) { float s = k ? 1.f : -1.f; std::vector<Ring> R; Vec3 a(s * .34f, -.2f, s * .05f), b(s * .33f + g.r(-.02f, .02f), 1.72f, s * .05f); int n = 5; for (int j = 0; j <= n; ++j) { Ring r; r.p = lerp(a, b, j / (float)n); r.r = j == n ? .027f : .031f; r.s = j * .4f; r.node = 0; R.push_back(r); } VA v; v.slice = bWood; v.stat = 1; loft(P, R, L ? 6 : 10, v, nullptr, .8f, 1, 1, {}); uint32_t c = (uint32_t)P.v.size(); P.v.push_back(mk(b + Vec3(0, .006f, 0), Vec3(0, 1, 0), Vec3(1, 0, 0), 1, .5f, .5f, 1, v)); int sg = 10; for (int j = 0; j <= sg; ++j) { float q = 2 * kPi * j / sg; P.v.push_back(mk(b + Vec3(std::cos(q) * .027f, 0, std::sin(q) * .027f), Vec3(0, 1, 0), Vec3(1, 0, 0), 1, .5f + std::cos(q) * .04f, .5f + std::sin(q) * .02f, .9f, v)); } for (int j = 0; j < sg; ++j) tri(P, c, c + 1 + j, c + 2 + j); }
        // a strap from each stake round the stem
        for (int k = 0; k < 2; ++k) { float s = k ? 1.f : -1.f; VA v; v.slice = bIron; v.stat = 1; Part& Q = P; for (int f = 0; f < 2; ++f) { uint32_t b = (uint32_t)Q.v.size(); for (int j = 0; j <= 10; ++j) { float t = j / 10.f; Vec3 p(s * mixf(.36f, -.05f, t), 1.52f - .05f * std::sin(t * kPi), (f ? 1.f : -1.f) * (.038f + .016f * std::sin(t * kPi * 1.0f)) + s * .05f * (1 - t)); for (int e = 0; e < 2; ++e) Q.v.push_back(mk(p + Vec3(0, (e - .5f) * .045f, 0), Vec3(0, 0, f ? 1.f : -1.f), Vec3(1, 0, 0), 1, t, e * .06f, .8f, v)); } for (int j = 0; j < 10; ++j) { uint32_t q = b + j * 2; for (uint32_t z : { q, q + 1, q + 3, q, q + 3, q + 2, q, q + 3, q + 1, q, q + 2, q + 3 }) Q.i.push_back(z); } } }
        if (grille) {
            float h = .012f, y = .022f, S = .60f; for (int k = 0; k < 4; ++k) boxB(P, rotate(Quat::rotY(k * HALF_PI), Vec3(0, y, S - .022f)), Vec3(S, h, .022f), Quat::rotY(k * HALF_PI), bIron, 1);
            if (L == 0) { for (int r = 0; r < 4; ++r) { float rad = .22f + r * .11f; int n = 20 + r * 6; for (int k = 0; k < n; ++k) { float a = 2 * kPi * k / n; boxB(P, Vec3(std::sin(a) * rad, y, std::cos(a) * rad), Vec3(kPi * rad / n * 1.04f, h, .013f), Quat::rotY(a), bIron, .95f); } } for (int k = 0; k < 16; ++k) { float a = 2 * kPi * (k + .5f) / 16, len = .5f * (std::min(.585f / std::max(std::fabs(std::sin(a)), std::fabs(std::cos(a))), .80f) - .20f); boxB(P, Vec3(std::sin(a), 0, std::cos(a)) * (.20f + len) + Vec3(0, y - .002f, 0), Vec3(.011f, h * .9f, len), Quat::rotY(a), bIron, .95f); } }
            uint32_t b = (uint32_t)P.v.size(); VA v; v.slice = bMulch; v.stat = 1; for (int k = 0; k < 4; ++k) { float x = (k & 1) ? .57f : -.57f, z = (k & 2) ? .57f : -.57f; P.v.push_back(mk(Vec3(x, .006f, z), Vec3(0, 1, 0), Vec3(1, 0, 0), -1, x / kTileU, z / kTileV, .45f, v)); } tri(P, b, b + 1, b + 3); tri(P, b, b + 3, b + 2);
        } else mulch(P, .46f, .05f, L ? 3 : 5, L ? 14 : 28, seed);
        if (L == 0) litter(M.leaf[0], g, 14, .8f, { 8, 9, 9 }, .085f, .1f);
    }
}

// ----------------------------------------------------------- hedge, bushes --
static void quadUV(int var, float& u0, float& u1, float& v0, float& v1) { u0 = (var & 1) * .5f + .002f; u1 = u0 + .496f; v0 = (var >> 1) * .5f + .002f; v1 = v0 + .496f; }
static MeshB buildHedge(uint32_t seed) {
    MeshB M; M.name = "hedge"; M.group = gHedge; M.height = 1; M.radius = .62f; const float HX = .40f, HZ = .52f; Rng g0(seed);
    // unit: 0.8 wide, 1.04 long (so that a row at 0.8 m overlaps), 1 high
    auto surf = [&](Rng& g, Vec3& p, Vec3& n) { float at = 2 * HX * 2 * HZ, as = 2 * HZ * 1.f, ae = 2 * HX * .9f, T = at + 2 * as + 2 * ae, k = g.f() * T; if (k < at) { p = Vec3(g.r(-HX, HX), 1, g.r(-HZ, HZ)); n = Vec3(0, 1, 0); } else if (k < at + 2 * as) { float s = k < at + as ? 1.f : -1.f; p = Vec3(s * HX, g.r(.02f, 1.f), g.r(-HZ, HZ)); n = Vec3(s, 0, 0); } else { float s = k < at + 2 * as + ae ? 1.f : -1.f; p = Vec3(g.r(-HX, HX), g.r(.02f, 1.f), s * HZ); n = Vec3(0, 0, s); }
        // softened edges, and the wobble the shears leave
        Vec3 q(p.x / HX, (p.y - .5f) / .5f, p.z / HZ); float ex = sst(.72f, 1.f, std::fabs(q.x)), ey = sst(.80f, 1.f, q.y); if (n.y > .5f) n = normalize(n + Vec3(signf(q.x) * ex * .8f, 0, 0)); else if (std::fabs(n.x) > .5f) n = normalize(n + Vec3(0, ey * .8f, 0)); p = p - Vec3(signf(q.x) * ex * ey * .05f, ex * ey * .045f, 0); p = p + n * (.030f * noise3(p * 3.1f + Vec3(seed * 1.f, 0, 0))); };
    for (int L = 0; L < 3; ++L) {
        Rng g(seed * 13 + 1); int n = L == 0 ? 620 : L == 1 ? 250 : 92; float sc = L == 0 ? 1.f : L == 1 ? 1.5f : 2.3f;
        for (int k = 0; k < n; ++k) { Vec3 p, nn; surf(g, p, nn); bool tuft = g.f() < .30f; Card c; float depth = tuft ? g.r(.10f, .16f) : g.r(.01f, .085f); c.len = .20f * g.r(.8f, 1.2f); c.w = c.len; Vec3 up(0, 1, 0); if (tuft) { c.d = normalize(nn + g.dir() * .45f + up * .15f); c.n = normalizeSafe(cross(c.d, g.dir()), perp(c.d)); c.p = p - nn * (depth + c.len * .45f); } else { Vec3 t = normalizeSafe(up * .8f + g.dir() * .9f - nn * dot(up * .8f, nn), perp(nn)); c.d = normalize(t + nn * g.r(.05f, .55f)); c.n = normalize(nn + g.dir() * .40f); c.p = p - nn * depth - c.d * (c.len * .5f); } c.n = normalizeSafe(cross(normalizeSafe(cross(c.d, c.n), perp(c.d)), c.d), perp(c.d)); c.sway = .12f * saturate(p.y); c.phase = g.f(); c.rnd = g.f(); c.hue = .5f + .22f * g.g(); c.ao = mixf(.32f, 1.f, sst(-.05f, .75f, p.y)) * mixf(1.f, .55f, saturate(depth / .16f)); c.crown = mixf(1.f, .4f, saturate(depth / .16f)); c.slice = sPrivet; float u0, u1, v0, v1; quadUV((int)(g.next() & 3), u0, u1, v0, v1); emitCard(M.leaf[L], c, L == 0 ? 2 : 1, L == 0 ? 2 : 1, L == 0 ? g.r(-.2f, .6f) : 0, L == 0 ? .25f : 0, sc, .72f, p - nn * 1.2f, Vec3(1, 1, 1), u0, u1, v0, v1); }
        // the dark inside
        Part& P = M.bark[L]; uint32_t b0 = (uint32_t)P.v.size(); (void)b0; boxB(P, Vec3(0, .43f, 0), Vec3(HX - .165f, .415f, HZ - .02f), Quat::identity(), bMulch, .16f); for (GV& v : P.v) { v.b[2] = 0; v.nrm[3] = s8(.16f); }
        { Rng q(seed * 5 + 4); int m = L == 0 ? 240 : L == 1 ? 110 : 44; for (int k = 0; k < m; ++k) { Vec3 p, nn; surf(q, p, nn); Card c; c.len = .25f * q.r(.85f, 1.2f); c.w = c.len; Vec3 t = normalizeSafe(Vec3(0, .8f, 0) + q.dir() * .9f - nn * (nn.y * .8f), perp(nn)); t = normalizeSafe(t - nn * dot(t, nn), perp(nn)); c.d = t; c.n = normalize(nn + q.dir() * .15f); c.n = normalizeSafe(c.n - t * dot(c.n, t), nn); c.p = p - nn * q.r(.10f, .15f) - t * (c.len * .5f); c.sway = .1f; c.phase = q.f(); c.rnd = q.f(); c.hue = .42f + .15f * q.g(); c.ao = mixf(.22f, .46f, sst(0, .8f, p.y)); c.crown = .2f; c.slice = sPrivet; float u0, u1, v0, v1; quadUV((int)(q.next() & 3), u0, u1, v0, v1); emitCard(M.leaf[L], c, 1, 1, 0, 0, sc, .5f, p - nn, Vec3(1, 1, 1), u0, u1, v0, v1); } }
        if (L == 0) for (int k = 0; k < 14; ++k) { std::vector<Ring> R; Vec3 a(g.r(-.24f, .24f), -.05f, g.r(-.45f, .45f)), d = normalize(Vec3(a.x * 1.2f, 1, g.r(-.4f, .4f))); for (int j = 0; j <= 3; ++j) { Ring r; r.p = a + d * (j * .16f); r.r = .009f * (1 - .2f * j); r.s = j * .16f; r.node = 0; R.push_back(r); } VA v; v.slice = bLocust; loft(P, R, 5, v, nullptr, .35f, .2f, 1, {}); }
    }
    return M;
}
static MeshB buildBush(uint32_t seed, int kind) {        // unit height, radius 0.5
    MeshB M; M.name = kind == 0 ? "boxwood" : kind == 1 ? "azalea" : "hydrangea"; M.group = gBush; M.height = 1; M.radius = .62f;
    auto shape = [&](const Vec3& d) { float lump = kind == 0 ? .05f : .16f; float r = 1 + lump * noise3(d * 2.1f + Vec3(seed * 1.f, 3, 1)) + lump * .5f * noise3(d * 5.f + Vec3(1, seed * 1.f, 2)); return Vec3(d.x * .50f, d.y * .50f, d.z * .50f) * r + Vec3(0, .50f, 0); };
    for (int L = 0; L < 3; ++L) {
        Rng g(seed * 7 + 3); int n = L == 0 ? (kind == 0 ? 520 : 420) : L == 1 ? 190 : 70; float sc = L == 0 ? 1.f : L == 1 ? 1.5f : 2.3f;
        for (int k = 0; k < n; ++k) { Vec3 d = g.dir(); if (d.y < -.75f) { d.y = -d.y; } Vec3 p = shape(d), nn = normalize(Vec3(d.x, d.y * .9f + .08f, d.z)); bool tuft = g.f() < (kind == 0 ? .30f : .45f); Card c; float depth = tuft ? g.r(.02f, .12f) : g.r(.0f, .08f); c.len = (kind == 2 ? .30f : .25f) * g.r(.75f, 1.2f); c.w = c.len; if (tuft) { c.d = normalize(nn + g.dir() * .5f + Vec3(0, .25f, 0)); c.n = normalizeSafe(cross(c.d, g.dir()), perp(c.d)); c.p = p - nn * (depth + c.len * .5f); } else { Vec3 t = normalizeSafe(Vec3(0, .7f, 0) + g.dir() * .9f, perp(nn)); t = normalizeSafe(t - nn * dot(t, nn), perp(nn)); c.d = normalize(t + nn * g.r(.1f, .6f)); c.n = normalize(nn + g.dir() * .45f); c.p = p - nn * depth - c.d * (c.len * .5f); } c.n = normalizeSafe(cross(normalizeSafe(cross(c.d, c.n), perp(c.d)), c.d), perp(c.d)); c.sway = .25f * saturate(p.y); c.phase = fr(d.x + d.z); c.rnd = g.f(); c.hue = .5f + .22f * g.g(); c.ao = mixf(.30f, 1.f, sst(-.05f, .8f, p.y)) * mixf(1.f, .6f, saturate(depth / .12f)); c.crown = 1 - saturate(depth / .15f) * .5f; float u0, u1, v0, v1; if (kind == 2) { c.slice = sFlowers; cellUV(12, u0, u1, v0, v1); c.len *= .62f; c.w = c.len * .8f; } else { c.slice = kind == 0 ? sPrivet : sAzalea; int var = (int)(g.next() & 3); if (kind == 1 && nn.y < -.1f) var &= 1; quadUV(var, u0, u1, v0, v1); } emitCard(M.leaf[L], c, L == 0 ? 2 : 1, L == 0 ? 2 : 1, L == 0 ? g.r(-.1f, .7f) : 0, L == 0 ? .25f : 0, sc, .70f, Vec3(0, .35f, 0), Vec3(.5f, .5f, .5f), u0, u1, v0, v1); }
        if (kind == 2) { Rng q(seed * 19 + 1); int m = L == 0 ? 30 : L == 1 ? 24 : 16; for (int k = 0; k < m; ++k) { Vec3 d = q.dir(); d.y = std::fabs(d.y) * .9f - .15f; d = normalize(d); Vec3 p = shape(d) + d * .03f; Card c; c.d = perp(d); c.d = normalize(c.d * std::cos(q.r(0, 6.3f)) + cross(d, c.d)); c.d = normalize(c.d - d * dot(c.d, d)); c.n = d; c.len = q.r(.15f, .22f); c.w = c.len; c.p = p - c.d * (c.len * .5f); c.sway = .3f; c.phase = q.f(); c.rnd = q.f(); c.hue = .5f + .2f * q.g(); c.ao = mixf(.55f, 1.f, saturate(p.y)); c.crown = 1; c.slice = sFlowers; float u0, u1, v0, v1; cellUV(3, u0, u1, v0, v1); for (int x = 0; x < (L ? 1 : 2); ++x) { Card e = c; if (x) { e.p = c.p - d * .02f; e.n = normalize(d + perp(d) * .5f); e.n = normalize(e.n - c.d * dot(e.n, c.d)); } emitCard(M.leaf[L], e, 2, 2, .7f, .35f, 1, .75f, Vec3(0, .35f, 0), Vec3(.5f, .5f, .5f), u0, u1, v0, v1); } } }
        Part& P = M.bark[L]; VA v; v.slice = bMulch; uint32_t b = (uint32_t)P.v.size(); int nu = L == 0 ? 12 : 8, nv = L == 0 ? 7 : 5; for (int j = 0; j <= nv; ++j) for (int i = 0; i <= nu; ++i) { float a = 2 * kPi * (i % nu) / nu, t = -.9f + 1.9f * j / nv, q = std::sqrt(std::max(0.f, 1 - t * t)); Vec3 d(std::cos(a) * q, t, std::sin(a) * q); Vec3 p = shape(d); p = Vec3(0, .48f, 0) + (p - Vec3(0, .48f, 0)) * .78f; P.v.push_back(mk(p, d, Vec3(1, 0, 0), 1, p.x, p.z, .15f, v)); } for (int j = 0; j < nv; ++j) for (int i = 0; i < nu; ++i) { uint32_t q = b + j * (nu + 1) + i, e = q + nu + 1; tri(P, q, q + 1, e + 1); tri(P, q, e + 1, e); }
        if (L < 2) mulch(P, .62f, .04f, L ? 2 : 4, L ? 12 : 24, seed);
        if (L == 0) for (int k = 0; k < 10; ++k) { std::vector<Ring> R; float a = g.r(0, 6.28f); Vec3 s(std::cos(a) * .05f, -.02f, std::sin(a) * .05f), d = normalize(Vec3(std::cos(a) * g.r(.3f, .9f), 1, std::sin(a) * g.r(.3f, .9f))); for (int j = 0; j <= 3; ++j) { Ring r; r.p = s + d * (j * .12f); r.r = .012f * (1 - .2f * j); r.s = j * .12f; r.node = 0; R.push_back(r); } VA w; w.slice = bLocust; loft(P, R, 5, w, nullptr, .4f, .25f, 1, {}); }
    }
    return M;
}

// ----------------------------------------------------------- blades, beds ---
static void blade(Part& P, const Vec3& p0, Vec3 dir, float len, float wid, float bend, int segs, float u0, float u1, float upN, const VA& base, float ao, float tipW = 0.f, float taperFrom = .0f, float v0 = 0, float v1 = 1) {
    dir = normalize(dir); Vec3 side = normalizeSafe(cross(dir, Vec3(0, 1, 0)), Vec3(1, 0, 0)); Vec3 hor = normalizeSafe(Vec3(dir.x, 0, dir.z), Vec3(0, 0, 1)); uint32_t b = (uint32_t)P.v.size(); Vec3 p = p0, d = dir;
    for (int j = 0; j <= segs; ++j) { float t = j / (float)segs; if (j) { p = p + d * (len / segs); d = normalize(d + (hor * .75f - Vec3(0, 1.f, 0)) * (bend * t / segs * 2)); } float w = wid * (t < taperFrom ? 1.f : mixf(1.f, tipW, std::pow((t - taperFrom) / (1 - taperFrom), 1.25f))); Vec3 n = normalize(cross(side, d)); Vec3 nn = normalize(n * (1 - upN) + Vec3(0, 1, 0) * upN); VA a = base; a.flutter = t; a.sway = base.sway * t; for (int e = 0; e < 2; ++e) P.v.push_back(mk(p + side * ((e - .5f) * w), nn, side, dot(cross(nn, side), d * -1.f) < 0 ? -1.f : 1.f, e ? u1 : u0, mixf(v1, v0, t), ao * mixf(.40f, 1.f, sst(0, .55f, t)), a)); }
    for (int j = 0; j < segs; ++j) { uint32_t q = b + j * 2; for (uint32_t z : { q, q + 1, q + 3, q, q + 3, q + 2 }) P.i.push_back(z); }
}
static void strip(int s, float& u0, float& u1) { u0 = s / 8.f + .004f; u1 = (s + 1) / 8.f - .004f; }
static MeshB buildTuft(uint32_t seed, int kind) {          // kind 0 lawn tuft, 1 ornamental, 2 beach, 3 reed. Height 1.
    MeshB M; M.name = kind == 0 ? "tuft" : kind == 1 ? "fescue" : kind == 2 ? "beachgrass" : "reed"; M.group = kind < 2 ? gTuft : kind == 2 ? gBeach : gReed; M.height = 1; M.radius = .6f;
    for (int L = 0; L < 3; ++L) {
        Rng g(seed * 5 + 1); int n = kind == 3 ? 26 : kind == 2 ? 90 : 80; float keep = L == 0 ? 1.f : L == 1 ? .45f : .20f, wm = L == 0 ? 1.f : L == 1 ? 1.7f : 3.0f; int segs = L == 0 ? 5 : L == 1 ? 3 : 2;
        for (int k = 0; k < n; ++k) {
            float a = g.r(0, 6.28f), rr = std::sqrt(g.f()) * (kind == 3 ? .16f : .17f), sp = g.r(.05f, kind == 2 ? 1.0f : kind == 3 ? .35f : .95f) * (.3f + rr * 4); Vec3 p(std::cos(a) * rr, -.02f, std::sin(a) * rr), d = normalize(Vec3(std::cos(a) * sp, 1, std::sin(a) * sp)); float len = g.r(.62f, 1.08f), bd = g.r(.15f, kind == 2 ? 1.5f : kind == 3 ? .7f : 1.3f), w = kind == 3 ? g.r(.028f, .042f) : kind == 2 ? g.r(.016f, .026f) : g.r(.020f, .034f); bool dry = g.f() < (kind == 2 ? .25f : .12f); int st = kind == 3 ? 5 : kind == 2 ? (dry ? 3 : 4) : dry ? 3 : (int)(g.next() % 3); if (kind == 1) { w *= .55f; st = dry ? 3 : 4; } float hue = .5f + .25f * g.g(), rnd = g.f(); if (hashf(k, 3, seed) > keep) continue;
            VA v; v.slice = sGrass; v.sway = 1; v.phase = rnd; v.rnd = rnd; v.hue = hue; float u0, u1; strip(st, u0, u1); blade(M.leaf[L], p, d, len, w * wm, bd, segs, u0, u1, .55f, v, .95f, .06f);
        }
        if (kind == 3) { Rng q(seed * 3 + 2); for (int k = 0; k < 6; ++k) { float a = q.r(0, 6.28f), rr = q.r(.02f, .14f); Vec3 p(std::cos(a) * rr, -.02f, std::sin(a) * rr), d = normalize(Vec3(std::cos(a) * .12f, 1, std::sin(a) * .12f)); VA v; v.slice = sGrass; v.sway = 1; v.phase = q.f(); v.rnd = v.phase; v.hue = .5f; float u0, u1; strip(k < 3 ? 6 : 7, u0, u1); float w = k < 3 ? .060f : .16f; float len = q.r(1.0f, 1.25f); for (int x = 0; x < 2; ++x) { Vec3 dd = normalize(rotate(Quat::rotY(x * HALF_PI), d)); if (L == 2 && x) break; blade(M.leaf[L], p, x ? normalize(Vec3(dd.x, d.y, dd.z)) : d, len, w, .12f, segs, u0, u1, .45f, v, 1, 1.f); } } }
        if (kind == 2 && L < 2) { Rng q(seed * 3 + 4); for (int k = 0; k < 5; ++k) { float a = q.r(0, 6.28f); Vec3 p(std::cos(a) * .06f, 0, std::sin(a) * .06f), d = normalize(Vec3(std::cos(a) * .25f, 1, std::sin(a) * .25f)); VA v; v.slice = sGrass; v.sway = 1; v.phase = q.f(); v.rnd = v.phase; v.hue = .5f; float u0, u1; strip(7, u0, u1); blade(M.leaf[L], p, d, 1.15f, .085f, .35f, segs, u0, u1, .5f, v, 1, 1.f); } }
    }
    return M;
}
static void petalCard(Part& P, const Vec3& c, const Vec3& axis, const Vec3& dir, float len, float wid, float cup, int cell, const VA& v, float ao) { Card k; k.p = c; k.d = normalize(dir); k.n = axis; k.len = len; k.w = wid; k.sway = v.sway; k.phase = v.phase; k.rnd = v.rnd; k.hue = v.hue; k.ao = ao; k.crown = 1; k.slice = sFlowers; float u0, u1, v0, v1; cellUV(cell, u0, u1, v0, v1); emitCard(P, k, 2, 2, cup, .25f, 1, .35f, c - axis, Vec3(1, 1, 1), u0, u1, v0, v1); }
static MeshB buildBed(uint32_t seed, int kind) {           // radius 0.5, real metres
    static const char* nm[6] = { "tulips", "daisies", "lavender", "geraniums", "cosmos", "pansies" }; MeshB M; M.name = nm[kind]; M.group = gFlower; M.height = .45f; M.radius = .62f;
    for (int L = 0; L < 3; ++L) {
        Part& F = M.leaf[L]; Rng g(seed * 11 + kind); float keep = L == 0 ? 1.f : L == 1 ? .62f : .36f, gs = L == 0 ? 1.f : L == 1 ? 1.25f : 1.6f; float u0, u1, v0, v1; auto stemB = [&](const Vec3& p, const Vec3& d, float len, float w, const VA& v) { float a0, a1; strip(0, a0, a1); for (int x = 0; x < (L ? 1 : 2); ++x) blade(F, p, x ? normalize(Vec3(d.z, d.y, -d.x)) : d, len, w, .0f, L ? 1 : 2, a0, a1, .5f, v, .8f, .8f); };
        int n = kind == 0 ? 40 : kind == 1 ? 70 : kind == 2 ? 130 : kind == 3 ? 24 : kind == 4 ? 52 : 70;
        for (int k = 0; k < n; ++k) {
            float a = k * 2.399963f + g.r(-.3f, .3f), rr = std::sqrt((k + .5f) / n) * .50f; Vec3 p(std::cos(a) * rr, 0, std::sin(a) * rr); float lean = rr * .55f; Vec3 d = normalize(Vec3(std::cos(a) * lean + g.r(-.12f, .12f), 1, std::sin(a) * lean + g.r(-.12f, .12f))); VA v; v.slice = sGrass; v.sway = .8f; v.phase = g.f(); v.rnd = g.f(); v.hue = .5f + .3f * g.g(); float h1 = g.f(), h2 = g.f(), h3 = g.f(); bool kept = hashf(k, 9, seed) <= keep; if (!kept) continue;
            if (kind == 0) { float h = mixf(.30f, .42f, h1); stemB(p, d, h, .012f, v); Vec3 c = p + d * h; VA f = v; Vec3 e = perp(d); float open = mixf(.10f, .38f, h2); for (int j = 0; j < (L == 2 ? 3 : 6); ++j) { float q = (j * (L == 2 ? 2 : 1)) * kPi / 3 + (j >= 3 ? .0f : .0f); Vec3 o = e * std::cos(q) + cross(d, e) * std::sin(q); Vec3 dir = normalize(d + o * (open + (j & 1 ? .06f : 0))); petalCard(F, c + o * .010f, normalize(o * -1.f + d * .2f), dir, .066f * gs, .054f * gs, -.55f, 0, f, .95f); } if (L < 2) for (int j = 0; j < 2; ++j) { float q = a + j * 2.5f + h3 * 3; cellUV(8, u0, u1, v0, v1); VA w = v; w.slice = sFlowers; blade(F, p, normalize(Vec3(std::cos(q) * .45f, 1, std::sin(q) * .45f)), mixf(.18f, .28f, h3), .052f, .65f, L ? 2 : 3, u0, u1, .4f, w, .85f, 1.f, 0, v0, v1); } }
            else if (kind == 1 || kind == 4 || kind == 5) { float h = kind == 1 ? mixf(.22f, .36f, h1) : kind == 4 ? mixf(.28f, .48f, h1) : mixf(.10f, .17f, h1); stemB(p, d, h, .007f, v); Vec3 c = p + d * h; Vec3 ax = normalize(d + Vec3(0, kind == 5 ? .1f : .5f, 0) + Vec3(std::cos(a), 0, std::sin(a)) * (kind == 5 ? .9f : .25f) + Vec3(h2 - .5f, 0, h3 - .5f) * .5f); float sz = (kind == 1 ? .062f : kind == 4 ? .075f : .062f) * gs * mixf(.85f, 1.15f, h3); Vec3 e = perp(ax); Vec3 dir = kind == 5 ? normalize(Vec3(0, 1, 0) - ax * ax.y) : normalize(e * std::cos(h2 * 6.3f) + cross(ax, e) * std::sin(h2 * 6.3f)); petalCard(F, c - dir * (sz * .5f), ax, dir, sz, sz, .5f, kind == 1 ? 1 : kind == 4 ? 5 : 7, v, 1); }
            else if (kind == 2) { float h = mixf(.22f, .34f, h1); stemB(p, d, h * .8f, .005f, v); cellUV(2, u0, u1, v0, v1); VA w = v; w.slice = sFlowers; for (int x = 0; x < (L == 2 ? 1 : 2); ++x) blade(F, p + d * (h * .62f), x ? normalize(Vec3(d.z, d.y, -d.x)) : d, .14f * mixf(.8f, 1.2f, h2), .062f * gs, .05f, 1, u0 + .05f, u1 - .05f, .4f, w, 1, 1.f, 0, v0, v1); }
            else { float h = mixf(.20f, .34f, h1); stemB(p, d, h, .008f, v); Vec3 c = p + d * h; float sz = .115f * mixf(.8f, 1.15f, h2) * gs; for (int x = 0; x < (L ? 1 : 3); ++x) { Vec3 ax = x == 0 ? normalize(d + Vec3(0, .6f, 0)) : normalize(rotate(Quat::rotY(x * 2.1f + h3 * 6), Vec3(.9f, .45f, 0))); Vec3 dir = normalizeSafe(Vec3(0, 1, 0) - ax * ax.y, perp(ax)); petalCard(F, c - dir * (sz * .5f), ax, dir, sz, sz, .9f, 3, v, 1); } }
        }
        // foliage
        int m = kind == 0 ? 60 : kind == 1 ? 190 : kind == 2 ? 170 : kind == 3 ? 220 : kind == 4 ? 170 : 240; int cell = kind == 0 ? 9 : kind == 1 ? 14 : kind == 2 ? 11 : kind == 3 ? 10 : kind == 4 ? 13 : 15;
        for (int k = 0; k < m; ++k) { float a = g.r(0, 6.28f), rr = std::sqrt(g.f()) * .52f, h1 = g.f(), h2 = g.f(), h3 = g.f(); if (hashf(k, 19, seed) > keep) continue; VA v; v.slice = sFlowers; v.sway = .5f; v.phase = h1; v.rnd = h2; v.hue = .5f + .25f * (h3 - .5f); cellUV(cell, u0, u1, v0, v1); Vec3 p(std::cos(a) * rr, 0, std::sin(a) * rr); float ln = kind == 3 ? mixf(.06f, .10f, h1) : kind == 5 ? mixf(.06f, .10f, h1) : kind == 2 ? mixf(.14f, .22f, h1) : mixf(.12f, .24f, h1); float wd = kind == 3 ? ln : kind == 1 ? ln * .6f : kind == 2 ? ln * .42f : kind == 4 ? ln * .7f : kind == 5 ? ln * .6f : ln * .30f; float q = a + (h2 - .5f) * 2.4f; if (kind == 3) { float h = mixf(.05f, .20f, h3); p.y = h; blade(F, p, normalize(Vec3(std::cos(q), .25f + .4f * h2, std::sin(q))), ln * gs, wd * gs, .6f, L ? 1 : 2, u0, u1, .55f, v, mixf(.45f, 1.f, h3), 1.f, 0, v0, v1); } else blade(F, p, normalize(Vec3(std::cos(q) * (.25f + .7f * h2), 1, std::sin(q) * (.25f + .7f * h2))), ln * gs, wd * gs, .9f, L ? 1 : 3, u0, u1, .5f, v, .85f, 1.f, 0, v0, v1); }
        mulch(M.bark[L], .60f, .040f, L == 0 ? 5 : 2, L == 0 ? 30 : 12, seed);
    }
    return M;
}
