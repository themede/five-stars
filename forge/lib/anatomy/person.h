// person.h - all regions put together in the one right order. Owner: the lead session.
#pragma once
#include "anatomy.h"
#include "skull.h"
#include "trunk.h"
#include "arm.h"
#include "leg.h"
#include "face.h"
#include "skin.h"
namespace anat {
enum Region { kAll = 0, kSkull, kTrunk, kArm, kLeg, kFace };
// region: kAll, or one alone while it is being worked on (a face brings its skull).
inline Body person(const Who& w, int region = kAll) {
    Body b; b.who = w; b.rig.build(); landmarks(b);
    auto on = [&](int r) { return region == kAll || region == r || (region == kFace && r == kSkull); };
    if (on(kSkull)) skull::bones(b);
    if (on(kTrunk)) trunk::bones(b);
    if (on(kArm)) arm::bones(b);
    if (on(kLeg)) leg::bones(b);
    if (on(kSkull)) skull::muscles(b);
    if (on(kTrunk)) trunk::muscles(b);
    if (on(kArm)) arm::muscles(b);
    if (on(kLeg)) leg::muscles(b);
    if (on(kFace)) face::soft(b);
    return b;
}
} // namespace anat
