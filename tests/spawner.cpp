// =============================================================================
//  spawner.cpp - does a nest actually restock, and does it know when to wait?
//
//  The failures that matter here are all counts: a cap that leaks, a cooldown
//  that does not, a wave that never ends, a pigeon that pops under the camera,
//  a census that is ignored so the square fills twice.
//
//  Build (from the repo root, inside a VS x64 developer prompt).
//  The two Spawner.cpp names collide on a case-insensitive /Fo, so the
//  objects are named explicitly:
//      cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /c tests\spawner.cpp ^
//         /Fobuild\tobj\spawner_test.obj
//      cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /c src\game\Spawner.cpp ^
//         /Fobuild\tobj\Spawner_mod.obj
//      cl /nologo build\tobj\spawner_test.obj build\tobj\Spawner_mod.obj ^
//         /Fe:build\spawner.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include "../src/game/Spawner.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-52s got %.4f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-52s %.4f\n", what, got);
}

static int drain(SpawnWorld& w) {
    int n = 0;
    SpawnEvent e;
    while (w.consume(e)) ++n;
    return n;
}

static SpawnSpec nest(int kind, int maxLive, float cool = 0.25f) {
    SpawnSpec s;
    s.pos = Vec3(20, 0, 0);     // well away from a viewer at the origin
    s.radius = 2.0f;
    s.kind = kind;
    s.maxLive = maxLive;
    s.burst = 1;
    s.cooldown = cool;
    s.minView = 4.0f;
    s.maxView = 80.0f;
    s.behind = 0.0f;            // tests aim the camera themselves
    s.delay = 0.0f;
    return s;
}

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    const float dt = 1.0f / 60.0f;
    const Vec3 eye(0, 1.6f, 0);
    const Vec3 away(-1, 0, 0);  // looking away from +X nest

    // -------------------------------------------------------------- cap ----
    std::printf("[cap]\n");
    {
        SpawnWorld w;
        w.init(0x51u);
        const int id = w.add(nest(7, 2, 0.05f));
        w.update(dt, eye, away);
        check(drain(w) == 1, "first pulse emits one", (double)w.live(id));
        check(w.live(id) == 1, "live is the token", (double)w.live(id));
        w.update(0.10f, eye, away);
        check(drain(w) == 1, "second pulse fills the cap", (double)w.live(id));
        check(w.live(id) == 2, "cap holds two", (double)w.live(id));
        w.update(1.0f, eye, away);
        check(drain(w) == 0, "a full nest is quiet", (double)w.pending());
        w.release(id, 1);
        check(w.live(id) == 1, "release opens a slot", (double)w.live(id));
        w.update(0.10f, eye, away);
        check(drain(w) == 1, "and it restocks", (double)w.live(id));
        check(w.live(id) == 2, "back at the cap", (double)w.live(id));
    }

    // ---------------------------------------------------------- cooldown ---
    std::printf("[cooldown]\n");
    {
        SpawnWorld w;
        w.init(0x52u);
        w.add(nest(1, 8, 0.40f));
        w.update(dt, eye, away);
        check(drain(w) == 1, "pulse", 1.0);
        w.update(0.20f, eye, away);
        check(drain(w) == 0, "still cooling", (double)w.coolLeft(0));
        w.update(0.25f, eye, away);
        check(drain(w) == 1, "fires after the wait", (double)w.emitted(0));
    }

    // ------------------------------------------------------------- burst ---
    std::printf("[burst]\n");
    {
        SpawnWorld w;
        w.init(0x53u);
        SpawnSpec s = nest(3, 5, 1.0f);
        s.burst = 3;
        w.add(s);
        w.update(dt, eye, away);
        check(drain(w) == 3, "one pulse, three bodies", (double)w.live(0));
        check(w.live(0) == 3, "tokens match the burst", (double)w.live(0));
    }

    // ------------------------------------------------------------- quota ---
    std::printf("[wave quota]\n");
    {
        SpawnWorld w;
        w.init(0x54u);
        SpawnSpec s = nest(2, 8, 0.05f);
        s.quota = 3;
        w.add(s);
        int total = 0;
        for (int i = 0; i < 40; ++i) {
            w.update(0.10f, eye, away);
            total += drain(w);
        }
        check(total == 3, "quota is a hard stop", (double)total);
        check(w.exhausted(0), "the nest is spent", w.exhausted(0) ? 1.0 : 0.0);
        w.release(0, 3);
        w.update(0.20f, eye, away);
        check(drain(w) == 0, "spent does not refill", (double)w.emitted(0));
    }

    // ---------------------------------------------------------- min view ---
    std::printf("[does not pop under the camera]\n");
    {
        SpawnWorld w;
        w.init(0x55u);
        SpawnSpec s = nest(4, 4, 0.05f);
        s.pos = Vec3(1, 0, 0);     // two metres from the eye
        s.minView = 8.0f;
        w.add(s);
        w.update(dt, eye, away);
        check(drain(w) == 0, "too close is silent", (double)w.live(0));
    }

    // ---------------------------------------------------------- max view ---
    std::printf("[does not restock the horizon]\n");
    {
        SpawnWorld w;
        w.init(0x56u);
        SpawnSpec s = nest(4, 4, 0.05f);
        s.pos = Vec3(200, 0, 0);
        s.maxView = 40.0f;
        w.add(s);
        w.update(dt, eye, away);
        check(drain(w) == 0, "too far is silent", (double)w.live(0));
    }

    // ------------------------------------------------------------- look ----
    std::printf("[will not restock in your face]\n");
    {
        SpawnWorld w;
        w.init(0x57u);
        SpawnSpec s = nest(5, 4, 0.05f);
        s.pos = Vec3(12, 0, 0);
        s.behind = 0.40f;          // 0.4 * 80 = 32 m: 12 m is "close and in front"
        s.maxView = 80.0f;
        w.add(s);
        w.update(dt, eye, Vec3(1, 0, 0));   // looking at the nest
        check(drain(w) == 0, "staring at it waits", (double)w.live(0));
        w.update(dt, eye, away);
        check(drain(w) == 1, "looking away restocks", (double)w.live(0));
    }

    // ----------------------------------------------------------- census ----
    std::printf("[census is the source of truth]\n");
    {
        SpawnWorld w;
        w.init(0x58u);
        w.add(nest(6, 2, 0.05f));
        w.update(dt, eye, away);
        check(drain(w) == 1, "born", (double)w.live(0));
        w.setLive(0, 2);           // two animals already stand there
        w.update(1.0f, eye, away);
        check(drain(w) == 0, "census at the cap blocks", (double)w.live(0));
        w.setLive(0, 0);           // they left
        w.update(0.10f, eye, away);
        check(drain(w) == 1, "an empty census restocks", (double)w.live(0));
    }

    // ---------------------------------------------------------- scatter ----
    std::printf("[scatter stays in the disk]\n");
    {
        SpawnWorld w;
        w.init(0x59u);
        SpawnSpec s = nest(8, 16, 0.01f);
        s.pos = Vec3(30, 0, 5);
        s.radius = 3.0f;
        s.burst = 8;
        w.add(s);
        w.update(dt, eye, away);
        SpawnEvent e;
        int n = 0;
        float maxR = 0.0f;
        bool inDisk = true;
        while (w.consume(e)) {
            ++n;
            const float r = lengthXZ(e.pos - s.pos);
            maxR = std::max(maxR, r);
            if (r > s.radius + 1.0e-3f) inDisk = false;
            if (e.kind != 8 || e.point != 0) inDisk = false;
        }
        check(n == 8, "burst delivered", (double)n);
        check(inDisk, "every body is inside the radius", maxR);
        check(maxR > 0.2f, "they are not stacked on the centre", maxR);
    }

    // --------------------------------------------------------- disable ----
    std::printf("[disable]\n");
    {
        SpawnWorld w;
        w.init(0x5Au);
        const int id = w.add(nest(1, 4, 0.05f));
        w.setEnabled(id, false);
        w.update(dt, eye, away);
        check(drain(w) == 0, "a closed nest is quiet", (double)w.live(id));
        w.setEnabled(id, true);
        w.update(dt, eye, away);
        check(drain(w) == 1, "opening it restocks", (double)w.live(id));
    }

    // ------------------------------------------------------- two nests ----
    std::printf("[nests do not share a budget]\n");
    {
        SpawnWorld w;
        w.init(0x5Bu);
        SpawnSpec a = nest(1, 1, 0.05f);
        SpawnSpec b = nest(2, 1, 0.05f);
        b.pos = Vec3(20, 0, 12);
        w.add(a);
        w.add(b);
        w.update(dt, eye, away);
        int k1 = 0, k2 = 0;
        SpawnEvent e;
        while (w.consume(e)) {
            if (e.kind == 1) ++k1;
            if (e.kind == 2) ++k2;
        }
        check(k1 == 1 && k2 == 1, "each nest emitted its own", (double)(k1 + k2));
    }

    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
