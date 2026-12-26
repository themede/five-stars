// The cars at the kerbs: that nobody stands where nobody may, that a street is the same when one
// comes back, that whoever leaves or arrives touches nobody, what happens to one that is shot at,
// and what all of it costs.  Pictures: argument "street", "drive".
//   bash build_ny/cars/run.sh curb_cars src/game/CurbCars*.cpp src/world/NyCars*.cpp <the Kings> [-- street]
#include "ny_cars_view.cpp"
#include "../src/game/CurbCars.h"
#include "../src/world/NewYork.h"
#include "../src/world/NyDetail.h"
#include <chrono>
#include <map>
#include <memory>
#include <string>
using namespace pm;

static int g_checks = 0, g_failed = 0;
static void check(bool ok, const std::string& what, double got) {
    ++g_checks;
    if (!ok) ++g_failed;
    std::printf("  %s  %-86s %.3f\n", ok ? "ok  " : "FAIL", what.c_str(), got);
}

struct Rect2 { Vec3 c, u, v; float hu, hv; };               // on the ground
static Rect2 rectOf(const CurbPose& p, float less = 0) {
    const NyCarInfo& f = nyCarInfo(p.model);
    const Vec3 d(std::sin(p.yaw), 0, std::cos(p.yaw));
    return { p.pos, Vec3(d.z, 0, -d.x), d, .5f * f.wide - less, .5f * f.len - less };
}
// How deep two of them are in each other; 0 or less: apart.
static float depth(const Rect2& a, const Rect2& b) {
    float best = 1e9f;
    for (const Vec3& n : { a.u, a.v, b.u, b.v }) {
        const float ra = a.hu * std::fabs(dot(a.u, n)) + a.hv * std::fabs(dot(a.v, n)), rb = b.hu * std::fabs(dot(b.u, n)) + b.hv * std::fabs(dot(b.v, n));
        best = std::min(best, ra + rb - std::fabs(dot(b.c - a.c, n)));
    }
    return best;
}

struct Town {
    RoadNet net;
    NewYork city;
    Town() { NewYork::layRoads(net); net.finish(); city.build(net); }
};

static void places(const Town& t, const CurbCars& curb) {
    std::vector<Vec3> hydrants;
    for (const auto* all : { &t.city.blocks(), &t.city.kings() }) for (const NyBlock& b : *all) for (const CityFixture& f : b.fixtures) if (f.kind == FixtureKind::Hydrant) hydrants.push_back(f.base);
    const int n = (int)curb.places().size();
    int cars = 0, models[kNyCars] = {}, crooked = 0;
    float hydrant = 99, corner = 99, lane = 99, kerb = 99, deck = 1e9f;
    std::vector<CurbPose> all;
    for (int i = 0; i < n; ++i) {
        const CurbPlace& p = curb.places()[(size_t)i];
        const CurbCar c = curb.planned(i, 3, 12.5f);
        if (!c.here) continue;
        ++cars;
        ++models[(int)c.model];
        const CurbPose q = curb.pose(i, c);
        all.push_back(q);
        const Rect2 r = rectOf(q);
        for (const Vec3& h : hydrants) {
            const Vec3 d = h - r.c;
            if (lengthSq(d) < 100) hydrant = std::min(hydrant, std::max(std::fabs(dot(d, r.v)) - r.hv, 0.0f) + (std::fabs(dot(d, r.u)) > r.hu + 3 ? 99.0f : 0.0f));
        }
        const RoadLink& L = t.net.link(p.link);
        const Vec3 a = r.c - t.net.node(L.a).pos;
        const float s = dot(a, L.dir), over = std::fabs(dot(a, L.right));
        corner = std::min(corner, std::min(s - r.hv - L.trim[0], L.length - L.trim[1] - s - r.hv));
        lane = std::min(lane, over - r.hu - (L.halfWidth() - L.parking));
        kerb = std::min(kerb, L.halfWidth() - over - r.hu);
        deck = std::min(deck, t.city.decks().ceiling(r.c.x, r.c.z, .5f));
        crooked += c.turned;
    }
    std::printf("%d places in %zu groups and %zu squares, %d cars at half past twelve\n", n, curb.groups().size(), curb.cells().size(), cars);
    check(cars > 1500, "cars parked in the two boroughs", cars);
    check((double)cars / n > .6 && (double)cars / n < .97, "of the places taken at noon", (double)cars / n);
    check(hydrant > 2.5f, "metres kept from a hydrant along the kerb, at least", hydrant);
    check(corner > 5, "metres from a bumper to the crossing at the corner, at least", corner);
    check(lane > -.24f, "metres left between the broadest and the lane beside it, at least", lane);
    check(kerb > .02f, "metres to the kerb, at least", kerb);
    check(deck > 100, "nobody under a bridge's deck", deck);
    // Against each other: only near ones, by a grid of buckets.
    std::map<std::pair<int, int>, std::vector<int>> grid;
    float worst = -99;
    for (int i = 0; i < (int)all.size(); ++i) {
        const int x = (int)std::floor(all[(size_t)i].pos.x / 12), z = (int)std::floor(all[(size_t)i].pos.z / 12);
        for (int dx = -1; dx <= 1; ++dx) for (int dz = -1; dz <= 1; ++dz) for (int j : grid[{ x + dx, z + dz }]) worst = std::max(worst, depth(rectOf(all[(size_t)i]), rectOf(all[(size_t)j])));
        grid[{ x, z }].push_back(i);
    }
    check(worst < -.3f, "the closest two of them, metres apart", -worst);
    int kinds = 0, most = 0;
    for (int m : models) { kinds += m > 0; most = std::max(most, m); }
    check(kinds >= 28, "different models among them", kinds);
    check(most < cars / 6, "of the commonest, share", (double)most / cars);
    check(crooked > cars / 60 && crooked < cars / 12, "came in from the wrong side, share", (double)crooked / cars);
    for (int i = 0; i < kNyCars; ++i) std::printf("%s %d%s", nyCarInfo((NyCarId)i).name, models[i], i + 1 < kNyCars ? ", " : "\n");
    // Over the day.
    std::string line;
    int prev = -1, changed = 0;
    for (float h = 0; h < 24; h += 3) {
        int here = 0;
        for (int i = 0; i < n; ++i) here += curb.planned(i, 3, h).here;
        line += std::to_string((int)h) + "h " + std::to_string(here) + "  ";
        prev = here;
    }
    for (int i = 0; i < n; ++i) { const CurbCar a = curb.planned(i, 3, 10), b = curb.planned(i, 3, 15); changed += a.here != b.here || a.seed != b.seed; }
    std::printf("in the course of a day: %s\n", line.c_str());
    check(prev > 0 && changed > n / 3 && changed < n * 3 / 4, "places that have changed hands between ten and three, share", (double)changed / n);
    CurbCars again;
    again.survey(t.city, t.net);
    int other = (int)again.places().size() != n;
    for (int i = 0; i < n && !other; ++i) { const CurbCar a = curb.planned(i, 5, 17), b = again.planned(i, 5, 17); other += a.here != b.here || a.seed != b.seed || a.model != b.model; }
    check(other == 0, "the same town the second time", other);
    int close = 0;
    for (const CurbPlace& p : curb.places()) close += p.ahead < .6f;
    check(close == 0, "no two places nearer than a hand and a half", close);
}

// Where the test stands: on the pavement of a side street with cars on both sides.
static CurbFeed feedAt(const Town& t, const CurbCars& curb, float hour, int* place = nullptr) {
    CurbFeed f;
    f.day = 3; f.hour = hour;
    int best = 0;
    float score = 1e9f;
    for (int i = 0; i < (int)curb.places().size(); ++i) {
        const CurbPlace& p = curb.places()[(size_t)i];
        const float d = lengthXZ(p.at - Vec3(60, 0, -160)) + (p.side > 0 ? 0 : 40);
        if (d < score) { score = d; best = i; }
    }
    const CurbPlace& p = curb.places()[(size_t)best];
    const RoadLink& L = t.net.link(p.link);
    f.eye = p.at + L.right * ((float)p.side * 3.0f) + Vec3(0, 1.65f, 0);
    f.look = normalize(L.dir * (float)p.side - L.right * ((float)p.side * .35f) - Vec3(0, .08f, 0));
    f.player = f.eye - Vec3(0, 1.65f, 0);
    if (place) *place = best;
    return f;
}

static void hands(const Town& t) {
    auto own = std::make_unique<CurbCars>();
    CurbCars& curb = *own;
    curb.survey(t.city, t.net);
    int at = 0;
    CurbFeed f = feedAt(t, curb, 12, &at);
    curb.update(f, 1 / 60.0f);
    // The nearest modern car with somebody's alarm in it.
    int modern = -1;
    float away = 1e9f;
    for (int c : curb.awake()) for (int gi : curb.cells()[(size_t)c].groups) for (int i = curb.groups()[(size_t)gi].first; i < curb.groups()[(size_t)gi].first + curb.groups()[(size_t)gi].count; ++i) {
        const CurbCar k = curb.carAt(i);
        const float d = lengthXZ(curb.places()[(size_t)i].at - f.eye);
        if (k.here && nyCarInfo(k.model).year > 1986 && nyCarInfo(k.model).sort == NyCarSort::Saloon && k.seed % 11 > 1 && !k.turned && d < away) { away = d; modern = i; }
    }
    const CurbCar car = curb.carAt(modern);
    const NyCarInfo& n = nyCarInfo(car.model);
    CurbPose p = curb.pose(modern, car);
    const Vec3 dir(std::sin(p.yaw), 0, std::cos(p.yaw)), right(dir.z, 0, -dir.x);
    // Through its left hand window, from the road.
    CurbTrace hit;
    const Vec3 from = p.pos - right * 4 + Vec3(0, n.belt + .15f, 0);
    const bool met = curb.trace(from, right, 30, hit);
    check(met && hit.place == modern && dot(hit.nrm, right) < -.9f, "a round from the road meets the car it was aimed at", hit.t);
    curb.shoot(hit);
    auto count = [&](CurbEventKind k) { int m = 0; for (const CurbEvent& e : curb.events()) m += e.kind == k; return m; };
    CurbTrace low;
    curb.trace(p.pos - right * 4 + dir * n.axleF + Vec3(0, n.wheel, 0), right, 30, low);
    curb.shoot(low);
    check(!curb.isLoose(-1) && curb.isLoose(modern), "it is no longer like the others", 1);
    p = curb.pose(modern, car);
    check(p.broken == 1 << (int)NyCarPane::Left && p.flat == 1, "one window and one tyre", p.broken * 100 + p.flat);
    const float leftFront = transformPoint(p.world(), Vec3(-n.track, 0, n.axleF)).y, rightRear = transformPoint(p.world(), Vec3(n.track, 0, n.axleR)).y;
    check(leftFront < -.05f && rightRear > -.03f, "it leans on its flat tyre, metres down", leftFront);
    int blinks = 0, lit = 0;
    double sum = 0;
    bool was = false;
    int off = -1, glass = 0, tyres = 0, on = 0;
    for (int i = 0; i < 60 * 40; ++i) {
        curb.update(f, 1 / 60.0f);
        glass += count(CurbEventKind::Glass); tyres += count(CurbEventKind::Tyre); on += count(CurbEventKind::AlarmOn);
        for (const CurbEvent& e : curb.events()) if (e.kind == CurbEventKind::AlarmOff && e.car == modern) off = i;
        const bool now = curb.pose(modern, car).lit != 0;
        blinks += now && !was;
        lit += now;
        was = now;
        sum += std::fabs(curb.pose(modern, car).roll);
    }
    check(off > 60 * 20 && off < 60 * 30, "its alarm stops by itself, seconds", off / 60.0);
    check(blinks > 25 && blinks < 45, "its lamps blink meanwhile, times", blinks);
    check(curb.isLoose(modern), "it stays broken", 1);
    check(glass >= 1 && tyres >= 1 && on >= 1, "and the ones with ears have heard of it", glass + tyres + on);
    // At the door.
    CurbFound found;
    const bool there = curb.find(p.pos - right * (.5f * n.wide + .5f), 1.2f, found);
    check(there && found.place == modern && found.model == car.model, "the player finds it at his hand, metres", found.away);
    check(dot(found.door - p.pos, right) < -.5f * n.wide - .3f, "the door is on his side", dot(found.door - p.pos, right));
    check(curb.take(modern) && !curb.carAt(modern).here && !curb.isLoose(modern), "taken: the kerb is empty", 0);
    for (int i = 0; i < 600; ++i) curb.update(f, 1 / 60.0f);
    check(!curb.carAt(modern).here || curb.carAt(modern).seed != car.seed, "and it does not come back", 0);
    // A blast in the street.
    int loose = 0, broken = 0;
    const CurbPlace& here = curb.places()[(size_t)at];
    curb.blast(here.at - t.net.link(here.link).right * ((float)here.side * 2.6f) + Vec3(0, .1f, 0), 7);
    curb.update(f, 1 / 60.0f);
    for (const CurbPose& q : curb.loose()) { loose += !q.merged; broken += q.broken != 0; }
    check(broken >= 2 && loose >= broken, "cars with broken windows after a blast", broken);
    curb.bump(p.pos + dir * 7, 2, .3f);
    // Boxes to walk into.
    std::vector<NewYork::Solid> solids;
    curb.solidsNear(f.eye, 30, solids);
    int bad = 0;
    for (const NewYork::Solid& s : solids) bad += s.half.x > 4 || s.half.z > 4 || s.half.y > 1.7f || s.half.x < .4f || s.half.z < .4f || s.center.y - s.half.y < -.2f;
    check(solids.size() > 10 && bad == 0, "boxes within thirty metres, all of a car's size", (double)solids.size());
    {   // Asked again the list is the same, and a car that is taken leaves no box behind.
        const size_t first = solids.size();
        curb.solidsNear(f.eye, 30, solids);
        CurbFound q;
        int gone = -1;
        for (const CurbPlace& c : curb.places()) if (lengthXZ(c.at - f.eye) < 20 && curb.find(c.at, 1.2f, q) && curb.take(q.place)) { gone = q.place; break; }
        std::vector<NewYork::Solid> after = solids;
        curb.solidsNear(f.eye, 30, after);
        check(solids.size() == first && gone >= 0 && after.size() == first - 2, "the list of boxes does not grow, a taken car is out of it", (double)after.size());
    }
    int most = 0;
    for (int i = 0; i < (int)curb.places().size(); i += 37) {        // wherever he goes: the pool of boxes is shared with the houses
        CurbFeed g = f;
        g.eye = curb.places()[(size_t)i].at;
        curb.update(g, 0);
        solids.clear();
        curb.solidsNear(g.eye, 45, solids);
        most = std::max(most, (int)solids.size());
    }
    check(most < 240, "boxes within forty five metres, wherever one stands, at most", most);
    // Tomorrow the kerb is as the calendar has it.
    f.day = 4;
    curb.update(f, 1 / 60.0f);
    const CurbCar plan = curb.planned(modern, 4, 12), now = curb.carAt(modern);
    check(plan.here == now.here && plan.seed == now.seed, "the next day the calendar has the place again", 0);
}

// Half an hour on a pavement, with traffic of its own going by.
static void hour(const Town& t, bool verbose) {
    int left = 0, came = 0, vans = 0, events[(int)CurbEventKind::Count] = {}, jumps = 0, seenGone = 0, stuckEnds = 0;
    float worst = -99, fastest = 0;
    double cost = 0, worstCost = 0;
    int frames = 0, slow = 0;
    std::string where;
    for (int run = 0; run < 3; ++run) {
        auto own = std::make_unique<CurbCars>();
        CurbCars& curb = *own;
        curb.survey(t.city, t.net);
        RoadNet net = t.net;
        curb.survey(t.city, net);
        CurbFeed f = feedAt(t, curb, run == 0 ? 9.0f : run == 1 ? 13.0f : 17.0f);
        if (run == 2) { f.look = f.look * -1.0f; f.look.y = -.08f; }
        std::vector<CurbSight> road;
        f.road = &road;
        std::map<int, Vec3> last;
        std::map<int, int> age;
        const float dt = 1 / 30.0f;
        for (int i = 0; i < 30 * 600; ++i) {
            net.updateSignals(dt);
            f.hour += dt / 60;                               // an hour of the town takes a minute... of the test
            curb.update(f, dt);
            if (i > 0) { cost += curb.stats().microseconds; worstCost = std::max(worstCost, curb.stats().microseconds); ++frames; slow += curb.stats().microseconds > 300; }
            for (const CurbEvent& e : curb.events()) ++events[(int)e.kind];
            std::map<int, Vec3> now;
            for (const CurbBlock& b : curb.blocks()) {
                now[b.car] = b.pos;
                if (last.count(b.car)) jumps += length(b.pos - last[b.car]) > .45f;
                fastest = std::max(fastest, length(b.vel));
            }
            for (const auto& l : last) if (!now.count(l.first)) {
                const Vec3 d = l.second - f.eye;
                const bool inView = length(d) < 60 && dot(d, f.look) > .6f * length(d);
                bool parked = false;                         // it has become one of the parked ones
                for (const CurbEvent& e : curb.events()) parked = parked || (e.kind == CurbEventKind::Arrive && e.car == l.first);
                seenGone += inView && !parked;
            }
            last = now;
            if (i % 4) continue;
            // Every moving one against every parked one.
            for (const CurbPose& m : curb.loose()) if (m.moving)
                for (int c : curb.awake()) {
                    const CurbCars::Cell& cell = curb.cells()[(size_t)c];
                    if (m.pos.x < cell.lo.x - 5 || m.pos.x > cell.hi.x + 5 || m.pos.z < cell.lo.z - 5 || m.pos.z > cell.hi.z + 5) continue;
                    for (int gi : cell.groups) for (int k = curb.groups()[(size_t)gi].first; k < curb.groups()[(size_t)gi].first + curb.groups()[(size_t)gi].count; ++k) {
                        const CurbCar o = curb.carAt(k);
                        if (!o.here || lengthXZ(curb.places()[(size_t)k].at - m.pos) > 9) continue;
                        const float d = depth(rectOf(m), rectOf(curb.pose(k, o)));
                        if (d > worst) { worst = d; char b[160]; std::snprintf(b, sizeof b, "run %d t %.1f: %s at %.1f %.1f into %s", run, i * dt, nyCarInfo(m.model).name, m.pos.x, m.pos.z, nyCarInfo(o.model).name); where = b; }
                    }
                }
        }
        stuckEnds += curb.driving() > 3;
    }
    left = events[(int)CurbEventKind::PullOut]; came = events[(int)CurbEventKind::Arrive]; vans = events[(int)CurbEventKind::Unload];
    static const char* const names[] = { "alarm on", "off", "chirp", "glass", "tyre", "metal", "get in", "get out", "door", "engine", "pull out", "arrive", "horn", "unload", "ticket", "clamp" };
    std::printf("three times ten minutes on a pavement:");
    for (int i = 0; i < (int)CurbEventKind::Count; ++i) if (events[i]) std::printf(" %s %d,", names[i], events[i]);
    std::printf("\n");
    if (verbose) std::printf("closest: %s\n", where.c_str());
    check(left >= 12, "cars have pulled out", left);
    check(came >= 6, "cars have come and parked", came);
    check(vans >= 1, "deliveries", vans);
    check(events[(int)CurbEventKind::GetIn] >= left - 4 && events[(int)CurbEventKind::GetOut] >= came, "somebody got in or out each time", events[(int)CurbEventKind::GetIn] + events[(int)CurbEventKind::GetOut]);
    check(worst < .02f, "the closest a moving car came to a parked one, metres of overlap", worst);
    if (worst >= .02f) std::printf("        %s\n", where.c_str());
    check(jumps == 0, "none of them jumps", jumps);
    check(fastest < 9 && fastest > 5, "the fastest, m/s", fastest);
    check(seenGone == 0, "none of them vanished before one's eyes", seenGone);
    check(stuckEnds == 0, "no queue of drives left over", stuckEnds);
    check(cost / frames < 60, "a frame of it takes, microseconds", cost / frames);
    std::printf("        the dearest frame %.0f microseconds, %d of %d over 300\n", worstCost, slow, frames);
}

static void picture(const Town& t, float hour, const char* file, bool blown) {
    auto own = std::make_unique<CurbCars>();
    CurbCars& curb = *own;
    curb.survey(t.city, t.net);
    CurbFeed f = feedAt(t, curb, hour);
    curb.update(f, 1 / 30.0f);
    if (blown) { curb.blast(f.eye + f.look * 6 - Vec3(0, 1.5f, 0), 5); curb.update(f, .1f); }
    static std::map<int, std::unique_ptr<NyCarModel>> stock;
    auto model = [&](NyCarId id, int lod, int look) -> const NyCarModel& {
        auto& m = stock[(int)id * 8 + lod * 2 + look];
        if (!m) m = std::make_unique<NyCarModel>(makeNyCar(id, lod, look));
        return *m;
    };
    std::vector<carview::Item> items;
    std::vector<carview::Shade> shades;
    const RoadLink& L = t.net.link(t.net.nearestLink(f.eye, 8));
    // The two pavements and the walls behind them, so that it is a street.
    static SimpleMeshData walls;
    walls = SimpleMeshData();
    const Vec3 mid = t.net.node(L.a).pos;
    for (float e : { -1.0f, 1.0f }) {
        auto at = [&](float s, float o, float y) { return mid + L.dir * s + L.right * (e * o) + Vec3(0, y, 0); };
        const float w = L.halfWidth();
        nymesh::facing(walls, Vec3(0, 1, 0), at(0, w, .13f), at(L.length, w, .13f), at(L.length, w + 4.4f, .13f), at(0, w + 4.4f, .13f), Vec3(.30f, .30f, .29f));
        nymesh::facing(walls, L.right * -e, at(0, w, 0), at(L.length, w, 0), at(L.length, w, .13f), at(0, w, .13f), Vec3(.38f, .38f, .37f));
        for (int k = 0; k < 20; ++k) {
            const float a = 6 + (L.length - 12) * (float)k / 20, b = 6 + (L.length - 12) * (float)(k + 1) / 20, h = 11 + (float)((k * 7 + (e > 0)) % 5);
            nymesh::facing(walls, L.right * -e, at(a, w + 4.4f, 0), at(b, w + 4.4f, 0), at(b, w + 4.4f, h), at(a, w + 4.4f, h), k % 3 ? Vec3(.20f, .10f, .07f) : Vec3(.26f, .22f, .17f));
            for (float y = 1.4f; y < h - 2; y += 3) for (float q : { .28f, .72f }) nymesh::facing(walls, L.right * -e, at(lerpf(a, b, q) - .45f, w + 4.37f, y), at(lerpf(a, b, q) + .45f, w + 4.37f, y), at(lerpf(a, b, q) + .45f, w + 4.37f, y + 1.7f), at(lerpf(a, b, q) - .45f, w + 4.37f, y + 1.7f), Vec3(.05f, .06f, .07f));
        }
    }
    items.push_back({ &walls, Mat4::identity(), Vec3(1, 1, 1), carview::Street });
    int lods[3] = {};
    for (int c : curb.awake()) for (int gi : curb.cells()[(size_t)c].groups) for (int i = curb.groups()[(size_t)gi].first; i < curb.groups()[(size_t)gi].first + curb.groups()[(size_t)gi].count; ++i) {
        const CurbCar k = curb.carAt(i);
        const CurbPose p = curb.pose(i, k);
        if (!k.here || dot(p.pos - f.eye, f.look) < -3) continue;
        const float d = lengthXZ(p.pos - f.eye);
        const int lod = d < 14 ? 0 : d < 55 ? 1 : 2;
        ++lods[lod];
        carview::addCar(items, shades, model(k.model, lod, k.look), p.world(), k.paint, p.broken);
    }
    carview::Canvas c(1600, 900);
    carview::shoot(c, 0, 0, 1600, 900, items, shades, f.eye, f.eye + f.look, 55);
    c.save(file);
    std::printf("%s: eye %.1f %.1f %.1f, target %.1f %.1f %.1f; %d + %d + %d cars\n", file, f.eye.x, f.eye.y, f.eye.z, f.eye.x + 10 * f.look.x, f.eye.y + 10 * f.look.y, f.eye.z + 10 * f.look.z, lods[0], lods[1], lods[2]);
}

int main(int argc, char** argv) {
    const std::string what = argc > 1 ? argv[1] : "";
    auto own = std::make_unique<Town>();
    const Town& t = *own;
    if (what == "street") { picture(t, 12.5f, "street_noon.bmp", false); picture(t, 12.5f, "street_blast.bmp", true); return 0; }
    CurbCars curb;
    const auto t0 = std::chrono::steady_clock::now();
    curb.survey(t.city, t.net);
    std::printf("surveyed in %.1f ms\n", std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count());
    places(t, curb);
    hands(t);
    hour(t, what == "where");
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed != 0;
}
