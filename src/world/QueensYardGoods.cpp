// QueensYardGoods.cpp - the goods line in motion: a long train each way over the far
// bridge and the viaduct, the yard engine that shoves a cut of wagons up and down its
// road, and the old engine on the turntable. All of it by the clock alone.
#include "QueensElKit.h"

namespace pm {
namespace queenspart {
namespace rail {
namespace {
using S = Stock;
constexpr double kRound = 620.0, kSpeed = 14.5;    // seconds between two trains the same way; metres a second
constexpr float kFrom = 300.0f, kTo = kPortalX1 - 9.5f;                // where the steel bridge starts; where the end house hides a wagon whole
const S kConsist[] = { S::Diesel, S::Diesel, S::BoxC, S::Box, S::Box, S::Tank, S::Tank, S::Tank, S::StackB, S::StackB, S::Stack, S::HopperB,
    S::HopperB, S::HopperB, S::Gondola, S::Flat, S::Flat,
                       S::BoxB, S::Box, S::BoxC, S::TankB, S::TankB, S::Hopper, S::Hopper, S::Hopper, S::Stack, S::Caboose };
constexpr int kLong = (int)(sizeof(kConsist) / sizeof(kConsist[0]));
const S kCut[] = { S::Switcher, S::Box, S::HopperB, S::Tank, S::BoxB, S::Gondola, S::BoxC };
constexpr int kCutLong = (int)(sizeof(kCut) / sizeof(kCut[0]));

// Metres from the front of the first to the middle of each.
template <int N> std::vector<float> places(const S (&all)[N]) {
    std::vector<float> at;
    float s = 0;
    for (S k : all) { const float h = stockSize(k).half; at.push_back(s + h); s += 2 * h + .82f; }
    return at;
}
// There and back over `len` in `T` seconds each way, standing `rest` at either end.
float shuttle(double t, double T, double rest, float len) {
    const double all = 2 * (T + rest), u = t - all * std::floor(t / all);
    auto ease = [&](double v) { return len * smoothstep01((float)(v / T)); };
    return u < T ? ease(u) : u < T + rest ? len : u < 2 * T + rest ? len - ease(u - T - rest) : 0.0f;
}

struct Goods final : Ride {
    size_t first = 0, last = 0;
    int used[(int)S::Count];
    enum { Table = 0, Extra };
    std::vector<float> train = places(kConsist), cut = places(kCut);
    void models(std::vector<NyModel>& all) override {
        first = all.size();
        for (int& u : used) u = -1;
        all.resize(first + Extra);
        auto need = [&](S s) {
            if (used[(int)s] >= 0) return;
            used[(int)s] = (int)all.size();
            all.emplace_back();
            stock(s, all.back().part, all.back().part);
        };
        for (S s : kConsist) need(s);
        for (S s : kCut) need(s);
        need(S::Steam);
        last = all.size();
        // The turntable: a girder bridge with rails, a hut for the man, a hoop of iron over the middle.
        NyPart& p = all[first + Table].part;
        SimpleMeshData& m = p.of(NySkin::Metal);
        const float R = kTableR - .25f;
        for (float s : { -1.0f, 1.0f }) {
            box(m, Vec3(s * 1.55f, .12f, 0), Vec3(.10f, .30f, R), kPaintDark);
            box(p.of(NySkin::Planks), Vec3(s * 1.32f, .10f, 0), Vec3(.50f, .035f, R), kPlank * .7f);
            box(m, Vec3(s * kGauge, .10f, 0), Vec3(.036f, .10f, R), kRailHead);
            for (int i = 0; i < 9; ++i) beam(m, Vec3(s * 1.72f, .3f, -R + 2 * R * (float)i / 8), Vec3(s * 1.72f, 1.35f, -R + 2 * R * (float)i / 8),
                .02f, kSun);
            for (float y : { .85f, 1.35f }) beam(m, Vec3(s * 1.72f, y, -R), Vec3(s * 1.72f, y, R), .02f, kSun);
            bar(m, Vec3(s * 1.95f, .2f, 0), Vec3(s * 1.95f, 5.6f, 0), X * .09f, Z * .12f, kPaintDark);
        }
        bar(m, Vec3(-2.05f, 5.6f, 0), Vec3(2.05f, 5.6f, 0), Y * .12f, Z * .12f, kPaintDark);
        box(p.of(NySkin::Wood), Vec3(2.55f, 1.35f, R - 1.6f), Vec3(.62f, 1.1f, .8f), kOxblood);
        box(p.of(NySkin::Metal), Vec3(2.55f, 1.75f, R - 1.6f), Vec3(.64f, .32f, .55f), kPane);
        box(p.of(NySkin::Metal), Vec3(2.55f, 2.50f, R - 1.6f), Vec3(.75f, .05f, .95f), kFrameDark);
        box(p.of(NySkin::Planks), Vec3(2.45f, .18f, R - 1.6f), Vec3(.75f, .06f, .95f), kPlank * .6f);
    }
    void pose(std::vector<NyModel>& all, double seconds, float) override {
        for (size_t i = first; i < last; ++i) all[i].at.clear();
        auto put = [&](S s, const Mat4& a) { all[(size_t)used[(int)s]].at.push_back(a); };
        // On two trucks, each where the deck is: so a wagon noses down as the slope begins.
        auto rolling = [&](S s, float x, float way) {
            const float h = stockSize(s).half - 1.8f, a = highY(x - h), b = highY(x + h);
            const Vec3 at(x, .5f * (a + b) + kHighRail, kHighZ - way * kHighTrack);
            put(s, nykit::pose(at, way * HALF_PI, std::atan2((b - a) * way, 2 * h)));
        };
        // Never both at once: the one going west leaves when the other is in.
        for (int k = 0; k < 2; ++k) {
            const double t = seconds + .5 * kRound * (double)k, u = t - kRound * std::floor(t / kRound);
            const float way = k ? -1.0f : 1.0f, front = (float)(u * kSpeed);
            for (int i = 0; i < kLong; ++i) {
                const float s = front - train[(size_t)i];
                if (s < 0 || s > kTo - kFrom) continue;
                rolling(kConsist[i], way > 0 ? kFrom + s : kTo - s, way);
            }
        }
        // The yard engine at the west end of its cut. It pushes, waits, and pulls back.
        const float base = 2360.0f + shuttle(seconds, 78.0, 16.0, 330.0f);
        for (int i = 0; i < kCutLong; ++i) put(kCut[i], nykit::pose(Vec3(base + cut[(size_t)i], kRailTop, roadZ(kShuntRoad)), HALF_PI));
        // The table turns end for end, slowly, with the engine on it.
        const double turn = 2 * (70.0 + 50.0), u = seconds - turn * std::floor(seconds / turn);
        const float a = HALF_PI + PI * (u < 70 ? smoothstep01((float)(u / 70)) : u < 120 ? 1.0f : 1 + smoothstep01((float)((u - 120) / 70)));
        all[first + Table].at.push_back(nykit::pose(Vec3(kTableX, 0, kTableZ), a));
        put(S::Steam, nykit::pose(Vec3(kTableX, kRailTop, kTableZ), a));
    }
    const Vec3 kSun = Vec3(.66f, .45f, .06f), kFrameDark = Vec3(.09f, .09f, .09f);
};
} // namespace
} // namespace rail

std::unique_ptr<Ride> goodsTrains() { return std::make_unique<rail::Goods>(); }
} // namespace queenspart
} // namespace pm
