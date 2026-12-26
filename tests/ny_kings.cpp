// ny_kings - the second borough: its blocks, what stands on them, what moves there,
// whether a person can get about in it - and that the first one is as it was.
//
//   part.sh ny_kings src/world/Kings*.cpp
//   ny_kings pictures        ... and look at it: ny_kings_<name>.bmp
#include "ny_walk.h"
#include "../src/world/KingsKit.h"
#include "../src/world/Roads.h"
#include "../src/world/Water.h"
#include <cstring>

using namespace pm;

static int g_bad = 0;
static void check(bool ok, const char* what) {
    if (!ok) ++g_bad;
    std::printf("  %s  %s\n", ok ? "ok  " : "FAIL", what);
}

struct Hash {
    uint64_t h = 1469598103934665603ull;
    void i(uint32_t u) { h = (h ^ u) * 1099511628211ull; }
    void f(float v) { uint32_t u; std::memcpy(&u, &v, 4); i(u); }
    void v(const Vec3& a) { f(a.x); f(a.y); f(a.z); }
};

// Taken from the first borough before the second was laid (ce39a8b), the blocks again
// after its brick was given more colours (ee44461), after twelve towers were opened and after half the brick
// turned pale and the brownstones got their stone (tints and skins only, no box moved). When the first
// is changed on purpose, put the numbers this prints here.
static void west(const NewYork& city, const RoadNet& net) {
    Hash h;
    for (const NyBlock& b : city.blocks()) {
        h.f(b.x0); h.f(b.z1); h.f(b.top);
        for (const NyBox& x : b.boxes) { h.v(x.center); h.v(x.half); h.v(x.tint); h.i((uint32_t)x.skin * 8 + x.solid * 4 + x.drawn * 2 + x.fence); }
        for (const CityFacade& f : b.facades) { h.v(f.center); h.v(f.half); h.i((uint32_t)f.variant); h.i(f.faces); }
        for (const CityFixture& f : b.fixtures) { h.v(f.base); h.i((uint32_t)f.kind); }
        for (const CityLamp& l : b.lamps) h.v(l.pos);
        for (const NyTree& t : b.trees) { h.v(t.pos); h.f(t.height); h.i((uint32_t)t.seed); }
    }
    Hash r, p;
    for (int i = 0; i < net.linkCount(); ++i) {
        const RoadLink& L = net.link(i);
        if (net.node(L.a).pos.x >= 760 || net.node(L.b).pos.x >= 760) continue;
        for (int d = 0; d < 2; ++d)
            for (int j = 0; j < L.lanes[d]; ++j) { const LaneRef q{ i, d, j }; r.v(net.lanePoint(q, 0)); r.v(net.lanePoint(q, net.laneLength(q))); }
    }
    for (int i = 0; i < net.nodeCount(); ++i) if (net.node(i).pos.x < 760) p.f(net.node(i).phase);
    std::printf("        first borough: blocks %016llx, roads %016llx, signals %016llx\n", (unsigned long long)h.h, (unsigned long long)r.h, (unsigned long long)p.h);
    check(h.h == 0xfb6ed108c1f2de37ull, "the first borough's blocks are what they were");
    check(r.h == 0x3a8d88461244a05aull && p.h == 0xd34c2c309ff43ff4ull, "... its roads and its signals too");
}

static void budgets(const NewYork& city, const RoadNet& net) {
    using namespace kingspart;
    struct Piece { const char* name; std::function<void(NyDetail&)> make; };
    const Piece all[] = {
        { "bridge", [&](NyDetail& d) { bridge(city, d); } }, { "arch", [&](NyDetail& d) { memorialArch(d); } }, { "waterfront", [&](NyDetail& d) { waterfront(city, d); } },
        { "dock", [&](NyDetail& d) { dock(city, d); } }, { "porches", [&](NyDetail& d) { porches(city, d); } }, { "gardens", [&](NyDetail& d) { gardens(city, d); } },
        { "shops", [&](NyDetail& d) { shops(city, d); } }, { "lofts", [&](NyDetail& d) { lofts(city, d); } }, { "yards", [&](NyDetail& d) { yards(city, d); } },
        { "streets", [&](NyDetail& d) { streets(city, net, d); } }, { "beach", [&](NyDetail& d) { beach(city, d); } }, { "pier", [&](NyDetail& d) { pier(d); } },
        { "fair", [&](NyDetail& d) { fair(city, d); } }, { "coaster", [&](NyDetail& d) { coaster(d); } }, { "wheel", [&](NyDetail& d) { wheel(d); } } };
    size_t far_ = 0;
    bool total = true, range = true;
    for (const Piece& q : all) {
        NyDetail d;
        q.make(d);
        size_t whole = 0, always = 0, worst = 0;
        struct Box { Vec3 lo, hi; float range; size_t tris; };
        std::vector<Box> boxes;
        for (const NyPart& p : d.parts) {
            whole += p.tris();
            if (p.range <= 0) { always += p.tris(); continue; }
            Box b{ Vec3(1e9f, 1e9f, 1e9f), Vec3(-1e9f, -1e9f, -1e9f), p.range, p.tris() };
            p.bounds(b.lo, b.hi);
            boxes.push_back(b);
        }
        for (float x = 1900; x < 2780; x += 24)
            for (float z = -1090; z < 910; z += 24) {
                size_t n = 0;
                for (const Box& b : boxes) if (sq(std::max({ b.lo.x - x, x - b.hi.x, 0.0f })) + sq(std::max({ b.lo.z - z, z - b.hi.z, 0.0f })) < sq(b.range)) n += b.tris;
                worst = std::max(worst, n);
            }
        std::printf("        %-10s %6zu triangles always, %6zu near, %5zu of them at once\n", q.name, always, whole - always, worst);
        far_ += always;
        total = total && whole <= 600000;
        range = range && worst <= 66000;
    }
    size_t walls = 0;
    for (const NyBlock& b : city.kings()) walls += b.boxes.size() * 10 + b.facades.size() * 260;     // panes, about
    std::printf("        always drawn: %zu, and the blocks about %zu\n", far_, walls);
    check(total, "no piece over 600,000 triangles");
    check(range, "no piece with much over 60,000 in range of one place");
    check(far_ + walls < 1500000, "under a million and a half always drawn");
}

static void streets(const NewYork& city, const RoadNet& net, const NyDetail& d) {
    // Everything that hangs or stands over a lane, by triangles; and by solids.
    std::vector<std::vector<Vec3>> cell(200 * 220);
    auto at = [&](float x, float z) { return clampf((x - 1880) / 5, 0, 199) >= 0 ? (int)clampf((x - 1880) / 5, 0, 199) + 200 * (int)clampf((z + 1100) / 10, 0, 219) : 0; };
    for (int i = 0; i < net.linkCount(); ++i) {
        const RoadLink& L = net.link(i);
        if (L.fast() || net.node(L.a).pos.x < 1900) continue;
        for (int k = 0; k < 2; ++k) for (int j = 0; j < L.lanes[k]; ++j) {
            const LaneRef r{ i, k, j };
            for (float s = 0; s < net.laneLength(r); s += 1.5f) { const Vec3 p = net.lanePoint(r, s); cell[(size_t)at(p.x, p.z)].push_back(p); }
        }
    }
    int hang = 0, stand = 0;
    auto lane = [&](const Vec3& p, float wide) {
        for (int dx = -1; dx <= 1; ++dx) for (int dz = -1; dz <= 1; ++dz)
            for (const Vec3& q : cell[(size_t)at(p.x + 5.0f * (float)dx, p.z + 10.0f * (float)dz)]) if (std::fabs(q.x - p.x) < wide && std::fabs(q.z - p.z) < wide) return true;
        return false;
    };
    for (const NyPart& p : d.parts)
        for (const SimpleMeshData& m : p.skin)
            for (size_t i = 0; i + 2 < m.idx.size(); i += 3) {
                const Vec3 a = m.verts[m.idx[i]].pos, b = m.verts[m.idx[i + 1]].pos, c = m.verts[m.idx[i + 2]].pos, mid = (a + b + c) * (1 / 3.0f);
                for (const Vec3& q : { a, b, c, mid })
                    if (q.y > .25f && q.y < 5.4f && q.x > 1890 && lane(q, 1.25f)) { if (hang++ < 5) std::printf("        over a lane: %.1f %.1f %.1f\n", q.x, q.y, q.z); break; }
            }
    for (const NewYork::Solid& s : d.solids) {
        if (s.center.y - s.half.y > 5.4f || s.center.x < 1890) continue;
        bool hit = false;
        for (float x = s.center.x - s.half.x; !hit && x <= s.center.x + s.half.x + .01f; x += std::max(.5f, std::min(2.0f, 2 * s.half.x)))
            for (float z = s.center.z - s.half.z; !hit && z <= s.center.z + s.half.z + .01f; z += std::max(.5f, std::min(2.0f, 2 * s.half.z))) hit = lane(Vec3(x, 0, z), 1.25f);
        if (hit && stand++ < 5) std::printf("        stands in a lane: %.1f %.1f %.1f\n", s.center.x, s.center.y, s.center.z);
    }
    check(hang == 0, "nothing hangs over a street under 5.4 m");
    check(stand == 0, "nothing solid stands in a street");
    int thin = 0, most = 0;
    for (const NewYork::Solid& s : d.solids) if ((std::min(s.half.x, s.half.z) < .029f || s.half.y < .07f) && thin++ < 3) std::printf("        thin: %.1f %.1f %.1f, half %.3f %.3f %.3f\n", s.center.x, s.center.y, s.center.z, s.half.x, s.half.y, s.half.z);
    check(thin == 0, "no solid too thin to matter");
    Vec3 where;
    std::vector<NewYork::Solid> near_;
    for (float x = 1900; x < 2780; x += 30)
        for (float z = -1000; z < 900; z += 30) {
            city.solidsNear(Vec3(x, 0, z), city.cfg.solidLoad, near_);
            if ((int)near_.size() > most) { most = (int)near_.size(); where = Vec3(x, 0, z); }
        }
    std::printf("        at most %d solids within %.0f m, at %.0f %.0f\n", most, city.cfg.solidLoad, where.x, where.z);
    check(most <= city.cfg.solidSlots, "the solids fit the pool");
}

static void shore() {
    Water w;
    Shore s;
    NewYork::setShore(s);
    w.setShore(s);
    auto bed = [&](float x, float z) { return w.bedHeight(x, z); };
    check(bed(700, 0) == 0 && bed(800, 0) < -10 && bed(1890, 300) < -10 && bed(1910, 300) == 0, "land, river, land again");
    check(bed(1980, -350) < -9 && bed(1980, -460) == 0 && bed(1980, -250) == 0 && bed(2070, -350) == 0, "the dock is water, its quays are not");
    float last = 0, step = 0;
    bool down = true;
    for (float z = -880; z > -1300; z -= 1) { const float y = bed(2400, z); down = down && y <= last + .001f; step = std::max(step, last - y); last = y; }
    check(bed(2400, -890) == 0 && down && step < .12f && last < -10, "the beach goes down to the sea at a walk");
    check(bed(700, -1500) == 0 && bed(1500, -1500) < -10, "and the open water south of both is deep");
}

static void walk(const NewYork& city, const NyDetail& d) {
    struct Way { const char* name; Vec3 lo, hi, from; std::vector<Vec3> to; };
    const float y = kings::kWalkY, X = kings::kPierX;
    const Way ways[] = {
        { "from the avenue up on the boardwalk, down on the sand, to the end of the pier", Vec3(X - 60, 0, -1090), Vec3(X + 60, 0, -650), Vec3(X - 15, 0, -664),
          { Vec3(X, y, -812), Vec3(X + 42, 0, -835), Vec3(X, y, -950), Vec3(X, y, kings::kPierZ + 3), Vec3(X + 4, y, kings::kPierZ + 15) } },
        { "through the gate to the wheel, the chairs, the carousel and the stalls", Vec3(2180, 0, -800), Vec3(2360, 0, -655), Vec3(2204, 0, -661),
          { Vec3(2204, 0, -690), Vec3(2204, .6f, -746), Vec3(2250, 0, -697), Vec3(2302, 0, -734.5f), Vec3(2250, 0, -762), Vec3(2343, 0, -780) } },
        { "to the coaster's platform", Vec3(1985, 0, -800), Vec3(2030, 0, -660), Vec3(1994, 0, -700), { Vec3(2008.5f, 1.9f, -742), Vec3(2008.5f, 1.9f, -768) } },
        { "along the boardwalk from end to end", Vec3(1925, 0, -830), Vec3(2765, 0, -790), Vec3(1960, 0, -795), { Vec3(1940, y, -812), Vec3(2200, y, -812), Vec3(2750, y, -812) } },
        { "in at the ferry's street door and out on the quay", Vec3(1900, 0, -45), Vec3(1970, 0, 45), Vec3(1950, 0, -10.5f), { Vec3(1920, 0, 11), Vec3(1906, 0, 10.5f), Vec3(1924, 0, 13.0f) } },
        { "along the promenade, under the bridge", Vec3(1900, 0, 30), Vec3(1975, 0, 460), Vec3(1910, 0, 60), { Vec3(1909, 0, 200), Vec3(1909, 0, 300), Vec3(1909, 0, 440) } },
        { "round the dock and to the head of it", Vec3(1900, 0, -660), Vec3(2160, 0, -180), Vec3(2146, 0, -368), { Vec3(2065, 0, -350), Vec3(1990, 0, -269), Vec3(1990, 0, -446), Vec3(1910, 0, -560) } },
        { "up the bandstand", Vec3(2385, 0, -75), Vec3(2530, 0, 25), Vec3(2395, 0, -23), { Vec3(2459, .9f, -25) } },
        { "down the parkway and under the arch", Vec3(2345, 0, 140), Vec3(2400, 0, 235), Vec3(2372, 0, 215), { Vec3(2372, 0, 194), Vec3(2357, 0, 160), Vec3(2372, 0, 160) } },
        { "through the market", Vec3(2000, 0, 210), Vec3(2150, 0, 270), Vec3(2002, 0, 240), { Vec3(2060, 0, 240), Vec3(2146, 0, 240) } },
    };
    for (const Way& w : ways) {
        NyWalker body(city, d, w.lo, w.hi);
        body.flood(w.from);
        bool all = true;
        for (const Vec3& t : w.to) if (!body.reached(t)) { all = false; std::printf("        not reached: %.1f %.1f %.1f\n", t.x, t.y, t.z); }
        check(all, w.name);
    }
    // A porch of every kind of house that has one, and every shop's pavement.
    int tried = 0, up = 0;
    for (size_t i = 0; i < city.kingsHouses().size(); i += 23) {
        const KingsHouse& h = city.kingsHouses()[i];
        if (h.kind != NyZone::Frame) continue;
        const Vec3 c(.5f * (h.at.x0 + h.at.x1), 0, .5f * (h.at.z0 + h.at.z1)), half(.5f * (h.at.x1 - h.at.x0), 0, .5f * (h.at.z1 - h.at.z0));
        const Vec3 f = c + h.out * std::fabs(dot(half, h.out));
        NyWalker body(city, d, f - Vec3(12, 0, 12), f + Vec3(12, 0, 12));
        body.flood(f + h.out * (h.front + 1.6f) + cross(Vec3(0, 1, 0), h.out) * 1.5f);
        ++tried;
        up += body.reached(f + h.out * 1.2f + Vec3(0, .54f, 0));
    }
    std::printf("        %d of %d porches walked up to\n", up, tried);
    check(tried > 20 && up == tried, "a porch can be walked up to from the pavement");
    // The pavements run on: along both sides of Larkin Avenue the whole way.
    int blocked = 0;
    for (float z = -640; z < 860; z += 100) for (float s : { -1.0f, 1.0f }) {
        const float x = kings::kAvenueX[kings::kMarket] + s * 9.4f;
        NyWalker body(city, d, Vec3(x - 6, 0, z - 8), Vec3(x + 6, 0, z + 108));
        body.flood(Vec3(x, 0, z));
        if (!body.reached(Vec3(x, 0, z + 98), 1.5f)) ++blocked;
    }
    check(blocked == 0, "the shops leave the pavement free");
}

static void moving() {
    auto m = makeKings();
    std::vector<NyPart> parts;
    size_t tris = 0, drawn = 0;
    for (const NyModel& k : m->models) { parts.push_back(k.part); tris += k.part.tris(); drawn += k.part.tris() * k.at.size(); }
    for (size_t i = 0; i < parts.size(); ++i) if (nyCheck({ parts[i] }, false).all()) std::printf("        model %zu is not sound\n", i);
    check(nyCheck(parts).all() == 0, "models are sound");
    std::printf("        %zu models, %zu triangles, %zu drawn if all were in sight\n", m->models.size(), tris, drawn);
    check(drawn < 90000, "few enough triangles");
    // A quarter of an hour at sixty frames a second: how far does a corner of anything go in one?
    const float dt = 1 / 60.0f;
    std::vector<Vec3> last, step;
    int jumps = 0, jerks = 0, low = 0;
    float top = 0;
    const Vec3 probe[2] = { Vec3(0, 0, 0), Vec3(.7f, .7f, .7f) };
    for (int f = 0; f < 54000; ++f) {
        m->update(1000.0 + (double)f / 60.0, 14, Vec3());
        size_t n = 0;
        for (size_t k = 0; k < m->models.size(); ++k)
            for (const Mat4& a : m->models[k].at)
                for (const Vec3& q : probe) {
                    const Vec3 p = transformPoint(a, q);
                    if (last.size() <= n) { last.push_back(p); step.push_back(Vec3()); }
                    const Vec3 d = p - last[n];
                    if (f) {
                        if (length(d) / dt > top + 1 && length(d) / dt > 25) std::printf("        model %zu: %.1f m/s\n", k, length(d) / dt);
                        top = std::max(top, length(d) / dt);
                        if (length(d) > 28 * dt) ++jumps;
                        if (f > 1 && length(d - step[n]) > 60 * dt * dt + .002f) { if (jerks++ < 4) std::printf("        model %zu at %.2f: %.3f m, at %.1f %.1f %.1f, going %.1f m/s\n", k, (double)f / 60.0, length(d - step[n]), p.x, p.y, p.z, length(d) / dt); }
                    }
                    if (p.y < -9) ++low;
                    last[n] = p; step[n] = d;
                    ++n;
                }
    }
    std::printf("        fastest thing %.1f m/s\n", top);
    check(jumps == 0, "nothing jumps between two frames");
    check(jerks == 0, "... or is pushed harder than six g");
    check(low == 0, "nothing sinks");
    check(top > 15, "the coaster is worth the ticket");
    std::vector<Mat4> a, b;
    m->update(1234.5, 9, Vec3());
    for (const NyModel& k : m->models) a.insert(a.end(), k.at.begin(), k.at.end());
    m->update(99999, 20, Vec3());
    auto o = makeKings();
    o->update(1234.5, 9, Vec3());
    for (const NyModel& k : o->models) b.insert(b.end(), k.at.begin(), k.at.end());
    check(a.size() == b.size() && !std::memcmp(a.data(), b.data(), a.size() * sizeof(Mat4)), "position is a function of time alone");
}

int main(int argc, char** argv) {
    RoadNet net;
    NewYork::layRoads(net);
    NewYork city;
    city.build(net);
    NyDetail d;
    buildKings(city, net, d);
    west(city, net);
    check(nyCheck(d).all() == 0, "geometry is sound");
    {
        NyDetail e;
        buildKings(city, net, e);
        bool same = d.parts.size() == e.parts.size() && d.solids.size() == e.solids.size();
        for (size_t i = 0; same && i < d.parts.size(); ++i)
            for (int s = 0; s < (int)NySkin::Count; ++s) {
                const auto &a = d.parts[i].skin[s].verts, &b = e.parts[i].skin[s].verts;
                same = same && a.size() == b.size() && (a.empty() || !std::memcmp(a.data(), b.data(), a.size() * sizeof(a[0])));
            }
        check(same, "the same twice running");
    }
    budgets(city, net);
    {
        NewYork full;
        full.build(net);
        full.addSolids(d.solids);
        streets(full, net, d);
    }
    shore();
    walk(city, d);
    moving();
    if (argc > 1 && !std::strcmp(argv[1], "pictures")) {
        auto m = makeKings();
        m->update(70, 14, Vec3());
        std::vector<NyPart> all = nyStandIn(city);
        for (const NyPart& p : d.parts) all.push_back(p);
        nyAppendMover(all, *m);
        struct Shot { const char* name; Vec3 eye, to; float fov; };
        for (const Shot& s : { Shot{ "bridge", Vec3(1560, 40, 60), Vec3(1850, 25, 240), 60 }, Shot{ "over", Vec3(1650, 200, -700), Vec3(2250, 0, -300), 60 },
                               Shot{ "parkway", Vec3(2372, 1.7f, 110), Vec3(2372, 9, 200), 75 }, Shot{ "park", Vec3(2215, 45, -980), Vec3(2150, 10, -720), 65 },
                               Shot{ "walk", Vec3(2250, 2.9f, -812), Vec3(2270, 14, -745), 80 }, Shot{ "shops", Vec3(2532, 1.7f, -60), Vec3(2551, 3, -30), 75 },
                               Shot{ "homes", Vec3(2622, 1.7f, -195), Vec3(2640, 3, -178), 75 }, Shot{ "dock", Vec3(2050, 1.7f, -452), Vec3(1990, 9, -260), 70 } }) {
            char name[64];
            std::snprintf(name, sizeof(name), "ny_kings_%s.bmp", s.name);
            nyPicture(all, s.eye, s.to, s.fov, name);
        }
    }
    std::printf("%d failed\n", g_bad);
    return g_bad ? 1 : 0;
}
