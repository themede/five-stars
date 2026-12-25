// ny_queens - the third borough with everything standing in it at once: the pieces
// keep out of each other, the pool and the triangles hold, every place with a use can
// be walked to from the bridge road, and all that moves is cheap.
//
//   bash build_ny/queens/q.sh ny_queens <every Queens source but Roads and Blocks> [-- pictures | walk]
#include "ny_queens_common.cpp"
#include <chrono>
using namespace qt;

struct Piece { const char* name; void (*make)(const Here&, NyDetail&); };
static const Piece kPieces[] = {
    { "bridge", bridge }, { "railway", railway }, { "viaduct", viaduct }, { "yard", yard }, { "avenue", avenue }, { "market", market },
    { "eating", eating }, { "homes", homes }, { "worship", worship }, { "repairs", repairs }, { "stores", stores }, { "studios", studios },
    { "fairground", fairground }, { "graves", graves }, { "riverside", riverside }, { "airfield", airfield } };

// How deep two boxes stand in one another; under 0 they do not touch.
static float depth(const NewYork::Solid& a, const NewYork::Solid& b) {
    return std::min({ a.half.x + b.half.x - std::fabs(a.center.x - b.center.x), a.half.y + b.half.y - std::fabs(a.center.y - b.center.y),
                      a.half.z + b.half.z - std::fabs(a.center.z - b.center.z) });
}
static void clashes(const Bench& b, const std::vector<NyDetail>& d) {
    std::printf("== the pieces against each other\n");
    struct One { NewYork::Solid s; int piece; };
    std::vector<One> all;
    for (size_t i = 0; i < d.size(); ++i) for (const NewYork::Solid& s : d[i].solids) all.push_back({ s, (int)i });
    std::sort(all.begin(), all.end(), [](const One& a, const One& c) { return a.s.center.x - a.s.half.x < c.s.center.x - c.s.half.x; });
    int bad = 0;
    std::map<std::pair<int, int>, int> who;
    for (size_t i = 0; i < all.size(); ++i)
        for (size_t j = i + 1; j < all.size() && all[j].s.center.x - all[j].s.half.x < all[i].s.center.x + all[i].s.half.x; ++j) {
            if (all[i].piece == all[j].piece || depth(all[i].s, all[j].s) < .12f) continue;
            ++bad;
            if (who[{ std::min(all[i].piece, all[j].piece), std::max(all[i].piece, all[j].piece) }]++ < 3)
                std::printf("        %s and %s at %.1f %.1f %.1f\n", kPieces[all[i].piece].name, kPieces[all[j].piece].name, all[j].s.center.x,
                    all[j].s.center.y, all[j].s.center.z);
        }
    check(bad == 0, "solids of one piece in those of another", bad);
    // What the street itself has at the kerb: trees, lamps, hydrants. And the iron legs of the bridge.
    bad = 0;
    for (const One& o : all)
        for (const NewYork::Solid& w : b.walls) {
            if (std::max(w.half.x, w.half.z) > .5f || depth(o.s, w) < .08f) continue;
            if (bad++ < 8) std::printf("        %s on a tree, lamp or hydrant at %.1f %.1f\n", kPieces[o.piece].name, w.center.x, w.center.z);
        }
    check(bad == 0, "solids on the kerb's trees, lamps and hydrants", bad);
    // A label twice, a place on a place.
    bad = 0;
    std::vector<NyPlace> places;
    for (const NyDetail& q : d) places.insert(places.end(), q.places.begin(), q.places.end());
    for (size_t i = 0; i < places.size(); ++i) for (size_t j = i + 1; j < places.size(); ++j)
        if (length(places[i].pos - places[j].pos) < .5f && bad++ < 4) std::printf("        %s and %s in one place\n", places[i].name, places[j].name);
    check(bad == 0, "places on top of each other", bad);
}
static void budgets(Bench& b, const std::vector<NyDetail>& each, const NyDetail& d) {
    std::printf("== all of it\n");
    for (size_t i = 0; i < each.size(); ++i) {
        size_t t = 0, v = 0;
        for (const NyPart& p : each[i].parts) { t += p.tris(); for (const SimpleMeshData& m : p.skin) v += m.verts.size(); }
        std::printf("        %-10s %7zu triangles %8zu corners %5zu solids\n", kPieces[i].name, t, v, each[i].solids.size());
    }
    size_t whole = 0, always = 0, worst = 0;
    Vec3 at;
    struct Patch { Vec3 lo, hi; float range; size_t tris; };
    std::vector<Patch> patches;
    for (const NyPart& p : d.parts) {
        whole += p.tris();
        if (p.range <= 0) { always += p.tris(); continue; }
        Patch q{ Vec3(1e9f, 1e9f, 1e9f), Vec3(-1e9f, -1e9f, -1e9f), p.range, p.tris() };
        p.bounds(q.lo, q.hi);
        patches.push_back(q);
    }
    for (float x = 1890; x < 3620; x += 24)
        for (float z = 900; z < 2010; z += 24) {
            size_t n = 0;
            for (const Patch& q : patches) if (sq(std::max({ q.lo.x - x, x - q.hi.x, 0.0f })) + sq(std::max({ q.lo.z - z, z - q.hi.z,
                0.0f })) < sq(q.range)) n += q.tris;
            if (n > worst) { worst = n; at = Vec3(x, 0, z); }
        }
    std::printf("        %zu parts, %zu solids, %zu lamps, %zu rooms, %zu places; busiest %.0f %.0f\n", d.parts.size(), d.solids.size(),
        d.lamps.size(), d.rooms.size(), d.places.size(), at.x, at.z);
    size_t corners = 0;
    for (const NyPart& p : d.parts) for (const SimpleMeshData& m : p.skin) corners += m.verts.size();
    std::printf("        about %.0f MB on the graphics card\n", ((double)corners * sizeof(SimpleVertex) + 12.0 * (double)whole) / 1048576);
    check(whole < 5500000, "triangles in all", (double)whole);
    check(always < 900000, "triangles always drawn", (double)always);
    check(worst < 220000, "most triangles within range of one place", (double)worst);
    check(d.rooms.size() >= 8, "rooms to walk into", (double)d.rooms.size());
    b.city.addSolids(d.solids);
    std::vector<NewYork::Solid> close;
    int most = 0, over = 0;
    for (float x = 1880; x < 3620; x += 24)
        for (float z = 900; z < 2010; z += 24) {
            b.city.solidsNear(Vec3(x, 0, z), b.city.cfg.solidLoad, close);
            over += (int)close.size() > b.city.cfg.solidSlots;
            if ((int)close.size() > most) { most = (int)close.size(); at = Vec3(x, 0, z); }
        }
    std::printf("        most boxes round %.0f %.0f\n", at.x, at.z);
    check(over == 0, "places over the collision pool; the most asked for is", most);
}
static void moving() {
    std::printf("== all that moves\n");
    auto m = makeQueens();
    size_t at = 0, tris = 0;
    const auto t0 = std::chrono::steady_clock::now();
    const int n = 20000;
    for (int i = 0; i < n; ++i) m->update(5000 + i / 60.0, 20, Vec3(2500, 2, 1300));
    const double us = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t0).count() / n;
    for (const NyModel& k : m->models) { at += k.at.size(); tris += k.at.size() * k.part.tris(); }
    std::printf("        %zu models, %zu standing, %zu triangles if all were in sight\n", m->models.size(), at, tris);
    check(us < 300, "microseconds a frame, one core", us);
}
// Near enough to use it: beside a lounger counts as well as on it.
static bool usable(const NyWalker& body, const NyPlace& p) {
    for (float down = 0; down <= .61f; down += .15f) if (body.reached(p.pos - Vec3(0, down, 0), std::max(1.0f, p.radius))) return true;
    return false;
}
// From the pavement by the bridge road to every place anybody can use. The borough is
// flooded a tile at a time, in the tile the place stands in: that every corner of the
// pavement hangs together is ny_queens_plan's to say.
static void onFoot(const Bench& b, const NyDetail& d) {
    std::printf("== on foot\n");
    NyDetail none;                                   // the solids are in the city by now
    int missed = 0, asked = 0;
    std::vector<const NyPlace*> away;
    std::map<std::pair<int, int>, std::vector<const NyPlace*>> tiles;
    for (const NyPlace& p : d.places) if (covers(p.pos.x, p.pos.z)) tiles[{ (int)(p.pos.x / 80), (int)(p.pos.z / 80) }].push_back(&p);
    for (const auto& [key, list] : tiles) {
        const Vec3 lo(80.0f * key.first - 90, -4, 80.0f * key.second - 90), hi = lo + Vec3(260, 40, 260);
        NyWalker body(b.city, none, lo, hi);
        // A start on a pavement: just inside a kerb at the middle of a block's side.
        std::vector<const NyPlace*> left = list;
        asked += (int)list.size();
        for (const NyBlock& q : b.town.blocks) {
            const Vec3 from(.5f * (q.px0 + q.px1) + 1.3f, 0, q.pz0 + 1.7f);
            if (left.empty()) break;
            if (from.x < lo.x + 2 || from.x > hi.x - 2 || from.z < lo.z + 2 || from.z > hi.z - 2 || !body.flood(from)) continue;
            left.erase(std::remove_if(left.begin(), left.end(), [&](const NyPlace* p) { return usable(body, *p); }), left.end());
        }
        away.insert(away.end(), left.begin(), left.end());
    }
    // Behind a wall whose gate is in the next street but one: the same again with more ground in sight.
    while (!away.empty()) {
        const Vec3 o = away.front()->pos, lo(o.x - 300, -4, o.z - 300), hi = lo + Vec3(600, 40, 600);
        NyWalker body(b.city, none, lo, hi);
        const NyPlace* first = away.front();
        // Where a lift goes to; that the lift itself is walked to is asked like any other place.
        for (const NyPlace& l : d.places) {
            if (l.use != NyUse::Lift || length(l.to - o) > 60 || std::none_of(d.places.begin(), d.places.end(), [&](const NyPlace& q) {
                return &q != &l && q.use == NyUse::Lift && length(q.to - l.pos) < 3; })) continue;
            if (body.flood(l.to)) away.erase(std::remove_if(away.begin(), away.end(), [&](const NyPlace* p) { return p->pos.y > 3 && usable(body,
                *p); }), away.end());
        }
        if (away.empty() || away.front() != first) continue;
        for (const NyBlock& q : b.town.blocks) {
            const Vec3 from(.5f * (q.px0 + q.px1) + 1.3f, 0, q.pz0 + 1.7f);
            if (from.x < lo.x + 2 || from.x > hi.x - 2 || from.z < lo.z + 2 || from.z > hi.z - 2 || body.reached(from) || !body.flood(from)) continue;
            away.erase(std::remove_if(away.begin(), away.end(), [&](const NyPlace* p) { return usable(body, *p); }), away.end());
        }
        for (size_t i = 0; i < away.size();) {
            const NyPlace* p = away[i];
            if (p != first && length(p->pos - o) > 60) { ++i; continue; }
            ++missed;
            std::printf("        cannot be walked to: %s at %.1f %.1f %.1f\n", p->name, p->pos.x, p->pos.y, p->pos.z);
            away.erase(away.begin() + (long long)i);
        }
    }
    check(missed == 0, "places that cannot be walked to", missed);
    check(asked > 40, "places asked about", asked);
}

int main(int argc, char** argv) {
    Bench b;
    std::vector<NyDetail> d;
    for (const Piece& p : kPieces) d.push_back(made(b, p.make));
    NyDetail all;
    buildQueens(b.city, b.net, all);
    if (wants(argc, argv, "pictures")) {
        for (auto make : { elTrains, goodsTrains, marketRide, workRides, parkRides, planes }) addRide(all, make, 5000, 15);
        struct { const char* name; Vec3 eye, to; float fov; } at[] = {
            { "all_over", Vec3(1900, 420, 700), Vec3(2750, 0, 1500), 60 }, { "all_east", Vec3(3560, 260, 2020), Vec3(2700, 0, 1350), 62 },
            { "all_avenue", Vec3(2560, 1.7f, 1337.5f), Vec3(2700, 5, 1331), 66 }, { "all_platform", Vec3(2700, 11.8f, 1322.6f), Vec3(2830, 10, 1330),
                66 },
            { "all_homes", Vec3(3007, 1.7f, 1100), Vec3(3003, 3, 1200), 64 }, { "all_gate", Vec3(1990, 1.7f, 960), Vec3(2010, 5, 1100), 66 } };
        for (const auto& p : at) if (argc < 3 || wants(argc, argv, p.name)) picture(b, all, p.name, p.eye, p.to, p.fov);
        return 0;
    }
    clashes(b, d);
    budgets(b, d, all);
    moving();
    onFoot(b, all);
    return done();
}
