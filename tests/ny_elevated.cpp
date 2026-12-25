// The elevated railway over Third Avenue: its steel, its stairs and its trains.
//   bash build_ny/part.sh ny_elevated src/world/NyElevated.cpp src/world/NyElevatedStation.cpp src/world/NyElevatedTrain.cpp
// With an argument it also writes the pictures: build_ny/ny_elevated.exe look
#include "ny_view.h"
#include "../src/world/NyElevated.h"
#include "../src/world/Roads.h"
#include <cstdio>
#include <cstring>
#include <string>
using namespace pm;

namespace {
int failed = 0;
void check(bool ok, const char* what) { std::printf("  %s  %s\n", ok ? "ok  " : "FAIL", what); failed += !ok; }

// Every road in the plane: is the point within `margin` of a carriageway?
struct Roads {
    const RoadNet& net;
    bool on(float x, float z, float margin) const {
        for (int i = 0; i < net.linkCount(); ++i) {
            const RoadLink& L = net.link(i);
            if (L.fast()) continue;
            const Vec3 a = net.node(L.a).pos, d(x - a.x, 0, z - a.z);
            const float s = dot(d, L.dir), side = dot(d, L.right);
            if (s > -L.halfWidth() - margin && s < L.length + L.halfWidth() + margin && std::fabs(side) < L.halfWidth() + margin) return true;
        }
        return false;
    }
    bool boxOn(const Vec3& c, const Vec3& h) const {
        for (float x : { -h.x, 0.0f, h.x }) for (float z : { -h.z, 0.0f, h.z }) if (on(c.x + x, c.z + z, 0.0f)) return true;
        return false;
    }
};

NyPart moved(const NyPart& p, const Mat4& m) {
    NyPart q = p;
    const Vec3 o = transformPoint(m, Vec3());
    auto go = [&](SimpleMeshData& d) { for (SimpleVertex& v : d.verts) { v.pos = transformPoint(m, v.pos); v.nrm = transformPoint(m, v.nrm) - o; } };
    for (SimpleMeshData& d : q.skin) go(d);
    go(q.glow);
    return q;
}
}

int main(int argc, char**) {
    static RoadNet net;
    static NewYork city;
    NewYork::layRoads(net);
    city.build(net);
    NyDetail d, again;
    buildNyElevated(city, net, d);
    buildNyElevated(city, net, again);

    // ---- the steel ------------------------------------------------------------
    const NyFaults faults = nyCheck(d);
    check(faults.all() == 0 && faults.sliver == 0, "geometry is sound");
    bool same = d.parts.size() == again.parts.size() && d.solids.size() == again.solids.size() && d.lamps.size() == again.lamps.size();
    for (size_t i = 0; same && i < d.parts.size(); ++i)
        for (int s = 0; same && s < (int)NySkin::Count; ++s) {
            const auto &a = d.parts[i].skin[s].verts, &b = again.parts[i].skin[s].verts;
            same = a.size() == b.size();
            for (size_t v = 0; same && v < a.size(); ++v) same = std::memcmp(&a[v].pos, &b[v].pos, sizeof(Vec3)) == 0;
        }
    check(same, "the same twice running");
    size_t always = 0, most = 0, crowded = 0;
    float mostZ = 0, crowdedZ = 0;
    for (const NyPart& p : d.parts) if (p.range <= 0) always += p.tris();
    for (float z = nyel::kZ0; z < nyel::kZ1; z += 10.0f) {
        size_t n = always, boxes = 0;
        for (const NyPart& p : d.parts) {
            Vec3 lo(1e9f, 1e9f, 1e9f), hi(-1e9f, -1e9f, -1e9f);
            p.bounds(lo, hi);
            const float away = std::max(std::max(lo.z - z, z - hi.z), 0.0f);
            if (p.range > 0 && away < p.range) n += p.tris();
        }
        for (const NewYork::Solid& s : d.solids) if (std::max(std::fabs(s.center.z - z) - s.half.z, 0.0f) < 95.0f) ++boxes;
        if (n > most) { most = n; mostZ = z; }
        if (boxes > crowded) { crowded = boxes; crowdedZ = z; }
    }
    std::printf("%zu triangles; %zu always drawn; at most %zu more near one place (z %.0f); %zu solids, at most %zu near the player (z %.0f); %zu lamps\n",
                faults.tris, always, most - always, mostZ, d.solids.size(), crowded, crowdedZ, d.lamps.size());
    check(faults.tris < 600000 && always < 40000 && most - always <= 60000, "within the triangle budget");
    check(crowded < 420, "within the solid budget");

    // ---- where it stands --------------------------------------------------------
    const Roads roads{ net };
    int low = 0, onRoad = 0, inDeck = 0, thin = 0, columns = 0, inHouse = 0, narrow = 0, hits = 0;
    for (const NyPart& p : d.parts) {
        auto scan = [&](const SimpleMeshData& m) {
            for (const SimpleVertex& v : m.verts) {
                if (v.pos.y < 5.5f && roads.on(v.pos.x, v.pos.z, 0.0f)) ++low;
                if (city.decks().ceiling(v.pos.x, v.pos.z, -5.0f) < 1e8f) ++inDeck;
                if (std::fabs(v.pos.x - nyel::kX) > 10.1f) ++inHouse;
            }
        };
        for (const SimpleMeshData& m : p.skin) scan(m);
        scan(p.glow);
    }
    for (const NewYork::Solid& s : d.solids) {
        if (s.center.y - s.half.y < 5.5f && roads.boxOn(s.center, s.half)) ++onRoad;
        if (std::min(std::min(s.half.x, s.half.y), s.half.z) < 0.029f) ++thin;
        const bool foot = s.center.y - s.half.y < 0.05f;
        if (foot && s.half.y > 2.5f) ++columns;
        // From the building line in, two metres of pavement stay open.
        if (s.center.y - s.half.y < 2.2f && std::fabs(s.center.x - nyel::kX) + s.half.x > ny::kAvenueHalf - 2.0f) ++narrow;
        if (s.center.y - s.half.y < 2.0f)
            for (const NyBlock& b : city.blocks()) {
                auto touch = [&](const Vec3& q, float rx, float rz) { return std::fabs(q.x - s.center.x) < s.half.x + rx && std::fabs(q.z - s.center.z) < s.half.z + rz; };
                for (const CityLamp& l : b.lamps) hits += touch(l.pos, 0.12f, 0.12f);
                for (const NyTree& t : b.trees) hits += touch(t.pos, 0.17f, 0.17f);
                for (const CityFixture& f : b.fixtures) {
                    const bool cart = f.kind == FixtureKind::Cart, stand = f.kind == FixtureKind::Newsstand;
                    hits += f.kind != FixtureKind::Grate && touch(f.base, cart ? 0.62f : stand ? 0.85f : 0.24f, cart ? 1.2f : stand ? 1.57f : 0.24f);
                }
            }
    }
    std::printf("%d columns and posts\n", columns);
    check(low == 0, "nothing hangs lower than 5.5 m over a roadway");
    check(onRoad == 0 && columns > 150, "no column or stair on any roadway");
    check(inDeck == 0, "clear of the expressway and its ramps");
    check(inHouse == 0 && narrow == 0, "clear of the houses, two metres of pavement open");
    check(hits == 0, "nothing stands in a lamp post, a tree, a hydrant, a cart or a news stand");
    check(thin == 0, "no solid too thin to stop anything");

    // ---- the stairs: walk up each from the pavement ------------------------------
    // A foot goes along the middle of the stair; under it must always be a box no
    // more than a riser above the one before, and room for a head.
    auto floorAt = [&](float x, float z, float y) {
        float best = y < 0.5f ? 0.0f : -1.0f;
        for (const NewYork::Solid& s : d.solids) {
            const float top = s.center.y + s.half.y;
            if (std::fabs(x - s.center.x) <= s.half.x + 1e-3f && std::fabs(z - s.center.z) <= s.half.z + 1e-3f && top <= y + 0.5f) best = std::max(best, top);
        }
        return best;
    };
    auto blocked = [&](float x, float z, float y, float r) {
        for (const NewYork::Solid& s : d.solids)
            if (std::fabs(x - s.center.x) < s.half.x + r && std::fabs(z - s.center.z) < s.half.z + r &&
                s.center.y - s.half.y < y + 1.85f && s.center.y + s.half.y > y + 0.45f) return true;
        return false;
    };
    int climbed = 0;
    float worst = 0.0f;
    for (const nyel::Station& st : nyel::kStation)
        for (float side : { -1.0f, 1.0f }) {
            // The first tread: the lowest box of a step beside this station.
            float foot = 1e9f;
            for (const NewYork::Solid& s : d.solids)
                if ((s.center.x - nyel::kX) * side > 8.0f && s.center.y + s.half.y < 0.21f && std::fabs(s.center.z - st.z) < 60.0f) foot = std::min(foot, s.center.z - s.half.z);
            float mz0 = 1e9f, mz1 = -1e9f;             // the mezzanine's floor
            for (const NewYork::Solid& s : d.solids)
                if (std::fabs(s.center.x - nyel::kX) < 0.1f && s.half.x > 7.0f && std::fabs(s.center.y + s.half.y - 5.8f) < 0.01f && std::fabs(s.center.z - st.z) < 60.0f)
                    { mz0 = s.center.z - s.half.z; mz1 = s.center.z + s.half.z; }
            const float xs = nyel::kX + side * 9.1f, xg = nyel::kX + side * 6.55f, xp = nyel::kX + side * 5.0f;
            const float top = mz1 + 22 * 0.28f + 0.8f;
            const Vec3 way[] = { { xs, 0, foot - 1.0f }, { xs, 0, mz0 + 1.0f }, { xg, 0, mz0 + 1.0f }, { xg, 0, mz1 - 1.0f }, { xs, 0, mz1 - 1.0f }, { xs, 0, top }, { xp, 0, top } };
            if (climbed == 0) {                        // to walk it in the game: person -newyork -walkto ...
                std::printf("-walkto ");
                for (const Vec3& q : way) std::printf("%.2f,%.2f;", q.x, q.z);
                std::printf("\n");
            }
            float y = 0.0f;
            bool ok = foot < 1e8f && mz0 < 1e8f;
            for (int i = 0; ok && i + 1 < (int)(sizeof way / sizeof way[0]); ++i) {
                const int n = (int)std::ceil(lengthXZ(way[i + 1] - way[i]) / 0.02f);
                for (int j = 0; j <= n; ++j) {
                    const Vec3 q = lerp(way[i], way[i + 1], (float)j / (float)n);
                    const float f = floorAt(q.x, q.z, y);
                    worst = std::max(worst, std::fabs(f - y));
                    if (std::fabs(f - y) > 0.2f || blocked(q.x, q.z, f, 0.3f)) {
                        std::printf("street %d side %.0f: stuck at x %.2f z %.2f, floor %.2f after %.2f\n", st.street, side, q.x, q.z, f, y);
                        ok = false; break;
                    }
                    y = f;
                }
            }
            climbed += ok && std::fabs(y - nyel::kFloorY) < 0.01f;
        }
    std::printf("%d ways up walked, highest rise %.3f m\n", climbed, worst);
    check(climbed == 2 * nyel::kStations, "every stair climbs from the pavement to its platform");

    // ---- the trains ----------------------------------------------------------------
    using namespace nyel;
    const double T = cycle(), dt = 1.0 / 60.0;
    std::printf("a round takes %.1f s, a train every %.1f s\n", T, T / kTrains);
    int jumps = 0, offTrack = 0, overlap = 0, badStop = 0, offPlatform = 0, stops = 0, inStation = 0, doorsMoving = 0;
    double nearest = 1e9, fastest = 0, hardest = 0;
    static Car last[kTrains][kCars];
    static bool visited[kTrains][kStations][2];
    double stood[kTrains] = {};
    const int steps = (int)(3.0 * T / dt);
    for (int n = 0; n <= steps; ++n) {
        const double t = n * dt;
        Car now[kTrains][kCars];
        for (int a = 0; a < kTrains; ++a)
            for (int i = 0; i < kCars; ++i) {
                const Car c = now[a][i] = car(t, a, i);
                const float off = std::fabs(c.pos.x - kX);
                const bool points = [&] { for (const auto& q : kCrossover) if (c.pos.z > q[0] - 6.0f && c.pos.z < q[1] + 6.0f) return true; return false; }();
                if (off > kTrack + 0.01f || (!points && off < kTrack - 0.01f) || std::fabs(c.pos.y - kRailY) > 1e-4f) ++offTrack;
                if (c.pos.z - kCarHalf < kZ0 + 3.8f || c.pos.z + kCarHalf > kZ1 - 3.6f) ++offTrack;
                fastest = std::max(fastest, (double)c.speed);
                if (n) {
                    const Car& p = last[a][i];
                    // It moves by its own speed, no more, and turns as slowly.
                    const Vec3 want = (p.dir * p.speed + c.dir * c.speed) * (float)(0.5 * dt);
                    if (length(c.pos - p.pos - want) > 0.004f || std::fabs(wrapPi(c.yaw - p.yaw)) > 0.01f) ++jumps;
                    hardest = std::max(hardest, std::fabs((double)c.speed - p.speed) / dt);
                }
            }
        for (int a = 0; a < kTrains; ++a) {
            const Car &c = now[a][0], &e = now[a][kCars - 1];
            if (n && c.door > 0 && c.speed > 1e-4f) ++doorsMoving;
            if (c.speed < 1e-4f) stood[a] += dt;
            else {
                if (n && last[a][0].speed < 1e-4f && stood[a] > 1.0 && t > 60.0) { ++stops; if (stood[a] < 19.9) ++badStop; }
                stood[a] = 0;
            }
            if (c.station >= 0) {
                const float z = kStation[c.station].z;
                const float d0 = c.pos.z - kDoorZ[2] - kDoorHalf, d1 = e.pos.z + kDoorZ[2] + kDoorHalf;
                if (c.speed > 1e-3f || d0 < z - kPlatformHalf || d1 > z + kPlatformHalf) ++offPlatform;
                if (c.side != (c.pos.x > kX ? 1 : -1) || std::fabs(std::fabs(c.pos.x - kX) - kTrack) > 1e-3f) ++offPlatform;
                visited[a][c.station][c.side > 0] = true;
                ++inStation;
            }
            for (int b = a + 1; b < kTrains; ++b)
                for (int i = 0; i < kCars; ++i) for (int j = 0; j < kCars; ++j) {
                    // Two cars side by side on their own tracks pass with room; on
                    // anything nearer than that they must be a long way apart.
                    const Vec3 q = now[a][i].pos - now[b][j].pos;
                    if (std::fabs(q.x) > 2.0f * kCarWide + 0.3f) continue;
                    const double gap = std::fabs(q.z) - 2.0 * kCarHalf;
                    nearest = std::min(nearest, gap);
                    if (gap < 0) ++overlap;
                }
            for (int i = 0; i + 1 < kCars; ++i) {
                const float gap = length(now[a][i + 1].pos - now[a][i].pos) - 2.0f * kCarHalf;
                if (gap < 0.4f || gap > 0.9f) ++overlap;
            }
        }
        std::memcpy(last, now, sizeof now);
    }
    int missed = 0;
    for (int a = 0; a < kTrains; ++a) for (int s = 1; s + 1 < kStations; ++s) missed += !visited[a][s][0] + !visited[a][s][1];
    std::printf("%d steps: %d stops, fastest %.2f m/s, hardest %.2f m/s2, nearest two trains on one track %.1f m\n", steps, stops, fastest, hardest, nearest);
    check(jumps == 0, "no train jumps in three rounds of 1/60 s steps");
    check(offTrack == 0, "every car stays on the track");
    check(overlap == 0 && nearest > 80.0, "no two trains come near each other");
    check(offPlatform == 0 && inStation > 0, "trains stop with every door at the platform");
    check(badStop == 0 && missed == 0 && doorsMoving == 0, "twenty seconds at each station, both ways, doors shut when moving");
    check(fastest < 14.2 && hardest < 1.35, "speed and pull are a real train's");
    const Car far0 = car(1.0e6 * T + 100.0, 2, 3), near0 = car(100.0, 2, 3);
    check(length(far0.pos - near0.pos) < 0.02f && car(-50.0, 1, 0).pos.z > kZ0, "any time will do, days on or before the start");

    // ---- the mover ------------------------------------------------------------------
    std::unique_ptr<NyMover> trains = makeNyElevated();
    std::vector<NyPart> carParts;
    for (const NyModel& m : trains->models) carParts.push_back(m.part);
    const NyFaults carFaults = nyCheck(carParts);
    check(carFaults.all() == 0 && carFaults.sliver == 0, "the cars' geometry is sound");
    size_t costly = 0, draws = 0;
    int wrong = 0;
    for (double t = 0; t < T; t += 3.7) {
        const Vec3 eye(kX - 9.5f, 1.7f, kZ0 + (float)(std::fmod(t * 5.3, (double)(kZ1 - kZ0))));
        trains->update(t, 12.0f, eye);
        size_t n = 0, calls = 0, bodies = 0;
        for (size_t i = 0; i < trains->models.size(); ++i) {
            n += trains->models[i].part.tris() * trains->models[i].at.size();
            calls += trains->models[i].at.size();
            if (i < 8) bodies += trains->models[i].at.size();
        }
        costly = std::max(costly, n); draws = std::max(draws, calls);
        if (bodies != (size_t)(kTrains * kCars) || trains->models[14].at.size() != (size_t)kTrains || trains->models[15].at.size() != (size_t)kTrains) ++wrong;
    }
    std::printf("a near car %zu triangles, a far one %zu; all trains at most %zu, %zu transforms\n",
                trains->models[0].part.tris(), trains->models[2].part.tris(), costly, draws);
    check(wrong == 0 && costly < 60000, "every car drawn once, a light at each end, within budget");

    // ---- pictures ---------------------------------------------------------------------
    if (argc > 1) {
        auto shot = [&](const char* name, double t, const Vec3& eye, const Vec3& to, float fov) {
            trains->update(t, 12.0f, eye);
            std::vector<NyPart> all;
            for (const NyPart& p : d.parts) {
                Vec3 lo(1e9f, 1e9f, 1e9f), hi(-1e9f, -1e9f, -1e9f);
                p.bounds(lo, hi);
                const Vec3 near1(clampf(eye.x, lo.x, hi.x), clampf(eye.y, lo.y, hi.y), clampf(eye.z, lo.z, hi.z));
                if (p.range <= 0 || length(near1 - eye) < p.range) all.push_back(p);
            }
            for (const NyModel& m : trains->models) for (const Mat4& a : m.at) if (length(transformPoint(a, Vec3()) - eye) < 500.0f) all.push_back(moved(m.part, a));
            NyPart ground;                    // roads and pavements, to see what stands on what
            for (int k = 0; k < 15; ++k) {
                const float z = ny::streetZ(k), h = ny::wideStreet(k) ? 7.0f : 4.6f, z1 = ny::streetZ(k + 1) - (ny::wideStreet(k + 1) ? 7.0f : 4.6f);
                nymesh::box(ground.of(NySkin::Asphalt), Vec3(kX, -0.1f, z), Vec3(60, 0.1f, h), Vec3(1, 1, 1));
                nymesh::box(ground.of(NySkin::Asphalt), Vec3(kX, -0.1f, 0.5f * (z + h + z1)), Vec3(7.2f, 0.1f, 0.5f * (z1 - z - h)), Vec3(1, 1, 1));
                for (float s : { -1.0f, 1.0f }) nymesh::box(ground.of(NySkin::Pavement), Vec3(kX + s * 33.6f, -0.1f, 0.5f * (z + h + z1)), Vec3(26.4f, 0.1f, 0.5f * (z1 - z - h)), Vec3(.42f, .41f, .39f));
            }
            all.push_back(ground);
            nyPicture(all, eye, to, fov, (std::string("build_ny/ny_elevated_") + name + ".bmp").c_str());
        };
        // A time when a train stands at the platform of the fourth station, east side.
        double stand = 0;
        for (double t = 0; t < T; t += 0.25) { const Car c = car(t, 0, 3); if (c.station == 3 && c.side > 0 && c.door > 0.99f) { stand = t; break; } }
        double turn = 0;
        for (double t = 0; t < T; t += 0.25) { const Car c = car(t, 0, 3); if (c.dir.z < 0 && c.pos.z < 14.0f && c.pos.z > -10.0f) { turn = t; break; } }
        const float z = kStation[3].z;
        shot("street", stand, Vec3(kX - 9.6f, 1.7f, z - 78.0f), Vec3(kX + 1.0f, 6.0f, z - 30.0f), 70);
        shot("under", stand, Vec3(kX - 2.0f, 1.7f, z - 125.0f), Vec3(kX, 6.6f, z - 95.0f), 75);
        shot("platform", stand, Vec3(kX + 6.2f, kFloorY + 1.7f, z - 24.0f), Vec3(kX + 3.6f, kFloorY + 1.4f, z + 8.0f), 72);
        shot("above", stand, Vec3(kX + 48.0f, 38.0f, z - 55.0f), Vec3(kX, 8.0f, z + 8.0f), 60);
        shot("stair", stand, Vec3(kX + 11.2f, 1.7f, z + 5.5f), Vec3(kX + 8.6f, 3.6f, z + 18.0f), 75);
        shot("stairs_across", stand, Vec3(kX + 27.0f, 5.0f, z + 14.0f), Vec3(kX, 7.0f, z + 24.0f), 70);
        shot("mezzanine", stand, Vec3(kX + 6.5f, 5.8f + 1.65f, z + 21.2f), Vec3(kX - 1.0f, 6.7f, z + 28.0f), 80);
        shot("train", stand, Vec3(kX + 14.0f, 13.0f, z + 66.0f), Vec3(kX + 2.1f, 10.6f, z + 43.0f), 50);
        shot("car", stand, Vec3(kX + 5.3f, kFloorY + 1.6f, z - 7.0f), Vec3(kX + 1.8f, kFloorY + 1.0f, z - 2.6f), 75);
        shot("crossover", turn, Vec3(kX - 13.0f, 21.0f, -48.0f), Vec3(kX, 9.0f, 10.0f), 60);
        shot("terminal", 5.0, Vec3(kX - 22.0f, 19.0f, kZ0 - 14.0f), Vec3(kX, 9.0f, kZ0 + 30.0f), 60);
        shot("front", stand, Vec3(kX + 3.4f, 11.6f, z + 53.5f), Vec3(kX + 1.4f, 10.2f, z + 46.0f), 65);
        shot("points", stand + 60.0, Vec3(kX - 5.5f, 12.5f, -14.0f), Vec3(kX + 0.5f, 9.0f, 4.0f), 70);
        shot("column", stand, Vec3(kX + 10.4f, 1.7f, z - 38.0f), Vec3(kX + 7.0f, 4.8f, z - 32.5f), 80);
        shot("stair_west", stand, Vec3(kX - 9.2f, 1.7f, z + 7.6f), Vec3(kX - 9.0f, 3.2f, z + 14.0f), 75);
        shot("up", stand, Vec3(kX + 9.1f, 5.8f + 1.65f, z + 29.4f), Vec3(kX + 8.7f, 9.6f, z + 36.0f), 80);
        std::printf("pictures written\n");
    }
    std::printf("%d failed\n", failed);
    return failed != 0;
}
