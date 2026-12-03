// =============================================================================
//  interior.cpp - do rooms and doors behave like a GTA town?
//
//  A shop you can walk into through a wall is furniture. A shop you cannot
//  enter until the door opens, whose stockroom is invisible from the street
//  until both doors are open, and that seals the rain, is an interior.
//
//  Build (from the repo root, inside a VS x64 developer prompt):
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /c tests\interior.cpp ^
//       /Fobuild\tobj\interior_test.obj
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /c src\game\Interior.cpp ^
//       /Fobuild\tobj\Interior_mod.obj
//    cl /nologo build\tobj\interior_test.obj build\tobj\Interior_mod.obj ^
//       /Fe:build\interior.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include "../src/game/Interior.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-52s got %.3f\n", what, got); ++g_fail; }
    else      std::printf("  ok    %-52s %.3f\n", what, got);
}

// Street --door--> shop --door--> stock. A hideout off the street.
// Shop  [0,0,0]..[8,3,6]
// Stock [8,0,1]..[12,3,5]
// Hide  [-6,0,-4]..[-2,2.2,-1]
struct Town {
    InteriorWorld w;
    int shop = -1;
    int stock = -1;
    int hide = -1;
    int shopDoor = -1;
    int stockDoor = -1;
    int hideDoor = -1;
};

static Town makeTown() {
    Town t;
    Room shop;
    shop.kind = RoomKind::Shop;
    shop.minp = Vec3(0.0f, 0.0f, 0.0f);
    shop.maxp = Vec3(8.0f, 3.0f, 6.0f);
    shop.ambient = 0.55f;
    shop.muffle = 0.60f;
    shop.weatherSeal = true;
    shop.spawn = Vec3(4.0f, 0.0f, 3.0f);
    shop.name = "ammu-nation";
    t.shop = t.w.addRoom(shop);

    Room stock;
    stock.kind = RoomKind::Shop;
    stock.minp = Vec3(8.0f, 0.0f, 1.0f);
    stock.maxp = Vec3(12.0f, 3.0f, 5.0f);
    stock.ambient = 0.32f;
    stock.muffle = 0.88f;
    stock.weatherSeal = true;
    stock.spawn = Vec3(10.0f, 0.0f, 3.0f);
    stock.name = "stockroom";
    t.stock = t.w.addRoom(stock);

    Room hide;
    hide.kind = RoomKind::Hideout;
    hide.minp = Vec3(-6.0f, 0.0f, -4.0f);
    hide.maxp = Vec3(-2.0f, 2.2f, -1.0f);
    hide.ambient = 0.38f;
    hide.muffle = 0.80f;
    hide.weatherSeal = true;
    hide.spawn = Vec3(-4.0f, 0.0f, -2.5f);
    hide.name = "safehouse";
    t.hide = t.w.addRoom(hide);

    Portal door;
    door.a = 0;
    door.b = t.shop;
    door.center = Vec3(0.0f, 1.0f, 3.0f);
    door.half = Vec3(0.45f, 1.0f, 0.70f);
    door.autoDoor = false;          // we open this by hand in the tests
    door.locked = true;
    t.shopDoor = t.w.addPortal(door);

    Portal back;
    back.a = t.shop;
    back.b = t.stock;
    back.center = Vec3(8.0f, 1.0f, 3.0f);
    back.half = Vec3(0.45f, 1.0f, 0.70f);
    back.autoDoor = false;
    back.locked = true;
    t.stockDoor = t.w.addPortal(back);

    Portal hideD;
    hideD.a = 0;
    hideD.b = t.hide;
    hideD.center = Vec3(-4.0f, 1.0f, -1.0f);
    hideD.half = Vec3(0.70f, 1.0f, 0.40f);
    hideD.autoDoor = true;
    hideD.locked = false;
    t.hideDoor = t.w.addPortal(hideD);
    return t;
}

static void step(InteriorWorld& w, const Vec3& p, float seconds, float dt = 1.0f / 60.0f) {
    const int n = (int)std::ceil(seconds / dt);
    for (int i = 0; i < n; ++i) w.update(dt, p);
}

// ---------------------------------------------------------------- locate ----
static void testContain() {
    std::printf("\n[contain]\n");
    Town t = makeTown();
    check(t.w.contain(Vec3(-20.0f, 0.0f, 20.0f)) == 0, "the street is unbounded", 0.0);
    check(t.w.contain(Vec3(4.0f, 1.0f, 3.0f)) == t.shop, "a point in the shop AABB",
          (double)t.w.contain(Vec3(4.0f, 1.0f, 3.0f)));
    check(t.w.contain(Vec3(10.0f, 1.0f, 3.0f)) == t.stock, "and one in the stockroom",
          (double)t.w.contain(Vec3(10.0f, 1.0f, 3.0f)));
    check(t.w.current() == 0, "occupancy starts on the street", (double)t.w.current());
    check(!t.w.indoors(), "so you are not indoors", t.w.indoors() ? 1.0 : 0.0);
}

// ---------------------------------------------------------- locked door -----
static void testLockedDoor() {
    std::printf("\n[a locked shop is still the street]\n");
    Town t = makeTown();
    // Standing in the shop's floor, even in the doorway, does not put you
    // inside: the door is locked.
    step(t.w, Vec3(0.1f, 0.0f, 3.0f), 0.5f);
    check(t.w.current() == 0, "locked doorway keeps you outside", (double)t.w.current());
    step(t.w, Vec3(4.0f, 0.0f, 3.0f), 0.5f);
    check(t.w.current() == 0, "walking through the wall does not either",
          (double)t.w.current());
}

// ---------------------------------------------------------- enter shop ------
static void testEnterShop() {
    std::printf("\n[open the door, walk through it]\n");
    Town t = makeTown();
    t.w.setLocked(t.shopDoor, false);
    t.w.setWantOpen(t.shopDoor, true);
    step(t.w, Vec3(-1.5f, 0.0f, 3.0f), 0.8f);
    check(t.w.portal(t.shopDoor).clear(), "the unlocked door opens",
          t.w.portal(t.shopDoor).openness);
    t.w.update(1.0f / 60.0f, Vec3(0.15f, 0.0f, 3.0f));
    check(t.w.current() == t.shop, "and the doorway puts you in the shop",
          (double)t.w.current());
    check(t.w.entered(), "entered pulsed", t.w.entered() ? 1.0 : 0.0);
    check(t.w.sealed(), "the shop seals the weather", t.w.sealed() ? 1.0 : 0.0);
    check(t.w.ambient() < 0.7f, "and dims the fill", t.w.ambient());
    check(t.w.muffle() > 0.4f, "and muffles the street", t.w.muffle());
}

// ---------------------------------------------------------- stockroom -------
static void testStockroom() {
    std::printf("\n[the stockroom is a second door]\n");
    Town t = makeTown();
    t.w.setLocked(t.shopDoor, false);
    t.w.setWantOpen(t.shopDoor, true);
    step(t.w, Vec3(0.15f, 0.0f, 3.0f), 0.8f);
    check(t.w.current() == t.shop, "in the shop first", (double)t.w.current());

    // Walk to the back wall. The stock door is still locked.
    step(t.w, Vec3(8.1f, 0.0f, 3.0f), 0.3f);
    check(t.w.current() == t.shop, "a locked stock door keeps you in the shop",
          (double)t.w.current());

    t.w.setLocked(t.stockDoor, false);
    t.w.setWantOpen(t.stockDoor, true);
    step(t.w, Vec3(7.4f, 0.0f, 3.0f), 0.8f);
    t.w.update(1.0f / 60.0f, Vec3(8.1f, 0.0f, 3.0f));
    check(t.w.current() == t.stock, "then the stockroom accepts you",
          (double)t.w.current());
    check(t.w.entered(), "entered the stockroom", t.w.entered() ? 1.0 : 0.0);
}

// ---------------------------------------------------------- visibility ------
static void testVisibility() {
    std::printf("\n[portal culling]\n");
    Town t = makeTown();
    const Vec3 street(-4.0f, 1.0f, 3.0f);
    const Vec3 shop(4.0f, 1.0f, 3.0f);
    const Vec3 stock(10.0f, 1.0f, 3.0f);

    check(t.w.visible(street, Vec3(-8.0f, 1.0f, 8.0f)),
          "two street points see each other", 1.0);
    check(!t.w.visible(street, shop), "a locked shop is gone from the street",
          t.w.visible(street, shop) ? 1.0 : 0.0);
    check(!t.w.visible(street, stock), "and so is the stockroom",
          t.w.visible(street, stock) ? 1.0 : 0.0);

    t.w.setLocked(t.shopDoor, false);
    t.w.setWantOpen(t.shopDoor, true);
    step(t.w, street, 0.8f);
    check(t.w.visible(street, shop), "an open shop door reveals the floor",
          t.w.visible(street, shop) ? 1.0 : 0.0);
    check(!t.w.visible(street, stock), "but not the stockroom behind a closed door",
          t.w.visible(street, stock) ? 1.0 : 0.0);

    t.w.setLocked(t.stockDoor, false);
    t.w.setWantOpen(t.stockDoor, true);
    step(t.w, shop, 0.8f);
    check(t.w.visible(street, stock), "both doors open: the street sees the back",
          t.w.visible(street, stock) ? 1.0 : 0.0);
    check(!t.w.linked(0, t.stock, 1), "one hop is not enough for the back room",
          t.w.linked(0, t.stock, 1) ? 1.0 : 0.0);
    check(t.w.linked(0, t.stock, 2), "two hops are",
          t.w.linked(0, t.stock, 2) ? 1.0 : 0.0);
}

// ---------------------------------------------------------- auto door -------
static void testAutoDoor() {
    std::printf("\n[auto door]\n");
    Town t = makeTown();
    const Vec3 far(10.0f, 0.0f, 10.0f);
    const Vec3 mat(-4.0f, 0.0f, -0.65f);   // street side of the doorway
    const Vec3 inside(-4.0f, 0.0f, -1.20f); // hide AABB + portal, both

    step(t.w, far, 0.5f);
    check(t.w.portal(t.hideDoor).openness < 0.05f, "far away, the hideout stays shut",
          t.w.portal(t.hideDoor).openness);

    step(t.w, mat, 0.9f);
    check(t.w.portal(t.hideDoor).clear(), "standing on the mat opens it",
          t.w.portal(t.hideDoor).openness);

    t.w.update(1.0f / 60.0f, inside);
    check(t.w.current() == t.hide, "and walking in is the hideout",
          (double)t.w.current());
    check(t.w.sealed(), "a hideout is sealed", t.w.sealed() ? 1.0 : 0.0);

    // Walk out through the same door: the street-side pad of the portal.
    t.w.update(1.0f / 60.0f, mat);
    check(t.w.current() == 0, "walking back out is the street",
          (double)t.w.current());
    check(t.w.exited(), "exited pulsed", t.w.exited() ? 1.0 : 0.0);
}

// ---------------------------------------------------------- snap ------------
static void testSnap() {
    std::printf("\n[snap on teleport]\n");
    Town t = makeTown();
    t.w.setLocked(t.shopDoor, false);
    t.w.setWantOpen(t.shopDoor, true);
    step(t.w, Vec3(0.15f, 0.0f, 3.0f), 0.8f);
    check(t.w.current() == t.shop, "inside before the reset", (double)t.w.current());

    t.w.snap(Vec3(-20.0f, 0.0f, 20.0f));
    check(t.w.current() == 0, "a teleport to the street snaps occupancy",
          (double)t.w.current());
    check(t.w.exited(), "and counts as an exit", t.w.exited() ? 1.0 : 0.0);
}

// ---------------------------------------------------------- nest ------------
static void testNested() {
    std::printf("\n[a closet inside a shop]\n");
    InteriorWorld w;
    Room shop;
    shop.kind = RoomKind::Shop;
    shop.minp = Vec3(0, 0, 0);
    shop.maxp = Vec3(10, 3, 8);
    shop.name = "shop";
    const int shopId = w.addRoom(shop);

    Room closet;
    closet.kind = RoomKind::Shop;
    closet.minp = Vec3(6, 0, 2);
    closet.maxp = Vec3(8, 2.4f, 4);
    closet.name = "closet";
    const int closetId = w.addRoom(closet);

    check(w.contain(Vec3(2, 1, 2)) == shopId, "the floor is the shop",
          (double)w.contain(Vec3(2, 1, 2)));
    check(w.contain(Vec3(7, 1, 3)) == closetId, "the smaller box wins inside",
          (double)w.contain(Vec3(7, 1, 3)));
}

// ---------------------------------------------------------- yard ------------
static void testYardHideout() {
    std::printf("\n[yard hideout, the one under the roof]\n");
    InteriorWorld w;
    installYardHideout(w);
    check(w.roomCount() == 2, "street plus the hideout", (double)w.roomCount());
    check(w.contain(Vec3(-5.0f, 0.5f, -9.0f)) == 1, "under the roof is the hideout AABB",
          (double)w.contain(Vec3(-5.0f, 0.5f, -9.0f)));

    const Vec3 mat(-5.0f, 0.0f, -7.50f);
    const Vec3 inside(-5.0f, 0.0f, -8.20f);
    step(w, mat, 0.9f);
    check(w.portal(0).clear(), "the auto door opens on the mat",
          w.portal(0).openness);
    step(w, inside, 0.2f);
    check(w.current() == 1, "and a step in is indoors", (double)w.current());
}

// ---------------------------------------------------------- walkthrough -----
static void demoWalk() {
    std::printf("\n[walkthrough]\n");
    Town t = makeTown();
    t.w.setLocked(t.shopDoor, false);
    t.w.setWantOpen(t.shopDoor, true);
    t.w.setLocked(t.stockDoor, false);
    t.w.setWantOpen(t.stockDoor, true);

    const Vec3 path[] = {
        Vec3(-3.0f, 0.0f, 3.0f),
        Vec3(-0.8f, 0.0f, 3.0f),
        Vec3( 0.2f, 0.0f, 3.0f),
        Vec3( 4.0f, 0.0f, 3.0f),
        Vec3( 7.6f, 0.0f, 3.0f),
        Vec3( 8.2f, 0.0f, 3.0f),
        Vec3(10.0f, 0.0f, 3.0f),
    };
    const char* label[] = {
        "on the street",
        "approaching the shop",
        "in the doorway",
        "on the shop floor",
        "at the stock door",
        "through the stock door",
        "in the stockroom",
    };

    const char* last = "";
    for (int i = 0; i < 7; ++i) {
        step(t.w, path[i], 0.55f);
        const char* here = t.w.name();
        if (here != last)
            std::printf("  -> %-22s  room=%-12s  ambient=%.2f  muffle=%.2f  sealed=%d\n",
                        label[i], here, t.w.ambient(), t.w.muffle(),
                        t.w.sealed() ? 1 : 0);
        else
            std::printf("     %-22s  room=%-12s\n", label[i], here);
        last = here;
    }
    check(t.w.current() == t.stock, "the walk ends in the stockroom",
          (double)t.w.current());
}

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    testContain();
    testLockedDoor();
    testEnterShop();
    testStockroom();
    testVisibility();
    testAutoDoor();
    testSnap();
    testNested();
    testYardHideout();
    demoWalk();

    std::printf("\n%s  %d failed\n", g_fail ? "FAILED" : "PASSED", g_fail);
    return g_fail ? 1 : 0;
}
