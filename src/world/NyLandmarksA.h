// NyLandmarksA.h - five named buildings of New York, each on a block of its own:
// a setback skyscraper with a mast, a railway terminal, a library, a tower with a
// steel crown, and a glass slab on a plaza. One .cpp each; NyLandmarksAKit has
// what they share (columns, arches, cornices, window walls, stairs, lettering).
#pragma once
#include "NyDetail.h"

namespace pm {
class RoadNet;
void buildNyLandmarksA(const NewYork& city, const RoadNet& net, NyDetail& out);

namespace nya {
void spireTower(const NyBlock& b, NyDetail& out);
void terminal(const NyBlock& b, NyDetail& out);
void library(const NyBlock& b, NyDetail& out);
void crownTower(const NyBlock& b, NyDetail& out);
void glassPlaza(const NyBlock& b, NyDetail& out);
}
}
