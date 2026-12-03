// =============================================================================
//  inventory.cpp - can a body pick something up, and does a small one fail
//                  the same load a large one walks away with?
//
//  Slots already existed. What did not was the bag: mass, volume, stacking,
//  drawing a pistol without losing the rifle. Those are the things measured
//  here, because a screenshot of a holster cube does not tell you whether
//  the 46 kg person is still standing.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\inventory.cpp
//        src\game\Inventory.cpp src\anim\Attach.cpp src\anim\Skeleton.cpp
//        /Fobuild\tobj\ /Fe:build\inventory.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include "../src/game/Inventory.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-52s got %.4f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-52s %.4f\n", what, got);
}

static Physique adult() {
    Physique p;
    p.height = kRefHeight;
    p.mass = kRefMass;
    p.build = 0.0f;
    return p;
}

static Physique smallBody() {
    Physique p;
    p.height = 1.55f;
    p.mass = 46.0f;
    p.build = -0.2f;
    return p;
}

static Physique bigBody() {
    Physique p;
    p.height = 1.96f;
    p.mass = 108.0f;
    p.build = 0.4f;
    return p;
}

// ---------------------------------------------------------------------------
static void testStackAndMass() {
    std::printf("[pockets stack, mass is real]\n");
    Inventory inv;
    inv.init(adult());
    check(inv.take(ItemId::Ammo9, 30), "thirty rounds go in", 1.0);
    check(inv.pocketCount(ItemId::Ammo9) == 30, "and they stack as one pocket",
          (double)inv.pocketCount(ItemId::Ammo9));
    check(!inv.take(ItemId::Ammo9, 40), "the box only holds sixty", 0.0);
    check(inv.take(ItemId::Ammo9, 30), "the rest of the box fits", 1.0);
    const float want = itemDef(ItemId::Ammo9).mass * 60.0f;
    check(std::fabs(inv.massKg() - want) < 1.0e-4f, "mass is 60 rounds, kg", inv.massKg());
    check(inv.drop(ItemId::Ammo9, 20), "twenty come back out", 1.0);
    check(inv.pocketCount(ItemId::Ammo9) == 40, "forty remain",
          (double)inv.pocketCount(ItemId::Ammo9));
}

// ---------------------------------------------------------------------------
static void testCarryLimit() {
    std::printf("[the legs decide, not the pockets]\n");
    Inventory small, big;
    small.init(smallBody());
    big.init(bigBody());
    check(small.carryLimitKg() < big.carryLimitKg(),
          "a small body has a smaller limit, kg",
          big.carryLimitKg() - small.carryLimitKg());

    // Wear the launcher: it is on the back, so the ruck opens and the
    // remaining limit is mass, not the two cargo pockets.
    check(small.take(ItemId::Launcher) && small.wear(ItemId::Launcher),
          "small one slings the launcher", 1.0);
    check(small.take(ItemId::Sniper), "and can still pick up the sniper", 1.0);
    check(small.encumbrance() > 0.45f, "that is already a real load",
          small.encumbrance());

    int n = 0;
    while (small.take(ItemId::Bottle) && n < 80) ++n;
    check(!small.take(ItemId::Bottle), "then the bottles stop, the bag is full",
          (double)n);
    check(small.encumbrance() > 0.95f, "and it stopped at the mass limit",
          small.encumbrance());

    n = 0;
    while (big.take(ItemId::Bottle) && n < 80) ++n;
    check(n > small.pocketCount(ItemId::Bottle), "the big one takes more bottles",
          (double)n);
}

// ---------------------------------------------------------------------------
static void testWearAndDraw() {
    std::printf("[a pistol holsters, a rifle does not]\n");
    Inventory inv;
    inv.init(adult());
    check(inv.take(ItemId::Pistol) && inv.take(ItemId::Rifle), "both go in the bag", 1.0);
    check(inv.wear(ItemId::Pistol), "pistol onto the hip", 1.0);
    check(inv.worn(WearSlot::Holster) == ItemId::Pistol, "holster has it", 1.0);
    check(inv.pocketCount(ItemId::Pistol) == 0, "and the pocket does not", 0.0);
    check(inv.wear(ItemId::Rifle), "rifle into the hands", 1.0);
    check(inv.worn(WearSlot::Hands) == ItemId::Rifle, "hands have the rifle", 1.0);

    check(!inv.swapHandsHolster(), "a rifle will not go in a holster", 0.0);
    check(inv.stow(WearSlot::Holster), "clear the hip first", 1.0);
    check(!inv.swapHandsHolster(), "empty hip still rejects a rifle", 0.0);
    check(inv.wear(ItemId::Pistol), "pistol back on the hip", 1.0);
    check(inv.stow(WearSlot::Hands), "stow the rifle", 1.0);
    check(inv.swapHandsHolster(), "now the pistol draws", 1.0);
    check(inv.worn(WearSlot::Hands) == ItemId::Pistol, "hands have the pistol", 1.0);
    check(inv.worn(WearSlot::Holster) == ItemId::None, "holster is empty", 0.0);

    check(inv.wear(ItemId::Rifle), "rifle back in the hands", 1.0);
    check(inv.worn(WearSlot::Hands) == ItemId::Rifle, "rifle wins the hands", 1.0);
    check(inv.worn(WearSlot::Holster) == ItemId::Pistol ||
          inv.worn(WearSlot::Back) == ItemId::Pistol ||
          inv.pocketCount(ItemId::Pistol) == 1,
          "pistol was not eaten", 1.0);
}

// ---------------------------------------------------------------------------
static void testStowKeepsMass() {
    std::printf("[wearing is not dropping]\n");
    Inventory inv;
    inv.init(adult());
    inv.take(ItemId::Rifle);
    const float bag = inv.massKg();
    inv.wear(ItemId::Rifle);
    check(std::fabs(inv.massKg() - bag) < 1.0e-4f, "worn mass still counts, kg", inv.massKg());
    check(inv.count(ItemId::Rifle) == 1, "and it is still one rifle",
          (double)inv.count(ItemId::Rifle));
    check(inv.stow(WearSlot::Hands), "stow returns it to a pocket", 1.0);
    check(inv.pocketCount(ItemId::Rifle) == 1, "pocket has it again", 1.0);
}

// ---------------------------------------------------------------------------
static void testBindSlots() {
    std::printf("[bind writes the attach kit, not the skull]\n");
    HumanRig rig;
    rig.build();
    AssetKit kit;
    kit.bindHuman(rig);

    Inventory inv;
    inv.init(adult());
    inv.take(ItemId::Pistol);
    inv.take(ItemId::Rifle);
    inv.wear(ItemId::Pistol);
    inv.wear(ItemId::Rifle);
    inv.bind(kit);

    const AssetBinding* hand = kit.slot(SlotKind::WeaponR);
    const AssetBinding* hip  = kit.slot(SlotKind::HolsterR);
    const AssetBinding* head = kit.slot(SlotKind::Hat);
    check(hand && hand->asset == AssetKind::Rigid && hand->assetId == "rifle",
          "weapon_r is the rifle", hand ? 1.0 : 0.0);
    check(hip && hip->asset == AssetKind::Rigid && hip->assetId == "pistol",
          "holster_r is the pistol", hip ? 1.0 : 0.0);
    check(!head || head->asset == AssetKind::Empty, "the hat slot was left alone",
          head && head->asset != AssetKind::Empty ? 1.0 : 0.0);

    inv.stow(WearSlot::Hands);
    inv.bind(kit);
    check(kit.slot(SlotKind::WeaponR)->asset == AssetKind::Empty,
          "stowing detaches the hand", 1.0);
}

// ---------------------------------------------------------------------------
static void testVolume() {
    std::printf("[a pocket is not a warehouse]\n");
    Inventory inv;
    inv.init(adult());
    int n = 0;
    while (inv.take(ItemId::Medkit) && n < 20) ++n;
    check(n == itemDef(ItemId::Medkit).stack, "medkits cap at the stack", (double)n);
    check(!inv.take(ItemId::Medkit), "a fourth does not invent a pocket", 0.0);
}

int main() {
    testStackAndMass();
    testCarryLimit();
    testWearAndDraw();
    testStowKeepsMass();
    testBindSlots();
    testVolume();

    if (g_fail) {
        std::printf("\n%d FAILED\n", g_fail);
        return 1;
    }
    std::printf("\nall passed\n");
    return 0;
}
