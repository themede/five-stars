// =============================================================================
//  WeaponLocators.h - named points on a gun, from the spec offsets.
//
//  Not a skeleton: +Z is the bore, offsets live on WeaponSpec, and the table
//  is parented to a WeaponPose (the hand / the aimed grip). Separate from
//  the human LocatorSet so we do not pretend a rifle has bones.
// =============================================================================
#pragma once
#include "../anim/Locator.h"
#include "WeaponTypes.h"
#include <string>
#include <vector>

namespace pm {

const char* const kWeaponLocatorNames[] = {
    "muzzle", "breech", "optic", "mag", "eject", "grip", "support"
};
constexpr int kWeaponLocatorCount = 7;

struct WeaponLocatorTable {
    std::vector<std::string>  names;
    std::vector<Vec3>         local;
    std::vector<LocatorXform> world;

    int find(const char* name) const;
    const LocatorXform* get(const char* name) const;
    bool worldMatrix(const char* name, Mat4& out) const;
    int  count() const { return (int)names.size(); }
};

void fillWeaponLocators(WeaponLocatorTable& t, const WeaponSpec& spec);
void evaluateWeaponLocators(WeaponLocatorTable& t, const WeaponPose& pose);

} // namespace pm
