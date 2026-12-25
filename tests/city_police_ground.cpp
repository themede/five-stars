// city_police_ground.cpp - where a body fits, what an eye sees, doors, stairs, ways.
//   bash build_ny/police/b.sh city_police_ground
#include "city_police_town.h"
using namespace pm;

int main() {
    static PoliceTown t;
    double a = nowMs();
    t.build(false);
    std::printf("the district %.0f ms\n", nowMs() - a);
    a = nowMs();
    t.ground.init(t.city, t.net, t.walk, &t.d);
    const PoliceGround& g = t.ground;
    std::printf("the ground %.0f ms: %zu boxes, %zu rooms, %zu doors, %zu stations\n", nowMs() - a, g.boxes(), g.rooms().size(), g.doors().size(), g.stations().size());
    for (const PoliceStation& s : g.stations()) std::printf("  station %.0f %.0f: %zu stairs\n", s.at.x, s.at.z, s.stairs.size());
    int street = 0, with = 0;
    std::vector<char> has(g.rooms().size(), 0);
    for (const PoliceDoor& d : g.doors()) has[(size_t)d.room] = 1;
    for (size_t i = 0; i < has.size(); ++i) if (std::fabs(g.rooms()[i].lo.y) < .5f) { ++street; with += has[i]; }
    std::printf("  %d rooms at the street, %d with a door of their own\n", street, with);
    check(with > 80, "many rooms have a door to the street", with);
    check(g.stations().size() >= 5, "stations have stairs", (double)g.stations().size());
    bool front = false;
    for (const PoliceDoor& d : g.doors()) front = front || !std::strcmp(g.rooms()[(size_t)d.room].name, "Precinct front desk");
    check(front, "the precinct has a front door");

    // As many squares as a second of a chase asks for, and what each costs.
    a = nowMs();
    int fit = 0;
    for (int i = 0; i < 200000; ++i) fit += g.fits(Vec3(-400.0f + (float)(i % 1000) * .8f, 0, -600.0f + (float)(i / 1000) * 3.1f));
    std::printf("  fits: %.0f ns, %d of 200000\n", (nowMs() - a) * 5.0, fit);
    a = nowMs();
    int saw = 0;
    for (int i = 0; i < 100000; ++i) { const Vec3 p(-400.0f + (float)(i % 500) * 1.6f, 1.6f, -600.0f + (float)(i / 500) * 5.0f); saw += g.sees(p, p + Vec3(28.0f * std::sin((float)i), .1f, 28.0f * std::cos((float)i))); }
    std::printf("  sees: %.0f ns, %d of 100000\n", (nowMs() - a) * 10.0, saw);

    // Ways: across town by the pavements, round corners by the squares, down into a station.
    std::vector<Vec3> way;
    Vec3 from(-50, 0, -300), to(300, 0, 60);
    g.settle(from, .3f, 6); g.settle(to, .3f, 6);
    a = nowMs();
    const bool long_ = g.road(from, to, way);
    std::printf("  the long way %.3f ms, %zu places\n", nowMs() - a, way.size());
    check(long_, "a way across town");
    int found = 0, tried = 0, steps = 0, wall = 0;
    double spent = 0;
    uint32_t rng = 7;
    for (int i = 0; i < 200; ++i) {
        Vec3 p, q;
        if (!t.walk.randomSpot(Vec3(0, 0, -200), 0, 500, rng, p) || !t.walk.randomSpot(p, 15, 40, rng, q)) continue;
        if (!g.settle(p, .3f, 2) || !g.settle(q, .3f, 2)) continue;
        PoliceWay w;
        w.begin(p, q, .3f);
        const double b = nowMs();
        while (w.step(g, 200) == PoliceWay::Busy) {}
        spent += nowMs() - b;
        ++tried; found += w.state() == PoliceWay::Found; steps += w.opened();
        Vec3 at = p;
        for (const Vec3& k : w.way()) { if (!g.line(at, k, .24f)) ++wall; at = k; }
    }
    std::printf("  %d searches: %d squares each, %.2f us a square\n", tried, steps / tried, 1000 * spent / steps);
    check(found == tried, "every place on a pavement is reached from the next", (double)found / tried);
    check(wall == 0, "no leg of a way goes through anything", wall);
    int down = 0, all = 0;
    for (const PoliceStation& s : g.stations()) for (const Vec3& h : s.stairs) {
        // The nearest vault: a floor under the ground to be reached by that stair.
        Vec3 deep(h.x, -5.5f, h.z);
        bool ok = false;
        for (float r = 2; r < 22 && !ok; r += 1.0f) for (int k = 0; k < 16 && !ok; ++k) {
            const Vec3 q = h + Vec3(r * std::sin(.3927f * (float)k), 0, r * std::cos(.3927f * (float)k));
            for (float y : { -3.6f, -4.4f, -5.2f }) { const float f = g.floor(q.x, q.z, y); if (f < -2.5f && f > -8 && g.fits(Vec3(q.x, f, q.z))) { deep = Vec3(q.x, f, q.z); ok = true; break; } }
        }
        if (!ok) { std::printf("    nothing under %.1f %.1f\n", h.x, h.z); continue; }
        ++all;                                   // a stair to a cellar shop has no hall under it
        PoliceWay w;
        w.begin(h, deep, .28f, .8f, 9000);
        while (w.step(g, 500) == PoliceWay::Busy) {}
        const bool there = w.state() == PoliceWay::Found && !w.way().empty() && std::fabs(w.way().back().y - deep.y) < 1.2f;
        if (!there) std::printf("    stair %.1f %.1f: %d squares, ends at y %.2f of %.2f\n", h.x, h.z, w.opened(), w.way().empty() ? 0.0f : w.way().back().y, deep.y);
        down += there;
    }
    check(down * 10 >= all * 9, "stairs lead down", (double)down / std::max(all, 1));
    std::printf("  %s; %s; heading %s\n", g.street(from).c_str(), g.corner(to).c_str(), g.heading(Vec3(1, 0, 1)));
    return verdict();
}
