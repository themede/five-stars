// NySignsLit.cpp - where the screens hang: the square, the pavements, the halls below.
#include "NySignsSpace.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace nysign {
using nyhouse::House;
using nyhouse::Kind;
namespace {

CityScreenPanel panel(const Wall& w, float x, float y, float z, float half, float high, int shape, cityscreen::Spot spot, int id, float range) {
    CityScreenPanel p;
    p.mid = w.at(x, y, z); p.right = w.u; p.half = half; p.high = high; p.shape = shape; p.spot = spot; p.id = id; p.range = range;
    return p;
}

// Giants stand on the ledge where a tower steps back, never on its windows' glass.
void giants(SignSite& c) {
    int id = 0;
    for (const House& h : c.town.houses()) {
        const Vec3 at = h.tiers[0].mid();
        const float sq = squareness(at);
        if (sq < .25f || h.tiers.size() < 2) continue;
        Dice g(h.seed * 7u + 1u);
        const float ledge = h.tiers[0].hi.y;
        for (int i : { 0, 2, 3, 1 }) {
            const nyhouse::Side s = c.town.side(h, 0, i), up = c.town.side(h, 1, i);
            const Wall w(s.f);
            const float back = dot(s.f.o - up.f.o, s.f.n);          // how deep the ledge is
            const bool avenue = std::fabs(s.f.n.x) > .5f;
            if (!s.street || back < .9f || ledge < 9 || ledge > 34 || !g.chance(avenue ? .95f * sq + .1f : .6f * sq)) continue;
            // A long ledge carries several side by side, large and small by turns.
            const float z = -.45f;
            for (float x = -s.half + .4f; x < s.half - 3; ) {
                bool stood = false;
                const float room = s.half - .4f - x;
                for (float hx : { 8.0f, 6.4f, 5.0f, 3.6f, 2.6f }) {
                    if (2 * hx > room || (hx > 6 && g.chance(.45f))) continue;
                    const bool tall = hx < 3 || (hx < 4 && g.chance(.5f));
                    const float high = tall ? hx * 16 / 9 : hx * 9 / 16, y0 = ledge + 1.0f + (high < 3 ? .8f : 0), mx = x + hx;
                    if (!c.space.free(w, mx - hx - .1f, mx + hx + .1f, y0 - .1f, y0 + 2 * high + .1f, z - .30f, .4f)) continue;
                    NyPart& p = c.sky.at(w.at(mx, 0, 0));
                    SimpleMeshData& iron = p.of(NySkin::Metal);
                    box(iron, w, mx, y0 + high, z - .14f, hx + .1f, high + .1f, .13f, hue::iron, Free);
                    for (float e = -.8f; e < .9f; e += .8f) {
                        box(iron, w, mx + e * hx, .5f * (ledge + y0), z - .14f, .07f, .5f * (y0 - ledge), .07f, hue::iron, Standing);
                        nymesh::beam(iron, w.at(mx + e * hx, y0 + 1.5f * high, z - .27f), w.at(mx + e * hx, y0 + 1.5f * high, -back), .05f,
                        hue::iron); }
                    c.screens.push_back(panel(w, mx, y0 + high, z + .02f, hx, high, tall ? cityscreen::Tall : cityscreen::Wide,
                        cityscreen::Spot::Square, id++, 420));
                    c.space.take(w, mx - hx - .1f, mx + hx + .1f, y0 - .7f, y0 + 2 * high + .2f, z - .30f, .1f);
                    x = mx + hx + g.in(.5f, 1.6f) + (1 - sq) * 9;
                    stood = true;
                    break;
                }
                if (!stood) x += 1.5f;
            }
        }
        // Upright ones on the piers between windows, both faces lit, for whoever comes along the wall.
        const nyhouse::Side s = c.town.side(h, 0, 0);
        if (!s.street || s.blind) continue;
        const nyhouse::Bays b = nyhouse::baysOf(h.tiers[0], 0);
        const Wall w(s.f);
        const bool avenue = std::fabs(s.f.n.x) > .5f;
        const int step = std::max(1, (int)std::lround((avenue ? 7.5f - 2.5f * sq : 14.0f) / b.dx));
        for (int side = 1; side < b.cols; side += step) {
            if (b.cols < 3 || !g.chance(.9f * sq)) continue;
            // Large over an avenue's pavement, small over a street's.
            const float hx = avenue ? g.chance(.5f) ? 1.35f : 1.05f : .82f, high = hx * 16 / 9, x = -b.pier(side),
                y0 = avenue ? g.chance(.35f) ? 8.6f : 5.7f : 5.2f, mid = .30f + hx;
            if (y0 + 2 * high + .5f > s.high || !c.space.free(w, x - .14f, x + .14f, y0 - .1f, y0 + 2 * high + .2f, .16f, mid + hx + .1f)) continue;
            SimpleMeshData& iron = c.mid.at(w.o).of(NySkin::Metal);
            box(iron, w, x, y0 + high, mid, .07f, high + .08f, hx + .08f, hue::iron, Free);
            for (float y : { .4f, 1.6f }) nymesh::beam(iron, w.at(x, y0 + y * high, -.01f), w.at(x, y0 + y * high, .24f), .035f, hue::iron);
            for (float e : { 1.0f, -1.0f }) c.screens.push_back(panel(w.to(x, y0 + high, mid).side(e), 0, 0, .085f, hx, high, cityscreen::Tall,
                cityscreen::Spot::Square, id++, 200));
            c.space.take(w, x - .14f, x + .14f, y0 - .1f, y0 + 2 * high + .2f, .16f, mid + hx + .1f);
        }
    }
}

// Shelters and the message columns on the kerb, known by their size: each gets a
// picture over the paper it was made with.
void pavements(SignSite& c) {
    const std::vector<NewYork::Solid> all = c.out.solids;
    int id = 0;
    for (const NewYork::Solid& s : all) {
        const bool alongX = s.half.x > s.half.z;
        const float thin = std::min(s.half.x, s.half.z), long_ = std::max(s.half.x, s.half.z);
        const Vec3 n = alongX ? Vec3(0, 0, 1) : Vec3(1, 0, 0);
        const bool shelter = std::fabs(thin - .07f) < .004f && std::fabs(long_ - .39f) < .02f && std::fabs(s.half.y - 1.15f) < .02f;
        const bool column = std::fabs(thin - .13f) < .004f && std::fabs(long_ - .43f) < .004f && std::fabs(s.half.y - 1.47f) < .004f;
        if (!shelter && !column) continue;
        ++id;
        const Vec3 foot(s.center.x, s.center.y - s.half.y, s.center.z);
        for (float e : { 1.0f, -1.0f }) {
            const Wall w(foot, n * e);
            if (shelter) c.screens.push_back(panel(w, 0, 1.29f, .110f, .35f, .87f, cityscreen::Tall, cityscreen::Spot::Shelter, id * 2 + (e < 0),
                60));
            else if (id % 2) c.screens.push_back(panel(w, 0, 2.175f, .153f, .36f, .64f, cityscreen::Tall, cityscreen::Spot::Shelter, id + (e < 0),
                60));
        }
    }
}

// Hung from the ceiling of a ticket hall, over the heads, read both ways.
void halls(SignSite& c) {
    int id = 0;
    const std::vector<NyRoom> rooms = c.out.rooms;
    for (const NyRoom& r : rooms) {
        const std::string name = r.name;
        if (name.size() < 5 || name.compare(name.size() - 5, 5, " hall") != 0 || r.hi.y > .5f) continue;
        const bool alongX = r.hi.x - r.lo.x > r.hi.z - r.lo.z;
        const Vec3 along = alongX ? Vec3(1, 0, 0) : Vec3(0, 0, 1), mid((r.lo.x + r.hi.x) * .5f, r.lo.y, (r.lo.z + r.hi.z) * .5f);
        const float len = .5f * (alongX ? r.hi.x - r.lo.x : r.hi.z - r.lo.z), wide = .5f * (alongX ? r.hi.z - r.lo.z : r.hi.x - r.lo.x),
            top = r.hi.y - r.lo.y;
        int hung = 0;
        for (float f : { -.35f, .35f, -.6f, .6f, 0.0f, -.15f, .15f }) for (float a : { 0.0f, -.4f, .4f }) {
            if (hung >= 2) break;
            const Wall w(mid + along * (f * len) + (alongX ? Vec3(0, 0, 1) : Vec3(1, 0, 0)) * (a * wide), along);
            const float hx = .50f, high = .28125f, y = 2.08f + high;
            // nor close before or behind a sign for the way
            if (y + high > top - .06f || !c.space.free(w, -hx - .1f, hx + .1f, y - high - .06f, y + high + .02f, -1.4f, 1.4f)) continue;
            SimpleMeshData& iron = c.fine.at(w.o).of(NySkin::Metal);
            box(iron, w, 0, y, 0, hx + .04f, high + .04f, .05f, hue::iron, Free);
            for (float e : { -.38f, .38f }) nymesh::beam(iron, w.at(e, y + high, 0), w.at(e, top, 0), .015f, hue::iron);
            for (float e : { 1.0f, -1.0f }) c.screens.push_back(panel(Wall(w.o, along * e), 0, y, .062f, hx, high, cityscreen::Wide,
                cityscreen::Spot::Subway, id++, 30));
            c.space.take(w, -hx - .1f, hx + .1f, y - high - .06f, y + high, -.12f, .12f);
            ++hung;
            break;
        }
    }
}
} // namespace

void hangScreens(SignSite& c) { giants(c); pavements(c); halls(c); }

} // namespace nysign
} // namespace pm
