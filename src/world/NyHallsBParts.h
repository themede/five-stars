// What the files of one building hand each other; nobody else needs it.
#pragma once
#include "NyHallsBKit.h"

namespace pm {
namespace nyb {
void churchFabric(Inner& s);          // walls, piers, vaults, glass
void churchFurniture(Inner& s);       // pews, altars, organ, candles
void churchTowers(Inner& s);          // the stair, the font, the ringers' floor, the triforium

void museumGround(Inner& s);          // what stands in the halls of the lower floor
void museumPictures(Inner& s);        // six rooms of them, over the wings
void museumGarden(Inner& s);          // the glass hall and the way down to it

void courtOffices(Inner& s);          // clerk, jury, cells
void courtUpstairs(Inner& s);         // the stair to the gallery and the judge over the door
void marketStalls(Inner& s);          // who sells what on the ground floor
void marketGallery(Inner& s);         // tables under the roof, and the cellar
}
} // namespace pm
