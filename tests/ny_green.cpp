// The grown ground of Hamilton Green, without a graphics card: that its soil closes
// every edge of the paving and leaves the paving itself clean, that grass is where a
// lawn is and not under a hedge or on a path, and that no hedge stands on one.
#include "../src/world/NyGreen.h"
#include "../src/world/NyLandmarksB.h"
#include "../src/world/NyPark.h"
#include "../src/world/Roads.h"
#include <cstdio>
using namespace pm;

namespace {
int failed = 0;
void check(bool ok, const char* what, const char* more = "") { std::printf("  %s  %s %s\n", ok ? "ok  " : "FAIL", what, more); failed += !ok; }

// Points along the edge of a paved piece, with the way out of it.
struct Edge { Vec3 p, out; };
std::vector<Edge> edgesOf(const NyGreenPlan::Paved& q) {
    std::vector<Edge> e;
    auto line = [&](const Vec3& a, const Vec3& b, const Vec3& out) {
        const int n = std::max(1, (int)(lengthXZ(b - a) / 0.31f));
        for (int i = 0; i < n; ++i) e.push_back({ a + (b - a) * (((float)i + 0.5f) / (float)n), out });
    };
    if (q.kind == NyGreenPlan::Rect) {
        const Vec3 a = q.p[0], b = q.p[1];
        line(a, Vec3(b.x, 0, a.z), Vec3(0, 0, -1)); line(Vec3(a.x, 0, b.z), b, Vec3(0, 0, 1));
        line(a, Vec3(a.x, 0, b.z), Vec3(-1, 0, 0)); line(Vec3(b.x, 0, a.z), b, Vec3(1, 0, 0));
    } else if (q.kind == NyGreenPlan::Disc) {
        for (int i = 0; i < 180; ++i) { const Vec3 d(std::sin(TWO_PI * i / 180.0f), 0, std::cos(TWO_PI * i / 180.0f)); e.push_back({ q.p[0] + d * q.r, d }); }
    } else if (q.kind == NyGreenPlan::Walk) {
        for (size_t i = 0; i + 1 < q.p.size(); ++i) {
            const Vec3 n = normalizeSafe(cross(Vec3(0, 1, 0), q.p[i + 1] - q.p[i]), Vec3(1, 0, 0));
            for (float s : { -1.0f, 1.0f }) line(q.p[i] + n * (s * q.r), q.p[i + 1] + n * (s * q.r), n * s);
        }
    }
    return e;
}
}

int main() {
    static RoadNet net;
    static NewYork city;
    NewYork::layRoads(net);
    city.build(net);
    static NyDetail d;
    buildNyPark(city, net, d);
    city.addSolids(d.solids);
    char more[160];

    check(d.greens.size() == 1, "one park tells how it is laid out");
    if (d.greens.empty()) return 1;
    const NyGreenPlan& plan = d.greens[0];
    auto flat = [&](bool drawn) {
        int n = 0;
        for (const NyBlock& b : city.blocks()) for (const NyBox& x : b.boxes)
            n += b.zone == NyZone::Park && x.skin == NySkin::Grass && x.drawn == drawn && x.half.x > 50.0f;
        return n;
    };
    const int before = flat(true);
    city.hideLawn(plan.lawn);
    check(before == 1 && flat(true) == 0 && flat(false) == 1, "the flat lawn is found and gives way");

    static CityTerrain ground, again;
    NyGreen::lay(city, plan, ground); ground.bake();
    NyGreen::lay(city, plan, again);  again.bake();

    // ---- the edge. 0.07 is where the shader stops cutting whatever its noise says,
    // and -0.13 where it has always cut: terHold in terrain.hlsl.
    int points = 0, gaps = 0, dirty = 0, grassy = 0;
    float least = 9.0f, most = -9.0f;
    auto onLawn = [&](const Vec3& p, float in) { return p.x > plan.lawn.x0 + in && p.x < plan.lawn.x1 - in && p.z > plan.lawn.z0 + in && p.z < plan.lawn.z1 - in; };
    for (const NyGreenPlan::Paved& q : plan.paved)
        for (const Edge& e : edgesOf(q)) {
            const Vec3 out = e.p + e.out * 0.01f, in = e.p - e.out * 0.52f;
            if (!onLawn(e.p, 1.0f)) continue;
            const TerrainSample s = ground.sample(out.x, out.z), t = ground.sample(in.x, in.z);
            bool other = false;                              // paved by a neighbour: no edge here
            for (const NyGreenPlan::Paved& o : plan.paved) other = other || (&o != &q && NyGreenPlan::toEdge(o, out) < 0.45f);
            if (other || NyGreenPlan::toEdge(q, out) < 0.0f || NyGreenPlan::toEdge(q, in) > -0.45f) continue;       // the inside of a bend, or too narrow to have a middle
            ++points;
            least = std::min(least, s.path); most = std::max(most, t.path);
            if (s.path < 0.07f && gaps < 5) std::printf("        gap at %.2f %.2f: %.3f, kind %d\n", out.x, out.z, s.path, (int)q.kind);
            if (t.path > -0.10f && dirty < 5) std::printf("        dirt at %.2f %.2f: %.3f, kind %d\n", in.x, in.z, t.path, (int)q.kind);
            gaps += s.path < 0.07f; dirty += t.path > -0.10f; grassy += t.turf > 0.06f;         // less is the blur between two points of the mask
        }
    std::snprintf(more, sizeof more, "%d places, least %.3f m over", points, least);
    check(points > 3000 && gaps == 0, "soil reaches over every edge of the paving", more);
    std::snprintf(more, sizeof more, "%d of them dirty, %d with grass", dirty, grassy);
    check(dirty == 0 && grassy == 0, "half a metre in, the paving is clean", more);

    // ---- the lawn
    double turf = 0; int n = 0, differ = 0;
    for (float x = plan.lawn.x0 + 2; x < plan.lawn.x1 - 2; x += 1.7f) for (float z = plan.lawn.z0 + 2; z < plan.lawn.z1 - 2; z += 1.7f) {
        const TerrainSample s = ground.sample(x, z), t = again.sample(x, z);
        differ += s.turf != t.turf || s.path != t.path || s.litter != t.litter;
        if (s.path > 1.0f && s.prop > 0.5f) { turf += s.turf; ++n; }
    }
    std::snprintf(more, sizeof more, "%.0f%% of it green", 100.0 * turf / std::max(n, 1));
    check(turf > 0.55 * n && turf < 0.97 * n, "the open lawn is grass, and not all of it", more);
    check(differ == 0, "the same twice running");

    // ---- hedges
    static NyDetail towers;
    buildNyLandmarksB(city, net, towers);
    int on = 0, under = 0, spots = 0;
    float metres = 0;
    for (const NyGreenPlan::Hedge& h : plan.hedges) {
        const float len = lengthXZ(h.b - h.a);
        metres += len;
        for (float s = 0.25f; s < len; s += 0.5f) {
            const Vec3 p = h.a + (h.b - h.a) * (s / len);
            const TerrainSample t = ground.sample(p.x, p.z);
            ++spots; on += t.path < h.half; under += t.turf > 0.25f;
        }
    }
    std::snprintf(more, sizeof more, "%d hedges, %.0f m; %d of %d on a path, %d in grass", (int)plan.hedges.size(), metres, on, spots, under);
    check(metres > 100.0f && on == 0 && under == 0, "hedges stand in soil and off the paths", more);
    bool sane = towers.hedges.size() > 10;
    for (const NyGreenPlan::Hedge& h : towers.hedges) if (!(h.half > 0.2f && h.half < 0.8f && h.high > 0.5f && h.high < 1.5f)) std::printf("        half %.2f high %.2f long %.1f\n", h.half, h.high, lengthXZ(h.b - h.a));
    for (const NyGreenPlan::Hedge& h : towers.hedges) sane = sane && h.half > 0.2f && h.half < 0.8f && h.high > 0.5f && h.high < 1.5f && lengthXZ(h.b - h.a) > 2.0f;
    std::snprintf(more, sizeof more, "%d, one from %.1f %.1f to %.1f %.1f", (int)towers.hedges.size(), towers.hedges[0].a.x, towers.hedges[0].a.z, towers.hedges[0].b.x, towers.hedges[0].b.z);
    check(sane, "the landmarks' hedges are told too", more);
    std::printf("%d failed\n", failed);
    return failed != 0;
}
