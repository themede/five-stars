// ny_drive - the player's own chassis driven over New York by RouteDriver, and
// the map that finds it the way.
//
//   ny_drive            every check
//   ny_drive <n>        one route, with a line of numbers a second
#include "../src/game/CityMap.h"
#include "../src/game/DeckContact.h"
#include "../src/world/Ground.h"
#include "../src/world/NewYork.h"
#include "../src/world/Roads.h"
#include "../src/world/Water.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>

using namespace pm;

static int g_bad = 0, g_all = 0;
static void check(bool ok, const char* what) {
    ++g_all;
    if (!ok) ++g_bad;
    std::printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
}

struct Trip { const char* name; Vec3 from, to; float yaw; bool usesDeck; };

struct Result {
    bool there = false, found = false, onRoad = true;
    float time = 0, length = 0, top = 0, off = 0, high = 0, drop = 0, jolt = 0, deckTime = 0;
    int rails = 0;
};

static Result drive(const RoadNet& net, const NewYork& city, const CityMap& map, const Trip& t, bool talk) {
    Result r;
    std::vector<int> ways;
    float s0, s1;
    r.found = map.findPath(t.from, t.yaw, true, t.to, ways, s0, s1);
    if (!r.found) return r;
    for (int w : ways)
        if (net.link(w / 2).lanes[w & 1] == 0) r.onRoad = false;
    const std::vector<RoutePoint> line = map.driveLine(ways, s0, s1);
    if (line.size() < 2) return r;
    for (size_t i = 0; i + 1 < line.size(); ++i) r.length += length(line[i + 1].p - line[i].p);

    static Ground ground;                       // dry and flat, as the street is
    GroundProbe probe;
    probe.ground = &ground;
    probe.decks = &city.decks();
    probe.refY = line[0].p.y;
    Vehicle car;
    car.init(CarKind::Sports);
    car.setGroundHeightFn(&GroundProbe::cb, &probe);
    const Vec3 d = line[1].p - line[0].p;
    car.place(line[0].p, std::atan2(d.x, d.z));
    RouteDriver driver;
    driver.set(line);
    const float dt = 1.0f / 60.0f;
    float lastVy = 0;
    for (r.time = 0; r.time < 420.0f; r.time += dt) {
        if (driver.finished(car.position())) { r.there = true; break; }
        CarInput in;
        driver.drive(car, in);
        shiftForDriver(car, in);
        probe.refY = car.position().y - car.spec.cgHeight;
        car.update(dt, in);
        if (holdOnDeck(car, city.decks(), car.position().y - car.spec.cgHeight + 0.15f)) ++r.rails;
        const Vec3 p = car.position();
        const float floor = probe.height(p.x, p.z);
        r.top = std::max(r.top, car.speedKmh());
        r.off = std::max(r.off, driver.off());
        r.high = std::max(r.high, p.y);
        r.drop = std::max(r.drop, floor - p.y);
        if (floor > 1.0f) r.deckTime += dt;
        const float vy = car.velocity().y;
        if (r.time > 1.0f) r.jolt = std::max(r.jolt, std::fabs(vy - lastVy) / dt);
        lastVy = vy;
        if (talk && (int)(r.time / dt) % 60 == 0)
            std::printf("%5.0f  (%7.1f %5.2f %7.1f)  %5.1f km/h  off %.2f  rails %d\n", r.time, p.x, p.y, p.z, car.speedKmh(), driver.off(), r.rails);
    }
    return r;
}

int main(int argc, char** argv) {
    RoadNet net;
    NewYork::layRoads(net);
    net.finish();
    NewYork city;
    city.build(net);
    CityMap map;
    map.setRoads(&net);
    map.setBounds(-900, -1100, 2820, 1500);

    const float north = 0.0f, east = 0.5f * PI;
    const Trip trips[] = {
        { "Fifth Avenue to First Avenue by street", Vec3(-54, 0, -150), Vec3(610, 0, 100), north, false },
        { "up the ramp, north on River Drive, down again", Vec3(612, 0, -640), Vec3(612, 0, 700), east, true },
        { "south on River Drive", Vec3(612, 0, 700), Vec3(612, 0, -640), east, true },
        { "over the bridge to Rock Island and round the loop", Vec3(-420, 0, 120), Vec3(1470, 12, 240), north, true },
        { "back from the island into Midtown", Vec3(1300, 14, 246), Vec3(-300, 0, 60), -east, true },
        { "from one corner of the district to the other", Vec3(-660, 0, -900), Vec3(612, 0, 1050), north, false },
        { "over both spans to Ropewalk Heights", Vec3(-420, 0, 120), Vec3(2262, 0, 670), north, true },
        { "from the park to the beach", Vec3(-54, 0, -150), Vec3(2300, 0, -655), north, true },
        { "from the beach back over the river", Vec3(2300, 0, -655), Vec3(430, 0, -300), -east, true },
        { "off the rock and into the borough", Vec3(1466, 10, 240), Vec3(2372, 0, 560), PI, true },
        { "from the borough's far corner to the lofts", Vec3(2705, 0, -600), Vec3(1985, 0, 800), north, false },
    };
    const int count = (int)(sizeof(trips) / sizeof(trips[0]));
    if (argc > 1) {
        const Result r = drive(net, city, map, trips[std::atoi(argv[1]) % count], true);
        std::printf("there %d in %.0f s, %.0f m, top %.0f\n", r.there, r.time, r.length, r.top);
        return r.there ? 0 : 1;
    }

    // ---- the map ----------------------------------------------------------
    {
        CityMap m;
        m.setRoads(&net);
        m.setBounds(-900, -1100, 2820, 1500);
        MapInput in;
        m.open(Vec3(-54, 0, -150));
        m.update(in, Vec3(-54, 0, -150));
        bool round = true;
        for (int i = 0; i < 20; ++i) {
            const Vec3 w(-54.0f + 20.0f * (float)i, 0, -150.0f + 13.0f * (float)i);
            float x, y;
            m.toScreen(w, x, y);
            round = round && lengthXZ(m.toWorld(x, y) - w) < 0.05f;
        }
        check(round, "a place on the map and its pixel are the same place");
        float x0, y0, x1, y1;
        m.toScreen(Vec3(0, 0, 0), x0, y0);
        m.toScreen(Vec3(100, 0, 100), x1, y1);
        check(x1 > x0 && y1 < y0, "east is right and north is up");
        // Zoom about the cursor.
        in.mouseX = 900; in.mouseY = 200;
        const Vec3 under = m.toWorld(900, 200);
        in.wheel = 2;
        m.update(in, Vec3());
        in.wheel = 0;
        for (int i = 0; i < 90; ++i) m.update(in, Vec3());
        check(lengthXZ(m.toWorld(900, 200) - under) < 1.0f, "the wheel zooms about the cursor");
        // A drag moves the map and sets nothing; a click sets the marker.
        const Vec3 before = m.centre();
        in.mouseDown = in.mouseClicked = true;
        m.update(in, Vec3());
        in.mouseClicked = false;
        for (int i = 0; i < 10; ++i) { in.mouseX -= 12; m.update(in, Vec3()); }
        in.mouseDown = false;
        m.update(in, Vec3());
        check(std::fabs(lengthXZ(m.centre() - before) * m.pixelsPerMetre() - 120.0f) < 2.0f && !m.hasMarker(), "a drag pans and leaves no marker");
        in.mouseX = 640; in.mouseY = 360;
        const Vec3 aim = m.toWorld(640, 360);
        in.mouseDown = in.mouseClicked = true;
        m.update(in, Vec3());
        in.mouseDown = in.mouseClicked = false;
        const bool changed = m.update(in, Vec3());
        check(changed && m.hasMarker() && lengthXZ(m.marker() - aim) < 0.1f, "a click sets the marker where it was made");
        m.updateRoute(Vec3(-54, 0, -150), 0.0f, true);
        check(m.route().size() > 2 && m.routeLength() > 10.0f, "the marker has a way to it");
        const float far_ = m.routeLength();
        const Vec3 on = m.route()[2];
        m.updateRoute(on, 0.0f, true);
        check(m.routeLength() < far_, "going along it makes it shorter");
        m.updateRoute(m.marker(), 0.0f, true);
        check(!m.hasMarker(), "getting there takes the marker away");
        in.wheel = -40;
        m.update(in, Vec3());
        in.wheel = 0;
        for (int i = 0; i < 200; ++i) m.update(in, Vec3());
        float ax, ay, bx, by;
        m.toScreen(Vec3(-900, 0, -1100), ax, ay);
        m.toScreen(Vec3(2820, 0, 1500), bx, by);
        check(bx - ax > 0.0f && ay - by <= 720.5f, "zoomed right out, both boroughs are on the page");
    }

    // ---- on foot it never sends anybody up a highway ----------------------
    {
        std::vector<int> ways;
        float a, b;
        bool clean = map.findPath(Vec3(612, 0, -640), 0, false, Vec3(612, 0, 700), ways, a, b);
        for (int w : ways) clean = clean && !net.link(w / 2).fast();
        check(clean, "a walk keeps off the highways");
    }

    // ---- the driving ------------------------------------------------------
    for (const Trip& t : trips) {
        const Result r = drive(net, city, map, t, false);
        std::printf("      %s: %.0f m in %.0f s, top %.0f km/h, highest %.1f m, %.0f s on decks, off the line %.2f m, below the road %.2f m, jolt %.1f g, rail steps %d\n",
                    t.name, r.length, r.time, r.top, r.high, r.deckTime, r.off, r.drop, r.jolt / 9.81f, r.rails);
        char what[160];
        std::snprintf(what, sizeof(what), "%s: arrives", t.name);
        check(r.found && r.there, what);
        check(r.onRoad, "  ... never against a one way road");
        check(r.drop < 0.30f, "  ... never falls through the road");
        check(r.jolt < 4.0f * 9.81f, "  ... nothing to trip over on it");
        check(!t.usesDeck || (r.deckTime > 8.0f && r.top > 60.0f), "  ... and used the highway at highway speed");
    }
    std::printf("%d of %d failed\n", g_bad, g_all);
    return g_bad ? 1 : 0;
}
