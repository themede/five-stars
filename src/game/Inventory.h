// =============================================================================
//  Inventory.h - what a body is carrying, and whether it still can.
//
//  AssetKit already has the HOLES (weapon_r, holster, back). Nothing knew
//  what was IN them, or whether a 46 kg person could still stand up after
//  picking up a rifle, a holstered pistol and a pack of water. The window
//  title listed ammo; the pockets did not exist.
//
//  This is that bag. Mass comes from Physique: carry limit is a fraction of
//  lean mass, scaled by strength-per-kilo, so a short light body and a tall
//  heavy one fail different pickups. Volume is a pocket, plus a ruck if a
//  pack is worn. Equipped items occupy the same SlotKind the attach kit
//  already uses, so bind() cannot put a rifle on the head.
//
//  Units: kilograms, litres. Same LH coords as the rest only where a drop
//  needs a world point.
// =============================================================================
#pragma once
#include <cstdint>
#include "Physique.h"
#include "../anim/Attach.h"

namespace pm {

class AssetKit;

enum class ItemId : uint16_t {
    None = 0,
    Pistol,
    SMG,
    Rifle,
    Shotgun,
    Sniper,
    Launcher,
    Ammo9,
    AmmoRifle,
    AmmoShot,
    Medkit,
    Bottle,
    Wrench,
    Count
};

enum class WearSlot : uint8_t {
    Pocket = 0,     // not on the skeleton
    Hands,          // SlotKind::WeaponR
    Holster,        // SlotKind::HolsterR
    Back,           // SlotKind::Back
    Belt,           // SlotKind::Belt
    Count
};

struct ItemDef {
    ItemId    id = ItemId::None;
    const char* name = "";
    float     mass = 0.0f;       // kg, one unit
    float     volume = 0.3f;     // litres, one unit
    int       stack = 1;         // 1 = unique
    WearSlot  wear = WearSlot::Pocket;
    SlotKind  attach = SlotKind::PropR;
    AssetKind draw = AssetKind::Rigid;
};

const ItemDef& itemDef(ItemId id);
const char*    itemName(ItemId id);
SlotKind       wearToSlot(WearSlot w);

struct InvStack {
    ItemId id = ItemId::None;
    int    count = 0;
};

// ---------------------------------------------------------------------------
class Inventory {
public:
    void init(const Physique& body);
    void setBody(const Physique& body) { m_body = body; }
    const Physique& body() const { return m_body; }
    void clear();

    // How much this body can still pick up. Over that, take() fails even if
    // there is a free pocket: the limit is the legs, not the bag.
    float carryLimitKg() const;
    float pocketLitres() const;
    float massKg() const;
    float volumeL() const;
    float encumbrance() const;          // 0..1+  (1 = at the limit)
    bool  overloaded() const { return encumbrance() > 1.0f + 1.0e-4f; }

    // ---- pockets ----------------------------------------------------------
    // Adds to an existing stack if it can. False if mass, volume or a missing
    // free slot would be exceeded - the inventory is unchanged.
    bool take(ItemId id, int n = 1);
    bool drop(ItemId id, int n = 1);
    int  count(ItemId id) const;        // pockets + worn
    int  pocketCount(ItemId id) const;
    int  stacks() const { return m_nPocket; }
    const InvStack& stack(int i) const { return m_pocket[i]; }

    // ---- worn -------------------------------------------------------------
    ItemId worn(WearSlot s) const;
    bool   wear(ItemId id);             // pocket -> body slot
    bool   stow(WearSlot s);            // body slot -> pocket
    bool   swapHandsHolster();          // the draw, or the hide

    // Push worn bindings onto an attach kit. Empty slots are detached so a
    // stowed rifle does not keep drawing on the hand.
    void bind(AssetKit& kit) const;

    static constexpr int kMaxStacks = 16;

private:
    int  findPocket(ItemId id) const;
    int  freePocket() const;
    bool canFit(const ItemDef& d, int n) const;
    bool addPocket(ItemId id, int n);
    bool takePocket(ItemId id, int n);

    Physique m_body;
    InvStack m_pocket[kMaxStacks];
    int      m_nPocket = 0;
    ItemId   m_worn[(int)WearSlot::Count] = {};
};

} // namespace pm
