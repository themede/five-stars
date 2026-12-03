// =============================================================================
//  WeaponDebug.h - line drawing for the weapon module.
//
//  Optional: it is the only file here that knows the Renderer exists. Drop it
//  from the build and the gunplay engine still works headless.
// =============================================================================
#pragma once
#include "Weapon.h"
#include "WeaponSystem.h"

namespace pm {

class Renderer;

struct WeaponDebug {
    // Tracers, live projectiles and grenade markers.
    static void drawShots(Renderer& r, const WeaponSystem& sys);

    // Impact / penetration / ricochet / explosion marks from this frame's events.
    static void drawEvents(Renderer& r, const WeaponSystem& sys);

    // The dispersion cone of a weapon, projected out to `dist` metres.
    static void drawSpread(Renderer& r, const Weapon& w, const ShooterState& sh, float dist);

    // Predicted flight path of a simulated round, including drop and wind.
    static void drawTrajectory(Renderer& r, const WeaponSystem& sys, const AmmoSpec& ammo,
                               const Vec3& origin, const Vec3& dir, float seconds);
};

} // namespace pm
