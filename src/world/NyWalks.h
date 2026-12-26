// NyWalks.h - what the pavement in front of a house is laid with. In New York that is the
// business of the house's owner, so the kind changes along a block; which kinds there are
// follows from who lives there: bluestone before the row houses, dark mix with a glitter
// before the offices, old concrete worn to its gravel before the tenements.
#pragma once
#include "NyWalls.h"
#include <vector>

namespace pm {

// Flags are 1.2 m, 1.5 m in the dark mix: a change on a multiple of six cuts none of them.
constexpr float kWalkStep = 6.0f;

// Cuts [a, b] into stretches of six, twelve or eighteen metres.
inline std::vector<float> nyStretches(float a, float b, uint32_t salt) {
    std::vector<float> cut{ a };
    for (int i = (int)std::ceil((a + 3.0f) / kWalkStep); (float)i * kWalkStep < b - 3.0f;) {
        cut.push_back((float)i * kWalkStep);
        i += 1 + (int)(nywall::mix(Vec3((float)i, 0, a), salt) % 3u);
    }
    cut.push_back(b);
    return cut;
}

inline NyWall nyWalk(NyZone zone, const Vec3& block, const Vec3& at) {
    using namespace nywall;
    static constexpr Kind Pale{ NySkin::Pavement, .300f }, Old{ NySkin::WalkOld, .235f }, Dark{ NySkin::WalkDark, .125f }, Blue{ NySkin::Bluestone, .200f };
    static constexpr Kind offices[] = { Dark, Pale, Dark, Dark, Pale }, rows[] = { Blue, Old, Blue, Blue, Pale },
                          homes[] = { Old, Pale, Old, Pale, Old }, flats[] = { Pale, Old, Dark, Pale, Pale };
    const uint32_t dice = mix(at, 41) >> 7;
    const Kind k = zone == NyZone::Tower || zone == NyZone::Strip || zone == NyZone::Landmark ? offices[dice % 5u]
                 : zone == NyZone::Brownstone ? rows[dice % 5u]
                 : zone == NyZone::Midrise || zone == NyZone::Flats || zone == NyZone::Shops ? flats[dice % 5u] : homes[dice % 5u];
    const float s = k.grey * (.84f + .28f * unit(at, 42));
    return { k.skin == NySkin::Pavement ? Vec3(s, s, s * .97f) : k.skin == NySkin::Bluestone ? Vec3(s * 1.06f, s, s * .86f) : Vec3(s, s, s), k.skin };   // the sky makes a blue stone bluer
}

// The doors of the cellars: two leaves of tread plate in the pavement before a shop, each
// 74 by 112 cm, flat enough to walk over.
struct NyHatch { Vec3 at, side, aside; float worn; };
inline std::vector<NyHatch> nyHatches(const NyBlock& b) {
    std::vector<NyHatch> out;
    if (b.zone != NyZone::Midrise && b.zone != NyZone::Strip && b.zone != NyZone::Shops) return out;
    for (const CityFacade& f : b.facades) {
        if (f.kind == CityFacade::Tower || nywall::unit(f.center, 61) > .38f) continue;
        const Vec3 side(std::fabs(f.out.z), 0, std::fabs(f.out.x)), aside(std::fabs(f.out.x), 0, std::fabs(f.out.z));
        const float deep = dot(f.half, aside), wide = dot(f.half, side);
        if (wide < 2.6f) continue;
        out.push_back({ Vec3(f.center.x, .018f, f.center.z) + f.out * (deep + .80f) + side * ((nywall::unit(f.center, 62) - .5f) * (2 * wide - 3.0f)),
                        side, aside, .070f + .035f * nywall::unit(f.center, 63) });
    }
    return out;
}

} // namespace pm
