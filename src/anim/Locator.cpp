#include "Locator.h"
#include "Attach.h"
#include <cstring>

namespace pm {

const char* LocatorSet::kindName(LocatorKind k) {
    switch (k) {
        case LocatorKind::Socket: return "socket";
        case LocatorKind::Plant:  return "plant";
        case LocatorKind::Grasp:  return "grasp";
        case LocatorKind::Com:    return "com";
        case LocatorKind::Look:   return "look";
        case LocatorKind::Sit:    return "sit";
        case LocatorKind::Pole:   return "pole";
        default:                  return "";
    }
}

Vec3 LocatorSet::kindColor(LocatorKind k) {
    switch (k) {
        case LocatorKind::Socket: return Vec3(0.35f, 0.85f, 1.00f); // cyan, same as F1 sockets
        case LocatorKind::Plant:  return Vec3(1.00f, 0.45f, 0.12f); // orange
        case LocatorKind::Grasp:  return Vec3(1.00f, 0.85f, 0.20f); // yellow
        case LocatorKind::Com:    return Vec3(0.95f, 0.95f, 1.00f); // white
        case LocatorKind::Look:   return Vec3(0.55f, 1.00f, 0.35f); // lime
        case LocatorKind::Sit:    return Vec3(0.85f, 0.40f, 1.00f); // violet
        case LocatorKind::Pole:   return Vec3(1.00f, 0.30f, 0.70f); // magenta
        default:                  return Vec3(1.00f, 0.35f, 0.85f);
    }
}

LocatorKind LocatorSet::kindFromName(const char* name) {
    if (!name || !name[0]) return LocatorKind::Socket;
    if (std::strncmp(name, "socket_", 7) == 0) return LocatorKind::Socket;
    if (std::strncmp(name, "plant_", 6) == 0)  return LocatorKind::Plant;
    if (std::strncmp(name, "grasp_", 6) == 0)  return LocatorKind::Grasp;
    if (std::strncmp(name, "pole_", 5) == 0)   return LocatorKind::Pole;
    if (std::strcmp(name, "com") == 0)         return LocatorKind::Com;
    if (std::strcmp(name, "look") == 0)        return LocatorKind::Look;
    if (std::strcmp(name, "sit") == 0)         return LocatorKind::Sit;
    return LocatorKind::Socket;
}

void LocatorSet::add(const char* name, LocatorKind kind, int bone) {
    if (!name || bone < 0) return;
    if (find(name) >= 0) return;
    LocatorDef d;
    d.name = name;
    d.kind = kind;
    d.bone = bone;
    locs.push_back(d);
}

void LocatorSet::bindHuman(const HumanRig& rig) {
    locs.clear();
    world.clear();
    const Skeleton& s = rig.skel;
    for (int i = 0; i < s.count(); ++i) {
        const Bone& b = s.bones[(size_t)i];
        if (!b.socket && !b.locator) continue;
        add(b.name.c_str(), kindFromName(b.name.c_str()), i);
    }
    // Hands already have weapon sockets in the right place. Expose them under
    // the rigger names too so IK / props do not have to know the asset prefix.
    add("grasp_l", LocatorKind::Grasp, rig.sockWeapon[0]);
    add("grasp_r", LocatorKind::Grasp, rig.sockWeapon[1]);
    world.resize(locs.size());
}

void LocatorSet::bindAnimal(const AnimalRig& rig) {
    locs.clear();
    world.clear();
    const Skeleton& s = rig.skel;
    for (int i = 0; i < s.count(); ++i) {
        const Bone& b = s.bones[(size_t)i];
        if (!b.socket && !b.locator) continue;
        add(b.name.c_str(), kindFromName(b.name.c_str()), i);
    }
    world.resize(locs.size());
}

int LocatorSet::find(const char* name) const {
    if (!name) return -1;
    for (int i = 0; i < (int)locs.size(); ++i)
        if (locs[(size_t)i].name == name) return i;
    return -1;
}

void LocatorSet::evaluate(const Pose& pose, const AssetKit* kit) {
    world.resize(locs.size());
    for (size_t i = 0; i < locs.size(); ++i) {
        const LocatorDef& d = locs[i];
        LocatorXform& x = world[i];
        x.valid = false;
        if (d.bone < 0 || d.bone >= (int)pose.worldPos.size()) continue;
        x.rot = pose.worldRot[(size_t)d.bone];
        x.pos = pose.worldPos[(size_t)d.bone];
        x.valid = true;

        // An aimed grip (or any other live write) lives on the kit, not on the
        // bone. Same bone as a socket picks that override up.
        if (!kit) continue;
        const SocketXform* over = kit->socketWorld(d.name.c_str());
        if (!over) {
            for (size_t s = 0; s < kit->sockets.size(); ++s) {
                if (kit->sockets[s].bone != d.bone) continue;
                over = (s < kit->world.size()) ? &kit->world[s] : nullptr;
                break;
            }
        }
        if (over && over->valid) {
            x.pos = over->pos;
            x.rot = over->rot;
        }
    }
}

const LocatorXform* LocatorSet::get(const char* name) const {
    const int i = find(name);
    if (i < 0 || i >= (int)world.size()) return nullptr;
    return &world[(size_t)i];
}

bool LocatorSet::worldMatrix(const char* name, Mat4& out) const {
    const LocatorXform* x = get(name);
    if (!x || !x->valid) return false;
    out = matFromQuatPos(x->rot, x->pos);
    return true;
}

} // namespace pm
