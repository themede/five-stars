// NyStreet.cpp - the walk round every block.
//
// A pavement is three strips. Along the kerb, a metre: iron, paper, rubbish. Along
// the wall, what is left: stalls, terraces, cellar doors. Between them two metres
// nobody may stand in. What goes where follows the block: money on the avenues,
// bags and bins outside homes, pallets outside warehouses.
#include "NyStreet.h"
#include "NyStreetKit.h"
#include <algorithm>

namespace pm {
using namespace nystreet;
namespace {

constexpr float kKerbDeep = 1.05f;          // the kerb strip
constexpr float kLane = 2.0f;               // kept clear behind it

// What a stretch of pavement is like to walk along.
enum Mood : int { Avenue = 0, Local, Office, Homes, Works, Edge, Moods };

struct Chance { int item; int weight[Moods]; };
//                                   avenue local office homes works edge
const Chance kKerbMix[] = {
    { (int)Kerb::Meter,             { 4,  6,  5,  4,  0,  3 } }, { (int)Kerb::PayBox,   { 4,  3,  3,  1,  0,  1 } },
    { (int)Kerb::Papers,            { 6,  4,  4,  1,  0,  2 } }, { (int)Kerb::Bikes,    { 5,  5,  4,  3,  1,  3 } },
    { (int)Kerb::Phone,             { 3,  2,  1,  0,  1,  1 } }, { (int)Kerb::Screen,   { 6,  2,  3,  0,  0,  1 } },
    { (int)Kerb::Alarm,             { 3,  3,  3,  3,  2,  2 } }, { (int)Kerb::Relay,    { 3,  3,  4,  3,  1,  2 } },
    { (int)Kerb::Planter,           { 4,  1,  5,  1,  0,  2 } }, { (int)Kerb::Bollards, { 6,  1,  9,  0,  5,  2 } },
    { (int)Kerb::Bags,              { 4,  7,  4, 11,  4,  3 } }, { (int)Kerb::Cans,     { 0,  2,  0,  9,  4,  2 } },
    { (int)Kerb::Steam,             { 2,  1,  1,  0,  1,  0 } }, { (int)Kerb::Drum,     { 0,  0,  1,  0,  5,  1 } },
    { (int)Kerb::Boxes,             { 2,  3,  2,  4,  3,  1 } }, { (int)Kerb::Pallets,  { 0,  1,  1,  0, 10,  1 } },
    { (int)Kerb::Cart,              { 3,  2,  1,  0,  0,  0 } }, { (int)Kerb::Cones,    { 1,  1,  1,  0,  1,  1 } } };
const Chance kWallMix[] = {
    { (int)Wall::Fruit,             { 3,  5,  0,  0,  0,  1 } }, { (int)Wall::Cafe,     { 5,  4,  0,  0,  0,  1 } },
    { (int)Wall::Docks,             { 4,  2,  0,  0,  0,  1 } }, { (int)Wall::Hatch,    { 2,  7,  1,  6,  0,  2 } },
    { (int)Wall::Bins,              { 0,  2,  2, 12,  4,  3 } }, { (int)Wall::Skip,     { 0,  1,  0,  1,  7,  2 } },
    { (int)Wall::Crates,            { 0,  3,  1,  0,  9,  2 } }, { (int)Wall::Board,    { 6,  8,  4,  0,  0,  2 } },
    { (int)Wall::Siamese,           { 5,  2, 10,  1,  3,  2 } }, { (int)Wall::Flag,     { 4,  1,  1,  0,  0,  0 } },
    { (int)Wall::Dig,               { 2,  1,  0,  0,  1,  1 } }, { (int)Wall::Flowers,  { 2,  2,  0,  0,  0,  1 } } };
// Metres from one thing to the next: along the kerb, along the wall.
const float kKerbGap[Moods] = { 9.8f, 13.5f, 40.0f, 41.0f, 37.0f, 54.0f };
const float kWallGap[Moods] = { 19.0f, 21.0f, 60.0f, 54.0f, 50.0f, 80.0f };

template <size_t N> int draw(const Chance (&mix)[N], int mood, uint32_t& rng) {
    int all = 0;
    for (const Chance& c : mix) all += c.weight[mood];
    int at = dice(rng, all);
    for (const Chance& c : mix) if ((at -= c.weight[mood]) < 0) return c.item;
    return mix[0].item;
}

class Dresser {
public:
    Dresser(const NewYork& city, const RoadNet& net, NyDetail& out) : m_city(city), m_net(net), m_out(out) { m_plan.build(city, net); }

    void run() {
        // The big things first; the small ones find room round them.
        buildYards(m_city, m_plan, m_sheets, m_out);
        std::vector<Side> sides;
        for (const NyBlock& b : m_city.blocks()) sidesOf(b, sides);
        buildMarks(m_city, m_net, m_plan, m_sheets, m_out);
        uint32_t seed = 0x51DEA1u;
        for (const Side& s : sides) {
            uint32_t rng = (seed = seed * 1664525u + 1013904223u) | 1u;
            for (int i = 0; i < 3; ++i) rnd(rng);
            const Mood mood = moodOf(s);
            const bool plain = s.block->zone == NyZone::Landmark || s.block->zone == NyZone::Park;
            if (!plain) {
                if (mood == Avenue || mood == Local) stairs(s, rng);
                sheds(s, rng);
            }
            if (s.avenue && !s.railway) stop(s, rng);
            pits(s, rng);
            if (!plain) wall(s, mood, rng);
            kerb(s, mood, rng);
            if (!plain && s.avenue) gratings(s, rng);
        }
        m_sheets.road.into(m_out);
        m_sheets.small.into(m_out);
        m_sheets.middle.into(m_out);
        m_sheets.large.into(m_out);
        m_sheets.tall.into(m_out);
    }

private:
    void sidesOf(const NyBlock& b, std::vector<Side>& out) const {
        if (b.zone == NyZone::Shore) return;
        const Vec3 E(1, 0, 0), N(0, 0, 1);
        const struct { Vec3 from, along, in; float len, wide; } all[4] = {
            { Vec3(b.px0, 0, b.pz0), E, N, b.px1 - b.px0, b.z0 - b.pz0 }, { Vec3(b.px0, 0, b.pz1), E, -N, b.px1 - b.px0, b.pz1 - b.z1 },
            { Vec3(b.px0, 0, b.pz0), N, E, b.pz1 - b.pz0, b.x0 - b.px0 }, { Vec3(b.px1, 0, b.pz0), N, -E, b.pz1 - b.pz0, b.px1 - b.x1 } };
        for (int i = 0; i < 4; ++i) {
            if (all[i].len < 24.0f || all[i].wide < 3.2f) continue;
            const Vec3 p = all[i].from + all[i].along * (.5f * all[i].len) - all[i].in * 3.0f;
            const int link = m_net.nearestLink(p, 0.2f);
            if (link < 0 || m_net.link(link).fast()) continue;
            Side s;
            s.block = &b;
            s.from = all[i].from; s.along = all[i].along; s.in = all[i].in;
            s.len = all[i].len; s.wide = all[i].wide;
            s.avenue = i >= 2;
            if (s.avenue) { for (int a = 0; a < ny::kAvenues; ++a) if (std::fabs(p.x - ny::kAvenueX[a]) < 8.0f) s.road = a; }
            else s.road = (int)std::lround((p.z + 960.0f) / 80.0f);
            s.railway = s.avenue && s.road == 4 && s.from.z < 150.0f;
            out.push_back(s);
        }
    }

    static Mood moodOf(const Side& s) {
        const NyZone z = s.block->zone;
        if (z == NyZone::Warehouse) return Works;
        if (z == NyZone::Park) return Edge;
        if (s.avenue) return z == NyZone::Tower || z == NyZone::Midrise || z == NyZone::Landmark ? Avenue : Local;
        if (z == NyZone::Strip) return Edge;
        return z == NyZone::Tower || z == NyZone::Midrise || z == NyZone::Landmark ? Office : Homes;
    }

    // Books d0..d1 by i0..i1 of a pavement if it is free and people can still get by.
    bool take(const Side& s, float d0, float d1, float i0, float i1, float high, float gap, bool walkable = true) {
        if (d0 < 4.9f || d1 > s.len - 4.9f) return false;      // corners belong to both streets
        const Rect r = s.rect(d0, d1, i0, i1);
        if (!m_plan.clear(r, 0, high, Plan::Old | Plan::Own, gap) || !m_plan.clear(r, 0, high, Plan::Keep) || !m_plan.clear(r, 0, high, Plan::Flat)) return false;
        if (m_plan.ceiling(r) < high + 1.0f) return false;
        m_plan.add(r, 0, high, Plan::Own);
        if (walkable && !m_plan.passable(s, d0, d1)) { m_plan.undo(); return false; }
        return true;
    }
    NyPatches& sheet(int size) { return size == 0 ? m_sheets.small : size == 1 ? m_sheets.middle : m_sheets.large; }

    bool putKerb(const Side& s, Kerb what, float d, uint32_t& rng, float gap = .35f) {
        const Item& i = kerbItem(what);
        const float in = .12f + .5f * i.deep, half = .5f * i.len;
        if (!take(s, d - half, d + half, in - .5f * i.deep, in + .5f * i.deep, i.high, gap)) return false;
        const Vec3 at = s.spot(d, in);
        Kit k(sheet(i.size).at(at), m_out, Frame::facing(at, s.in));
        i.make(k, rng, i.len);
        return true;
    }
    bool putWall(const Side& s, Wall what, float d, uint32_t& rng, float gap = .35f) {
        const Item& i = wallItem(what);
        const float back = s.wide - .06f, half = .5f * i.len;
        if (back - i.deep < kKerbDeep + kLane - .30f) return false;
        if (!take(s, d - half, d + half, back - i.deep, back, i.high, gap)) return false;
        const Vec3 at = s.spot(d, back - .5f * i.deep);
        Kit k(sheet(i.size).at(at), m_out, Frame::facing(at, -s.in));
        i.make(k, rng, i.len);
        return true;
    }

    // Down to the trains, near a corner: about one avenue corner in five.
    void stairs(const Side& s, uint32_t& rng) {
        if (!s.avenue || rnd(rng) > .18f) return;
        const bool far_ = rnd(rng) < .5f;
        for (float d = 8.0f; d < 20.0f; d += 1.0f)
            if (putWall(s, Wall::Subway, far_ ? s.len - d : d, rng, .6f)) return;
    }

    // A stop on the right hand side of an avenue, where a bus would pull in after a junction.
    void stop(const Side& s, uint32_t& rng) {
        const int link = m_net.nearestLink(s.spot(.5f * s.len, -2.0f), .5f);
        if (link < 0 || rnd(rng) > .18f) return;
        for (float d = 16.0f; d < s.len - 14.0f; d += 1.5f)
            if (putKerb(s, Kerb::Shelter, d, rng, .5f)) return;
    }

    // Fronts of buildings on this side, as stretches of it.
    struct Front { float a, b, top; };
    void fronts(const Side& s, std::vector<Front>& out) const {
        out.clear();
        for (const CityFacade& f : s.block->facades) {
            if (f.upper) continue;
            const Vec3 h(f.half.x * s.along.x + f.half.z * s.along.z, 0, 0);
            const float face = dot(f.center - s.from, s.in) - (std::fabs(s.in.x) * f.half.x + std::fabs(s.in.z) * f.half.z);
            if (face > s.wide + 2.6f || face < s.wide - .5f) continue;
            const float d = dot(f.center - s.from, s.along);
            out.push_back({ d - h.x, d + h.x, f.center.y + f.half.y });
        }
        std::sort(out.begin(), out.end(), [](const Front& p, const Front& q) { return p.a < q.a; });
    }

    // One frontage in twelve has a shed. It takes the longest piece of its building's
    // front that has no tree and no lamp in it.
    void sheds(const Side& s, uint32_t& rng) {
        if (s.railway) return;                          // it has a roof already, and columns
        std::vector<Front> all;
        fronts(s, all);
        const float i0 = .22f, i1 = s.wide - .12f;
        for (const Front& f : all) {
            if (rnd(rng) > .113f) continue;
            const float lo = std::max(f.a - .6f, 3.0f), hi = std::min(f.b + .6f, s.len - 3.0f);
            auto open = [&](float a, float b) {
                const Rect r = s.rect(a, b, i0, i1);
                return m_plan.clear(r, 0, 4.4f, Plan::Old | Plan::Own, .12f) && m_plan.clear(r, 0, 3.0f, Plan::Keep) && m_plan.ceiling(r) > 60.0f;
            };
            float a = lo, best0 = 0, best1 = 0;
            for (float d = lo; d + .5f <= hi; d += .5f) {
                if (!open(d, d + .5f)) { a = d + .5f; continue; }
                if (d + .5f - a > best1 - best0) { best0 = a; best1 = d + .5f; }
            }
            if (best1 - best0 > 26.0f) best1 = best0 + 26.0f;
            const float len = best1 - best0;
            if (len < 4.5f || !take(s, best0, best1, i0, i1, 4.4f, .1f, false)) continue;
            m_plan.undo();
            // The roof is over people, not in their way: only its posts are booked as things.
            const float net = f.top > 12.0f && rnd(rng) < .24f ? std::min(f.top - 1.5f, 24.0f) : 0.0f;
            const Vec3 at = s.spot(.5f * (best0 + best1), i0);
            Kit k(m_sheets.large.at(at), m_out, Frame::facing(at, s.in));
            shed(k, rng, len, i1 - i0, net);
            m_plan.add(s.rect(best0, best1, i0, i1), 2.45f, 30.0f, Plan::Own);
            m_plan.add(s.rect(best0, best1, i0 - .05f, i0 + .2f), 0, 2.5f, Plan::Own);
            m_plan.add(s.rect(best0, best1, i1 - .2f, i1 + .05f), 0, 2.5f, Plan::Own);
            ++made;
        }
    }

    // Earth and an edging of setts round every tree; one in five has an iron guard.
    void pits(const Side& s, uint32_t& rng) {
        for (const NyTree& t : s.block->trees) {
            const float d = dot(t.pos - s.from, s.along), in = dot(t.pos - s.from, s.in);
            if (in < 0 || in > 1.5f || d < 0 || d > s.len) continue;
            const Vec3 at = s.spot(d, 0);
            Kit k(m_sheets.small.at(at), m_out, Frame::facing(at, s.in));
            k.flat(k[S::Stone], -.95f, .22f, .95f, 1.58f, .024f, Vec3(.34f, .33f, .31f));
            k.flat(k[S::Plaster], -.82f, .34f, .82f, 1.46f, .036f, ink::soil * pick(rng, .8f, 1.3f));
            if (s.railway || rnd(rng) > .035f) continue;
            const Rect r = s.rect(d - .85f, d + .85f, .30f, 1.50f);
            if (!m_plan.clear(r, 0, 1, Plan::Own | Plan::Keep, .1f)) continue;
            m_plan.add(r, 0, .6f, Plan::Own);
            if (!m_plan.passable(s, d - 1, d + 1)) { m_plan.undo(); continue; }
            ++m_guards;
            SimpleMeshData& m = k[S::Metal];
            const Vec3 c[4] = { { -.85f, 0, .42f }, { -.85f, 0, 1.48f }, { .85f, 0, 1.48f }, { .85f, 0, .42f } };
            for (int i = 0; i < 4; ++i) k.pipe(m, c[i], c[i] + Vec3(0, .52f, 0), .018f, ink::iron, 4);
            for (int i = 0; i < 3; ++i)
                for (float y : { .18f, .48f }) k.pipe(m, c[i] + Vec3(0, y, 0), c[i + 1] + Vec3(0, y, 0), .012f, ink::iron, 3);
        }
    }

    void wall(const Side& s, Mood mood, uint32_t& rng) {
        std::vector<Front> all;
        fronts(s, all);
        for (float d = pick(rng, 4.0f, 10.0f); d < s.len - 5.0f; d += kWallGap[mood] * pick(rng, .55f, 1.5f)) {
            const Wall what = (Wall)draw(kWallMix, mood, rng);
            // Clear of the door, which is in the middle of a narrow front.
            float at = d;
            for (const Front& f : all)
                if (d > f.a && d < f.b && f.b - f.a < 10.0f) {
                    const float mid = .5f * (f.a + f.b), off = .5f * wallItem(what).len + .8f;
                    at = d < mid ? std::min(d, mid - off) : std::max(d, mid + off);
                }
            for (float slip : { 0.0f, 1.2f, -1.2f, 2.6f })
                if (putWall(s, what, at + slip, rng)) break;
        }
    }

    void kerb(const Side& s, Mood mood, uint32_t& rng) {
        // The columns of the elevated line have the first 1.2 m; a kerb strip starts
        // at 0.12, so on that avenue there is none.
        if (s.railway) return;
        if (mood == Avenue && m_clocks < 14 && rnd(rng) < .20f)
            for (float d = 20.0f; d < s.len - 10.0f; d += 2.0f) if (putKerb(s, Kerb::Clock, d, rng, .6f)) { ++m_clocks; break; }
        for (float d = pick(rng, 5.0f, 11.0f); d < s.len - 5.0f; d += kKerbGap[mood] * pick(rng, .5f, 1.5f)) {
            const Kerb what = (Kerb)draw(kKerbMix, mood, rng);
            if (what == Kerb::Meter) {                       // they come in a row
                for (int i = 0; i < 3; ++i) putKerb(s, what, d + 5.5f * (float)i, rng);
                d += 6.0f;
                continue;
            }
            for (float slip : { 0.0f, 1.0f, -1.0f, 2.2f })
                if (putKerb(s, what, d + slip, rng)) break;
        }
    }

    // The air of the railway below comes up in the middle of an avenue pavement: long
    // iron grilles in rows, flush with the slabs, so people simply walk over them.
    void gratings(const Side& s, uint32_t& rng) {
        if (rnd(rng) > .55f) return;
        const int n = 2 + dice(rng, 3);
        const float first = pick(rng, 9.0f, std::max(10.0f, s.len - 24.0f));
        for (int i = 0; i < n; ++i) {
            const float d = first + 3.1f * (float)i;
            const Rect r = s.rect(d - 1.4f, d + 1.4f, 1.85f, 2.85f);
            if (d + 5.0f > s.len || !m_plan.clear(r, 0, .05f, Plan::Old | Plan::Own | Plan::Flat, .05f)) continue;
            m_plan.add(r, 0, .05f, Plan::Flat);
            const Vec3 at = s.spot(d, 2.35f);
            Kit k(m_sheets.small.at(at), m_out, Frame::facing(at, s.in));
            SimpleMeshData& m = k[S::Metal];
            k.flat(m, -1.4f, -.5f, 1.4f, .5f, .024f, ink::steel * .8f);
            k.flat(m, -1.33f, -.43f, 1.33f, .43f, .035f, Vec3(.02f, .02f, .022f));
            for (int j = 0; j < 8; ++j) {
                const float x = -1.33f + .332f * ((float)j + .5f);
                k.flat(m, x - .05f, -.43f, x + .05f, .43f, .046f, ink::steel * .6f);
            }
        }
    }

    const NewYork& m_city;
    const RoadNet& m_net;
    NyDetail& m_out;
    Plan m_plan;
    Sheets m_sheets;
    int m_guards = 0, m_clocks = 0;
public:
    int made = 0;                                            // sheds
};

} // namespace

void buildNyStreet(const NewYork& city, const RoadNet& net, NyDetail& out) {
    Dresser d(city, net, out);
    d.run();
}

} // namespace pm
