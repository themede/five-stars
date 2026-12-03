// =============================================================================
//  BreakableLocators.cpp - lean pose of a post.
// =============================================================================
#include "BreakableLocators.h"
#include <cstring>

namespace pm {

const LocatorXform* BreakableLocatorTable::get(const char* name) const {
    if (!name) return nullptr;
    if (std::strcmp(name, "plant") == 0) return &plant;
    if (std::strcmp(name, "top")   == 0) return &top;
    if (std::strcmp(name, "com")   == 0) return &com;
    return nullptr;
}

bool BreakableLocatorTable::worldMatrix(const char* name, Mat4& out) const {
    const LocatorXform* x = get(name);
    if (!x || !x->valid) return false;
    out = matFromQuatPos(x->rot, x->pos);
    return true;
}

void evaluateBreakableLocators(BreakableLocatorTable& t, const Breakable& b) {
    const Vec3 base = b.spec.center - Vec3(0.0f, b.spec.half.y, 0.0f);
    const Quat q = Quat::axisAngle(b.leanAxis, b.lean);
    const float h = b.spec.half.y * 2.0f;
    t.plant.pos = base;
    t.plant.rot = q;
    t.plant.valid = true;
    t.top.pos = base + rotate(q, Vec3(0.0f, h, 0.0f));
    t.top.rot = q;
    t.top.valid = true;
    t.com.pos = base + rotate(q, Vec3(0.0f, b.spec.half.y, 0.0f));
    t.com.rot = q;
    t.com.valid = true;
}

} // namespace pm
