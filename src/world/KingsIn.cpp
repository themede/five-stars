#include "KingsIn.h"
#include "KingsInKit.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <tuple>

namespace pm {
namespace kingsin {
namespace {
// A finger's breadth is left to the neighbours on both sides so that no two walls lie
// in one plane. 0 north, 1 south, 2 west, 3 east: the way the front looks.
const Lot kLots[(int)Place::Count] = {
    { "BAR", 2509.0f, 2528.0f, 351.0f, 368.22f, 3, bar },
    { "BAGELS", 2509.0f, 2528.0f, 387.73f, 395.83f, 3, bagels },
    { "PIZZERIA", 2509.0f, 2528.0f, 395.93f, 405.83f, 3, pizzeria },
    { "ROASTER", 2509.0f, 2528.0f, 405.93f, 416.69f, 3, roaster },
    { "RECORDS", 2509.0f, 2528.0f, 416.79f, 426.30f, 3, records },
    { "BARBER", 2509.0f, 2528.0f, 426.40f, 433.48f, 3, barber },
    { "PAWNBROKER", 2552.0f, 2571.0f, 474.55f, 485.11f, 2, pawnbroker },
    { "HARDWARE", 2552.0f, 2571.0f, 494.83f, 504.13f, 2, hardware },
    { "FISHMONGER", 2552.0f, 2571.0f, 504.23f, 513.19f, 2, fishmonger },
    { "TATTOO", 2552.0f, 2571.0f, 523.01f, 529.89f, 2, tattooist },
    { "PHARMACY", 2552.0f, 2571.0f, 540.69f, 548.60f, 2, pharmacy },
    { "SYNAGOGUE", 2422.10f, 2445.16f, 351.0f, 368.0f, 1, synagogue },
    { "MUSIC HOUSE", 2460.06f, 2466.58f, 351.0f, 368.0f, 1, musicHouse },
    { "PARLOUR", 2450.52f, 2457.79f, 424.0f, 441.0f, 0, parlourHouse },
    { "BOARDING", 2429.44f, 2436.47f, 424.0f, 441.0f, 0, boardingHouse },
    { "YARDS", 2414.0f, 2509.0f, 351.0f, 424.0f, 1, yards },
    { "EMPTY LOT", 2472.34f, 2485.76f, 424.0f, 441.0f, 0, emptyLot },
    { "CHURCH", 2223.03f, 2243.9f, 351.0f, 424.0f, 1, church },
    { "ALLEY", 2192.0f, 2222.0f, 351.0f, 441.0f, 1, alley },
    { "LIBRARY", 2390.0f, 2414.0f, 483.65f, 510.05f, 2, library },
    { "SCHOOL", 2236.75f, 2280.0f, 459.0f, 531.0f, 1, school },
    { "GARDEN", 2214.15f, 2235.15f, 505.0f, 548.6f, 0, gardens },
    { "POOL", 2228.45f, 2278.05f, 62.0f, 129.0f, 0, swimmingPool },
    { "STUDIOS", 2121.0f, 2148.0f, 404.75f, 440.95f, 3, studios },
    { "TROLLEYS", 2121.0f, 2148.0f, 484.35f, 517.35f, 3, trolleyBarn },
    { "SUGAR WORKS", 1994.0f, 2021.0f, 74.35f, 105.45f, 2, sugarWorks },
};

void append(SimpleMeshData& to, const SimpleMeshData& from) {
    const auto base = (decltype(from.idx)::value_type)to.verts.size();
    to.verts.insert(to.verts.end(), from.verts.begin(), from.verts.end());
    to.idx.reserve(to.idx.size() + from.idx.size());
    for (auto i : from.idx) to.idx.push_back((decltype(from.idx)::value_type)(base + i));
}
// Twenty-six houses hand over some hundreds of patches, each a draw call for every
// material in it. Those that come and go together are made one.
void gather(std::vector<NyPart>&& parts, NyDetail& out) {
    std::map<std::tuple<int, int, int>, NyPart> cells;
    for (NyPart& p : parts) {
        if (p.empty()) continue;
        Vec3 lo(1e9f, 1e9f, 1e9f), hi(-1e9f, -1e9f, -1e9f);
        p.bounds(lo, hi);
        const float range = p.range <= 0    ? 0.0f
                            : p.range > 150 ? 250.0f
                            : p.range > 80  ? 110.0f
                            : p.range > 45  ? 60.0f
                            : p.range > 30  ? 42.0f
                                            : 26.0f;
        const float size = range <= 0 ? 160.0f : range > 200 ? 70.0f : range > 100 ? 48.0f : range > 50 ? 30.0f : range > 30 ? 22.0f : 16.0f;
        const Vec3 c = (lo + hi) * .5f;
        NyPart& q = cells[{ (int)range, (int)std::floor(c.x / size), (int)std::floor(c.z / size) }];
        q.range = range;
        for (int i = 0; i < (int)NySkin::Count; ++i) append(q.skin[i], p.skin[i]);
        append(q.glow, p.glow);
        append(q.paint, p.paint);
    }
    for (auto& c : cells) out.parts.push_back(std::move(c.second));
}
// The city keeps a pool of 1400 boxes about the walker. A wall comes from the kits in
// pieces, a shelf stands inside another box: what makes one box together becomes one.
void join(std::vector<NewYork::Solid>& s, size_t from) {
    const float slack = .03f, gap = .05f;
    auto of = [](const Vec3& v, int k) { return k == 0 ? v.x : k == 1 ? v.y : v.z; };
    for (bool again = true; again;) {
        again = false;
        for (size_t i = from; i < s.size(); ++i)
            for (size_t j = i + 1; j < s.size(); ++j) {
                NewYork::Solid &a = s[i], &b = s[j];
                if (a.deck != b.deck || a.rail != b.rail) continue;
                // An upper window and the wall under and over it: nobody tells them from one wall.
                const bool pane = a.surface != b.surface && ((a.surface == Surface::Glass && a.center.y - a.half.y > 2) ||
                                                                (b.surface == Surface::Glass && b.center.y - b.half.y > 2));
                int same = 0, along = -1;
                bool aHolds = true, bHolds = true, touch = true;
                for (int k = 0; k < 3; ++k) {
                    const float a0 = of(a.center, k) - of(a.half, k), a1 = of(a.center, k) + of(a.half, k), b0 = of(b.center, k) - of(b.half, k),
                                b1 = of(b.center, k) + of(b.half, k);
                    const bool within = pane && k != 1 && std::max(a1 - a0, b1 - b0) < .4f &&
                                        std::min(a1, b1) - std::max(a0, b0) > .9f * std::min(a1 - a0, b1 - b0);    // thinner, but in the wall
                    if (within || (std::fabs(a0 - b0) < slack && std::fabs(a1 - b1) < slack)) ++same;
                    else along = k;
                    aHolds = aHolds && b0 > a0 - .02f && b1 < a1 + .02f;
                    bHolds = bHolds && a0 > b0 - .02f && a1 < b1 + .02f;
                    // Between a wall and the same wall a floor higher there is the floor.
                    const float reach = k == 1 && std::min(a.half.x, a.half.z) < .2f && std::min(a.half.y, b.half.y) > .5f ? .42f : gap;
                    touch = touch && a0 < b1 + reach && b0 < a1 + reach;
                }
                if (bHolds && !aHolds) {
                    a = b;
                    aHolds = true;
                }
                if (!aHolds) {
                    if (same < 2 || along < 0 || !touch || (a.surface != b.surface && !pane)) continue;
                    if (a.surface == Surface::Glass) a.surface = b.surface;
                    const Vec3 lo(std::min(a.center.x - a.half.x, b.center.x - b.half.x), std::min(a.center.y - a.half.y, b.center.y - b.half.y),
                        std::min(a.center.z - a.half.z, b.center.z - b.half.z));
                    const Vec3 hi(std::max(a.center.x + a.half.x, b.center.x + b.half.x), std::max(a.center.y + a.half.y, b.center.y + b.half.y),
                        std::max(a.center.z + a.half.z, b.center.z + b.half.z));
                    a.center = (lo + hi) * .5f;
                    a.half = (hi - lo) * .5f;
                }
                s.erase(s.begin() + (std::ptrdiff_t)j);
                --j;
                again = true;
            }
    }
}
}
const Lot& lotOf(Place p) { return kLots[(int)p]; }
void raise(Place p, NyDetail& out) {
    const size_t from = out.solids.size();
    lotOf(p).build(planOf(p), out);
    join(out.solids, from);
    if (p != Place::Shul) return;
    // The seat of a pew keeps a body out by itself; its thin back needs no box of its own.
    auto back = [](const NewYork::Solid& b) {
        return b.surface == Surface::Wood && std::min(b.half.x, b.half.z) < .07f && b.half.y < .3f && b.center.y < 1.0f;
    };
    out.solids.erase(std::remove_if(out.solids.begin() + (std::ptrdiff_t)from, out.solids.end(), back), out.solids.end());
}
}    // namespace kingsin

void buildKingsIn(const NewYork&, const RoadNet&, NyDetail& out) {
    kingsin::book().people.clear();
    kingsin::book().moving.clear();
    std::vector<NyPart> before;
    before.swap(out.parts);
    for (int i = 0; i < (int)kingsin::Place::Count; ++i) { kingsin::raise((kingsin::Place)i, out); }
    std::vector<NyPart> ours;
    ours.swap(out.parts);
    out.parts.swap(before);
    kingsin::gather(std::move(ours), out);
}
}    // namespace pm
