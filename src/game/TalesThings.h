// TalesThings.h - the models of what the side stories leave about, see TalesProps.h.
#pragma once
#include "Tales.h"
#include "../world/NyDetail.h"

namespace pm {
// In its own space: on the ground at the origin, its front to +z. A marker hangs from there up.
void taleModel(TaleThing t, NyPart& out);
}
