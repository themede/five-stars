// The public buildings of New York (NyCivic). A flood of steps starts on the pavement
// and has to get into every room, down the stairs and through the lifts, and out
// again; nothing may stand in a neighbour; every room and front has a camera spot.
//   build_ny/civ/ny_civic.exe                    all of it, no pictures
//   build_ny/civ/ny_civic.exe p                  with a picture from every spot
//   build_ny/civ/ny_civic.exe <0..11> [p]        one building only, spots listed
//   build_ny/civ/ny_civic.exe <0..11> u v y  u v y  fov file.bmp     one more picture, in the plan of the building
// It needs every other part of the district as well: see NyParts.cpp.
#include "ny_walk.h"
#include "../src/world/NyCivic.h"
#include "../src/world/NyCivicParts.h"
#include "../src/world/NyParts.h"
#include "../src/world/Roads.h"
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <unordered_map>
using namespace pm;
using nyciv::Civic;

namespace {
const char* const kNames[(int)Civic::Count] = { "precinct", "hospital", "firehouse", "theatre", "cellar", "cinema", "hotel", "school", "bath", "post", "bank", "studio" };
const size_t kRooms[(int)Civic::Count] = { 9, 9, 5, 7, 5, 8, 8, 6, 4, 3, 5, 4 };

// Where to stand for a look at each room: u, v, y of the eye, then of the target.
struct Spot { Civic building; const char* tag; Vec3 eye, to; float fov = 78; };
const Spot kSpots[] = {
#include "ny_civic_spots.inl"
};

struct Walls { Vec3 lo, hi; };
bool inside(const NewYork::Solid& s, const Vec3& p, float grow) {
    return std::fabs(p.x - s.center.x) < s.half.x + grow && std::fabs(p.y - s.center.y) < s.half.y && std::fabs(p.z - s.center.z) < s.half.z + grow;
}
double fingerprint(const NyDetail& d) {
    double sum = 0;
    size_t i = 0;
    auto add = [&](const SimpleMeshData& m) { for (const SimpleVertex& v : m.verts) sum += (double)(v.pos.x + 3.1f * v.pos.y + 7.7f * v.pos.z + v.col.x) * (double)(1 + (i++ % 97)); };
    for (const NyPart& p : d.parts) { for (const SimpleMeshData& m : p.skin) add(m); add(p.glow); }
    for (const NewYork::Solid& s : d.solids) sum += s.center.x * s.half.z + s.half.y;
    for (const NyPlace& p : d.places) sum += p.pos.x + p.yaw;
    return sum;
}

// Sheets lying in one plane, one over the other, in two colours: they would flicker.
struct Sheet { Vec3 p[3]; Vec3 n; float d; Vec3 col; int skin; };
float overlap(const Sheet& a, const Sheet& b) {
    const Vec3 u = normalize(a.p[1] - a.p[0]), v = cross(a.n, u);
    auto flat = [&](const Sheet& s, float (&o)[3][2]) { for (int i = 0; i < 3; ++i) { o[i][0] = dot(s.p[i] - a.p[0], u); o[i][1] = dot(s.p[i] - a.p[0], v); } };
    float A[3][2], B[3][2];
    flat(a, A); flat(b, B);
    auto area = [](const std::vector<std::pair<float, float>>& q) { float t = 0; for (size_t i = 0; i < q.size(); ++i) { const auto &x = q[i], &y = q[(i + 1) % q.size()]; t += x.first * y.second - y.first * x.second; } return .5f * t; };
    std::vector<std::pair<float, float>> poly{ { A[0][0], A[0][1] }, { A[1][0], A[1][1] }, { A[2][0], A[2][1] } };
    const float turn = (B[1][0] - B[0][0]) * (B[2][1] - B[0][1]) - (B[2][0] - B[0][0]) * (B[1][1] - B[0][1]) > 0 ? 1.0f : -1.0f;
    for (int i = 0; i < 3 && !poly.empty(); ++i) {
        const float *p = B[i], *q = B[(i + 1) % 3];
        auto in = [&](const std::pair<float, float>& w) { return turn * ((q[0] - p[0]) * (w.second - p[1]) - (q[1] - p[1]) * (w.first - p[0])); };
        std::vector<std::pair<float, float>> next;
        for (size_t k = 0; k < poly.size(); ++k) {
            const auto &x = poly[k], &y = poly[(k + 1) % poly.size()];
            const float e = in(x), f = in(y);
            if (e >= 0) next.push_back(x);
            if ((e >= 0) != (f >= 0)) { const float t = e / (e - f); next.push_back({ lerpf(x.first, y.first, t), lerpf(x.second, y.second, t) }); }
        }
        poly.swap(next);
    }
    return poly.size() < 3 ? 0.0f : std::fabs(area(poly));
}
int flicker(const NyDetail& d, const nya::Plan& plan) {
    std::unordered_map<long long, std::vector<Sheet>> planes;
    auto add = [&](const SimpleMeshData& m, int skin) {
        for (size_t i = 0; i + 2 < m.idx.size(); i += 3) {
            Sheet s;
            for (int k = 0; k < 3; ++k) s.p[k] = m.verts[m.idx[i + (size_t)k]].pos;
            const Vec3 c = cross(s.p[1] - s.p[0], s.p[2] - s.p[0]);
            if (length(c) < .004f || (c.y < -.99f * length(c) && s.p[0].y < .2f && s.p[0].y > -.1f)) continue;     // nor what lies on the floor
            s.n = normalize(c); s.d = dot(s.n, s.p[0]); s.col = m.verts[m.idx[i]].col; s.skin = skin;
            const long long key = (long long)std::lround(s.n.x * 60 + 100) * 1000000007LL + (long long)std::lround(s.n.y * 60 + 100) * 1000003LL + (long long)std::lround(s.n.z * 60 + 100) * 100003LL + (long long)std::lround(s.d * 250);
            planes[key].push_back(s);
        }
    };
    for (const NyPart& p : d.parts) { for (int s = 0; s < (int)NySkin::Count; ++s) add(p.skin[s], s); add(p.glow, 50); }
    int bad = 0;
    for (auto& [key, list] : planes) {
        auto low = [](const Sheet& s) { return std::min({ s.p[0].x + s.p[0].z, s.p[1].x + s.p[1].z, s.p[2].x + s.p[2].z }); };
        auto high = [](const Sheet& s) { return std::max({ s.p[0].x + s.p[0].z, s.p[1].x + s.p[1].z, s.p[2].x + s.p[2].z }); };
        std::sort(list.begin(), list.end(), [&](const Sheet& a, const Sheet& b) { return low(a) < low(b); });
        for (size_t i = 0; i < list.size(); ++i) for (size_t k = i + 1; k < list.size() && low(list[k]) < high(list[i]); ++k) {
            const Sheet &a = list[i], &b = list[k];
            if (dot(a.n, b.n) < .999f || std::fabs(a.d - b.d) > .003f || (a.skin == b.skin && length(a.col - b.col) < .08f)) continue;
            if (std::max({ a.p[0].y, a.p[1].y, a.p[2].y }) < std::min({ b.p[0].y, b.p[1].y, b.p[2].y }) || std::max({ b.p[0].y, b.p[1].y, b.p[2].y }) < std::min({ a.p[0].y, a.p[1].y, a.p[2].y })) continue;
            const float o = overlap(a, b);
            if (o < .004f) continue;
            if (bad++ < 8) { const Vec3 c = (a.p[0] + a.p[1] + a.p[2]) * (1.0f / 3.0f) - plan.o; std::printf("  two sheets in one plane, %.3f m2, at u %.2f v %.2f y %.2f, facing %.1f %.1f %.1f, skins %d %d\n", o, dot(c, plan.r), dot(c, plan.in), c.y, dot(a.n, plan.r), a.n.y, dot(a.n, plan.in), a.skin, b.skin); }
        }
    }
    return bad;
}
} // namespace

int main(int argc, char** argv) {
    const auto began = std::chrono::steady_clock::now();
    static RoadNet net;
    static NewYork city;
    NewYork::layRoads(net);
    city.build(net);
    const int only = argc > 1 && std::isdigit((unsigned char)argv[1][0]) ? std::atoi(argv[1]) : -1;
    const bool pictures = argc > 1 && argv[argc - 1][0] == 'p';

    if (argc >= 10) {
        const nya::Plan plan = nyciv::planOf((Civic)only);
        NyDetail d;
        nyciv::lotOf((Civic)only).build(plan, d);
        auto at = [&](int i) { return plan.at((float)std::atof(argv[i]), (float)std::atof(argv[i + 2]), (float)std::atof(argv[i + 1])); };
        const auto mover = makeNyCivic();
        mover->update(argc > 10 ? std::atof(argv[10]) : 20.0, 14, at(2));
        nyAppendMover(d.parts, *mover);
        return nyPicture(d, at(2), at(5), (float)std::atof(argv[8]), argv[9]) ? 0 : 1;
    }

    // Everything else in the district, for whatever might be stood on.
    NyDetail others;
    buildNyParts(city, net, others, NyWithoutCivic);
    int failed = 0;
    auto check = [&](bool ok, const char* what) { if (!ok || only >= 0) std::printf("  %s  %s\n", ok ? "ok  " : "FAIL", what); failed += !ok; };
    const auto mover = makeNyCivic();
    mover->update(20.0, 14, Vec3());

    for (int n = 0; n < (int)Civic::Count; ++n) {
        if (only >= 0 && only != n) continue;
        { const nya::Plan p = nyciv::planOf((Civic)n); mover->update(20.0, 14, p.at(.5f * p.w, 0, .5f * p.deep)); }
        const nyciv::Lot& lot = nyciv::lotOf((Civic)n);
        const nya::Plan plan = nyciv::planOf(lot);
        NyDetail d, again;
        lot.build(plan, d);
        lot.build(plan, again);
        auto back = [&](const Vec3& p) { const Vec3 q = p - plan.o; return Vec3(dot(q, plan.r), dot(q, plan.in), q.y); };       // u, v, y
        auto spotAt = [&](const Vec3& s) { return plan.at(s.x, s.z, s.y); };
        std::printf("%s: ", kNames[n]);

        // ---- geometry
        const NyFaults f = nyCheck(d);
        int shown = 0;
        for (const NyPart& p : d.parts) {
            auto one = [&](const SimpleMeshData& m) {
                for (size_t i = 0; i + 2 < m.idx.size(); i += 3) {
                    const SimpleVertex &v = m.verts[m.idx[i]], &q = m.verts[m.idx[i + 1]], &r = m.verts[m.idx[i + 2]];
                    const Vec3 c = cross(q.pos - v.pos, r.pos - v.pos), at = back(v.pos);
                    const float top = std::max(v.col.x, std::max(v.col.y, v.col.z));
                    if ((dot(c, v.nrm) < 0.0f || length(c) < 1e-7f || top > 1.01f || top < .004f) && shown++ < 6) std::printf("  %s at u %.2f v %.2f y %.2f\n", top > 1.01f || top < .004f ? "tint" : length(c) < 1e-7f ? "sliver" : "inside out", at.x, at.y, at.z);
                }
            };
            for (const SimpleMeshData& m : p.skin) one(m);
            one(p.glow);
        }
        check(f.all() == 0 && f.sliver == 0, "geometry is sound, no slivers");
        check(flicker(d, plan) == 0, "no two sheets in one plane");
        check(fingerprint(d) == fingerprint(again) && d.parts.size() == again.parts.size(), "the same twice running");
        auto drawnAt = [&](const Vec3& eye) {                                   // the rooms': the shell is range 0 or 250
            size_t t = 0;
            for (const NyPart& p : d.parts) {
                if (p.range <= 0.0f || p.range > 200.0f) continue;
                Vec3 lo(1e9f, 1e9f, 1e9f), hi(-1e9f, -1e9f, -1e9f);
                p.bounds(lo, hi);
                const Vec3 q(clampf(eye.x, lo.x, hi.x), clampf(eye.y, lo.y, hi.y), clampf(eye.z, lo.z, hi.z));
                if (length(q - eye) < p.range) t += p.tris();
            }
            return t;
        };
        size_t most = 0;
        const char* where = "";
        for (const Spot& s : kSpots) if ((int)s.building == n) {
            const Vec3 e = spotAt(s.eye), l = spotAt(s.to);
            const size_t t = drawnAt(e);
            if (only >= 0 || pictures) std::printf("  %-14s %.1f,%.2f,%.1f looking at %.1f,%.1f,%.1f  (%zu triangles)\n", s.tag, e.x, e.y, e.z, l.x, l.y, l.z, t);
            if (t > most) { most = t; where = s.tag; }
        }
        for (const NyPlace& p : d.places) { const size_t t = drawnAt(p.pos + Vec3(0, 1.67f, 0)); if (t > most) { most = t; where = p.name; } }
        std::printf("  %zu solids, %zu rooms, %zu places, %zu lamps; at most %zu triangles of the rooms in range (%s)\n", d.solids.size(), d.rooms.size(), d.places.size(), d.lamps.size(), most, where);
        check(most <= 60000, "at most 60000 triangles of rooms in range");
        check(d.solids.size() <= 450, "at most 450 boxes");
        check(d.rooms.size() >= kRooms[n], "all the rooms are there");
        int thin = 0;
        for (const NewYork::Solid& s : d.solids) if (std::min({ s.half.x, s.half.y, s.half.z }) < .029f) { if (thin++ < 4) { const Vec3 q = back(s.center); std::printf("  thin box at u %.2f v %.2f y %.2f: %.3f %.3f %.3f\n", q.x, q.y, q.z, s.half.x, s.half.y, s.half.z); } }
        check(thin == 0, "no box thinner than a hand");

        // ---- nobody else's ground: not a box of the city's or of another part inside ours, no road
        int clash = 0;
        std::vector<NewYork::Solid> close;
        city.solidsNear(plan.at(.5f * plan.w, 0, .5f * plan.deep), 70, close);
        for (const NewYork::Solid& s : others.solids) close.push_back(s);
        for (const NewYork::Solid& a : d.solids) for (const NewYork::Solid& b : close) {
            const Vec3 g = a.center - b.center, h = a.half + b.half;
            const float x = h.x - std::fabs(g.x), y = h.y - std::fabs(g.y), z = h.z - std::fabs(g.z);
            if (x < .005f || y < .02f || z < .005f || b.center.y + b.half.y < .02f) continue;
            if (clash++ < 6) { const Vec3 q = back(b.center), r = back(a.center); std::printf("  our box at u %.1f v %.1f y %.1f stands in another's at u %.1f v %.1f y %.1f (%.2f %.2f %.2f)\n", r.x, r.y, r.z, q.x, q.y, q.z, x, y, z); }
        }
        // Triangles in a neighbour's walls are looked at too: only our own back may touch them.
        int poke = 0;
        for (const NyPart& p : d.parts) for (const SimpleMeshData& m : p.skin) for (const SimpleVertex& v : m.verts) for (const NewYork::Solid& s : close)
            if (s.center.y + s.half.y > .3f && inside(s, v.pos, -.03f) && std::fabs(v.pos.y - s.center.y) < s.half.y - .03f) { if (poke++ < 4) { const Vec3 q = back(v.pos); std::printf("  a corner at u %.2f v %.2f y %.2f is in another's box\n", q.x, q.y, q.z); } break; }
        check(clash == 0 && poke == 0, "clear of the city's houses and of every other part");
        int road = 0;
        for (const NewYork::Solid& s : d.solids) for (float ex : { -1.0f, 1.0f }) for (float ez : { -1.0f, 1.0f }) {
            if (s.center.y - s.half.y > 5.4f || s.center.y + s.half.y < .02f) continue;
            const Vec3 c = s.center + Vec3(ex * s.half.x, 0, ez * s.half.z);
            bool paved = false;
            for (const NyBlock* b : city.allBlocks()) paved = paved || (c.x > b->px0 + .3f && c.x < b->px1 - .3f && c.z > b->pz0 + .3f && c.z < b->pz1 - .3f);
            road += !paved;
        }
        check(road == 0, "no box on a roadway");

        // ---- lamps
        int buried = 0, dark = 0;
        for (const CityLamp& l : d.lamps) for (const NewYork::Solid& s : d.solids) if (inside(s, l.pos, 0.02f)) { if (buried++ < 5) { const Vec3 q = back(l.pos); std::printf("  lamp in a box at u %.1f v %.1f y %.1f\n", q.x, q.y, q.z); } }
        for (const NyRoom& r : d.rooms) {
            bool lit = false;
            for (const CityLamp& l : d.lamps) { const Vec3 q(clampf(l.pos.x, r.lo.x, r.hi.x), clampf(l.pos.y, r.lo.y, r.hi.y), clampf(l.pos.z, r.lo.z, r.hi.z)); lit = lit || length(q - l.pos) < 0.4f; }
            if (!lit) { ++dark; std::printf("  no lamp in %s\n", r.name); }
        }
        check(buried == 0, "no lamp inside a box");
        check(dark == 0, "a lamp in every room");

        // ---- walking, with the pavement as boxes so that holes in it are holes
        Vec3 lo(1e9f, -7, 1e9f), hi(-1e9f, 0, -1e9f);
        for (const NewYork::Solid& s : d.solids) { lo.x = std::min(lo.x, s.center.x - s.half.x); lo.z = std::min(lo.z, s.center.z - s.half.z); hi.x = std::max(hi.x, s.center.x + s.half.x); hi.z = std::max(hi.z, s.center.z + s.half.z); }
        lo = lo - Vec3(8, 0, 8); hi = hi + Vec3(8, 0, 8);
        NyDetail w;
        w.solids = d.solids;
        for (const NewYork::Solid& s : others.solids) if (s.center.x > lo.x - 10 && s.center.x < hi.x + 10 && s.center.z > lo.z - 10 && s.center.z < hi.z + 10) w.solids.push_back(s);
        for (const NyRect& r : nyWithout({ lo.x - 4, lo.z - 4, hi.x + 4, hi.z + 4 }, d.cuts)) {
            NewYork::Solid s;
            s.center = Vec3(.5f * (r.x0 + r.x1), -.25f, .5f * (r.z0 + r.z1));
            s.half = Vec3(.5f * (r.x1 - r.x0), .25f, .5f * (r.z1 - r.z0));
            w.solids.push_back(s);
        }
        const Vec3 start = plan.at(.5f * plan.w, 0, -2.4f);
        std::vector<std::unique_ptr<NyWalker>> walks;
        auto goes = [&](const Vec3& from) {
            auto v = std::make_unique<NyWalker>(city, w, lo, hi);
            v->landX = -1e9f;
            const int cells = v->flood(from);
            walks.push_back(std::move(v));
            return cells;
        };
        auto there = [&](const Vec3& p, float loose) { for (auto& v : walks) if (v->reached(p, loose)) return true; return false; };
        const int out = goes(start);
        if (only >= 0) std::printf("  a walk from the pavement covers %d cells\n", out);
        bool more = true, home = true;
        while (more && walks.size() < 8) {
            more = false;
            for (const NyPlace& p : d.places) {
                if (p.use != NyUse::Lift || !there(p.pos, .4f) || there(p.to, .4f)) continue;
                const size_t at = walks.size();
                const int cells = goes(p.to);
                bool down = false;
                for (const NyPlace& r : d.places) if (r.use == NyUse::Lift && walks[at]->reached(r.pos, .4f)) for (size_t i = 0; i < at; ++i) down = down || walks[i]->reached(r.to, .4f);
                home = home && cells > 20 && down;
                more = true;
            }
        }
        check(home, "what a lift reaches, a lift leaves");
        int lost = 0;
        for (const NyRoom& r : d.rooms) {
            int in = 0, all = 0;
            for (float px = r.lo.x + .6f; px < r.hi.x - .4f; px += .8f) for (float pz = r.lo.z + .6f; pz < r.hi.z - .4f; pz += .8f) { ++all; in += there(Vec3(px, r.lo.y, pz), .2f); }
            if (in * 100 < all * 12) { ++lost; std::printf("  %s: %d of %d spots can be stood on\n", r.name, in, all); }
        }
        check(lost == 0, "every room is walked into, and out by the same steps");
        int far_ = 0, stuck = 0, hang = 0, asked = 0;
        for (const NyPlace& p : d.places) {
            const Vec3 q = back(p.pos);
            bool body = false, floor = false;
            for (const NewYork::Solid& s : w.solids) {
                const float top = s.center.y + s.half.y;
                floor = floor || (std::fabs(p.pos.x - s.center.x) <= s.half.x && std::fabs(p.pos.z - s.center.z) <= s.half.z && std::fabs(top - p.pos.y) < .06f);
                if (top > p.pos.y + .3f && s.center.y - s.half.y < p.pos.y + 1.75f && std::fabs(p.pos.x - s.center.x) < s.half.x + .2f && std::fabs(p.pos.z - s.center.z) < s.half.z + .2f) body = true;
            }
            const bool got = there(p.pos, .3f);
            if (!got) { ++far_; std::printf("  not reached: \"%s\" u %.1f v %.1f y %.2f\n", p.name, q.x, q.y, q.z); }
            if (body) { ++stuck; std::printf("  in a box: \"%s\" u %.1f v %.1f y %.2f\n", p.name, q.x, q.y, q.z); }
            if (!floor) { ++hang; std::printf("  no floor: \"%s\" u %.1f v %.1f y %.2f\n", p.name, q.x, q.y, q.z); }
            if (p.use == NyUse::Lift && !there(p.to, .4f)) { ++far_; std::printf("  lift \"%s\" ends nowhere\n", p.name); }
            asked += p.id < 0 || p.id > 19;
        }
        check(far_ == 0, "every place is reached");
        check(stuck == 0 && hang == 0 && asked == 0, "places stand on floors, clear of boxes");
        int off = 0;
        for (const Spot& s : kSpots) {
            if ((int)s.building != n) continue;
            if (s.eye.y < 0) continue;                                          // across the street
            bool on = false;
            for (float e = 1.35f; e < 1.95f; e += .1f) on = on || there(spotAt(s.eye) - Vec3(0, e, 0), .5f);
            if (!on) { ++off; std::printf("  spot %s is not on a floor\n", s.tag); }
        }
        check(off == 0, "every camera spot is somewhere a person can stand");

        if (pictures) {
            static const std::vector<NyPart> street = nyStandIn(city);
            std::vector<NyPart> all = d.parts;
            nyAppendMover(all, *mover);
            std::vector<NyPart> outside = all;
            outside.insert(outside.end(), street.begin(), street.end());
            bool wrote = true;
            for (const Spot& s : kSpots) {
                if ((int)s.building != n) continue;
                const std::string file = std::string("build_ny/civ/p_") + kNames[n] + "_" + s.tag + ".bmp";
                wrote = nyPicture(s.eye.y < 0 ? outside : all, spotAt(s.eye), spotAt(s.to), s.fov, file.c_str()) && wrote;
            }
            check(wrote, "pictures written");
        }
    }

    if (only < 0) {
        // ---- all together: the entry builds the same, and the pool of near boxes holds
        NyDetail all;
        buildNyCivic(city, net, all);
        std::printf("together: %zu solids, %zu rooms, %zu places, %zu lamps, ", all.solids.size(), all.rooms.size(), all.places.size(), all.lamps.size());
        nyCheck(all);
        for (size_t i = 0; i < all.places.size(); ++i) for (const NyPlace& p : others.places)
            if (length(p.pos - all.places[i].pos) < .5f) { ++failed; std::printf("  \"%s\" is where \"%s\" is\n", all.places[i].name, p.name); }
        city.addSolids(others.solids);
        std::vector<NewYork::Solid> close;
        auto pool = [&](const char* what) {
            size_t most = 0; Vec3 at;
            for (float x = -690; x < 860; x += 24) for (float z = -990; z < 1000; z += 24) for (float y : { 0.0f, -8.0f }) { city.solidsNear(Vec3(x, y, z), city.cfg.solidLoad, close); if (close.size() > most) { most = close.size(); at = Vec3(x, y, z); } }
            std::printf("%s: at most %zu of %d boxes within %.0f m, at %.0f %.0f\n", what, most, city.cfg.solidSlots, city.cfg.solidLoad, at.x, at.z);
            return most;
        };
        pool("without them");
        city.addSolids(all.solids);
        check(pool("with them") <= (size_t)city.cfg.solidSlots, "the pool of boxes holds with every part together");
        for (int n = 0; n < (int)Civic::Count; ++n) { const nya::Plan p = nyciv::planOf((Civic)n); city.solidsNear(p.at(.5f * p.w, 0, .3f * p.deep), city.cfg.solidLoad, close); std::printf("  %s %zu", kNames[n], close.size()); }
        std::printf("\n");
        // ---- what moves
        size_t moving = 0, unlit = 0, wide = 0;
        for (double t : { 0.0, 7.3, 20.0, 28.5, 36.0, 50.0, 61.0, 74.0, 3000.0 }) for (int n = 0; n < (int)Civic::Count; ++n) {
            const nya::Plan p = nyciv::planOf((Civic)n);
            mover->update(t, 21, p.at(.5f * p.w, 0, .5f * p.deep));
            std::vector<NyPart> now;
            nyAppendMover(now, *mover);
            const NyFaults g = nyCheck(now, false);
            moving = std::max(moving, (size_t)g.tris); wide += (size_t)g.all() + (size_t)g.sliver;
        }
        for (const NyModel& m : mover->models) unlit += !m.part.glow.idx.empty() && !m.part.lit;
        std::printf("moving: %zu models, at most %zu triangles about one building\n", mover->models.size(), moving);
        check(unlit == 0 && wide == 0, "moving things are sound, and lit by day");
    }
    const double took = std::chrono::duration<double>(std::chrono::steady_clock::now() - began).count();
    std::printf("%d failed, %.1f s\n", failed, took);
    return failed != 0;
}
