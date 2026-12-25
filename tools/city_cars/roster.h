// roster.h - the order matches CarKind only by name
#pragma once
#include "cars.h"
struct RosterEntry { std::string name; std::function<void(Design&)> sheet; };
inline std::vector<RosterEntry> roster() { return { { "sedan", sheetSedan } }; }
