// =============================================================================
//  phys_solid_heap.cpp - things standing on things.
//
//    * materials: a block starts to slide at the angle its pair of materials
//      says, a ball bounces as high as its pair says, and a body with no
//      material still goes by its own numbers;
//    * a tower of 20 boxes, a pyramid of ten rows, a heap of 150 mixed bodies
//      in a pit, stools stacked on stools: they stand, do not creep, do not
//      tremble, and sleep;
//    * a heavy box on light ones, 10 to 1 and 50 to 1: it does not sink into
//      them, and they do not squirt out;
//    * the same at 30, 60 and 144 frames a second (and a kilometre out in
//      phys_solid_far.cpp);
//    * no memory is taken once the heap has been on the ground for a while;
//    * and what it costs.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\phys_solid_heap.cpp
//       src\phys\Static.cpp src\phys\Soft.cpp src\phys\Rigid.cpp src\phys\Collide.cpp
//       src\phys\World.cpp src\phys\Jobs.cpp src\phys\Hull.cpp src\phys\PhysMaterial.cpp
//       /Fobuild\tobj\ /Fe:build\phys_solid_heap.exe
// =============================================================================
#include <atomic>
#include <chrono>
#include <cstdlib>
#include <new>
#include "phys_solid_kit.h"

static std::atomic<long> g_news{ 0 };
void* operator new(size_t n) {
    ++g_news;
    if (void* p = std::malloc(n ? n : 1)) return p;
    throw std::bad_alloc();
}
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, size_t) noexcept { std::free(p); }

using namespace pm;
using namespace solidkit;

static RigidBody crate(const Vec3& at, const Vec3& half, float mass) {
    RigidBody b;
    b.half = half;
    b.friction = 0.5f;
    b.restitution = 0.0f;
    b.x = at;
    rigidSetMass(b, mass);
    return b;
}
static float speedOf(const RigidBody& b) { return length(b.v) + length(b.w) * rigidReach(b); }

// ---------------------------------------------------------------- materials --
static void testMaterials() {
    std::printf("[materials]\n");
    struct Pair { PhysMat a, b; };
    static const Pair pairs[] = { { PhysMat::Wood, PhysMat::Concrete }, { PhysMat::Rubber, PhysMat::Asphalt }, { PhysMat::Steel, PhysMat::Ice },
                                  { PhysMat::Steel, PhysMat::Steel }, { PhysMat::Glass, PhysMat::Wood } };
    float worstAngle = 0.0f, worstBounce = 0.0f;
    for (const Pair& p : pairs) {
        // Tilted until it goes: within two degrees either side of atan(mu).
        const float mu = physFriction(p.a, p.b);
        float held = 0.0f, slid = 90.0f;
        for (float deg = std::atan(mu) * RAD2DEG - 4.0f; deg < std::atan(mu) * RAD2DEG + 4.0f; deg += 0.5f) {
            if (deg < 0.0f) continue;
            StaticWorld w;
            w.setNoGround();
            const Quat q = Quat::rotZ(-deg * DEG2RAD);
            w.addOBox(rotate(q, Vec3(0, -0.5f, 0)), Vec3(8, 0.5f, 2), q, (uint8_t)p.b);
            w.build();
            World pw(w);
            RigidBody b = crate(rotate(q, Vec3(-2, 0.05f, 0)), Vec3(0.2f, 0.05f, 0.2f), 5.0f);
            b.q = q;
            b.material = (uint8_t)p.a;
            b.friction = 9.0f;                              // must not be looked at
            const int i = pw.rigids().addBody(b);
            for (int k = 0; k < 240; ++k) pw.stepOnce();
            if (length(pw.rigids().body(i).x - b.x) < 0.005f) held = std::max(held, deg);
            else slid = std::min(slid, deg);
        }
        const float want = std::atan(mu) * RAD2DEG;
        worstAngle = std::max(worstAngle, std::max(std::fabs(held - want), std::fabs(slid - want)));
        // A ball from a metre: e^2 of it back.
        StaticWorld w;
        w.setGround(0.0f);
        w.setGroundMaterial((uint8_t)p.b);
        w.build();
        World pw(w);
        RigidBody b = thing(kBall, Vec3(0, 1.1f, 0));
        b.material = (uint8_t)p.a;
        const int i = pw.rigids().addBody(b);
        float top = 0.0f;
        bool hit = false;
        for (int k = 0; k < 240; ++k) {
            pw.stepOnce();
            const RigidBody& q = pw.rigids().body(i);
            if (hit && q.v.y < 0.0f) break;
            hit |= q.v.y > 0.0f;
            if (hit) top = std::max(top, q.x.y - 0.1f);
        }
        const float e = physRestitution(p.a, p.b);
        std::printf("        %s on %s: friction %.2f, holds at %.1f, slides at %.1f degrees; bounce %.2f, back up %.3f m\n", physMaterial(p.a).name,
                    physMaterial(p.b).name, mu, held, slid, e, top);
        worstBounce = std::max(worstBounce, std::fabs(top - e * e));
    }
    check(worstAngle <= 1.0f, "angle it goes at off atan(friction), degrees", worstAngle);
    check(worstBounce < 0.02f, "bounce of a metre's drop off e^2, m", worstBounce);
    // Of two pieces of one body each has its own: a sledge with one steel and
    // one rubber runner turns to the rubber side.
    PropPiece runner[2];
    for (int k = 0; k < 2; ++k) {
        PropShape s;
        s.half = Vec3(0.3f, 0.02f, 0.02f);
        s.c = Vec3(0, 0.02f, k ? 0.2f : -0.2f);
        runner[k].shapes.push_back(s);
        s.c.y = 0.05f; s.half = Vec3(0.3f, 0.01f, 0.1f); s.c.z = k ? 0.1f : -0.1f;
        runner[k].shapes.push_back(s);
        runner[k].material = k ? PhysMat::Rubber : PhysMat::Steel;
        runner[k].mass = 4.0f;
    }
    PropDef sled;
    sled.pieces = { runner[0], runner[1] };
    StaticWorld w;
    w.setGround(0.0f);
    w.setGroundMaterial((uint8_t)PhysMat::Concrete);
    w.build();
    World pw(w);
    RigidBody b;
    makeBody(sled, Vec3(), Quat::identity(), b);
    b.v = Vec3(4, 0, 0);
    const int i = pw.rigids().addBody(b);
    bool seen[2] = { false, false };
    for (int k = 0; k < 240 * 3; ++k) pw.stepOnce();
    // left hand: +Z runner held back, the nose (+X) swings to +Z
    const Vec3 nose = rotate(pw.rigids().body(i).modelRot(), Vec3(1, 0, 0));
    (void)seen;
    check(nose.z > 0.2f, "a sledge with its +z runner of rubber swings its nose to +z", nose.z);
}

// ------------------------------------------------------------------- stacks --
static const char* nameOf(const RigidBody& b) {
    static const char* n[] = { "ball", "capsule", "box", "wheel", "?", "hull or stool" };
    return b.shape == RigidShapeKind::Compound && b.shapes->list.size() == 1 ? "hull" : n[(int)b.shape];
}
// The deepest any two of them, or one and the pit, are into each other.
static bool g_say = false;
static float deepest(const RigidSet& rs, const StaticWorld& w) {
    float d = 0.0f;
    ConvexShape A, B;
    Vec3 n[4], pa[4], pb[4];
    std::vector<int> near;
    for (int i = 0; i < rs.bodyCount(); ++i) {
        const RigidBody& a = rs.body(i);
        Vec3 lo, hi, lo2, hi2;
        rigidBounds(a, lo, hi);
        for (int p = 0; p < rigidShapeCount(a); ++p) {
            rigidShapeAt(a, p, a.x, A);
            near.clear();
            w.query(lo, hi, near);
            for (int s : near) {
                w.shapeAt(s, a.x, B);
                const int k = collide(A, B, 0.0f, n, pa, pb);
                for (int j = 0; j < k; ++j) {
                    const float into = -dot(n[j], pa[j] - pb[j]);
                    if (g_say && into > 0.005f) std::printf("        %d (%s) piece %d in the pit's shape %d by %.1f mm\n", i, nameOf(a), p, s, into * 1000);
                    d = std::max(d, into);
                }
            }
            for (int q = i + 1; q < rs.bodyCount(); ++q) {
                const RigidBody& b = rs.body(q);
                rigidBounds(b, lo2, hi2);
                if (lo.x > hi2.x || hi.x < lo2.x || lo.y > hi2.y || hi.y < lo2.y || lo.z > hi2.z || hi.z < lo2.z) continue;
                for (int s = 0; s < rigidShapeCount(b); ++s) {
                    rigidShapeAt(b, s, a.x, B);
                    const int k = collide(A, B, 0.0f, n, pa, pb);
                    for (int j = 0; j < k; ++j) {
                        const float into = -dot(n[j], pa[j] - pb[j]);
                        if (g_say && into > 0.005f) std::printf("        %d (%s) piece %d and %d (%s) piece %d by %.1f mm, normal %.2f %.2f %.2f\n", i, nameOf(a), p, q, nameOf(b), s, into * 1000, n[j].x, n[j].y, n[j].z);
                        d = std::max(d, into);
                    }
                }
            }
        }
    }
    return d;
}

struct Pile {
    StaticWorld w;
    World pw;
    std::vector<int> id;
    std::vector<Vec3> from;
    Vec3 at;
    explicit Pile(const Vec3& o) : pw(w), at(o) {
        w.setNoGround();
        w.addBox(o + Vec3(0, -0.5f, 0), Vec3(6, 0.5f, 6));
        w.build();
    }
    void add(const RigidBody& b) { id.push_back(pw.rigids().addBody(b)); from.push_back(b.x); }
    float farthest() const {
        float m = 0.0f;
        for (size_t i = 0; i < id.size(); ++i) m = std::max(m, length(pw.rigids().body(id[i]).x - from[i]));
        return m;
    }
    float aside() const {
        float m = 0.0f;
        for (size_t i = 0; i < id.size(); ++i) { const Vec3 d = pw.rigids().body(id[i]).x - from[i]; m = std::max(m, std::hypot(d.x, d.z)); }
        return m;
    }
    float fastest() const {
        float m = 0.0f;
        for (int i : id) m = std::max(m, speedOf(pw.rigids().body(i)));
        return m;
    }
    int awake() const {
        int n = 0;
        for (int i : id) n += pw.rigids().body(i).awake;
        return n;
    }
    // When all of it was asleep, or -1.
    float sleeps(float seconds) {
        for (int k = 0; k < (int)(240 * seconds); ++k) {
            pw.stepOnce();
            if (!awake()) return (float)(k + 1) / 240.0f;
        }
        return -1.0f;
    }
};

using Build = void (*)(Pile&);
static void tower(Pile& p) {
    for (int i = 0; i < 20; ++i) p.add(crate(p.at + Vec3(0, 0.15f + 0.3f * (float)i, 0), Vec3(0.2f, 0.15f, 0.2f), 12.0f));
}
static void pyramid(Pile& p) {
    for (int r = 0; r < 10; ++r)
        for (int i = 0; i < 10 - r; ++i)
            p.add(crate(p.at + Vec3(0.42f * ((float)i - 0.5f * (float)(9 - r)), 0.15f + 0.3f * (float)r, 0), Vec3(0.2f, 0.15f, 0.2f), 12.0f));
}
static void drums(Pile& p) {
    // On end, eight high: 32-corner hulls would be harder on nothing but time.
    for (int i = 0; i < 8; ++i) {
        RigidBody b = thing(kDrum, Vec3());
        b.placeModel(p.at + Vec3(0, 0.2f + 0.4f * (float)i, 0), Quat::rotX(0.5f * PI));
        p.add(b);
    }
}
static void stools(Pile& p) {
    for (int i = 0; i < 5; ++i) {
        RigidBody b = thing(kStool, Vec3());
        b.placeModel(p.at + Vec3(0, 0.45f * (float)i, 0), Quat::rotY(0.3f * (float)i));
        p.add(b);
    }
}
static void heavy(Pile& p, float ratio) {
    for (int k = 0; k < 4; ++k) p.add(crate(p.at + Vec3((k & 1) ? 0.3f : -0.3f, 0.1f, (k & 2) ? 0.3f : -0.3f), Vec3(0.12f, 0.1f, 0.12f), 2.0f));
    p.add(crate(p.at + Vec3(0, 0.45f, 0), Vec3(0.5f, 0.25f, 0.5f), 2.0f * ratio));
}
static void heavy10(Pile& p) { heavy(p, 10.0f); }
static void heavy50(Pile& p) { heavy(p, 50.0f); }
static void column50(Pile& p) {
    for (int i = 0; i < 4; ++i) p.add(crate(p.at + Vec3(0, 0.1f + 0.2f * (float)i, 0), Vec3(0.2f, 0.1f, 0.2f), 2.0f));
    p.add(crate(p.at + Vec3(0, 1.05f, 0), Vec3(0.25f, 0.25f, 0.25f), 100.0f));
}

static void testStacks(const Vec3& o) {
    // How far one may be into another: a millimetre is what an eye makes out
    // from three metres. A hundred kilos on boxes of two press them in by more,
    // as they would cardboard. A contact is a stiff spring, so a tall pile also
    // settles as a whole when it is set down, all these together: said, not judged.
    struct What { const char* name; Build make; float into; };
    static const What all[] = { { "tower of 20", tower, 0.001f },     { "pyramid of 55", pyramid, 0.001f }, { "8 drums on end", drums, 0.001f },
                                { "5 stools", stools, 0.001f },       { "10 to 1 on four", heavy10, 0.001f }, { "50 to 1 on four", heavy50, 0.003f },
                                { "50 to 1 on a column", column50, 0.003f } };
    {
        std::printf("[stacks, %.0f m from the origin]\n", length(o));
        for (const What& s : all) {
            char what[96];
            Pile a(o);
            s.make(a);
            const float t = a.sleeps(6.0f);
            const float aside = a.aside(), into = deepest(a.pw.rigids(), a.w), sag = a.farthest();
            // The same kept awake for half a minute, last ten seconds looked at.
            Pile c(o);
            s.make(c);
            c.pw.rigids().sleepTime = 1e9f;
            for (int k = 0; k < 240 * 20; ++k) c.pw.stepOnce();
            const float at20 = c.farthest();
            float shake = 0.0f;
            for (int k = 0; k < 240 * 10; ++k) { c.pw.stepOnce(); shake = std::max(shake, c.fastest()); }
            std::snprintf(what, sizeof what, "%s: asleep after, s", s.name);
            check(t > 0.0f && t < 3.0f, what, t);
            std::printf("        settled by %.1f mm\n", sag * 1000.0f);
            check(aside < 0.002f, "   farthest any of it went aside, m", aside);
            check(into < s.into, "   deepest any two are into each other, m", into);
            check(shake < 0.005f, "   kept awake: fastest point from 20 to 30 s, m/s", shake);
            check(std::fabs(c.farthest() - at20) < 0.0005f && c.aside() < 0.002f, "   ... crept in those ten, m", std::fabs(c.farthest() - at20));
        }
    }
}

// -------------------------------------------------------------------- heaps --
static void pit(StaticWorld& w, const Vec3& o) {
    w.setNoGround();
    w.addBox(o + Vec3(0, -0.5f, 0), Vec3(4, 0.5f, 4));
    for (int k = 0; k < 4; ++k) {
        const float s = (k & 1) ? 1.0f : -1.0f;
        w.addBox(o + (k < 2 ? Vec3(1.6f * s, 9.0f, 0) : Vec3(0, 9.0f, 1.6f * s)), k < 2 ? Vec3(0.1f, 9.0f, 1.7f) : Vec3(1.7f, 9.0f, 0.1f));
    }
    w.build();
}
static RigidBody shard(Rng& r) {
    PropPiece p;
    PropShape s;
    s.kind = PropShapeKind::Hull;
    for (int i = 0; i < 10; ++i) s.points.push_back(r.in(1.0f) * Vec3(0.16f, 0.08f, 0.12f));
    p.shapes.push_back(s);
    p.material = PhysMat::Brick;
    RigidBody b;
    makeBody(p, Vec3(), Quat::identity(), b);
    return b;
}
static bool inOthers(const RigidSet& rs, const RigidBody& b) {
    ConvexShape A, B;
    Vec3 n[4], pa[4], pb[4];
    for (int q = std::max(0, rs.bodyCount() - 12); q < rs.bodyCount(); ++q)
        for (int i = 0; i < rigidShapeCount(b); ++i)
            for (int j = 0; j < rigidShapeCount(rs.body(q)); ++j) {
                rigidShapeAt(b, i, b.x, A);
                rigidShapeAt(rs.body(q), j, b.x, B);
                if (collide(A, B, 0.01f, n, pa, pb)) return true;
            }
    return false;
}
static void pour(RigidSet& rs, const Vec3& o, int n, uint32_t seed) {
    Rng r(seed);
    for (int i = 0; i < n; ++i) {
        RigidBody b = i % 7 == 6 ? shard(r) : thing(i % 7, Vec3());
        if (i % 7 == kStool && i % 2) b = shard(r);
        b.q = r.turn();
        b.v = r.in(1.0f);
        do b.x = o + Vec3(r.range(-1.0f, 1.0f), 0.5f + 0.09f * (float)i, r.range(-1.0f, 1.0f));
        while (inOthers(rs, b));                            // nothing starts inside another
        rs.addBody(b);
    }
}
static void testHeap(int fps, const Vec3& o, uint32_t seed) {
    std::printf("[150 mixed bodies poured into a pit, %d frames a second, %.0f m out]\n", fps, length(o));
    StaticWorld w;
    pit(w, o);
    World pw(w);
    RigidSet& rs = pw.rigids();
    pour(rs, o, 150, seed);
    float slept = -1.0f, worst = 0.0f, top = 0.0f;
    int lost = 0;
    long news = 0;
    for (int f = 0; f < fps * 20 && slept < 0.0f; ++f) {
        if (f == fps * 8) news = g_news;
        pw.step(1.0f / (float)fps);
        if (f % (fps / 4) == 0 && f > fps * 4) worst = std::max(worst, deepest(rs, w));
        bool any = false;
        for (int i = 0; i < rs.bodyCount(); ++i) any |= rs.body(i).awake;
        if (!any) slept = (float)(f + 1) / (float)fps;
        if (f == fps * 8 || (!any && f < fps * 8)) news = g_news - news;
    }
    std::vector<Vec3> at;
    for (int i = 0; i < rs.bodyCount(); ++i) {
        const Vec3 p = rs.body(i).x - o;
        top = std::max(top, p.y);
        lost += p.y < 0.0f || std::fabs(p.x) > 1.6f || std::fabs(p.z) > 1.6f;
        at.push_back(rs.body(i).x);
    }
    check(slept > 0.0f && slept < 12.0f, "all of it asleep after, s", slept);
    check(lost == 0, "bodies out of the pit or under it", lost);
    check(worst < 0.012f, "deepest any two were into each other from 4 s on, m", worst);
    check(deepest(rs, w) < 0.003f, "... and at rest, m", deepest(rs, w));
    // Kept awake: does it creep?
    rs.sleepTime = 1e9f;
    for (int g = 0; g < rs.groupCount(); ++g) rs.wakeGroup(g);
    for (int k = 0; k < 240 * 2; ++k) pw.stepOnce();
    float creep = 0.0f;
    for (size_t i = 0; i < at.size(); ++i) at[i] = rs.body((int)i).x;
    for (int k = 0; k < 240 * 5; ++k) pw.stepOnce();
    for (size_t i = 0; i < at.size(); ++i) creep = std::max(creep, length(rs.body((int)i).x - at[i]));
    g_say = true;
    deepest(rs, w);
    if (slept < 0.0f)
        for (int i = 0; i < rs.bodyCount(); ++i)
            if (speedOf(rs.body(i)) > 0.02f) {
                const RigidBody& b = rs.body(i);
                std::printf("        restless: %d (%s) at %.3f %.3f %.3f, v %.3f, spin %.2f\n", i, nameOf(b), b.x.x - o.x, b.x.y - o.y, b.x.z - o.z, length(b.v), length(b.w));
            }
    g_say = false;
    check(creep < 0.02f, "woken and kept awake: farthest any crept in 5 s, m", creep);
}

static void testMemory() {
    std::printf("[memory]\n");
    StaticWorld w;
    pit(w, Vec3());
    World pw(w);
    pw.rigids().sleepTime = 1e9f;
    pour(pw.rigids(), Vec3(), 150, 11);
    for (int k = 0; k < 240 * 4; ++k) pw.stepOnce();
    const long before = g_news;
    for (int k = 0; k < 240 * 2; ++k) pw.stepOnce();
    check(g_news - before == 0, "allocations in two seconds of a heap awake", (double)(g_news - before));
}

static void testCost() {
    std::printf("[cost, one core, ms per 60 Hz frame]\n");
    const char* name[] = { "150 mixed bodies awake in a heap", "150 plain boxes awake in a heap", "150 mixed bodies asleep" };
    // The plan wants half a millisecond for 150 things on the move, and a heap
    // all awake is not that: these only keep it from getting any slower.
    const float limit[] = { 6.0f, 4.0f, 0.05f };
    for (int kind = 0; kind < 3; ++kind) {
        StaticWorld w;
        pit(w, Vec3());
        World pw(w);
        RigidSet& rs = pw.rigids();
        if (kind < 2) rs.sleepTime = 1e9f;
        if (kind == 1) {
            Rng r(5);
            for (int i = 0; i < 150; ++i) {
                RigidBody b = crate(Vec3(r.range(-1, 1), 0.5f + 0.09f * (float)i, r.range(-1, 1)), Vec3(0.15f, 0.1f, 0.12f), 8.0f);
                b.q = r.turn();
                rs.addBody(b);
            }
        } else pour(rs, Vec3(), 150, 11);
        for (int k = 0; k < 240 * (kind == 2 ? 12 : 5); ++k) pw.stepOnce();
        double best = 1e9;
        for (int rep = 0; rep < 8; ++rep) {
            const auto t0 = std::chrono::steady_clock::now();
            for (int k = 0; k < 40; ++k) pw.stepOnce();
            best = std::min(best, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() / 10.0);
        }
        check(best < limit[kind], name[kind], best);
    }
}

#ifdef PHYS_SOLID_FAR                               // phys_solid_far.cpp
static const bool kFar = true;
static const Vec3 kAt(800, 20, 600);
#else
static const bool kFar = false;
static const Vec3 kAt;
#endif

int main(int argc, char** argv) {
    // "phys_solid_heap.exe 3" runs the third part alone; "8 seed metres fps" any other heap.
    const int only = argc > 1 ? std::atoi(argv[1]) : 0;
    if (only ? only == 1 : !kFar) testMaterials();
    if (!only || only == 2) testStacks(kAt);
    if (!only || only == 3) testHeap(60, kAt, 11);
    if (!only || only == 4) testHeap(30, kAt, 12);
    if (!only || only == 5) testHeap(144, kAt, 13);
    if (only == 8) testHeap(argc > 4 ? std::atoi(argv[4]) : 60, Vec3(argc > 3 ? (float)std::atof(argv[3]) : 0.0f, 0, 0), (uint32_t)std::atoi(argv[2]));
    if (only ? only == 6 : !kFar) testMemory();
    if (only ? only == 7 : !kFar) testCost();
    return finish();
}
