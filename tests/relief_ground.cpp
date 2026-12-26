// relief_ground - the ground of the hills of New York (NyRelief): one height for the lanes, the
// ground, the drawn sheets and the pavements; no street too steep; nothing raised that must stay at 0;
// and with it switched off, the flat city to the last bit.
#include "../src/world/Ground.h"
#include "../src/world/Highway.h"
#include "../src/world/LandHeight.h"
#include "../src/world/NyDetail.h"
#include "../src/world/NyRelief.h"
#include "../src/world/NySubway.h"
#include "../src/world/Roads.h"
#include "../src/world/Sidewalks.h"
#include "../src/world/Water.h"
#include <chrono>
#include <cstdio>
#include <cstring>
#include <unordered_map>
using namespace pm;

static int g_bad = 0, g_all = 0;
static void check(bool ok, const char* what, double got) {
    ++g_all;
    if (!ok) ++g_bad;
    std::printf("%s  %s: %.4f\n", ok ? "ok  " : "FAIL", what, got);
}
// The worst of many, and where.
struct Worst {
    float v = 0.0f; Vec3 at;
    void see(float x, const Vec3& p) { x = std::fabs(x); if (!(x <= v)) { v = std::isfinite(x) ? x : 1e9f; at = p; } }
    void say(const char* what, float most) const { check(v <= most, what, v); if (v > most) std::printf("      at %.2f %.2f %.2f\n", at.x, at.y, at.z); }
};

template <class F> static void eachLane(const RoadNet& net, F&& f) {
    for (int l = 0; l < net.linkCount(); ++l)
        for (int d = 0; d < 2; ++d)
            for (int i = 0; i < net.lanesOn(l, d); ++i) f(LaneRef{ l, d, i });
}
static bool nearHill(const Vec3& p) { return p.x > NyRelief::kX0 - 40 && p.x < NyRelief::kX1 + 40 && p.z > NyRelief::kZ0 - 40 && p.z < NyRelief::kZ1 + 40; }
static std::vector<Vec3> lanePoints(const RoadNet& net) {
    std::vector<Vec3> all;
    eachLane(net, [&](const LaneRef& r) { const float n = net.laneLength(r); for (int k = 0; k <= 12; ++k) all.push_back(net.lanePoint(r, n * (float)k / 12.0f)); });
    return all;
}

// ---- a flat sheet, lifted -------------------------------------------------
static void quad(SimpleMeshData& m, float x0, float z0, float x1, float z1, float y) {
    const uint32_t b = (uint32_t)m.verts.size();
    const float X[4] = { x0, x1, x1, x0 }, Z[4] = { z1, z1, z0, z0 };
    for (int i = 0; i < 4; ++i) {
        SimpleVertex v{};
        v.pos = Vec3(X[i], y, Z[i]); v.nrm = Vec3(0, 1, 0); v.col = Vec3(.3f, .3f, .3f);
        v.uv[0] = X[i]; v.uv[1] = Z[i]; v.tan[0] = v.tan[3] = 127;
        m.verts.push_back(v);
    }
    m.idx.insert(m.idx.end(), { b, b + 1, b + 2, b, b + 2, b + 3 });
}
// Points two millimetres apart are one.
struct Weld {
    std::unordered_map<long long, std::vector<int>> cells;
    std::vector<Vec3> p;
    static long long key(long long x, long long y, long long z) { return (x * 73856093LL) ^ (y * 19349663LL) ^ (z * 83492791LL); }
    int of(const Vec3& q) {
        const long long x = (long long)std::floor(q.x * 100), y = (long long)std::floor(q.y * 100), z = (long long)std::floor(q.z * 100);
        for (long long i = -1; i <= 1; ++i) for (long long j = -1; j <= 1; ++j) for (long long k = -1; k <= 1; ++k) {
            const auto c = cells.find(key(x + i, y + j, z + k));
            if (c == cells.end()) continue;
            for (int n : c->second) if (length(p[(size_t)n] - q) < 0.002f) return n;
        }
        p.push_back(q);
        cells[key(x, y, z)].push_back((int)p.size() - 1);
        return (int)p.size() - 1;
    }
};
static void sheet(const char* name, SimpleMeshData m, float y, float x0, float z0, float x1, float z1) {
    const size_t before = m.idx.size() / 3;
    const auto t0 = std::chrono::steady_clock::now();
    NyRelief::lift(m, true);
    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    std::printf("  %s: %zu triangles become %zu in %.1f ms\n", name, before, m.idx.size() / 3, ms);
    Worst off, tilt;
    double area = 0;
    int turned = 0;
    static const float B[10][3] = { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 }, { .5f, .5f, 0 }, { 0, .5f, .5f }, { .5f, 0, .5f }, { .34f, .33f, .33f }, { .6f, .2f, .2f }, { .2f, .6f, .2f }, { .2f, .2f, .6f } };
    Weld weld;
    std::unordered_map<long long, int> edges;
    std::vector<Vec3> ends;
    for (size_t i = 0; i + 2 < m.idx.size(); i += 3) {
        const SimpleVertex &a = m.verts[m.idx[i]], &b = m.verts[m.idx[i + 1]], &c = m.verts[m.idx[i + 2]];
        for (const float* w : B) {
            const Vec3 p = a.pos * w[0] + b.pos * w[1] + c.pos * w[2];
            off.see(p.y - y - NyRelief::street(p.x, p.z), p);
        }
        for (const SimpleVertex* v : { &a, &b, &c }) {
            const float e = 0.25f;
            const Vec3 q = v->pos, n = heightFieldNormal(NyRelief::street(q.x - e, q.z), NyRelief::street(q.x + e, q.z), NyRelief::street(q.x, q.z - e), NyRelief::street(q.x, q.z + e), e);
            tilt.see(length(v->nrm - n), q);
        }
        const Vec3 n = cross(b.pos - a.pos, c.pos - a.pos);
        area += 0.5 * std::fabs((double)n.y);
        if (dot(n, a.nrm) < 0.0f) ++turned;
        const int k[3] = { weld.of(a.pos), weld.of(b.pos), weld.of(c.pos) };
        for (int s = 0; s < 3; ++s) {
            const long long lo = std::min(k[s], k[(s + 1) % 3]), hi = std::max(k[s], k[(s + 1) % 3]);
            if (lo != hi) ++edges[(lo << 32) | hi];
        }
    }
    // An edge of one triangle only is the rim of the sheet, or a crack in it.
    int cracks = 0;
    Vec3 where;
    for (const auto& e : edges) {
        if (e.second != 1) { if (e.second > 2) ++cracks; continue; }
        const Vec3 a = weld.p[(size_t)(e.first >> 32)], b = weld.p[(size_t)(e.first & 0xffffffff)];
        auto rim = [&](float u, float v, float at) { return std::fabs(u - at) < .003f && std::fabs(v - at) < .003f; };
        if (rim(a.x, b.x, x0) || rim(a.x, b.x, x1) || rim(a.z, b.z, z0) || rim(a.z, b.z, z1)) continue;
        ++cracks; where = a;
    }
    off.say("  its triangles lie on the street", 0.01f);
    tilt.say("  its normals are the street's", 0.02f);
    check(cracks == 0, "  no cracks", cracks);
    if (cracks) std::printf("      one at %.2f %.2f %.2f\n", where.x, where.y, where.z);
    check(turned == 0, "  no triangle turned over", turned);
    const double flat = (double)(x1 - x0) * (z1 - z0);
    check(std::fabs(area - flat) < 1e-3 * flat, "  as wide as it was, ratio", area / flat);
}

int main() {
    static RoadNet net;
    NyRelief::on(false);
    NewYork::layRoads(net);
    const std::vector<Vec3> flat = lanePoints(net);

    NyRelief::on(true);
    static NewYork city;
    city.build(net);
    static const NyDetail none;                              // the ground asks nothing of the houses' insides
    NyRelief::settle(city, none);
    static Water water;
    { Shore s; NewYork::setShore(s); water.setShore(s); }
    static Ground ground;
    ground.setWater(&water);

    // ---- one height ---------------------------------------------------------
    {
        float top = 0;
        for (float x = NyRelief::kX0; x < NyRelief::kX1; x += 2) for (float z = NyRelief::kZ0; z < NyRelief::kZ1; z += 2) top = std::max(top, NyRelief::street(x, z));
        check(top > 5.0f && top < 15.0f, "there is a hill, metres", top);
        Worst lane, land, slope, across, join;
        eachLane(net, [&](const LaneRef& r) {
            if (net.fast(r)) return;
            const float n = net.laneLength(r);
            if (!nearHill(net.lanePoint(r, 0)) && !nearHill(net.lanePoint(r, n))) return;
            for (float s = 0.5f; s < n - 0.5f; s += 0.5f) {
                const Vec3 p = net.lanePoint(r, s), side = net.laneRight(r);
                const float y = NyRelief::street(p.x, p.z);
                lane.see(p.y - y, p);
                land.see(ground.heightAt(p.x, p.z) - y, p);
                slope.see(net.laneGrade(r, s) - (net.lanePoint(r, s + .25f).y - net.lanePoint(r, s - .25f).y) / .5f, p);
                across.see(NyRelief::street(p.x + side.x, p.z + side.z) - NyRelief::street(p.x - side.x, p.z - side.z), p);
            }
            uint32_t dice = 7u + (uint32_t)net.laneId(r);
            const LaneRef out = net.chooseExit(r, dice);
            if (!out.valid() || net.fast(out)) return;
            const PathSpan c = net.connector(r, out);
            for (float s = 0; s <= c.length; s += 0.5f) { const Vec3 p = c.at(s); join.see(p.y - NyRelief::street(p.x, p.z), p); }
        });
        lane.say("a lane lies on the street", 0.001f);
        land.say("Ground::heightAt is the street there", 0.001f);
        slope.say("laneGrade is the lane's own rise", 0.002f);
        across.say("a road is level from side to side", 0.01f);
        join.say("the curves of the junctions lie on the street", 0.02f);
        Worst open, home, jump;
        for (float x = NyRelief::kX0 - 5; x < NyRelief::kX1 + 5; x += 1.7f) for (float z = NyRelief::kZ0 - 5; z < NyRelief::kZ1 + 5; z += 1.7f) {
            const Vec3 p(x, 0, z);
            const NyRelief::Lot* l = NyRelief::lotAt(x, z);
            (l ? home : open).see(ground.heightAt(x, z) - (l ? l->y : NyRelief::street(x, z)), p);
            jump.see(NyRelief::street(x + .05f, z) - NyRelief::street(x, z), p);
            jump.see(NyRelief::street(x, z + .05f) - NyRelief::street(x, z), p);
        }
        open.say("the open ground is the street", 0.001f);
        home.say("a house's ground is its own level", 0.001f);
        jump.say("no step in the street: in five centimetres at most", 0.008f);
        WalkNet walk;
        walk.build(net);
        Worst corner, over;
        for (int i = 0; i < walk.nodeCount(); ++i) { const Vec3 p = walk.node(i).pos; if (nearHill(p) && p.y < 3.0f + NyRelief::street(p.x, p.z)) corner.see(p.y - NyRelief::street(p.x, p.z), p); }
        for (const Crossing& x : walk.crossings()) if (nearHill(x.mid)) over.see(x.mid.y - NyRelief::street(x.mid.x, x.mid.z), x.mid);
        // Not a fault: the old crowd's net is of the flat plan until stage 2, and kept off the hill.
        std::printf("  WalkNet: corners up to %.2f m under the ground, crossings up to %.2f\n", corner.v, over.v);
        int lost = 0;
        for (int l = 0; l < net.linkCount(); ++l) {
            const RoadLink& L = net.link(l);
            if (L.fast()) continue;
            const Vec3 m = (net.node(L.a).pos + net.node(L.b).pos) * 0.5f;
            if (nearHill(m) && net.nearestLink(Vec3(m.x, NyRelief::street(m.x, m.z), m.z), 5.0f) != l) ++lost;
        }
        check(lost == 0, "the nearest road to its own middle, wrong", lost);
    }

    // ---- not too steep ------------------------------------------------------
    {
        Worst avenue, street, lane, any;
        for (int l = 0; l < net.linkCount(); ++l) {
            const RoadLink& L = net.link(l);
            if (L.fast()) continue;
            const Vec3 a = net.node(L.a).pos;
            if (!nearHill(a) && !nearHill(net.node(L.b).pos)) continue;
            for (float s = 0; s <= L.length; s += 0.5f) { const Vec3 p = a + L.dir * s; (L.cls == RoadClass::Avenue ? avenue : street).see(NyRelief::grade(p.x, p.z, L.dir), p); }
            for (int d = 0; d < 2; ++d) for (int i = 0; i < L.lanes[d]; ++i) {
                const LaneRef r{ l, d, i };
                for (float s = 0; s <= net.laneLength(r); s += 0.5f) lane.see(net.laneGrade(r, s), net.lanePoint(r, s));
            }
        }
        for (float x = NyRelief::kX0; x < NyRelief::kX1; x += 3) for (float z = NyRelief::kZ0; z < NyRelief::kZ1; z += 3) any.see(std::hypot(NyRelief::grade(x, z, Vec3(1, 0, 0)), NyRelief::grade(x, z, Vec3(0, 0, 1))), Vec3(x, 0, z));
        avenue.say("the steepest avenue", 0.09f);
        street.say("the steepest street", 0.09f);
        lane.say("the steepest lane", 0.09f);
        std::printf("  the steepest ground anywhere, blocks included: %.3f at %.0f %.0f\n", any.v, any.at.x, any.at.z);
        check(avenue.v > 0.03f, "and it is a slope one notices", avenue.v);
    }

    // ---- what must stay at 0 --------------------------------------------------
    {
        auto high = [](float x, float z) { return std::max(NyRelief::street(x, z), std::max(std::fabs(NyRelief::floor(x, z)), std::fabs(NyRelief::datum(Vec3(x, 2.0f, z))))); };
        Worst stair, deck, node, rim, named, rail;
        for (const nysub::Stair& s : nysub::allStairs()) {
            for (float u : { 0.0f, .5f, 1.0f }) for (float v : { 0.0f, .5f, 1.0f }) { const Vec3 p(lerpf(s.hole.x0, s.hole.x1, u), 0, lerpf(s.hole.z0, s.hole.z1, v)); stair.see(std::max(NyRelief::floor(p.x, p.z), std::fabs(NyRelief::datum(p))), p); }
            stair.see(NyRelief::floor(s.mouth.x, s.mouth.z), s.mouth);
        }
        std::printf("  %zu subway stairs\n", nysub::allStairs().size());
        long under = 0;
        for (float x = NyRelief::kX0 - 20; x < NyRelief::kX1 + 20; x += 2) for (float z = NyRelief::kZ0 - 20; z < NyRelief::kZ1 + 20; z += 2) {
            if (ny::underElevated(x, z)) rail.see(high(x, z), Vec3(x, 0, z));
            if (city.decks().ceiling(x, z, -20.0f) > 1e8f) continue;
            ++under; deck.see(high(x, z), Vec3(x, 0, z));
        }
        std::printf("  %ld places under decks within twenty metres of the hill's window\n", under);
        for (const Decks::Strip& s : city.decks().strips()) for (const Vec3& p : s.p) deck.see(high(p.x, p.z), p);
        for (int i = 0; i < net.nodeCount(); ++i) for (int k = 0; k < net.node(i).legs; ++k) if (net.link(net.node(i).leg[k]).fast()) { const Vec3 p = net.node(i).pos; node.see(high(p.x, p.z), p); }
        for (float t = 0; t <= 1.0f; t += 0.002f) {
            const float x = lerpf(NyRelief::kX0, NyRelief::kX1, t), z = lerpf(NyRelief::kZ0, NyRelief::kZ1, t), e = 0.01f;
            for (const Vec3& p : { Vec3(x, 0, NyRelief::kZ0 + e), Vec3(x, 0, NyRelief::kZ1 - e), Vec3(NyRelief::kX0 + e, 0, z), Vec3(NyRelief::kX1 - e, 0, z) }) rim.see(NyRelief::street(p.x, p.z), p);
        }
        for (float t = -1000; t < 1000; t += 5) for (const Vec3& p : { Vec3(-700, 0, t), Vec3(ny::kDriveX, 0, t), Vec3(ny::kShoreX - 1, 0, t), Vec3(t, 0, -1000), Vec3(t, 0, 965), Vec3(t, 0, ny::kCrossZ) }) rim.see(high(p.x, p.z), p);
        for (int s = 0; s < (int)NySite::Count; ++s) {
            const NyBlock& b = city.site((NySite)s);
            for (float u = 0; u <= 1.0f; u += .05f) for (float v = 0; v <= 1.0f; v += .05f) { const Vec3 p(lerpf(b.px0, b.px1, u), 0, lerpf(b.pz0, b.pz1, v)); named.see(high(p.x, p.z), p); }
        }
        Worst tunnel;
        for (const NyRect& r : nysub::ground()) for (float x = r.x0; x <= r.x1; x += 1) {
            if (x < NyRelief::kX0 || x > NyRelief::kX1) continue;
            for (float z = r.z0; z <= r.z1; z += .5f) { const Vec3 p(x, -5.0f, z); tunnel.see(NyRelief::datum(p), p); }
        }
        tunnel.say("no tunnel or station is lifted", 0.02f);
        stair.say("0 at every subway stair", 0.0f);
        deck.say("0 under every deck", 0.0f);
        rail.say("0 under the elevated", 0.0f);
        node.say("0 at the ramps", 0.0f);
        rim.say("0 round the hill and at the edge of the district", 0.001f);
        named.say("0 at the named buildings", 0.0f);
        Worst low;
        for (float x = NyRelief::kX0; x < NyRelief::kX1; x += 1.3f) for (float z = NyRelief::kZ0; z < NyRelief::kZ1; z += 1.3f) low.see(std::min(0.0f, NyRelief::street(x, z)), Vec3(x, 0, z));
        low.say("nothing goes below 0", 1e-5f);
    }

    // ---- the drawn sheets -----------------------------------------------------
    {
        SimpleMeshData pave, avenue, side;
        for (float x = 212; x < 619; x += 12) for (float z = 320; z < 879; z += 12) quad(pave, x, z, x + 12, z + 12, .012f);
        sheet("a pavement of twelve metre squares", pave, .012f, 212, 320, 620, 884);
        for (int k = 14; k < 24; ++k) quad(avenue, 422.8f, -960.0f + 80 * k, 437.2f, -880.0f + 80 * k, .02f);
        sheet("Third Avenue, a quad a block", avenue, .02f, 422.8f, 160, 437.2f, 960);
        quad(side, 200, 555.4f, 430, 564.6f, .02f); quad(side, 430, 555.4f, 630, 564.6f, .02f);
        sheet("a street from Madison to First", side, .02f, 200, 555.4f, 630, 564.6f);
        SimpleMeshData far_;
        quad(far_, -300, -300, -200, -200, .02f);
        const SimpleMeshData was = far_;
        NyRelief::lift(far_, true);
        check(far_.idx == was.idx && !std::memcmp(far_.verts.data(), was.verts.data(), was.verts.size() * sizeof(SimpleVertex)), "a sheet elsewhere is not touched", 0);
    }

    // ---- how long a question takes ----------------------------------------------
    {
        const int n = 4000000;
        auto time = [&](const char* what, float (*f)(float, float)) {
            float sum = 0;
            uint32_t d = 12345;
            const auto t0 = std::chrono::steady_clock::now();
            for (int i = 0; i < n; ++i) {
                d = d * 1664525u + 1013904223u;
                sum += f(212.0f + (float)(d >> 16) * (406.0f / 65536.0f), 320.0f + (float)(d & 0xffff) * (560.0f / 65536.0f));
            }
            const double ns = std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - t0).count() / n;
            std::printf("  %s: %.1f ns (%.0f)\n", what, ns, sum / n);
            return ns;
        };
        const double street = time("street on the hill", [](float x, float z) { return NyRelief::street(x, z); });
        const double floor = time("floor on the hill", [](float x, float z) { return NyRelief::floor(x, z); });
        time("datum on the hill", [](float x, float z) { return NyRelief::datum(Vec3(x, 2.0f, z)); });
        time("street far from it", [](float x, float z) { return NyRelief::street(x - 900.0f, z); });
        check(street < 40.0, "street() is quick, ns", street);
        check(floor < 120.0, "floor() is quick, ns", floor);
    }

    // ---- off ------------------------------------------------------------------
    {
        const std::vector<Vec3> hill = lanePoints(net);
        size_t moved = 0, wrong = 0;
        for (size_t i = 0; i < flat.size(); ++i) {
            if (NyRelief::street(flat[i].x, flat[i].z) != 0.0f) { ++moved; continue; }
            wrong += std::memcmp(&flat[i], &hill[i], sizeof(Vec3)) != 0;
        }
        std::printf("  %zu of %zu places on lanes are raised\n", moved, flat.size());
        check(moved > 50, "lanes go over the hill", (double)moved);
        check(wrong == 0, "off the hill a lane is the flat one bit for bit, wrong", (double)wrong);
        NyRelief::on(false);
        const std::vector<Vec3> back = lanePoints(net);
        check(!std::memcmp(back.data(), flat.data(), flat.size() * sizeof(Vec3)), "switched off, every lane is as before", 0);
        Worst left;
        for (float x = NyRelief::kX0; x < NyRelief::kX1; x += 7) for (float z = NyRelief::kZ0; z < NyRelief::kZ1; z += 7) {
            const Vec3 p(x, 1, z);
            left.see(NyRelief::street(x, z), p); left.see(NyRelief::floor(x, z), p); left.see(NyRelief::datum(p), p);
            left.see(Land::streetAt(x, z), p); left.see(Land::floorAt(x, z), p); left.see(ground.heightAt(x, z), p);
            left.see(NyRelief::raised(x, z, 5) ? 1.0f : 0.0f, p); left.see(Land::over(p) - 1.0f, p);
        }
        eachLane(net, [&](const LaneRef& r) { if (!net.fast(r)) left.see(net.laneGrade(r, 5.0f), net.lanePoint(r, 5.0f)); });
        left.say("switched off, everything is at 0", 0.0f);
        check(NyRelief::lots().empty(), "and no house is remembered", (double)NyRelief::lots().size());
    }
    std::printf("%d of %d failed\n", g_bad, g_all);
    return g_bad ? 1 : 0;
}
