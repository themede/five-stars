// =============================================================================
//  BreakNet.cpp - see the header. Cholesky, row by row, on the part of each
//  row that starts at its first entry (nothing to the left of it ever fills in).
// =============================================================================
#include "BreakNet.h"
#include <algorithm>
#include <cmath>
#if defined(_M_X64) || defined(__SSE2__)
#include <emmintrin.h>
#endif

namespace pm {

// Several running sums: the compiler may not reorder one, and this is where
// all the time goes. The same eight either way, so the same result anywhere.
static double dotRun(const double* a, const double* b, int n) {
    int i = 0;
    double sum = 0.0;
#if defined(_M_X64) || defined(__SSE2__)
    if (n >= 8) {
        __m128d s0 = _mm_setzero_pd(), s1 = s0, s2 = s0, s3 = s0;
        for (; i + 8 <= n; i += 8) {
            s0 = _mm_add_pd(s0, _mm_mul_pd(_mm_loadu_pd(a + i), _mm_loadu_pd(b + i)));
            s1 = _mm_add_pd(s1, _mm_mul_pd(_mm_loadu_pd(a + i + 2), _mm_loadu_pd(b + i + 2)));
            s2 = _mm_add_pd(s2, _mm_mul_pd(_mm_loadu_pd(a + i + 4), _mm_loadu_pd(b + i + 4)));
            s3 = _mm_add_pd(s3, _mm_mul_pd(_mm_loadu_pd(a + i + 6), _mm_loadu_pd(b + i + 6)));
        }
        double t[2];
        _mm_storeu_pd(t, _mm_add_pd(_mm_add_pd(s0, s1), _mm_add_pd(s2, s3)));
        sum = t[0] + t[1];
    }
#else
    if (n >= 8) {
        double s[8] = {};
        for (; i + 8 <= n; i += 8) for (int k = 0; k < 8; ++k) s[k] += a[i + k] * b[i + k];
        sum = (((s[0] + s[2]) + (s[4] + s[6])) + ((s[1] + s[3]) + (s[5] + s[7])));
    }
#endif
    for (; i < n; ++i) sum += a[i] * b[i];
    return sum;
}

static void axes(const Vec3& n, Vec3 e[3]) {
    e[0] = n;
    e[1] = normalize(cross(std::fabs(n.x) < 0.7f ? Vec3(1, 0, 0) : Vec3(0, 1, 0), n));
    e[2] = cross(n, e[1]);
}

void BreakNet::build(int blocks, const NetLink* links, int count, int hold, const double* rest) {
    m_n = blocks * 6;
    m_first.resize((size_t)m_n);
    m_at.resize((size_t)m_n);
    m_inv.resize((size_t)m_n);
    for (int i = 0; i < m_n; ++i) m_first[(size_t)i] = i / 6 * 6;
    for (int k = 0; k < count; ++k) {
        const NetLink& l = links[k];
        if (l.b < 0) continue;
        const int hi = std::max(l.a, l.b), lo = std::min(l.a, l.b) * 6;
        for (int i = hi * 6; i < hi * 6 + 6; ++i) m_first[(size_t)i] = std::min(m_first[(size_t)i], lo);
    }
    size_t total = 0;
    for (int i = 0; i < m_n; ++i) {
        m_at[(size_t)i] = total;
        total += (size_t)(i - m_first[(size_t)i] + 1);
    }
    m_a.assign(total, 0.0);

    for (int k = 0; k < count; ++k) {
        const NetLink& l = links[k];
        Vec3 e[3];
        axes(l.n, e);
        for (int c = 0; c < 6; ++c) {
            const double s = c == 0 ? l.kn : c < 3 ? l.kt : c == 3 ? l.kw : l.kb;
            if (s <= 0.0) continue;
            // How far this one of the six stretches when a block moves by one.
            const Vec3 u = e[c % 3];
            double g[2][6];
            for (int side = 0; side < 2; ++side) {
                const float sg = side ? -1.0f : 1.0f;
                const Vec3 t = c < 3 ? u * sg : Vec3(), r = c < 3 ? cross(side ? l.rb : l.ra, u) * sg : u * sg;
                g[side][0] = t.x; g[side][1] = t.y; g[side][2] = t.z;
                g[side][3] = r.x; g[side][4] = r.y; g[side][5] = r.z;
            }
            const int at[2] = { l.a * 6, l.b * 6 };
            for (int p = 0; p < (l.b < 0 ? 1 : 2); ++p)
                for (int q = 0; q < (l.b < 0 ? 1 : 2); ++q) {
                    if (at[q] > at[p]) continue;
                    for (int i = 0; i < 6; ++i) {
                        double* r = row(at[p] + i) + at[q];
                        const double v = s * g[p][i];
                        const int last = p == q ? i : 5;
                        for (int j = 0; j <= last; ++j) r[j] += v * g[q][j];
                    }
                }
        }
    }
    for (int i = 0; i < m_n; ++i) {
        double* li = row(i);
        const int f = m_first[(size_t)i];
        // A breath of a spring to where it stands: a block that nothing holds
        // any more goes far away instead of dividing by nothing.
        const double full = (li[i] + (rest ? rest[i] : 0.0)) * (1.0 + 1.0e-10) + 1.0e-3;
        if (hold >= 0 && i / 6 == hold) {
            for (int j = f; j < i; ++j) li[j] = 0.0;
            li[i] = 1.0e15;
        } else {
            li[i] = full;
        }
        for (int j = f; j < i; ++j) {
            const double* lj = row(j);
            const int s = std::max(f, m_first[(size_t)j]);
            li[j] = (li[j] - dotRun(li + s, lj + s, j - s)) * m_inv[(size_t)j];
        }
        const double d = li[i] - dotRun(li + f, li + f, i - f);
        li[i] = std::sqrt(std::max(d, 1.0e-13 * full));
        m_inv[(size_t)i] = 1.0 / li[i];
    }
}

void BreakNet::solve(std::vector<double>& x) const {
    for (int i = 0; i < m_n; ++i) {
        const int f = m_first[(size_t)i];
        x[(size_t)i] = (x[(size_t)i] - dotRun(row(i) + f, x.data() + f, i - f)) * m_inv[(size_t)i];
    }
    for (int i = m_n - 1; i >= 0; --i) {
        const double v = x[(size_t)i] * m_inv[(size_t)i];
        x[(size_t)i] = v;
        const double* r = row(i);
        for (int j = m_first[(size_t)i]; j < i; ++j) x[(size_t)j] -= r[j] * v;
    }
}

NetForce BreakNet::force(const NetLink& l, const std::vector<double>& x) const {
    double d[3] = { 0, 0, 0 }, t[3] = { 0, 0, 0 };
    for (int side = 0; side < (l.b < 0 ? 1 : 2); ++side) {
        const double* u = &x[(size_t)(side ? l.b : l.a) * 6];
        const Vec3 r = side ? l.rb : l.ra;
        const double s = side ? -1.0 : 1.0;
        d[0] += s * (u[0] + u[4] * r.z - u[5] * r.y);
        d[1] += s * (u[1] + u[5] * r.x - u[3] * r.z);
        d[2] += s * (u[2] + u[3] * r.y - u[4] * r.x);
        for (int k = 0; k < 3; ++k) t[k] += s * u[3 + k];
    }
    const Vec3 dv((float)d[0], (float)d[1], (float)d[2]), tv((float)t[0], (float)t[1], (float)t[2]);
    const float dn = dot(dv, l.n), tn = dot(tv, l.n);
    const Vec3 across = dv - l.n * dn, bent = tv - l.n * tn;
    NetForce o;
    o.pull = l.kn * dn;
    o.shear = l.kt * length(across);
    o.bend = l.kb * length(bent);
    o.twist = l.kw * std::fabs(tn);
    o.f = (l.n * o.pull + across * l.kt) * -1.0f;
    o.m = (bent * l.kb + l.n * (l.kw * tn)) * -1.0f;
    return o;
}

} // namespace pm
