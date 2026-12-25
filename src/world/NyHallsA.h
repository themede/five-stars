// NyHallsA.h - the insides of the five landmarks of NyLandmarksA: a station with
// its trains, a library, two lobbies with something at the top of the lift, and
// a glass one with a gallery and a cafe. Each is called from its building with the
// building's Site, and lays the building's solids too: the mass less its rooms.
#pragma once
#include "NyLandmarksAKit.h"

namespace pm { namespace nya {
void terminalHalls(Site& s);
void libraryHalls(Site& s);
void spireHalls(Site& s);
void crownHalls(Site& s);
void plazaHalls(Site& s);
} }
