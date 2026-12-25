// =============================================================================
//  touch_shape.cpp - the sixteen capsules and the questions asked of them.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\touch_shape.cpp
//        src\touch\BodyShape.cpp src\body\BodyTypes.cpp src\anim\Skeleton.cpp
//        src\game\Physique.cpp
//        /Fobuild\tobj\ /Fe:build\touch_shape.exe
// =============================================================================
#include <cmath>
#include <cstdio>
#include "../src/touch/BodyShape.h"

using namespace pm;
static int g_fail = 0;
static void check(bool ok, const char* what, double got) {
    std::printf("  %s  %-52s %.4f\n", ok ? "ok  " : "FAIL", what, got);
    if (!ok) ++g_fail;
}
static void moveBy(BodyShape& s, const Vec3& d) {
    for (TouchCap& c : s.cap) { c.a = c.a + d; c.b = c.b + d; }
    s.lo = s.lo + d; s.hi = s.hi + d;
}

int main() {
    HumanRig rig; rig.build();
    Pose pose; pose.init(rig.skel); pose.resetToBind(rig.skel); pose.computeWorld(rig.skel);
    BodyShape a, b;
    shapeFromPose(rig, pose, a);
    check(a.hi.y > 1.70f && a.hi.y < 1.95f, "top of the shape, m", a.hi.y);
    check(a.at(Part::HandL).a.x < 0.0f, "left hand is at -X", a.at(Part::HandL).a.x);

    b = a; moveBy(b, Vec3(0, 0, 0.22f));
    TouchContact c[8];
    int n = touchBodies(a, b, 0.0f, c, 8);
    check(n > 0, "chest to chest at 0.22 m: contacts", n);
    bool sorted = true;
    for (int i = 1; i < n; ++i) sorted = sorted && c[i - 1].depth >= c[i].depth;
    check(sorted, "deepest first", sorted);
    check(n > 0 && c[0].normal.z < -0.5f, "normal points from b into a", n ? c[0].normal.z : 0);

    const float d0 = c[0].depth;
    BodyShape a2 = a; moveBy(a2, c[0].normal * d0);
    check(nearestTouch(a2, b).depth < d0 * 0.6f, "moving a by the depth parts them", nearestTouch(a2, b).depth);

    b = a; moveBy(b, Vec3(0, 0, 2.0f));
    check(touchBodies(a, b, 0.05f, c, 8) == 0, "nothing at 2 m", 0);

    // A fist that ends the frame on the far side of the head still hits it.
    const TouchCap& h = a.at(Part::Head);
    const Vec3 mid = (h.a + h.b) * 0.5f;
    float t = 0.0f; TouchContact at;
    const bool hit = sweepBall(a, mid - Vec3(0, 0, 0.6f), mid + Vec3(0, 0, 0.6f), 0.035f, t, at);
    check(hit && at.b == Part::Head, "a fast fist cannot jump over a head", hit);
    check(std::fabs(at.depth) < 0.002f, "it is stopped on the skin, m", at.depth);
    check(!sweepBall(a, Vec3(1.5f, 1, -1), Vec3(1.5f, 1, 1), 0.035f, t, at), "a wide one misses", 0);

    std::printf(g_fail ? "%d FAILED\n" : "all ok\n", g_fail);
    return g_fail ? 1 : 0;
}
