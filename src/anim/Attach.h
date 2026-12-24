// =============================================================================
//  Attach.h - sockets and asset slots on top of a finished pose.
//
//  The skeleton owns the bones. This owns the *places* a future mesh hangs
//  off those bones: hair on the skull, a rifle on the right hand, a pack on
//  the back. Gameplay binds a slot by name ("weapon_r") and never has to know
//  whether the mesh arrived this week or is still an empty node.
//
//  Sockets are the bones named socket_* already in the rig. Slots are the
//  logical holes (Hair, Shirt, WeaponR, ...) that point at those sockets, or
//  at the deform skeleton itself for a skinned replacement body / clothes.
// =============================================================================
#pragma once
#include "Skeleton.h"
#include "AnimalRig.h"
#include <string>
#include <vector>

namespace pm {

enum class SlotKind : int {
    Body = 0,       // skinned replacement / the procedural body
    Hair,
    Hat,
    Face,           // glasses, mask
    Shirt,
    Pants,
    Shoes,
    Gloves,
    WeaponR,
    WeaponL,
    HolsterR,
    HolsterL,
    Back,
    Belt,
    ChestRig,
    PropR,
    PropL,
    Saddle,         // animals
    Pack,
    Mouth,
    Count
};

enum class AssetKind : int {
    Empty = 0,      // reserved, nothing to draw yet
    Skinned,        // weighted to the deform bones (body, clothes, haircards)
    Rigid           // follows one socket as a hard parent
};

struct SocketXform {
    Vec3 pos;
    Quat rot = Quat::identity();
    bool valid = false;
};

struct SocketDef {
    std::string name;
    int   bone = -1;            // index in the skeleton, a socket_* bone
    Vec3  localPos;             // extra offset on top of the bone
    Quat  localRot = Quat::identity();
};

struct AssetBinding {
    SlotKind   kind = SlotKind::Body;
    const char* name = "";
    AssetKind  asset = AssetKind::Empty;
    const char* socket = "";    // empty = skinned to the deform skeleton
    std::string assetId;        // path / catalogue key, filled when art lands
    int   meshHandle = -1;      // runtime gpu mesh, -1 = none
    bool  visible = true;
};

// One character's attach kit. Build it once after the rig, evaluate it every
// frame after the pose. Overrides exist so locomotion can hand the aimed
// weapon grip to socket_weapon_r without anyone renaming a bone.
class AssetKit {
public:
    std::vector<SocketDef>   sockets;
    std::vector<SocketXform> world;
    std::vector<AssetBinding> slots;

    void bindHuman(const HumanRig& rig);
    void bindAnimal(const AnimalRig& rig);

    int  findSocket(const char* name) const;
    int  findSlot(SlotKind k) const;
    int  findSlot(const char* name) const;

    // After pose.computeWorld().
    void evaluate(const Pose& pose);

    // Gameplay writes a live world xform over a socket (aimed grip, holster
    // drawn, ...). Cleared on the next evaluate().
    void overrideSocket(const char* name, const Vec3& pos, const Quat& rot);

    const SocketXform* socketWorld(const char* name) const;
    const SocketXform* slotWorld(SlotKind k) const;
    AssetBinding*      slot(SlotKind k);
    const AssetBinding* slot(SlotKind k) const;

    // Plug an asset in later. The slot keeps its socket; only the id / kind
    // change. Returns false if the slot does not exist on this kit.
    bool attach(SlotKind k, const char* assetId, AssetKind kind, int meshHandle = -1);
    bool detach(SlotKind k);

    // Rigid draw matrix for a slot that has something in it (or a placeholder).
    bool rigidWorld(SlotKind k, Mat4& out) const;

    // Half-extents of the empty-slot marker, so F1 can show where art will go.
    // `scale` is that of the person who wears it (HumanRig::scale), a rifle is as
    // long in anybody's hands.
    static Vec3 placeholderHalf(SlotKind k, float scale = 1.0f);

private:
    void addSocket(const char* name, int bone);
    void addHumanSlots();
    void addAnimalSlots();
    void addSlot(SlotKind k, const char* name, const char* socket, AssetKind defKind);
};

const char* slotKindName(SlotKind k);

} // namespace pm
