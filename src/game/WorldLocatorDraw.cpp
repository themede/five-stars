// =============================================================================
//  WorldLocatorDraw.cpp - magenta markers for remaining locators.
// =============================================================================
#include "WorldLocatorDraw.h"
#include "Wildlife.h"
#include "Crowd.h"
#include "CrowdLocators.h"
#include "../anim/AnimalLocators.h"
#include "../weapon/Weapon.h"
#include "../weapon/WeaponLocators.h"
#include "../damage/Breakable.h"
#include "../damage/BreakableLocators.h"
#include "../render/Renderer.h"

namespace pm {

static const Vec3 kRestLocatorCol(1.00f, 0.32f, 0.78f);

void drawLocatorMarkers(Renderer& r, const LocatorXform* xs, int count, const Vec3& color) {
    const float k = 0.055f;
    for (int i = 0; i < count; ++i) {
        const LocatorXform& x = xs[i];
        if (!x.valid) continue;
        r.lineCross(x.pos, 0.045f, color);
        r.line(x.pos, x.pos + rotate(x.rot, Vec3(k, 0, 0)), Vec3(1.0f, 0.25f, 0.25f), 0.85f);
        r.line(x.pos, x.pos + rotate(x.rot, Vec3(0, k, 0)), Vec3(0.25f, 1.0f, 0.35f), 0.85f);
        r.line(x.pos, x.pos + rotate(x.rot, Vec3(0, 0, k)), color, 0.95f);
    }
}

void drawWorldLocators(Renderer& r,
                       const Wildlife& wildlife,
                       const Crowd& crowd,
                       const Weapon* gun,
                       const WeaponPose* gunPose,
                       const BreakableWorld* barriers) {
    LocatorSet set;

    for (int i = 0; i < wildlife.count(); ++i) {
        const WildAnimal& a = wildlife.at(i);
        if (!a.alive) continue;
        bindAnimalLocators(set, a.body.rig);
        evaluateAnimalLocators(set, a.body.pose);
        if (!set.world.empty())
            drawLocatorMarkers(r, set.world.data(), (int)set.world.size(), kRestLocatorCol);
    }

    for (int i = 0; i < crowd.count(); ++i) {
        const Actor& a = crowd.actor(i);
        fillCrowdLocators(set, a.rig);
        evaluateCrowdLocators(set, a.pose);
        if (!a.fall.active()) {
            for (int s = 0; s < 2; ++s) {
                const int li = set.find(s == 0 ? "plant_l" : "plant_r");
                if (li < 0 || li >= (int)set.world.size()) continue;
                set.world[(size_t)li].pos = a.loco.legDebug(s).contact;
                set.world[(size_t)li].valid = true;
            }
        }
        if (!set.world.empty())
            drawLocatorMarkers(r, set.world.data(), (int)set.world.size(), kRestLocatorCol);
    }

    if (gun && gun->valid() && gunPose) {
        WeaponLocatorTable wt;
        fillWeaponLocators(wt, gun->spec());
        evaluateWeaponLocators(wt, *gunPose);
        if (!wt.world.empty())
            drawLocatorMarkers(r, wt.world.data(), (int)wt.world.size(), kRestLocatorCol);
    }

    if (barriers) {
        BreakableLocatorTable bt;
        for (int i = 0; i < barriers->count(); ++i) {
            const Breakable& b = barriers->at(i);
            if (b.broken) continue;
            evaluateBreakableLocators(bt, b);
            LocatorXform xs[3] = { bt.plant, bt.top, bt.com };
            drawLocatorMarkers(r, xs, 3, kRestLocatorCol);
        }
    }
}

} // namespace pm
