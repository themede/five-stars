// =============================================================================
//  phys_joints_rope.cpp - is a rope of links a rope?
//
//    * hung between two points it takes the catenary, pulls at its ends as the
//      catenary does, and goes to sleep;
//    * loads four and eighteen thousand times a link's weight stretch it by
//      F L / E A, bob on it at sqrt(k / m), and by no more than 2%;
//    * a load swings with the period of a pendulum that long, never gains
//      energy, and comes to rest in the end;
//    * dropped, it lies on the ground and across a crate without going in;
//    * over a sharp edge with 40 kg and 60 kg on its ends it stays out of the
//      edge and sleeps; round a bar it holds and slides by Euler's e^(mu a);
//    * it parts at its strength, can be cut, and says where its pieces are;
//    * between two moving bodies it passes momentum on and makes none;
//    * a weight tied into its middle pulls it as W / 2 sin does, a bridge of
//      planks bears a man, a hand can take hold of it and let go;
//    * the same a kilometre out, at 30, 60 and 144 frames a second, and to the
//      last bit on one thread or eight;
//    * a warmed-up step allocates nothing, and what it costs.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\phys_joints_rope.cpp
//       src\phys\Static.cpp src\phys\Soft.cpp src\phys\Rigid.cpp src\phys\Collide.cpp
//       src\phys\Constraint.cpp src\phys\Rope.cpp src\phys\PhysMaterial.cpp
//       src\phys\World.cpp src\phys\Jobs.cpp
//       /Fobuild\tobj\ /Fe:build\phys_joints_rope.exe
// =============================================================================
#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <new>
#include "phys_joints.h"

static std::atomic<long long> g_allocs{ 0 };
void* operator new(size_t n) { ++g_allocs; if (void* p = std::malloc(n ? n : 1)) return p; throw std::bad_alloc(); }
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, size_t) noexcept { std::free(p); }

using namespace pm;

static const double G = 9.81;
static const Vec3 kNear(0, 0, 0), kFar(1000.0f, 0.0f, -1000.0f);

static float lengthOf(const Lab& lab, const Rope& r) {
    std::vector<Vec3> p;
    std::vector<int> s;
    ropePoints(lab.rs, r, p, s);
    float l = 0.0f;
    for (size_t i = 1; i < p.size(); ++i) l += length(p[i] - p[i - 1]);
    return l;
}
static float fastest(const Lab& lab, const Rope& r) {
    float v = 0.0f;
    for (int b : r.body) v = std::max(v, length(lab.rs.body(b).v));
    return v;
}
static float asleepAt(Lab& lab, int body, float most) {
    for (float t = 0.0f; t < most; t += 0.1f) {
        lab.run(0.1f);
        if (!lab.rs.body(body).awake) return t + 0.1f;
    }
    return 1.0e9f;
}

// ----------------------------------------------------------------- hanging --
static void testHang(const Vec3& o) {
    Lab lab(false);
    const RopeSpec s = ropeSpec(RopeKind::Rope, 0.012f);
    const Vec3 a = o + Vec3(-5, 10, 0), b = o + Vec3(5, 10, 0);
    Rope r = makeRope(lab.rs, s, { a }, { b }, 11.0f);
    // The catenary, from its own equation: sinh u / u = L / D.
    double u = 1.0;
    for (int i = 0; i < 100; ++i) u -= (std::sinh(u) / u - 1.1) / ((std::cosh(u) * u - std::sinh(u)) / (u * u));
    const double c = 5.0 / u, sag = c * std::cosh(u) - c, pull = s.mass * G * (c + sag);
    for (int bi : r.body) lab.rs.body(bi).v = Vec3(0, 0, 1.0f);         // a gust along it
    const float t = asleepAt(lab, r.body[0], 90.0f);
    float low = 1.0e9f;
    std::vector<Vec3> p;
    std::vector<int> st;
    ropePoints(lab.rs, r, p, st);
    for (const Vec3& q : p) low = std::min(low, q.y);
    near_(a.y - low, sag, 0.01, "11 m of 12 mm rope across 10 m, sag m");
    near_(ropeTension(lab.rs, r), pull, 0.02, "  pull on its ends, N");
    check(t < 90.0f, "  set swinging at 1 m/s, asleep after s", t);
}

// ------------------------------------------------------------------ loaded --
static void testLoads(const Vec3& o) {
    struct Case { RopeKind kind; float d, m, l; const char* what; } cases[] = {
        { RopeKind::Rope,  0.012f, 100.0f, 5.0f,  "100 kg on 5 m of 12 mm manila" },
        { RopeKind::Cable, 0.010f, 1000.0f, 8.0f, "1 t on 8 m of 10 mm steel cable" },
        { RopeKind::Chain, 0.008f, 500.0f, 3.0f,  "500 kg on 3 m of 8 mm chain" },
    };
    for (const Case& c : cases) {
        Lab lab(false);
        lab.awake();
        const RopeSpec s = ropeSpec(c.kind, c.d);
        const Vec3 top = o + Vec3(0, 20, 0), tie = top - Vec3(0, c.l, 0);
        const int b = lab.rs.addBody(ballBody(tie - Vec3(0, 0.2f, 0), 0.2f, c.m));
        Rope r = makeRope(lab.rs, s, { top }, { tie, b }, c.l);
        std::printf("  %s: %d links, the load is %.0f times one\n", c.what, (int)r.body.size(), c.m / lab.rs.body(r.body[1]).mass());
        const double k = s.stretch / c.l, give = c.m * G / k;
        Period bob((float)(tie.y - 0.2 - give));
        float most = 0.0f;
        lab.run(1.0f, [&](float t) {
            bob.add(t, lab.dt, lab.rs.body(b).x.y);
            most = std::max(most, top.y - 0.2f - lab.rs.body(b).x.y);
        });
        near_(bob.period(), 2.0 * PI * std::sqrt(c.m / k), 0.03, "    let go, it bobs with a period of s");
        check(most < c.l + 2.05 * give, "    and drops, over twice what it will settle at, m", most - c.l - 2.0 * give);
        lab.run(12.0f);
        near_(top.y - 0.2f - lab.rs.body(b).x.y - c.l, give, 0.05, "    settled, longer by F L / E A, m");
        check(lengthOf(lab, r) / c.l - 1.0f < 0.02f, "    which is a share of its length", lengthOf(lab, r) / c.l - 1.0f);
        check(fastest(lab, r) < 0.01f, "    fastest link, m/s", fastest(lab, r));
        near_(ropeTension(lab.rs, r), (c.m + s.mass * c.l) * G, 0.01, "    pull at the top, N");
    }
}

// Let go with slack in it, by a rope that has to stop it: the energy of the
// fall goes into the stretch.
static void testSnatch() {
    Lab lab(false);
    lab.awake();
    const RopeSpec s = ropeSpec(RopeKind::Rope, 0.012f);
    const Vec3 top(0, 20, 0);
    const int b = lab.rs.addBody(boxBody(top + Vec3(0.5f, -2.0f, 0), Vec3(0.2f), 100.0f));
    Rope r = makeRope(lab.rs, s, { top }, { top + Vec3(0.5f, -1.8f, 0), b }, 3.0f);
    float peak = 0.0f, gap = 0.0f;
    lab.run(3.0f, [&](float) {
        peak = std::max(peak, ropeTension(lab.rs, r));
        gap = std::max(gap, lengthOf(lab, r));
    });
    const double drop = 3.0 - std::sqrt(1.8 * 1.8 + 0.25), k = s.stretch / 3.0, d = 100.0 * G / k;
    const double most = 100.0 * G * (1.0 + std::sqrt(1.0 + 2.0 * drop / d));
    std::printf("  a rope with no damping and nothing swinging would see %.0f N\n", most);
    check(peak > 0.5 * most && peak < most, "100 kg falls the slack of 1.13 m, peak N", peak);
    check(gap / 3.0f - 1.0f < most / s.stretch, "  longest it got, share", gap / 3.0f - 1.0f);
    check(lab.rs.jointEvents().empty(), "  it holds", 0.0);
}

// ---------------------------------------------------------------- swinging --
static void testSwing(const Vec3& o, double tol) {
    Lab lab(false);
    lab.awake();
    const RopeSpec s = ropeSpec(RopeKind::Cable, 0.006f);
    const double L = 4.0, R = 0.2, amp = 0.35;
    const Vec3 top = o + Vec3(0, 10, 0), dir((float)std::sin(amp), (float)-std::cos(amp), 0);
    const int b = lab.rs.addBody(ballBody(top + dir * (float)(L + R), (float)R, 100.0f));
    Rope r = makeRope(lab.rs, s, { top }, { top + dir * (float)L, b }, (float)L);
    Period p(top.x);
    const double l = L + R + 100.0 * G * L / s.stretch, scale = 100.0 * G * l * (1.0 - std::cos(amp));
    double e0 = 0.0, most = -1e9, last = 0.0;
    lab.run(60.0f, [&](float t) {
        p.add(t, lab.dt, lab.rs.body(b).x.x);
        last = lab.energy();
        if (t < 0.5f) e0 = std::max(e0, last);          // the cable has taken the weight
        most = std::max(most, last);
    });
    // The ball turns with the cable: a compound pendulum. The cable's own
    // weight makes it shorter by a share of its mass.
    const double mc = s.mass * L, inertia = 100.0 * (l * l + 0.4 * R * R) + mc * L * L / 3.0;
    const double want = 2.0 * PI * std::sqrt(inertia / (G * (100.0 * l + 0.5 * mc * L))) * (1.0 + amp * amp / 16.0);
    near_(p.period(), want, tol, "100 kg on 4 m of 6 mm cable, period s");
    check((most - e0) / scale < 1.0e-3, "  most energy over what it began with, share", (most - e0) / scale);
    check(last <= e0, "  after a minute, energy lost, share", (e0 - last) / scale);
}

// A lamp knocked aside comes to rest, and then costs nothing.
static void testLamp() {
    Lab lab(false);
    const Vec3 top(0, 3, 0);
    const int b = lab.rs.addBody(ballBody(top - Vec3(0, 1.15f, 0), 0.15f, 2.0f));
    Rope r = makeRope(lab.rs, ropeSpec(RopeKind::Wire, 0.008f), { top }, { top - Vec3(0, 1, 0), b });
    lab.rs.body(b).v = Vec3(0.15f, 0, 0);
    const float t = asleepAt(lab, b, 120.0f);
    check(t < 60.0f, "a lamp nudged at 0.15 m/s sleeps after s", t);
    check(std::fabs(lab.rs.body(b).x.x) < 0.005f, "  out of plumb by, m", std::fabs(lab.rs.body(b).x.x));
}

// ------------------------------------------------------------------- lying --
static float deepest(const Lab& lab, const Rope& r, const StaticShape& box) {
    // How far the middle line gets into the box.
    std::vector<Vec3> p;
    std::vector<int> st;
    ropePoints(lab.rs, r, p, st);
    float d = -1.0e9f;
    for (size_t i = 0; i + 1 < p.size(); ++i)
        for (int k = 0; k <= 10; ++k) {
            const Vec3 q = lerp(p[i], p[i + 1], 0.1f * (float)k) - box.c;
            d = std::max(d, std::min(box.h.x - std::fabs(q.x), std::min(box.h.y - std::fabs(q.y), box.h.z - std::fabs(q.z))));
        }
    return d;
}

static void testLies(const Vec3& o) {
    const StaticShape box = slab(o + Vec3(0, 0.25f, 0), Vec3(0.4f, 0.25f, 0.4f));
    Lab lab(true, { box });
    const RopeSpec s = ropeSpec(RopeKind::Rope, 0.012f);
    Rope r = makeRopeAlong(lab.rs, s, { o + Vec3(-2, 1.0f, 0.1f), o + Vec3(2, 1.1f, 0) }, { Vec3(), -1, false }, { Vec3(), -1, false });
    const float t = asleepAt(lab, r.body[0], 20.0f);
    check(t < 10.0f, "4 m of rope dropped across a crate, asleep after s", t);
    check(deepest(lab, r, box) < -0.5f * s.radius, "  middle line above the crate by, m", -deepest(lab, r, box));
    float low = 1.0e9f, high = -1.0e9f;
    for (int b : r.body) { low = std::min(low, lab.rs.body(b).x.y); high = std::max(high, lab.rs.body(b).x.y); }
    check(low > 0.004f && low < 0.02f, "  its ends lie on the ground, m", low);
    // A piece is straight: one that tips over the edge stands up behind it.
    check(high > 0.5f && high < 0.506f + 0.5f * s.link, "  its middle on the crate, m", high);
    near_(lengthOf(lab, r), 4.0f * std::sqrt(1.0f + 0.000625f + 0.000625f), 0.01, "  still as long, m");
}

static void testEdge(const Vec3& o, float mb) {
    const StaticShape box = slab(o + Vec3(0, 1, 0), Vec3(0.5f, 1, 1));
    Lab lab(true, { box });
    RopeSpec s = ropeSpec(RopeKind::Rope, 0.012f);
    const float x = 0.72f, y = 0.9f;
    const int a = lab.rs.addBody(boxBody(o + Vec3(-x, y, 0), Vec3(0.15f), 40.0f));
    const int b = lab.rs.addBody(boxBody(o + Vec3(x, y, 0), Vec3(0.15f), mb));
    const Vec3 ta = o + Vec3(-x, y + 0.15f, 0), tb = o + Vec3(x, y + 0.15f, 0);
    Rope r = makeRopeAlong(lab.rs, s, { ta, o + Vec3(-0.52f, 2.01f, 0), o + Vec3(0.52f, 2.01f, 0), tb }, { ta, a }, { tb, b });
    float worst = -1.0f, quick = 0.0f;
    lab.run(1.0f);
    const float before = lab.rs.body(b).x.y;
    lab.run(5.0f, [&](float) { worst = std::max(worst, deepest(lab, r, box)); quick = std::max(quick, fastest(lab, r)); });
    std::printf("  40 kg and %.0f kg over a sharp edge\n", mb);
    check(worst < -0.5f * s.radius, "    middle line outside it by at least, m", -worst);
    check(quick < 0.5f, "    fastest link after the first second, m/s", quick);
    check(std::fabs(lab.rs.body(b).x.y - before) < 0.005f, "    friction holds the difference: slid in 5 s, m", lab.rs.body(b).x.y - before);
    const float t = lab.rs.body(b).awake ? asleepAt(lab, b, 60.0f) : 0.0f;
    check(t < 60.0f, "    asleep, s later", t);
}

// Round a bar: the pull on one side can be e^(mu * angle) times the other's.
static void testBar(const Vec3& o) {
    const float R = 0.15f;
    for (int k = 0; k < 4; ++k) {
        const float mu = k == 0 ? 0.0f : 0.3f, M = 20.0f;
        const double hold = std::exp(mu * PI);
        const float m2 = M * (float)(k == 0 ? 2.0 : k == 1 ? 1.0 + 0.85 * (hold - 1.0) : k == 2 ? 1.0 + 1.2 * (hold - 1.0) : 2.0 * hold);
        Lab lab(false);
        lab.awake();
        RopeSpec s = ropeSpec(RopeKind::Rope, 0.012f);
        s.friction = mu;
        s.link = R / 3.0f;
        RigidBody bar;
        bar.shape = RigidShapeKind::Capsule;
        bar.radius = R;
        bar.half = Vec3(0, 1, 0);
        bar.x = o + Vec3(0, 9, 0);
        bar.q = fromTo(Vec3(0, 1, 0), Vec3(0, 0, 1));
        bar.friction = mu;
        bar.invMass = 0.0f;
        bar.invI = Vec3(0.0f);
        lab.rs.addBody(bar);
        const float c = R + s.radius;
        const Vec3 A = o + Vec3(-c, 5, 0), B = o + Vec3(c, 8, 0);
        const int a = lab.rs.addBody(ballBody(A - Vec3(0, 0.1f, 0), 0.1f, M));
        const int b = lab.rs.addBody(ballBody(B - Vec3(0, 0.1f, 0), 0.1f, m2));
        std::vector<Vec3> path = { A };
        const int n = 10;
        for (int i = 0; i <= n; ++i) {
            const float t = PI * (float)i / (float)n, out = i == 0 || i == n ? c : c / std::cos(0.5f * PI / (float)n);
            path.push_back(o + Vec3(-out * std::cos(t), 9.0f + out * std::sin(t), 0));
        }
        path.push_back(B);
        Rope r = makeRopeAlong(lab.rs, s, path, { A, a }, { B, b });
        if (k == 1) {
            lab.run(1.0f);
            const float y = lab.rs.body(b).x.y;
            lab.run(3.0f);
            check(std::fabs(lab.rs.body(b).x.y - y) < 0.02f, "round a bar, mu 0.3, at 0.85 of Euler's limit: slides in 3 s, m", lab.rs.body(b).x.y - y);
            continue;
        }
        lab.run(0.3f);
        double st = 0, sv = 0, stt = 0, stv = 0;
        int nn = 0;
        lab.run(0.7f, [&](float) {
            const double t = nn * lab.dt, v = lab.rs.body(b).v.y;
            st += t; sv += v; stt += t * t; stv += t * v; ++nn;
        });
        const double acc = -(nn * stv - st * sv) / (nn * stt - st * st), want = G * (m2 - hold * M) / (m2 + hold * M);
        if (k == 0) near_(acc, want, 0.15, "  no friction, 40 kg against 20: gathers speed at, m/s^2");
        else {
            // What friction would make Euler's formula say so?
            const double e = acc / G, held = m2 / M * (1.0 - e) / (1.0 + e);
            near_(std::log(held) / PI, mu, 0.12, k == 2 ? "  1.2 times the limit: slides as if mu were" : "  twice the limit: slides as if mu were");
        }
    }
}

// ------------------------------------------------------------------ giving --
static void testParts(const Vec3& o) {
    Lab lab(true);
    const RopeSpec s = ropeSpec(RopeKind::Rope, 0.006f);
    const Vec3 top = o + Vec3(0, 6, 0);
    const int b = lab.rs.addBody(ballBody(top - Vec3(0, 2.2f, 0), 0.2f, 50.0f));
    Rope r = makeRope(lab.rs, s, { top }, { top - Vec3(0, 2, 0), b });
    lab.run(4.0f);
    double load = 0.0;
    for (int i = 0; i < 240 * 60 && lab.rs.jointEvents().empty(); ++i) {
        load = 50.0 * G + 100.0 * i * lab.dt;
        lab.rs.wakeGroup(lab.rs.body(b).group);
        lab.rs.body(b).force = Vec3(0, (float)(50.0 * G - load), 0);
        lab.pw.stepOnce();
    }
    lab.rs.body(b).force = Vec3(0.0f);
    near_(load, s.strength, 0.05, "6 mm rope pulled ever harder parts at, N");
    std::vector<Vec3> p;
    std::vector<int> st;
    lab.run(4.0f);
    ropePoints(lab.rs, r, p, st);
    check(lab.rs.jointEvents().size() == 1, "  once", (double)lab.rs.jointEvents().size());
    check(lab.rs.body(b).x.y < 0.21f, "  the load is on the ground, m", lab.rs.body(b).x.y);

    // Cut half way: two parts, each falls its own way, and draws as one.
    Rope q = makeRope(lab.rs, ropeSpec(RopeKind::Rope, 0.012f), { top + Vec3(-1.5f, 0, 3) }, { top + Vec3(1.5f, 0, 3) }, 4.0f);
    lab.run(1.0f);
    cutRope(lab.rs, q, 1.0f);
    lab.run(0.5f);
    ropePoints(lab.rs, q, p, st);
    check(st.size() == 2, "a rope cut at 1 of 4 m: parts", (double)st.size());
    float l0 = 0.0f, l1 = 0.0f;
    for (size_t i = 1; i < p.size(); ++i) if ((int)i != st[1]) (((int)i < st[1]) ? l0 : l1) += length(p[i] - p[i - 1]);
    check(std::fabs(l0 - 1.0f) < 0.1f, "  the short one, m", l0);
    check(std::fabs(l0 + l1 - 4.0f) < 0.05f, "  both, m", l0 + l1);

    // Taken away, its places are used again.
    removeRope(lab.rs, q);
    removeRope(lab.rs, r);
    lab.rs.clearJointEvents();
    for (int i = 0; i < 3; ++i) {
        Rope t = makeRope(lab.rs, ropeSpec(RopeKind::Rope, 0.012f), { top }, { top - Vec3(0, 2, 0), -1, false });
        lab.run(0.1f);
        removeRope(lab.rs, t);
    }
    const int bodies = lab.rs.bodyCount(), joints = lab.rs.jointCount(), groups = lab.rs.groupCount();
    for (int i = 0; i < 50; ++i) {
        Rope t = makeRope(lab.rs, ropeSpec(RopeKind::Rope, 0.012f), { top }, { top - Vec3(0, 2, 0), -1, false });
        cutRope(lab.rs, t, 1.0f);
        lab.run(0.05f);
        removeRope(lab.rs, t);
    }
    check(lab.rs.bodyCount() == bodies && lab.rs.jointCount() == joints, "fifty ropes made, cut and taken away: bodies added", lab.rs.bodyCount() - bodies);
    check(lab.rs.groupCount() <= groups + 1, "  groups added", lab.rs.groupCount() - groups);
}

// ------------------------------------------------------------ moving things --
static void testTow(const Vec3& o) {
    // Weightless: 1500 kg going away at 4 m/s, tied to 500 kg standing still.
    Lab lab(false);
    lab.awake();
    lab.pw.gravity = Vec3(0.0f);
    const RopeSpec s = ropeSpec(RopeKind::Rope, 0.020f);
    const int a = lab.rs.addBody(boxBody(o + Vec3(0, 5, 0), Vec3(0.5f), 1500.0f));
    const int b = lab.rs.addBody(boxBody(o + Vec3(-4, 5, 0), Vec3(0.5f), 500.0f));
    Rope r = makeRope(lab.rs, s, { o + Vec3(-0.5f, 5, 0), a }, { o + Vec3(-3.5f, 5, 0), b }, 4.0f);
    lab.rs.body(a).v = Vec3(4, 0, 0);
    const double p0 = 1500.0 * 4.0;
    double worst = 0.0, peak = 0.0, far = 0.0;
    const double e0 = 0.5 * 1500.0 * 16.0;
    double e1 = 0.0;
    lab.run(3.0f, [&](float) {
        double p = 0.0, e = 0.0;
        for (int i = 0; i < lab.rs.bodyCount(); ++i) {
            const RigidBody& q = lab.rs.body(i);
            p += q.mass() * q.v.x;
            e += 0.5 * q.mass() * dot(q.v, q.v);
        }
        worst = std::max(worst, std::fabs(p - p0) / p0);
        e1 = std::max(e1, e);
        peak = std::max(peak, (double)ropeTension(lab.rs, r));
        far = std::max(far, (double)length(jointAnchorA(lab.rs, r.joint.front()) - jointAnchorA(lab.rs, r.joint.back())));
    });
    // The two on a spring: v sqrt(k m), with m the reduced mass.
    const double most = 4.0 * std::sqrt(s.stretch / 4.0 * 375.0);
    check(worst < 0.002, "a car takes up a 4 m tow rope at 4 m/s: momentum off by, share", worst);
    check(e1 <= 1.0001 * e0, "  energy, share of the start", e1 / e0);
    check(peak < most && peak > 0.6 * most, "  peak pull, N (undamped 25.7 kN)", peak);
    check(far < 4.0 * (1.0 + 1.05 * most / s.stretch), "  farthest apart, m", far);
    check(lab.rs.body(b).v.x > 2.5f, "  the towed one is going at, m/s", lab.rs.body(b).v.x);
}

// Its slack caught between the two as they run into each other: whatever it
// does there, it does not shoot out.
static void testCaught() {
    double most = 0.0, quick = 0.0;
    for (int k = 0; k < 24; ++k) {
        Lab lab(k % 2 == 1);
        lab.awake();
        if (k % 2 == 0) lab.pw.gravity = Vec3(0.0f);
        const float y = 0.5f, off = 0.03f * (float)(k % 5), gap = 0.6f + 0.13f * (float)(k % 7);
        const int a = lab.rs.addBody(boxBody(Vec3(0, y, off), Vec3(0.5f), 1500.0f, 0.1f));
        const int b = lab.rs.addBody(boxBody(Vec3(-1.0f - gap, y, 0), Vec3(0.5f), 500.0f, 0.1f));
        makeRope(lab.rs, ropeSpec(k % 3 ? RopeKind::Rope : RopeKind::Chain, k % 3 ? 0.02f : 0.01f), { Vec3(-0.5f, y, off), a }, { Vec3(-0.5f - gap, y, 0), b }, gap + 0.2f * (float)(k % 4));
        lab.rs.body(a).v = Vec3(-3.0f - 0.5f * (float)(k % 3), 0, 0);
        const double e0 = lab.energy();
        lab.run(1.0f, [&](float) {
            most = std::max(most, lab.energy() / e0);
            for (int i = 2; i < lab.rs.bodyCount(); ++i) quick = std::max(quick, (double)length(lab.rs.body(i).v));
        });
    }
    check(most < 1.001, "its slack between them as they crash, 24 ways: highest energy, share", most);
    check(quick < 30.0, "  fastest link, m/s", quick);
}

// Two crates on one rope still hit each other and the rope.
static void testCrates() {
    Lab lab(true);
    const int a = lab.rs.addBody(boxBody(Vec3(0, 0.25f, 0), Vec3(0.25f), 30.0f));
    const int b = lab.rs.addBody(boxBody(Vec3(0, 1.5f, 0), Vec3(0.25f), 30.0f));
    const Vec3 ta(0.25f, 0.25f, 0), tb(0.25f, 1.5f, 0);
    Rope r = makeRopeAlong(lab.rs, ropeSpec(RopeKind::Rope, 0.012f), { ta, Vec3(0.6f, 0.3f, 0.1f), Vec3(0.6f, 1.4f, 0.1f), tb }, { ta, a }, { tb, b });
    lab.run(1.0f);
    check(lab.rs.body(b).x.y > 0.70f, "two crates on one rope: one dropped on the other rests at, m", lab.rs.body(b).x.y);
    const float t = asleepAt(lab, b, 20.0f);
    check(t < 10.0f, "  and all of it sleeps, s", t);
    lab.rs.applyImpulse(a, Vec3(-60, 0, 0), lab.rs.body(a).x);
    lab.pw.stepOnce();
    check(lab.rs.body(r.body[3]).awake, "  until one is kicked", 0.0);
    // A rope laid carelessly, through both crates and the ground: it is theirs
    // to push out, not its to throw them.
    Lab bad(true);
    const int c = bad.rs.addBody(boxBody(Vec3(0, 0.25f, 0), Vec3(0.25f), 30.0f)), d = bad.rs.addBody(boxBody(Vec3(0, 1.5f, 0), Vec3(0.25f), 30.0f));
    makeRope(bad.rs, ropeSpec(RopeKind::Rope, 0.012f), { ta, c }, { tb, d }, 2.0f);
    float spin = 0.0f;
    bad.run(0.3f, [&](float) { spin = std::max(spin, length(bad.rs.body(d).w)); });
    bad.run(3.0f);
    check(spin < 0.6f, "a rope started inside them turns the falling one at, rad/s", spin);
    check(std::fabs(bad.rs.body(d).x.y - 0.75f) < 0.02f, "  and it lands on the other, m", bad.rs.body(d).x.y);
}

// ----------------------------------------------------------- the same again --
static uint64_t hashOf(const RigidSet& rs) {
    uint64_t h = 1469598103934665603ull;
    auto eat = [&](const void* p, size_t n) {
        const unsigned char* c = (const unsigned char*)p;
        for (size_t i = 0; i < n; ++i) { h ^= c[i]; h *= 1099511628211ull; }
    };
    for (int i = 0; i < rs.bodyCount(); ++i) { eat(&rs.body(i).x, sizeof(Vec3)); eat(&rs.body(i).q, sizeof(Quat)); }
    return h;
}

// Weights on ropes over a beam, some tied to each other, some swinging.
static std::vector<Rope> rig(Lab& lab, int n) {
    std::vector<Rope> out;
    for (int i = 0; i < n; ++i) {
        const float z = 1.0f * (float)i;
        const RopeSpec s = ropeSpec(i % 3 == 2 ? RopeKind::Chain : RopeKind::Rope, i % 3 == 2 ? 0.006f : 0.012f);
        if (i % 2) {
            const int b = lab.rs.addBody(ballBody(Vec3(3, 2.8f, z), 0.2f, 30.0f + (float)i));
            out.push_back(makeRope(lab.rs, s, { Vec3(3, 5, z) }, { Vec3(3, 3, z), b }));
            lab.rs.body(b).v = Vec3(0.5f, 0, 0.2f);
        } else {
            const int a = lab.rs.addBody(boxBody(Vec3(-0.72f, 1, z), Vec3(0.15f), 20.0f + (float)i));
            const int b = lab.rs.addBody(boxBody(Vec3(0.72f, 1, z), Vec3(0.15f), 25.0f));
            out.push_back(makeRopeAlong(lab.rs, s, { Vec3(-0.72f, 1.15f, z), Vec3(-0.53f, 2.03f, z), Vec3(0.53f, 2.03f, z), Vec3(0.72f, 1.15f, z) },
                                        { Vec3(-0.72f, 1.15f, z), a }, { Vec3(0.72f, 1.15f, z), b }));
        }
    }
    return out;
}

static float quickest(const RigidSet& rs) {
    float v = 0.0f;
    for (int i = 0; i < rs.bodyCount(); ++i) if (rs.body(i).alive) v = std::max(v, length(rs.body(i).v));
    return v;
}
static bool asleep(const RigidSet& rs) {
    for (int i = 0; i < rs.bodyCount(); ++i) if (rs.body(i).alive && rs.body(i).awake) return false;
    return true;
}

// A crate with a tight rope run through it, askew: what is left where a knot
// was untied. The rope lets it through; pushed out of both its sides at once
// it wound itself up to fifteen tons and went off at 124 m/s.
static void testRunThrough() {
    float quick = 0.0f, pull = 0.0f;
    const float high = 2.5f, load = 30.0f, crate = 64.0f;
    for (int i = 0; i < 60; ++i) {
        Lab lab(true);
        RopeSpec s = ropeSpec((RopeKind)(i % 4), 0.02f);
        s.strength = 0.0f;
        const int b = lab.rs.addBody(ballBody(Vec3(0, 0.8f, 0), 0.2f, load));
        Rope rope = makeRope(lab.rs, s, { Vec3(0, 5, 0) }, { Vec3(0, 1, 0), b });
        lab.run(0.2f);
        RigidBody c = boxBody(Vec3(0.012f * (float)(i % 6), high + 0.013f * (float)(i % 10), 0.004f * (float)(i % 4)), Vec3(0.085f), crate);
        c.q = Quat::axisAngle(Vec3(0, 0, 1), 0.11f * (float)i);
        lab.rs.addBody(c);
        lab.run(0.45f, [&](float) {                         // not yet down on the load
            quick = std::max(quick, quickest(lab.rs));
            for (int ji : rope.joint) if (ji >= 0) pull = std::max(pull, lab.rs.joint(ji).lastForce);
        });
    }
    std::printf("        run through by a tight rope: %.1f m/s, %.0f N\n", quick, pull);
    check(quick < std::sqrt(2.0f * 9.81f * (high + 0.2f)), "a crate run through by a tight rope: nothing goes faster than it falls, m/s", quick);
}

// Things tied to three ropes, untied, taken away and the ropes cut, in any
// order: a rope stays one group as far as it is whole, no joint is in two
// places, and nothing flies off.
static void testKnotsAnyhow() {
    int wrong = 0, ties = 0;
    float quick = 0.0f;
    for (unsigned seed = 0; seed < 32; ++seed) {
        unsigned state = seed * 7919u + 1u;
        auto U = [&](float a, float b) {
            state = state * 1664525u + 1013904223u;
            return a + (b - a) * (float)(state >> 8) / 16777216.0f;
        };
        Lab lab(true);
        RigidSet& rs = lab.rs;
        Rope ropes[3];
        std::vector<int> knots[3], boxes;
        RopeSpec s = ropeSpec((RopeKind)(seed % 4), 0.02f);
        s.strength = 0.0f;                                  // one that snaps may well whip
        for (int i = 0; i < 3; ++i) ropes[i] = makeRope(rs, s, { Vec3(-2, 3, (float)i) }, { Vec3(2, 3, (float)i), -1, i != 2 }, U(4.1f, 5.5f));
        for (int step = 0; step < 30; ++step) {
            const int op = (int)U(0.0f, 5.99f), r = (int)U(0.0f, 2.99f);
            Rope& rope = ropes[r];
            if (op <= 2) {
                const size_t k = 1 + (size_t)U(0.0f, (float)rope.body.size() - 1.01f);
                const RigidBody& p = rs.body(rope.body[k]);
                const Vec3 at = p.toWorld(Vec3(0, -0.5f * (rope.along[k + 1] - rope.along[k]), 0)) - Vec3(0, 0.12f, 0);
                bool room = rope.knot[k] < 0 && at.y > 0.2f;
                for (int b : boxes) room &= length(rs.body(b).x - at) > 0.5f;
                if (!room) continue;
                const int b = rs.addBody(boxBody(at, Vec3(U(0.05f, 0.15f)), U(0.5f, 80.0f)));
                boxes.push_back(b);
                const int knot = tieRope(rs, rope, rope.along[k], b);
                if (knot >= 0) { knots[r].push_back(knot); ++ties; }
            } else if (op == 3 && !knots[r].empty()) {
                untieRope(rs, rope, knots[r].back());
                knots[r].pop_back();
            } else if (op == 4 && !boxes.empty()) {
                rs.removeBody(boxes.front());               // tied or not
                boxes.erase(boxes.begin());
            } else if (op == 5 && U(0.0f, 1.0f) < 0.2f) cutRope(rs, rope, U(0.0f, rope.length));
            lab.run(U(0.01f, 0.2f), [&](float) { quick = std::max(quick, quickest(rs)); });
            std::vector<int> seen((size_t)rs.jointCount(), 0);
            for (int g = 0; g < rs.groupCount(); ++g)
                for (int ji : rs.groupJoints(g)) {
                    const Joint& j = rs.joint(ji);
                    wrong += !j.used || seen[(size_t)ji]++ || rs.body(j.a).group != g;
                    wrong += j.next >= 0 && rs.body(rs.joint(j.next).a).group != g;
                }
        }
    }
    check(wrong == 0, "tied, untied, cut and taken away in any order: lists wrong", wrong);
    check(ties > 200 && quick < 45.0f, "  quickest anything goes, m/s", quick);
}

// Things tied into the middle of a rope, and ropes nobody should make.
static void testKnots(const Vec3& o) {
    const RopeSpec s = ropeSpec(RopeKind::Rope, 0.024f);
    {
        Lab lab(false);
        Rope r = makeRope(lab.rs, s, { o + Vec3(-3, 2, 0) }, { o + Vec3(3, 2, 0) }, 6.3f);
        std::vector<Vec3> p;
        std::vector<int> st;
        ropePoints(lab.rs, r, p, st);
        const size_t mid = p.size() / 2;
        const int k = lab.rs.addBody(boxBody(p[mid] - Vec3(0, 0.1f, 0), Vec3(0.1f), 100.0f));
        const int knot = tieRope(lab.rs, r, r.along[mid], k);
        const double e0 = lab.energy();
        double top = e0;
        lab.run(30.0f, [&](float) { top = std::max(top, lab.energy()); });
        // Two straight halves, longer by what the pull stretches them.
        const double W = (100.0 + 0.5 * s.mass * 6.3) * G;
        double T = 1000.0;
        for (int i = 0; i < 50; ++i) { const double c = 6.0 / (6.3 * (1.0 + T / s.stretch)); T = W / (2.0 * std::sqrt(1.0 - c * c)); }
        near_(ropeTension(lab.rs, r), T, 0.01, "100 kg tied into the middle of 6.3 m across 6 m: pull, N");
        check(top - e0 < 1.0, "  energy gained as it dropped, J", top - e0);
        untieRope(lab.rs, r, knot);
        lab.run(3.0f);
        ropePoints(lab.rs, r, p, st);
        check(st.size() == 1 && lab.rs.body(k).x.y < o.y - 30.0f, "  let go, it falls and the rope is whole: parts", (double)st.size());
        check(ropeTension(lab.rs, r) < 40.0f, "  and slack again, N", ropeTension(lab.rs, r));
    }
    {
        Lab lab(false);
        Rope r[2];
        std::vector<Vec3> p;
        std::vector<int> st;
        for (int i = 0; i < 2; ++i) r[i] = makeRope(lab.rs, s, { o + Vec3(-3, 2, i ? 0.4f : -0.4f) }, { o + Vec3(3, 2, i ? 0.4f : -0.4f) }, 6.3f);
        ropePoints(lab.rs, r[0], p, st);
        for (size_t i = 3; i + 3 < p.size(); i += 3) {
            const int k = lab.rs.addBody(boxBody(p[i] + Vec3(0, 0.0f, 0.4f), Vec3(0.15f, 0.02f, 0.5f), 4.0f));
            for (Rope& x : r) tieRope(lab.rs, x, x.along[i], k);
        }
        const int man = lab.rs.addBody(boxBody(o + Vec3(0, 1.8f, 0), Vec3(0.25f, 0.5f, 0.25f), 80.0f));
        float quick = 0.0f, when = -1.0f;
        lab.run(40.0f, [&](float t) { quick = std::max(quick, quickest(lab.rs)); if (when < 0.0f && asleep(lab.rs)) when = t; });
        check(quick < 15.0f, "80 kg dropped on a bridge of planks: quickest anything goes, m/s", quick);
        check(lab.rs.body(man).x.y > o.y + 0.8f, "  he stands on it, m", lab.rs.body(man).x.y - o.y);
        check(ropeTension(lab.rs, r[0]) < 2000.0f, "  a rope pulls, N", ropeTension(lab.rs, r[0]));
        check(when > 0.0f, "  all asleep after s", when);
    }
    {
        Lab lab(true);
        const int c = lab.rs.addBody(boxBody(Vec3(0, 0.35f, 0), Vec3(0.3f), 100.0f));
        makeRopeAlong(lab.rs, ropeSpec(RopeKind::Rope, 0.02f), { Vec3(-1, 0.012f, 0), Vec3(1, 0.012f, 0.1f) }, { Vec3(), -1, false }, { Vec3(), -1, false });
        float when = -1.0f;
        lab.run(8.0f, [&](float t) { if (when < 0.0f && asleep(lab.rs)) when = t; });
        check(when > 0.0f && lab.rs.body(c).x.y < 0.33f, "a crate stood on a rope: asleep after s", when);
    }
    {
        Lab lab(true);
        const int c = lab.rs.addBody(boxBody(Vec3(0, 1.0f, 0), Vec3(0.1f), 5.0f));
        makeRope(lab.rs, s, { Vec3(0, 1.1f, 0) }, { Vec3(0, 1.1f, 0), c });
        makeRopeAlong(lab.rs, s, { Vec3(3, 1, 0), Vec3(3, 1, 0) }, { Vec3(3, 1, 0) }, { Vec3(3, 1, 0), -1, false });
        lab.run(1.0f);
        check(quickest(lab.rs) < 1.0f, "ropes of no length do no harm: m/s", quickest(lab.rs));
        std::vector<Vec3> p;
        ropeCurve(Vec3(), Vec3(0.25f, -1.0f, 2.0f), length(Vec3(0.25f, -1.0f, 2.0f)), 2, p);
        check(length(p[1] - Vec3(0.125f, -0.5f, 1.0f)) < 1.0e-3f, "a rope just taut is a straight line, off by m", length(p[1] - Vec3(0.125f, -0.5f, 1.0f)));
    }
    {
        // The crate it is tied to goes, and something else gets the number.
        Lab lab(false);
        const int c = lab.rs.addBody(boxBody(Vec3(0, 2, 0), Vec3(0.2f), 20.0f));
        Rope r = makeRope(lab.rs, s, { Vec3(0, 5, 0) }, { Vec3(0, 2.2f, 0), c });
        lab.run(0.1f);
        lab.rs.removeBody(c);
        const int far_ = lab.rs.addBody(boxBody(Vec3(50, 5, 0), Vec3(0.2f), 1000.0f));
        const int w = jointWeld(lab.rs, far_, -1, Vec3(50, 5, 0));
        lab.run(0.5f);
        std::vector<Vec3> p;
        std::vector<int> st;
        ropePoints(lab.rs, r, p, st);
        check(p.back().x < 1.0f && ropeTension(lab.rs, r) < 200.0f, "its crate taken away, a rope ends where it ends, m", p.back().x);
        removeRope(lab.rs, r);
        check(lab.rs.joint(w).used, "  and is removed without taking a stranger's joint", 0.0);
    }
}

static void testAgain() {
    const StaticShape beam = slab(Vec3(0, 1, 10), Vec3(0.5f, 1, 12));
    uint64_t h[3];
    for (int k = 0; k < 3; ++k) {
        Lab lab(true, { beam }, k == 1 ? 7 : 0);
        rig(lab, 16);
        lab.run(3.0f);
        h[k] = hashOf(lab.rs);
    }
    check(h[0] == h[2], "sixteen ropes, 3 s, run again: the same to the last bit", 0.0);
    check(h[0] == h[1], "  and on eight threads", 0.0);

    // Frame rates: the world steps by its own clock.
    Vec3 at[3];
    const int fps[3] = { 30, 60, 144 };
    for (int k = 0; k < 3; ++k) {
        Lab lab(false);
        lab.pw.maxStepsPerFrame = 8;                // 30 fps needs eight steps a frame
        const int b = lab.rs.addBody(ballBody(Vec3(2.2f, 5, 0), 0.2f, 60.0f));
        makeRope(lab.rs, ropeSpec(RopeKind::Rope, 0.012f), { Vec3(0, 5, 0) }, { Vec3(2, 5, 0), b });
        for (int i = 0; i < fps[k] * 3; ++i) lab.pw.step(1.0f / (float)fps[k]);
        at[k] = lab.rs.body(b).x;
    }
    const float apart = std::max(length(at[0] - at[1]), length(at[2] - at[1]));
    check(apart < 0.06f, "a load let go level, 3 s at 30, 60 and 144 fps: apart by (a step at 6 m/s is 0.026), m", apart);
}

// -------------------------------------------------------------------- cost --
static double msPerFrame(Lab& lab, int frames) {
    const auto t0 = std::chrono::steady_clock::now();
    for (int i = 0; i < frames * 4; ++i) lab.pw.stepOnce();
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() / frames;
}
static double bestOf(Lab& lab) {
    double t = 1e9;
    for (int i = 0; i < 5; ++i) t = std::min(t, msPerFrame(lab, 30));
    return t;
}

static void testCost() {
    {
        const StaticShape beam = slab(Vec3(0, 1, 10), Vec3(0.5f, 1, 12));
        Lab lab(true, { beam });
        lab.awake();
        rig(lab, 16);
        lab.run(3.0f);
        const long long before = g_allocs;
        for (int i = 0; i < 480; ++i) lab.pw.stepOnce();
        check(g_allocs == before, "allocations in 480 steps of sixteen ropes at work", (double)(g_allocs - before));
    }
    {
        Lab lab(false);
        lab.awake();
        int links = 0;
        for (int i = 0; i < 10; ++i) {
            const Vec3 top((float)i, 5, 0);
            const int b = lab.rs.addBody(ballBody(top - Vec3(0, 2.2f, 0), 0.2f, 30.0f));
            links = (int)makeRope(lab.rs, ropeSpec(RopeKind::Rope, 0.012f), { top }, { top - Vec3(0, 2, 0), b }).body.size();
            lab.rs.body(b).v = Vec3(0, 0, 1);
        }
        lab.run(0.5f);
        const double ms = bestOf(lab);
        // The plan gives 150 loose things 0.5 ms a frame.
        std::printf("        ten loads swinging on ropes of %d links: %.2f ms per 60 Hz frame, one core\n", links, ms);
        check(ms * 150.0 / (10.0 * (links + 1)) < 0.5, "  that is for 150 bodies, ms", ms * 150.0 / (10.0 * (links + 1)));
    }
    {
        const StaticShape beam = slab(Vec3(0, 1, 10), Vec3(0.5f, 1, 12));
        Lab lab(true, { beam });
        lab.awake();
        const std::vector<Rope> r = rig(lab, 20);
        lab.run(3.0f);
        const double ms = bestOf(lab);
        std::printf("        twenty ropes, half of them tight over a beam, %d bodies: %.2f ms\n", lab.rs.bodyCount(), ms);
        check(ms * 150.0 / lab.rs.bodyCount() < 1.0, "  that is for 150 bodies, ms", ms * 150.0 / lab.rs.bodyCount());
        lab.rs.sleepTime = 0.5f;
        for (int i = 0; i < 120 && lab.pw.stats().awakeRigid; ++i) lab.run(1.0f);
        const double asleep = bestOf(lab);
        check(lab.pw.stats().awakeRigid == 0, "  left alone, bodies awake", lab.pw.stats().awakeRigid);
        check(asleep < 0.1, "  and then: ms", asleep);
    }
}

// ----------------------------------------------------------------------------
// By itself all of it; with a number, only that part.
int main(int argc, char** argv) {
    const int only = argc > 1 ? std::atoi(argv[1]) : 0;
    int part = 0;
    auto run = [&](const char* name, auto&& f) {
        if (only && only != ++part) return;
        std::printf("[%s]\n", name);
        f();
    };
    run("hanging", [] { testHang(kNear); testLamp(); });
    run("loaded", [] { testLoads(kNear); testSnatch(); });
    run("swinging", [] { testSwing(kNear, 0.005); });
    run("lying on things", [] { testLies(kNear); testEdge(kNear, 40.0f); testEdge(kNear, 60.0f); testBar(kNear); });
    run("parting", [] { testParts(kNear); });
    run("between moving things", [] { testTow(kNear); testCaught(); testCrates(); });
    run("tied into the middle", [] { testKnots(kNear); testRunThrough(); testKnotsAnyhow(); });
    run("the same again", [] { testAgain(); });
    run("a kilometre out: hanging, loaded, swinging", [] { testHang(kFar); testLoads(kFar); testSwing(kFar, 0.01); });
    run("a kilometre out: lying on things", [] { testLies(kFar); testEdge(kFar, 60.0f); testBar(kFar); });
    run("a kilometre out: parting, towing", [] { testParts(kFar); testTow(kFar); });
    run("cost", [] { testCost(); });
    std::printf(g_fail ? "\nFAILED (%d failures)\n" : "\nall good (0 failures)\n", g_fail);
    return g_fail ? 1 : 0;
}
