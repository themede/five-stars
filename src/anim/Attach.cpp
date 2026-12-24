#include "Attach.h"
#include <cstring>

namespace pm {

const char* slotKindName(SlotKind k) {
    switch (k) {
        case SlotKind::Body:     return "body";
        case SlotKind::Hair:     return "hair";
        case SlotKind::Hat:      return "hat";
        case SlotKind::Face:     return "face";
        case SlotKind::Shirt:    return "shirt";
        case SlotKind::Pants:    return "pants";
        case SlotKind::Shoes:    return "shoes";
        case SlotKind::Gloves:   return "gloves";
        case SlotKind::WeaponR:  return "weapon_r";
        case SlotKind::WeaponL:  return "weapon_l";
        case SlotKind::HolsterR: return "holster_r";
        case SlotKind::HolsterL: return "holster_l";
        case SlotKind::Back:     return "back";
        case SlotKind::Belt:     return "belt";
        case SlotKind::ChestRig: return "chest_rig";
        case SlotKind::PropR:    return "prop_r";
        case SlotKind::PropL:    return "prop_l";
        case SlotKind::Saddle:   return "saddle";
        case SlotKind::Pack:     return "pack";
        case SlotKind::Mouth:    return "mouth";
        default:                 return "";
    }
}

void AssetKit::addSocket(const char* name, int bone) {
    if (bone < 0 || !name) return;
    SocketDef d;
    d.name = name;
    d.bone = bone;
    sockets.push_back(d);
}

void AssetKit::addSlot(SlotKind k, const char* name, const char* socket, AssetKind defKind) {
    AssetBinding b;
    b.kind = k;
    b.name = name;
    b.socket = socket ? socket : "";
    b.asset = defKind;
    slots.push_back(b);
}

void AssetKit::addHumanSlots() {
    // Body / clothes are skinned to the 26 deform bones. Everything else is a
    // rigid parent on a named socket. Empty until attach() is called.
    addSlot(SlotKind::Body,     "body",      "",                  AssetKind::Skinned);
    addSlot(SlotKind::Hair,     "hair",      "socket_hair",       AssetKind::Empty);
    addSlot(SlotKind::Hat,      "hat",       "socket_hat",        AssetKind::Empty);
    addSlot(SlotKind::Face,     "face",      "socket_face",       AssetKind::Empty);
    addSlot(SlotKind::Shirt,    "shirt",     "",                  AssetKind::Empty);
    addSlot(SlotKind::Pants,    "pants",     "",                  AssetKind::Empty);
    addSlot(SlotKind::Shoes,    "shoes",     "",                  AssetKind::Empty);
    addSlot(SlotKind::Gloves,   "gloves",    "",                  AssetKind::Empty);
    addSlot(SlotKind::WeaponR,  "weapon_r",  "socket_weapon_r",   AssetKind::Empty);
    addSlot(SlotKind::WeaponL,  "weapon_l",  "socket_weapon_l",   AssetKind::Empty);
    addSlot(SlotKind::HolsterR, "holster_r", "socket_holster_r",  AssetKind::Empty);
    addSlot(SlotKind::HolsterL, "holster_l", "socket_holster_l",  AssetKind::Empty);
    addSlot(SlotKind::Back,     "back",      "socket_back",       AssetKind::Empty);
    addSlot(SlotKind::Belt,     "belt",      "socket_belt",       AssetKind::Empty);
    addSlot(SlotKind::ChestRig, "chest_rig", "socket_chest_rig",  AssetKind::Empty);
    addSlot(SlotKind::PropR,    "prop_r",    "socket_prop_r",     AssetKind::Empty);
    addSlot(SlotKind::PropL,    "prop_l",    "socket_prop_l",     AssetKind::Empty);
}

void AssetKit::addAnimalSlots() {
    addSlot(SlotKind::Body,   "body",    "",                AssetKind::Skinned);
    addSlot(SlotKind::Saddle, "saddle",  "socket_saddle",   AssetKind::Empty);
    addSlot(SlotKind::Pack,   "pack",    "socket_pack",     AssetKind::Empty);
    addSlot(SlotKind::Mouth,  "mouth",   "socket_mouth",    AssetKind::Empty);
    addSlot(SlotKind::Belt,   "harness", "socket_harness",  AssetKind::Empty);
    addSlot(SlotKind::Back,   "rider",   "socket_rider",    AssetKind::Empty);
}

void AssetKit::bindHuman(const HumanRig& rig) {
    sockets.clear();
    slots.clear();
    world.clear();
    const Skeleton& s = rig.skel;
    for (int i = 0; i < s.count(); ++i) {
        if (!s.bones[(size_t)i].socket) continue;
        addSocket(s.bones[(size_t)i].name.c_str(), i);
    }
    addHumanSlots();
    world.resize(sockets.size());
}

void AssetKit::bindAnimal(const AnimalRig& rig) {
    sockets.clear();
    slots.clear();
    world.clear();
    const Skeleton& s = rig.skel;
    for (int i = 0; i < s.count(); ++i) {
        if (!s.bones[(size_t)i].socket) continue;
        addSocket(s.bones[(size_t)i].name.c_str(), i);
    }
    addAnimalSlots();
    world.resize(sockets.size());
}

int AssetKit::findSocket(const char* name) const {
    if (!name) return -1;
    for (int i = 0; i < (int)sockets.size(); ++i)
        if (sockets[(size_t)i].name == name) return i;
    return -1;
}

int AssetKit::findSlot(SlotKind k) const {
    for (int i = 0; i < (int)slots.size(); ++i)
        if (slots[(size_t)i].kind == k) return i;
    return -1;
}

int AssetKit::findSlot(const char* name) const {
    if (!name) return -1;
    for (int i = 0; i < (int)slots.size(); ++i)
        if (std::strcmp(slots[(size_t)i].name, name) == 0) return i;
    return -1;
}

void AssetKit::evaluate(const Pose& pose) {
    world.resize(sockets.size());
    for (size_t i = 0; i < sockets.size(); ++i) {
        const SocketDef& d = sockets[i];
        SocketXform& x = world[i];
        x.valid = false;
        if (d.bone < 0 || d.bone >= (int)pose.worldPos.size()) continue;
        x.rot = pose.worldRot[(size_t)d.bone] * d.localRot;
        x.pos = pose.worldPos[(size_t)d.bone] + rotate(pose.worldRot[(size_t)d.bone], d.localPos);
        x.valid = true;
    }
}

void AssetKit::overrideSocket(const char* name, const Vec3& pos, const Quat& rot) {
    const int i = findSocket(name);
    if (i < 0) return;
    if (world.size() != sockets.size()) world.resize(sockets.size());
    world[(size_t)i].pos = pos;
    world[(size_t)i].rot = rot;
    world[(size_t)i].valid = true;
}

const SocketXform* AssetKit::socketWorld(const char* name) const {
    const int i = findSocket(name);
    if (i < 0) return nullptr;
    return &world[(size_t)i];
}

const SocketXform* AssetKit::slotWorld(SlotKind k) const {
    const AssetBinding* b = slot(k);
    if (!b || !b->socket || !b->socket[0]) return nullptr;
    return socketWorld(b->socket);
}

AssetBinding* AssetKit::slot(SlotKind k) {
    const int i = findSlot(k);
    return (i < 0) ? nullptr : &slots[(size_t)i];
}

const AssetBinding* AssetKit::slot(SlotKind k) const {
    const int i = findSlot(k);
    return (i < 0) ? nullptr : &slots[(size_t)i];
}

bool AssetKit::attach(SlotKind k, const char* assetId, AssetKind kind, int meshHandle) {
    AssetBinding* b = slot(k);
    if (!b) return false;
    b->asset = kind;
    b->assetId = assetId ? assetId : "";
    b->meshHandle = meshHandle;
    b->visible = true;
    return true;
}

bool AssetKit::detach(SlotKind k) {
    AssetBinding* b = slot(k);
    if (!b) return false;
    // Body stays a skinned slot even when empty: it is the character.
    b->asset = (k == SlotKind::Body) ? AssetKind::Skinned : AssetKind::Empty;
    b->assetId.clear();
    b->meshHandle = -1;
    return true;
}

bool AssetKit::rigidWorld(SlotKind k, Mat4& out) const {
    const SocketXform* x = slotWorld(k);
    if (!x || !x->valid) return false;
    out = matFromQuatPos(x->rot, x->pos);
    return true;
}

Vec3 AssetKit::placeholderHalf(SlotKind k, float scale) {
    switch (k) {
        case SlotKind::Hair:     return Vec3(0.07f, 0.05f, 0.08f) * scale;
        case SlotKind::Hat:      return Vec3(0.09f, 0.04f, 0.10f) * scale;
        case SlotKind::Face:     return Vec3(0.06f, 0.02f, 0.03f) * scale;
        case SlotKind::WeaponR:
        case SlotKind::WeaponL:  return Vec3(0.03f, 0.03f, 0.18f);
        case SlotKind::HolsterR:
        case SlotKind::HolsterL: return Vec3(0.03f, 0.05f, 0.08f);
        case SlotKind::Back:     return Vec3(0.12f, 0.14f, 0.06f) * scale;
        case SlotKind::Belt:     return Vec3(0.10f, 0.03f, 0.04f) * scale;
        case SlotKind::ChestRig: return Vec3(0.12f, 0.08f, 0.04f) * scale;
        case SlotKind::PropR:
        case SlotKind::PropL:    return Vec3(0.03f, 0.03f, 0.05f);
        case SlotKind::Saddle:   return Vec3(0.14f, 0.05f, 0.18f);
        case SlotKind::Pack:     return Vec3(0.10f, 0.10f, 0.12f);
        case SlotKind::Mouth:    return Vec3(0.03f, 0.02f, 0.04f) * scale;
        default:                 return Vec3(0.04f, 0.04f, 0.04f);
    }
}

} // namespace pm
