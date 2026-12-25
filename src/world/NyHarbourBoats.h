// NyHarbourBoats.h - boats and flying things as meshes in their own space: the
// waterline at y = 0, the bow along +z. Used moored (NyHarbour.cpp) and moving
// (NyHarbourMove.cpp).
#pragma once
#include "NyHarbour.h"
#include "NyHarbourKit.h"

namespace pm {
namespace nyharbour {
struct Hull {
    float len, beam, draft;
    float bow, mid, stern;                 // height of the sheer over the water
    float fullBow = 2.4f, fullStern = 4.0f;  // how far the full width is carried to the ends
    float transom = 0.6f;                  // width of the stern as a share of the beam
    float rake = 0.0f;                     // the stem leans out by this much
    float bulwark = 0.0f;                  // the deck lies this far below the sheer
    Vec3  below{ .24f, .07f, .05f }, side{ .10f, .12f, .15f }, deck{ .36f, .28f, .19f };
    float halfAt(float s) const;           // s from -1 stern to 1 stem
    float sheerAt(float s) const;
};
void hull(NyPart& p, const Hull& h, int stations = 14);
// A deckhouse: walls, a row of dark windows from `low` to `high` over its foot, a roof with an eave.
void cabin(NyPart& p, const Vec3& foot, const Vec3& half, const Vec3& wall, const Vec3& roof, float low, float high, float pane, bool lit = false);

NyPart ferry();
NyPart tugAndBarge(int cargo);             // 0 gravel, 1 containers
NyPart sightseer();
struct SailPlan { float len, mast, boom, stay; };   // mast foot and stay foot, along z
NyPart yachtHull(int look, SailPlan& s);   // mast, no sails
NyPart mainSail(const SailPlan& s, int look);       // hung on the mast's axis, the boom along -z
NyPart jib(const SailPlan& s);             // hung on the forestay's foot
NyPart cruiser(int look);
NyPart runabout(int look);
NyPart skiff(const Vec3& paint);           // a rowing boat, oars shipped
NyPart cargoBarge(float len, float beam, int cargo);
NyPart containerStack(int wide, int high, int deep, uint32_t seed);
NyPart helicopter(const Vec3& paint);
NyPart rotor();
NyPart gullBody();
NyPart gullWing(float side);
NyPart buoy(bool red);
NyPart wake(float len, float beam);
}
} // namespace pm
