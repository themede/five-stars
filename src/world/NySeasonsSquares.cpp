// The great open places: two rinks with a tree over each, a lot full of firs, the crowd's
// place under the mast, the floor the dragon turns on. Each is one large wish made first,
// on every spot that might do; what stands round it is asked for afterwards, spot by spot.
#include "NySeasonsPlan.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace nyseason {
namespace {
using I = SeasonItem;
using Z = SeasonSet;

struct Spot { Vec3 at; float yaw; };
// Every four metres of the blocks that pass, nearest to `to` first.
template <class F> std::vector<Spot> spots(const Survey& s, F&& pass, const Vec3& to, float inset, size_t most) {
    std::vector<Spot> v;
    for (const NyBlock* b : s.city->allBlocks()) {
        if (!pass(*b)) continue;
        for (float x = b->x0 + inset; x <= b->x1 - inset; x += 4)
            for (float z = b->z0 + inset; z <= b->z1 - inset; z += 4)
                for (float y : { 0.0f, PI, HALF_PI, -HALF_PI }) v.push_back({ Vec3(x, 0, z), y });
    }
    std::stable_sort(v.begin(), v.end(), [&](const Spot& a, const Spot& b) { return length(a.at - to) < length(b.at - to); });
    if (v.size() > most) v.resize(most);
    return v;
}
}

void squareRules(const Survey& s, Planner& p, const NyDetail& d, SeasonSquares& out, uint32_t seed) {
    constexpr uint32_t open = BarPart | BarBody | BarTree | BarPost | BarFixture | BarCut | BarRoad | BarCorner;
    struct Want { SeasonSquare* to; const char* name; std::vector<Spot> at; std::vector<SeasonRoom> rooms; std::vector<Vec3> half; SeasonSet set; };
    auto green = [](const NyBlock& b) { return b.zone == NyZone::Park || b.zone == NyZone::Strip || b.zone == NyZone::Landmark; };
    std::vector<Want> wants;
    // Under the open sky, whatever the plan calls a square: the hall of a station is a fine wide floor too.
    // The ice in the middle, the hut at its foot, the tree at its head. A smaller one will do.
    const std::vector<SeasonRoom> rinkRoom = { { -12.6f, 12.6f, .05f, 7, -12.9f, 20.8f },
                                               { -10.6f, 10.6f, .05f, 7, -11.4f, 17.6f },
                                               { -9.0f, 9.0f, .05f, 6, -10.2f, 14.6f } };
    const std::vector<Vec3> rinkHalf = { { 11, 19, 7 }, { 9, 16, 5.6f }, { 7.4f, 13, 4.6f } };
    wants.push_back({ &out.rink[0], "The rink in the green",
                      spots(
                          s, [&](const NyBlock& b) { return b.x0 < 1000 && b.z0 > 0 && green(b); }, Vec3(-60, 0, 330), 10, 9000),
                      rinkRoom, rinkHalf, Z::Holiday });
    wants.push_back(
        { &out.rink[1], "The rink at Kings Plaza",
          spots(
              s, [&](const NyBlock& b) { return b.x0 > 1000 && b.zone != NyZone::Quay && b.zone != NyZone::Fair; }, Vec3(2249, 0, 214), 6, 9000),
          rinkRoom, rinkHalf, Z::Holiday });
    wants.push_back({ &out.mast,
                      "Under the mast",
                      spots(
                          s, [&](const NyBlock& b) { return b.x0 < 1000 && b.zone == NyZone::Strip; }, Vec3(-40, 0, 200), 5, 16000),
                      { { -12, 12, .05f, 45, -7, 7 }, { -9, 9, .05f, 45, -5, 5 } },
                      { { 12, 0, 7 }, { 9, 0, 5 } },
                      Z::YearEnd });
    wants.push_back(
        { &out.lunar,
          "Where the dragon turns",
          spots(
              s, [&](const NyBlock& b) { return b.x0 > -60 && b.x0 < 640 && b.z0 < -480 && (b.zone == NyZone::Landmark || b.zone == NyZone::Park); },
              Vec3(220, 0, -790), 5, 5000),
          { { -8, 8, .05f, 4, -5, 5 }, { -6.5f, 6.5f, .05f, 4, -4, 4 } },
          { { 8, 0, 5 }, { 6.5f, 0, 4 } },
          Z::Lunar });
    wants.push_back({ &out.firs,
                      "The fir sellers",
                      spots(
                          s, [&](const NyBlock& b) { return b.x0 < 1000 && b.zone == NyZone::Strip; }, Vec3(40, 0, 180), 6, 5000),
                      { { -7, 7, .05f, 4, -4, 4 } },
                      { { 7, 0, 4 } },
                      Z::Holiday });
    Planner look(*s.city);
    for (const Want& w : wants) {
        look.any();
        for (size_t r = 0; r < w.rooms.size(); ++r)
            for (const Spot& q : w.at) {
                SeasonPlace a = placeOf(I::Rink, w.set, q.at, q.yaw, w.half[r], 1);
                a.seed = (uint32_t)(&w - wants.data());
                look.ask(a, open, 0, &w.rooms[r]);
            }
    }
    std::vector<SeasonPlace> got;
    look.grant(s, d, got);
    for (const SeasonPlace& g : got) {
        SeasonSquare& q = *wants[g.seed].to;
        q.good = true; q.name = wants[g.seed].name; q.at = g.pos; q.yaw = g.yaw; q.hx = g.size.x; q.hz = g.size.z;
    }

    // Now what belongs to each.
    auto put = [&](const SeasonSquare& q, I i, Z z, float x, float z_, float turn, const Vec3& size, uint32_t h, const SeasonRoom* room = nullptr) {
        p.any();
        p.ask(placeOf(i, z, q.p(x, 0, z_), q.yaw + turn, size, h), 0, 0, room);
    };
    // Round a floor: tries places on its rim, facing in, until `take` of them stand.
    auto round = [&](const SeasonSquare& q, I i, Z z, const Vec3& size, float out_, int take, uint32_t salt, float x0 = -1, float x1 = 1) {
        const SeasonRoom r = seasonMake(i).room(size);
        for (int n = 0; n < take; ++n) {
            p.any();
            for (int t = 0; t < 26; ++t) {
                const uint32_t h = mix(salt + (uint32_t)n * 97u, seed + (uint32_t)t);
                const int side = (int)(h >> 5) % 4;
                const float a = lerpf(x0, x1, chance(h, 1)), far_ = out_ + r.z1;
                const Vec3 at = side == 0   ? Vec3(a * q.hx, 0, -q.hz - far_)
                                : side == 1 ? Vec3(a * q.hx, 0, q.hz + far_)
                                : side == 2 ? Vec3(-q.hx - far_, 0, a * q.hz)
                                            : Vec3(q.hx + far_, 0, a * q.hz);
                const float yaw = side == 0 ? 0.0f : side == 1 ? PI : side == 2 ? HALF_PI : -HALF_PI;
                p.ask(placeOf(i, z, q.p(at.x, 0, at.z), q.yaw + yaw, size, h), BarStanding, 1);
            }
        }
    };
    for (int r = 0; r < 2; ++r) {
        const SeasonSquare& q = out.rink[r];
        if (!q.good) continue;
        const float tall = q.hx > 10 ? 19.0f : q.hx > 8 ? 16.0f : 13.0f, z = q.hz + 1.0f + tall * .325f;
        put(q, I::Rink, Z::Holiday, 0, 0, 0, Vec3(q.hx, 0, q.hz), 1);
        put(q, I::GreatTree, Z::Holiday, 0, z, PI, Vec3(0, tall, 0), 2 + (uint32_t)r);
        put(q, I::GreatLights, Z::Holiday, 0, z, PI, Vec3(0, tall, 0), 2 + (uint32_t)r);
        put(q, I::SkateHut, Z::Holiday, -q.hx * .45f, -q.hz - 3.7f, 0, Vec3(1, 1, 1), 4 + (uint32_t)r);
        put(q, I::MarketHut, Z::Holiday, q.hx * .45f, -q.hz - 2.6f, 0, Vec3(1.5f, 0, 0), 9 + (uint32_t)r * 3);
        for (float e : { -1.0f, 1.0f })
            put(q, I::GiftHeap, Z::Holiday, e * (tall * .33f + 1.3f), z - 1.0f, PI, Vec3(1, 0, 0), 21 + (uint32_t)(e > 0));
        put(q, I::SingersSteps, Z::Holiday, q.hx - .2f, q.hz + 3.2f, PI, Vec3(1.4f, 0, 0), 31 + (uint32_t)r);
        round(q, I::Menorah, Z::Holiday, Vec3(0, 2.6f, 0), 2.8f, 1, 41 + (uint32_t)r);
        round(q, I::Kinara, Z::Holiday, Vec3(0, 1.4f, 0), 2.8f, 1, 51 + (uint32_t)r);
        round(q, I::MarketHut, Z::Holiday, Vec3(1.5f, 0, 0), 3.0f, 8, 61 + (uint32_t)r);
        round(q, I::Snowman, Z::Snow, Vec3(0, 1.6f, 0), 3.0f, 2, 71 + (uint32_t)r);
        // The same floor in the other seasons: a green with nothing on it is a waste.
        round(q, I::PumpkinPile, Z::Pumpkins, Vec3(1.3f, 0, 0), -3.0f, 4, 81 + (uint32_t)r);
        round(q, I::HayBales, Z::Leaves, Vec3(1, 1, 1), -4.0f, 3, 91 + (uint32_t)r);
        round(q, I::PieTable, Z::Harvest, Vec3(1.9f, 0, 0), -4.0f, 4, 101 + (uint32_t)r);
        round(q, I::LongTable, Z::National, Vec3(2.7f, 0, 0), -4.0f, 4, 111 + (uint32_t)r);
        round(q, I::GrillDrum, Z::National, Vec3(1, 1, 1), -1.0f, 2, 121 + (uint32_t)r);
        round(q, I::DeckChairs, Z::Harbour, Vec3(1.4f, 0, 0), -4.0f, 5, 131 + (uint32_t)r);
        round(q, I::BalloonArch, Z::Rainbow, Vec3(1.95f, 3.0f, 0), -2.0f, 2, 141 + (uint32_t)r);
        round(q, I::GiantCap, Z::Title, Vec3(1.8f, 0, 0), -5.0f, 1, 151 + (uint32_t)r);
        round(q, I::VoteTable, Z::Election, Vec3(1, 1, 1), -2.0f, 2, 161 + (uint32_t)r);
    }
    if (out.firs.good) {
        put(out.firs, I::FirLot, Z::Holiday, -3.6f, 1.4f, PI, Vec3(3.4f, 0, 0), 201);
        put(out.firs, I::FirLot, Z::Holiday, 3.6f, 1.4f, PI, Vec3(3.4f, 0, 0), 202);
        round(out.firs, I::MarketHut, Z::Holiday, Vec3(1.5f, 0, 0), .5f, 1, 211);
    }
    if (out.lunar.good) {
        round(out.lunar, I::DrumStand, Z::Lunar, Vec3(1, 0, 0), .2f, 2, 221);
        round(out.lunar, I::SweetStall, Z::Lunar, Vec3(1.3f, 0, 0), .4f, 5, 231);
        round(out.lunar, I::OrangeTubs, Z::Lunar, Vec3(1.3f, 0, 0), .4f, 3, 241);
    }
    if (out.mast.good) {
        const SeasonSquare& q = out.mast;
        for (int i = 0; i < 6; ++i)
            put(q, I::NightPens, Z::YearEnd, (i % 3 - 1) * 6.9f * (q.hx / 12.0f), i < 3 ? -q.hz : q.hz, 0, Vec3(q.hx * .27f, 0, 0),
                251 + (uint32_t)i);
        round(q, I::PartyStall, Z::YearEnd, Vec3(1, 1, 1), 1.6f, 4, 261);
        // The mast: on a tall house the crowd can see, nearest first; the figures stand before it.
        std::vector<const Roof*> tall;
        for (const Roof& r : s.roofs) {
            const Vec3 c(.5f * (r.x0 + r.x1), 0, .5f * (r.z0 + r.z1));
            const float dist = length(c - q.at);
            if (r.zone == NyZone::Tower && r.y > 62 && r.y < 128 && r.x1 - r.x0 > 8 && r.z1 - r.z0 > 11 && dist > r.y * .8f && dist < 230)
                tall.push_back(&r);
        }
        std::sort(tall.begin(), tall.end(), [&](const Roof* a, const Roof* b) {
            return length(Vec3(.5f * (a->x0 + a->x1), 0, .5f * (a->z0 + a->z1)) - q.at) <
                   length(Vec3(.5f * (b->x0 + b->x1), 0, .5f * (b->z0 + b->z1)) - q.at);
        });
        const SeasonRoom room = { -3.1f, 3.1f, 0, 16.4f, -2.9f, 4.2f };
        p.any();
        for (const Roof* r : tall) {
            const Vec3 c(.5f * (r->x0 + r->x1), r->y + .03f, .5f * (r->z0 + r->z1)), to = q.at - c;
            const float yaw = std::fabs(to.x) > std::fabs(to.z) ? (to.x > 0 ? HALF_PI : -HALF_PI) : to.z > 0 ? 0.0f : PI;
            for (float x : { 0.0f, 4.0f, -4.0f, 8.0f, -8.0f }) for (float z : { 0.0f, 3.0f, -3.0f }) {
                const Vec3 a = c + Vec3(x, 0, z);
                if (a.x - 4.5f < r->x0 || a.x + 4.5f > r->x1 || a.z - 4.5f < r->z0 || a.z + 4.5f > r->z1) continue;
                p.ask(placeOf(I::BallMast, Z::YearEnd, a, yaw, Vec3(0, 16, 0), 271), BarPart | BarBody, 0, &room);
            }
        }
    }
}

} // namespace nyseason
} // namespace pm
