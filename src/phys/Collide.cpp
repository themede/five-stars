// =============================================================================
//  Collide.cpp - contact points for every pair of shapes. See Collide.h.
// =============================================================================
#include "Collide.h"
#include "Static.h"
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
int collideBoxTri(const BoxPose& A, const Vec3* t, float thick, float margin, Vec3& nOut, Vec3* pa,
                  Vec3* pb) {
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
        const float ab = std::fabs(best);
        const bool better = k == 2 ? s > best + 0.05f * ab + 0.001f : (k == 1 ? s > best + 0.02f * ab + 1.0e-4f : s > best);
        if (better || kind < 0) { best = s; kind = k; ia = i; je = j; bestL = L; }
        return true;
    };
    if (!consider(nT, 0, 0, 0)) return 0;
    if (!onlyFace) {
        for (int i = 0; i < 3; ++i) if (!consider(A.ax[i], 1, i, 0)) return 0;
        for (int i = 0; i < 3; ++i)
            for (int j = 0; j < 3; ++j)
                if (!consider(cross(A.ax[i], t[(j + 1) % 3] - t[j]), 2, i, j)) return 0;
    }
    if (kind < 0) return 0;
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
        return nc;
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
    return nc;
}

// -------------------------------------------------- capsule vs triangle ---
int collideCapsuleTri(const Vec3& a0, const Vec3& a1, float r, const Vec3* t, float thick, float margin,
                      Vec3* n, Vec3* pa, Vec3* pb) {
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
            else              { nn = nT; dist = side; }
        } else {
            nn = l > 1.0e-7f ? d / l : (dot(mid - t[0], nT) >= 0.0f ? nT : -nT);
            dist = l - thick;
        }
        out.q = q;
        out.nn = nn;
        out.depth = r - dist;
        out.pb = q - nn * dist;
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

} // namespace pm
