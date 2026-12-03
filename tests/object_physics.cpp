// =============================================================================
//  object_physics.cpp - do crates actually move when something hits them?
//
//  A crate used to be scenery: the crowd walked around it, the car bounced
//  off it like a wall, a round left a mark on nothing. LooseWorld is the
//  missing half - same rigid box the debris solver already has, but it
//  starts as a world solid and takes an impulse from a body, a bumper or
//  a round.
//
//  Everything measured here is a number. Nothing opens D3D.
//
//  Build (from the repo root, inside a VS x64 developer prompt):
//      cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /c tests\object_physics.cpp
//         /Fobuild\tobj\object_physics.obj
//      cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /c src\game\Objects.cpp
//         /Fobuild\tobj\Objects_mod.obj
//      cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /c src\damage\Debris.cpp
//         /Fobuild\tobj\Debris_obj.obj
//      cl /nologo build\tobj\object_physics.obj build\tobj\Objects_mod.obj
//         build\tobj\Debris_obj.obj /Fe:build\object_physics.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include "../src/game/Objects.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-54s got %.4f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-54s %.4f\n", what, got);
}

static bool finite3(const Vec3& v) {
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

// Water::buoyancyAccel minus the gravity Debris already applies: a crate
// in the drink gets a net lift, not a second 9.81 down.
static Vec3 testLift(void*, const Vec3&, const Vec3&, float, const Vec3&) {
    return Vec3(0.0f, 14.0f, 0.0f);
}

static int g_splashes = 0;
static void testSplash(void*, const Vec3&, float energy) {
    if (energy > 0.05f) ++g_splashes;
}
static Vec3 testWetBelow(void*, const Vec3& pos, const Vec3&, float, const Vec3&) {
    return pos.y < 0.50f ? Vec3(0.0f, 14.0f, 0.0f) : Vec3();
}

int main() {
    // ---------------------------------------------------- looks movable ----
    std::printf("[what counts as a crate]\n");
    check(looksMovable(Vec3(0.38f, 0.38f, 0.38f)), "a crate is movable", 1.0);
    check(looksMovable(Vec3(1.15f, 0.26f, 0.28f)), "a park bench is movable", 1.0);
    check(!looksMovable(Vec3(1.50f, 0.15f, 1.50f)), "a roof is not", 0.0);
    check(!looksMovable(Vec3(0.07f, 0.80f, 0.07f)), "a fence post is not", 0.0);
    check(!looksMovable(Vec3(4.00f, 6.00f, 4.00f)), "a brownstone is not", 0.0);

    // ---------------------------------------------------- walk shove -------
    std::printf("[a body walks into a crate]\n");
    DebrisSystem debris;
    debris.init(0x0B1EC7u, 32);
    debris.setGround(0.0f);
    std::vector<Obstacle> obstacles(2);
    std::vector<SolidBox> carBlocks(2);
    const Vec3 crateC(1.0f, 0.40f, 0.0f);
    const Vec3 crateH(0.40f, 0.40f, 0.40f);
    obstacles[1] = Obstacle{ crateC, crateH };
    carBlocks[1] = SolidBox{ crateC, crateH };

    LooseWorld loose;
    loose.init(&debris, LooseLinks{ &obstacles, &carBlocks });
    const int id = loose.add(1, crateC, crateH, Vec3(0.6f, 0.4f, 0.2f), 24.0f);
    check(id >= 0, "the crate spawned", (double)id);
    check(loose.ownsProp(1), "and it owns that prop", 1.0);
    check(loose.pieceOf(0) && loose.pieceOf(0)->resting, "it starts asleep", 1.0);

    // A 78 kg body walking at 1.6 m/s into the +X face.
    const float yield = loose.shoveBody(Vec3(0.35f, 0.0f, 0.0f), 0.32f,
                                        Vec3(1.6f, 0, 0), 78.0f);
    check(yield > 0.50f && yield < 0.95f, "a crate yields to a walker", yield);
    const DebrisPiece* p = loose.pieceOf(0);
    check(p && !p->resting, "the shove woke it", p && p->resting ? 0.0 : 1.0);
    check(p && p->vel.x > 0.20f, "and it is moving the way it was pushed",
          p ? p->vel.x : 0.0);
    check(p && p->pos.x > crateC.x - 0.01f, "it slid forward this frame",
          p ? p->pos.x : 0.0);

    for (int i = 0; i < 90; ++i) {
        loose.buryCarSolids();
        debris.update(1.0f / 60.0f);
        loose.sync();
    }
    p = loose.pieceOf(0);
    check(p && finite3(p->pos) && finite3(p->vel), "it stayed a number",
          p && finite3(p->pos) ? 1.0 : 0.0);
    check(p && p->pos.x > crateC.x + 0.05f, "and it ended further along +X",
          p ? p->pos.x : 0.0);

    // ---------------------------------------------------- car hit ----------
    std::printf("[a car hits a crate]\n");
    DebrisSystem road;
    road.init(0xCA12u, 16);
    road.setGround(0.0f);
    std::vector<Obstacle> ro(1);
    std::vector<SolidBox> rc(1);
    const Vec3 binC(0.0f, 0.50f, 4.0f);
    const Vec3 binH(0.32f, 0.50f, 0.32f);
    ro[0] = Obstacle{ binC, binH };
    rc[0] = SolidBox{ binC, binH };
    LooseWorld bins;
    bins.init(&road, LooseLinks{ &ro, &rc });
    bins.add(0, binC, binH, Vec3(0.3f, 0.35f, 0.3f), 40.0f);

    // 1350 kg at ~12 m/s, effective mass ~ the car. ~97 kJ if it were a wall;
    // use the chassis's own 0.5*meff*vn^2 with meff = 1200.
    const float meff = 1200.0f;
    const float vn = 12.0f;
    const float energy = 0.5f * meff * vn * vn;
    const float eaten = bins.barrierHit(0, binC + Vec3(0, 0.4f, -0.32f),
                                        Vec3(0, 0, -1), Vec3(0, 0, 1),
                                        energy, meff);
    check(eaten >= 0.0f, "the crate gave way", eaten);
    check(eaten < energy * 0.20f, "and the car kept most of its energy",
          eaten / energy);
    const DebrisPiece* bin = bins.pieceOf(0);
    check(bin && bin->vel.z > 4.0f, "the bin was thrown forward",
          bin ? bin->vel.z : 0.0);
    check(rc[0].half.x <= 0.0f, "the solid left the car list this step",
          rc[0].half.x);

    // A heavy dumpster eats more.
    DebrisSystem heavySys;
    heavySys.init(0x7EA7u, 8);
    heavySys.setGround(0.0f);
    std::vector<Obstacle> ho(1);
    std::vector<SolidBox> hc(1);
    ho[0] = Obstacle{ binC, binH };
    hc[0] = SolidBox{ binC, binH };
    LooseWorld dump;
    dump.init(&heavySys, LooseLinks{ &ho, &hc });
    dump.add(0, binC, binH, Vec3(0.2f, 0.2f, 0.2f), 240.0f);
    const float eatenHeavy = dump.barrierHit(0, binC, Vec3(0, 0, -1),
                                             Vec3(0, 0, 1), energy, meff);
    check(eatenHeavy > eaten * 1.8f, "a heavier bin costs the car more",
          eatenHeavy / std::max(eaten, 1.0f));

    // ---------------------------------------------------- bullet -----------
    std::printf("[a round hits a barrel]\n");
    check(bins.hitPoint(binC + Vec3(0, 0.2f, 0), Vec3(1, 0, 0), 800.0f),
          "the round found it", 1.0);
    check(bin && bin->vel.x > 0.5f, "and pushed it along the shot",
          bin ? bin->vel.x : 0.0);

    // ---------------------------------------------------- fist -------------
    std::printf("[a punch lands on a crate]\n");
    DebrisSystem yard;
    yard.init(0xF157u, 8);
    yard.setGround(0.0f);
    std::vector<Obstacle> yo(1);
    std::vector<SolidBox> yc(1);
    const Vec3 boxC(0, 0.35f, 0);
    const Vec3 boxH(0.35f, 0.35f, 0.35f);
    yo[0] = Obstacle{ boxC, boxH };
    yc[0] = SolidBox{ boxC, boxH };
    LooseWorld boxes;
    boxes.init(&yard, LooseLinks{ &yo, &yc });
    boxes.add(0, boxC, boxH, Vec3(1, 1, 1), 18.0f);
    check(boxes.hitImpulse(boxC + Vec3(0, 0.3f, 0.35f), Vec3(0, 0, 40.0f)),
          "the fist connected", 1.0);
    const DebrisPiece* box = boxes.pieceOf(0);
    check(box && box->vel.z > 0.8f, "the crate took the blow",
          box ? box->vel.z : 0.0);

    // ---------------------------------------------------- reset ------------
    std::printf("[G puts them back]\n");
    yard.clear();
    boxes.reset();
    const DebrisPiece* back = boxes.pieceOf(0);
    check(back && length(back->pos - boxC) < 0.05f, "reset returns the crate",
          back ? length(back->pos - boxC) : 99.0);
    check(back && back->resting, "and it is asleep again",
          back && back->resting ? 1.0 : 0.0);
    check(yo[0].half.x > 0.2f, "the crowd can walk into it again",
          yo[0].half.x);

    // ---------------------------------------------------- stack ------------
    std::printf("[two crates sit, they do not hover]\n");
    DebrisSystem pile;
    pile.init(0x57ACu, 8);
    pile.setGround(-10.0f);
    pile.setGravity(0.0f);
    DebrisPiece a, b;
    a.pos = Vec3(0, 0, 0);
    a.half = Vec3(0.30f, 0.20f, 0.30f);
    a.mass = 20.0f;
    a.restitution = 0.10f;
    b.pos = Vec3(0.0f, 0.28f, 0.0f);   // 8 cm of overlap if they were spheres
    b.half = Vec3(0.30f, 0.20f, 0.30f);
    b.mass = 20.0f;
    b.vel = Vec3(0, -0.4f, 0);
    b.restitution = 0.10f;
    const int ia = pile.spawn(a);
    const int ib = pile.spawn(b);
    for (int i = 0; i < 80; ++i) pile.update(1.0f / 120.0f);
    const float gap = pile.piece(ib).pos.y - pile.piece(ia).pos.y;
    const float want = a.half.y + b.half.y;
    check(gap > want - 0.06f, "they separated to their real height", gap);
    check(gap < want + 0.12f, "and not to a pair of bounding spheres", gap);
    check(finite3(pile.piece(ia).vel) && finite3(pile.piece(ib).vel),
          "stack velocities stay numbers", 1.0);
    (void)ia; (void)ib;

    // ---------------------------------------------------- fork -------------
    std::printf("[the car asks the crate before the fence]\n");
    struct Dummy : IBarrier {
        int hits = 0;
        float barrierHit(int, const Vec3&, const Vec3&, const Vec3&,
                         float, float) override {
            ++hits;
            return -1.0f;
        }
    } fence;
    BarrierFork fork;
    fork.first = &bins;
    fork.second = &fence;
    // prop 0 is already flying from the earlier hit - ask for a missing one
    const float miss = fork.barrierHit(7, Vec3(), Vec3(0, 1, 0), Vec3(0, 0, 1),
                                       1000.0f, 1200.0f);
    check(miss < 0.0f, "a missing crate falls through to the fence", miss);
    check(fence.hits == 1, "and the fence was asked", (double)fence.hits);

    // ---------------------------------------------------- wreckage ---------
    std::printf("[sleeping wreckage is a wall]\n");
    DebrisSystem wreck;
    wreck.init(0xD002u, 16);
    wreck.setGround(0.0f);
    std::vector<Obstacle> wo(3);
    std::vector<SolidBox> wc(3);
    LooseWorld wreckage;
    wreckage.init(&wreck, LooseLinks{ &wo, &wc });
    wreckage.setWreckage(1, 2);

    DebrisPiece door;
    door.pos = Vec3(2.0f, 0.08f, 0.0f);
    door.half = Vec3(0.90f, 0.08f, 0.45f);
    door.mass = 18.0f;
    door.kind = DebrisKind::Panel;
    door.life = 0.0f;
    const int di = wreck.spawn(door);
    check(di >= 0, "a door entered the pool", (double)di);
    wreck.piece(di).resting = true;
    wreck.piece(di).vel = Vec3();
    wreck.piece(di).angVel = Vec3();
    wreckage.sync();
    check(wo[1].half.x > 0.40f, "the door occupies a reserved slot", wo[1].half.x);
    check(wo[1].blocksBody(), "and a body walks into it",
          wo[1].blocksBody() ? 1.0 : 0.0);
    check(wc[1].half.x > 0.40f, "and the car can hit it", wc[1].half.x);

    const float doorEaten = wreckage.barrierHit(1, door.pos, Vec3(0, 0, -1),
                                                Vec3(0, 0, 1), 4000.0f, 1200.0f);
    check(doorEaten >= 0.0f, "a bumper throws the wreckage", doorEaten);
    check(wc[1].half.x <= 0.0f, "the slot is empty while it flies", wc[1].half.x);
    check(wreck.piece(di).vel.z > 1.0f, "the door itself is moving",
          wreck.piece(di).vel.z);

    // ---------------------------------------------------- water ------------
    std::printf("[water lifts a crate]\n");
    DebrisSystem sea;
    sea.init(0x5EA1u, 8);
    sea.setGround(-4.0f);
    sea.setGravity(-9.81f);
    sea.setBuoyancyFn(&testLift, nullptr);
    DebrisPiece floater;
    floater.pos = Vec3(0.0f, 0.40f, 0.0f);
    floater.half = Vec3(0.35f, 0.35f, 0.35f);
    floater.mass = 20.0f;
    const int ci = sea.spawn(floater);
    for (int i = 0; i < 45; ++i) sea.update(1.0f / 60.0f);
    check(sea.piece(ci).pos.y > floater.pos.y + 0.15f, "Archimedes raises it",
          sea.piece(ci).pos.y);
    sea.piece(ci).resting = true;
    sea.piece(ci).vel = Vec3();
    sea.piece(ci).angVel = Vec3();
    sea.update(1.0f / 60.0f);
    check(!sea.piece(ci).resting, "water wakes a sleeping crate",
          sea.piece(ci).resting ? 0.0 : 1.0);

    // ---------------------------------------------------- parking tap ------
    std::printf("[a parking tap still moves a crate]\n");
    DebrisSystem kerb;
    kerb.init(0x7A11u, 8);
    kerb.setGround(0.0f);
    std::vector<Obstacle> ko(1);
    std::vector<SolidBox> kc(1);
    const Vec3 tapC(0.0f, 0.40f, 0.0f);
    const Vec3 tapH(0.35f, 0.40f, 0.35f);
    ko[0] = Obstacle{ tapC, tapH };
    kc[0] = SolidBox{ tapC, tapH };
    LooseWorld kerbside;
    kerbside.init(&kerb, LooseLinks{ &ko, &kc });
    kerbside.add(0, tapC, tapH, Vec3(1, 1, 1), 22.0f);
    check(kerbside.isMovableSlot(0), "the slot is a crate", 1.0);
    check(!kerbside.isMovableSlot(4), "an empty slot is not", 0.0);
    check(std::fabs(kerbside.slotMass(0) - 22.0f) < 0.05f, "and it reports its mass",
          kerbside.slotMass(0));
    const float tap = kerbside.barrierHit(0, tapC, Vec3(0, 0, -1),
                                          Vec3(0, 0, 1), 6.0f, 1200.0f);
    check(tap >= 0.0f, "six joules is enough", tap);
    const DebrisPiece* tapped = kerbside.pieceOf(0);
    check(tapped && !tapped->resting, "the crate woke",
          tapped && tapped->resting ? 0.0 : 1.0);
    check(tapped && lengthXZ(tapped->vel) > 0.04f, "and it crept along",
          tapped ? lengthXZ(tapped->vel) : 0.0);

    // ---------------------------------------------------- splash -----------
    std::printf("[a crate entering water splashes]\n");
    DebrisSystem drink;
    drink.init(0x5A51u, 8);
    drink.setGround(-4.0f);
    drink.setGravity(-9.81f);
    drink.setBuoyancyFn(&testWetBelow, nullptr);
    drink.setSplashFn(&testSplash, nullptr);
    DebrisPiece drop;
    drop.pos = Vec3(0.0f, 2.20f, 0.0f);
    drop.vel = Vec3(0.0f, -3.0f, 0.0f);
    drop.half = Vec3(0.35f, 0.35f, 0.35f);
    drop.mass = 20.0f;
    drink.spawn(drop);
    g_splashes = 0;
    for (int i = 0; i < 50; ++i) drink.update(1.0f / 60.0f);
    check(g_splashes >= 1, "it splashed once on the way in", (double)g_splashes);
    check(g_splashes <= 3, "and not every submerged frame", (double)g_splashes);

    // ---------------------------------------------------- car hull ---------
    std::printf("[a crate hits a car, not the air]\n");
    DebrisSystem bay;
    bay.init(0xCA2u, 8);
    bay.setGround(0.0f);
    MovingHull car;
    car.center = Vec3(2.0f, 0.55f, 0.0f);
    car.half = Vec3(0.90f, 0.55f, 2.10f);
    car.mass = 1350.0f;
    bay.setHulls(&car, 1);
    DebrisPiece toss;
    toss.pos = Vec3(0.4f, 0.40f, 0.0f);
    toss.vel = Vec3(8.0f, 0.0f, 0.0f);
    toss.half = Vec3(0.30f, 0.30f, 0.30f);
    toss.mass = 18.0f;
    const int ti = bay.spawn(toss);
    float peakJx = 0.0f, peakE = 0.0f;
    for (int i = 0; i < 40; ++i) {
        bay.update(1.0f / 120.0f);
        peakJx = std::max(peakJx, bay.hullImpulse(0).x);
        peakE = std::max(peakE, bay.hullEnergy(0));
    }
    check(bay.piece(ti).pos.x < car.center.x - 0.40f, "it stopped short of the cabin",
          bay.piece(ti).pos.x);
    check(bay.piece(ti).vel.x < 4.0f, "and lost the closing speed",
          bay.piece(ti).vel.x);
    check(peakJx > 2.0f, "the hull took the equal and opposite", peakJx);
    check(peakE > 8.0f, "and recorded the joules", peakE);

    // ---------------------------------------------------- moving hull ------
    std::printf("[a crate on a moving bonnet is carried]\n");
    DebrisSystem deck;
    deck.init(0xDEC1u, 8);
    deck.setGround(-8.0f);
    MovingHull plat;
    plat.center = Vec3(0.0f, 0.25f, 0.0f);
    plat.half = Vec3(6.00f, 0.25f, 1.60f);
    plat.vel = Vec3(5.0f, 0.0f, 0.0f);
    plat.mass = 1400.0f;
    deck.setHulls(&plat, 1);
    DebrisPiece rider;
    rider.pos = Vec3(0.0f, 0.68f, 0.0f);
    rider.half = Vec3(0.28f, 0.22f, 0.28f);
    rider.mass = 16.0f;
    rider.friction = 0.80f;
    rider.restitution = 0.05f;
    const int ri = deck.spawn(rider);
    deck.piece(ri).resting = true;
    deck.piece(ri).vel = Vec3();
    deck.piece(ri).angVel = Vec3();
    deck.update(1.0f / 60.0f);
    check(!deck.piece(ri).resting, "the moving hull woke it",
          deck.piece(ri).resting ? 0.0 : 1.0);
    for (int i = 0; i < 70; ++i) {
        plat.center.x += plat.vel.x * (1.0f / 60.0f);
        deck.setHulls(&plat, 1);
        deck.update(1.0f / 60.0f);
    }
    check(deck.piece(ri).vel.x > 3.4f, "its speed tracked the hull",
          deck.piece(ri).vel.x);
    check(std::fabs(deck.piece(ri).pos.x - plat.center.x) < 2.50f,
          "and it stayed on the deck",
          std::fabs(deck.piece(ri).pos.x - plat.center.x));

    // ---------------------------------------------------- oriented hull ----
    std::printf("[a hull is the car, not the AABB around it]\n");
    DebrisSystem alley;
    alley.init(0x0BB0u, 8);
    alley.setGround(0.0f);
    MovingHull taxi;
    taxi.center = Vec3(0.0f, 0.55f, 0.0f);
    taxi.half = Vec3(0.18f, 0.55f, 1.80f);   // thin in X, long in Z
    taxi.rot = Quat::rotY(0.5f * PI); // now thin in Z
    taxi.mass = 1350.0f;
    alley.setHulls(&taxi, 1);
    DebrisPiece shot;
    shot.pos = Vec3(0.0f, 0.40f, -1.25f);
    shot.vel = Vec3(0.0f, 0.0f, 9.0f);
    shot.half = Vec3(0.22f, 0.22f, 0.22f);
    shot.mass = 14.0f;
    const int si = alley.spawn(shot);
    for (int i = 0; i < 50; ++i) alley.update(1.0f / 120.0f);
    check(alley.piece(si).pos.z > -0.90f, "it reached the real face",
          alley.piece(si).pos.z);
    check(alley.piece(si).pos.z < 0.15f, "and did not tunnel through",
          alley.piece(si).pos.z);

    // ---------------------------------------------------- stand / wind -----
    std::printf("[you can stand on a crate]\n");
    DebrisSystem lid;
    lid.init(0x11D0u, 8);
    lid.setGround(0.0f);
    std::vector<Obstacle> lo(1);
    std::vector<SolidBox> lc(1);
    const Vec3 lidC(0.0f, 0.40f, 0.0f);
    const Vec3 lidH(0.40f, 0.40f, 0.40f);
    lo[0] = Obstacle{ lidC, lidH };
    lc[0] = SolidBox{ lidC, lidH };
    LooseWorld lids;
    lids.init(&lid, LooseLinks{ &lo, &lc });
    lids.add(0, lidC, lidH, Vec3(1, 1, 1), 22.0f);
    LooseWorld::Support stand;
    check(lids.supportAt(Vec3(0.0f, 0.80f, 0.0f), 0.30f, stand) && stand.ok,
          "feet on the lid find it", stand.ok ? stand.y : 0.0);
    check(stand.ok && std::fabs(stand.y - 0.80f) < 0.03f, "the ground is the lid",
          stand.y);
    check(!lids.supportAt(Vec3(0.0f, 0.00f, 0.0f), 0.30f, stand) || !stand.ok,
          "walking into the side is not standing", stand.ok ? 1.0 : 0.0);
    const float onTop = lids.shoveBody(Vec3(0.0f, 0.80f, 0.0f), 0.30f,
                                       Vec3(0.4f, 0, 0), 78.0f);
    check(onTop < 0.02f, "standing on it is not a shove", onTop);

    std::printf("[a storm moves a light crate]\n");
    DebrisSystem gale;
    gale.init(0x6A1Eu, 8);
    gale.setGround(0.0f);
    gale.setWind(Vec3(22.0f, 0.0f, 0.0f));
    DebrisPiece cone;
    cone.pos = Vec3(0.0f, 0.22f, 0.0f);
    cone.half = Vec3(0.18f, 0.22f, 0.18f);
    cone.mass = 5.0f;
    cone.friction = 0.55f;
    const int gi = gale.spawn(cone);
    gale.piece(gi).resting = true;
    gale.piece(gi).vel = Vec3();
    gale.update(1.0f / 60.0f);
    check(!gale.piece(gi).resting, "the gale woke it",
          gale.piece(gi).resting ? 0.0 : 1.0);
    for (int i = 0; i < 40; ++i) gale.update(1.0f / 60.0f);
    check(gale.piece(gi).pos.x > 0.12f, "and it slid downwind",
          gale.piece(gi).pos.x);

    gale.setWind(Vec3(2.0f, 0.0f, 0.0f));
    DebrisPiece heavy;
    heavy.pos = Vec3(4.0f, 0.50f, 0.0f);
    heavy.half = Vec3(0.35f, 0.50f, 0.35f);
    heavy.mass = 180.0f;
    heavy.friction = 0.64f;
    const int hi = gale.spawn(heavy);
    gale.piece(hi).resting = true;
    gale.piece(hi).vel = Vec3();
    gale.update(1.0f / 60.0f);
    check(gale.piece(hi).resting, "a breeze leaves the dumpster",
          gale.piece(hi).resting ? 1.0 : 0.0);

    // ---------------------------------------------------- crate into body --
    std::printf("[a sliding crate hits a body]\n");
    DebrisSystem ram;
    ram.init(0x2B0D0u, 8);
    ram.setGround(0.0f);
    std::vector<Obstacle> ro2(1);
    std::vector<SolidBox> rc2(1);
    const Vec3 ramC(0.0f, 0.40f, 0.0f);
    const Vec3 ramH(0.40f, 0.40f, 0.40f);
    ro2[0] = Obstacle{ ramC, ramH };
    rc2[0] = SolidBox{ ramC, ramH };
    LooseWorld rams;
    rams.init(&ram, LooseLinks{ &ro2, &rc2 });
    rams.add(0, ramC, ramH, Vec3(1, 1, 1), 24.0f);
    DebrisPiece* rp = rams.pieceOf(0);
    rp->resting = false;
    rp->vel = Vec3(3.2f, 0.0f, 0.0f);
    rams.sync();
    const float before = rp->vel.x;
    const float hitY = rams.shoveBody(Vec3(0.72f, 0.0f, 0.0f), 0.32f,
                                      Vec3(), 78.0f);
    check(hitY > 0.20f, "the crate gave way to the body", hitY);
    check(rams.lastShoveOnBody().x > 0.25f, "and the body took the shove",
          rams.lastShoveOnBody().x);
    check(rp->vel.x < before, "the crate lost closing speed",
          rp->vel.x);

    std::printf("[standing on a crate loads it]\n");
    DebrisPiece* lp = lids.pieceOf(0);
    const float lidX = lp->pos.x;
    for (int i = 0; i < 24; ++i) {
        lids.load(0, Vec3(0.0f, 0.80f, 0.0f), 78.0f, Vec3(1.8f, 0, 0),
                  1.0f / 60.0f, 0.0f);
        lids.buryCarSolids();
        lid.update(1.0f / 60.0f);
        lids.sync();
    }
    lp = lids.pieceOf(0);
    check(lp && !lp->resting, "the walk woke the crate",
          lp && lp->resting ? 0.0 : 1.0);
    check(lp && lp->pos.x > lidX + 0.02f, "and the feet dragged it",
          lp ? lp->pos.x - lidX : 0.0);
    lids.load(0, Vec3(0.0f, 0.80f, 0.0f), 78.0f, Vec3(), 1.0f / 60.0f, 4.5f);
    check(lp && lp->vel.y < -0.4f, "a landing drives it down",
          lp ? lp->vel.y : 0.0);

    std::printf("[a bumper throw is not a second hull hit]\n");
    DebrisSystem once;
    once.init(0x0A11u, 8);
    once.setGround(0.0f);
    MovingHull nose;
    nose.center = Vec3(1.10f, 0.55f, 0.0f);
    nose.half = Vec3(0.90f, 0.55f, 2.10f);
    nose.mass = 1350.0f;
    once.setHulls(&nose, 1);
    DebrisPiece fly;
    fly.pos = Vec3(0.20f, 0.40f, 0.0f);
    fly.vel = Vec3(6.0f, 0.0f, 0.0f);
    fly.half = Vec3(0.30f, 0.30f, 0.30f);
    fly.mass = 20.0f;
    const int fi = once.spawn(fly);
    once.piece(fi).skipHull = true;
    const float v0 = once.piece(fi).vel.x;
    once.update(1.0f / 120.0f);
    check(once.piece(fi).vel.x > v0 * 0.70f, "the first step left the throw alone",
          once.piece(fi).vel.x);
    check(!once.piece(fi).skipHull, "and the flag is spent",
          once.piece(fi).skipHull ? 1.0 : 0.0);

    std::printf("[a lid is under the crate even from the asphalt]\n");
    DebrisSystem pad;
    pad.init(0x1A11u, 8);
    pad.setGround(0.0f);
    std::vector<Obstacle> po(1);
    std::vector<SolidBox> pc(1);
    const Vec3 padC(0.0f, 0.40f, 0.0f);
    const Vec3 padH(0.40f, 0.40f, 0.40f);
    po[0] = Obstacle{ padC, padH };
    pc[0] = SolidBox{ padC, padH };
    LooseWorld pads;
    pads.init(&pad, LooseLinks{ &po, &pc });
    pads.add(0, padC, padH, Vec3(1, 1, 1), 22.0f);
    LooseWorld::Support fromRoad;
    check(pads.lidAt(0.0f, 0.0f, fromRoad) && fromRoad.ok,
          "xz on the crate finds the lid", fromRoad.y);
    check(fromRoad.ok && std::fabs(fromRoad.y - 0.80f) < 0.03f,
          "and the height is the top", fromRoad.y);
    check(!pads.lidAt(2.0f, 0.0f, fromRoad) || !fromRoad.ok,
          "beside it there is no lid", fromRoad.ok ? 1.0 : 0.0);
    check(!pads.supportAt(Vec3(0.0f, 0.0f, 0.0f), 0.16f, fromRoad) || !fromRoad.ok,
          "but the asphalt is not standing on it", fromRoad.ok ? 1.0 : 0.0);
    LooseWorld::Support hop;
    check(pads.groundAt(Vec3(0.0f, 1.60f, 0.0f), 0.30f, hop) && hop.ok,
          "a hop above the crate still sees the lid", hop.y);
    check(hop.ok && std::fabs(hop.y - 0.80f) < 0.03f, "and that lid is the floor",
          hop.y);
    check(!pads.supportAt(Vec3(0.0f, 1.60f, 0.0f), 0.30f, hop) || !hop.ok,
          "but the body is not standing yet", hop.ok ? 1.0 : 0.0);
    check(!pads.groundAt(Vec3(0.0f, 0.00f, 0.0f), 0.30f, hop) || !hop.ok,
          "walking into the side is not the floor", hop.ok ? 1.0 : 0.0);

    std::printf("[a crate hitting a taxi is felt by that hull]\n");
    DebrisSystem cab;
    cab.init(0xCAB1u, 8);
    cab.setGround(0.0f);
    MovingHull taxi2;
    taxi2.center = Vec3(2.2f, 0.55f, 0.0f);
    taxi2.half = Vec3(0.90f, 0.55f, 2.10f);
    taxi2.mass = 1400.0f;
    cab.setHulls(&taxi2, 1);
    DebrisPiece crate;
    crate.pos = Vec3(0.55f, 0.45f, 0.0f);
    crate.vel = Vec3(9.0f, 0.0f, 0.0f);
    crate.half = Vec3(0.32f, 0.32f, 0.32f);
    crate.mass = 40.0f;
    const int di2 = cab.spawn(crate);
    float taxiJ = 0.0f, taxiE = 0.0f;
    for (int i = 0; i < 50; ++i) {
        cab.update(1.0f / 120.0f);
        taxiJ = std::max(taxiJ, cab.hullImpulse(0).x);
        taxiE = std::max(taxiE, cab.hullEnergy(0));
    }
    check(cab.piece(di2).vel.x < 5.0f, "the crate lost closing speed on the taxi",
          cab.piece(di2).vel.x);
    check(taxiJ > 2.0f, "the taxi hull took the equal and opposite", taxiJ);
    check(taxiE > 8.0f, "and recorded the joules", taxiE);

    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
