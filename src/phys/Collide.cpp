// =============================================================================
//  Collide.cpp - contact points for every pair of shapes. See Collide.h.
// =============================================================================
#include "Collide.h"
#include "Hull.h"
#include "Static.h"
#if defined(_MSC_VER)
#include <intrin.h>
#endif
#if defined(_M_X64) || defined(__SSE2__)
#include <emmintrin.h>
#endif
#include <algorithm>
#include <cmath>

namespace pm {

BoxPose boxPose(const Vec3& c, const Quat& q, const Vec3& half) {
    BoxPose p;
    p.c = c;
    p.ax[0] = rotate(q, Vec3(1, 0, 0));
    p.ax[1] = rotate(q, Vec3(0, 1, 0));
    p.ax[2] = rotate(q, Vec3(0, 0, 1));
    p.h[0] = half.x; p.h[1] = half.y; p.h[2] = half.z;
    return p;
}

static inline float boxReach(const BoxPose& b, const Vec3& L) {
    return b.h[0] * std::fabs(dot(b.ax[0], L)) + b.h[1] * std::fabs(dot(b.ax[1], L)) +
           b.h[2] * std::fabs(dot(b.ax[2], L));
}

void segSeg(const Vec3& p1, const Vec3& q1, const Vec3& p2, const Vec3& q2, Vec3& c1, Vec3& c2) {
    const Vec3 d1 = q1 - p1, d2 = q2 - p2, r = p1 - p2;
    const float a = dot(d1, d1), e = dot(d2, d2), f = dot(d2, r);
    float s, t;
    if (a <= 1.0e-12f && e <= 1.0e-12f) { s = t = 0.0f; }
    else if (a <= 1.0e-12f) { s = 0.0f; t = clampf(f / e, 0.0f, 1.0f); }
    else {
        const float c = dot(d1, r);
        if (e <= 1.0e-12f) { t = 0.0f; s = clampf(-c / a, 0.0f, 1.0f); }
        else {
            const float bb = dot(d1, d2), den = a * e - bb * bb;
            s = den > 1.0e-12f ? clampf((bb * f - c * e) / den, 0.0f, 1.0f) : 0.0f;
            t = (bb * s + f) / e;
            if (t < 0.0f) { t = 0.0f; s = clampf(-c / a, 0.0f, 1.0f); }
            else if (t > 1.0f) { t = 1.0f; s = clampf((bb - c) / a, 0.0f, 1.0f); }
        }
    }
    c1 = p1 + d1 * s;
    c2 = p2 + d2 * t;
}

// Clip polygon `in` (n points) to dot(p, nrm) <= off. Returns the count.
static int clipPlane(const Vec3* in, int n, const Vec3& nrm, float off, Vec3* out) {
    int m = 0;
    for (int i = 0; i < n; ++i) {
        const Vec3& p = in[i];
        const Vec3& q = in[(i + 1) % n];
        const float dp = dot(p, nrm) - off, dq = dot(q, nrm) - off;
        if (dp <= 0.0f) out[m++] = p;
        if ((dp < 0.0f) != (dq < 0.0f) && dp != dq) out[m++] = p + (q - p) * (dp / (dp - dq));
        if (m >= 15) break;
    }
    return m;
}

// Points of a patch: near duplicates merged (the deeper kept), then at most
// four, spread as wide as the patch. Two boxes turned a hair against each
// other clip to an octagon; eight points close in pairs, and two neighbours
// both took the impulse one point had last step (a tower of ten buzzed at
// 2 mm/s that way). Deepest first, then the one farthest from it, then the
// two that make the biggest quad. Compacts cand/dep in place; returns count.
static int keepFour(Vec3* cand, float* dep, int nc, const Vec3& L) {
    int m = 0;
    for (int k = 0; k < nc; ++k) {
        bool near = false;
        for (int q = 0; q < m; ++q) {
            const Vec3 d = cand[q] - cand[k];
            if (dot(d, d) < 1.0e-6f) {
                near = true;
                if (dep[k] > dep[q]) { cand[q] = cand[k]; dep[q] = dep[k]; }
                break;
            }
        }
        if (!near) { cand[m] = cand[k]; dep[m] = dep[k]; ++m; }
    }
    if (m <= 4) return m;
    int i0 = 0;
    for (int k = 1; k < m; ++k) if (dep[k] > dep[i0]) i0 = k;
    int i1 = -1;
    float best1 = -1.0f;
    for (int k = 0; k < m; ++k) {
        const Vec3 d = cand[k] - cand[i0];
        if (k != i0 && dot(d, d) > best1) { best1 = dot(d, d); i1 = k; }
    }
    int i2 = -1, i3 = -1;
    float hiA = 0.0f, loA = 0.0f;
    for (int k = 0; k < m; ++k) {
        if (k == i0 || k == i1) continue;
        const float a = dot(cross(cand[i1] - cand[i0], cand[k] - cand[i0]), L);
        if (a > hiA) { hiA = a; i2 = k; }
        if (a < loA) { loA = a; i3 = k; }
    }
    const int pick[4] = { i0, i1, i2, i3 };
    Vec3 c2[4];
    float d2[4];
    int n = 0;
    for (int q = 0; q < 4; ++q) {
        if (pick[q] < 0) continue;
        c2[n] = cand[pick[q]];
        d2[n] = dep[pick[q]];
        ++n;
    }
    for (int q = 0; q < n; ++q) { cand[q] = c2[q]; dep[q] = d2[q]; }
    return n;
}

// Signed distance from p to box B, the nearest surface point and the normal
// out of the box there.
static void pointVsPose(const Vec3& p, const BoxPose& B, Vec3& surf, Vec3& n, float& dist) {
    const Vec3 d = p - B.c;
    float l[3] = { dot(d, B.ax[0]), dot(d, B.ax[1]), dot(d, B.ax[2]) };
    const bool inside = std::fabs(l[0]) <= B.h[0] && std::fabs(l[1]) <= B.h[1] && std::fabs(l[2]) <= B.h[2];
    if (inside) {
        int k = 0;
        float best = B.h[0] - std::fabs(l[0]);
        for (int i = 1; i < 3; ++i) {
            const float g = B.h[i] - std::fabs(l[i]);
            if (g < best) { best = g; k = i; }
        }
        const float s = signf(l[k]);
        l[k] = s * B.h[k];
        surf = B.c + B.ax[0] * l[0] + B.ax[1] * l[1] + B.ax[2] * l[2];
        n = B.ax[k] * s;
        dist = -best;
        return;
    }
    for (int i = 0; i < 3; ++i) l[i] = clampf(l[i], -B.h[i], B.h[i]);
    surf = B.c + B.ax[0] * l[0] + B.ax[1] * l[1] + B.ax[2] * l[2];
    const Vec3 e = p - surf;
    dist = length(e);
    n = dist > 1.0e-9f ? e / dist : B.ax[1];
}

static inline float sdBox(const Vec3& p, const BoxPose& B) {
    Vec3 s, n;
    float d;
    pointVsPose(p, B, s, n, d);
    return d;
}

// ----------------------------------------------------------- box vs box ---
// Separating axes and face clipping: the contact a box resting on a box (or
// on a kerb, a step, a crate) actually has. Corner samples against the other
// box cannot do it: a corner sitting exactly on the other box's edge is as
// near its side face as its top, and gets pushed sideways (a stack of two
// sank 3 cm and was held up only by friction that way).
int collideBoxBox(const BoxPose& A, const BoxPose& B, float margin, Vec3& nOut, Vec3* pa, Vec3* pb) {
    const Vec3 T = B.c - A.c;
    float best = -1e30f;
    int kind = -1, ia = 0, ib = 0;       // kind 0 = face of A, 1 = face of B, 2 = edges
    Vec3 bestL;
    auto consider = [&](Vec3 L, int k, int i, int j) -> bool {
        const float len = length(L);
        if (len < 1.0e-5f) return true;            // parallel edges: nothing to learn
        L = L / len;
        const float d = dot(T, L);
        const float s = std::fabs(d) - (boxReach(A, L) + boxReach(B, L));
        if (s > margin) return false;              // a separating axis
        if (d < 0.0f) L = -L;                      // from A towards B
        // Prefer faces: an edge axis has to be clearly better to win, or a
        // box lying flat would flicker between face and edge contacts. The
        // tolerance is on |best|: as a share of a positive separation (a
        // contact found ahead of time) it would favour the edges instead,
        // and an edge axis equal to a face axis gave a box flying flat at a
        // wall one point instead of four - it hit at 100 km/h and spun up to
        // 420 rad/s.
        const float ab = std::fabs(best);
        const bool better = k == 2 ? s > best + 0.05f * ab + 0.001f : (k == 1 ? s > best + 0.02f * ab + 1.0e-4f : s > best);
        if (better || kind < 0) { best = s; kind = k; ia = i; ib = j; bestL = L; }
        return true;
    };
    for (int i = 0; i < 3; ++i) if (!consider(A.ax[i], 0, i, 0)) return 0;
    for (int j = 0; j < 3; ++j) if (!consider(B.ax[j], 1, 0, j)) return 0;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            if (!consider(cross(A.ax[i], B.ax[j]), 2, i, j)) return 0;
    if (kind < 0) return 0;

    if (kind == 2) {
        const Vec3 L = bestL;
        Vec3 ea = A.c, eb = B.c;
        for (int k = 0; k < 3; ++k) {
            if (k != ia) ea += A.ax[k] * (A.h[k] * signf(dot(A.ax[k], L)));
            if (k != ib) eb -= B.ax[k] * (B.h[k] * signf(dot(B.ax[k], L)));
        }
        segSeg(ea - A.ax[ia] * A.h[ia], ea + A.ax[ia] * A.h[ia], eb - B.ax[ib] * B.h[ib],
               eb + B.ax[ib] * B.h[ib], pa[0], pb[0]);
        nOut = -L;
        return dot(nOut, pb[0] - pa[0]) > -margin ? 1 : 0;
    }

    // Face contact. Reference box R (whose face is the plane), incident box I.
    const bool refA = kind == 0;
    const BoxPose& R = refA ? A : B;
    const BoxPose& I = refA ? B : A;
    const int ri = refA ? ia : ib;
    const Vec3 L = refA ? bestL : -bestL;          // out of R's face, towards I
    const float refOff = dot(R.c, L) + R.h[ri];
    // Incident face: the face of I most against L.
    int ij = 0;
    float most = 0.0f;
    for (int j = 0; j < 3; ++j) {
        const float d = std::fabs(dot(I.ax[j], L));
        if (d > most) { most = d; ij = j; }
    }
    const Vec3 inN = I.ax[ij] * (dot(I.ax[ij], L) > 0.0f ? -1.0f : 1.0f);
    const int u = (ij + 1) % 3, v = (ij + 2) % 3;
    const Vec3 fc = I.c + inN * I.h[ij];
    const Vec3 U = I.ax[u] * I.h[u], V = I.ax[v] * I.h[v];
    Vec3 poly[16] = { fc - U - V, fc + U - V, fc + U + V, fc - U + V };
    Vec3 tmp[16];
    int np = 4;
    for (int k = 0; k < 3 && np > 0; ++k) {
        if (k == ri) continue;
        const float c0 = dot(R.c, R.ax[k]);
        np = clipPlane(poly, np, R.ax[k], c0 + R.h[k], tmp);
        np = clipPlane(tmp, np, -R.ax[k], -(c0 - R.h[k]), poly);
    }
    Vec3 cand[16];
    float dep[16];
    int nc = 0;
    for (int k = 0; k < np; ++k) {
        const float depth = refOff - dot(poly[k], L);
        if (depth <= -margin) continue;
        cand[nc] = poly[k];
        dep[nc] = depth;
        ++nc;
    }
    nc = keepFour(cand, dep, nc, L);
    for (int k = 0; k < nc; ++k) {
        const Vec3 onI = cand[k];
        const Vec3 onR = cand[k] + L * dep[k];
        if (refA) { pa[k] = onR; pb[k] = onI; }
        else      { pa[k] = onI; pb[k] = onR; }
    }
    nOut = refA ? -L : L;                          // from B into A
    return nc;
}

// ------------------------------------------------------- capsule vs box ---
// The signed distance from a convex shape is convex along any line, so the
// deepest point of the axis is found by a golden-section search. Its ends are
// points of their own: a capsule lying on a face rests on both, one lying
// across an edge on the middle.
int collideCapsuleBox(const Vec3& a0, const Vec3& a1, float r, const BoxPose& B, float margin,
                      Vec3* n, Vec3* pa, Vec3* pb) {
    float ts[3];
    int nt = 0;
    const bool point = dot(a1 - a0, a1 - a0) < 1.0e-12f;
    if (point) {
        ts[nt++] = 0.0f;
    } else {
        float lo = 0.0f, hi = 1.0f;
        const float g = 0.6180340f;
        float x1 = hi - g * (hi - lo), x2 = lo + g * (hi - lo);
        float f1 = sdBox(lerp(a0, a1, x1), B), f2 = sdBox(lerp(a0, a1, x2), B);
        for (int it = 0; it < 22; ++it) {
            if (f1 < f2) { hi = x2; x2 = x1; f2 = f1; x1 = hi - g * (hi - lo); f1 = sdBox(lerp(a0, a1, x1), B); }
            else         { lo = x1; x1 = x2; f1 = f2; x2 = lo + g * (hi - lo); f2 = sdBox(lerp(a0, a1, x2), B); }
        }
        const float tm = 0.5f * (lo + hi);
        // Lying along a face: the ends of the stretch of axis over that face
        // rather than the ends of the axis - a long rail under a box gives
        // the box two points on it, not one to balance on.
        float te0 = 0.0f, te1 = 1.0f;
        {
            Vec3 sm, nm;
            float dd;
            pointVsPose(lerp(a0, a1, tm), B, sm, nm, dd);
            for (int k = 0; k < 3; ++k) {
                if (std::fabs(dot(nm, B.ax[k])) < 0.999f) continue;
                float c0 = 0.0f, c1 = 1.0f;
                bool ok = true;
                for (int j = 0; j < 3 && ok; ++j) {
                    if (j == k) continue;
                    const float p0 = dot(a0 - B.c, B.ax[j]), d = dot(a1 - a0, B.ax[j]);
                    if (std::fabs(d) < 1.0e-9f) { ok = std::fabs(p0) <= B.h[j]; continue; }
                    float u0 = (-B.h[j] - p0) / d, u1 = (B.h[j] - p0) / d;
                    if (u0 > u1) std::swap(u0, u1);
                    c0 = std::max(c0, u0);
                    c1 = std::min(c1, u1);
                    ok = c0 < c1;
                }
                if (ok && c1 - c0 > 1.0e-4f) { te0 = c0; te1 = c1; }
                break;
            }
        }
        const float d0 = sdBox(lerp(a0, a1, te0), B), d1 = sdBox(lerp(a0, a1, te1), B);
        const float dm = sdBox(lerp(a0, a1, tm), B);
        if (r - d0 > -margin) ts[nt++] = te0;
        if (r - d1 > -margin) ts[nt++] = te1;
        if (r - dm > -margin && dm < std::min(d0, d1) - 0.001f && tm > te0 + 0.001f && tm < te1 - 0.001f) ts[nt++] = tm;
    }
    int k = 0;
    for (int i = 0; i < nt; ++i) {
        const Vec3 p = lerp(a0, a1, ts[i]);
        Vec3 surf, nn;
        float dist;
        pointVsPose(p, B, surf, nn, dist);
        if (r - dist <= -margin) continue;
        n[k] = nn;
        pa[k] = p - nn * r;
        pb[k] = surf;
        ++k;
    }
    return k;
}

// --------------------------------------------------- capsule vs capsule ---
int collideCapsuleCapsule(const Vec3& a0, const Vec3& a1, float ra, const Vec3& b0, const Vec3& b1,
                          float rb, float margin, Vec3* n, Vec3* pa, Vec3* pb) {
    const Vec3 da = a1 - a0, db = b1 - b0;
    int k = 0;
    auto emit = [&](const Vec3& qa, const Vec3& qb) {
        const Vec3 d = qa - qb;
        const float l = length(d);
        if (ra + rb - l <= -margin) return;
        Vec3 nn;
        if (l > 1.0e-7f) nn = d / l;
        else {
            nn = cross(da, db);
            if (dot(nn, nn) < 1.0e-12f) nn = cross(da, std::fabs(da.y) < 0.9f ? Vec3(0, 1, 0) : Vec3(1, 0, 0));
            nn = normalizeSafe(nn, Vec3(0, 1, 0));
        }
        n[k] = nn;
        pa[k] = qa - nn * ra;
        pb[k] = qb + nn * rb;
        ++k;
    };
    const float la = length(da), lb = length(db);
    if (la > 1.0e-4f && lb > 1.0e-4f && length(cross(da, db)) < 0.1f * la * lb) {
        // Side by side: both ends of the overlap, or one rolls on the other.
        const Vec3 ua = da / la;
        float s0 = dot(b0 - a0, ua), s1 = dot(b1 - a0, ua);
        if (s0 > s1) std::swap(s0, s1);
        s0 = std::max(s0, 0.0f);
        s1 = std::min(s1, la);
        if (s1 - s0 > 0.02f * la) {
            for (const float s : { s0, s1 }) {
                const Vec3 qa = a0 + ua * s;
                emit(qa, lerp(b0, b1, segmentParam(b0, b1, qa)));
            }
            if (k) return k;
        }
    }
    Vec3 ca, cb;
    segSeg(a0, a1, b0, b1, ca, cb);
    emit(ca, cb);
    return k;
}

// ------------------------------------------------------ box vs triangle ---
// Separating axes (the triangle's normal, the box's three, the nine edge
// crosses), then: the box face against the triangle clipped to it, the
// triangle clipped to a box face, or the closest points of two edges.

// The corners of t farthest along L: is all of that a seam the surface goes on
// across? Then L is not a way out of the surface, only out of this triangle.
static bool onSeam(const Vec3* t, const Vec3& L, unsigned inner) {
    if (!inner) return false;
    const float d[3] = { dot(t[0], L), dot(t[1], L), dot(t[2], L) };
    const float top = std::max(d[0], std::max(d[1], d[2])) - 1.0e-4f;
    int n = 0, last = 0;
    bool on[3];
    for (int k = 0; k < 3; ++k) { on[k] = d[k] >= top; if (on[k]) { ++n; last = k; } }
    if (n == 3) return false;                       // the face itself
    if (n == 2) {
        const int e = on[0] && on[1] ? 0 : (on[1] && on[2] ? 1 : 2);
        return (inner >> e & 1u) != 0;
    }
    return (inner >> last & 1u) && (inner >> ((last + 2) % 3) & 1u);
}

static int crossed(const BoxPose& A, const Vec3* t, float thick, const Vec3& L, Vec3* pa, Vec3* pb);

int collideBoxTri(const BoxPose& A, const Vec3* t, float thick, float margin, Vec3& nOut, Vec3* pa,
                  Vec3* pb, unsigned inner) {
    Vec3 nT = cross(t[1] - t[0], t[2] - t[0]);
    const float ln = length(nT);
    if (ln < 1.0e-9f) return 0;
    nT = nT / ln;
    const float cside = dot(A.c - t[0], nT);
    bool onlyFace = false;
    if (thick <= 0.0f) {
        if (cside < -0.25f) return 0;              // well behind a one sided face: it belongs there
        onlyFace = cside < 0.0f;                   // came through: out the front
    }
    float best = -1e30f;
    int kind = -1, ia = 0, je = 0;                 // 0 tri face, 1 box face, 2 edges
    float back = -1e30f;                           // how far apart they are by a way that leans to its back
    Vec3 bestL;
    auto consider = [&](Vec3 L, int k, int i, int j) -> bool {
        const float len = length(L);
        if (len < 1.0e-5f) return true;
        L = L / len;
        const float bc = dot(A.c, L), br = boxReach(A, L);
        float tmin = dot(t[0], L), tmax = tmin;
        for (int q = 1; q < 3; ++q) {
            const float d = dot(t[q], L);
            tmin = std::min(tmin, d);
            tmax = std::max(tmax, d);
        }
        tmin -= thick;
        tmax += thick;
        const float sUp = (bc - br) - tmax;        // the box on the +L side
        const float sDn = tmin - (bc + br);        // ... on the -L side
        float s = sUp;
        if (k == 0 && (onlyFace || thick <= 0.0f)) {
            L = nT;                                 // one sided: always out the front
            s = (dot(A.c, nT) - boxReach(A, nT)) - dot(t[0], nT);
        } else if (sDn > sUp) {
            s = sDn;
            L = -L;
        }
        if (s > margin) return false;
        if (k != 0 && thick <= 0.0f && dot(L, nT) < -1.0e-3f) {                 // nothing is pushed out of its back
            back = std::max(back, s);
            return true;
        }
        // The side must be what the triangle holds out along L, or the box
        // touches it somewhere else.
        if (k == 2 && std::min(dot(t[j], L), dot(t[(j + 1) % 3], L)) < std::max(dot(t[0], L), std::max(dot(t[1], L), dot(t[2], L))) - 1.0e-4f) return true;
        const float ab = std::fabs(best);
        const bool better = k == 2 ? s > best + 0.05f * ab + 0.001f : (k == 1 ? s > best + 0.02f * ab + 1.0e-4f : s > best);
        if (better || kind < 0) { best = s; kind = k; ia = i; je = j; bestL = L; }
        return true;
    };
    if (!consider(nT, 0, 0, 0)) return 0;
    if (onlyFace) {
        // Behind the face, but has it come through it? A box standing on a
        // step is behind the riser too, and over its top edge by the hair it
        // sinks: only something well inside the triangle's sides came through.
        const float hair = -std::min(0.01f, 0.3f * std::min(A.h[0], std::min(A.h[1], A.h[2])));
        for (int i = 0; i < 6; ++i) {
            const Vec3 L = i < 3 ? A.ax[i] : normalizeSafe(cross(t[(i + 1) % 3] - t[i - 3], nT), nT);
            if (std::fabs(dot(L, nT)) > 0.7f) continue;
            const float c = dot(A.c, L), r = boxReach(A, L);
            const float a = dot(t[0], L), b = dot(t[1], L), e = dot(t[2], L);
            if (std::max(c - r - std::max(a, std::max(b, e)), std::min(a, std::min(b, e)) - c - r) > hair) return 0;
        }
    }
    if (!onlyFace) {
        for (int i = 0; i < 3; ++i) if (!consider(A.ax[i], 1, i, 0)) return 0;
        for (int i = 0; i < 3; ++i)
            for (int j = 0; j < 3; ++j)
                if (!consider(cross(A.ax[i], t[(j + 1) % 3] - t[j]), 2, i, j)) return 0;
    }
    if (kind < 0) return 0;
    if (back > 1.0e-4f && best < 0.0f) return 0;    // beside its open edge and under it: clear of it all the same
    if (kind != 0 && onSeam(t, bestL, inner)) {
        kind = 0;                                   // the seam is not a side: out of the face, whatever it says there
        bestL = cside >= 0.0f ? nT : -nT;
    }
    const Vec3 L = bestL;                          // from the triangle into the box
    nOut = L;

    if (kind == 2) {
        Vec3 e = A.c;
        for (int k = 0; k < 3; ++k)
            if (k != ia) e -= A.ax[k] * (A.h[k] * signf(dot(A.ax[k], L)));
        segSeg(e - A.ax[ia] * A.h[ia], e + A.ax[ia] * A.h[ia], t[je], t[(je + 1) % 3], pa[0], pb[0]);
        pb[0] += L * thick;
        return dot(L, pa[0] - pb[0]) < margin ? 1 : 0;
    }

    Vec3 poly[16], tmp[16], cand[16];
    float dep[16];
    int np = 0, nc = 0;
    if (kind == 0) {
        // The box face most against L, clipped to the triangle's sides.
        int ij = 0;
        float most = 0.0f;
        for (int j = 0; j < 3; ++j) {
            const float d = std::fabs(dot(A.ax[j], L));
            if (d > most) { most = d; ij = j; }
        }
        const Vec3 inN = A.ax[ij] * (dot(A.ax[ij], L) > 0.0f ? -1.0f : 1.0f);
        const int u = (ij + 1) % 3, v = (ij + 2) % 3;
        const Vec3 fc = A.c + inN * A.h[ij];
        const Vec3 U = A.ax[u] * A.h[u], V = A.ax[v] * A.h[v];
        poly[0] = fc - U - V; poly[1] = fc + U - V; poly[2] = fc + U + V; poly[3] = fc - U + V;
        np = 4;
        for (int e = 0; e < 3 && np > 0; ++e) {
            const Vec3& p0 = t[e];
            const Vec3& p1 = t[(e + 1) % 3];
            const Vec3& p2 = t[(e + 2) % 3];
            Vec3 o = normalizeSafe(cross(p1 - p0, nT), Vec3());
            if (dot(o, p2 - p0) > 0.0f) o = -o;    // out of the triangle
            np = clipPlane(poly, np, o, dot(p0, o) + thick, tmp);
            for (int q = 0; q < np; ++q) poly[q] = tmp[q];
        }
        const float top = dot(t[0], L) + thick;
        for (int q = 0; q < np; ++q) {
            const float depth = top - dot(poly[q], L);
            if (depth <= -margin) continue;
            cand[nc] = poly[q];
            dep[nc] = depth;
            ++nc;
        }
        nc = keepFour(cand, dep, nc, L);
        for (int q = 0; q < nc; ++q) {
            pa[q] = cand[q];
            pb[q] = cand[q] + L * dep[q];
        }
        return nc || best > -0.001f ? nc : crossed(A, t, thick, L, pa, pb);
    }
    // kind 1: the triangle clipped to the box face that faces it.
    const float refOff = dot(A.c, -L) + A.h[ia];
    poly[0] = t[0]; poly[1] = t[1]; poly[2] = t[2];
    np = 3;
    for (int k = 0; k < 3 && np > 0; ++k) {
        if (k == ia) continue;
        const float c0 = dot(A.c, A.ax[k]);
        np = clipPlane(poly, np, A.ax[k], c0 + A.h[k] + thick, tmp);
        np = clipPlane(tmp, np, -A.ax[k], -(c0 - A.h[k]) + thick, poly);
    }
    for (int q = 0; q < np; ++q) {
        const float depth = refOff - dot(poly[q], -L) + thick;
        if (depth <= -margin) continue;
        cand[nc] = poly[q];
        dep[nc] = depth;
        ++nc;
    }
    nc = keepFour(cand, dep, nc, L);
    for (int q = 0; q < nc; ++q) {
        pb[q] = cand[q] + L * thick;
        pa[q] = cand[q] - L * (dep[q] - thick);
    }
    return nc || best > -0.001f ? nc : crossed(A, t, thick, L, pa, pb);
}

// -------------------------------------------------- capsule vs triangle ---
int collideCapsuleTri(const Vec3& a0, const Vec3& a1, float r, const Vec3* t, float thick, float margin,
                      Vec3* n, Vec3* pa, Vec3* pb, unsigned seams) {
    Vec3 nT = cross(t[1] - t[0], t[2] - t[0]);
    const float ln = length(nT);
    if (ln < 1.0e-9f) return 0;
    nT = nT / ln;
    const bool oneSided = thick <= 0.0f;
    const Vec3 mid = (a0 + a1) * 0.5f;
    // One candidate: axis point q and its closest point c on the triangle.
    struct Cand { Vec3 q, nn, pb; float depth; };
    auto make = [&](const Vec3& q, const Vec3& c, Cand& out) -> bool {
        const Vec3 d = q - c;
        const float l = length(d);
        const float side = dot(q - t[0], nT);
        float dist;
        Vec3 nn;
        if (oneSided) {
            if (side < -0.25f) return false;
            if (side >= 0.0f) { nn = l > 1.0e-7f ? d / l : nT; dist = l; }
            else {
                // Came through: out the front. Beside the triangle and not
                // even touching it, it did not.
                const Vec3 off = d - nT * side;
                if (l > r && dot(off, off) > 1.0e-8f) return false;
                nn = nT;
                dist = side;
            }
        } else {
            nn = l > 1.0e-7f ? d / l : (dot(mid - t[0], nT) >= 0.0f ? nT : -nT);
            dist = l - thick;
        }
        out.q = q;
        out.nn = nn;
        out.depth = r - dist;
        out.pb = q - nn * dist;
        // Past a seam: the triangle over there holds it, straight out of its face.
        if (seams && std::fabs(dot(nn, nT)) < 0.9998f && onSeam(t, nn, seams)) return false;
        return out.depth > -margin;
    };
    Cand ends[2], inner;
    bool okE[2] = { false, false }, okI = false;
    const bool point = dot(a1 - a0, a1 - a0) < 1.0e-12f;
    okE[0] = make(a0, closestOnTriangle(a0, t[0], t[1], t[2]), ends[0]);
    if (!point) {
        okE[1] = make(a1, closestOnTriangle(a1, t[0], t[1], t[2]), ends[1]);
        // The axis against each edge, and through the face.
        float bestD = 1e30f;
        for (int e = 0; e < 3; ++e) {
            Vec3 q, c;
            segSeg(a0, a1, t[e], t[(e + 1) % 3], q, c);
            const float d = length(q - c);
            Cand cc;
            if (d < bestD && make(q, closestOnTriangle(q, t[0], t[1], t[2]), cc)) { bestD = d; inner = cc; okI = true; }
        }
        const float s0 = dot(a0 - t[0], nT), s1 = dot(a1 - t[0], nT);
        if ((s0 < 0.0f) != (s1 < 0.0f)) {
            const Vec3 x = lerp(a0, a1, s0 / (s0 - s1));
            const Vec3 c = closestOnTriangle(x, t[0], t[1], t[2]);
            Cand cc;
            if (dot(x - c, x - c) < 1.0e-8f && make(x, c, cc)) { inner = cc; okI = true; }
        }
        const float endDepth = std::max(okE[0] ? ends[0].depth : -1e30f, okE[1] ? ends[1].depth : -1e30f);
        if (okI && inner.depth < endDepth + 0.001f) okI = false;
    }
    int k = 0;
    auto put = [&](const Cand& c) {
        n[k] = c.nn;
        pa[k] = c.q - c.nn * r;
        pb[k] = c.pb;
        ++k;
    };
    if (okE[0]) put(ends[0]);
    if (okE[1]) put(ends[1]);
    if (okI) put(inner);
    return k;
}


// ================================================================ hulls ===
// A flat-sided shape about the point the contact is worked out in: its corners
// and planes there, its faces and edges from the hull.
namespace {

struct Poly {
    const Hull* h = nullptr;
    Vec3  v[Hull::kMaxVerts];
    Vec3  n[Hull::kMaxFaces];
    float d[Hull::kMaxFaces];
    int   nv = 0, nf = 0;
    float vs[3][Hull::kMaxVerts], ns[3][Hull::kMaxFaces];       // the same by coordinate
};

// out[i] = point i along L. Written so that the compiler does four at once.
inline void along(const float* __restrict x, const float* __restrict y, const float* __restrict z, int n, const Vec3& L, float* __restrict out) {
    const float a = L.x, b = L.y, c = L.z;
    for (int i = 0; i < n; ++i) out[i] = x[i] * a + y[i] * b + z[i] * c;
}

void turned(const float (*from)[Hull::kMaxVerts], int n, const HullPose& P, const Vec3& c, float (*to)[Hull::kMaxVerts]) {
    for (int k = 0; k < 3; ++k) {
        const float* __restrict x = from[0];
        const float* __restrict y = from[1];
        const float* __restrict z = from[2];
        float* __restrict o = to[k];
        const float a = (&P.ax[0].x)[k], b = (&P.ax[1].x)[k], e = (&P.ax[2].x)[k], at = (&c.x)[k];
        for (int i = 0; i < n; ++i) o[i] = at + x[i] * a + y[i] * b + z[i] * e;
    }
}

void poseCorners(const HullPose& P, Vec3* v, Vec3& lo, Vec3& hi) {
    float vs[3][Hull::kMaxVerts];
    const int n = (int)P.h->verts.size();
    turned(P.h->vs, n, P, P.c, vs);
    lo = Vec3(1e30f);
    hi = Vec3(-1e30f);
    for (int i = 0; i < n; ++i) {
        v[i] = Vec3(vs[0][i], vs[1][i], vs[2][i]);
        lo = minV(lo, v[i]);
        hi = maxV(hi, v[i]);
    }
}

void pose(const HullPose& P, Poly& o) {
    o.h = P.h;
    o.nv = (int)P.h->verts.size();
    o.nf = (int)P.h->faces.size();
    turned(P.h->vs, o.nv, P, P.c, o.vs);
    for (int i = 0; i < o.nv; ++i) o.v[i] = Vec3(o.vs[0][i], o.vs[1][i], o.vs[2][i]);
    for (int k = 0; k < 3; ++k) {
        const float a = (&P.ax[0].x)[k], b = (&P.ax[1].x)[k], e = (&P.ax[2].x)[k];
        const float *x = P.h->ns[0], *y = P.h->ns[1], *z = P.h->ns[2];
        float* __restrict to = o.ns[k];
        for (int i = 0; i < o.nf; ++i) to[i] = x[i] * a + y[i] * b + z[i] * e;
    }
    for (int i = 0; i < o.nf; ++i) {
        o.n[i] = Vec3(o.ns[0][i], o.ns[1][i], o.ns[2][i]);
        o.d[i] = P.h->faces[(size_t)i].d + dot(o.n[i], P.c);
    }
}

const Hull& unitBox() {
    static const Hull box = [] {
        Vec3 p[8];
        for (int k = 0; k < 8; ++k) p[k] = Vec3((k & 1) ? 1.0f : -1.0f, (k & 2) ? 1.0f : -1.0f, (k & 4) ? 1.0f : -1.0f);
        Hull h;
        buildHull(p, 8, h);
        return h;
    }();
    return box;
}

void pose(const BoxPose& B, Poly& o) {
    const Hull& u = unitBox();
    o.h = &u;
    o.nv = 8;
    o.nf = 6;
    const Vec3 x = B.ax[0] * B.h[0], y = B.ax[1] * B.h[1], z = B.ax[2] * B.h[2];
    for (int i = 0; i < 8; ++i) o.v[i] = B.c + x * u.verts[(size_t)i].x + y * u.verts[(size_t)i].y + z * u.verts[(size_t)i].z;
    for (int i = 0; i < 6; ++i) {
        const Vec3& n = u.faces[(size_t)i].n;
        o.n[i] = B.ax[0] * n.x + B.ax[1] * n.y + B.ax[2] * n.z;
        o.d[i] = dot(o.n[i], B.c) + std::fabs(n.x) * B.h[0] + std::fabs(n.y) * B.h[1] + std::fabs(n.z) * B.h[2];
    }
    for (int k = 0; k < 3; ++k) {
        for (int i = 0; i < 8; ++i) o.vs[k][i] = (&o.v[i].x)[k];
        for (int i = 0; i < 6; ++i) o.ns[k][i] = (&o.n[i].x)[k];
    }
}

inline float lowest(const Vec3* v, int n, const Vec3& L, int& at) {
    float m = dot(v[0], L);
    at = 0;
    for (int i = 1; i < n; ++i) {
        const float d = dot(v[i], L);
        if (d < m) { m = d; at = i; }
    }
    return m;
}

inline float lowest(const Poly& P, const Vec3& L, int& at) {
    float d[Hull::kMaxVerts];
    along(P.vs[0], P.vs[1], P.vs[2], P.nv, L, d);
    float m = d[0];
    at = 0;
    for (int i = 1; i < P.nv; ++i) if (d[i] < m) { m = d[i]; at = i; }
    return m;
}

// The best way apart found so far. The same bias to faces as box against box,
// and for the same reasons.
struct Way {
    float s = -1e30f;
    int   kind = -1, ia = 0, ib = 0;
    Vec3  L;
    void offer(float t, int k, int a, int b, const Vec3& dir) {
        const float m = std::fabs(s);
        if (kind < 0 || t > (k == 2 ? s + 0.05f * m + 0.001f : (k == 1 ? s + 0.02f * m + 1.0e-4f : s))) {
            s = t; kind = k; ia = a; ib = b; L = dir;
        }
    }
    // Kept with no bias: the best two edges can do.
    void best(float t, int a, int b, const Vec3& dir) {
        if (t > s) { s = t; kind = 2; ia = a; ib = b; L = dir; }
    }
};

// A face won by its head start alone, and what lies over it does not account
// for how deep they are: the crossing of two edges beside it does.
bool edgeInstead(const Way& w, const Way& edge, const float* dep, int k) {
    if (edge.kind < 0 || edge.s <= w.s) return false;
    float d = 0.0f;
    for (int i = 0; i < k; ++i) d = std::max(d, dep[i]);
    return k == 0 || d < -0.5f * w.s - 0.0005f;
}

// Of the faces that meet in corner v, the one most against L.
int facing(const Poly& P, int v, const Vec3& L) {
    int best = 0;
    float low = 1e30f;
    for (int f = 0; f < P.nf; ++f) {
        const float d = dot(P.n[f], L);
        if (d >= low) continue;
        const Hull::Face& F = P.h->faces[(size_t)f];
        for (int k = 0; k < F.count; ++k)
            if (P.h->loop[(size_t)(F.first + k)] == v) { low = d; best = f; break; }
    }
    return best;
}

const int kRing = 2 * Hull::kMaxVerts + 8;      // every cut adds one corner at most

int ringOf(const Poly& P, int f, Vec3* out) {
    const Hull::Face& F = P.h->faces[(size_t)f];
    for (int k = 0; k < F.count; ++k) out[k] = P.v[P.h->loop[(size_t)(F.first + k)]];
    return F.count;
}

int cutRing(const Vec3* in, int n, const Vec3& nrm, float off, Vec3* out) {
    int m = 0;
    float dp = n ? dot(in[0], nrm) - off : 0.0f;
    const float d0 = dp;
    for (int i = 0; i < n; ++i) {
        const Vec3& p = in[i];
        const Vec3& q = in[i + 1 < n ? i + 1 : 0];
        const float dq = i + 1 < n ? dot(q, nrm) - off : d0;
        if (dp <= 0.0f && m < kRing) out[m++] = p;
        if ((dp < 0.0f) != (dq < 0.0f) && dp != dq && m < kRing) out[m++] = p + (q - p) * (dp / (dp - dq));
        dp = dq;
    }
    return m;
}

// Ring `ring` of n points cut to what is over the face with corners `face`
// (nf of them, normal N): the parts not deeper than -margin under the plane at
// `top`, four of them. Points as cut, and how deep.
int patch(Vec3* ring, int n, const Vec3* face, int nf, const Vec3& N, float top, float grow, float margin, Vec3* p, float* dep) {
    Vec3 tmp[kRing];
    Vec3 *a = ring, *b = tmp;
    for (int k = 0; k < nf && n > 0; ++k) {
        const Vec3& e0 = face[k];
        const Vec3 o = normalizeSafe(cross(face[k + 1 < nf ? k + 1 : 0] - e0, N), Vec3());
        n = cutRing(a, n, o, dot(e0, o) + grow, b);
        std::swap(a, b);
    }
    int m = 0;
    float dd[kRing];
    for (int k = 0; k < n; ++k) {
        const float d = top - dot(a[k], N);
        if (d <= -margin) continue;
        tmp[m] = a[k];                              // m <= k, so a == tmp is safe
        dd[m++] = d;
    }
    m = keepFourSteady(tmp, dd, m, N);
    for (int k = 0; k < m; ++k) { p[k] = tmp[k]; dep[k] = dd[k]; }
    return m;
}

// A shape run through by a triangle whose lowest corners are all off to the side
// of it, so nothing of its face lies over the triangle: the part of the
// triangle that is inside it, and how far each corner of that is from the
// surface the way out.
int crossed(const Poly& A, const Vec3* t, float thick, const Vec3& L, Vec3* pa, Vec3* pb) {
    Vec3 r0[kRing] = { t[0], t[1], t[2] }, r1[kRing];
    Vec3 *a = r0, *b = r1;
    int n = 3;
    for (int f = 0; f < A.nf && n > 0; ++f) {
        n = cutRing(a, n, A.n[f], A.d[f], b);
        std::swap(a, b);
    }
    float dep[kRing];
    for (int k = 0; k < n; ++k) {
        dep[k] = 1.0e30f;
        for (int f = 0; f < A.nf; ++f) {
            const float c = -dot(A.n[f], L);
            if (c > 1.0e-4f) dep[k] = std::min(dep[k], std::max(0.0f, A.d[f] - dot(a[k], A.n[f])) / c);
        }
    }
    n = keepFourSteady(a, dep, n, L);
    for (int k = 0; k < n; ++k) {
        pa[k] = a[k] - L * dep[k];
        pb[k] = a[k] + L * thick;
    }
    return n;
}

// From the way apart to the points. `ends` gives the two edges of a crossing:
// a0, a1 on A, b0, b1 on B.
template <class Ends>
int touching(const Poly& A, const Poly& B, const Way& w, const Way& edge, float margin, const Ends& ends, Vec3& nOut, Vec3* pa, Vec3* pb) {
    nOut = -w.L;
    auto crossing = [&](const Way& by) {
        nOut = -by.L;
        Vec3 e[4];
        ends(by, e);
        segSeg(e[0], e[1], e[2], e[3], pa[0], pb[0]);
        return dot(nOut, pa[0] - pb[0]) < margin ? 1 : 0;
    };
    if (w.kind == 2) return crossing(w);
    const bool refA = w.kind == 0;
    const Poly &R = refA ? A : B, &I = refA ? B : A;
    const int rf = refA ? w.ia : w.ib, iv = refA ? w.ib : w.ia;
    const Vec3 N = R.n[rf];
    Vec3 ring[kRing], face[Hull::kMaxVerts], p[4];
    float dep[4];
    const int ni = ringOf(I, facing(I, iv, N), ring), nr = ringOf(R, rf, face);
    int k = patch(ring, ni, face, nr, N, R.d[rf], 0.0f, margin, p, dep);
    if (edgeInstead(w, edge, dep, k)) return crossing(edge);
    if (k == 0) {
        // Past the end of the face, corner to corner: the corner nearest.
        p[0] = I.v[iv];
        dep[0] = -w.s;
        k = 1;
    }
    for (int i = 0; i < k; ++i) {
        const Vec3 onR = p[i] + N * dep[i];
        pa[i] = refA ? onR : p[i];
        pb[i] = refA ? p[i] : onR;
    }
    return k;
}

// Which of n numbers are below zero, a bit each.
struct Bits { uint64_t w[2]; };
inline Bits below(const float* v, int n) {
    Bits b = { { 0, 0 } };
#if defined(_M_X64) || defined(__SSE2__)
    for (int i = 0; i < n; i += 4) b.w[i >> 6] |= (uint64_t)_mm_movemask_ps(_mm_loadu_ps(v + i)) << (i & 63);
    if (n & 63) b.w[n >> 6] &= ((uint64_t)1 << (n & 63)) - 1;
#else
    for (int i = 0; i < n; ++i) b.w[i >> 6] |= (uint64_t)(v[i] < 0.0f) << (i & 63);
#endif
    return b;
}
inline int firstBit(uint64_t m) {
#if defined(_MSC_VER)
    unsigned long i;
    _BitScanForward64(&i, m);
    return (int)i;
#else
    return __builtin_ctzll(m);
#endif
}

struct Sides {                                      // a hull's edges, by coordinate
    float x[3][Hull::kMaxEdges + 2];
    int   n = 0;
    explicit Sides(const Poly& P) : n((int)P.h->edges.size()) {
        for (int i = 0; i < n; ++i) {
            const Hull::Edge& e = P.h->edges[(size_t)i];
            for (int k = 0; k < 3; ++k) x[k][i] = P.vs[k][e.b] - P.vs[k][e.a];
        }
    }
    Vec3 of(int i) const { return Vec3(x[0][i], x[1][i], x[2][i]); }
};

int hullHull(const Poly& A, const Poly& B, float margin, Vec3& nOut, Vec3* pa, Vec3* pb) {
    Way w, edge;                                    // L from A towards B
    // No corner of the other shape is farther out of a face than its lowest
    // is: a face that the last lowest corner already rules out needs no search.
    int at = 0;
    for (int i = 0; i < A.nf; ++i) {
        if (dot(B.v[at], A.n[i]) - A.d[i] <= w.s) continue;
        const float s = lowest(B, A.n[i], at) - A.d[i];
        if (s > margin) return 0;
        w.offer(s, 0, i, at, A.n[i]);
    }
    at = 0;
    for (int i = 0; i < B.nf; ++i) {
        if (dot(A.v[at], B.n[i]) - B.d[i] <= w.s) continue;
        const float s = lowest(A, B.n[i], at) - B.d[i];
        if (s > margin) return 0;
        w.offer(s, 1, at, i, -B.n[i]);
    }
    // Edge against edge. Only a pair whose normals' arcs cross (one's from A,
    // the other's turned round) can be the way apart: each one's faces are to
    // either side of the other. Which side is one bit, and nearly all pairs
    // are out by those alone. Every pair is asked, near or far: what holds a
    // sharp thing off one whose face it lies under may be edges a hand away.
    const Sides ea(A), eb(B);
    Bits sa[Hull::kMaxFaces], sb[Hull::kMaxFaces];
    float d[Hull::kMaxEdges + 2];
    for (int i = 0; i < A.nf; ++i) { along(eb.x[0], eb.x[1], eb.x[2], eb.n, A.n[i], d); sa[i] = below(d, eb.n); }
    for (int i = 0; i < B.nf; ++i) { along(ea.x[0], ea.x[1], ea.x[2], ea.n, B.n[i], d); sb[i] = below(d, ea.n); }
    for (int i = 0; i < ea.n; ++i) {
        const Hull::Edge& e = A.h->edges[(size_t)i];
        const int iw = i >> 6, ib = i & 63;
        for (int q = 0; q < 2; ++q)
            for (uint64_t m = sa[e.f0].w[q] ^ sa[e.f1].w[q]; m; m &= m - 1) {
                const int bit = firstBit(m), j = 64 * q + bit;
                const Hull::Edge& g = B.h->edges[(size_t)j];
                const uint64_t c = sb[g.f0].w[iw] >> ib & 1, o = sb[g.f1].w[iw] >> ib & 1;
                if (c == o || c == (sa[e.f1].w[q] >> bit & 1)) continue;
                const Vec3 u = ea.of(i), v = eb.of(j);
                Vec3 L = cross(u, v);
                const float ll = dot(L, L);
                if (ll < 2.5e-5f * dot(u, u) * dot(v, v)) continue;     // as good as parallel: the faces know
                L = L * (dot(L, A.n[e.f0] + A.n[e.f1]) > 0.0f ? 1.0f / std::sqrt(ll) : -1.0f / std::sqrt(ll));
                const float s = dot(L, B.v[g.a] - A.v[e.a]);
                if (s > margin) return 0;
                w.offer(s, 2, i, j, L);
                edge.best(s, i, j, L);
            }
    }
    return touching(A, B, w, edge, margin, [&](const Way& by, Vec3* p) {
        const Hull::Edge &e = A.h->edges[(size_t)by.ia], &g = B.h->edges[(size_t)by.ib];
        p[0] = A.v[e.a]; p[1] = A.v[e.b]; p[2] = B.v[g.a]; p[3] = B.v[g.b];
    }, nOut, pa, pb);
}

// A box is three directions: how far it reaches along anything is a sum, and
// its twelve edges are three.
int hullBox(const Poly& A, const BoxPose& B, float margin, Vec3& nOut, Vec3* pa, Vec3* pb) {
    Way w, edge;                                    // L from the hull towards the box
    float across[3][Hull::kMaxFaces], s[Hull::kMaxFaces];
    for (int k = 0; k < 3; ++k) along(A.ns[0], A.ns[1], A.ns[2], A.nf, B.ax[k], across[k]);
    along(A.ns[0], A.ns[1], A.ns[2], A.nf, B.c, s);
    for (int i = 0; i < A.nf; ++i)
        s[i] = s[i] - A.d[i] - (B.h[0] * std::fabs(across[0][i]) + B.h[1] * std::fabs(across[1][i]) + B.h[2] * std::fabs(across[2][i]));
    int f = 0;
    for (int i = 1; i < A.nf; ++i) if (s[i] > s[f]) f = i;
    if (s[f] > margin) return 0;
    int corner = 0;                                 // the box's lowest along that normal, as unitBox() has them
    w.offer(s[f], 0, f, 0, A.n[f]);
    int low = 0, side = 0;
    for (int k = 0; k < 3; ++k) {
        float d[Hull::kMaxVerts];
        along(A.vs[0], A.vs[1], A.vs[2], A.nv, B.ax[k], d);
        int a = 0, b = 0;
        for (int i = 1; i < A.nv; ++i) { if (d[i] < d[a]) a = i; if (d[i] > d[b]) b = i; }
        const float c = dot(B.c, B.ax[k]), up = d[a] - c - B.h[k], down = c - B.h[k] - d[b];
        if (up > margin || down > margin) return 0;
        const bool top = up >= down;
        const float was = w.s;
        w.offer(top ? up : down, 1, top ? a : b, 0, top ? -B.ax[k] : B.ax[k]);
        if (w.kind == 1 && w.s != was) { low = top ? a : b; side = top ? k : k + 3; }
    }
    for (int k = 0; k < 3; ++k) {
        const int m = (k + 1) % 3, o = (k + 2) % 3;
        for (size_t i = 0; i < A.h->edges.size(); ++i) {
            const Hull::Edge& e = A.h->edges[i];
            if (across[k][e.f0] * across[k][e.f1] >= 0.0f) continue;    // its arc does not cross that plane
            const Vec3 u = A.v[e.b] - A.v[e.a];
            Vec3 L = cross(u, B.ax[k]);
            const float ll = dot(L, L);
            if (ll < 2.5e-5f * dot(u, u)) continue;
            L = L * (dot(L, A.n[e.f0] + A.n[e.f1]) > 0.0f ? 1.0f / std::sqrt(ll) : -1.0f / std::sqrt(ll));
            const float t = dot(L, B.c - A.v[e.a]) - B.h[m] * std::fabs(dot(L, B.ax[m])) - B.h[o] * std::fabs(dot(L, B.ax[o]));
            if (t > margin) return 0;
            w.offer(t, 2, (int)i, k, L);
            edge.best(t, (int)i, k, L);
        }
    }
    Poly P;
    pose(B, P);
    if (w.kind == 0) { lowest(P, w.L, corner); w.ib = corner; }
    if (w.kind == 1) {
        // which of its six faces that is, among unitBox()'s
        const Vec3 N = side < 3 ? B.ax[side] : -B.ax[side - 3];
        int best = 0;
        for (int i = 1; i < P.nf; ++i) if (dot(P.n[i], N) > dot(P.n[best], N)) best = i;
        w.ia = low;
        w.ib = best;
    }
    return touching(A, P, w, edge, margin, [&](const Way& by, Vec3* p) {
        const Hull::Edge& e = A.h->edges[(size_t)by.ia];
        const Vec3 half = B.ax[by.ib] * B.h[by.ib];
        p[0] = A.v[e.a]; p[1] = A.v[e.b];
        // Nearly along a face, two of the four are as low: the one that crosses.
        float least = 1e30f;
        for (int q = 0; q < 4; ++q) {
            Vec3 c = B.c;
            bool lowestOne = true;
            for (int j = 1; j < 3; ++j) {
                const int k = (by.ib + j) % 3;
                const float d = dot(B.ax[k], by.L), to = (q >> (j - 1) & 1) ? 1.0f : -1.0f;
                if (d * to > 0.0f && B.h[k] * d * to > 1.0e-4f) lowestOne = false;
                c += B.ax[k] * (B.h[k] * to);
            }
            if (!lowestOne) continue;
            Vec3 x, y;
            segSeg(p[0], p[1], c - half, c + half, x, y);
            if (dot(x - y, x - y) < least) { least = dot(x - y, x - y); p[2] = c - half; p[3] = c + half; }
        }
    }, nOut, pa, pb);
}

} // namespace

HullPose hullPose(const Hull& h, const Vec3& c, const Quat& q) {
    HullPose p;
    p.h = &h;
    p.c = c;
    p.ax[0] = rotate(q, Vec3(1, 0, 0));
    p.ax[1] = rotate(q, Vec3(0, 1, 0));
    p.ax[2] = rotate(q, Vec3(0, 0, 1));
    return p;
}

static int crossed(const BoxPose& A, const Vec3* t, float thick, const Vec3& L, Vec3* pa, Vec3* pb) {
    Poly P;
    pose(A, P);
    return crossed(P, t, thick, L, pa, pb);
}

// The deepest point first would pick another corner of a level patch every
// step, as the depths flicker in their last bits, and a drum on its sixteen
// corners would never keep an impulse. So: the farthest along a direction that
// follows from the normal alone, the farthest from that, and the widest to
// either side, each with a lean that settles ties the same way every time.
// Depth counts, a millimetre of it for five centimetres: a stool on its side
// stands on the lower corners of its seat's edge, not on the upper ones that
// happen to be wider apart. (For less in a patch under an eighth of a metre,
// or a splinter coming down on one end would not be held by the other.) A
// point deeper than all of those by a real amount is let in after.
int pickFour(const Vec3* p, const float* dep, int n, const Vec3& L, int* pick) {
    float size2 = 0.0f;
    for (int k = 1; k < n; ++k) { const Vec3 d = p[k] - p[0]; size2 = std::max(size2, dot(d, d)); }
    const float weigh = std::min(50.0f, 400.0f * std::sqrt(size2));
    const Vec3 t1 = normalize(std::fabs(L.x) > 0.57f ? Vec3(L.y, -L.x, 0.0f) : Vec3(0.0f, L.z, -L.y)), t2 = cross(L, t1);
    const Vec3 u = t1 * 0.921f + t2 * 0.389f, v = t2 * 0.921f - t1 * 0.389f;
    pick[0] = 0;
    pick[1] = pick[2] = pick[3] = -1;
    float best = -1e30f;
    for (int k = 0; k < n; ++k) {
        const float s = dot(p[k], u) + 0.01f * dot(p[k], v) + weigh * dep[k];
        if (s > best) { best = s; pick[0] = k; }
    }
    best = -1e30f;
    for (int k = 0; k < n; ++k) {
        if (k == pick[0]) continue;
        const Vec3 d = p[k] - p[pick[0]];
        const float s = length(d) + 0.01f * dot(d, v) + weigh * dep[k];
        if (s > best) { best = s; pick[1] = k; }
    }
    const Vec3 along = normalizeSafe(p[pick[1]] - p[pick[0]], t1), side = cross(L, along);
    float hi = -1e30f, lo = -1e30f;
    for (int k = 0; k < n; ++k) {
        if (k == pick[0] || k == pick[1]) continue;
        const Vec3 d = p[k] - p[pick[0]];
        const float w = dot(d, side), s = std::fabs(w) + 0.01f * dot(d, along) + weigh * dep[k];
        if (w > 1.0e-5f && s > hi) { hi = s; pick[2] = k; }
        if (w < -1.0e-5f && s > lo) { lo = s; pick[3] = k; }
    }
    int deepest = 0;
    float held = -1e30f;
    for (int k = 1; k < n; ++k) if (dep[k] > dep[deepest]) deepest = k;
    for (int q = 0; q < 4; ++q) if (pick[q] >= 0) held = std::max(held, dep[pick[q]]);
    if (dep[deepest] > held + 0.0005f) {
        int q = pick[2] < 0 ? 2 : (pick[3] < 0 ? 3 : 0);
        if (pick[q] >= 0) {
            float near = 1e30f;
            for (int k = 0; k < 4; ++k) {
                const Vec3 d = p[pick[k]] - p[deepest];
                if (dot(d, d) < near) { near = dot(d, d); q = k; }
            }
        }
        pick[q] = deepest;
    }
    int k = 0;
    for (int q = 0; q < 4; ++q) if (pick[q] >= 0) pick[k++] = pick[q];
    return k;
}

int keepFourSteady(Vec3* p, float* dep, int n, const Vec3& L) {
    int m = 0;
    for (int k = 0; k < n; ++k) {
        bool twin = false;
        for (int q = 0; q < m && !twin; ++q) {
            const Vec3 d = p[q] - p[k];
            if (dot(d, d) < 1.0e-6f) {
                twin = true;
                if (dep[k] > dep[q]) { p[q] = p[k]; dep[q] = dep[k]; }
            }
        }
        if (!twin) { p[m] = p[k]; dep[m] = dep[k]; ++m; }
    }
    if (m <= 4) return m;
    int pick[4];
    const int k = pickFour(p, dep, m, L, pick);
    Vec3 c[4];
    float d[4];
    for (int q = 0; q < k; ++q) { c[q] = p[pick[q]]; d[q] = dep[pick[q]]; }
    for (int q = 0; q < k; ++q) { p[q] = c[q]; dep[q] = d[q]; }
    return k;
}

int collideHullHull(const HullPose& A, const HullPose& B, float margin, Vec3& n, Vec3* pa, Vec3* pb) {
    Poly a, b;
    pose(A, a);
    pose(B, b);
    return hullHull(a, b, margin, n, pa, pb);
}

int collideHullBox(const HullPose& A, const BoxPose& B, float margin, Vec3& n, Vec3* pa, Vec3* pb) {
    Poly a;
    pose(A, a);
    return hullBox(a, B, margin, n, pa, pb);
}

namespace {
double closest(const Vec3* a, int na, const Vec3d& by, const Vec3* b, int nb, Vec3d& pa, Vec3d& pb);
}

// ----------------------------------------------------- hull vs triangle ---
// As box against triangle: the triangle's normal, the hull's faces, and edges
// against edges, where a triangle's edge can only push out sideways or up.
int collideHullTri(const HullPose& Ah, const Vec3* t, float thick, float margin, Vec3& nOut, Vec3* pa,
                   Vec3* pb, unsigned inner) {
    Vec3 nT = cross(t[1] - t[0], t[2] - t[0]);
    const float ln = length(nT);
    if (ln < 1.0e-9f) return 0;
    nT = nT / ln;
    const float d0 = dot(t[0], nT), cside = dot(Ah.c, nT) - d0;
    const bool oneSided = thick <= 0.0f;
    thick = std::max(thick, 0.0f);
    if (oneSided && cside < -0.25f) return 0;       // well behind it: it belongs there
    Poly A;
    pose(Ah, A);
    Way w, edge;                                    // L from the triangle into A
    float back = -1e30f;                            // see collideBoxTri
    int at;
    const Vec3 up = oneSided || cside >= 0.0f ? nT : -nT;
    {
        const float s = lowest(A, up, at) - dot(t[0], up) - thick;
        if (s > margin) return 0;
        w.offer(s, 0, at, 0, up);
    }
    const bool through = oneSided && cside < 0.0f;
    const float hair = -std::min(0.01f, 0.3f * Ah.h->thin);
    for (int i = 0; i < A.nf; ++i) {
        int v;
        const float s = lowest(t, 3, A.n[i], v) - A.d[i] - thick;
        if (s > margin) return 0;
        const float lean = dot(A.n[i], nT);
        if (through) {                              // see collideBoxTri
            if (std::fabs(lean) < 0.7f && s > hair) return 0;
        } else if (!(oneSided && lean > 1.0e-3f)) {
            w.offer(s, 1, v, i, -A.n[i]);
        } else {
            back = std::max(back, s);
        }
    }
    for (int k = 0; k < 3; ++k) {
        const Vec3 &t0 = t[k], &t1 = t[(k + 1) % 3];
        const Vec3 e = t1 - t0;
        const Vec3 o = cross(e, nT);                // out of the triangle, across this edge
        if (through) {
            const Vec3 ou = normalizeSafe(o, nT);
            if (lowest(A, ou, at) - dot(t0, ou) > hair) return 0;
            continue;
        }
        if (inner >> k & 1u) continue;
        float across[Hull::kMaxFaces];
        along(A.ns[0], A.ns[1], A.ns[2], A.nf, e, across);
        for (size_t i = 0; i < A.h->edges.size(); ++i) {
            const Hull::Edge& ea = A.h->edges[i];
            if (across[ea.f0] * across[ea.f1] >= 0.0f) continue;
            const Vec3 &na = A.n[ea.f0], &nb = A.n[ea.f1];
            const Vec3 &a0 = A.v[ea.a], &a1 = A.v[ea.b];
            const Vec3 u = a1 - a0;
            Vec3 L = cross(u, e);
            const float ll = dot(L, L);
            if (ll < 2.5e-5f * dot(u, u) * dot(e, e)) continue;
            L = L * (dot(L, na + nb) > 0.0f ? -1.0f / std::sqrt(ll) : 1.0f / std::sqrt(ll));
            if (dot(L, o) < 0.0f) continue;
            const float s = dot(L, a0 - t0) - thick;
            if (s > margin) return 0;
            if (oneSided && dot(L, nT) < 0.0f) { back = std::max(back, s); continue; }
            w.offer(s, 2, (int)i, k, L);
            edge.best(s, (int)i, k, L);
        }
    }
    if (back > 1.0e-4f && w.s < 0.0f) return 0;
    if (edge.kind >= 0 && onSeam(t, edge.L, inner)) edge.kind = -1;
    if (w.kind != 0 && onSeam(t, w.L, inner)) {
        w.kind = 0;
        w.L = up;
        w.s = lowest(A, up, w.ia) - dot(t[0], up) - thick;
    }
    const Vec3 L = w.L;
    nOut = L;
    auto crossing = [&](const Way& by) {
        nOut = by.L;
        const Hull::Edge& ea = A.h->edges[(size_t)by.ia];
        segSeg(A.v[ea.a], A.v[ea.b], t[by.ib], t[(by.ib + 1) % 3], pa[0], pb[0]);
        pb[0] += by.L * thick;
        return dot(by.L, pa[0] - pb[0]) < margin ? 1 : 0;
    };
    if (w.kind == 2) return crossing(w);
    // Nothing of the face over the triangle: run through by it, or touching the
    // round of a thick one's rim.
    auto aside = [&]() {
        const int c = crossed(A, t, thick, L, pa, pb);
        if (c || thick <= 0.0f) return c;
        Vec3d qa, qb;
        const double d = closest(A.v, A.nv, Vec3d(), t, 3, qa, qb);
        if (d < 1.0e-6 || d - thick > margin) return 0;
        nOut = ((qa - qb) * (1.0 / d)).f();
        pa[0] = qa.f();
        pb[0] = qb.f() + nOut * thick;
        return 1;
    };
    Vec3 ring[kRing], face[Hull::kMaxVerts], p[4];
    float dep[4];
    int k;
    if (w.kind == 0) {
        const int ni = ringOf(A, facing(A, w.ia, L), ring);
        const bool front = dot(L, nT) > 0.0f;
        face[0] = t[0]; face[1] = front ? t[1] : t[2]; face[2] = front ? t[2] : t[1];
        k = patch(ring, ni, face, 3, L, dot(t[0], L) + thick, thick, margin, p, dep);
        if (edgeInstead(w, edge, dep, k)) return crossing(edge);
        for (int i = 0; i < k; ++i) { pa[i] = p[i]; pb[i] = p[i] + L * dep[i]; }
        return k || w.s > -0.001f ? k : aside();
    }
    ring[0] = t[0]; ring[1] = t[1]; ring[2] = t[2];
    const int nr = ringOf(A, w.ib, face);
    k = patch(ring, 3, face, nr, A.n[w.ib], A.d[w.ib] + thick, thick, margin, p, dep);
    if (edgeInstead(w, edge, dep, k)) return crossing(edge);
    for (int i = 0; i < k; ++i) {
        pb[i] = p[i] + L * thick;
        pa[i] = p[i] - L * (dep[i] - thick);
    }
    return k || w.s > -0.001f ? k : aside();
}

// ------------------------------------------------------ closest points ---
// Gilbert, Johnson and Keerthi's walk (1988): the difference of two convex
// shapes is convex, and how far apart they are is how far it is from the
// origin. Keep up to four of its corners, find the nearest point of what they
// span, look for a corner farther that way, drop the ones not needed. In
// doubles: near touching, the direction is a difference of nearly equal
// numbers, and it is the contact's normal.
namespace {

struct Corner { Vec3d w, a, b; double l = 0; };

// The nearest point to the origin of what s[0..n) spans: weights set, corners
// with none dropped. Returns false if the origin is inside (n = 4).
void nearSegment(Corner* s, int& n) {
    const Vec3d d = s[1].w - s[0].w;
    const double dd = dot(d, d), t = dd > 0 ? -dot(s[0].w, d) / dd : 0;
    if (t <= 0) { s[0].l = 1; n = 1; return; }
    if (t >= 1) { s[0] = s[1]; s[0].l = 1; n = 1; return; }
    s[0].l = 1 - t;
    s[1].l = t;
}

void nearTriangle(Corner* s, int& n) {
    const Vec3d &a = s[0].w, &b = s[1].w, &c = s[2].w;
    const Vec3d ab = b - a, ac = c - a;
    const double d1 = -dot(ab, a), d2 = -dot(ac, a), d3 = -dot(ab, b), d4 = -dot(ac, b), d5 = -dot(ab, c), d6 = -dot(ac, c);
    auto one = [&](int i) { const Corner k = s[i]; s[0] = k; s[0].l = 1; n = 1; };
    auto two = [&](int i, int j, double t) {
        const Corner p = s[i], q = s[j];
        s[0] = p; s[1] = q; s[0].l = 1 - t; s[1].l = t; n = 2;
    };
    if (d1 <= 0 && d2 <= 0) return one(0);
    if (d3 >= 0 && d4 <= d3) return one(1);
    const double vc = d1 * d4 - d3 * d2;
    if (vc <= 0 && d1 >= 0 && d3 <= 0) return two(0, 1, d1 - d3 > 0 ? d1 / (d1 - d3) : 0);
    if (d6 >= 0 && d5 <= d6) return one(2);
    const double vb = d5 * d2 - d1 * d6;
    if (vb <= 0 && d2 >= 0 && d6 <= 0) return two(0, 2, d2 - d6 > 0 ? d2 / (d2 - d6) : 0);
    const double va = d3 * d6 - d5 * d4;
    if (va <= 0 && d4 - d3 >= 0 && d5 - d6 >= 0) return two(1, 2, (d4 - d3) + (d5 - d6) > 0 ? (d4 - d3) / ((d4 - d3) + (d5 - d6)) : 0);
    const double k = va + vb + vc;
    if (k <= 0) return two(0, 1, 0.5);              // no area: any of it will do for a start
    s[0].l = va / k;
    s[1].l = vb / k;
    s[2].l = vc / k;
}

inline Vec3d spanned(const Corner* s, int n) {
    Vec3d v;
    for (int i = 0; i < n; ++i) v = v + s[i].w * s[i].l;
    return v;
}

bool nearTetra(Corner* s, int& n) {
    static const int f[4][4] = { { 0, 1, 2, 3 }, { 0, 2, 3, 1 }, { 0, 3, 1, 2 }, { 1, 3, 2, 0 } };
    Corner best[3];
    int bn = 0;
    double bd = 1e300;
    for (const int* k : f) {
        const Vec3d nn = cross(s[k[1]].w - s[k[0]].w, s[k[2]].w - s[k[0]].w);
        const double o = -dot(nn, s[k[0]].w), i = dot(nn, s[k[3]].w - s[k[0]].w);
        if (o * i > 0 && std::fabs(i) > 1e-18) continue;    // on the inside of this one
        Corner q[3] = { s[k[0]], s[k[1]], s[k[2]] };
        int m = 3;
        nearTriangle(q, m);
        const Vec3d v = spanned(q, m);
        if (dot(v, v) < bd) { bd = dot(v, v); bn = m; for (int j = 0; j < m; ++j) best[j] = q[j]; }
    }
    if (!bn) return false;
    n = bn;
    for (int j = 0; j < bn; ++j) s[j] = best[j];
    return true;
}

// Corners a (moved by `by`) and b, no radii. The distance, 0 if they overlap.
double closest(const Vec3* a, int na, const Vec3d& by, const Vec3* b, int nb, Vec3d& pa, Vec3d& pb) {
    Corner s[4];
    int n = 0;
    Vec3d v = Vec3d(a[0]) + by - Vec3d(b[0]);
    double vv = dot(v, v);
    for (int it = 0; it < 48; ++it) {
        int ia = 0, ib = 0;
        double la = 1e300, hb = -1e300;
        for (int i = 0; i < na; ++i) { const double d = a[i].x * v.x + a[i].y * v.y + a[i].z * v.z; if (d < la) { la = d; ia = i; } }
        for (int i = 0; i < nb; ++i) { const double d = b[i].x * v.x + b[i].y * v.y + b[i].z * v.z; if (d > hb) { hb = d; ib = i; } }
        Corner c;
        c.a = Vec3d(a[ia]) + by;
        c.b = Vec3d(b[ib]);
        c.w = c.a - c.b;
        if (n && vv - dot(v, c.w) <= 1e-9 * vv + 1e-16) break;      // nothing nearer that way
        bool again = false;
        for (int i = 0; i < n; ++i) again |= dot(s[i].w - c.w, s[i].w - c.w) == 0;
        if (again) break;
        const Corner keep[4] = { s[0], s[1], s[2], s[3] };
        const int had = n;
        s[n++] = c;
        if (n == 1) s[0].l = 1;
        else if (n == 2) nearSegment(s, n);
        else if (n == 3) nearTriangle(s, n);
        else if (!nearTetra(s, n)) return 0;
        const Vec3d u = spanned(s, n);
        const double uu = dot(u, u);
        if (had && uu >= vv) {                                      // as good as it gets in this many bits
            for (int i = 0; i < had; ++i) s[i] = keep[i];
            n = had;
            break;
        }
        v = u;
        vv = uu;
        if (vv < 1e-18) return 0;
    }
    pa = pb = Vec3d();
    for (int i = 0; i < n; ++i) { pa = pa + s[i].a * s[i].l; pb = pb + s[i].b * s[i].l; }
    return std::sqrt(vv);
}

// A shape as corners with a radius round them.
int corners(const ConvexShape& S, Vec3* v, float& r) {
    r = 0.0f;
    switch (S.kind) {
    case ConvexShape::Round: {
        r = S.r;
        v[0] = S.a0;
        v[1] = S.a1;
        const Vec3 d = S.a1 - S.a0;
        return dot(d, d) > 1.0e-12f ? 2 : 1;
    }
    case ConvexShape::Box:
        for (int k = 0; k < 8; ++k)
            v[k] = S.box.c + S.box.ax[0] * ((k & 1) ? S.box.h[0] : -S.box.h[0]) + S.box.ax[1] * ((k & 2) ? S.box.h[1] : -S.box.h[1]) +
                   S.box.ax[2] * ((k & 4) ? S.box.h[2] : -S.box.h[2]);
        return 8;
    case ConvexShape::Hull: {
        Vec3 lo, hi;
        poseCorners(S.hull, v, lo, hi);
        return (int)S.hull.h->verts.size();
    }
    case ConvexShape::Tri:
        r = std::max(S.r, 0.0f);
        for (int k = 0; k < 3; ++k) v[k] = S.t[k];
        return 3;
    }
    return 0;
}

} // namespace

// ------------------------------------------------------ capsule vs hull ---
// Where the axis comes nearest the hull says which way is out. Over a face,
// the stretch of axis over it touches at both ends; along an edge, both ends
// of the stretch beside it; else the one nearest point.
int collideCapsuleHull(const Vec3& a0, const Vec3& a1, float r, const HullPose& Bh, float margin,
                       Vec3* n, Vec3* pa, Vec3* pb) {
    Poly B;
    pose(Bh, B);
    const Vec3 ax[2] = { a0, a1 };
    const Vec3 along = a1 - a0;
    const bool point = dot(along, along) < 1.0e-12f;
    Vec3d qa, qb;
    const double dist = closest(ax, point ? 1 : 2, Vec3d(), B.v, B.nv, qa, qb);
    if (dist - r > margin) return 0;
    Vec3 N;
    int face = -1;
    if (dist > 1.0e-6) {
        N = ((qa - qb) * (1.0 / dist)).f();
        float best = 0.9995f;
        for (int f = 0; f < B.nf; ++f) {
            const float d = dot(B.n[f], N);
            if (d > best) { best = d; face = f; }
        }
    } else {
        // The axis itself is inside: out through the face it is least behind.
        float best = -1e30f;
        for (int f = 0; f < B.nf; ++f) {
            const float s = std::min(dot(a0, B.n[f]), dot(a1, B.n[f])) - B.d[f];
            if (s > best) { best = s; face = f; }
        }
    }
    int k = 0;
    auto put = [&](const Vec3& q, const Vec3& nn, float d) {
        if (r - d <= -margin) return;
        n[k] = nn;
        pa[k] = q - nn * r;
        pb[k] = q - nn * d;
        ++k;
    };
    // The share of the axis between two planes across it, from t0 to t1.
    float t0 = 0.0f, t1 = 1.0f;
    auto keep = [&](const Vec3& o, float off) {     // dot(p, o) <= off
        const float p = dot(a0, o) - off, d = dot(along, o);
        if (std::fabs(d) < 1.0e-9f) { if (p > 0.0f) t1 = -1.0f; return; }
        if (d > 0.0f) t1 = std::min(t1, -p / d);
        else t0 = std::max(t0, -p / d);
    };
    if (face >= 0) {
        const Vec3 fn = B.n[face];
        const Hull::Face& F = B.h->faces[(size_t)face];
        if (!point)
            for (int e = 0; e < F.count; ++e) {
                const Vec3 &p = B.v[B.h->loop[(size_t)(F.first + e)]], &q = B.v[B.h->loop[(size_t)(F.first + (e + 1) % F.count)]];
                const Vec3 o = normalizeSafe(cross(q - p, fn), Vec3());
                keep(o, dot(p, o));
            }
        if (!point && t1 - t0 > 1.0e-4f) {
            float least = 1.0e30f;
            for (const float s : { t0, t1 }) {
                const Vec3 q = a0 + along * s;
                const float d = dot(q, fn) - B.d[face];
                least = std::min(least, d);
                put(q, fn, d);
            }
            // (nearest a hair past the side of the face)
            if (k && dist > 1.0e-6 && least > (float)dist + 0.0005f) put(qa.f(), N, (float)dist);
            if (k) return k;
        }
        if (dist <= 1.0e-6) {
            const Vec3 q = point || dot(a0, fn) < dot(a1, fn) ? a0 : a1;
            put(q, fn, dot(q, fn) - B.d[face]);
            return k;
        }
    } else if (!point) {
        int v;
        const float top = -lowest(B, -N, v);
        const float la = length(along);
        for (const Hull::Edge& e : B.h->edges) {
            const Vec3 &p = B.v[e.a], &q = B.v[e.b];
            if (dot(p, N) < top - 2.0e-4f || dot(q, N) < top - 2.0e-4f) continue;
            const Vec3 u = q - p;
            const float lu = length(u);
            if (length(cross(u, along)) > 0.05f * lu * la) continue;
            keep(u / lu, dot(q, u / lu));
            keep(-u / lu, -dot(p, u / lu));
            if (t1 - t0 <= 1.0e-3f) break;
            float least = 1.0e30f;
            for (const float s : { t0, t1 }) {
                const Vec3 c = a0 + along * s;
                const Vec3 b = lerp(p, q, segmentParam(p, q, c));
                const float d = length(c - b);
                least = std::min(least, d);
                if (d > 1.0e-6f) put(c, (c - b) / d, d);
            }
            // (slightly askew, they come nearest between the two)
            if (k && least > (float)dist + 0.0005f) put(qa.f(), N, (float)dist);
            if (k) return k;
            break;
        }
    }
    put(qa.f(), N, (float)dist);
    return k;
}

// --------------------------------------------------- any of the shapes ---
Vec3 ConvexShape::centre() const {
    switch (kind) {
    case Round: return (a0 + a1) * 0.5f;
    case Box:   return box.c;
    case Hull:  return hull.c;
    case Tri:   return (t[0] + t[1] + t[2]) / 3.0f;
    }
    return Vec3();
}

void ConvexShape::bounds(Vec3& lo, Vec3& hi) const {
    switch (kind) {
    case Round:
        lo = minV(a0, a1) - Vec3(r);
        hi = maxV(a0, a1) + Vec3(r);
        break;
    case Box: {
        const Vec3 e(boxReach(box, Vec3(1, 0, 0)), boxReach(box, Vec3(0, 1, 0)), boxReach(box, Vec3(0, 0, 1)));
        lo = box.c - e;
        hi = box.c + e;
        break;
    }
    case Hull: {
        Vec3 v[pm::Hull::kMaxVerts];
        poseCorners(hull, v, lo, hi);
        break;
    }
    case Tri:
        lo = minV(t[0], minV(t[1], t[2])) - Vec3(r);
        hi = maxV(t[0], maxV(t[1], t[2])) + Vec3(r);
        break;
    }
}

int collide(const ConvexShape& A, const ConvexShape& B, float margin, Vec3* n, Vec3* pa, Vec3* pb) {
    typedef ConvexShape S;
    // Each pair is written one way round; the other way is the same, turned.
    const bool turn = (A.kind == S::Tri) || (B.kind == S::Hull && A.kind == S::Box) || (B.kind == S::Round && A.kind != S::Round);
    if (turn) {
        if (B.kind == S::Tri) return 0;
        const int k = collide(B, A, margin, n, pb, pa);
        for (int i = 0; i < k; ++i) n[i] = -n[i];
        return k;
    }
    int k = 0;
    if (A.kind == S::Round) {
        switch (B.kind) {
        case S::Round: return collideCapsuleCapsule(A.a0, A.a1, A.r, B.a0, B.a1, B.r, margin, n, pa, pb);
        case S::Box:   return collideCapsuleBox(A.a0, A.a1, A.r, B.box, margin, n, pa, pb);
        case S::Hull:  return collideCapsuleHull(A.a0, A.a1, A.r, B.hull, margin, n, pa, pb);
        case S::Tri:   return collideCapsuleTri(A.a0, A.a1, A.r, B.t, B.r, margin, n, pa, pb, B.inner);
        }
    } else if (A.kind == S::Box) {
        k = B.kind == S::Tri ? collideBoxTri(A.box, B.t, B.r, margin, n[0], pa, pb, B.inner)
                             : collideBoxBox(A.box, B.box, margin, n[0], pa, pb);
    } else {
        k = B.kind == S::Tri   ? collideHullTri(A.hull, B.t, B.r, margin, n[0], pa, pb, B.inner)
            : B.kind == S::Box ? collideHullBox(A.hull, B.box, margin, n[0], pa, pb)
                               : collideHullHull(A.hull, B.hull, margin, n[0], pa, pb);
    }
    for (int i = 1; i < k; ++i) n[i] = n[0];
    return k;
}

float distanceBetween(const ConvexShape& A, const ConvexShape& B, Vec3& pa, Vec3& pb, Vec3& n) {
    Vec3 a[Hull::kMaxVerts], b[Hull::kMaxVerts];
    float ra, rb;
    const int na = corners(A, a, ra), nb = corners(B, b, rb);
    Vec3d qa, qb;
    const double d = closest(a, na, Vec3d(), b, nb, qa, qb);
    if (d - ra - rb <= 0.0) return 0.0f;
    n = ((qa - qb) * (1.0 / d)).f();
    pa = qa.f() - n * ra;
    pb = qb.f() + n * rb;
    return (float)(d - ra - rb);
}

// Conservative advancement: the plane across the closest points keeps the two
// apart, so A can go on until it reaches that plane, and look again.
bool sweep(const ConvexShape& A, const ConvexShape& B, const Vec3& d, float& t, Vec3& n, Vec3& at) {
    if (B.kind == ConvexShape::Tri && B.r <= 0.0f) {
        const Vec3 nT = cross(B.t[1] - B.t[0], B.t[2] - B.t[0]);
        if (dot(nT, d) >= 0.0f || dot(nT, A.centre() - B.t[0]) < 0.0f) return false;
    }
    Vec3 a[Hull::kMaxVerts], b[Hull::kMaxVerts];
    float ra, rb;
    const int na = corners(A, a, ra), nb = corners(B, b, rb);
    const Vec3d by(d);
    const double r = (double)ra + rb, len = length(by), tol = 1.0e-4;
    double s = 0;
    Vec3d qa, qb;
    // (a handful do; a line brushing a round rim may take a hundred)
    for (int it = 0; it < 200; ++it) {
        const double dist = closest(a, na, by * s, b, nb, qa, qb);
        if (it == 0 && dist - r <= tol) {
            Vec3d out;
            if (dist > 0) out = (qa - qb) * (1.0 / dist);
            // In touch, give or take a millimetre, and not going in: free to go.
            if (dist > 0 && dist - r > -1.0e-3 && dot(by, out) >= -1.0e-3 * len) return false;
            t = 0.0f;
            Vec3 nn[4], pa[4], pb[4];
            const int k = collide(A, B, 1.0e-3f, nn, pa, pb);
            int deep = 0;
            for (int i = 1; i < k; ++i)
                if (dot(pa[i] - pb[i], nn[i]) < dot(pa[deep] - pb[deep], nn[deep])) deep = i;
            if (k) { n = nn[deep]; at = pb[deep]; return true; }
            n = dist > 0 ? out.f() : normalizeSafe(-d, Vec3(0, 1, 0));
            at = dist > 0 ? qb.f() + n * rb : A.centre();
            return true;
        }
        if (dist <= 0) break;                       // a hair past it: where it was last is the place
        const Vec3d out = (qa - qb) * (1.0 / dist);
        n = out.f();
        at = qb.f() + n * rb;
        if (dist - r <= tol) break;
        const double closing = -dot(by, out);
        if (closing <= 1.0e-9 * len) return false;
        s += (dist - r - 0.5 * tol) / closing;
        if (s > 1.0) return false;
    }
    t = (float)s;
    return true;
}

// In between: a line and a set of planes about `o`, `d` (n . p <= reach inside).
struct Slabs {
    double in = -1.0e300, out = 1.0e300;
    int    by = -1;                                 // the plane it came in through
    bool cut(double at, double rate, double reach, int which) {
        const double gap = at - reach;              // > 0: outside of this one
        if (std::fabs(rate) < 1.0e-300) return gap <= 0.0;
        const double s = -gap / rate;
        if (rate < 0.0) { if (s > in) { in = s; by = which; } }
        else            { out = std::min(out, s); }
        return in <= out;
    }
};

bool castRay(const ConvexShape& B, const Vec3& from, const Vec3& way, float& t, Vec3& n, bool& inside) {
    const Vec3d d(way);
    inside = false;
    const auto within = [&]() { t = 0.0f; n = normalizeSafe(-way, Vec3(0, 1, 0)); inside = true; return true; };
    switch (B.kind) {
    case ConvexShape::Box: {
        const Vec3d o = Vec3d(from) - Vec3d(B.box.c);
        Slabs s;
        for (int k = 0; k < 3; ++k) {
            const Vec3d ax(B.box.ax[k]);
            const double at = dot(o, ax), rate = dot(d, ax);
            if (!s.cut(at, rate, B.box.h[k], 2 * k) || !s.cut(-at, -rate, B.box.h[k], 2 * k + 1)) return false;
        }
        if (s.in > 1.0 || s.out < 0.0) return false;
        if (s.in < 0.0) return within();
        t = (float)s.in;
        n = (s.by & 1) ? -B.box.ax[s.by >> 1] : B.box.ax[s.by >> 1];
        return true;
    }
    case ConvexShape::Hull: {
        const Vec3d w = Vec3d(from) - Vec3d(B.hull.c);
        const Vec3d ax[3] = { Vec3d(B.hull.ax[0]), Vec3d(B.hull.ax[1]), Vec3d(B.hull.ax[2]) };
        const Vec3d o(dot(w, ax[0]), dot(w, ax[1]), dot(w, ax[2])), r(dot(d, ax[0]), dot(d, ax[1]), dot(d, ax[2]));
        Slabs s;
        const std::vector<Hull::Face>& faces = B.hull.h->faces;
        for (size_t i = 0; i < faces.size(); ++i) {
            const Vec3d fn(faces[i].n);
            if (!s.cut(dot(o, fn), dot(r, fn), faces[i].d, (int)i)) return false;
        }
        if (s.in > 1.0 || s.out < 0.0) return false;
        if (s.in < 0.0) return within();
        t = (float)s.in;
        const Vec3& fn = faces[(size_t)s.by].n;
        n = B.hull.ax[0] * fn.x + B.hull.ax[1] * fn.y + B.hull.ax[2] * fn.z;
        return true;
    }
    case ConvexShape::Round: {
        // The nearest of: the side of the cylinder between the ends, a ball at
        // each. Whichever is met first is the skin of the whole.
        const Vec3d ends[2] = { Vec3d(from) - Vec3d(B.a0), Vec3d(from) - Vec3d(B.a1) };
        const Vec3d ax = Vec3d(B.a1) - Vec3d(B.a0);
        const double r2 = (double)B.r * B.r, dd = dot(d, d), aa = dot(ax, ax);
        const double u = aa > 0.0 ? std::min(1.0, std::max(0.0, dot(ends[0], ax) / aa)) : 0.0;
        const Vec3d off = ends[0] - ax * u;
        if (dot(off, off) < r2) return within();
        double best = 2.0;
        Vec3d out;
        // o + d s at the distance r: the first root, if ahead
        auto root = [&](double a, double b, double c) { const double q = b * b - a * c; return a <= 0.0 || q < 0.0 || b >= 0.0 ? 2.0 : (-b - std::sqrt(q)) / a; };
        if (aa > 0.0) {
            const double da = dot(d, ax) / aa, oa = dot(ends[0], ax) / aa;
            const Vec3d dp = d - ax * da, op = ends[0] - ax * oa;
            const double s = root(dot(dp, dp), dot(op, dp), dot(op, op) - r2), h = oa + da * s;
            if (s >= 0.0 && s <= 1.0 && h >= 0.0 && h <= 1.0) { best = s; out = op + dp * s; }
        }
        for (const Vec3d& o : ends) {
            const double s = root(dd, dot(o, d), dot(o, o) - r2);
            if (s >= 0.0 && s < best) { best = s; out = o + d * s; }
        }
        if (best > 1.0) return false;
        t = (float)best;
        n = normalizeSafe(out.f(), Vec3(0, 1, 0));
        return true;
    }
    case ConvexShape::Tri: {
        if (B.r > 0.0f) {
            ConvexShape point;
            point.a0 = point.a1 = from;
            Vec3 at;
            if (!sweep(point, B, way, t, n, at)) return false;
            inside = t <= 0.0f;
            return true;
        }
        const Vec3d a = Vec3d(B.t[0]) - Vec3d(from), b = Vec3d(B.t[1]) - Vec3d(from), c = Vec3d(B.t[2]) - Vec3d(from);
        const Vec3d nT = cross(b - a, c - a);
        const double rate = dot(nT, d);
        if (rate >= 0.0) return false;
        const double s = dot(nT, a) / rate;
        if (s < 0.0 || s > 1.0) return false;
        // Which side of each edge it goes by. The neighbour over that edge has
        // the same product with the other sign, to the last bit.
        const double e0 = dot(d, cross(a, b)), e1 = dot(d, cross(b, c)), e2 = dot(d, cross(c, a));
        if (e0 > 0.0 || e1 > 0.0 || e2 > 0.0) return false;
        t = (float)s;
        n = normalizeSafe(nT.f(), Vec3(0, 1, 0));
        return true;
    }
    }
    return false;
}

} // namespace pm
