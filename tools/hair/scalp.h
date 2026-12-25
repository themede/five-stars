#pragma once
#include "../../forge/lib/hair/grow.h"
// Skin of person `seed`, the triangles hair may grow on, metres above the hair line at every vertex.
void makeScalp(bool woman, int seed, pm::HairSkin& skin, std::vector<uint32_t>& scalp, std::vector<float>& line, hair::Marks& marks);
