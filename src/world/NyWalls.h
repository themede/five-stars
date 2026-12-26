// NyWalls.h - what a house of New York is faced with. The layout throws its dice for a red
// brick, a pressed one or limestone, as it always did, and nothing in the city moves; here
// that is turned into the kind of wall the street would really have. A block keeps to three
// kinds, because one builder put up half a street at a time, and because every kind is a
// draw call of its own.
#pragma once
#include "NewYork.h"
#include <cmath>
#include <cstdint>

namespace pm {

struct NyWall { Vec3 tint; NySkin skin; };

namespace nywall {

// The tile of a kind has its own colour, so what the house adds is a grey: how bright the
// tile is on the average. Count means "as the dice fell".
struct Kind { NySkin skin; float grey; };
inline constexpr Kind Was{ NySkin::Count, 0 }, Burnt{ NySkin::BrickBurnt, .080f }, Orange{ NySkin::BrickOrange, .235f },
                      White{ NySkin::BrickWhite, .434f }, Iron{ NySkin::BrickIron, .052f }, Roman{ NySkin::BrickRoman, .227f },
                      Grey{ NySkin::Granite, .261f }, Red{ NySkin::RedGranite, .063f }, Terra{ NySkin::Terracotta, .445f },
                      Trav{ NySkin::Travertine, .400f }, Board{ NySkin::BoardConcrete, .265f }, Stones{ NySkin::Pebbled, .253f };

inline uint32_t mix(const Vec3& at, uint32_t salt) {
    uint32_t h = (uint32_t)(int)std::lround(at.x * 4) * 73856093u ^ (uint32_t)(int)std::lround(at.z * 4) * 19349663u ^ salt * 83492791u;
    h ^= h >> 15; h *= 2246822519u; h ^= h >> 13; h *= 3266489917u;
    return h ^ h >> 16;
}
inline float unit(const Vec3& at, uint32_t salt) { return (float)(mix(at, salt) >> 8) / 16777215.0f; }

template<int N> inline NyWall from(const Kind (&all)[N], const NyWall& was, const Vec3& block, const Vec3& at) {
    const Kind k = all[mix(block, 11u + mix(at, 5) % 3u) % (uint32_t)N];
    if (k.skin == NySkin::Count) return was;
    const float tone = .88f + .26f * unit(at, 21), warm = .05f * (unit(at, 22) - .5f);
    return { Vec3(1 + warm, 1, 1 - warm) * (k.grey * tone), k.skin };
}

} // namespace nywall

// `was`: what the dice said. `block`, `at`: the middle of the block and of the lot.
inline NyWall nyWall(NyZone zone, const NyWall& was, const Vec3& block, const Vec3& at) {
    using namespace nywall;
    if (was.skin == NySkin::Metal || was.skin == NySkin::Brownstone) return was;
    if (was.skin == NySkin::Stone) {
        static constexpr Kind high[] = { Was, Terra, Trav, Was, Terra, Grey, Stones }, low[] = { Was, Terra, Board, Terra, Stones, Grey };
        return zone == NyZone::Tower ? from(high, was, block, at) : from(low, was, block, at);
    }
    static constexpr Kind row[] = { Was, Burnt, Orange, Was, Burnt, Orange, Burnt, Roman };
    static constexpr Kind flats[] = { Was, White, Roman, Orange, Iron, Burnt, White, Roman };
    static constexpr Kind works[] = { Was, Burnt, Orange, Burnt, Board };
    if (zone == NyZone::Warehouse) return from(works, was, block, at);
    return zone == NyZone::Midrise || zone == NyZone::Tower ? from(flats, was, block, at) : from(row, was, block, at);
}

// A tower stands on granite more often than not: what the first floors are faced with.
inline NyWall nyFoot(const NyWall& shaft, const Vec3& at) {
    using namespace nywall;
    if (shaft.skin == NySkin::Metal || unit(at, 31) < .35f) return shaft;
    const Kind k = shaft.skin == NySkin::Travertine ? Trav : unit(at, 32) < .45f ? Red : Grey;
    return { Vec3(1, 1, 1) * (k.grey * (.9f + .2f * unit(at, 33))), k.skin };
}

// What lies on a flat roof under everything that stands there: tarred felt, the same felt
// painted silver against the sun, or on the larger ones river gravel.
inline NyWall nyRoof(const NyBox& x) {
    const float d = nywall::unit(x.center, 71), w = .9f + .2f * nywall::unit(x.center, 72);
    if (x.half.x > 9.0f && x.half.z > 9.0f && d < .45f) return { Vec3(1, 1, 1) * (.200f * w), NySkin::Ballast };
    if (d > .74f) return { Vec3(1, 1, 1) * (.300f * w), NySkin::SilverRoof };
    return { Vec3(.115f, .115f, .12f), NySkin::Roofing };
}

// What a wooden house is boarded with: the first boards, what was nailed over them in the
// forties, or what was hung over that in the eighties; some were rendered instead. All are
// near white, the paint is the tint.
inline NySkin nySiding(const Vec3& at) {
    const float d = nywall::unit(at, 51);
    return d < .38f ? NySkin::Clapboard : d < .62f ? NySkin::Shingles : d < .84f ? NySkin::Vinyl : NySkin::Stucco;
}

} // namespace pm
