// =============================================================================
//  WeaponLocators.cpp - spec offsets as a named table.
// =============================================================================
#include "WeaponLocators.h"
#include <algorithm>
#include <cstring>

namespace pm {

int WeaponLocatorTable::find(const char* name) const {
    if (!name) return -1;
    for (int i = 0; i < (int)names.size(); ++i)
        if (names[(size_t)i] == name) return i;
    return -1;
}

const LocatorXform* WeaponLocatorTable::get(const char* name) const {
    const int i = find(name);
    return (i < 0) ? nullptr : &world[(size_t)i];
}

bool WeaponLocatorTable::worldMatrix(const char* name, Mat4& out) const {
    const LocatorXform* x = get(name);
    if (!x || !x->valid) return false;
    out = matFromQuatPos(x->rot, x->pos);
    return true;
}

void fillWeaponLocators(WeaponLocatorTable& t, const WeaponSpec& spec) {
    t.names.clear();
    t.local.clear();
    t.world.clear();
    auto add = [&](const char* name, const Vec3& local) {
        t.names.push_back(name);
        t.local.push_back(local);
        t.world.push_back(LocatorXform{});
    };
    add("muzzle",  spec.muzzleOffset);
    add("eject",   spec.ejectOffset);
    add("optic",   spec.sightOffset);
    add("grip",    spec.gripOffset);
    add("support", spec.leftGripOffset);

    const float bore = spec.muzzleOffset.z;
    add("breech", Vec3(0.0f,
                       spec.muzzleOffset.y * 0.45f + 0.008f,
                       std::max(spec.ejectOffset.z, bore * 0.18f)));
    add("mag", Vec3(0.0f,
                    spec.gripOffset.y - 0.065f,
                    std::max(0.06f, bore * 0.14f)));
}

void evaluateWeaponLocators(WeaponLocatorTable& t, const WeaponPose& pose) {
    t.world.resize(t.names.size());
    for (size_t i = 0; i < t.names.size(); ++i) {
        t.world[i].rot = pose.rot;
        t.world[i].pos = pose.pos + rotate(pose.rot, t.local[i]);
        t.world[i].valid = true;
    }
}

} // namespace pm
