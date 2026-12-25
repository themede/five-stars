// =============================================================================
//  NyLandmarksB.h - five named buildings of New York, each on its reserved block:
//  a neo-gothic cathedral, a wedge-shaped steel-frame tower, a museum, a
//  courthouse and a market hall.
//
//  One file per building, NyLandmarksB<Name>.cpp, over a kit of masonry they
//  share, NyLandmarksBKit.h. Nobody outside needs more than the one call.
// =============================================================================
#pragma once
#include "NyDetail.h"

namespace pm {
class RoadNet;
void buildNyLandmarksB(const NewYork& city, const RoadNet& net, NyDetail& out);

namespace nyb {
// One at a time, so a test can weigh and photograph each by itself.
void cathedral(const NewYork& city, NyDetail& out);
void wedge(const NewYork& city, NyDetail& out);
void museum(const NewYork& city, NyDetail& out);
void courthouse(const NewYork& city, NyDetail& out);
void market(const NewYork& city, NyDetail& out);
}
} // namespace pm
