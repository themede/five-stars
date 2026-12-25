// SoulKnownFrom.h - the two hundred of MindsRegulars become residents like everybody else:
// the bench, the bar and the hour stay theirs, the rest is up to them.
#pragma once
#include <vector>
#include "Soul.h"
#include "MindsPlaces.h"

namespace pm {
class MindsRegulars;
std::vector<SoulKnown> soulsKnownFrom(const MindsRegulars& r, const MindsPlaces& places);
} // namespace pm
