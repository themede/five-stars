#include "Inventory.h"
#include <cmath>

namespace pm {

static const ItemDef kItems[] = {
    { ItemId::None,     "",        0.00f, 0.00f, 1,  WearSlot::Pocket,  SlotKind::PropR,    AssetKind::Empty  },
    { ItemId::Pistol,   "pistol",  0.95f, 0.80f, 1,  WearSlot::Holster, SlotKind::HolsterR, AssetKind::Rigid  },
    { ItemId::SMG,      "smg",     2.70f, 2.40f, 1,  WearSlot::Hands,   SlotKind::WeaponR,  AssetKind::Rigid  },
    { ItemId::Rifle,    "rifle",   3.40f, 4.20f, 1,  WearSlot::Hands,   SlotKind::WeaponR,  AssetKind::Rigid  },
    { ItemId::Shotgun,  "shotgun", 3.20f, 3.80f, 1,  WearSlot::Hands,   SlotKind::WeaponR,  AssetKind::Rigid  },
    { ItemId::Sniper,   "sniper",  5.80f, 6.50f, 1,  WearSlot::Hands,   SlotKind::WeaponR,  AssetKind::Rigid  },
    { ItemId::Launcher, "launcher",6.40f, 7.20f, 1,  WearSlot::Back,    SlotKind::Back,     AssetKind::Rigid  },
    { ItemId::Ammo9,    "9mm",     0.012f,0.02f, 60, WearSlot::Pocket,  SlotKind::Belt,     AssetKind::Rigid  },
    { ItemId::AmmoRifle,"5.56",    0.012f,0.02f, 90, WearSlot::Pocket,  SlotKind::Belt,     AssetKind::Rigid  },
    { ItemId::AmmoShot, "12g",     0.032f,0.05f, 24, WearSlot::Pocket,  SlotKind::Belt,     AssetKind::Rigid  },
    { ItemId::Medkit,   "medkit",  0.55f, 1.40f, 3,  WearSlot::Belt,    SlotKind::Belt,     AssetKind::Rigid  },
    { ItemId::Bottle,   "water",   0.55f, 0.60f, 24, WearSlot::Belt,    SlotKind::Belt,     AssetKind::Rigid  },
    { ItemId::Wrench,   "wrench",  0.85f, 0.50f, 1,  WearSlot::Belt,    SlotKind::Belt,     AssetKind::Rigid  },
};

const ItemDef& itemDef(ItemId id) {
    const int i = (int)id;
    if (i <= 0 || i >= (int)ItemId::Count) return kItems[0];
    return kItems[i];
}

const char* itemName(ItemId id) {
    const char* n = itemDef(id).name;
    return n && n[0] ? n : "none";
}

SlotKind wearToSlot(WearSlot w) {
    switch (w) {
    case WearSlot::Hands:   return SlotKind::WeaponR;
    case WearSlot::Holster: return SlotKind::HolsterR;
    case WearSlot::Back:    return SlotKind::Back;
    case WearSlot::Belt:    return SlotKind::Belt;
    default:                return SlotKind::PropR;
    }
}

// ---------------------------------------------------------------------------
void Inventory::init(const Physique& body) {
    m_body = body;
    clear();
}

void Inventory::clear() {
    m_nPocket = 0;
    for (int i = 0; i < kMaxStacks; ++i) m_pocket[i] = InvStack();
    for (int i = 0; i < (int)WearSlot::Count; ++i) m_worn[i] = ItemId::None;
}

float Inventory::carryLimitKg() const {
    // A ruck a person can still walk with. Strength-per-kilo is why a 50 kg
    // body with a lot of lean mass out-carries a heavier softer one.
    return clampf(m_body.leanMass() * 0.34f * m_body.strengthPerKg(), 8.0f, 42.0f);
}

float Inventory::pocketLitres() const {
    // Two cargo pockets and a belt. A pack on the back adds a ruck.
    float L = 10.0f;
    if (m_worn[(int)WearSlot::Back] != ItemId::None) L += 28.0f;
    return L;
}

float Inventory::massKg() const {
    float m = 0.0f;
    for (int i = 0; i < m_nPocket; ++i)
        m += itemDef(m_pocket[i].id).mass * (float)m_pocket[i].count;
    for (int s = (int)WearSlot::Hands; s < (int)WearSlot::Count; ++s) {
        const ItemId id = m_worn[s];
        if (id != ItemId::None) m += itemDef(id).mass;
    }
    return m;
}

float Inventory::volumeL() const {
    float v = 0.0f;
    for (int i = 0; i < m_nPocket; ++i)
        v += itemDef(m_pocket[i].id).volume * (float)m_pocket[i].count;
    return v;
}

float Inventory::encumbrance() const {
    const float lim = carryLimitKg();
    return (lim > 1.0e-4f) ? massKg() / lim : 1.0f;
}

int Inventory::findPocket(ItemId id) const {
    for (int i = 0; i < m_nPocket; ++i)
        if (m_pocket[i].id == id) return i;
    return -1;
}

int Inventory::freePocket() const {
    return (m_nPocket < kMaxStacks) ? m_nPocket : -1;
}

bool Inventory::canFit(const ItemDef& d, int n) const {
    if (n <= 0 || d.id == ItemId::None) return false;
    const float addM = d.mass * (float)n;
    const float addV = d.volume * (float)n;
    if (massKg() + addM > carryLimitKg() + 1.0e-4f) return false;
    if (volumeL() + addV > pocketLitres() + 1.0e-4f) return false;
    const int have = findPocket(d.id);
    if (have >= 0) return m_pocket[have].count + n <= d.stack;
    return freePocket() >= 0 && n <= d.stack;
}

bool Inventory::addPocket(ItemId id, int n) {
    const ItemDef& d = itemDef(id);
    if (!canFit(d, n)) return false;
    int i = findPocket(id);
    if (i < 0) {
        i = freePocket();
        m_pocket[i] = InvStack{ id, 0 };
        ++m_nPocket;
    }
    m_pocket[i].count += n;
    return true;
}

bool Inventory::takePocket(ItemId id, int n) {
    const int i = findPocket(id);
    if (i < 0 || m_pocket[i].count < n) return false;
    m_pocket[i].count -= n;
    if (m_pocket[i].count <= 0) {
        m_pocket[i] = m_pocket[m_nPocket - 1];
        m_pocket[m_nPocket - 1] = InvStack();
        --m_nPocket;
    }
    return true;
}

bool Inventory::take(ItemId id, int n) {
    if (n <= 0) return false;
    return addPocket(id, n);
}

bool Inventory::drop(ItemId id, int n) {
    if (n <= 0) return false;
    return takePocket(id, n);
}

int Inventory::pocketCount(ItemId id) const {
    const int i = findPocket(id);
    return (i < 0) ? 0 : m_pocket[i].count;
}

int Inventory::count(ItemId id) const {
    int n = pocketCount(id);
    for (int s = (int)WearSlot::Hands; s < (int)WearSlot::Count; ++s)
        if (m_worn[s] == id) ++n;
    return n;
}

ItemId Inventory::worn(WearSlot s) const {
    const int i = (int)s;
    if (i <= 0 || i >= (int)WearSlot::Count) return ItemId::None;
    return m_worn[i];
}

bool Inventory::wear(ItemId id) {
    const ItemDef& d = itemDef(id);
    if (d.id == ItemId::None || d.wear == WearSlot::Pocket) return false;
    if (pocketCount(id) <= 0) return false;

    // Home slot only. Drawing a sidearm is swapHandsHolster(), not wear():
    // wear is "put this on the body", and a pistol's place is the hip.
    WearSlot slot = d.wear;

    if (m_worn[(int)slot] != ItemId::None) {
        const ItemId was = m_worn[(int)slot];
        const WearSlot home = itemDef(was).wear;
        if (home != slot && m_worn[(int)home] == ItemId::None) {
            m_worn[(int)home] = was;
            m_worn[(int)slot] = ItemId::None;
        } else {
            m_worn[(int)slot] = ItemId::None;
            if (!addPocket(was, 1)) {
                m_worn[(int)slot] = was;
                return false;
            }
        }
    }
    if (!takePocket(id, 1)) return false;
    m_worn[(int)slot] = id;
    return true;
}

bool Inventory::stow(WearSlot s) {
    const int i = (int)s;
    if (i <= 0 || i >= (int)WearSlot::Count) return false;
    const ItemId id = m_worn[i];
    if (id == ItemId::None) return false;
    // Temporarily empty the slot so canFit sees the mass already paid.
    m_worn[i] = ItemId::None;
    if (!addPocket(id, 1)) {
        m_worn[i] = id;
        return false;
    }
    return true;
}

bool Inventory::swapHandsHolster() {
    const ItemId h = m_worn[(int)WearSlot::Hands];
    const ItemId o = m_worn[(int)WearSlot::Holster];
    if (h == ItemId::None && o == ItemId::None) return false;
    // A long gun does not fit a holster, even an empty one. Stow it.
    if (h != ItemId::None && itemDef(h).wear != WearSlot::Holster)
        return false;
    m_worn[(int)WearSlot::Hands] = o;
    m_worn[(int)WearSlot::Holster] = h;
    return true;
}

void Inventory::bind(AssetKit& kit) const {
    const WearSlot slots[] = { WearSlot::Hands, WearSlot::Holster, WearSlot::Back, WearSlot::Belt };
    for (WearSlot w : slots) {
        const SlotKind sk = wearToSlot(w);
        const ItemId id = m_worn[(int)w];
        if (id == ItemId::None) {
            kit.detach(sk);
            continue;
        }
        const ItemDef& d = itemDef(id);
        kit.attach(sk, d.name, d.draw);
    }
}

} // namespace pm
