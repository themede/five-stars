// =============================================================================
//  FolkProps.h - what the folk hold, as models of the district.
//
//  One NyMover with a model for each FolkProp. The folk say where every thing is
//  each frame; the renderer draws it with the trains and the boats. A model's
//  axes and its origin are the ones FolkPose works with: see FolkProps.cpp.
// =============================================================================
#pragma once
#include "FolkPose.h"
#include "../world/NyDetail.h"

namespace pm {

class FolkProps : public NyMover {
public:
    FolkProps();
    // The folk fill the transforms themselves, before this is called.
    void update(double, float, const Vec3&) override {}
    void clear() { for (NyModel& m : models) m.at.clear(); }
    void add(FolkProp p, const Mat4& at) { models[(size_t)p].at.push_back(at); }
};

} // namespace pm
