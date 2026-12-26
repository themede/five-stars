// Halcyon Shore (NyShore*): is the geometry sound, does it stand clear of Kings and of
// everything else, can every place in it be walked to, does the mover keep its promises
// and what does it cost.
//   build_ny/shore/ny_shore.exe                     all checks, no pictures
//   build_ny/shore/ny_shore.exe p [name]            the pictures of kShots, or one
//   build_ny/shore/ny_shore.exe x ex ey ez tx ty tz fov hour seconds file.bmp
#include "ny_walk.h"
#include "../src/game/ShoreRides.h"
#include "../src/world/Kings.h"
#include "../src/world/NyHarbourKit.h"
#include "../src/world/NyKinds.h"
#include "../src/world/NyParts.h"
#include "../src/world/NyShoreKit.h"
#include "../src/world/NyShoreSpots.h"
#include "../src/world/Roads.h"
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <set>
#include <string>
#include <unordered_map>
using namespace pm;
using namespace pm::nyshore;

namespace {
struct Shot {
    const char* name;
    Vec3 eye, to;
    float fov, hour, t;
};
const Shot kShots[] = {
    { "air", Vec3(2946, 95, -960), Vec3(2946, 0, -735), 75, 14, 40 },
    { "air_n", Vec3(2946, 95, -960), Vec3(2946, 0, -735), 75, 22, 40 },
    { "gate", Vec3(2946, 1.7f, -655.5f), Vec3(2946, 7, -676), 90, 14, 40 },
    { "gate_n", Vec3(2943, 1.7f, -655.5f), Vec3(2946, 7, -676), 90, 22, 40 },
    { "walk", Vec3(2866, 2.9f, -812), Vec3(2960, 4, -806), 72, 14, 40 },
    { "walk_n", Vec3(2866, 2.9f, -812), Vec3(2960, 4, -806), 72, 22, 40 },
    { "beach", Vec3(2900, 1.7f, -872), Vec3(2985, 1, -850), 72, 14, 40 },
    { "shell", Vec3(2836, 1.7f, -769), Vec3(2781, 6, -769), 74, 14, 40 },
    { "cups", Vec3(2972, 1.7f, -721), Vec3(2970, 2.6f, -738), 78, 14, 50 },
    { "bump", Vec3(3051, 1.7f, -717), Vec3(3051, 3, -735), 78, 14, 60 },
    { "ghost", Vec3(3006, 1.7f, -711.5f), Vec3(3010, 7, -724), 100, 14, 40 },
    { "ghost_n", Vec3(3006, 1.7f, -711.5f), Vec3(3010, 7, -724), 100, 22, 40 },
    { "ghost_in", Vec3(3015, 1.6f, -728.6f), Vec3(3003, 1.7f, -728.6f), 80, 14, 47 },
    { "flume", Vec3(3032, 1.7f, -761), Vec3(3030, 4, -776), 82, 14, 169 },
    { "flume2", Vec3(2990, 6, -812), Vec3(3040, 5, -780), 75, 14, 40 },
    { "little", Vec3(3066, 1.9f, -737), Vec3(3082, 1, -737), 78, 14, 60 },
    { "fun", Vec3(2824, 1.7f, -735), Vec3(2828, 5, -718), 82, 14, 40 },
    { "fun_in", Vec3(2821, 1.7f, -713), Vec3(2817, 1.4f, -705), 80, 14, 40 },
    { "fun_barrel", Vec3(2821, 1.7f, -692), Vec3(2821, 1.7f, -684), 80, 14, 40 },
    { "stalls", Vec3(2990, 1.7f, -722), Vec3(2990, 2, -707), 88, 14, 40 },
    { "gallery", Vec3(2976, 1.7f, -712), Vec3(2975, 1.9f, -705), 80, 14, 40 },
    { "kiosks", Vec3(2990, 1.7f, -695.5f), Vec3(2975, 2.4f, -701), 82, 14, 40 },
    { "palace", Vec3(2976, 1.7f, -656), Vec3(2976, 5, -676), 86, 14, 40 },
    { "palace_n", Vec3(2976, 1.7f, -656), Vec3(2976, 5, -676), 86, 22, 40 },
    { "palace_in", Vec3(2990, 1.7f, -685), Vec3(2970, 1.6f, -680), 80, 14, 40 },
    { "clam", Vec3(3100, 2.9f, -815), Vec3(3113, 4, -796), 80, 14, 40 },
    { "arcade", Vec3(2895, 1.7f, -738), Vec3(2895, 5, -712), 88, 14, 40 },
    { "arcade_in", Vec3(2915, 1.7f, -709), Vec3(2895, 1.6f, -690), 82, 14, 40 },
    { "show", Vec3(2788, 1.7f, -656), Vec3(2788, 4.4f, -675), 86, 14, 40 },
    { "show_in", Vec3(2788, 1.9f, -690), Vec3(2788, 2.2f, -708), 78, 14, 34 },
    { "aqua", Vec3(2908, 1.7f, -727), Vec3(2904, 4, -746), 84, 14, 40 },
    { "aqua_in", Vec3(2898, 1.7f, -778), Vec3(2904, 2, -793), 82, 14, 40 },
    { "aqua_tun", Vec3(2909, 1.5f, -781), Vec3(2909, 1.9f, -760), 84, 14, 40 },
    { "seals", Vec3(2867, 2.2f, -751), Vec3(2867, 1, -772), 76, 14, 40 },
    { "row", Vec3(2860, 1.7f, -664), Vec3(2800, 4, -655), 80, 14, 40 },
    { "row_n", Vec3(2915, 1.7f, -666), Vec3(2850, 4, -654), 80, 22, 40 },
    { "shop_in", Vec3(2821, 1.7f, -652), Vec3(2821, 1.5f, -640), 84, 14, 40 },
    { "term", Vec3(3034, 1.7f, -690), Vec3(3034, 7, -654), 84, 14, 40 },
    { "term_in", Vec3(3012, 1.7f, -651), Vec3(3040, 3, -636), 84, 14, 40 },
    { "term_shed", Vec3(3030, 2.7f, -627), Vec3(3044, 2.4f, -606), 84, 14, 40 },
    { "play", Vec3(3102, 1.7f, -738), Vec3(3114, 3, -728), 82, 14, 42 },
    { "midway_n", Vec3(3029, 1.7f, -716), Vec3(2985, 3, -712), 80, 22, 40 },
};

// nyPicture with the time of day: after dark a dim sky, what glows, and each lamp on what is near it.
bool picture(
    const std::vector<NyPart>& parts, const std::vector<CityLamp>& lamps, const Vec3& eye, const Vec3& to, float fov, float hour, const char* file) {
    const bool night = hour > 18.2f || hour < 6.4f;
    if (!night) return nyPicture(parts, eye, to, fov, file);
    std::vector<NyPart> lit;
    for (const NyPart& p : parts) {
        NyPart q;
        for (int s = 0; s < (int)NySkin::Count; ++s) {
            const SimpleMeshData& m = p.skin[s];
            static const Vec3 tone[(int)NySkin::Count] = { { 1.15f, .85f, .78f }, { 1.05f, 1.02f, .95f }, { 1, 1, 1 }, { .85f, .92f, 1.0f },
                { 1.1f, .85f, .6f }, { 1, 1, .98f }, { .22f, .23f, .25f }, { .16f, .32f, .10f },
                { 1, 1, 1 }, { 1, 1, 1 }, { 1, 1, 1 }, { 1, 1, 1 }, { 1, 1, 1 }, { 1, 1, 1 }, { 1, 1, 1 }, { 1, 1, .98f }, { 1, 1, 1 }, { 1, 1, 1 } };
            for (size_t i = 0; i + 2 < m.idx.size(); i += 3) {    // as if it glowed by what falls on it
                Vec3 at(0, 0, 0), n = m.verts[m.idx[i]].nrm, col = m.verts[m.idx[i]].col;
                for (int k = 0; k < 3; ++k) at += m.verts[m.idx[i + (size_t)k]].pos * (1.0f / 3);
                if (dot(n, at - eye) > 0 || lengthXZ(at - eye) > 330) continue;
                Vec3 light(.020f, .026f, .045f);
                for (const CityLamp& l : lamps) {
                    const Vec3 d = l.pos - at;
                    const float r2 = dot(d, d);
                    if (r2 > l.range * l.range) continue;
                    const float fade = sq(1 - r2 / (l.range * l.range));
                    light += l.color * (l.intensity * fade * std::max(dot(n, d) / std::sqrt(r2 + .01f), .08f) / (r2 + 2.0f) * .030f);
                }
                const uint32_t base = (uint32_t)q.glow.verts.size();
                for (int k = 0; k < 3; ++k) {
                    SimpleVertex v = m.verts[m.idx[i + (size_t)k]];
                    v.col = Vec3(col.x * tone[s].x * light.x, col.y * tone[s].y * light.y, col.z * tone[s].z * light.z);
                    q.glow.verts.push_back(v);
                    q.glow.idx.push_back(base + (uint32_t)k);
                }
            }
        }
        nykit::append(q.glow, p.glow, Mat4::identity());
        lit.push_back(std::move(q));
    }
    // a black dome, or the day's sky would show
    nymesh::ball(lit.emplace_back().glow, eye, Vec3(1, 1, 1), Vec3(.006f, .008f, .018f), 6, 10);
    for (SimpleVertex& v : lit.back().glow.verts) {
        v.pos = eye + (v.pos - eye) * 900.0f;
        v.nrm = v.nrm * -1.0f;
    }
    for (size_t i = 0; i + 2 < lit.back().glow.idx.size(); i += 3) std::swap(lit.back().glow.idx[i], lit.back().glow.idx[i + 1]);
    return nyPicture(lit, eye, to, fov, file);
}
bool overlaps(const NewYork::Solid& a, const NewYork::Solid& b, float slack) {
    const Vec3 g = a.center - b.center, h = a.half + b.half;
    return h.x - std::fabs(g.x) > slack && h.y - std::fabs(g.y) > .05f && h.z - std::fabs(g.z) > slack;
}
double print(const NyDetail& d) {
    double sum = 0;
    size_t i = 0;
    for (const NyPart& p : d.parts)
        for (const SimpleMeshData& m : p.skin)
            for (const SimpleVertex& v : m.verts) sum += (double)(v.pos.x + 3.1f * v.pos.y + 7.7f * v.pos.z + v.col.x) * (double)(1 + (i++ % 97));
    for (const NewYork::Solid& s : d.solids) sum += s.center.x * s.half.z + s.half.y;
    return sum;
}
// Two sheets in one plane, facing one way, one over the other, in different paint: on the screen they fight.
struct Sheet {
    Vec3 p[3], n, col;
    float d;
    int skin;
};
float sharedArea(const Sheet& a, const Sheet& b) {
    const Vec3 u = normalize(a.p[1] - a.p[0]), v = cross(a.n, u);
    struct Flat {
        float x, y;
    };
    std::vector<Flat> poly, next;
    Flat cut[3];
    for (int i = 0; i < 3; ++i) {
        poly.push_back({ dot(a.p[i] - a.p[0], u), dot(a.p[i] - a.p[0], v) });
        cut[i] = { dot(b.p[i] - a.p[0], u), dot(b.p[i] - a.p[0], v) };
    }
    const float turn = (cut[1].x - cut[0].x) * (cut[2].y - cut[0].y) - (cut[2].x - cut[0].x) * (cut[1].y - cut[0].y) > 0 ? 1.0f : -1.0f;
    for (int i = 0; i < 3 && !poly.empty(); ++i) {    // what is left of the one inside each edge of the other
        const Flat &p = cut[i], &q = cut[(i + 1) % 3];
        auto in = [&](const Flat& w) { return turn * ((q.x - p.x) * (w.y - p.y) - (q.y - p.y) * (w.x - p.x)); };
        next.clear();
        for (size_t k = 0; k < poly.size(); ++k) {
            const Flat &x = poly[k], &y = poly[(k + 1) % poly.size()];
            const float e = in(x), f = in(y), t = e / (e - f);
            if (e >= 0) next.push_back(x);
            if ((e >= 0) != (f >= 0)) next.push_back({ lerpf(x.x, y.x, t), lerpf(x.y, y.y, t) });
        }
        poly.swap(next);
    }
    float area = 0;
    for (size_t k = 0; k < poly.size(); ++k) area += poly[k].x * poly[(k + 1) % poly.size()].y - poly[(k + 1) % poly.size()].x * poly[k].y;
    return .5f * std::fabs(area);
}
int flicker(const NyDetail& d, int show) {
    std::unordered_map<int64_t, std::vector<Sheet>> plane;    // by the plane and a square of six metres
    std::set<std::string> told;                               // one of a kind is enough to find the rest
    int found = 0;
    for (const NyPart& made : d.parts) {
        NyPart p = made;
        nySettle(p, p.clean);                                 // as the game does when it goes to the card
        for (int s = 0; s <= (int)NySkin::Count; ++s) {
            const SimpleMeshData& m = s < (int)NySkin::Count ? p.skin[s] : p.glow;
            for (size_t i = 0; i + 2 < m.idx.size(); i += 3) {
                Sheet t;
                for (int k = 0; k < 3; ++k) t.p[k] = m.verts[m.idx[i + (size_t)k]].pos;
                const Vec3 c = cross(t.p[1] - t.p[0], t.p[2] - t.p[0]);
                if (length(c) < .012f || (t.p[0].y < .3f && c.y < -.9f * length(c))) continue;    // smaller than a hand, or seen by moles only
                t.n = normalize(c);
                t.col = m.verts[m.idx[i]].col;
                t.skin = s;
                const Vec3 base(2946, 0, -750);
                t.d = dot(t.n, t.p[0] - base);
                const Vec3 lo = minV(t.p[0], minV(t.p[1], t.p[2])) - base, hi = maxV(t.p[0], maxV(t.p[1], t.p[2])) - base;
                const int64_t dir = (int64_t)std::lround(t.n.x * 50 + 50) * 10201 + (int64_t)std::lround(t.n.y * 50 + 50) * 101 +
                                    (int64_t)std::lround(t.n.z * 50 + 50);
                bool counted = false;
                for (int x = (int)std::floor(lo.x / 6); x <= (int)std::floor(hi.x / 6); ++x)
                    for (int z = (int)std::floor(lo.z / 6); z <= (int)std::floor(hi.z / 6); ++z) {
                        std::vector<Sheet>& near_ = plane[(dir * 73856093) ^ ((int64_t)x * 19349663) ^ ((int64_t)z * 83492791)];
                        for (const Sheet& o : near_) {
                            if (counted || std::fabs(o.d - t.d) > .0015f || dot(o.n, t.n) < .9995f || s == (int)NySkin::Grass ||
                                (o.skin == s && length(o.col - t.col) < .02f))
                                continue;
                            if (sharedArea(t, o) < .012f) continue;
                            counted = true;
                            const Vec3 q = (t.p[0] + t.p[1] + t.p[2]) * (1.0f / 3);
                            ++found;
                            char kind[64];
                            std::snprintf(kind, sizeof(kind), "%d %d %.0f %.0f %.0f", s, o.skin, q.x / 25, q.z / 25, q.y * 8);
                            if (told.insert(kind).second && (int)told.size() <= show)
                                std::printf("  two sheets at %.2f %.2f %.2f, looking %.1f %.1f %.1f, skins %d and %d, paint %.2f %.2f %.2f and %.2f "
                                            "%.2f %.2f\n",
                                    q.x, q.y, q.z, t.n.x, t.n.y, t.n.z, s, o.skin, t.col.x, t.col.y, t.col.z, o.col.x, o.col.y, o.col.z);
                        }
                        near_.push_back(t);
                    }
            }
        }
    }
    if (found) std::printf("  %d in all\n", found);
    return found;
}
int failed = 0;
void check(bool ok, const char* what) {
    std::printf("  %s  %s\n", ok ? "ok  " : "FAIL", what);
    failed += !ok;
}
}    // namespace

int main(int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    using Clock = std::chrono::steady_clock;
    auto since = [](Clock::time_point a) { return std::chrono::duration<double, std::milli>(Clock::now() - a).count(); };
    static RoadNet net;
    static NewYork city;
    NewYork::layRoads(net);
    city.build(net);
    NyDetail d;
    std::puts("district laid");
    const auto t0 = Clock::now();
    buildNyShore(city, net, d);
    const double buildMs = since(t0);
    const auto mover = makeNyShore();

    if (argc > 1 && argv[1][0] == 'c') {    // what each builder costs, by sheet
        struct {
            const char* n;
            void (*f)(Sheets&);
        } all[] = { { "ground", ground }, { "gateway", gateway }, { "backdrop", backdrop }, { "boardwalk", boardwalk }, { "beach", beachThings },
            { "shell", bandShell }, { "playground", playground }, { "cups", cups }, { "dodgems", dodgems }, { "ghost", ghostHotel },
            { "flume", flume }, { "little", littleRailway }, { "fun", funhouse }, { "midway", midway }, { "arcade", arcade }, { "palace", palace },
            { "clams", clamBar }, { "kiosks", kiosks }, { "sideshow", sideshow }, { "aquarium", aquarium }, { "row", surfRow },
            { "terminus", terminus } };
        for (auto& a : all) {
            NyDetail q;
            {
                Sheets s(q);
                a.f(s);
            }
            size_t n[4] = {};
            for (const NyPart& p : q.parts) n[p.range <= 0 ? 0 : p.range > 200 ? 1 : p.range > 80 ? 2 : 3] += p.tris();
            std::printf("%-11s always %6zu  mid %6zu  fine %6zu  tiny %6zu  boxes %4zu\n", a.n, n[0], n[1], n[2], n[3], q.solids.size());
        }
        return 0;
    }
    if (argc > 1) {
        NyDetail k;
        buildKings(city, net, k);
        std::vector<NyPart> still = d.parts;
        for (const NyTree& t : d.trees) {
            NyPart p;
            nymesh::rod(p.of(NySkin::Wood), t.pos, t.pos + Vec3(0, .5f * t.height, 0), .16f, .1f, Vec3(.2f, .15f, .1f), 6);
            nymesh::ball(
                p.of(NySkin::Grass), t.pos + Vec3(0, .68f * t.height, 0), Vec3(t.radius, .32f * t.height, t.radius) * .8f, Vec3(.7f, .9f, .5f), 5, 8);
            still.push_back(p);
        }
        for (const NyPart& p : k.parts) {
            Vec3 lo(1e9f, 1e9f, 1e9f), hi = lo * -1.0f;
            if (p.empty()) continue;
            p.bounds(lo, hi);
            if (hi.x > 2300 && lo.z < -560) still.push_back(p);
        }
        {
            NyPart g;
            for (float x = 2300; x < 3600; x += 65)
                for (float z = -900; z < -560; z += 42.5f)
                    nymesh::facing(g.of(NySkin::Asphalt), Vec3(0, 1, 0), Vec3(x, 0, z), Vec3(x + 65, 0, z), Vec3(x + 65, 0, z + 42.5f),
                        Vec3(x, 0, z + 42.5f), Vec3(.8f, .8f, .7f));
            for (float x = 2300; x < 3600; x += 130)
                for (float z = -1500; z < -880; z += 62)
                    nymesh::facing(g.of(NySkin::Metal), Vec3(0, 1, 0), Vec3(x, -.35f, z), Vec3(x + 130, -.35f, z), Vec3(x + 130, -.35f, z + 62),
                        Vec3(x, -.35f, z + 62), Vec3(.10f, .20f, .24f));
            still.push_back(std::move(g));
        }
        auto shoot = [&](const Vec3& eye, const Vec3& to, float fov, float hour, double t, const char* file) {
            std::vector<NyPart> all;
            for (const NyPart& p : still) {
                if (p.range > 0) {
                    Vec3 lo(1e9f, 1e9f, 1e9f), hi = lo * -1.0f;
                    if (p.empty()) continue;
                    p.bounds(lo, hi);
                    if (length(Vec3(clampf(eye.x, lo.x, hi.x), clampf(eye.y, lo.y, hi.y), clampf(eye.z, lo.z, hi.z)) - eye) > p.range) continue;
                }
                all.push_back(p);
            }
            mover->update(t, hour, eye);
            nyAppendMover(all, *mover);
            return picture(all, d.lamps, eye, to, fov, hour, file);
        };
        if (argv[1][0] == 'x' && argc >= 12) {
            auto f = [&](int i) { return (float)std::atof(argv[i]); };
            return shoot(Vec3(f(2), f(3), f(4)), Vec3(f(5), f(6), f(7)), f(8), f(9), f(10), argv[11]) ? 0 : 1;
        }
        if (argv[1][0] == 'r') {    // from the seats and from behind the counters
            const auto oldPark = makeKings();
            struct {
                const char* name;
                bool old;
                int ride;
                float after, yaw, pitch;
            } sit[] = { { "r_cups", false, 0, 45, 0, -.15f }, { "r_dodgem", false, 1, 60, 0, -.1f }, { "r_ghost", false, 2, 40, 0, 0 },
                { "r_flume", false, 3, 0, 0, -.1f }, { "r_little", false, 4, 40, 0, 0 }, { "r_flyer", true, 0, 72, 0, 0 },
                { "r_wheel", true, 1, 48, 1.2f, -.2f }, { "r_horse", true, 2, 50, 0, 0 }, { "r_chute", true, 3, 27, .3f, -.5f },
                { "r_chair", true, 4, 60, 0, -.1f } };
            auto see = [&](const ShoreRides& me, const ShoreAnswer& a, double t, float hour, const std::string& name) {
                std::vector<NyPart> all;
                NyDetail town;
                buildKings(city, net, town);
                for (const std::vector<NyPart>* from : { &still, &town.parts })
                    for (const NyPart& p : *from)
                        if (!p.empty()) {
                            Vec3 lo(1e9f, 1e9f, 1e9f), hi = lo * -1.0f;
                            p.bounds(lo, hi);
                            const float off =
                                length(Vec3(clampf(a.eye.x, lo.x, hi.x), clampf(a.eye.y, lo.y, hi.y), clampf(a.eye.z, lo.z, hi.z)) - a.eye);
                            if (off < (p.range > 0 ? p.range : 900)) all.push_back(p);
                        }
                {
                    NyPart g;
                    nymesh::facing(g.of(NySkin::Asphalt), Vec3(0, 1, 0), Vec3(1900, -.01f, -900), Vec3(2300, -.01f, -900), Vec3(2300, -.01f, -560),
                        Vec3(1900, -.01f, -560), Vec3(.8f, .8f, .7f));
                    all.push_back(std::move(g));
                }
                mover->show(me.scene());
                mover->update(t, hour, a.eye);
                oldPark->update(t, hour, a.eye);
                nyAppendMover(all, *mover);
                nyAppendMover(all, *oldPark);
                picture(all, d.lamps, a.eye, a.target, a.fov, hour, ("build_ny/shore/p_" + name + ".bmp").c_str());
            };
            for (const auto& s : sit)
                if (argc < 3 || !std::strcmp(argv[2], s.name)) {
                    ShoreRides me;
                    ShoreFeed f;
                    f.t = 20000;
                    f.dt = 1 / 30.0f;
                    f.cash = 9999;
                    f.feet = s.old ? oldRideInfo((OldRide)s.ride).gate : rideInfo((Ride)s.ride).gate;
                    float going = 0;
                    ShoreAnswer a;
                    for (int i = 0; i < 30 * 500; ++i) {
                        f.t += f.dt;
                        f.use = !me.busy();
                        f.gas = 1;
                        f.steer = .4f * std::sin((float)i * .02f);
                        if (me.busy() && f.turn == 0 && going == 0) {
                            f.turn = s.yaw;
                            f.nod = s.pitch;
                        } else f.turn = f.nod = 0;
                        a = me.update(f);
                        if (!a.holds) continue;
                        going += f.dt;
                        const bool flume = !s.old && s.ride == 3;
                        if (flume ? channel().when(f.t, me.seatOn(Ride::Flume) / 4, kLogs) > flumeMarks().drop + 2 : going > s.after) break;
                    }
                    see(me, a, f.t, 14, s.name);
                }
            static const char* const at[kStalls] = { "r_rings", "r_gallery", "r_pistols", "r_striker", "r_bottles", "r_hoops" };
            static const float turn[kStalls] = { .1f, 0, 0, 0, 0, 0 }, nod[kStalls] = { -.25f, .08f, .12f, .15f, -.08f, .2f };
            for (int i = 0; i < kStalls; ++i)
                if (argc < 3 || !std::strcmp(argv[2], at[i])) {
                    ShoreRides me;
                    ShoreFeed f;
                    f.t = 20000;
                    f.dt = 1 / 60.0f;
                    f.cash = 9999;
                    f.use = true;
                    f.feet = stallPoint((Stall)i, Vec3(0, 0, .8f));
                    ShoreAnswer a = me.update(f);
                    f.use = false;
                    f.turn = turn[i];
                    f.nod = nod[i];
                    const int until = i == 2 ? 290 : i == 3 ? 40 : 75;
                    for (int n = 0; n < until; ++n) {
                        f.t += f.dt;
                        f.fire = i == 2 || i == 3 || n < 45;
                        a = me.update(f);
                        f.turn = f.nod = 0;
                    }
                    see(me, a, f.t, 14, at[i]);
                }
            return 0;
        }
        for (const Shot& s : kShots)
            if (argc < 3 || !std::strcmp(argv[2], s.name))
                shoot(s.eye, s.to, s.fov, s.hour, s.t, (std::string("build_ny/shore/p_") + s.name + ".bmp").c_str());
        return 0;
    }

    if (argc > 1) return 0;
    // ---- geometry
    const NyFaults f = nyCheck(d);
    NyDetail again;
    buildNyShore(city, net, again);
    size_t always = 0;
    for (const NyPart& p : d.parts)
        if (p.range <= 0) always += p.tris();
    std::printf("shore: %zu triangles (%zu always), %zu parts, %zu boxes, %zu lamps, %zu places, %zu rooms, built in %.0f ms\n", f.tris, always,
        d.parts.size(), d.solids.size(), d.lamps.size(), d.places.size(), d.rooms.size(), buildMs);
    int shown = 0;
    Vec3 last;
    for (const NyPart& p : d.parts)
        for (int s = 0; s <= (int)NySkin::Count; ++s) {
            const SimpleMeshData& m = s < (int)NySkin::Count ? p.skin[s] : p.glow;
            for (size_t i = 0; i + 2 < m.idx.size(); i += 3) {
                const SimpleVertex &a = m.verts[m.idx[i]], &b = m.verts[m.idx[i + 1]], &c = m.verts[m.idx[i + 2]];
                const float top = std::max(a.col.x, std::max(a.col.y, a.col.z)), area = length(cross(b.pos - a.pos, c.pos - a.pos));
                if ((area < 1e-7f || top > 1.01f || top < .004f || dot(cross(b.pos - a.pos, c.pos - a.pos), a.nrm) < 0) &&
                    std::fabs(a.pos.x - last.x) + std::fabs(a.pos.z - last.z) > 3 && (last = a.pos, shown++ < 30))
                    std::printf("  %s at %.2f %.2f %.2f, skin %d, tint %.2f\n",
                        area < 1e-7f                 ? "sliver"
                        : top > 1.01f || top < .004f ? "tint"
                                                     : "twisted",
                        a.pos.x, a.pos.y, a.pos.z, s, top);
            }
        }
    check(f.all() == 0 && f.sliver == 0, "geometry is sound, no slivers");
    check(flicker(d, 70) == 0, "no two sheets fight for one plane");
    check(print(d) == print(again), "the same twice running");
    int modelFaults = 0;
    {
        std::vector<NyPart> q;
        for (const NyModel& m : mover->models) q.push_back(m.part);
        const NyFaults g = nyCheck(q);
        modelFaults = g.all();
        for (size_t i = 0; i < mover->models.size(); ++i) {
            std::vector<NyPart> one{ mover->models[i].part };
            if (nyCheck(one, false).all()) std::printf("  model %zu: %zu triangles\n", i, one[0].tris());
        }
        std::printf("  models: %zu, %zu triangles; nan %d tint %d twisted %d wide %d sliver %d\n", q.size(), g.tris, g.nan, g.tint, g.twisted, g.wide,
            g.sliver);
    }
    check(modelFaults == 0, "the models are sound");
    int thin = 0, out = 0;
    for (const NewYork::Solid& s : d.solids) {
        if (std::min({ s.half.x, s.half.y, s.half.z }) < .029f && thin++ < 5)
            std::printf("  thin box at %.1f %.1f %.1f: %.3f %.3f %.3f\n", s.center.x, s.center.y, s.center.z, s.half.x, s.half.y, s.half.z);
    }
    check(thin == 0, "no box thinner than a hand");
    for (const NewYork::Solid& s : d.solids)
        if ((s.center.x < kX1 + 2) && (s.center.x - s.half.x < kX0 - .6f || s.center.z + s.half.z > -588 || s.center.z - s.half.z < -975)) {
            if (out++ < 5) std::printf("  box outside at %.1f %.1f %.1f\n", s.center.x, s.center.y, s.center.z);
        }
    check(out == 0, "nothing stands west of the old boardwalk's end, nor on anybody's street");

    // ---- neighbours
    NyDetail others;
    buildNyParts(city, net, others, NyWithoutShore);
    std::vector<NewYork::Solid> close;
    city.solidsNear(Vec3(2946, 0, -750), 330, close);
    const size_t cityOwn = close.size();
    for (const NewYork::Solid& s : others.solids)
        if (s.center.x + s.half.x > kX0 - 5 && s.center.z < -560) close.push_back(s);
    int clash = 0;
    for (const NewYork::Solid& a : d.solids)
        for (size_t i = 0; i < close.size(); ++i)
            if (close[i].center.y + close[i].half.y > .05f && overlaps(a, close[i], .02f) && clash++ < 8)
                std::printf("  our box at %.1f %.1f %.1f in %s at %.1f %.1f %.1f (%.1f %.1f %.1f)\n", a.center.x, a.center.y, a.center.z,
                    i < cityOwn ? "the city's" : "another part's", close[i].center.x, close[i].center.y, close[i].center.z, close[i].half.x,
                    close[i].half.y, close[i].half.z);
    check(clash == 0, "clear of the city's boxes, of Kings and of every other part");
    int far_ = 0;    // the wiring step in NyHarbourFar.cpp
    for (const NyPart& p : others.parts)
        for (const SimpleMeshData& m : p.skin)
            for (const SimpleVertex& v : m.verts) far_ += v.pos.x > kX0 + 14 && v.pos.x < kX1 && v.pos.z < -594 && v.pos.z > -800 && v.pos.y > .5f;
    std::printf("  corners of others' far houses inside the park: %d%s\n", far_,
        far_ ? "  (NyHarbourFar.cpp: the three rows behind Kings must start at -560)" : "");

    // ---- lamps
    int buried = 0;
    for (const CityLamp& l : d.lamps)
        for (const NewYork::Solid& s : d.solids)
            if (std::max(s.half.x, s.half.z) > .1f && std::fabs(l.pos.x - s.center.x) < s.half.x && std::fabs(l.pos.y - s.center.y) < s.half.y &&
                std::fabs(l.pos.z - s.center.z) < s.half.z && buried++ < 8)
                std::printf("  lamp in a box at %.1f %.1f %.1f\n", l.pos.x, l.pos.y, l.pos.z);
    check(buried == 0, "no lamp inside a box");
    int dark = 0;
    for (const NyRoom& r : d.rooms) {
        bool lit = false;
        for (const CityLamp& l : d.lamps)
            lit = lit ||
                  (l.pos.x > r.lo.x - .4f && l.pos.x < r.hi.x + .4f && l.pos.y < r.hi.y + .6f && l.pos.z > r.lo.z - .4f && l.pos.z < r.hi.z + .4f);
        if (!lit) {
            ++dark;
            std::printf("  no lamp in %s\n", r.name);
        }
    }
    check(dark == 0, "a lamp in every room");

    // ---- on foot, from where the old boardwalk ends
    {
        NyDetail w;
        w.solids = d.solids;
        for (const NewYork::Solid& s : others.solids)
            if (s.center.x + s.half.x > kX0 - 30 && s.center.z < -560) w.solids.push_back(s);
        NyWalker walk(city, w, Vec3(kX0 - 12, -3, -935), Vec3(kX1 + 4, 0, -592));
        walk.landX = 1e9f;
        const int cells = walk.flood(Vec3(kX0 - 6, 1.2f, -811));
        std::printf("  walked %d cells\n", cells);
        int lost = 0;
        size_t named = 0;
        auto to = [&](const Vec3& p, float loose, const char* what) {
            if (!walk.reached(p, loose) && lost++ < 24) std::printf("  cannot reach %s at %.1f %.2f %.1f\n", what, p.x, p.y, p.z);
        };
        for (const NyPlace& p : d.places) to(p.pos, .9f, p.name);
        for (int r = 0; r < kRides; ++r) {
            to(rideInfo((Ride)r).gate, 1.2f, rideInfo((Ride)r).name);
            to(rideInfo((Ride)r).off, 1.2f, "a way off");
        }
        for (const ShoreSpot& s : shoreSpots())
            if (s.pos.y >= 0 && s.does != ShoreDoes::Sell && s.does != ShoreDoes::Serve) to(s.pos, .75f, shoreDoesName(s.does));
        for (const ShoreLane& l : shoreLanes())
            for (size_t i = 0; i + 1 < l.at.size(); ++i)
                for (float t = 0; t < 1; t += .04f) to(lerp(l.at[i], l.at[i + 1], t), .3f, "a lane's middle");
        to(Vec3(2946, 0, -620 + 6), 2.0f, "the ground behind Surf Row");
        to(Vec3(2990, 0, -880), .7f, "the sand");
        to(Vec3(2816.5f, 0, -680), 1.0f, "the last room of Topsy Hall");
        for (const Vec3& p : shoreGlasses()) {
            to(p, .5f, "a telescope");
            to(p, .3f, "a telescope");
            named += std::any_of(d.places.begin(), d.places.end(), [&](const NyPlace& q) { return length(q.pos - p) < .3f; });
        }
        for (const Vec3& p : shoreScales()) to(p, .5f, "the scales");
        if (lost > 24) std::printf("  ... %d in all\n", lost);
        check(named == shoreGlasses().size(), "ShoreRides knows where the telescopes stand");
        check(lost == 0, "every place, ride, spot and lane can be walked to from the old boardwalk");
    }
    {    // The old park next door: its rides are taken from gates of ours.
        NyDetail w;
        for (const NewYork::Solid& s : others.solids)
            if (s.center.x > 1980 && s.center.x < 2360 && s.center.z < -640) w.solids.push_back(s);
        NyWalker walk(city, w, Vec3(1994, -1, -830), Vec3(2330, 0, -676));
        walk.landX = 1e9f;
        walk.flood(Vec3(2180, 0, -700));
        int lost = 0;
        for (int r = 0; r < kOldRides; ++r)
            for (const Vec3& p : { oldRideInfo((OldRide)r).gate, oldRideInfo((OldRide)r).off })
                if (!walk.reached(p, .5f)) {
                    ++lost;
                    std::printf("  cannot reach %s at %.1f %.1f %.1f\n", oldRideInfo((OldRide)r).name, p.x, p.y, p.z);
                }
        check(lost == 0, "the gates of the old rides are reached from the town");
    }
    std::printf("  spots %zu, lanes %zu\n", shoreSpots().size(), shoreLanes().size());

    // ---- cost: the mover, and the pool of 1400 boxes within 95 m
    size_t pool = 0;
    Vec3 worst;
    for (float x = kX0; x <= kX1; x += 12)
        for (float z = -890; z <= -600; z += 12) {
            size_t n = 0;
            for (const NewYork::Solid& s : d.solids) n += lengthXZ(s.center - Vec3(x, 0, z)) - std::max(s.half.x, s.half.z) < 95;
            if (n > pool) {
                pool = n;
                worst = Vec3(x, 0, z);
            }
        }
    std::printf("  boxes within 95 m: at most %zu, at %.0f %.0f\n", pool, worst.x, worst.z);
    check(pool <= 1400, "the pool of boxes holds");
    double mostMs = 0;
    Vec3 at;
    size_t put = 0;
    for (float x = kX0 + 10; x < kX1; x += 40)
        for (float z = -860; z < -620; z += 40) {
            const auto a = Clock::now();
            for (int i = 0; i < 40; ++i) mover->update(4000 + i * .016, 21, Vec3(x, 1.7f, z));
            const double ms = since(a) / 40;
            size_t n = 0;
            for (const NyModel& m : mover->models) n += m.at.size();
            put = std::max(put, n);
            if (ms > mostMs) {
                mostMs = ms;
                at = Vec3(x, 0, z);
            }
        }
    std::printf("  the mover: at most %.3f ms a frame (at %.0f %.0f), %zu things placed\n", mostMs, at.x, at.z, put);
    check(mostMs < .30, "the mover stays under 0.3 ms");
    mover->update(77.7, 14, Vec3(2990, 2, -740));
    std::vector<Mat4> was;
    for (const NyModel& m : mover->models)
        for (const Mat4& q : m.at) was.push_back(q);
    mover->update(500, 3, Vec3(2800, 2, -740));
    mover->update(77.7, 14, Vec3(2990, 2, -740));
    size_t i = 0;
    bool same = true;
    for (const NyModel& m : mover->models)
        for (const Mat4& q : m.at) {
            same = same && i < was.size() && !std::memcmp(&q, &was[i], sizeof(Mat4));
            ++i;
        }
    check(same && i == was.size(), "the same time gives the same picture");
    size_t draws = 0;
    for (const NyPart& p : d.parts) {
        Vec3 lo(1e9f, 1e9f, 1e9f), hi = lo * -1.0f;
        p.bounds(lo, hi);
        const Vec3 e(2990, 2, -720);
        if (p.range <= 0 || length(Vec3(clampf(e.x, lo.x, hi.x), clampf(e.y, lo.y, hi.y), clampf(e.z, lo.z, hi.z)) - e) < p.range) draws += p.tris();
    }
    std::printf("  triangles in range from the midway: %zu\n", draws);
    std::printf(failed ? "%d FAILED\n" : "all passed\n", failed);
    return failed;
}
