#include "PhysMaterial.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace pm {

// Where the figures are from (docs/physics/props.md lists the pages and what
// each of them says, row by row):
//   density      engineeringtoolbox.com, solids and wood tables
//   friction     the same site's friction table; University of Florida design
//                lab (rubber, plastic); chosen so that the geometric mean of
//                two rows lands inside the published range for the pair, and
//                sliding rather than starting friction, which the solver has
//                only one of
//   restitution  a ball or a pebble of it on concrete: balls dropped 92 cm,
//                hypertextbook.com/facts/2006/restitution.shtml
//   breakEnergy  K^2 / E from fracture toughness where there is one; wood
//                across the grain is about 100 times wood along it
//                (Jeronimidis), and along it 220 (spruce) to 660 (birch)
//   strength     tension: engineeringtoolbox.com strength tables; wood is
//                bending strength with the knots left in
static const PhysMaterial kMat[(int)PhysMat::Count] = {
    // name        kg/m^3   mu     e      roll     J/m^2     Pa       style                 sound
    { "default",   1000.f, 0.60f, 0.20f, 0.005f,  1000.f, 5.0e6f, BreakStyle::None,     MatSound::Hard },
    { "asphalt",   2360.f, 0.85f, 0.30f, 0.004f,   200.f, 1.5e6f, BreakStyle::Crumble,  MatSound::Hard },
    { "concrete",  2400.f, 0.80f, 0.40f, 0.002f,   120.f, 2.5e6f, BreakStyle::Crumble,  MatSound::Hard },
    { "brick",     1900.f, 0.75f, 0.35f, 0.003f,    60.f, 2.0e6f, BreakStyle::Crumble,  MatSound::Hard },
    { "stone",     2700.f, 0.65f, 0.50f, 0.002f,    80.f, 5.0e6f, BreakStyle::Crumble,  MatSound::Hard },
    { "ceramic",   2400.f, 0.45f, 0.55f, 0.002f,    20.f, 3.5e7f, BreakStyle::Shatter,  MatSound::Glass },
    { "dirt",      1600.f, 0.65f, 0.05f, 0.018f,     0.f, 0.0f,   BreakStyle::None,     MatSound::Soft },
    { "sand",      1550.f, 0.60f, 0.00f, 0.040f,     0.f, 0.0f,   BreakStyle::None,     MatSound::Soft },
    { "grass",     1300.f, 0.50f, 0.05f, 0.010f,     0.f, 0.0f,   BreakStyle::None,     MatSound::Soft },
    { "snow",       300.f, 0.20f, 0.00f, 0.050f,     0.f, 0.0f,   BreakStyle::None,     MatSound::Soft },
    { "ice",        917.f, 0.03f, 0.30f, 0.001f,     2.f, 1.0e6f, BreakStyle::Shatter,  MatSound::Glass },
    { "wood",       700.f, 0.45f, 0.60f, 0.003f, 15000.f, 6.0e7f, BreakStyle::Splinter, MatSound::Wood },
    { "plank",      480.f, 0.45f, 0.50f, 0.003f, 10000.f, 4.0e7f, BreakStyle::Splinter, MatSound::Wood },
    { "chipboard",  680.f, 0.42f, 0.35f, 0.003f,   600.f, 1.5e7f, BreakStyle::Splinter, MatSound::Wood },
    { "cardboard",  140.f, 0.45f, 0.10f, 0.010f,  5000.f, 5.0e6f, BreakStyle::Tear,     MatSound::Cardboard },
    { "paper",      800.f, 0.40f, 0.05f, 0.010f,  8000.f, 3.0e7f, BreakStyle::Tear,     MatSound::Soft },
    { "steel",     7820.f, 0.45f, 0.60f, 0.001f, 1.5e5f,  4.0e8f, BreakStyle::Tear,     MatSound::Metal },
    { "sheet",     7820.f, 0.45f, 0.40f, 0.002f, 1.5e5f,  3.0e8f, BreakStyle::Tear,     MatSound::SheetMetal },
    { "iron",      7200.f, 0.40f, 0.55f, 0.001f, 3000.f,  2.0e8f, BreakStyle::Shatter,  MatSound::Metal },
    { "aluminium", 2700.f, 0.45f, 0.45f, 0.002f, 1.5e4f,  2.4e8f, BreakStyle::Tear,     MatSound::SheetMetal },
    { "chain",     7820.f, 0.45f, 0.10f, 0.010f, 1.5e5f,  4.0e8f, BreakStyle::Tear,     MatSound::Metal },
    { "glass",     2500.f, 0.40f, 0.65f, 0.001f,     8.f, 4.0e7f, BreakStyle::Shatter,  MatSound::Glass },
    { "tempered",  2500.f, 0.40f, 0.65f, 0.001f,     8.f, 1.2e8f, BreakStyle::Dice,     MatSound::Glass },
    { "plastic",   1050.f, 0.28f, 0.65f, 0.002f,  5000.f, 4.0e7f, BreakStyle::Tear,     MatSound::Plastic },
    { "rubber",    1150.f, 0.80f, 0.75f, 0.003f, 1.0e4f,  1.5e7f, BreakStyle::Tear,     MatSound::Rubber },
    { "foam",        25.f, 0.50f, 0.40f, 0.010f,   300.f, 2.0e5f, BreakStyle::Tear,     MatSound::Soft },
    { "cloth",      400.f, 0.45f, 0.05f, 0.030f,  8000.f, 2.0e7f, BreakStyle::Tear,     MatSound::Soft },
    { "flesh",     1050.f, 0.55f, 0.10f, 0.020f,  2000.f, 1.0e6f, BreakStyle::Tear,     MatSound::Flesh },
    { "foliage",    300.f, 0.45f, 0.05f, 0.050f,   500.f, 1.0e6f, BreakStyle::Tear,     MatSound::Soft },
};

const PhysMaterial& physMaterial(PhysMat m) {
    return kMat[(int)m < (int)PhysMat::Count ? (int)m : 0];
}

int physMaterialIndex(const char* name) {
    for (int i = 0; i < (int)PhysMat::Count; ++i)
        if (std::strcmp(kMat[i].name, name) == 0) return i;
    return -1;
}

float physFriction(PhysMat a, PhysMat b) {
    // Ice and snow shear or melt at their own surface: what lies on them
    // hardly matters, except rubber, which grips.
    for (int k = 0; k < 2; ++k) {
        if (a == PhysMat::Ice) return b == PhysMat::Rubber ? 0.15f : b == PhysMat::Ice ? 0.03f : 0.05f;
        std::swap(a, b);
    }
    for (int k = 0; k < 2; ++k) {
        if (a == PhysMat::Snow) return b == PhysMat::Rubber ? 0.30f : 0.15f;
        std::swap(a, b);
    }
    // Rubber takes the shape of what it is pressed on: 0.7 to 0.95 on dry
    // wood, where the mean of the two would say 0.6.
    for (int k = 0; k < 2; ++k) {
        if (a == PhysMat::Rubber && (b == PhysMat::Wood || b == PhysMat::Plank || b == PhysMat::Chipboard)) return 0.80f;
        std::swap(a, b);
    }
    return std::sqrt(physMaterial(a).friction * physMaterial(b).friction);
}

float physGive(PhysMat m) {
    switch (m) {
    case PhysMat::Grass:   return 0.60f;
    case PhysMat::Dirt:    return 0.45f;
    case PhysMat::Foam:
    case PhysMat::Flesh:
    case PhysMat::Foliage: return 0.40f;
    case PhysMat::Cardboard:
    case PhysMat::Cloth:
    case PhysMat::Paper:   return 0.30f;
    case PhysMat::Chain:   return 0.20f;
    case PhysMat::Sand:    return 0.10f;
    case PhysMat::Snow:    return 0.05f;
    default:               return 1.0f;
    }
}

float physRestitution(PhysMat a, PhysMat b) {
    // Rubber, foam and the rest are the spring themselves: as the bouncing
    // thing they give what their row says, as the floor they take their share.
    const float ea = physMaterial(a).restitution, eb = physMaterial(b).restitution;
    if (ea == eb) return ea * std::min(physGive(a), physGive(b));
    return ea > eb ? ea * physGive(b) : eb * physGive(a);
}

} // namespace pm
