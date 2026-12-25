// The insides and yards of the second borough (KingsIn). A flood of steps starts on the
// pavement and has to get into every room, over every fence by its gate, up the fire
// stairs and onto the roofs; nothing may stand in a neighbour; people have a floor.
//   build_ny/kingsin/ny_kings_in.exe                 all of it, no pictures
//   build_ny/kingsin/ny_kings_in.exe p               with a picture from every spot
//   build_ny/kingsin/ny_kings_in.exe 3,4,5 [p]       these places only (0..25), spots listed
//   build_ny/kingsin/ny_kings_in.exe <0..25> u v y  u v y  fov file.bmp      one more picture, in the plan of the place
//   build_ny/kingsin/ny_kings_in.exe spots           writes src/world/KingsInSpots.h anew
// NewYork.cpp and KingsHomes.cpp have to ask KingsInLots.h: see docs in the report.
#define _CRT_SECURE_NO_WARNINGS
#include "ny_walk.h"
#include "../src/world/KingsIn.h"
#include "../src/world/KingsInKit.h"
#include "../src/world/KingsInLots.h"
#include "../src/world/NyParts.h"
#include "../src/world/Roads.h"
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <unordered_map>
using namespace pm;
using kingsin::Place;

namespace {
const char* const kNames[(int)Place::Count] = { "bar", "bagels", "pizza", "roaster", "records", "barber", "pawn", "hardware", "fish", "tattoo",
    "pharmacy", "synagogue", "music", "parlour", "boarding", "yards", "empty", "church", "alley", "library", "school", "garden", "pool", "studios",
    "barn", "sugar" };
// Where to stand for a look: u, v, y of the eye, then of the target, in the plan of the place.
struct Spot {
    Place place;
    const char* tag;
    Vec3 eye, to;
    float fov = 78;
};
const Spot kSpots[] = {
#include "ny_kings_in_spots.inl"
};

double fingerprint(const NyDetail& d) {
    double sum = 0;
    size_t i = 0;
    auto add = [&](const SimpleMeshData& m) {
        for (const SimpleVertex& v : m.verts) sum += (double)(v.pos.x + 3.1f * v.pos.y + 7.7f * v.pos.z + v.col.x) * (double)(1 + (i++ % 97));
    };
    for (const NyPart& p : d.parts) {
        for (const SimpleMeshData& m : p.skin) add(m);
        add(p.glow);
    }
    for (const NewYork::Solid& s : d.solids) sum += s.center.x * s.half.z + s.half.y;
    for (const NyPlace& p : d.places) sum += p.pos.x + p.yaw;
    return sum;
}

// Sheets in one plane, one over the other, in two colours: they would flicker.
struct Sheet {
    Vec3 p[3], n;
    float d;
    Vec3 col;
    int skin;
};
float overlap(const Sheet& a, const Sheet& b) {
    typedef std::vector<std::pair<float, float>> Poly;
    const Vec3 u = normalize(a.p[1] - a.p[0]), v = cross(a.n, u);
    auto flat = [&](const Sheet& s) {
        Poly o;
        for (const Vec3& p : s.p) o.push_back({ dot(p - a.p[0], u), dot(p - a.p[0], v) });
        return o;
    };
    auto area = [](const Poly& q) {
        float t = 0;
        for (size_t i = 0; i < q.size(); ++i) {
            const auto &x = q[i], &y = q[(i + 1) % q.size()];
            t += x.first * y.second - y.first * x.second;
        }
        return .5f * t;
    };
    Poly poly = flat(a);
    const Poly B = flat(b);
    const float turn = area(B) > 0 ? 1.0f : -1.0f;
    for (size_t i = 0; i < 3 && !poly.empty(); ++i) {
        const auto &p = B[i], &q = B[(i + 1) % 3];
        auto in = [&](const std::pair<float, float>& w) {
            return turn * ((q.first - p.first) * (w.second - p.second) - (q.second - p.second) * (w.first - p.first));
        };
        Poly next;
        for (size_t k = 0; k < poly.size(); ++k) {
            const auto &x = poly[k], &y = poly[(k + 1) % poly.size()];
            const float e = in(x), f = in(y);
            if (e >= 0) next.push_back(x);
            if ((e >= 0) != (f >= 0)) {
                const float t = e / (e - f);
                next.push_back({ lerpf(x.first, y.first, t), lerpf(x.second, y.second, t) });
            }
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
            if (length(c) < .004f || (c.y < -.99f * length(c) && s.p[0].y < .2f && s.p[0].y > -.1f))
                continue;    // nor what faces the floor it lies on
            s.n = normalize(c);
            s.d = dot(s.n, s.p[0]);
            s.col = m.verts[m.idx[i]].col;
            s.skin = skin;
            const long long key = (long long)std::lround(s.n.x * 60 + 100) * 1000000007LL + (long long)std::lround(s.n.y * 60 + 100) * 1000003LL +
                                  (long long)std::lround(s.n.z * 60 + 100) * 100003LL + (long long)std::lround(s.d * 250);
            planes[key].push_back(s);
        }
    };
    for (const NyPart& p : d.parts) {
        for (int s = 0; s < (int)NySkin::Count; ++s) add(p.skin[s], s);
        add(p.glow, 50);
    }
    int bad = 0;
    for (auto& [key, list] : planes) {
        auto low = [](const Sheet& s) { return std::min({ s.p[0].x + s.p[0].z, s.p[1].x + s.p[1].z, s.p[2].x + s.p[2].z }); };
        auto high = [](const Sheet& s) { return std::max({ s.p[0].x + s.p[0].z, s.p[1].x + s.p[1].z, s.p[2].x + s.p[2].z }); };
        auto foot = [](const Sheet& s) { return std::min({ s.p[0].y, s.p[1].y, s.p[2].y }); };
        auto top = [](const Sheet& s) { return std::max({ s.p[0].y, s.p[1].y, s.p[2].y }); };
        std::sort(list.begin(), list.end(), [&](const Sheet& a, const Sheet& b) { return low(a) < low(b); });
        for (size_t i = 0; i < list.size(); ++i)
            for (size_t k = i + 1; k < list.size() && low(list[k]) < high(list[i]); ++k) {
                const Sheet &a = list[i], &b = list[k];
                if (dot(a.n, b.n) < .999f || std::fabs(a.d - b.d) > .0028f || (a.skin == b.skin && length(a.col - b.col) < .08f) ||
                    top(a) < foot(b) || top(b) < foot(a))
                    continue;
                const float o = overlap(a, b);
                if (o < .004f) continue;
                if (bad++ < 8) {
                    const Vec3 c = (a.p[0] + a.p[1] + a.p[2]) * (1.0f / 3.0f) - plan.o;
                    std::printf("  two sheets in one plane, %.3f m2, at u %.2f v %.2f y %.2f, facing %.1f %.1f %.1f, skins %d %d\n", o,
                        dot(c, plan.r), dot(c, plan.in), c.y, dot(a.n, plan.r), a.n.y, dot(a.n, plan.in), a.skin, b.skin);
                }
            }
    }
    return bad;
}
bool inside(const NewYork::Solid& s, const Vec3& p, float grow) {
    return std::fabs(p.x - s.center.x) < s.half.x + grow && std::fabs(p.y - s.center.y) < s.half.y && std::fabs(p.z - s.center.z) < s.half.z + grow;
}
bool inView(const NyPart& p, const Vec3& eye, float far_) {
    if (p.empty()) return false;
    Vec3 lo(1e9f, 1e9f, 1e9f), hi(-1e9f, -1e9f, -1e9f);    // bounds() grows what it is given
    p.bounds(lo, hi);
    const Vec3 q(clampf(eye.x, lo.x, hi.x), clampf(eye.y, lo.y, hi.y), clampf(eye.z, lo.z, hi.z));
    return length(q - eye) < (p.range > 0 ? std::min(p.range, far_) : far_);
}
void writeSpots() {
    FILE* f = std::fopen("src/world/KingsInSpots.h", "wb");
    static const char* const act[] = { "Stand", "Sit", "Work", "Dance", "Look" };
    std::fprintf(f, "// Written by \"ny_kings_in spots\" from what KingsIn*.cpp build; do not edit by hand.\n"
                    "// Where people would be in the places of KingsIn.h: feet, the way they look, what they do.\n"
                    "// Sit: the hips go on what stands there, a seat 0.45 high (a bar stool 0.74). place counts as\n"
                    "// kKingsInPlaces does. Plain data: whoever peoples the borough takes as many as the hour asks.\n"
                    "#pragma once\nnamespace pm {\n"
                    "enum class KingsInAct : int { Stand, Sit, Work, Dance, Look };\n"
                    "struct KingsInSpot { int place; float x, y, z, yaw; KingsInAct act; const char* what; };\n"
                    "constexpr const char* kKingsInPlaces[] = {");
    for (int i = 0; i < (int)Place::Count; ++i) std::fprintf(f, "%s\"%s\"", i ? ", " : " ", kNames[i]);
    std::fprintf(f, " };\nconstexpr KingsInSpot kKingsInSpots[] = {\n");
    for (const kingsin::Person& p : kingsin::book().people)
        std::fprintf(f, "    { %d, %.2ff, %.2ff, %.2ff, %.2ff, KingsInAct::%s, \"%s\" },\n", (int)p.where, p.at.x, p.at.y, p.at.z, p.yaw,
            act[(int)p.act], p.what);
    std::fprintf(f, "};\n} // namespace pm\n");
    std::fclose(f);
    std::printf("%zu people written\n", kingsin::book().people.size());
}
}    // namespace

int main(int argc, char** argv) {
    const auto began = std::chrono::steady_clock::now();
    static RoadNet net;
    static NewYork city;
    NewYork::layRoads(net);
    city.build(net);
    int checks = 0, failed = 0;
    const int only = argc > 1 && std::isdigit((unsigned char)argv[1][0]) ? std::atoi(argv[1]) : -1;
    std::vector<int> asked;
    if (only >= 0)
        for (const char* p = argv[1]; p; p = std::strchr(p, ','), p = p ? p + 1 : p) asked.push_back(std::atoi(p));
    const bool pictures = argc > 1 && argv[argc - 1][0] == 'p' && argv[argc - 1][1] == 0;
    auto check = [&](bool ok, const char* what) {
        ++checks;
        if (!ok || only < 0)
            if (!ok) std::printf("  FAIL  %s\n", what);
        if (ok && only >= 0) std::printf("  ok    %s\n", what);
        failed += !ok;
    };

    NyDetail all;
    const auto t0 = std::chrono::steady_clock::now();
    buildKingsIn(city, net, all);
    const double took0 = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    const std::vector<kingsin::Person> people = kingsin::book().people;
    if (argc > 1 && !std::strcmp(argv[1], "spots")) {
        writeSpots();
        return 0;
    }
    const std::unique_ptr<NyMover> mover = makeKingsIn();

    // Everything else in the borough, for whatever might be stood on, and to look at.
    NyDetail others;
    buildNyParts(city, net, others, NyWithoutKingsIn);
    const std::vector<NyPart> street = nyStandIn(city);
    auto shoot = [&](const Vec3& eye, const Vec3& to, float fov, const char* file, double when) {
        std::vector<NyPart> seen;
        for (const std::vector<NyPart>* from : { (const std::vector<NyPart>*)&all.parts, (const std::vector<NyPart>*)&others.parts })
            for (const NyPart& p : *from)
                if (inView(p, eye, 150)) seen.push_back(p);
        seen.insert(seen.end(), street.begin(), street.end());
        if (mover) {
            mover->update(when, 15, eye);
            nyAppendMover(seen, *mover);
        }
        return nyPicture(seen, eye, to, fov, file);
    };
    if (argc >= 10) {
        const nya::Plan plan = kingsin::planOf((Place)only);
        auto at = [&](int i) { return plan.at((float)std::atof(argv[i]), (float)std::atof(argv[i + 2]), (float)std::atof(argv[i + 1])); };
        return shoot(at(2), at(5), (float)std::atof(argv[8]), argv[9], argc > 10 ? std::atof(argv[10]) : 20.0) ? 0 : 1;
    }

    // The ground kept free: whole lots, and nothing of the borough left on them.
    for (int n = 0; n < (int)Place::Count; ++n) {
        const kingsin::Lot& l = kingsin::lotOf((Place)n);
        if (n != (int)Place::Yards && n != (int)Place::Alley) check(kingsin::kept(l.x0 + 1, l.z0 + 1, l.x1 - 1, l.z1 - 1), l.name);
    }

    std::vector<NyDetail> houses((size_t)Place::Count);    // each alone, for its neighbours to be held against
    for (int k = 0; k < (int)Place::Count; ++k) kingsin::raise((Place)k, houses[(size_t)k]);
    size_t mostTris = 0, mostBoxes = 0;
    for (int n = 0; n < (int)Place::Count; ++n) {
        if (only >= 0 && std::find(asked.begin(), asked.end(), n) == asked.end()) continue;
        const kingsin::Lot& lot = kingsin::lotOf((Place)n);
        const nya::Plan plan = kingsin::planOf(lot);
        NyDetail d, again;
        kingsin::raise((Place)n, d);
        kingsin::raise((Place)n, again);
        if (d.parts.empty()) {
            std::printf("%s: not built\n", kNames[n]);
            continue;
        }
        auto back = [&](const Vec3& p) {
            const Vec3 q = p - plan.o;
            return Vec3(dot(q, plan.r), dot(q, plan.in), q.y);
        };    // u, v, y
        auto spotAt = [&](const Vec3& s) { return plan.at(s.x, s.z, s.y); };
        std::printf("%s: ", kNames[n]);
        const int before = failed;

        // ---- geometry
        const NyFaults f = nyCheck(d);
        int shown = 0;
        for (const NyPart& p : d.parts) {
            auto one = [&](const SimpleMeshData& m) {
                for (size_t i = 0; i + 2 < m.idx.size(); i += 3) {
                    const SimpleVertex &v = m.verts[m.idx[i]], &q = m.verts[m.idx[i + 1]], &r = m.verts[m.idx[i + 2]];
                    const Vec3 c = cross(q.pos - v.pos, r.pos - v.pos), at = back(v.pos);
                    const float top = std::max(v.col.x, std::max(v.col.y, v.col.z));
                    if ((dot(c, v.nrm) < 0.0f || length(c) < 1e-7f || top > 1.01f || top < .004f) && shown++ < 24)
                        std::printf("  %s at u %.2f v %.2f y %.2f\n",
                            top > 1.01f || top < .004f ? "tint"
                            : length(c) < 1e-7f        ? "sliver"
                                                       : "inside out",
                            at.x, at.y, at.z);
                }
            };
            for (const SimpleMeshData& m : p.skin) one(m);
            one(p.glow);
        }
        check(f.all() == 0 && f.sliver == 0, "geometry is sound, no slivers");
        check(flicker(d, plan) == 0, "no two sheets in one plane");
        check(fingerprint(d) == fingerprint(again) && d.parts.size() == again.parts.size(), "the same twice running");
        auto drawnAt = [&](const Vec3& eye) {
            size_t t = 0;
            for (const NyPart& p : d.parts)
                if (p.range > 0 && p.range < 200 && inView(p, eye, 1e9f)) t += p.tris();
            return t;
        };
        size_t most = 0;
        const char* where = "";
        for (const Spot& s : kSpots)
            if ((int)s.place == n) {
                const Vec3 e = spotAt(s.eye), l = spotAt(s.to);
                const size_t t = drawnAt(e);
                if (only >= 0 || pictures)
                    std::printf("  %-12s %.1f,%.2f,%.1f looking at %.1f,%.1f,%.1f  (%zu triangles)\n", s.tag, e.x, e.y, e.z, l.x, l.y, l.z, t);
                if (t > most) {
                    most = t;
                    where = s.tag;
                }
            }
        for (const NyPlace& p : d.places) {
            const size_t t = drawnAt(p.pos + Vec3(0, 1.67f, 0));
            if (t > most) {
                most = t;
                where = p.name;
            }
        }
        size_t folk = 0;
        for (const kingsin::Person& p : people) folk += (int)p.where == n;
        std::printf("  %zu solids, %zu rooms, %zu places, %zu lamps, %zu people; at most %zu triangles in range (%s)\n", d.solids.size(),
            d.rooms.size(), d.places.size(), d.lamps.size(), folk, most, where);
        mostTris = std::max(mostTris, most);
        mostBoxes = std::max(mostBoxes, d.solids.size());
        // Fourteen gardens in the open are one place by the book; a house has walls to hide behind.
        check(most <= ((Place)n == Place::Yards        ? 140000u
                          : (Place)n == Place::Studios ? 125000u
                                                       : 90000u),
            "triangles of the place in range: at most 90000, 125000 in the ten studios, 140000 in the yards");
        check(d.solids.size() <= 450, "at most 450 boxes");
        int thin = 0;
        for (const NewYork::Solid& s : d.solids)
            if (std::min({ s.half.x, s.half.y, s.half.z }) < .029f) {
                if (thin++ < 4) {
                    const Vec3 q = back(s.center);
                    std::printf("  thin box at u %.2f v %.2f y %.2f: %.3f %.3f %.3f\n", q.x, q.y, q.z, s.half.x, s.half.y, s.half.z);
                }
            }
        check(thin == 0, "no box thinner than a hand");

        // ---- nobody else's ground: not a box of the city's or of another part inside ours, no road
        int clash = 0, poke = 0, road = 0;
        std::vector<NewYork::Solid> close;
        city.solidsNear(plan.at(.5f * plan.w, 0, .5f * plan.deep), 80, close);
        for (const NewYork::Solid& s : others.solids)
            if (length(s.center - plan.at(.5f * plan.w, 0, .5f * plan.deep)) < 120) close.push_back(s);
        for (int k = 0; k < (int)Place::Count; ++k)
            if (k != n)
                if (length(kingsin::planOf((Place)k).o - plan.o) < 160)
                    close.insert(close.end(), houses[(size_t)k].solids.begin(), houses[(size_t)k].solids.end());
        for (const NewYork::Solid& a : d.solids)
            for (const NewYork::Solid& b : close) {
                const Vec3 g = a.center - b.center, h = a.half + b.half;
                const float x = h.x - std::fabs(g.x), y = h.y - std::fabs(g.y), z = h.z - std::fabs(g.z);
                if (x < .02f || y < .02f || z < .02f || b.center.y + b.half.y < .02f) continue;
                if (clash++ < 6) {
                    const Vec3 q = back(b.center), r = back(a.center);
                    std::printf("  our box at u %.1f v %.1f y %.1f stands in another's at u %.1f v %.1f y %.1f (%.2f %.2f %.2f)\n", r.x, r.y, r.z,
                        q.x, q.y, q.z, x, y, z);
                }
            }
        Vec3 ours0(1e9f, 0, 1e9f), ours1(-1e9f, 0, -1e9f);    // only what could touch us is asked, corner by corner
        for (const NyPart& p : d.parts)
            if (!p.empty()) {
                Vec3 a(1e9f, 1e9f, 1e9f), b(-1e9f, -1e9f, -1e9f);
                p.bounds(a, b);
                ours0 = Vec3(std::min(ours0.x, a.x), 0, std::min(ours0.z, a.z));
                ours1 = Vec3(std::max(ours1.x, b.x), 0, std::max(ours1.z, b.z));
            }
        std::vector<NewYork::Solid> touch;
        for (const NewYork::Solid& s : close)
            if (s.center.x + s.half.x > ours0.x && s.center.x - s.half.x < ours1.x && s.center.z + s.half.z > ours0.z &&
                s.center.z - s.half.z < ours1.z)
                touch.push_back(s);
        for (const NyPart& p : d.parts)
            for (const SimpleMeshData& m : p.skin)
                for (const SimpleVertex& v : m.verts)
                    for (const NewYork::Solid& s : touch)
                        if (s.center.y + s.half.y > .3f && std::fabs(v.pos.y - s.center.y) < s.half.y - .03f && inside(s, v.pos, -.06f)) {
                            if (poke++ < 4) {
                                const Vec3 q = back(v.pos);
                                std::printf("  a corner at u %.2f v %.2f y %.2f is in another's box\n", q.x, q.y, q.z);
                            }
                            break;
                        }
        check(clash == 0 && poke == 0, "clear of the city's houses and of every other part");
        for (const NewYork::Solid& s : d.solids)
            for (float ex : { -1.0f, 1.0f })
                for (float ez : { -1.0f, 1.0f }) {
                    if (s.center.y - s.half.y > 5.4f || s.center.y + s.half.y < .02f) continue;
                    const Vec3 c = s.center + Vec3(ex * s.half.x, 0, ez * s.half.z);
                    bool paved = false;
                    for (const NyBlock* b : city.allBlocks())
                        paved = paved || (c.x > b->px0 + .3f && c.x < b->px1 - .3f && c.z > b->pz0 + .3f && c.z < b->pz1 - .3f);
                    road += !paved;
                }
        check(road == 0, "no box on a roadway");

        // ---- lamps
        int buried = 0, dark = 0;
        for (const CityLamp& l : d.lamps)
            for (const NewYork::Solid& s : d.solids)
                if (inside(s, l.pos, 0.02f)) {
                    if (buried++ < 5) {
                        const Vec3 q = back(l.pos);
                        std::printf("  lamp in a box at u %.1f v %.1f y %.1f\n", q.x, q.y, q.z);
                    }
                }
        for (const NyRoom& r : d.rooms) {
            bool lit = false;
            for (const CityLamp& l : d.lamps) {
                const Vec3 q(clampf(l.pos.x, r.lo.x, r.hi.x), clampf(l.pos.y, r.lo.y, r.hi.y), clampf(l.pos.z, r.lo.z, r.hi.z));
                lit = lit || length(q - l.pos) < 0.4f;
            }
            if (!lit) {
                ++dark;
                std::printf("  no lamp in %s\n", r.name);
            }
        }
        check(buried == 0, "no lamp inside a box");
        check(dark == 0, "a lamp in every room");

        // ---- walking: all our boxes and everybody's about, on a slab for the pavement
        Vec3 lo(1e9f, -7, 1e9f), hi(-1e9f, 0, -1e9f);
        for (const NewYork::Solid& s : d.solids) {
            lo.x = std::min(lo.x, s.center.x - s.half.x);
            lo.z = std::min(lo.z, s.center.z - s.half.z);
            hi.x = std::max(hi.x, s.center.x + s.half.x);
            hi.z = std::max(hi.z, s.center.z + s.half.z);
        }
        lo = lo - Vec3(8, 0, 8);
        hi = hi + Vec3(8, 0, 8);
        NyDetail w;
        for (const std::vector<NewYork::Solid>* from :
            { (const std::vector<NewYork::Solid>*)&all.solids, (const std::vector<NewYork::Solid>*)&others.solids })
            for (const NewYork::Solid& s : *from)
                if (s.center.x + s.half.x > lo.x - 4 && s.center.x - s.half.x < hi.x + 4 && s.center.z + s.half.z > lo.z - 4 &&
                    s.center.z - s.half.z < hi.z + 4)
                    w.solids.push_back(s);
        for (const NyRect& r : nyWithout({ lo.x - 4, lo.z - 4, hi.x + 4, hi.z + 4 }, all.cuts)) {
            NewYork::Solid s;
            s.center = Vec3(.5f * (r.x0 + r.x1), -.25f, .5f * (r.z0 + r.z1));
            s.half = Vec3(.5f * (r.x1 - r.x0), .25f, .5f * (r.z1 - r.z0));
            w.solids.push_back(s);
        }
        std::vector<std::unique_ptr<NyWalker>> walks;
        auto goes = [&](const Vec3& from) {
            auto v = std::make_unique<NyWalker>(city, w, lo, hi);
            v->landX = -1e9f;
            const int cells = v->flood(from);
            walks.push_back(std::move(v));
            return cells;
        };
        auto there = [&](const Vec3& p, float loose) {
            for (auto& v : walks)
                if (v->reached(p, loose)) return true;
            return false;
        };
        const int out = goes(plan.at(.5f * plan.w, 0, -2.4f));
        if (only >= 0) std::printf("  a walk from the pavement covers %d cells\n", out);
        for (bool more = true; more && walks.size() < 6;) {
            more = false;
            for (const NyPlace& p : d.places)
                if (p.use == NyUse::Lift && there(p.pos, .4f) && !there(p.to, .4f)) {
                    goes(p.to);
                    more = true;
                }
        }
        int lost = 0;
        for (const NyRoom& r : d.rooms) {
            int in = 0, of = 0;
            for (float px = r.lo.x + .6f; px < r.hi.x - .4f; px += .8f)
                for (float pz = r.lo.z + .6f; pz < r.hi.z - .4f; pz += .8f) {
                    ++of;
                    in += there(Vec3(px, r.lo.y, pz), .2f);
                }
            if (in * 100 < of * 12 || !in) {
                ++lost;
                std::printf("  %s: %d of %d spots can be stood on\n", r.name, in, of);
            }
        }
        check(lost == 0, "every room is walked into");
        int far_ = 0, stuck = 0, hang = 0;
        auto stands = [&](const Vec3& p, const char* name, float loose, bool seat) {
            const Vec3 q = back(p);
            bool body = false, floor = false;
            for (const std::vector<NewYork::Solid>* from :
                { (const std::vector<NewYork::Solid>*)&w.solids, (const std::vector<NewYork::Solid>*)&close })
                for (const NewYork::Solid& s : *from) {
                    const float top = s.center.y + s.half.y;
                    floor = floor ||
                            (std::fabs(p.x - s.center.x) <= s.half.x && std::fabs(p.z - s.center.z) <= s.half.z && std::fabs(top - p.y) < .06f);
                    if (top > p.y + (seat ? .8f : .3f) && s.center.y - s.half.y < p.y + 1.75f &&
                        std::fabs(p.x - s.center.x) < s.half.x + (seat ? .05f : .2f) && std::fabs(p.z - s.center.z) < s.half.z + (seat ? .05f : .2f))
                        body = true;
                }
            if (!there(p, loose)) {
                ++far_;
                std::printf("  not reached: \"%s\" u %.1f v %.1f y %.2f\n", name, q.x, q.y, q.z);
            }
            if (body) {
                ++stuck;
                std::printf("  in a box: \"%s\" u %.1f v %.1f y %.2f\n", name, q.x, q.y, q.z);
            }
            if (!floor) {
                ++hang;
                std::printf("  no floor: \"%s\" u %.1f v %.1f y %.2f\n", name, q.x, q.y, q.z);
            }
        };
        for (const NyPlace& p : d.places) {
            stands(p.pos, p.name, p.use == NyUse::Seat ? .8f : .3f, p.use == NyUse::Seat);
            if (p.id < 0 || p.id > 19) ++hang;
            if (std::strlen(p.name) > 46) std::printf("  long name: %s\n", p.name);
        }
        check(far_ == 0, "every place to use is reached");
        check(stuck == 0 && hang == 0, "places stand on floors, clear of boxes");
        far_ = stuck = hang = 0;
        for (const kingsin::Person& p : people)
            if ((int)p.where == n) stands(p.at, p.what, p.act == kingsin::Act::Sit ? 1.0f : .5f, p.act == kingsin::Act::Sit);
        check(far_ == 0 && stuck == 0 && hang == 0, "people have a floor under them and room to be there");
        int off = 0, looks = 0;
        for (const Spot& s : kSpots) {
            if ((int)s.place != n) continue;
            ++looks;
            if (s.eye.y < 0 || s.eye.z > 4.0f + (s.fov > 90 ? 0 : 60)) continue;    // across the street
            bool on = false;
            for (float e = 1.35f; e < 1.95f; e += .1f) on = on || there(spotAt(s.eye) - Vec3(0, e, 0), .5f);
            if (!on) {
                ++off;
                std::printf("  spot %s is not on a floor\n", s.tag);
            }
        }
        check(off == 0 && looks > 0, "camera spots are where a person can stand");
        if (failed == before && only < 0) std::printf("  sound\n");
        if (pictures)
            for (const Spot& s : kSpots)
                if ((int)s.place == n)
                    check(shoot(spotAt(s.eye), spotAt(s.to), s.fov, (std::string("build_ny/kingsin/pic/") + kNames[n] + "_" + s.tag + ".bmp").c_str(),
                              20.0),
                        "picture written");
    }

    if (only < 0) {
        std::printf("together: built in %.0f ms, %zu solids, %zu rooms, %zu places, %zu lamps, %zu people, ", took0, all.solids.size(),
            all.rooms.size(), all.places.size(), all.lamps.size(), people.size());
        nyCheck(all);
        // ---- the header of people is what is built
        size_t agree = 0;
        const size_t listed = sizeof(kKingsInSpots) / sizeof(kKingsInSpots[0]);
        for (size_t i = 0; i < std::min(listed, people.size()); ++i)
            agree += (int)people[i].where == kKingsInSpots[i].place &&
                     length(people[i].at - Vec3(kKingsInSpots[i].x, kKingsInSpots[i].y, kKingsInSpots[i].z)) < .02f;
        if (agree != people.size() || listed != people.size())
            std::printf("  KingsInSpots.h lists %zu, %zu agree, %zu are built: run ny_kings_in spots\n", listed, agree, people.size());
        check(agree == people.size() && listed == people.size(), "KingsInSpots.h is up to date");
        int twice = 0;
        for (const NyPlace& p : all.places)
            for (const NyPlace& q : others.places)
                if (length(p.pos - q.pos) < .5f) {
                    ++twice;
                    std::printf("  \"%s\" is where \"%s\" is\n", p.name, q.name);
                }
        check(twice == 0, "no place on another's");
        // ---- the pool of near boxes
        city.addSolids(others.solids);
        std::vector<NewYork::Solid> close;
        auto pool = [&](const char* what) {
            size_t most = 0;
            Vec3 at;
            for (float x = 1960; x < 2760; x += 22)
                for (float z = -720; z < 900; z += 22) {
                    city.solidsNear(Vec3(x, 0, z), city.cfg.solidLoad, close);
                    if (close.size() > most) {
                        most = close.size();
                        at = Vec3(x, 0, z);
                    }
                }
            std::printf("%s: at most %zu of %d boxes within %.0f m, at %.0f %.0f\n", what, most, city.cfg.solidSlots, city.cfg.solidLoad, at.x, at.z);
            return most;
        };
        pool("without them");
        city.addSolids(all.solids);
        check(pool("with them") <= (size_t)city.cfg.solidSlots - 64,
            "the pool of boxes holds with every part together, less the 64 main.cpp keeps for events");
        std::printf("most in one place: %zu boxes, %zu triangles in range\n", mostBoxes, mostTris);
        // ---- what moves
        if (mover) {
            size_t moving = 0, bad = 0, unlit = 0;
            double worst = 0, sum = 0;
            int ran = 0;
            for (int n = 0; n < (int)Place::Count; ++n)
                for (double t : { 0.0, 7.3, 20.0, 61.0, 3000.0 }) {
                    const nya::Plan p = kingsin::planOf((Place)n);
                    const Vec3 eye = p.at(.5f * p.w, 1.7f, .5f * p.deep);
                    mover->update(t, 15, eye);
                    std::vector<NyPart> now;
                    nyAppendMover(now, *mover);
                    const NyFaults g = nyCheck(now, false);
                    moving = std::max(moving, (size_t)g.tris);
                    bad += (size_t)g.all() + (size_t)g.sliver;
                    if (g.all() + g.sliver && t == 0)
                        std::printf("  moving at %d: normals %d, tints %d, inside out %d, slivers %d\n", n, g.nan, g.tint, g.twisted, g.sliver);
                    const auto a = std::chrono::steady_clock::now();
                    for (int i = 0; i < 200; ++i) mover->update(t + .016 * i, 15, eye);
                    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count() / 200;
                    worst = std::max(worst, ms);
                    sum += ms;
                    ++ran;
                }
            for (const NyModel& m : mover->models) unlit += !m.part.glow.idx.empty() && !m.part.lit;
            mover->update(5, 12, Vec3(0, 2, 0));
            size_t idle = 0;
            for (const NyModel& m : mover->models) idle += m.at.size();
            std::printf("moving: %zu models, at most %zu triangles about one place; a frame costs %.4f ms on average, %.4f at the worst\n",
                mover->models.size(), moving, sum / ran, worst);
            check(bad == 0 && unlit == 0, "moving things are sound, and lit by day");
            check(idle == 0, "nothing moves when nobody is near");
            check(worst < .3, "under 0.3 ms a frame");
        }
    }
    const double took = std::chrono::duration<double>(std::chrono::steady_clock::now() - began).count();
    std::printf("%d checks, %d failed, %.1f s\n", checks, failed, took);
    return failed != 0;
}
