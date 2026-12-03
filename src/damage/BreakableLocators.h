// =============================================================================
//  BreakableLocators.h - plant / top / COM on a leaning post.
//
//  A barrier is not a skeleton. It does have a pose: the lean around the base.
//  Those three points are the same numbers the renderer already uses to tip
//  the mesh. AABB centres of unposed boxes are not locators.
// =============================================================================
#pragma once
#include "../anim/Locator.h"
#include "Breakable.h"

namespace pm {

struct BreakableLocatorTable {
    LocatorXform plant, top, com;
    const LocatorXform* get(const char* name) const;
    bool worldMatrix(const char* name, Mat4& out) const;
};

void evaluateBreakableLocators(BreakableLocatorTable& t, const Breakable& b);

} // namespace pm
