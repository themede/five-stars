// =============================================================================
//  WorldLocatorDraw.h - F1 overlay for everything that is not the hero or
//                       the player's car (those have their own locator work).
// =============================================================================
#pragma once
#include "../anim/Locator.h"

namespace pm {

class Renderer;
class Wildlife;
class Crowd;
class Weapon;
class BreakableWorld;
struct WeaponPose;

void drawLocatorMarkers(Renderer& r, const LocatorXform* xs, int count, const Vec3& color);

void drawWorldLocators(Renderer& r,
                       const Wildlife& wildlife,
                       const Crowd& crowd,
                       const Weapon* gun,
                       const WeaponPose* gunPose,
                       const BreakableWorld* barriers);

} // namespace pm
