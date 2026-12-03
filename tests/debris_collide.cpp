// =============================================================================
//  debris_collide.cpp - do flying pieces hit each other?
//
//  Debris used to ignore other debris: a torn-off door flew through the fence
//  it had just knocked down, and two chunks could occupy one point. The pair
//  solve is what stops that. Breaking other barriers is a different module.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\debris_collide.cpp
//        src\damage\Debris.cpp /Fobuild\tobj\ /Fe:build\debris_collide.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include "../src/damage/Debris.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-48s got %.4f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-48s %.4f\n", what, got);
}

static DebrisPiece chunk(const Vec3& pos, const Vec3& vel, float mass) {
    DebrisPiece p;
    p.pos = pos;
    p.vel = vel;
    p.half = Vec3(0.18f, 0.10f, 0.18f);
    p.mass = mass;
    p.restitution = 0.28f;
    p.friction = 0.40f;
    p.kind = DebrisKind::Chunk;
    return p;
}

int main() {
    // ---------------------------------------------------------- head-on ----
    std::printf("[two chunks meet]\n");
    DebrisSystem sys;
    sys.init(0xDEBu, 32);
    sys.setGround(-10.0f);          // far below, so the ground is not the bounce
    sys.setGravity(0.0f);

    const int a = sys.spawn(chunk(Vec3(-0.80f, 1.0f, 0.0f), Vec3( 6.0f, 0, 0), 12.0f));
    const int b = sys.spawn(chunk(Vec3( 0.80f, 1.0f, 0.0f), Vec3(-6.0f, 0, 0), 12.0f));
    check(a >= 0 && b >= 0, "both pieces spawned", (double)sys.live());

    int hits = 0;
    for (int i = 0; i < 90; ++i) {
        sys.update(1.0f / 120.0f);
        hits += sys.lastPairHits();
    }
    check(hits >= 1, "they made contact", (double)hits);

    const float vax = sys.piece(a).vel.x;
    const float vbx = sys.piece(b).vel.x;
    check(vax < 1.0f, "the left one is no longer flying right", vax);
    check(vbx > -1.0f, "the right one is no longer flying left", vbx);

    const float gap = length(sys.piece(a).pos - sys.piece(b).pos);
    const float minGap = length(sys.piece(a).half) + length(sys.piece(b).half) - 0.04f;
    check(gap > minGap, "and they are not inside each other", gap);

    // ----------------------------------------------------- mass ratio ------
    std::printf("[a door hits a shard]\n");
    DebrisSystem mix;
    mix.init(0xD001u, 16);
    mix.setGround(-10.0f);
    mix.setGravity(0.0f);

    DebrisPiece door = chunk(Vec3(-1.0f, 1.0f, 0.0f), Vec3(8.0f, 0, 0), 26.0f);
    door.kind = DebrisKind::Panel;
    door.half = Vec3(0.08f, 0.42f, 0.55f);
    DebrisPiece shard = chunk(Vec3(0.4f, 1.0f, 0.0f), Vec3(), 0.04f);
    shard.kind = DebrisKind::Shard;
    shard.half = Vec3(0.02f, 0.003f, 0.02f);
    const int di = mix.spawn(door);
    const int si = mix.spawn(shard);
    const float doorIn = mix.piece(di).vel.x;
    int mixHits = 0;
    for (int i = 0; i < 80; ++i) {
        mix.update(1.0f / 120.0f);
        mixHits += mix.lastPairHits();
    }
    check(mixHits >= 1, "they met", (double)mixHits);
    check(mix.piece(di).vel.x > doorIn * 0.70f, "the door barely noticed",
          mix.piece(di).vel.x);
    check(mix.piece(si).vel.x > 2.0f, "the shard was thrown", mix.piece(si).vel.x);

    // ----------------------------------------------------- wake sleeper ----
    std::printf("[a flying chunk wakes a sleeper]\n");
    DebrisSystem bed;
    bed.init(0x51EEu, 16);
    bed.setGround(-10.0f);
    bed.setGravity(0.0f);

    const int sleep = bed.spawn(chunk(Vec3(0.0f, 1.0f, 0.0f), Vec3(), 10.0f));
    bed.piece(sleep).resting = true;
    const int fly = bed.spawn(chunk(Vec3(-1.1f, 1.0f, 0.0f), Vec3(9.0f, 0, 0), 10.0f));
    (void)fly;
    for (int i = 0; i < 80; ++i) bed.update(1.0f / 120.0f);
    check(!bed.piece(sleep).resting, "the sleeper got up",
          bed.piece(sleep).resting ? 0.0 : 1.0);
    check(length(bed.piece(sleep).vel) > 0.4f, "and it is moving",
          length(bed.piece(sleep).vel));

    // ----------------------------------------------------- no NaNs ---------
    bool finite = true;
    for (int i = 0; i < sys.count(); ++i) {
        const Vec3& v = sys.piece(i).vel;
        finite = finite && std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
    }
    check(finite, "velocities stay numbers", finite ? 1.0 : 0.0);

    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
