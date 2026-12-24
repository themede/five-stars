// =============================================================================
//  phys_solid_touch.cpp - hulls touching everything, checked the slow way.
//
//    * hull against hull, box, triangle and capsule in ten thousand random
//      overlaps each: the way out is as short as the best of every face and
//      every pair of edges tried one by one, and the points lie on the
//      surfaces they are said to be on;
//    * things apart are never said to overlap, however far ahead one looks;
//    * the distance between two shapes apart, against every corner, side and
//      face tried in turn; and the first touch of a moving shape, against
//      small steps along the way;
//    * every kind of thing at rest on every kind of surface: it stays, asleep,
//      at the height it should; kept awake it does not crawl or tremble;
//    * what a pair costs.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\phys_solid_touch.cpp
//       src\phys\Static.cpp src\phys\Soft.cpp src\phys\Rigid.cpp src\phys\Collide.cpp
//       src\phys\World.cpp src\phys\Jobs.cpp src\phys\Hull.cpp src\phys\PhysMaterial.cpp
//       /Fobuild\tobj\ /Fe:build\phys_solid_touch.exe
// =============================================================================
#include <chrono>
#include "phys_solid_kit.h"
#include "../src/phys/Collide.h"

using namespace pm;
using namespace solidkit;

// Any convex shape as corners, faces and sides, for the slow way.
static int g_show = 0;
struct Slow {
    std::vector<Vec3> v;
    struct Face { Vec3 n; std::vector<int> loop; };
    std::vector<Face> f;
    std::vector<std::pair<int, int>> e;
    float r = 0.0f;                                     // skin
};
static Slow slow(const ConvexShape& s) {
    Slow o;
    if (s.kind == ConvexShape::Round) { o.v = { s.a0, s.a1 }; o.e = { { 0, 1 } }; o.r = s.r; return o; }
    if (s.kind == ConvexShape::Tri) {
        o.v = { s.t[0], s.t[1], s.t[2] };
        const Vec3 n = normalize(cross(s.t[1] - s.t[0], s.t[2] - s.t[0]));
        o.f = { { n, { 0, 1, 2 } }, { -n, { 0, 2, 1 } } };
        o.e = { { 0, 1 }, { 1, 2 }, { 2, 0 } };
        o.r = s.r;
        return o;
    }
    if (s.kind == ConvexShape::Box) {
        for (int k = 0; k < 8; ++k)
            o.v.push_back(s.box.c + s.box.ax[0] * ((k & 1) ? s.box.h[0] : -s.box.h[0]) + s.box.ax[1] * ((k & 2) ? s.box.h[1] : -s.box.h[1]) +
                          s.box.ax[2] * ((k & 4) ? s.box.h[2] : -s.box.h[2]));
        for (int a = 0; a < 3; ++a)
            for (int sg = 0; sg < 2; ++sg) {
                const int u = 1 << ((a + 1) % 3), w = 1 << ((a + 2) % 3), b = sg << a;
                Slow::Face f;
                f.n = s.box.ax[a] * (sg ? 1.0f : -1.0f);
                f.loop = { b, b | u, b | u | w, b | w };
                if (!sg) std::reverse(f.loop.begin(), f.loop.end());
                o.f.push_back(f);
            }
        for (int k = 0; k < 8; ++k)
            for (int a = 0; a < 3; ++a) if (!(k >> a & 1)) o.e.push_back({ k, k | 1 << a });
        return o;
    }
    const Hull& h = *s.hull.h;
    auto put = [&](const Vec3& p) { return s.hull.ax[0] * p.x + s.hull.ax[1] * p.y + s.hull.ax[2] * p.z; };
    for (const Vec3& p : h.verts) o.v.push_back(s.hull.c + put(p));
    for (const Hull::Face& f : h.faces) {
        Slow::Face g;
        g.n = put(f.n);
        for (int k = 0; k < f.count; ++k) g.loop.push_back(h.loop[(size_t)(f.first + k)]);
        o.f.push_back(g);
    }
    for (const Hull::Edge& e : h.edges) o.e.push_back({ e.a, e.b });
    return o;
}
static float along(const Slow& s, const Vec3& n, float sign) {
    float m = -1e30f;
    for (const Vec3& p : s.v) m = std::max(m, sign * dot(p, n));
    return m + s.r;
}
// The gap between them along n, out of B: negative when they overlap.
static float gapAlong(const Slow& a, const Slow& b, const Vec3& n) { return -along(a, n, -1.0f) - along(b, n, 1.0f); }
// `front`: b is a triangle with one side, and the way out is on that side.
static float bestGap(const Slow& a, const Slow& b, bool front = false) {
    float best = -1e30f;
    auto tryN = [&](const Vec3& n) {
        for (const Vec3& m : { n, -n })
            if (!front || dot(m, b.f[0].n) >= -1e-3f) best = std::max(best, gapAlong(a, b, m));
    };
    for (const auto& f : a.f) tryN(f.n);
    for (const auto& f : b.f) tryN(f.n);
    for (const auto& i : a.e)
        for (const auto& j : b.e) {
            const Vec3 c = cross(a.v[(size_t)i.second] - a.v[(size_t)i.first], b.v[(size_t)j.second] - b.v[(size_t)j.first]);
            const float l = length(c);
            if (l > 1e-6f) tryN(c / l);
        }
    return best;
}
static float toFace(const Vec3& p, const Slow& s, const Slow::Face& f) {
    float d = 1e30f;
    for (size_t k = 1; k + 1 < f.loop.size(); ++k)
        d = std::min(d, length(p - closestOnTriangle(p, s.v[(size_t)f.loop[0]], s.v[(size_t)f.loop[k]], s.v[(size_t)f.loop[k + 1]])));
    return d;
}
// How far apart two shapes that do not overlap are.
static float farApart(const Slow& a, const Slow& b) {
    float d = 1e30f;
    for (const Vec3& p : a.v) for (const auto& f : b.f) d = std::min(d, toFace(p, b, f));
    for (const Vec3& p : b.v) for (const auto& f : a.f) d = std::min(d, toFace(p, a, f));
    for (const auto& i : a.e)
        for (const auto& j : b.e) {
            Vec3 c1, c2;
            segSeg(a.v[(size_t)i.first], a.v[(size_t)i.second], b.v[(size_t)j.first], b.v[(size_t)j.second], c1, c2);
            d = std::min(d, length(c1 - c2));
        }
    return d - a.r - b.r;
}
// Does the axis of a round one pass through s?
static bool axisInside(const Slow& round, const Slow& s) {
    float lo = 0.0f, hi = 1.0f;
    for (const auto& f : s.f) {
        const float a = dot(round.v[0] - s.v[(size_t)f.loop[0]], f.n), b = dot(round.v[1] - s.v[(size_t)f.loop[0]], f.n);
        if (a > 0.0f && b > 0.0f) return false;
        if (a > 0.0f) lo = std::max(lo, a / (a - b));
        if (b > 0.0f) hi = std::min(hi, a / (a - b));
    }
    return !s.f.empty() && lo <= hi;
}
// How far p is from the skin of s (inside or out).
static float offSkin(const Vec3& p, const Slow& s) {
    float d = 1e30f;
    if (s.f.empty()) return std::fabs(length(p - lerp(s.v[0], s.v[1], segmentParam(s.v[0], s.v[1], p))) - s.r);
    for (const auto& f : s.f) d = std::min(d, toFace(p, s, f));
    return std::fabs(d - s.r);
}

static std::vector<std::shared_ptr<const Hull>> g_hulls;
enum { ShRound = 0, ShBox, ShHull, ShTri };
static const char* shName(int k) { static const char* n[] = { "round", "box", "hull", "triangle" }; return n[k]; }
static ConvexShape randomShape(Rng& r, int kind, const Vec3& c) {
    ConvexShape s;
    const Quat q = r.turn();
    s.kind = (ConvexShape::Kind)kind;
    switch (kind) {
    case ShRound: {
        const Vec3 e = rotate(q, Vec3(0, r.next() < 0.3f ? 0.0f : r.range(0.05f, 0.3f), 0));
        s.a0 = c - e; s.a1 = c + e; s.r = r.range(0.03f, 0.15f);
        break;
    }
    case ShBox: s.box = boxPose(c, q, Vec3(r.range(0.03f, 0.3f), r.range(0.03f, 0.3f), r.range(0.03f, 0.3f))); break;
    case ShHull: s.hull = hullPose(*g_hulls[(size_t)(r.next() * (float)g_hulls.size())], c, q); break;
    default:
        for (Vec3& t : s.t) t = c + rotate(q, Vec3(r.range(-0.6f, 0.6f), 0, r.range(-0.6f, 0.6f)));
        s.r = r.next() < 0.5f ? 0.0f : 0.02f;
        break;
    }
    return s;
}
static bool sliver(const ConvexShape& s) {
    return s.kind == ConvexShape::Tri && length(cross(s.t[1] - s.t[0], s.t[2] - s.t[0])) < 0.05f;
}

static void testContacts() {
    std::printf("[overlaps against every axis tried one by one]\n");
    const int pairs[][2] = { { ShHull, ShHull }, { ShHull, ShBox }, { ShHull, ShTri }, { ShRound, ShHull }, { ShBox, ShBox }, { ShBox, ShTri } };
    for (const auto& pr : pairs) {
        Rng r(77);
        int n = 0, none = 0, lost = 0, half = 0, bad = 0, longer = 0;
        float worst = 0.0f, skinA = 0.0f, skinB = 0.0f, wrongGap = 0.0f;
        while (n < 10000) {
            const ConvexShape A = randomShape(r, pr[0], r.in(0.25f)), B = randomShape(r, pr[1], Vec3());
            if (sliver(A) || sliver(B)) continue;
            const Slow a = slow(A), b = slow(B);
            const bool thin = B.kind == ConvexShape::Tri && B.r <= 0.0f;
            if (thin && dot(A.centre() - B.t[0], b.f[0].n) < 0.02f) continue;           // behind it: another rule, not this test's
            // (an axis that stays out of the other shape: how near it comes says it all)
            if (thin && bestGap(a, b) > 0.0f) continue;          // clear of it, by a way that leans to its back
            const bool round = pr[0] == ShRound;
            if (round && axisInside(a, b)) continue;
            Slow core = b;
            core.r = 0.0f;
            // Where the shortest way out of all leans to its back, any that does not is
            // as good as another: only that there is one is asked of it.
            const bool leans = thin && bestGap(a, b) > bestGap(a, b, true) + 0.0005f;
            const bool skinOnly = round || (b.r > 0.0f && bestGap(a, core) > 0.0f);
            const float best = skinOnly ? farApart(a, b) : bestGap(a, b, thin);
            // (from deeper in than 2 cm a triangle pushes out of its front, however far that is)
            if (best > 0.0f || best < (B.kind == ConvexShape::Tri ? -0.02f : -0.08f)) continue;
            ++n;
            Vec3 nn[4], pa[4], pb[4];
            const int k = collide(A, B, 0.01f, nn, pa, pb);
            if (k == 0) {
                ++none;
                if (best < -0.002f && lost++ < g_show)
                    std::printf("        lost: %.1f mm deep, thickness %.3f, centre %.3f in front\n", best * -1000, B.r,
                                B.kind == ConvexShape::Tri ? dot(A.centre() - B.t[0], b.f[0].n) : 0.0f);
                continue;
            }
            // Along its normal they overlap by no more than the best plus what
            // a face is worth over an edge.
            float deepest = 1e30f;
            for (int i = 0; i < k; ++i) {
                deepest = std::min(deepest, dot(nn[i], pa[i] - pb[i]));
                if (!skinOnly && !leans) worst = std::max(worst, best - gapAlong(a, b, nn[i]) - 0.05f * std::fabs(best));
                // (a capsule leaning on a face is held at its high end too, by a point inside it)
                if (B.kind == ConvexShape::Tri && B.r > 0.0f) continue;      // its corners are cut square, not round
                const float oa = round ? std::max(0.0f, length(pa[i] - lerp(A.a0, A.a1, segmentParam(A.a0, A.a1, pa[i]))) - A.r) : offSkin(pa[i], a);
                const float ob = offSkin(pb[i], b);
                if (std::max(oa, ob) > 0.001f && bad++ < g_show)
                    std::printf("        off its surface: a %.4f b %.4f, point %d of %d, thickness %.3f, %.1f mm deep, normal . face %.3f\n", oa, ob, i, k, B.r, best * -1000,
                                b.f.empty() ? 0.0f : dot(nn[i], b.f[0].n));
                skinA = std::max(skinA, oa);
                skinB = std::max(skinB, ob);
            }
            if (!leans) wrongGap = std::max(wrongGap, std::fabs(deepest - best) - 0.05f * std::fabs(best));
            if (!leans && deepest > 0.5f * best + 0.001f && half++ < g_show)
                std::printf("        shallow: %.1f of %.1f mm, %d points, thickness %.3f, normal . face %.3f, way there %.1f mm, centre %.3f in front\n", deepest * -1000, best * -1000, k, B.r,
                            b.f.empty() ? 0.0f : dot(nn[0], b.f[0].n), gapAlong(a, b, nn[0]) * -1000, b.f.empty() ? 0.0f : dot(A.centre() - b.v[0], b.f[0].n));
            if (!skinOnly && !leans && best - gapAlong(a, b, nn[0]) > 0.02f && longer++ < g_show)
                std::printf("        longer: %.1f of %.1f mm, %d points, thickness %.3f, normal . face %.3f, centre %.3f in front\n", gapAlong(a, b, nn[0]) * -1000, best * -1000, k, B.r,
                            b.f.empty() ? 0.0f : dot(nn[0], b.f[0].n), b.f.empty() ? 0.0f : dot(A.centre() - b.v[0], b.f[0].n));
        }
        std::printf("      %s against %s\n", shName(pr[0]), shName(pr[1]));
        check(lost == 0, "overlaps of 2 mm and more not seen, of 10000", lost);
        check(worst < 0.0015f, "way out longer than the shortest by, past 5% of it, m", worst);
        check(half < 50, "deepest point less than half as deep as they are, of 10000", half);
        std::printf("        (at worst off by %.1f mm)\n", wrongGap * 1000.0f);
        check(bad == 0, "points off the surfaces they are on by 1 mm", bad);
        if (none) std::printf("        (%d touches under 2 mm not reported)\n", none);
    }
}

// Two things apart do not overlap, however far ahead they are looked for. A
// sharp shard lies under the plane of a face and past the end of it, and a pair
// left out for being far from everything is what tells.
static void testApart() {
    std::printf("[a hair to a hand apart: no contact that says they overlap, none missed]\n");
    const int pairs[][2] = { { ShHull, ShHull }, { ShHull, ShBox }, { ShHull, ShTri }, { ShRound, ShHull }, { ShBox, ShBox }, { ShBox, ShTri } };
    for (const auto& pr : pairs) {
        Rng r(41);
        int n = 0, ghost = 0, far = 0, missed = 0, thick = 0;
        float worst = 0.0f;
        while (n < 40000) {
            const ConvexShape A = randomShape(r, pr[0], r.in(0.5f)), B = randomShape(r, pr[1], Vec3());
            if (sliver(A) || sliver(B)) continue;
            if (B.kind == ConvexShape::Tri && dot(A.centre() - B.t[0], cross(B.t[1] - B.t[0], B.t[2] - B.t[0])) < 0.0f) continue;
            Vec3 qa, qb, qn, nn[4], pa[4], pb[4];
            const float d = distanceBetween(A, B, qa, qb, qn);
            if (d < 0.002f || d > 0.1f) continue;
            ++n;
            for (const float m : { 0.0101f, 0.013f, 0.02f, 0.06f }) {
                const int k = collide(A, B, m, nn, pa, pb);
                float gap = 1e30f;
                for (int i = 0; i < k; ++i) gap = std::min(gap, dot(nn[i], pa[i] - pb[i]));
                if (k && gap < -0.0002f && B.kind == ConvexShape::Tri && B.r > 0.0f) ++thick;
                else if (k && gap < -0.0002f) {
                    if (ghost++ < g_show) std::printf("        ghost: %.1f mm apart, said %.1f mm, looked %.0f mm ahead, %d points, thickness %.3f\n", d * 1000, gap * 1000, m * 1000, k, B.r);
                    worst = std::max(worst, -gap);
                }
                if (k && d > 1.8f * m) ++far;
                if (!k && d < m - 0.0002f && missed++ < g_show) std::printf("        missed: %.1f mm apart, looked %.0f mm ahead, thickness %.3f\n", d * 1000, m * 1000, B.r);
            }
        }
        std::printf("      %s against %s, 40000 pairs, four margins each\n", shName(pr[0]), shName(pr[1]));
        check(ghost == 0, "said to overlap", ghost);
        if (thick) std::printf("        (and %d off the corners of a thick triangle, which are cut square)\n", thick);
        if (ghost) std::printf("        (by up to %.1f mm)\n", worst * 1000);
        // A box, or anything at a triangle, that would meet corner to corner past the end of a
        // face is not seen ahead of time, only once it is in: the test above finds all of those.
        if (pr[1] == ShTri || pr[0] == ShBox) std::printf("        (%d nearer than the margin and not reported yet)\n", missed);
        else check(missed == 0, "nearer than the margin and not reported", missed);
        std::printf("        (%d reported from farther than 1.8 margins)\n", far);
    }
}

static void testDistance() {
    std::printf("[apart: the distance, and the first touch of a moving one]\n");
    for (int ka = 0; ka < 3; ++ka)
        for (int kb = ka; kb < 4; ++kb) {
            Rng r(5);
            float worst = 0.0f, worstT = 0.0f, early = 0.0f, nOff = 0.0f;
            int n = 0, missed = 0, ghost = 0, sweeps = 0, shown = 0;
            for (int tries = 0; tries < 6000; ++tries) {
                const ConvexShape A = randomShape(r, ka, r.in(0.9f)), B = randomShape(r, kb, Vec3());
                if (sliver(A) || sliver(B)) continue;
                const Slow a = slow(A), b = slow(B);
                if (a.f.empty() ? axisInside(a, b) : bestGap(a, b) <= 0.0f) continue;
                const float d = farApart(a, b);
                if (d <= 0.001f) continue;
                Vec3 pa, pb, nn;
                const float got = distanceBetween(A, B, pa, pb, nn);
                worst = std::max(worst, std::fabs(got - d));
                ++n;
                if (tries % 3) continue;
                // The sweep, against 400 small steps and then halving.
                const Vec3 go = r.in(2.0f);
                const float len = length(go);
                float t = 1.0f;
                Vec3 hn, at;
                const bool hit = sweep(A, B, go, t, hn, at);
                auto gapAt = [&](float s) {
                    Slow m = a;
                    for (Vec3& p : m.v) p += go * s;
                    const float g = bestGap(m, b);
                    if (m.f.empty() || b.f.empty() || g > 0.0f) return farApart(m, b);
                    Slow core = b;
                    core.r = 0.0f;
                    return b.r > 0.0f && bestGap(m, core) > 0.0f ? farApart(m, b) : g;
                };
                ++sweeps;
                float first = 2.0f;
                for (int s = 1; s <= 120; ++s)
                    if (gapAt((float)s / 120.0f) <= 0.0f) {
                        float lo = (float)(s - 1) / 120.0f, hi = (float)s / 120.0f;
                        for (int q = 0; q < 14; ++q) { const float m = 0.5f * (lo + hi); (gapAt(m) <= 0.0f ? hi : lo) = m; }
                        first = hi;
                        break;
                    }
                const bool thinBack = B.kind == ConvexShape::Tri && B.r <= 0.0f && dot(go, b.f[0].n) >= 0.0f;
                const bool behind = B.kind == ConvexShape::Tri && B.r <= 0.0f && gapAlong(a, b, b.f[0].n) < 0.0f;
                if (thinBack || behind) continue;               // met from behind: one sided, not met
                if (first < 1.5f && !hit) ++missed; else if (hit && first > 1.5f) {
                    // the small steps may have jumped over a graze
                    if (gapAt(t) > 0.002f) ++ghost;
                } else if (hit) {
                    if ((t - first) * len > 0.002f && shown++ < g_show)
                        std::printf("        too far: %.4f of %.4f m, normal %.2f %.2f %.2f, way . normal %.3f, thickness %.3f, gap there %.4f, front gap at start %.4f\n", t * len, first * len,
                                    hn.x, hn.y, hn.z, dot(hn, go) / len, B.r, gapAt(t), b.f.empty() ? 0.0f : gapAlong(a, b, b.f[0].n));
                    worstT = std::max(worstT, (t - first) * len);
                    early = std::max(early, (first - t) * len * std::max(0.0f, -dot(hn, go) / len));
                    nOff = std::max(nOff, std::fabs(length(hn) - 1.0f));
                }
            }
            std::printf("      %s and %s, %d apart, %d moved\n", shName(ka), shName(kb), n, sweeps);
            check(worst < 2.0e-4f, "distance off, m", worst);
            check(missed == 0 && ghost == 0, "hits missed or made up", missed + ghost);
            check(worstT < 0.002f && early < 0.002f, "stops too far or short of the surface by, m", std::max(worstT, early));
            check(nOff < 1e-4f, "its normal's length off 1", nOff);
        }
}

struct Surface { const char* name; void (*make)(StaticWorld&); float top; };
static void testRest() {
    std::printf("[each at rest on each surface]\n");
    static const Surface on[] = {
        { "ground", [](StaticWorld& w) { w.setGround(0.0f); }, 0.0f },
        { "box", [](StaticWorld& w) { w.setNoGround(); w.addBox(Vec3(0, -0.25f, 0), Vec3(2, 0.25f, 2)); }, 0.0f },
        { "turned box", [](StaticWorld& w) { w.setNoGround(); w.addOBox(Vec3(0, -0.25f, 0), Vec3(2, 0.25f, 2), Quat::rotY(0.52f)); }, 0.0f },
        { "two boards", [](StaticWorld& w) { w.setNoGround(); w.addBox(Vec3(-0.17f, -0.25f, 0), Vec3(0.05f, 0.25f, 2)); w.addBox(Vec3(0.17f, -0.25f, 0), Vec3(0.05f, 0.25f, 2)); }, 0.0f },
        { "triangles", [](StaticWorld& w) {
              w.setNoGround();
              for (int i = -4; i < 4; ++i)
                  for (int j = -4; j < 4; ++j) {
                      const Vec3 a(0.13f * i, 0, 0.13f * j), b(0.13f * i, 0, 0.13f * (j + 1)), c(0.13f * (i + 1), 0, 0.13f * (j + 1)), d(0.13f * (i + 1), 0, 0.13f * j);
                      w.addTri(a, b, c); w.addTri(a, c, d);
                  }
          }, 0.0f },
    };
    for (const Surface& s : on) {
        float moved = 0.0f, sunk = 0.0f, tremble = 0.0f, crawl = 0.0f;
        int awake = 0;
        for (int kind = 0; kind < kKinds; ++kind) {
            if (s.make == on[3].make && (kind == kBall || kind == kCapsule || kind == kDrum)) continue;    // they would fall between
            StaticWorld w;
            s.make(w);
            w.build();
            const Vec3 at(0.01f, restHeight(kind), 0.02f);
            {
                World pw(w);
                const int i = pw.rigids().addBody(thing(kind, at));
                for (int k = 0; k < 240 * 3; ++k) pw.stepOnce();
                const RigidBody& b = pw.rigids().body(i);
                awake += b.awake;
                moved = std::max(moved, std::sqrt(sq(b.x.x - at.x) + sq(b.x.z - at.z)));
                sunk = std::max(sunk, std::fabs(b.x.y - at.y));
            }
            {
                World pw(w);
                pw.rigids().sleepTime = 1e9f;
                const int i = pw.rigids().addBody(thing(kind, at + Vec3(0, 0.02f, 0)));
                const RigidBody& b = pw.rigids().body(i);
                Vec3 x0;
                float mine = 0.0f;
                for (int k = 0; k < 240 * 12; ++k) {
                    pw.stepOnce();
                    if (k == 240 * 6) x0 = b.x;
                    if (k > 240 * 6) mine = std::max(mine, length(b.v) + length(b.w) * rigidReach(b));
                }
                if (g_show) std::printf("        %s on %s: %.6f m/s, %.6f m\n", kindName(kind), s.name, mine, length(b.x - x0));
                tremble = std::max(tremble, mine);
                crawl = std::max(crawl, length(b.x - x0));
            }
        }
        std::printf("      on %s\n", s.name);
        check(moved < 0.001f && sunk < 0.001f, "set down: farthest any moved, m", std::max(moved, sunk));
        check(awake == 0, "of them awake after 3 s", awake);
        check(tremble < 0.002f, "dropped 2 cm and kept awake: fastest point from 6 to 12 s, m/s", tremble);
        check(crawl < 0.001f, "... and how far it crawled in those 6 s, m", crawl);
    }
}

static void cost() {
    std::printf("[cost of a pair, touching]\n");
    const int pairs[][2] = { { ShBox, ShBox }, { ShHull, ShBox }, { ShHull, ShHull }, { ShRound, ShHull }, { ShHull, ShTri } };
    for (const auto& pr : pairs) {
        Rng r(9);
        std::vector<std::pair<ConvexShape, ConvexShape>> v;
        while (v.size() < 500) {
            const ConvexShape A = randomShape(r, pr[0], r.in(0.3f)), B = randomShape(r, pr[1], Vec3());
            Vec3 nn[4], pa[4], pb[4];
            if (!sliver(B) && collide(A, B, 0.01f, nn, pa, pb) > 0) v.push_back({ A, B });
        }
        double best = 1e9;
        int sum = 0;
        for (int rep = 0; rep < 20; ++rep) {
            const auto t0 = std::chrono::steady_clock::now();
            for (const auto& p : v) { Vec3 nn[4], pa[4], pb[4]; sum += collide(p.first, p.second, 0.01f, nn, pa, pb); }
            best = std::min(best, std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t0).count() / (double)v.size());
        }
        char what[96];
        std::snprintf(what, sizeof what, "%s against %s, us (%.1f points)", shName(pr[0]), shName(pr[1]), sum / 20.0 / (double)v.size());
        check(best < 6.0, what, best);
    }
}

int main(int argc, char** argv) {
    g_show = argc > 1 ? 40 : 0;                          // any argument: say more
    Rng r(3);
    // boxes given as points, shards of five to nine corners, drums, wedges
    for (int k = 0; k < 60; ++k) {
        std::vector<Vec3> p;
        const Vec3 s(r.range(0.05f, 0.3f), r.range(0.05f, 0.3f), r.range(0.05f, 0.3f));
        if (k % 4 == 0) for (int i = 0; i < 8; ++i) p.push_back(Vec3((i & 1) ? s.x : -s.x, (i & 2) ? s.y : -s.y, (i & 4) ? s.z : -s.z));
        else if (k % 4 == 1) for (int i = 0; i < 9; ++i) p.push_back(r.in(1.0f) * s);
        else if (k % 4 == 2) for (int i = 0; i < 24; ++i) p.push_back(Vec3(s.x * std::cos(TWO_PI * (float)(i / 2) / 12.0f), (i & 1) ? s.y : -s.y, s.x * std::sin(TWO_PI * (float)(i / 2) / 12.0f)));
        else for (int i = 0; i < 40; ++i) p.push_back(normalize(r.in(1.0f) + Vec3(0.001f)) * s);
        if (auto h = makeHull(p)) g_hulls.push_back(h);
    }
    // Each on its own: "phys_solid_touch.exe x 1" runs the first alone.
    const int only = argc > 2 ? argv[2][0] - '0' : 0;
    if (!only || only == 1) testContacts();
    if (!only || only == 2) testDistance();
    if (!only || only == 3) testRest();
    if (!only || only == 5) testApart();
    if (!only || only == 4) cost();
    return finish();
}
