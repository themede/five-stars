// NyShoreSpots.cpp - see NyShoreSpots.h.
#include "NyShoreSpots.h"
#include "NyShoreKit.h"
#include "NyShoreStalls.h"

namespace pm {
using namespace nyshore;
const char* shoreDoesName(ShoreDoes d) {
    static const char* const n[(int)ShoreDoes::Count] = { "sunbather", "bather", "volleyball player", "stroller", "one in a queue", "one who sits",
        "one who eats", "player", "watcher", "seller", "waiter", "lifeguard", "performer", "one at the rail" };
    return n[(int)d];
}
const std::vector<ShoreSpot>& shoreSpots() {
    static const std::vector<ShoreSpot> all = [] {
        std::vector<ShoreSpot> v;
        uint32_t rng = 0x5907u;
        const float west = -HALF_PI, east = HALF_PI, south = PI, north = 0;
        auto put = [&](const Vec3& p, float yaw, ShoreDoes d, float from, float to, float share, float sit = 0) {
            v.push_back({ p, yaw, d, from, to, share, sit });
        };
        // The beach: beside the towels one lies, in the shallows one stands and shrieks.
        for (int i = 0; i < 150; ++i) {
            const Vec3 p(pick(rng, 2895, 3122), 0, pick(rng, -889, -835));
            if (std::fabs(p.x - 2990) < 12 && std::fabs(p.z + 846) < 8) continue;
            if (std::fabs(p.x - 3084) < 12 && std::fabs(p.z + 846) < 8) continue;
            if (std::fabs(p.x - kGateX) < 3 || std::fabs(p.x - 3010) < 4) continue;
            bool hut = false;
            for (float x : { 2925.0f, 3040.0f, 3106.0f }) hut = hut || (std::fabs(p.x - x) < 4 && p.z < -872);
            if (hut || (std::fabs(p.x - 2963) < 8 && p.z > -839)) continue;
            put(p, pick(rng, 0, TWO_PI), i % 4 ? ShoreDoes::Sunbathe : ShoreDoes::Sit, 10, 18.5f, .7f);
        }
        for (int i = 0; i < 40; ++i) {
            const float z = pick(rng, -918, -906);
            const float x = i < 20 ? pick(rng, 2894, 3004) : pick(rng, 3016, 3120);
            put(Vec3(x, sandAt(z), z), pick(rng, 0, TWO_PI), ShoreDoes::Bathe, 11, 18, .55f);
        }
        for (float cx : { 2990.0f, 3084.0f })
            for (int i = 0; i < 8; ++i)
                put(Vec3(cx + (i < 4 ? -1.0f : 1.0f) * (i % 2 ? 2.4f : 5.8f), 0, -846 + (i % 4 < 2 ? -2.0f : 2.0f)), i < 4 ? east : west,
                    ShoreDoes::Volley, 11, 19, .8f);
        for (float x : { 2925.0f, 3040.0f, 3106.0f }) put(Vec3(x + 3.4f, 0, -884), south, ShoreDoes::Guard, 10, 18, 1);
        // The boardwalk: at the rail, looking at the sea; in the shelters, out of the wind.
        for (float x = 2766; x < 3126; x += 6.1f) {
            bool stair = false;
            for (float g : { 2776.0f, 2836.0f, 2896.0f, 2946.0f, 3000.0f, 3060.0f, 3118.0f }) stair = stair || std::fabs(x - g) < 5.6f;
            if (!stair) put(Vec3(x, kWalkY, kWalkZ0 + .75f), south + pick(rng, -.5f, .5f), ShoreDoes::Lean, 9, 24, .35f);
        }
        for (float x : { 2812.0f, 2920.0f, 3034.0f })
            for (float d : { -1.0f, 1.0f })
                for (float a : { -3.4f, -.4f, 2.6f })
                    put(Vec3(x + a * d, kWalkY, kWalkZ0 + 6.6f + d * 1.25f), d > 0 ? north : south, ShoreDoes::Sit, 8, 23, .5f, .46f);
        // Rows before the shell, in the evening mostly; the band itself.
        for (int row = 0; row < 7; ++row)
            for (int i = 0; i < 12; ++i) {
                const float z = -769 + (i < 6 ? -1.0f : 1.0f) * (1.4f + 1.45f * (float)(i % 6));
                put(Vec3(2793.8f + 3.4f * (float)row, 0, z), west, ShoreDoes::Sit, 18.5f, 23, .6f, .46f);
            }
        for (int i = 0; i < 9; ++i) {
            const float a = lerpf(-1.0f, 1.0f, (float)i / 8);
            put(Vec3(2781.0f - 1.4f - 3.4f * std::cos(a) + (float)(i % 2) * .5f + .9f, 1.0f, -769 - 5.2f * std::sin(a)), east, ShoreDoes::Perform,
                19.5f, 22.5f, 1);
        }
        // Queues, one behind the other, at every gate; whoever takes the money.
        for (int r = 0; r < kRides; ++r) {
            const RideInfo& g = rideInfo((Ride)r);
            const Vec3 to = r == (int)Ride::Cups     ? Vec3(.35f, 0, 1)
                            : r == (int)Ride::Little ? Vec3(-.6f, 0, 1)
                            : r == (int)Ride::Flume  ? Vec3(-.6f, 0, -1)
                            : r == (int)Ride::Ghost  ? Vec3(-.15f, 0, 1)
                                                     : Vec3(.2f, 0, 1),
                       way = normalize(to);
            for (int i = 0; i < 7; ++i) {
                const Vec3 p = g.gate + way * (2.4f + .85f * (float)i);
                const float y = r == (int)Ride::Flume ? kWalkY : 0.0f;
                put(Vec3(p.x, y, p.z), std::atan2(-way.x, -way.z), ShoreDoes::Queue, 11, 23, .8f - .09f * (float)i);
            }
        }
        // At the stalls: the one who runs it, two who play, some who know better.
        for (int i = 0; i < kStalls; ++i) {
            const Stall s = (Stall)i;
            const StallAt& a = stallAt(s);
            if (s != Stall::Striker) put(stallPoint(s, Vec3(a.half - 1.0f, .03f, -1.0f)), a.yaw, ShoreDoes::Sell, 11, 24, 1);
            else put(stallPoint(s, Vec3(-1.9f, 0, .2f)), a.yaw, ShoreDoes::Sell, 11, 24, 1);
            for (int k = 0; k < 2; ++k)
                if (s != Stall::Pistols)
                    put(stallPoint(s, Vec3((k ? 1.0f : -1.0f) * std::min(a.half * .5f, 1.2f), 0, s == Stall::Striker ? 1.6f : .75f)), a.yaw + PI,
                        ShoreDoes::Play, 11, 23.5f, .45f);
            for (int k = 0; k < 4; ++k)
                put(stallPoint(s, Vec3(-1.8f + 1.2f * (float)k, 0, 3.0f + .4f * (float)(k % 2))), a.yaw + PI + pick(rng, -.3f, .3f), ShoreDoes::Watch,
                    12, 23.5f, .3f);
        }
        for (float x = 2965; x < 3013; x += 11.8f) {
            put(Vec3(x, 0, -702.0f), north, ShoreDoes::Sell, 10, 24, 1);
            for (int k = 0; k < 3; ++k) put(Vec3(x + .3f * (float)k, 0, -699.4f + .8f * (float)k), south, ShoreDoes::Queue, 11, 23, .45f);
        }
        // Kaspar's: four cooks, a crowd at the hatches, more at the high tables.
        for (float x : { -7.0f, 7.0f })
            for (float e : { -2.0f, 1.6f }) {
                put(Vec3(2976 - x - e, 0, -679.6f), north, ShoreDoes::Serve, 10, 2, 1);
                for (int k = 0; k < 2; ++k)
                    put(Vec3(2976 - x - e - .5f * (float)k, 0, -673.6f + .8f * (float)k), south, ShoreDoes::Queue, 11, 1, .65f);
            }
        for (int i = 0; i < 9; ++i) put(Vec3(2976 + 14.0f - 3.5f * (float)i + .75f, 0, -686), west, ShoreDoes::Eat, 11, 1, .55f);
        for (float x : { -12.0f, -9.0f, 9.0f, 12.0f })
            for (float z : { -3.0f, -8.0f, -13.0f })
                put(Vec3(3113 - x + .9f, kWalkY, -796 - z - .35f), z > -5 ? south : west, ShoreDoes::Eat, 12, 23.5f, .5f, .47f);
        put(Vec3(3113, kWalkY, -789.8f), south, ShoreDoes::Serve, 11, 24, 1);
        put(Vec3(3110, kWalkY, -789.8f), south, ShoreDoes::Serve, 17, 23, .8f);
        // The aquarium: before each tank, round the rays, along the seals' wall.
        for (float x : { 2893.0f, 2904.0f, 2915.0f, 2926.0f })
            for (int k = 0; k < 3; ++k)
                put(Vec3(x - 1.4f + 1.4f * (float)k, 0, -789.5f + .5f * (float)(k & 1)), south, ShoreDoes::Watch, 10, 19, .45f);
        for (float x : { 2893.0f, 2926.0f })
            for (int k = 0; k < 3; ++k)
                put(Vec3(x - 1.2f + 1.2f * (float)k, 0, -750.4f - .5f * (float)(k & 1)), north, ShoreDoes::Watch, 10, 19, .45f);
        for (int i = 0; i < 7; ++i) {
            const float a = .9f * (float)i;
            put(Vec3(2892, 0, -770) + nykit::heading(a) * 3.55f, a + PI, ShoreDoes::Watch, 10, 19, .5f);
        }
        for (int i = 0; i < 12; ++i) put(Vec3(2858 + 1.7f * (float)i, 0, -753.6f), south, ShoreDoes::Watch, 10, 20, i % 3 ? .35f : .7f);
        put(Vec3(2869, 0, -752.9f), south, ShoreDoes::Guard, 10.8f, 11.4f, 1);
        // Pennyland: at the machines, backs to the aisle; the desk; the sideshow's house and its talker.
        for (int c = 0; c < 6; ++c)
            for (int row = 0; row < 3; ++row)
                for (int e = 0; e < 2; ++e)
                    for (int k = 0; k < 2; ++k) {
                        if (c == 5 && row == 2) continue;
                        const float x = -32.0f + 12.8f * (float)c, z = -7.0f - 11.5f * (float)row;
                        put(Vec3(2895 - (x - .9f + 1.8f * (float)k), 0, -712 - (z + (e ? -2.5f : 2.5f))), e ? south : north, ShoreDoes::Play, 12, 1,
                            .42f);
                    }
        put(Vec3(2929.9f, 0, -682.9f), west, ShoreDoes::Sell, 11, 1, 1);
        for (int row = 0; row < 7; ++row)
            for (float x : { -7.7f, -3.4f, 3.4f, 7.7f })
                put(Vec3(2788 + x, 0, -675 - 10.5f - 2.4f * (float)row - .75f), south, ShoreDoes::Sit, 13, 23, .4f, .46f);
        put(Vec3(2784.8f, 0, -671.6f), north, ShoreDoes::Sell, 13, 23, 1);
        // Surf Row: someone behind each counter is the shop's own affair (Shops.h); here those before the windows, and under the clock.
        for (float x = 2766; x < 2986; x += 14.3f) put(Vec3(x, 0, -656.4f), north + pick(rng, -.3f, .3f), ShoreDoes::Watch, 9, 21, .4f);
        for (int i = 0; i < 6; ++i) put(Vec3(3029 + 2.0f * (float)i, 0, -645.0f), pick(rng, 0, TWO_PI), ShoreDoes::Watch, 7, 24, .4f);
        for (float x : { -6.0f, -2.0f, 2.0f, 6.0f }) put(Vec3(3114 + x, 0, -755.2f + .2f * x), south, ShoreDoes::Watch, 10, 18, .4f);    // parents
        return v;
    }();
    return all;
}
const std::vector<ShoreLane>& shoreLanes() {
    static const std::vector<ShoreLane> all{
        { { { 2756, 1.2f, -806.5f }, { 2850, 1.2f, -806.8f }, { 2946, 1.2f, -806.5f }, { 3060, 1.2f, -806.8f }, { 3098, 1.2f, -806.5f } }, 1.0f,
            1.6f },
        { { { 2946, 0, -661 }, { 2946, 0, -690 }, { 2946, 0, -742 }, { 2946, 0, -795 } }, 2.0f, 2.2f },
        { { { 2946, 0, -714.5f }, { 2990, 0, -714.6f }, { 3027, 0, -714.6f } }, 1.0f, 2.6f },
        { { { 2946, 0, -697 }, { 2985, 0, -696.8f }, { 3024, 0, -697 } }, 1.0f, 1.6f },
        { { { 2946, 0, -741 }, { 2900, 0, -741.5f }, { 2850, 0, -741.5f }, { 2790, 0, -741.6f } }, .8f, 1.1f },
        { { { 2946, 0, -725 }, { 2895, 0, -723 }, { 2850, 0, -723 }, { 2790, 0, -723 } }, 1.0f, 1.0f },
        { { { 2946, 0, -765 }, { 3000, 0, -760 }, { 3060, 0, -759.5f }, { 3094, 0, -758 }, { 3096, 0, -715 }, { 3060, 0, -712 }, { 3029, 0, -712 } },
            .7f, .9f },
        { { { 2764, 0, -661 }, { 2850, 0, -661.5f }, { 2946, 0, -661 }, { 3040, 0, -661.5f }, { 3126, 0, -661 } }, 1.2f, 2.0f },
        { { { 2946, 0, -829 }, { 2946, 0, -860 }, { 2948, 0, -895 } }, 1.0f, 1.0f },
        { { { 2896, 0, -897 }, { 2946, 0, -897.5f }, { 3003, 0, -897 } }, .8f, .8f },
    };
    return all;
}
void shoreSeats(Ride r, double t, std::vector<ShoreSeat>& out, int but) {
    out.clear();
    const RideInfo& info = rideInfo(r);
    const int row = r == Ride::Cups ? 3 : r == Ride::Dodgems ? 1 : r == Ride::Flume ? 4 : 2;
    const double cycle = r == Ride::Cups      ? kCupRounds.cycle
                         : r == Ride::Dodgems ? kDodgemCycle
                         : r == Ride::Ghost   ? corridors().period()
                         : r == Ride::Flume   ? channel().period()
                                              : littleTrack().period();
    const float dwell = r == Ride::Cups      ? kCupRounds.still
                        : r == Ride::Dodgems ? kDodgemStill
                        : r == Ride::Ghost   ? corridors().dwell()
                        : r == Ride::Flume   ? channel().dwell()
                                             : littleTrack().dwell();
    for (int i = 0; i < info.seats; ++i) {
        if (but >= 0 && i / row == but / row) continue;
        // Who sits here changes when this seat's car comes home: the round is told by the moment it leaves.
        const float left = seatLeft(r, t, i);
        const double away = left >= 0 ? t + left : t - left + dwell - cycle;
        const int64_t lap = (int64_t)std::floor((away + .37) / cycle);
        uint32_t h = (uint32_t)(lap * 2654435761u) ^ (uint32_t)(i * 40503 + (int)r * 977 + 13);
        h ^= h >> 13;
        h *= 0x5bd1e995u;
        h ^= h >> 15;
        if (h % 100 > (r == Ride::Dodgems ? 88u : r == Ride::Little ? 70u : 72u)) continue;
        if (left > 6.0f && h % 7 > 3) continue;    // still climbing in
        const nyshore::Pose p = seat(r, t, i);
        ShoreSeat s{ p.pos, p.fwd, p.up, false, false };
        if (r == Ride::Flume) {
            const float at = channel().when(t, i / 4, kLogs);
            s.scream = at > flumeMarks().drop && at < flumeMarks().splash + 6;
            s.arms = s.scream && (h >> 8) % 3;
        }
        if (r == Ride::Ghost) s.scream = (h >> 9) % 3 == 0 && std::sin(corridors().when(t, i / 2, kGhostCars) * .63f) > .8f;
        if (r == Ride::Cups) s.arms = (h >> 10) % 5 == 0 && kCupRounds.rate(t) > .06;
        out.push_back(s);
    }
}
}    // namespace pm
