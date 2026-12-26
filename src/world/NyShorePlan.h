// =============================================================================
//  NyShorePlan.h - Halcyon Shore from above. x runs east from the end of the old
//  boardwalk, z north from the sand. Everything that must agree on a place - the
//  builders, the movers, the rides, the people, the tests - reads it here.
//
//      z -654..-636   the shops of Surf Row, and the terminus (to -598)
//      z -674..-654   Surf Row: a street without cars
//      z -798..-674   the park
//      z -824..-800   the boardwalk, 1.2 m up
//      z -900..-824   sand
// =============================================================================
#pragma once
#include "NewYork.h"

namespace pm {
namespace nyshore {

constexpr float kX0 = 2760.0f, kX1 = 3132.0f;    // the whole of it
constexpr float kWalkY = kings::kWalkY, kWalkZ0 = kings::kWalkZ0, kWalkZ1 = kings::kWalkZ1;
constexpr float kRowZ0 = -674.0f, kRowZ1 = -654.0f;    // Surf Row
constexpr float kWaterZ = kings::kBeachZ;

struct Plot {
    float x0, z0, x1, z1;
    Vec3 mid(float y = 0) const { return Vec3(.5f * (x0 + x1), y, .5f * (z0 + z1)); }
    bool has(float x, float z, float g = 0) const { return x > x0 - g && x < x1 + g && z > z0 - g && z < z1 + g; }
};

// ---- the houses, walls included ------------------------------------------------
constexpr Plot kShell{ 2768.0f, -794.0f, 2846.0f, -744.0f };    // the band shell and its lawn
constexpr Plot kSideshow{ 2770.0f, -718.0f, 2806.0f, -675.0f };
constexpr Plot kFunhouse{ 2812.0f, -718.0f, 2848.0f, -675.0f };
constexpr Plot kAquarium{ 2852.0f, -794.0f, 2934.0f, -746.0f };    // the seal pool lies in its west end
constexpr Plot kArcade{ 2856.0f, -712.0f, 2934.0f, -675.0f };
constexpr Plot kPalace{ 2958.0f, -694.0f, 2994.0f, -675.0f };    // Kaspar Franks
constexpr Plot kGhost{ 2992.0f, -752.0f, 3028.0f, -724.0f };
constexpr Plot kDodgems{ 3036.0f, -750.0f, 3066.0f, -728.0f };
constexpr Plot kTerminus{ 2990.0f, -654.0f, 3078.0f, -598.0f };
constexpr Plot kClams{ 3098.0f, -796.0f, 3128.0f, -778.0f };    // The Half Shell, its floor level with the boardwalk
constexpr Plot kPlayground{ 3098.0f, -770.0f, 3130.0f, -712.0f };
constexpr Plot kFlume{ 2958.0f, -797.0f, 3090.0f, -769.0f };
constexpr Plot kLittle{ 3070.0f, -752.0f, 3094.0f, -722.0f };    // the children's railway
constexpr float kGateX = 2946.0f;                                // the way in from Surf Row, and on to the sea
constexpr float kGateHalf = 9.0f;

// ---- the rides that stand on a point --------------------------------------------
const Vec3 kCups(2970.0f, 0, -738.0f);
constexpr int kTables = 3, kCupsEach = 4;

// ---- the midway: stalls back to back between the palace and the playground ---------
enum class Stall : int { Rings = 0, Gallery, Pistols, Striker, Bottles, Hoops, Count };
struct StallAt {
    Stall game;
    Vec3 at;
    float yaw, half;
    const char* name;
    int cents;
};    // the counter's middle, where it looks, half its width
constexpr int kStalls = (int)Stall::Count;
const StallAt& stallAt(Stall s);

constexpr float kMidwayZ = -707.0f;    // the middle of the row of stalls

// The bed as Water::bedHeight has it (KingsBeach.cpp draws the sand to x = 3300).
inline float sandAt(float z) {
    const float d = kWaterZ - z;
    return d <= 0 ? 0.0f : -11.0f * (1.0f - std::exp(-d / kings::kBeachLen));
}
// How bright the sand is: dry, then dark where the waves reach it, darker under water.
inline float sandWet(float z) {
    return z > -890 ? 1.0f : z > -902 ? 1.0f - .38f * (-890 - z) / 12.0f : z > -960 ? .62f : std::max(.45f, .62f - .17f * (-960 - z) / 60.0f);
}
}    // namespace nyshore
}    // namespace pm
