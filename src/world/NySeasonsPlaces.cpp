// The rules of the streets: who hangs what, and where. Each set walks the survey and makes
// wishes; NySeasonsPlan.cpp grants them. A street keeps one taste: what hangs across it has
// one seed from end to end, and it goes up in one night.
#include "NySeasonsPlan.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace nyseason {
namespace {
using I = SeasonItem;
using Z = SeasonSet;
constexpr uint32_t kOnWall = BarPart | BarBody | BarTree | BarPost, kOnSill = BarPart | BarBody, kOnPost = BarPart | BarBody | BarTree,
                   kAtDoor = BarPart | BarBody | BarFixture | BarTree | BarPost;

struct Rules {
    const Survey& s;
    Planner& p;
    uint32_t seed;

    // ---- the four ways of putting something somewhere ------------------------------------
    // Flat against a wall, x and y on it.
    void onWall(const Wall& w, I i, Z z, const Vec3& size, float x, float y, uint32_t h, uint32_t bars = kOnWall, float off = .05f) {
        p.any();
        p.ask(placeOf(i, z, w.p(x, y, off), w.yaw, size, h), bars);
    }
    // Standing with its back to a wall, people passing in front. Tries a few steps along it.
    void byWall(const Wall& w, I i, Z z, const Vec3& size, float x, uint32_t h, uint32_t bars = BarStanding) {
        const SeasonRoom r = seasonMake(i).room(size);
        p.any();
        for (float d : { 0.0f, .9f, -.9f, 1.8f, -1.8f }) {
            if (x + d + r.x1 > w.half || x + d + r.x0 < -w.half) continue;
            p.ask(placeOf(i, z, w.p(x + d, 0, .24f - r.z0), w.yaw, size, h), bars, 1);
        }
    }
    // Between the kerb and the way, its face to the houses.
    void byKerb(const Kerb& k, I i, Z z, const Vec3& size, float d, uint32_t h, float in = .32f, uint32_t bars = BarStanding) {
        const SeasonRoom r = seasonMake(i).room(size);
        p.any();
        for (float e : { 0.0f, 1.1f, -1.1f, 2.4f, -2.4f }) {
            if (d + e < 6.0f || d + e > k.len - 6.0f) continue;
            p.ask(placeOf(i, z, k.p(d + e, in - r.z0), k.yawIn(), size, h), bars, 1);
        }
    }
    // From wall to wall over a street, every `step` metres of the town and not of the house, so
    // that what one house hangs out lines up with the next.
    template <class F> void across(F&& pick_, Z z, float step, float phase, float sag, float room = 0.0f) {
        for (const Wall& w : s.walls) {
            if (w.out.x < -.5f || w.out.z < -.5f || w.dark || w.y0 + w.high < 7.5f) continue;       // one side asks, the other answers
            const uint32_t street = mix((uint32_t)(int)std::lround((w.avenue ? w.at.x + w.gap : w.at.z + w.gap) / 6.0f), (w.avenue ? 1u : 2u) + seed);
            const float c = w.avenue ? w.at.z : w.at.x;
            for (float q = std::ceil((c - w.half + .5f - phase) / step) * step + phase; q < c + w.half - .5f; q += step) {
                SeasonItem i;
                if (!pick_(w, street, (int)std::lround((q - phase) / step), i)) continue;
                const float x = (q - c) * (w.avenue ? w.right().z : w.right().x);
                p.any();
                for (float y : { 7.6f, 8.4f, 9.4f, 6.9f }) {
                    const Wall* o = s.opposite(w, x, y, 34.0f);
                    if (!o || y + .8f > w.y0 + w.high || y < w.y0 + .4f) continue;
                    const Vec3 a = w.p(x, y - w.y0, .03f);
                    const float span = std::fabs(dot(o->at - w.at, w.out)) - .06f, dip = sag * span * .5f;
                    const SeasonPlace pl = placeOf(i, z, a + w.out * (span * .5f), w.yaw + HALF_PI, Vec3(span * .5f, dip, 0), street);
                    SeasonRoom r = seasonMake(i).room(pl.size);
                    if (y + r.y0 < 5.2f) continue;                                                   // a box van passes, and so does a ladder on it
                    const float end = w.kings ? 1.1f : .35f;                                         // a bay may stand out beside the hook
                    r.x0 += end; r.x1 -= end; r.z0 -= room; r.z1 += room;
                    p.ask(pl, BarHanging | BarPost, 0, &r);
                }
            }
        }
    }
    // Along the kerbs, `step` apart, a little out of step with itself.
    template <class F> void along(float step, uint32_t salt, F&& f) {
        for (size_t i = 0; i < s.kerbs.size(); ++i) {
            const Kerb& k = s.kerbs[i];
            const uint32_t h = mix((uint32_t)i * 31u + salt, seed);
            for (float d = 6.5f + step * chance(h, 3); d < k.len - 6.5f; d += step * (.75f + .5f * chance(h, 5 + (uint32_t)d)))
                f(k, d, mix(h, (uint32_t)(d * 8)));
        }
    }
    template <class F> void walls(uint32_t salt, F&& f) { for (const Wall& w : s.walls) f(w, mix(w.seed, salt + seed)); }
    template <class F> void windows(const Wall& w, int rows, F&& f) {
        for (int r = 0; r < std::min(rows, w.floors); ++r)
            for (int c = 0; c < w.cols; ++c)
                if (std::fabs(w.x(c) - w.balcony) > 1.3f) f(r, c, mix(w.seed, (uint32_t)(r * 64 + c)));
    }
    // On a flat roof: somewhere inside its edge.
    void onRoof(const Roof& r, I i, Z z, const Vec3& size, uint32_t h) {
        const SeasonRoom q = seasonMake(i).room(size);
        const float yaw = std::atan2(r.out.x, r.out.z), rad = std::max(std::max(-q.x0, q.x1), std::max(-q.z0, q.z1)) + .5f;
        if (r.x1 - r.x0 < 2 * rad || r.z1 - r.z0 < 2 * rad) return;
        p.any();
        for (int t = 0; t < 7; ++t)
            p.ask(placeOf(i, z,
                          Vec3(lerpf(r.x0 + rad, r.x1 - rad, chance(h, (uint32_t)t * 2)), r.y + .03f,
                               lerpf(r.z0 + rad, r.z1 - rad, chance(h, (uint32_t)t * 2 + 1))),
                          yaw, size, h),
                  BarPart | BarBody);
    }
    // On the grass before a house of wood; `side` -1 or 1 of the path.
    void inYard(const Yard& y, I i, Z z, const Vec3& size, float side, uint32_t h) {
        const SeasonRoom q = seasonMake(i).room(size);
        const Vec3 r(y.out.z, 0, -y.out.x);
        const float x0 = 1.0f + (side > 0 ? -q.x0 : q.x1), x1 = y.half - .2f - (side > 0 ? q.x1 : -q.x0), z0 = 2.5f - q.z0,
                    z1 = y.front - .35f - q.z1;
        if (x1 < x0 || z1 < z0) return;
        p.any();
        for (int t = 0; t < 4; ++t)
            p.ask(placeOf(i, z, y.at + r * (side * lerpf(x0, x1, chance(h, (uint32_t)t))) + y.out * lerpf(z0, z1, chance(h, 9 + (uint32_t)t)), y.yaw,
                          size, h),
                  BarStanding & ~BarRoad);
    }
    // In the open: parks and greens. Tries anywhere in the block, n of them.
    void inGreen(const NyBlock& b, I i, Z z, const Vec3& size, int n, uint32_t salt) {
        for (int e = 0; e < n; ++e) {
            const uint32_t h = mix((uint32_t)(b.x0 * 3 + b.z0 * 7) + (uint32_t)e * 131u, salt + seed);
            p.any();
            for (int t = 0; t < 10; ++t)
                p.ask(placeOf(i, z,
                              Vec3(lerpf(b.x0 + 5, b.x1 - 5, chance(h, (uint32_t)t)), 0, lerpf(b.z0 + 5, b.z1 - 5, chance(h, 50 + (uint32_t)t))),
                              TWO_PI * chance(h, 99), size, h),
                      BarStanding);
        }
    }
    template <class F> void greens(F&& f) {
        for (const NyBlock& b : s.city->blocks()) if (b.zone == NyZone::Park || b.zone == NyZone::Strip) f(b);
        for (const NyBlock& b : s.city->kings()) if (b.zone == NyZone::Park) f(b);
    }

    void holiday(), snow(), snowPlay(), lunar(), blossom(), rainbow(), harbour(), roofs(), national(), leaves(), pumpkins(), harvest(), election(),
        title();
};

bool living(const Wall& w) { return w.zone != NyZone::Tower && w.kind != CityFacade::Tower; }
bool oldEast(const Vec3& p) { return !(p.x > 1000) && p.x > 195 && p.z < -640; }             // tenements of the east side: lanterns

// ---- the holidays --------------------------------------------------------------------------
void Rules::holiday() {
    across([&](const Wall& w, uint32_t street, int n, I& i) {
        // Three streets of every four have clubbed together for lights.
        const int row = (int)std::lround((w.at.z + w.gap) / 80.0f);
        if (!w.avenue && (row & 3) == 1) return false;
        const uint32_t taste = street % 7u;
        i = (taste + (uint32_t)std::abs(n)) % 3u == 0 ? I::LightMotif : I::LightString;
        return true;
    }, Z::Holiday, 21.0f, 7.0f, .11f);
    for (size_t i = 0; i < s.posts.size(); ++i) {
        const Post& q = s.posts[i];
        if (q.kerb < 0) continue;
        const Kerb& k = s.kerbs[(size_t)q.kerb];
        const uint32_t h = mix(k.street, seed);
        p.any();
        if (k.avenue && h % 3u)
            p.ask(placeOf(I::PostFigure, Z::Holiday, q.at,
                          std::atan2(k.along.x, k.along.z) + (dot(Vec3(k.along.z, 0, -k.along.x), k.in) > 0 ? 0.0f : PI), Vec3(0, q.high, 0),
                          mix(h, (uint32_t)i & 1u)),
                  kOnPost);
        if (h % 4u != 1) { p.any(); p.ask(placeOf(I::PostGarland, Z::Holiday, q.at, 0, Vec3(0, q.high, 0), mix(h, (uint32_t)i)), kOnPost); }
    }
    walls(100, [&](const Wall& w, uint32_t h) {
        if (w.stoop()) {
            if (chance(h, 1) < .55f) onWall(w, I::DoorWreath, Z::Holiday, Vec3(.24f, 0, 0), 0, 2.15f, h, kOnSill, .06f);
            if (w.panes == 0 && chance(h, 2) < .30f) {
                p.any();
                p.ask(placeOf(I::StoopFirs, Z::Holiday, w.p(0, 0, 0), w.yaw, Vec3(1.6f, 0, 0), h), kAtDoor);
            }
        }
        for (int i = 0; i < w.panes; ++i) {
            const uint32_t q = mix(h, 20 + (uint32_t)i);
            const Span& e = w.pane[i];
            if (chance(q, 1) < .30f && e.half > .9f)
                onWall(w, I::WindowScene, Z::Holiday, Vec3(std::min(e.half - .06f, 1.9f), 1.75f, 0), e.mid, .46f, q, kOnSill | BarFixture, .06f);
            else if (chance(q, 2) < .75f) onWall(w, I::PaneBulbs, Z::Holiday, Vec3(e.half, 2.02f, 0), e.mid, .44f, q, kOnSill, .07f);
            if (w.kind != CityFacade::Tower && chance(q, 3) < .5f) onWall(w, I::ShopSwag, Z::Holiday, Vec3(e.half, 0, 0), e.mid, 3.10f, q);
        }
        if (living(w))
            windows(w, 4, [&](int r, int c, uint32_t q) {
                if (chance(q, 7) < (chance(h, 8) < .3f ? .55f : .05f))
                    onWall(w, I::WindowCandles, Z::Holiday, Vec3(w.w * .86f, w.h * 1.9f, 0), w.x(c), w.y(r) - w.h * .95f, h, kOnSill, .05f);
            });
        else if (w.front && w.half > 9 && chance(h, 9) < .4f) onWall(w, I::WallWreath, Z::Holiday, Vec3(1.15f, 0, 0), 0, 6.4f, h);
        else if (!w.front && !w.upper && w.half > 6 && chance(h, 10) < .12f) byWall(w, I::GiftHeap, Z::Holiday, Vec3(.8f, 0, 0), w.half * .5f, h);
    });
    for (const Tree& t : s.trees) {
        const uint32_t street = t.kerb < 0 ? 0u : mix(s.kerbs[(size_t)t.kerb].street, 5 + seed), h = mix(t.seed, 101);
        const Vec3 size(t.wide * .92f, t.high, 0);
        if (t.kerb >= 0 ? street % 5u == 0 : t.park && chance(h, 1) < .16f) {
            p.any();
            p.ask(placeOf(I::CrownLights, Z::Holiday, t.at, 0, size, street ? street : h), kOnSill);
        } else if (t.kerb >= 0 && street % 5u == 1) {
            p.any();
            p.ask(placeOf(I::TrunkLights, Z::Holiday, t.at, 0, size, h), kOnSill);
        }
    }
    for (const Yard& y : s.yards) {
        const uint32_t h = mix(y.seed, 102);
        if (chance(h, 1) < .7f) {
            p.any();
            p.ask(placeOf(I::DoorWreath, Z::Holiday, y.at + y.out * .10f + Vec3(0, 1.95f, 0), y.yaw, Vec3(.24f, 0, 0), h), BarPart);
        }
        if (chance(h, 2) < .55f) inYard(y, I::YardFigure, Z::Holiday, Vec3(1, 1, 1), chance(h, 3) < .5f ? -1.0f : 1.0f, h);
    }
    for (const Roof& r : s.roofs)
        if (r.y < 24 && r.y > 8 && chance(r.seed, 103) < .06f) onRoof(r, I::RoofSleigh, Z::Holiday, Vec3(3.4f, 0, 0), r.seed);
    along(74.0f, 104, [&](const Kerb& k, float d, uint32_t h) {
        if (k.dark || k.wide < 3.6f) return;
        switch (h % 6u) {
        case 0: byKerb(k, I::FirLot, Z::Holiday, Vec3(3.4f, 0, 0), d, h); break;
        case 1: case 2: if (k.avenue) byKerb(k, I::MarketHut, Z::Holiday, Vec3(1.5f, 0, 0), d, h); break;
        case 3: byKerb(k, I::GiftHeap, Z::Holiday, Vec3(.62f, 0, 0), d, h); break;
        default: break;
        }
    });
}

// ---- snow -------------------------------------------------------------------------------------
void Rules::snow() {
    // Along the kerb, in pieces of seven metres, with a gap where a door, a crossing or a
    // hydrant has been dug out.
    std::unordered_map<int64_t, std::vector<Vec3>> open;
    auto cellOf = [](const Vec3& v) { return ((int64_t)std::floor(v.x / 8) << 32) ^ (int64_t)(uint32_t)(int)std::floor(v.z / 8); };
    for (const Wall& w : s.walls) if (w.front && !w.upper) { const Vec3 q = w.p(0, 0, w.gap + w.pave); open[cellOf(q)].push_back(q); }
    for (const NyBlock* b : s.city->allBlocks())
        for (const CityFixture& f : b->fixtures)
            if (f.kind == FixtureKind::Hydrant || f.kind == FixtureKind::Subway) open[cellOf(f.base)].push_back(f.base);
    auto dug = [&](const Vec3& a, float r) {
        for (int x = -1; x <= 1; ++x) for (int z = -1; z <= 1; ++z) {
            const auto it = open.find(cellOf(a + Vec3(8.0f * (float)x, 0, 8.0f * (float)z)));
            if (it != open.end()) for (const Vec3& q : it->second) if ((q.x - a.x) * (q.x - a.x) + (q.z - a.z) * (q.z - a.z) < r * r) return true;
        }
        return false;
    };
    for (size_t i = 0; i < s.kerbs.size(); ++i) {
        const Kerb& k = s.kerbs[i];
        const uint32_t h0 = mix((uint32_t)i, 200 + seed);
        const float deep = k.avenue ? .92f : .70f;
        float from = -1;
        // Walk in steps of half a metre and join what is not dug.
        for (float d = 4.8f; d <= k.len - 4.6f; d += .5f) {
            const bool end = d + .5f > k.len - 4.6f, gap = dug(k.p(d, .1f), 1.05f);
            if (!gap && from < 0) from = d;
            if (from >= 0 && (gap || end || d - from >= 7.0f)) {
                if (d - from > 1.4f) {
                    const uint32_t h = mix(h0, (uint32_t)(from * 4));
                    p.any();
                    p.ask(placeOf(I::KerbRidge, Z::Snow, k.p(.5f * (from + d), .10f), k.yawIn(),
                                  Vec3(.5f * (d - from) + (gap ? 0.0f : .12f), (k.avenue ? .50f : .38f) * (.75f + .5f * chance(h, 1)), deep), h),
                          BarCut | BarBody);
                }
                from = gap || end ? -1.0f : d;
            }
        }
        if (chance(h0, 2) < .7f)
            byKerb(k, I::CornerHeap, Z::Snow, Vec3(k.avenue ? 1.1f : .85f, .85f, 0), chance(h0, 3) < .5f ? 6.6f : k.len - 6.6f, h0, .05f);
        for (float e : { 2.2f, k.len - 2.2f }) {
            p.any();
            p.ask(placeOf(I::Slush, Z::Snow, k.p(e, -1.15f, .012f), k.yawIn(), Vec3(1.6f, 0, .95f), mix(h0, (uint32_t)e)), BarPart);
        }
    }
    walls(210, [&](const Wall& w, uint32_t h) {
        if (w.stoop()) { p.any(); p.ask(placeOf(I::StepSnow, Z::Snow, w.p(0, 0, 0), w.yaw, Vec3(1.15f, 0, 0), h), BarPart); }
        // Sills hold it where the wall is old enough to have some.
        if (w.kind != CityFacade::Tower && w.floors > 0) {
            // The builder takes five floors at the most from the seed; a wall of nine asks twice.
            for (int row = 0; row < std::min(w.floors, 6); row += 5) {
                uint32_t q = h - h % 5u + (uint32_t)(std::min(w.floors - row, 5) - 1);
                p.any();
                p.ask(placeOf(I::SillSnow, Z::Snow, w.p(0, w.y(row) - w.h + .02f, 0), w.yaw, Vec3(w.dx * .5f * (float)w.cols, w.step, w.dx), q), 0);
            }
            if (chance(h, 4) < .6f)
                for (int c = 0; c < w.cols; ++c)
                    if (chance(h, 30 + (uint32_t)c) < .5f)
                        onWall(w, I::Icicles, Z::Snow, Vec3(w.w, .34f, 0), w.x(c), w.y(0) - w.h - .10f, mix(h, (uint32_t)c), kOnSill, .13f);
        }
        for (int i = 0; i < w.panes; ++i) {
            const Span& e = w.pane[i];
            p.any();
            p.ask(placeOf(I::AwningSnow, Z::Snow, w.p(e.mid, 2.19f, .03f), w.yaw, Vec3(e.half + .03f, .55f, 1.0f), mix(h, (uint32_t)i)), BarPart);
            onWall(w, I::Icicles, Z::Snow, Vec3(e.half * .96f, .24f, 0), e.mid, 2.10f, mix(h, 7 + (uint32_t)i), kOnSill, 1.05f);
        }
        if (!w.front && !w.upper && w.gap < 1 && chance(h, 5) < .5f)
            onWall(w, I::WallDrift, Z::Snow, Vec3(std::min(2.2f, w.half - .3f), .26f, .75f), (chance(h, 6) - .5f) * w.half, 0, h,
                   BarStanding & ~BarTree, .02f);
    });
    for (size_t i = 0; i < s.cars.size(); ++i) {
        const Parked& c = s.cars[i];
        p.any(); p.ask(placeOf(I::CarSnow, Z::Snow, c.at, c.yaw, Vec3(c.halfWide * .92f, c.high, c.halfLong), c.seed), 0);
    }
    for (const Tree& t : s.trees)
        if (chance(t.seed, 221) < (t.kerb >= 0 ? .8f : .4f)) {
            p.any();
            p.ask(placeOf(I::CrownSnow, Z::Snow, t.at, 0, Vec3(t.wide * .9f, t.high, 0), t.seed), 0);
        }
    for (const NyBlock* b : s.city->allBlocks()) for (const CityFixture& f : b->fixtures) {
        const float yaw = std::atan2(f.out.x, f.out.z);
        const uint32_t h = mix((uint32_t)(int)(f.base.x * 8), (uint32_t)(int)(f.base.z * 8));
        Vec3 at = f.base, size;
        if (f.kind == FixtureKind::Bin) { at.y += .955f; size = Vec3(.2f, .09f, .2f); }
        else if (f.kind == FixtureKind::Hydrant) { at.y += .80f; size = Vec3(.10f, .08f, .10f); }
        else if (f.kind == FixtureKind::Mailbox) { at.y += 1.15f; size = Vec3(.27f, .09f, .17f);
        } else if (f.kind == FixtureKind::Bench) {
            at = at + f.out * .02f;
            at.y += .47f;
            size = Vec3(1.2f, .08f, .20f);
            if (h % 3u == 0) continue;
        } // somebody has sat here
        else
            continue;
        p.any(); p.ask(placeOf(I::CapSnow, Z::Snow, at, yaw, size, h), 0);
    }
}
void Rules::snowPlay() {
    greens([&](const NyBlock& b) {
        const bool big = b.zone == NyZone::Park && b.x1 - b.x0 > 150;
        inGreen(b, I::Snowman, Z::Snow, Vec3(0, 1.55f, 0), big ? 14 : 4, 230);
        inGreen(b, I::SnowFort, Z::Snow, Vec3(1.5f, 0, 0), big ? 5 : 1, 231);
        inGreen(b, I::SledTrack, Z::Snow, Vec3(0, 0, 4), big ? 8 : 1, 232);
    });
    along(120.0f, 233, [&](const Kerb& k, float d, uint32_t h) {
        if (!k.avenue && h % 3u == 0) byKerb(k, I::Snowman, Z::Snow, Vec3(0, .95f + .5f * chance(h, 1), 0), d, h, .95f);
    });
    for (const Yard& y : s.yards)
        if (chance(y.seed, 234) < .4f)
            inYard(y, I::Snowman, Z::Snow, Vec3(0, 1.1f + .4f * chance(y.seed, 1), 0), chance(y.seed, 2) < .5f ? -1.0f : 1.0f, mix(y.seed, 235));
}

// ---- the lunar new year ----------------------------------------------------------------------
void Rules::lunar() {
    across(
        [&](const Wall& w, uint32_t, int, I& i) {
            i = I::LanternString;
            return oldEast(w.at) && !(w.avenue && w.at.x > 630);
        },
        Z::Lunar, 13.0f, 3.0f, .13f);
    walls(300, [&](const Wall& w, uint32_t h) {
        if (!oldEast(w.at)) return;
        if (w.stoop() && chance(h, 1) < .7f) onWall(w, I::LanternPair, Z::Lunar, Vec3(1.45f, 0, 0), 0, 3.05f, h);
        if (w.front && w.floors > 2 && chance(h, 2) < .35f)
            onWall(w, I::KnotBanner, Z::Lunar, Vec3(.6f, 0, 0), (w.cols & 1) ? w.dx * .5f : 0.0f, w.y0 + w.base + w.step * 1.5f, h);
        for (int i = 0; i < w.panes; ++i)
            if (chance(h, 5 + (uint32_t)i) < .35f && w.gap < 1.2f)
                byWall(w, I::OrangeTubs, Z::Lunar, Vec3(1.3f, 0, 0), w.pane[i].mid, mix(h, (uint32_t)i));
    });
    along(27.0f, 301, [&](const Kerb& k, float d, uint32_t h) {
        if (!oldEast(k.p(d, 0)) || k.dark) return;
        if (h % 3u == 0) byKerb(k, I::SweetStall, Z::Lunar, Vec3(1.3f, 0, 0), d, h);
        else if (h % 3u == 1) { p.any(); p.ask(placeOf(I::PaperDrift, Z::Lunar, k.p(d, k.wide * .5f), k.yawIn(), Vec3(1.6f, 0, 0), h), BarPart); }
        else if (h % 7u == 0) byKerb(k, I::DrumStand, Z::Lunar, Vec3(1, 0, 0), d, h);
    });
}

// ---- spring ----------------------------------------------------------------------------------
void Rules::blossom() {
    for (const Tree& t : s.trees) {
        const uint32_t street = t.kerb < 0 ? 0u : mix(s.kerbs[(size_t)t.kerb].street, 400 + seed);
        const uint32_t kind = t.kerb < 0 ? t.seed : street;                                     // one street, one kind of tree
        if (t.kerb >= 0 ? street % 3u == 0 : t.park && chance(t.seed, 401) < .3f) {
            p.any(); p.ask(placeOf(I::CrownBlossom, Z::Blossom, t.at, TWO_PI * chance(t.seed, 1), Vec3(t.wide, t.high, 0), kind), 0);
            if (chance(t.seed, 402) < .6f) {
                p.any();
                p.ask(placeOf(I::Petals, Z::Blossom, t.at, 0, Vec3(std::min(t.wide, 1.9f), 0, 0), mix(t.seed, 403)), BarCut | BarBody);
            }
        } else if (t.kerb >= 0 && street % 3u == 1 && chance(t.seed, 404) < .5f) {
            p.any();
            p.ask(placeOf(I::PitTulips, Z::Blossom, t.at, 0, Vec3(.62f, 0, 0), mix(street, t.seed % 2u)), BarPart | BarBody | BarPost | BarFixture);
        }
        if (chance(t.seed, 405) < .06f) {
            p.any();
            p.ask(placeOf(I::NestBox, Z::Blossom, t.at, TWO_PI * chance(t.seed, 2), Vec3(1, 1, 1), t.seed), 0);
        }
    }
    walls(410, [&](const Wall& w, uint32_t h) {
        if (!living(w)) return;
        const float flowers = chance(h, 1) < .3f ? .5f : .04f, air = chance(h, 2) < .5f ? .16f : .03f;
        windows(w, 5, [&](int r, int c, uint32_t q) {
            if (r < 3 && chance(q, 3) < flowers) onWall(w, I::FlowerBox, Z::Blossom, Vec3(w.w * .95f, 0, 0), w.x(c), w.y(r) - w.h, h, kOnSill, .20f);
            else if (chance(q, 4) < air) onWall(w, I::OpenWindow, Z::Blossom, Vec3(w.w, w.h * 2, 0), w.x(c), w.y(r) - w.h, q, kOnSill, .05f);
        });
        for (int i = 0; i < w.panes; ++i)
            if (w.gap < 1.2f && chance(h, 10 + (uint32_t)i) < .25f)
                byWall(w, I::TulipTub, Z::Blossom, Vec3(1, 1, 1), w.pane[i].mid + w.pane[i].half * .5f, mix(h, (uint32_t)i));
    });
    // Washing over the yards, from one back wall to the other.
    for (const Wall& w : s.rears) {
        const uint32_t h = mix(w.seed, 420 + seed);
        if (w.out.z < -.5f || w.out.x < -.5f || chance(h, 1) > .45f) continue;
        for (int row = 1; row < std::min(w.floors, 5); row += 2) {
            const float x = w.x((int)(chance(h, 2 + (uint32_t)row) * (float)w.cols)) + w.dx * .5f, y = w.y0 + w.y(row) + .3f;
            const Wall* o = x < w.half - .4f ? s.opposite(w, x, y, 22.0f) : nullptr;
            if (!o) continue;
            const float span = std::fabs(dot(o->at - w.at, w.out)) - .06f;
            SeasonRoom r = seasonMake(I::WashLine).room(Vec3(span * .5f, 0, 0)); r.x0 += .4f; r.x1 -= .4f;
            p.any();
            p.ask(
                placeOf(I::WashLine, Z::Blossom, w.p(x, y - w.y0, .03f + span * .5f), w.yaw + HALF_PI, Vec3(span * .5f, 0, 0), mix(h, (uint32_t)row)),
                BarHanging | BarTree, 0, &r);
        }
    }
    along(160.0f, 430, [&](const Kerb& k, float d, uint32_t h) { byKerb(k, I::CleaningCart, Z::Blossom, Vec3(1, 1, 1), d, h); });
    greens([&](const NyBlock& b) {
        inGreen(b, I::RowDaffodils, Z::Blossom, Vec3(2.2f, 0, .7f), b.zone == NyZone::Park && b.x1 - b.x0 > 150 ? 34 : 9, 431);
    });
    for (const Yard& y : s.yards)
        if (chance(y.seed, 432) < .4f)
            inYard(y, I::RowDaffodils, Z::Blossom, Vec3(1.1f, 0, .5f), chance(y.seed, 3) < .5f ? -1.0f : 1.0f, mix(y.seed, 433));
}

// ---- the week of colours -----------------------------------------------------------------------
void Rules::rainbow() {
    across(
        [&](const Wall& w, uint32_t street, int, I& i) {
            i = I::ColourAcross;
            return !w.kings && (w.avenue ? w.at.x < 0 && w.at.x > -360 : street % 3u == 0);
        },
        Z::Rainbow, 21.0f, 7.0f, .10f, .1f);
    for (size_t i = 0; i < s.posts.size(); ++i) {
        const Post& q = s.posts[i];
        if (q.kerb < 0) continue;
        const Kerb& k = s.kerbs[(size_t)q.kerb];
        if (k.avenue || mix(k.street, 500) % 3u == 0) {
            p.any();
            p.ask(placeOf(I::ColourPost, Z::Rainbow, q.at,
                          std::atan2(k.along.x, k.along.z) + (dot(Vec3(k.along.z, 0, -k.along.x), k.in) > 0 ? 0.0f : PI), Vec3(0, q.high, 0),
                          (uint32_t)i + 1),
                  kOnPost);
        }
    }
    walls(501, [&](const Wall& w, uint32_t h) {
        if (w.front && living(w) && chance(h, 6) < .4f)
            windows(w, 4, [&](int r, int c, uint32_t q) {
                if (r > 0 && chance(q, 7) < .16f)
                    onWall(w, I::ColourSheet, Z::Rainbow, Vec3(w.w + .1f, w.step * .30f, 0), w.x(c), w.y(r) - w.h - .1f, q, kOnSill, .05f);
            });
        for (int i = 0; i < w.panes; ++i)
            if (w.kind != CityFacade::Tower && chance(h, (uint32_t)i) < .6f)
                onWall(w, I::ColourSwag, Z::Rainbow, Vec3(w.pane[i].half, 0, 0), w.pane[i].mid, 3.20f, mix(h, (uint32_t)i));
        if (w.front && w.half > 5 && !w.stoop() && !w.upper && w.gap < 1 && chance(h, 5) < .25f) {
            p.any();
            p.ask(placeOf(I::BalloonArch, Z::Rainbow, w.p(0, 0, 2.05f), w.yaw, Vec3(1.95f, 3.0f, 0), h),
                  BarPart | BarBody | BarTree | BarPost | BarFixture | BarCut);
        }
    });
}

// ---- the hot months -------------------------------------------------------------------------------
void Rules::harbour() {
    for (const NyBlock* b : s.city->allBlocks()) for (const CityFixture& f : b->fixtures) if (f.kind == FixtureKind::Hydrant) {
        const uint32_t h = mix((uint32_t)(int)(f.base.x * 8), (uint32_t)(int)(f.base.z * 8) + 600u);
        if (b->zone == NyZone::Tower || h % 6u) continue;
        for (const Kerb& k : s.kerbs) if (k.block == b && !k.avenue) {
            const float in = dot(f.base - k.from, k.in);
            if (in > 0 && in < 1.6f) {
                p.any();
                p.ask(placeOf(I::HydrantOpen_, Z::Harbour, f.base, k.yawOut(), Vec3(2, 0, 0), h), BarCar | BarCut | BarBody);
                break;
            }
        }
    }
    walls(601, [&](const Wall& w, uint32_t h) {
        for (int i = 0; i < w.panes; ++i)
            if (w.gap < 1.2f && chance(h, (uint32_t)i) < (w.avenue ? .75f : .5f))
                byWall(w, I::CafeParasol, Z::Harbour, Vec3(1, 1, 1), w.pane[i].mid, mix(h, (uint32_t)i));
        if (living(w)) {
            const float fans = chance(h, 4) < .5f ? .22f : .05f;
            windows(w, 5, [&](int r, int c, uint32_t q) {
                if (chance(q, 5) < fans) onWall(w, I::WindowFan, Z::Harbour, Vec3(1, 1, 1), w.x(c), w.y(r) - w.h + .02f, q, kOnSill, .05f);
                else if (chance(q, 6) < .12f) onWall(w, I::OpenWindow, Z::Harbour, Vec3(w.w, w.h * 2, 0), w.x(c), w.y(r) - w.h, q, kOnSill, .05f);
            });
        }
        if (w.stoop() && w.gap > 1.8f && chance(h, 8) < .32f) {
            p.any();
            for (float x : { 3.0f, -3.0f })
                if (std::fabs(x) + 1.6f < w.half) p.ask(placeOf(I::DeckChairs, Z::Harbour, w.p(x, 0, 1.0f), w.yaw, Vec3(.95f, 0, 0), h), BarStanding);
        }
    });
    along(75.0f, 602, [&](const Kerb& k, float d, uint32_t h) {
        if (h % 3u == 0) byKerb(k, I::LemonTable, Z::Harbour, Vec3(1, 1, 1), d, h);
        else if (h % 3u == 1 && !k.avenue) byKerb(k, I::PaddlePool, Z::Harbour, Vec3(.8f, 0, 0), d, h);
        else if (!k.dark) {
            // At the kerb, in a place no car has: between two of them there must be a van's room.
            const SeasonRoom r = seasonMake(I::IceVan).room(Vec3(1, 1, 1));
            p.any();
            for (int t = 0; t < 14; ++t) {
                const float e = 9.0f + (k.len - 18.0f) * chance(h, (uint32_t)t);
                p.ask(placeOf(I::IceVan, Z::Harbour, k.p(e, -1.15f), k.yawIn(), Vec3(1, 1, 1), h),
                      BarPart | BarBody | BarCar | BarCut | BarTree | BarPost | BarFixture, 0, &r);
            }
        }
    });
    greens([&](const NyBlock& b) {
        inGreen(b, I::DeckChairs, Z::Harbour, Vec3(1.4f, 0, 0), b.zone == NyZone::Park && b.x1 - b.x0 > 150 ? 20 : 6, 604);
        inGreen(b, I::IceVan, Z::Harbour, Vec3(1, 1, 1), 1, 605);
    });
    for (const Yard& y : s.yards)
        if (chance(y.seed, 606) < .35f)
            inYard(y, I::PaddlePool, Z::Harbour, Vec3(.75f, 0, 0), chance(y.seed, 5) < .5f ? -1.0f : 1.0f, mix(y.seed, 607));
}
void Rules::roofs() {
    for (const Roof& r : s.roofs) {
        if (r.y > 34) continue;
        const float t = chance(r.seed, 610);
        if (t < .07f) onRoof(r, I::RoofPool, Z::Harbour, Vec3(1.8f, 0, 0), r.seed);
        else if (t < .22f) onRoof(r, I::RoofLounge, Z::Harbour, Vec3(1, 1, 1), r.seed);
        else if (t < .32f) onRoof(r, I::RoofGrill, Z::Harbour, Vec3(1, 1, 1), r.seed);
    }
}

// ---- Founding Day -------------------------------------------------------------------------------
void Rules::national() {
    across(
        [&](const Wall&, uint32_t street, int n, I& i) {
            i = I::BuntingAcross;
            return street % 3u != 1 || (n & 1);
        },
        Z::National, 21.0f, 17.0f, .11f);
    for (size_t i = 0; i < s.posts.size(); ++i) {
        const Post& q = s.posts[i];
        if (q.kerb < 0 || !s.kerbs[(size_t)q.kerb].avenue) continue;
        const Kerb& k = s.kerbs[(size_t)q.kerb];
        p.any();
        p.ask(placeOf(I::PostFlags, Z::National, q.at, std::atan2(k.along.x, k.along.z) + (dot(Vec3(k.along.z, 0, -k.along.x), k.in) > 0 ? 0.0f : PI),
                      Vec3(0, q.high, 0), (uint32_t)i + 1),
              kOnPost);
    }
    walls(700, [&](const Wall& w, uint32_t h) {
        if (w.stoop() && chance(h, 1) < .4f) {
            p.any();
            p.ask(placeOf(I::StoopFlags, Z::National, w.p(0, 0, 0), w.yaw, Vec3(1.2f, 0, 0), h), kAtDoor & ~BarPost);
        }
        if (living(w) && chance(h, 2) < .4f)
            windows(w, 2, [&](int r, int c, uint32_t) {
                if (r == 1 || w.panes == 0)
                    onWall(w, I::WindowFanCloth, Z::National, Vec3(std::max(.5f, w.w), 0, 0), w.x(c), w.y(r) - w.h - .06f, h, kOnSill, .06f);
            });
    });
    along(90.0f, 701, [&](const Kerb& k, float d, uint32_t h) {
        if (k.avenue || k.dark) return;
        if (h & 1) byKerb(k, I::LongTable, Z::National, Vec3(2.7f, 0, 0), d, h);
        else byKerb(k, I::GrillDrum, Z::National, Vec3(1, 1, 1), d, h);
    });
    for (const Yard& y : s.yards)
        if (chance(y.seed, 702) < .4f) inYard(y, I::GrillDrum, Z::National, Vec3(1, 1, 1), chance(y.seed, 6) < .5f ? -1.0f : 1.0f, mix(y.seed, 703));
}

// ---- autumn ----------------------------------------------------------------------------------------
void Rules::leaves() {
    for (const Tree& t : s.trees) {
        const uint32_t h = mix(t.seed, 800);
        if (chance(h, 1) < .75f) { p.any(); SeasonPlace foot = placeOf(I::CrownLeaves, Z::Leaves, t.at, 0, Vec3(t.wide * .95f, t.high, 0), h); foot.leaf = t.kind; p.ask(foot, 0); }
        if (t.kerb >= 0) {
            const Kerb& k = s.kerbs[(size_t)t.kerb];
            const float d = dot(t.at - k.from, k.along);
            if (chance(h, 9) < .85f) {
                p.any();
                SeasonPlace under = placeOf(I::LeafCarpet, Z::Leaves, t.at, k.yawIn(), Vec3(std::min(1.0f + t.wide * .45f, 2.4f), t.high, dot(t.at - k.from, k.in)), h);
                under.leaf = t.kind;
                // Only its pit has to be free: further out they lie about whatever stands there.
                const SeasonRoom pit{ -.5f, .5f, 0, .20f, -.4f, .4f };
                p.ask(under, BarBody, 0, &pit);
            }
            if (chance(h, 2) < .5f && d > 6 && d < k.len - 6) {
                p.any();
                SeasonPlace gutter = placeOf(I::LeafDrift, Z::Leaves, k.p(d + 1.5f, -.02f, .006f), k.yawIn(), Vec3(2.3f, .13f, -.42f), h);
                gutter.leaf = t.kind;
                p.ask(gutter, BarCut);
            } // in the gutter, against the kerb
            else if (chance(h, 3) < .2f)
                byKerb(k, I::LeafSacks, Z::Leaves, Vec3(.9f, 0, 0), d + 2, h);
        } else if (chance(h, 4) < .30f) {
            p.any();
            SeasonPlace raked = placeOf(I::LeafHeap, Z::Leaves, t.at + circle(TWO_PI * chance(h, 5), t.wide + .6f), 0, Vec3(.95f, .5f, 0), h);
            raked.leaf = t.kind;
            p.ask(raked, BarStanding);
        }
    }
    walls(801, [&](const Wall& w, uint32_t h) {
        if (w.stoop() && chance(h, 1) < .28f) onWall(w, I::LeafWreath, Z::Leaves, Vec3(.23f, 0, 0), 0, 2.15f, h, kOnSill, .06f);
        if (!w.front && !w.upper && w.gap < 1 && chance(h, 2) < .35f)
            onWall(w, I::LeafDrift, Z::Leaves, Vec3(std::min(2.2f, w.half - .3f), .2f, .5f), (chance(h, 3) - .5f) * w.half, .01f, h,
                   BarStanding & ~(BarTree | BarRoad), .02f);
    });
    for (const Yard& y : s.yards)
        if (chance(y.seed, 802) < .5f) inYard(y, I::LeafHeap, Z::Leaves, Vec3(.7f, .4f, 0), chance(y.seed, 7) < .5f ? -1.0f : 1.0f, mix(y.seed, 803));
    along(150.0f, 804, [&](const Kerb& k, float d, uint32_t h) { byKerb(k, h & 1 ? I::HayBales : I::CornSheaf, Z::Leaves, Vec3(1, 1.9f, 1), d, h); });
}
void Rules::pumpkins() {
    walls(810, [&](const Wall& w, uint32_t h) {
        const bool keen = chance(mix((uint32_t)(int)(w.at.x / 90), (uint32_t)(int)(w.at.z / 40)), 811) < .4f; // some streets do it all together
        if (w.stoop() && w.panes < 2 && chance(h, 1) < (keen ? .9f : .5f)) {
            p.any();
            p.ask(placeOf(I::StoopPumpkins, Z::Pumpkins, w.p(0, 0, 0), w.yaw, Vec3(1.2f, 0, 0), h), kAtDoor);
        }
        if (w.front && living(w) && !w.upper && chance(h, 2) < (keen ? .5f : .1f)) {
            const float x = (w.cols & 1) ? w.dx * .5f : 0.0f;
            onWall(w, I::Web, Z::Pumpkins, Vec3(.62f, 0, 0), x + (chance(h, 3) < .5f ? w.dx : -w.dx), w.base + w.step, h);
        }
        if (w.front && living(w) && w.half > 3.2f && w.high > 12 && chance(h, 4) < (keen ? .10f : .02f))
            onWall(w, I::WallSpider, Z::Pumpkins, Vec3(std::min(3.0f, w.half - .4f), 0, 0), 0, w.base + w.step * 2.2f, h);
        else if (w.front && living(w) && chance(h, 5) < (keen ? .16f : .04f))
            onWall(w, I::WallBats, Z::Pumpkins, Vec3(1.6f, 6, 0), w.half * .4f, 3.6f, h);
        if (w.stoop() && w.gap > 1.8f && chance(h, 6) < (keen ? .3f : .08f)) {
            const float x = std::min(w.half - 1.0f, 3.1f) * (chance(h, 7) < .5f ? -1.0f : 1.0f);
            p.any();
            p.ask(placeOf(I::Bones, Z::Pumpkins, w.p(x, 0, .9f), w.yaw, Vec3(1, 1, 1), h), BarStanding);
        }
    });
    for (const Tree& t : s.trees)
        if (t.kerb >= 0 && chance(t.seed, 812) < .08f) {
            p.any();
            p.ask(placeOf(I::TreeGhosts, Z::Pumpkins, t.at, 0, Vec3(t.wide, t.high, 0), t.seed), kOnSill);
        }
    along(110.0f, 813, [&](const Kerb& k, float d, uint32_t h) {
        if (h % 5u < 2) byKerb(k, I::PumpkinPile, Z::Pumpkins, Vec3(1.3f, 0, 0), d, h);
        else if (h % 5u == 2) byKerb(k, I::Cauldron, Z::Pumpkins, Vec3(1, 1, 1), d, h);
    });
    for (const Yard& y : s.yards) {
        const uint32_t h = mix(y.seed, 814);
        const float side = chance(h, 1) < .5f ? -1.0f : 1.0f;
        if (chance(h, 2) < .6f)
            inYard(y,
                   h % 3u == 0   ? I::StrawMan
                   : h % 3u == 1 ? I::YardStones
                                 : I::Bones,
                   Z::Pumpkins, h % 3u == 0 ? Vec3(0, 1.75f, 0) : Vec3(1.1f, 0, 0), side, h);
        if (chance(h, 3) < .3f) inYard(y, I::StrawMan, Z::Leaves, Vec3(0, 1.7f, 0), -side, mix(h, 4));
    }
}
void Rules::harvest() {
    walls(820, [&](const Wall& w, uint32_t h) {
        for (int i = 0; i < w.panes; ++i)
            if (w.gap < 1.2f && chance(h, (uint32_t)i) < .22f)
                byWall(w, chance(h, 4) < .5f ? I::HarvestBoard : I::CornSheaf, Z::Harvest, Vec3(1, 1.9f, 1), w.pane[i].mid, mix(h, (uint32_t)i));
        if (w.stoop() && chance(h, 6) < .4f) onWall(w, I::LeafWreath, Z::Harvest, Vec3(.25f, 0, 0), 0, 2.15f, mix(h, 7), kOnSill, .06f);
    });
    along(170.0f, 821, [&](const Kerb& k, float d, uint32_t h) {
        if (!k.dark) byKerb(k, h & 1 ? I::PieTable : I::HayBales, Z::Harvest, Vec3(1.9f, 0, 0), d, h);
    });
}

// ---- posters and pennants ------------------------------------------------------------------------------
void Rules::election() {
    across(
        [&](const Wall& w, uint32_t street, int n, I& i) {
            i = I::BannerAcross;
            return (w.avenue || street % 4u == 1) && n % 3 == 0;
        },
        Z::Election, 21.0f, 12.0f, .05f);
    walls(900, [&](const Wall& w, uint32_t h) {
        // Bare ends of houses, and the board round a corner: wherever nobody can say who allowed it.
        if (!w.upper && !w.front && w.half > 3 && w.gap < 1 && chance(h, 1) < .45f)
            onWall(w, I::PosterRow, Z::Election, Vec3(std::min(3.0f, w.half * .6f), .95f, 0), (chance(h, 2) - .5f) * w.half * .6f, .25f, h,
                   BarPart | BarBody | BarFixture, .17f);
        if (w.front && living(w) && chance(h, 3) < .14f)
            windows(w, 3, [&](int r, int c, uint32_t q) {
                if (chance(q, 8) < .4f)
                    onWall(w, I::PosterRow, Z::Election, Vec3(w.w * .8f, w.h * .8f, 0), w.x(c), w.y(r) - w.h * .4f, h, kOnSill, .05f);
            });
        if (w.front && w.kind == CityFacade::Campus && w.gap < 1 && chance(h, 4) < .5f) byWall(w, I::VoteSign, Z::Election, Vec3(1, 1, 1), 2.9f, h);
    });
    along(95.0f, 901, [&](const Kerb& k, float d, uint32_t h) {
        if (h % 3u != 2) byKerb(k, h % 3u ? I::VoteSign : I::VoteTable, Z::Election, Vec3(1, 1, 1), d, h);
    });
    for (const Yard& y : s.yards)
        if (chance(y.seed, 902) < .6f)
            inYard(y, I::YardSigns, Z::Election, Vec3(.8f, 0, 0), chance(y.seed, 8) < .5f ? -1.0f : 1.0f, mix(y.seed, 903));
}
void Rules::title() {
    across([&](const Wall& w, uint32_t street, int, I& i) { i = I::PennantAcross; return w.kings || street % 3u == 0; }, Z::Title, 21.0f, 3.0f, .10f);
    for (size_t i = 0; i < s.posts.size(); ++i) {
        const Post& q = s.posts[i];
        if (q.kerb < 0 || !(s.kerbs[(size_t)q.kerb].avenue)) continue;
        const Kerb& k = s.kerbs[(size_t)q.kerb];
        p.any();
        p.ask(placeOf(I::TeamPost, Z::Title, q.at, std::atan2(k.along.x, k.along.z) + (dot(Vec3(k.along.z, 0, -k.along.x), k.in) > 0 ? 0.0f : PI),
                      Vec3(0, q.high, 0), (uint32_t)i + 1),
              kOnPost);
    }
    walls(910, [&](const Wall& w, uint32_t h) {
        if (w.front && living(w) && chance(h, 1) < .22f)
            windows(w, 4, [&](int r, int c, uint32_t q) {
                if (r > 0 && chance(q, 9) < .25f)
                    onWall(w, I::TeamSheet, Z::Title, Vec3(w.w + .25f, w.step * .36f, 0), w.x(c), w.y(r) - w.h - .05f, q, kOnSill, .20f);
            });
    });
    along(85.0f, 911, [&](const Kerb& k, float d, uint32_t h) {
        if (h % 4u == 0 && k.avenue) byKerb(k, I::ScarfStall, Z::Title, Vec3(1, 1, 1), d, h);
        else if (h % 4u == 1 && !k.avenue) {
            p.any();
            p.ask(placeOf(I::KerbPaint, Z::Title, k.p(d, .02f, .012f), k.yawIn(), Vec3(3, 0, 0), h), BarCut);
        } else if (h % 16u == 2 && k.avenue && !k.dark) byKerb(k, I::GiantCap, Z::Title, Vec3(.85f, 0, 0), d, h);
    });
}
} // namespace

void streetRules(const Survey& s, Planner& p, const SeasonSquares&, uint32_t seed) {
    Rules r{ s, p, seed };
    // Those with the fewest places to choose from ask first.
    r.holiday(); r.lunar(); r.national(); r.rainbow(); r.election(); r.title();
    r.harbour(); r.roofs(); r.pumpkins(); r.harvest(); r.leaves(); r.blossom();
    r.snowPlay(); r.snow();
}

} // namespace nyseason
} // namespace pm
