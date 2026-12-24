// =============================================================================
//  phys_break_ways.cpp - the other ways a thing gets broken: a rope, a boot, a
//  wave, a car that is not a rigid body, what falls on it - and what it takes
//  down with it.
//
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\phys_break_ways.cpp
//       src\phys\Break.cpp src\phys\BreakNet.cpp src\phys\Shatter.cpp src\phys\PropDef.cpp src\phys\PhysMaterial.cpp
//       src\phys\Collide.cpp src\phys\World.cpp src\phys\Rigid.cpp src\phys\Soft.cpp src\phys\Static.cpp src\phys\Jobs.cpp
// =============================================================================
#include "phys_break_kit.h"
using namespace pm;
using breakkit::World;

static int g_failed = 0;
static void check(bool ok, const char* what, double got) {
    std::printf("  %s  %-64s %g\n", ok ? "ok  " : "FAIL", what, got);
    if (!ok) ++g_failed;
}
// The middle of a piece of the def (or of its biggest splinter), world; what
// is left of it still in place and standing.
struct At { bool found = false, loose = false, whole = false; Vec3 c; Quat q; };
static At where(const World& w, uint32_t id, int piece) {
    At a;
    w.bw.each([&](const BreakView& v) {
        if (v.id != id || v.piece != piece || !v.whole) return;
        a.found = a.whole = true;
        a.loose = v.loose;
        a.q = v.rot;
        a.c = v.pos + rotate(v.rot, pieceMass(*v.whole).com);
    });
    return a;
}
static std::vector<int> named(const PropDef& d, const char* name) {
    std::vector<int> out;
    for (size_t i = 0; i < d.pieces.size(); ++i) if (d.pieces[i].name == name) out.push_back((int)i);
    return out;
}

static void testRope() {
    std::printf("[a rope on the middle post of a long fence]\n");
    const PropDef d = propBuild("fence_run");
    const int post = named(d, "post")[5];
    World w;
    const uint32_t id = w.add("fence_run");
    const Vec3 top = where(w, id, post).c + Vec3(0, 0.85f, 0);
    check(!w.bw.pull(id, top, Vec3(0, 0, -400.0f)), "a man leaning on it, 400 N: it stands", 400);
    // An ordinary fence post stands 60 cm deep in rammed earth.
    float f = 500.0f;
    for (; f < 60000.0f && !w.bw.pull(id, top, Vec3(0, f, 0)); f *= 1.05f) {}
    check(f > 1500.0f && f < 20000.0f, "straight up it gives at, N", f);
    w.run(3.0f);
    const At p = where(w, id, post);
    std::printf("    the post: %s, its middle at %.2f m\n", !p.found ? "in pieces" : p.loose ? "off" : "still nailed to the rails", p.c.y);
    int up = 0, all = 0;
    for (int r : named(d, "rail")) { const At a = where(w, id, r); ++all; up += a.found && a.c.y > 0.15f; }
    check(up >= all - 2, "rails still up, hanging where it stood", up);
    // And knocked right out, off its nails: a motorcycle at walking pace, 1.5 kJ
    // on the post alone.
    BreakBlow b;
    b.at = Vec3(0, 0.6f, 0.05f);
    b.dir = Vec3(0, 0, -1);
    b.mass = 60.0f; b.speed = 7.0f; b.reach = 0.02f; b.stiffness = 2.0e6f;
    w.bw.strike(b);
    w.run(9.0f);
    check(where(w, id, post).loose || !where(w, id, post).found, "knocked out, it is off", 1);
    // The two bays on it come down and may take the next one along; it does not
    // run down the fence.
    int far_ = 0;
    up = 0;
    for (int r : named(d, "rail")) {
        if (std::fabs(pieceMass(d.pieces[(size_t)r]).com.x) < 4.0f) continue;
        const At a = where(w, id, r);
        ++far_;
        up += a.found && !a.loose;
    }
    check(far_ >= 16 && up == far_, "and past the neighbours the fence stands, rails", up);
    check(w.awake() == 0, "all asleep, still awake", w.awake());
    w.tell("post out");
}

// A blow far too hard for it, and nothing may come of that but what the blow
// brought: this one once had boards 200 m off five seconds later.
static void testHard() {
    std::printf("[a quarter of a tonne at 10, 20, 30 m/s on one post of a long fence]\n");
    for (float v : { 10.0f, 20.0f, 30.0f }) {
        World w;
        const uint32_t id = w.add("fence_run");
        w.bw.pull(id, Vec3(0, 1.8f, 0), Vec3(0, 3700.0f, 0));
        w.run(1.0f);
        BreakBlow b;
        b.at = Vec3(0, 0.6f, 0.05f);
        b.dir = Vec3(0, 0, -1);
        b.mass = 250.0f; b.speed = v; b.reach = 0.02f; b.stiffness = 2.0e6f;
        w.bw.strike(b);
        float most = 0.0f;
        w.watch = true;
        for (int i = 0; i < 2400; ++i) {
            w.step();
            if (i > 240) for (int k = 0; k < w.pw.rigids().bodyCount(); ++k) if (w.body(k).alive) most = std::max(most, length(w.body(k).v));
        }
        std::printf("    %.0f m/s: ", v);
        w.tell("");
        check(most < v, "a second later nothing goes faster than the blow did, m/s", most);
        check(w.gain < 5.0f, "no step adds energy, the most, J", w.gain);
        // A slab on its flat with friction 0.5 slides v^2 / 2 mu g, after the
        // 0.7 s a board takes to come down from above the fence.
        const float slide = v * v / (2.0f * 0.5f * 9.81f);
        check(w.farthest() < slide + 0.7f * v + 5.0f, "nor lies farther off than it could slide, m", w.farthest());
        check(w.awake() == 0, "all asleep, still awake", w.awake());
    }
}

static void testNeighbour() {
    std::printf("[one bay of a long fence hit: 1.35 t at 40 km/h into the fifth]\n");
    const PropDef d = propBuild("fence_run");
    World w;
    const uint32_t id = w.add("fence_run");
    w.addCar(Vec3(-1.2f, 0, 5.2f), Vec3(0, 0, -1), 11.1f);
    for (int i = 0; i < 1200; ++i) { if (i == 160) w.car.brake = true; w.step(); }
    // By bay: how many of its boards and rails are off or in pieces.
    int off[10] = {}, all[10] = {};
    for (const char* n : { "board", "rail" })
        for (int p : named(d, n)) {
            const int bay = std::clamp((int)std::floor((pieceMass(d.pieces[(size_t)p]).com.x + 12.0f) / 2.4f), 0, 9);
            const At a = where(w, id, p);
            ++all[bay];
            off[bay] += !a.found || a.loose;
        }
    std::printf("    off, by bay:");
    for (int i = 0; i < 10; ++i) std::printf(" %d", off[i]);
    std::printf(" of %d\n", all[0]);
    check(off[4] >= 9, "the bay it hit is open", off[4]);
    check(off[3] + off[5] >= 1, "it took something of its neighbours", off[3] + off[5]);
    check(off[0] + off[1] + off[8] + off[9] == 0, "two bays on nothing is off", off[0] + off[1] + off[8] + off[9]);
    w.run(5.0f);
    check(w.awake() == 0 && w.under() < 0.02f, "all asleep, still awake", w.awake());
}

static void testFalls() {
    std::printf("[what falls finishes the next one]\n");
    {
        World w;
        const uint32_t crate = w.add("crate");
        w.add("concrete_block", Vec3(0, 1.5f, 0));
        w.run(8.0f);
        check(w.bw.broken(crate) && w.count("gone") + w.count("broken") >= 4, "two tonnes from a metre onto a crate: bonds gone", w.count("gone"));
        check(w.awake() == 0 && w.under() < 0.02f, "lies still on it, awake", w.awake());
        w.tell("block on crate");
    }
    {
        World w;
        const uint32_t bench = w.add("bench");
        w.add("concrete_block", Vec3(0.2f, 1.4f, 0));
        w.run(5.0f);
        check(w.bw.broken(bench), "and half a metre onto a bench", w.count("bent") + w.count("gone"));
        check(w.awake() == 0 && w.under() < 0.02f, "still, awake", w.awake());
        w.tell("block on bench");
    }
    {
        // The boards that a ram knocks out of a fence, into a pane behind it.
        // How they fly is chance, and some miss: so nine times, two
        // centimetres apart, and most have to hit.
        int early = 0, through = 0;
        for (int k = 0; k < 9; ++k) {
            World w;
            w.add("picket_fence");
            const uint32_t pane = w.add("window", Vec3(0, -0.9f, -1.7f));       // down to the ground, a shop's
            const int ram = w.addBall(Vec3(0.02f * (float)(k - 4), 0.75f, 1.0f), Vec3(0, 0, -16.0f), 0.2f, 120.0f);
            while (w.body(ram).x.z > -1.0f) w.step();
            early += w.bw.broken(pane);
            w.pw.rigids().removeBody(ram);
            w.run(5.0f);
            through += w.bw.broken(pane);
            if (k == 4) w.tell("fence into pane");
        }
        check(early == 0, "a ram through a fence, stopped short of the pane behind: broken by then", early);
        check(through >= 5, "what it knocked out goes on and breaks it, of nine", through);
    }
}

static void testDoor() {
    std::printf("[a door: knuckles, then a boot]\n");
    const PropDef d = propBuild("door");
    World w;
    const uint32_t id = w.add("door");
    BreakBlow b;
    b.at = Vec3(0.1f, 1.45f, 0.006f);
    b.dir = Vec3(0, 0, -1);
    b.mass = 0.6f; b.speed = 2.0f;
    for (int i = 0; i < 5; ++i) w.bw.strike(b);
    check(!w.bw.broken(id), "knocked at five times: nothing", 5);
    b.at = Vec3(0.36f, 1.0f, 0.02f);
    b.mass = 8.0f; b.speed = 7.0f; b.stiffness = 6.0e4f; b.reach = 0.1f;
    int kicks = 0;
    while (kicks < 8 && !w.bw.broken(id)) { w.bw.strike(b); ++kicks; w.run(0.3f); }
    check(kicks >= 1 && kicks <= 3, "a boot by the latch, 196 J: open after, kicks", kicks);
    const Vec3 was = pieceMass(d.pieces[1]).com;
    float open = 0.0f;
    for (int i = 0; i < 480; ++i) { w.step(); open = std::max(open, length(where(w, id, 1).c - was)); }
    check(open > 0.4f, "it swings: the latch side has moved, m", open);
    const At h = where(w, id, 0);
    check(h.found && length(h.c - pieceMass(d.pieces[0]).com) < 0.15f, "and hangs on its hinges: that side has moved, m", length(h.c - pieceMass(d.pieces[0]).com));
    w.run(6.0f);
    check(w.awake() == 0, "asleep in the end", w.awake());
    w.tell("door");
}

static void testWall() {
    std::printf("[a garden wall, half a brick thick]\n");
    {
        World w;
        const uint32_t id = w.add("brick_wall");
        BreakBlow b;
        b.at = Vec3(0, 0.7f, 0.06f);
        b.dir = Vec3(0, 0, -1);
        w.bw.strike(b);
        check(!w.bw.broken(id), "a fist does nothing to it", 96);
        b.mass = 4.5f; b.speed = 12.0f; b.stiffness = 2.0e6f;         // a 10 lb sledge, 324 J
        int n = 0;
        while (n < 20 && w.count("gone") + w.count("broken") == 0) { w.bw.strike(b); ++n; w.step(); }
        check(n <= 8, "a sledgehammer: first brick out after, blows", n);
    }
    World w;
    w.add("brick_wall");
    w.addCar(Vec3(0, 0, 5.2f), Vec3(0, 0, -1), 8.33f);
    for (int i = 0; i < 1440; ++i) { if (i == 160) w.car.brake = true; w.step(); if (i == 160) check(w.carSpeed() > 3.0f, "1.35 t at 30 km/h goes through, still doing m/s", w.carSpeed()); }
    check(w.bw.looseCount() > 15, "bricks and lumps", w.bw.looseCount());
    w.run(4.0f);
    check(w.awake() == 0 && w.under() < 0.02f, "asleep ten seconds on, still awake", w.awake());
    w.tell("wall");
}

static void testBlast() {
    std::printf("[a grenade, 250 Pa s a metre off]\n");
    World w;
    const uint32_t near_ = w.add("window", Vec3(0, 0, -2.0f)), far_ = w.add("window", Vec3(0, 0, -25.0f));
    const uint32_t crate = w.add("crate", Vec3(1.5f, 0, 0)), fence = w.add("fence_bay", Vec3(0, 0, 12.0f));
    const int n = w.bw.blast(Vec3(0, 0.3f, 0), 250.0f, 30.0f);
    check(w.bw.broken(near_), "the pane two metres away is gone; things broken", n);
    check(!w.bw.broken(far_), "one at 25 m is not", 0);
    check(!w.bw.broken(fence), "nor is a fence at 12 m", 0);
    // 250 / 1.53^2 over the 0.24 m^2 it shows is 26 N s, on 14 kg.
    float m = 0.0f;
    Vec3 P;
    for (int i = 0; i < w.pw.rigids().bodyCount(); ++i) if (w.body(i).alive && w.bw.ofBody(i) == crate) { m += w.body(i).mass(); P += w.body(i).v * w.body(i).mass(); }
    check(length(P) / m > 1.0f && length(P) / m < 4.0f, "the crate at a metre and a half is thrown at, m/s", length(P) / m);
    w.run(8.0f);
    check(w.awake() == 0 && w.under() < 0.02f, "all asleep, still awake", w.awake());
    w.tell("blast");
}

static void testSweep() {
    std::printf("[a car that is not a rigid body: sweep()]\n");
    World w;
    w.add("fence_bay");
    BreakMover m;
    m.x = Vec3(0, 0.62f, 3.5f);
    m.v = Vec3(0, 0, -8.33f);
    m.half = Vec3(0.88f, 0.36f, 2.05f);
    const float dt = w.pw.stepDt;
    bool broke = false;
    for (int i = 0; i < 240; ++i) {
        broke |= w.bw.sweep(m, dt);
        m.x += m.v * dt + m.push;
        w.step();
    }
    const float lost = 1.0f - length(m.v) / 8.33f;
    check(broke && lost > 0.03f && lost < 0.20f, "through the same fence it loses", lost);
    check(w.bw.looseCount() > 15, "boards, rails, splinters", w.bw.looseCount());
    check(length(m.w) < 1.0f, "and is not spun, rad/s", length(m.w));
    World v;
    v.add("concrete_block");
    BreakMover k;
    k.x = Vec3(0, 0.62f, 3.5f);
    k.v = Vec3(0, 0, -8.33f);
    k.half = Vec3(0.88f, 0.36f, 2.05f);
    for (int i = 0; i < 240; ++i) { v.bw.sweep(k, dt); k.x += k.v * dt + k.push; v.step(); }
    std::printf("    into two tonnes of concrete: going on at %.2f m/s, got to %.2f\n", -k.v.z, k.x.z);
    check(-k.v.z < 4.5f, "a concrete block takes at least half of it", -k.v.z);
    // It shoves the block along; the nose has to stay on its own side of it.
    float block = 0.0f;
    v.bw.each([&](const BreakView& e) { block = e.pos.z; });
    check(k.x.z - 2.05f - (block + 0.3f) > -0.05f, "and does not let it through: its nose inside the block, m", block + 0.3f - (k.x.z - 2.05f));
    check(block > -2.0f, "which it has shoved, m", -block);
}

static void testAdopt() {
    std::printf("[a crate somebody else looks after]\n");
    World w;
    const PropDef d = propBuild("crate");
    float m = 0.0f;
    for (const PropPiece& p : d.pieces) m += pieceMass(p).mass;
    RigidBody b;
    b.half = Vec3(0.3f, 0.2f, 0.2f);
    b.x = Vec3(0, 6.0f, 0);
    rigidSetMass(b, m);
    const int body = w.pw.rigids().addBody(b);
    int taken = 0;
    w.bw.onTake = [&](uint32_t, int at) { taken += at == body; w.pw.rigids().removeBody(at); };
    const uint32_t id = w.bw.adopt(d, body, Vec3(0, -0.2f, 0), Quat::identity(), 77);
    check(id && w.bw.ofBody(body) == id && w.bw.user(id) == 77, "it is ours to break and theirs to move", id != 0);
    w.run(0.5f);
    check(taken == 0 && w.body(body).alive, "falling, it is still theirs", taken);
    w.run(4.0f);
    check(taken == 1, "it burst: told once, with that body", taken);
    check(w.bw.looseCount() > 2, "and the parts are ours", w.bw.looseCount());
    check(w.awake() == 0, "asleep, still awake", w.awake());
}

static void testRemove() {
    std::printf("[taken away again]\n");
    World w;
    int bodies0 = 0;
    for (int i = 0; i < w.pw.rigids().bodyCount(); ++i) bodies0 += w.body(i).alive;
    uint32_t last = 0;
    size_t size = 0;
    for (int round = 0; round < 6; ++round) {
        std::vector<uint32_t> ids;
        for (int i = 0; i < 6; ++i) ids.push_back(w.add(i & 1 ? "crate" : "fence_bay", Vec3(4.0f * (float)i, 0, 0)));
        for (int i = 0; i < 6; ++i) {
            BreakBlow b;
            b.at = Vec3(4.0f * (float)i, 0.4f, 0.1f);
            b.dir = Vec3(0, 0, -1);
            b.reach = 0.6f; b.mass = 60.0f; b.speed = 12.0f;
            w.bw.strike(b);
        }
        w.run(0.5f);
        last = ids[0];
        for (uint32_t id : ids) { w.bw.remove(id); w.bw.remove(id); }
        w.st.build();
        if (round == 1) size = (size_t)w.pw.rigids().bodyCount();
    }
    int bodies = 0;
    for (int i = 0; i < w.pw.rigids().bodyCount(); ++i) bodies += w.body(i).alive;
    check(bodies == bodies0 && w.bw.looseCount() == 0, "no body of theirs is left", bodies - bodies0);
    check(!w.bw.alive(last) && w.bw.save(last).empty(), "the old number means nothing", last);
    std::vector<int> found;
    w.st.query(Vec3(-3, 0, -2), Vec3(24, 3, 2), found);
    check(found.empty(), "nor a shape in the scenery", (double)found.size());
    check((size_t)w.pw.rigids().bodyCount() <= size + 40, "places are used again, bodies ever", w.pw.rigids().bodyCount());
}

int main() {
    testRope();
    testHard();
    testNeighbour();
    testFalls();
    testDoor();
    testWall();
    testBlast();
    testSweep();
    testAdopt();
    testRemove();
    if (g_failed) std::printf("\n%d FAILED\n", g_failed); else std::printf("\nall good (0 failures)\n");
    return g_failed ? 1 : 0;
}
