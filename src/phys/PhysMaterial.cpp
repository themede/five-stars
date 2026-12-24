#include "PhysMaterial.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace pm {

// First figures, order of magnitude from handbooks and memory: the props
// session owns this table and checks them (docs/physics/SOURCE.md).
static const PhysMaterial kMat[(int)PhysMat::Count] = {
    // name        kg/m^3   mu     e      roll    J/m^2     Pa       style                 sound
    { "default",   1000.f, 0.60f, 0.10f, 0.005f,  1000.f, 5.0e6f, BreakStyle::None,     MatSound::Hard },
    { "asphalt",   2350.f, 0.80f, 0.10f, 0.005f,   200.f, 1.5e6f, BreakStyle::Crumble,  MatSound::Hard },
    { "concrete",  2400.f, 0.70f, 0.12f, 0.004f,   120.f, 3.0e6f, BreakStyle::Crumble,  MatSound::Hard },
    { "brick",     1900.f, 0.68f, 0.12f, 0.004f,    60.f, 1.5e6f, BreakStyle::Crumble,  MatSound::Hard },
    { "stone",     2600.f, 0.65f, 0.15f, 0.004f,   100.f, 8.0e6f, BreakStyle::Crumble,  MatSound::Hard },
    { "ceramic",   2300.f, 0.45f, 0.20f, 0.003f,    30.f, 3.0e7f, BreakStyle::Shatter,  MatSound::Glass },
    { "dirt",      1600.f, 0.75f, 0.02f, 0.020f,     0.f, 0.0f,   BreakStyle::None,     MatSound::Soft },
    { "sand",      1600.f, 0.65f, 0.00f, 0.040f,     0.f, 0.0f,   BreakStyle::None,     MatSound::Soft },
    { "grass",     1300.f, 0.55f, 0.05f, 0.020f,     0.f, 0.0f,   BreakStyle::None,     MatSound::Soft },
    { "snow",       300.f, 0.25f, 0.00f, 0.050f,     0.f, 0.0f,   BreakStyle::None,     MatSound::Soft },
    { "ice",        917.f, 0.04f, 0.10f, 0.002f,     2.f, 1.0e6f, BreakStyle::Shatter,  MatSound::Glass },
    { "wood",       650.f, 0.50f, 0.25f, 0.004f, 10000.f, 4.0e7f, BreakStyle::Splinter, MatSound::Wood },
    { "plank",      500.f, 0.50f, 0.25f, 0.004f,  6000.f, 3.0e7f, BreakStyle::Splinter, MatSound::Wood },
    { "chipboard",  680.f, 0.45f, 0.15f, 0.004f,   600.f, 1.2e7f, BreakStyle::Splinter, MatSound::Wood },
    { "cardboard",  150.f, 0.45f, 0.05f, 0.010f,  5000.f, 5.0e6f, BreakStyle::Tear,     MatSound::Cardboard },
    { "paper",      700.f, 0.40f, 0.00f, 0.010f,  8000.f, 3.0e7f, BreakStyle::Tear,     MatSound::Soft },
    { "steel",     7850.f, 0.45f, 0.30f, 0.002f, 1.5e5f,  3.5e8f, BreakStyle::Tear,     MatSound::Metal },
    { "sheet",     7850.f, 0.45f, 0.20f, 0.002f, 1.5e5f,  2.8e8f, BreakStyle::Tear,     MatSound::SheetMetal },
    { "iron",      7200.f, 0.45f, 0.25f, 0.002f, 5000.f,  2.0e8f, BreakStyle::Shatter,  MatSound::Metal },
    { "aluminium", 2700.f, 0.45f, 0.25f, 0.002f, 3.0e4f,  2.4e8f, BreakStyle::Tear,     MatSound::SheetMetal },
    { "chain",     7850.f, 0.40f, 0.05f, 0.010f, 1.5e5f,  3.5e8f, BreakStyle::Tear,     MatSound::Metal },
    { "glass",     2500.f, 0.35f, 0.15f, 0.002f,     8.f, 4.0e7f, BreakStyle::Shatter,  MatSound::Glass },
    { "tempered",  2500.f, 0.35f, 0.15f, 0.002f,     8.f, 1.2e8f, BreakStyle::Dice,     MatSound::Glass },
    { "plastic",   1050.f, 0.35f, 0.40f, 0.003f,  5000.f, 4.0e7f, BreakStyle::Tear,     MatSound::Plastic },
    { "rubber",    1150.f, 0.95f, 0.65f, 0.010f, 1.0e4f,  1.5e7f, BreakStyle::Tear,     MatSound::Rubber },
    { "foam",        30.f, 0.55f, 0.20f, 0.010f,   300.f, 2.0e5f, BreakStyle::Tear,     MatSound::Soft },
    { "cloth",      400.f, 0.50f, 0.00f, 0.030f,  8000.f, 2.0e7f, BreakStyle::Tear,     MatSound::Soft },
    { "flesh",     1050.f, 0.60f, 0.05f, 0.020f,  2000.f, 1.0e6f, BreakStyle::Tear,     MatSound::Flesh },
    { "foliage",    300.f, 0.50f, 0.05f, 0.050f,   500.f, 1.0e6f, BreakStyle::Tear,     MatSound::Soft },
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
    return std::sqrt(physMaterial(a).friction * physMaterial(b).friction);
}

// The livelier one bounces; sand and dirt take half of it.
float physRestitution(PhysMat a, PhysMat b) {
    const float ea = physMaterial(a).restitution, eb = physMaterial(b).restitution;
    return std::max(ea, eb) * (std::min(ea, eb) > 0.0f ? 1.0f : 0.5f);
}

} // namespace pm
