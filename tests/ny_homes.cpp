// The eight homes of NyHomes and everything that may stand in them.
//   ny_homes.exe            the checks
//   ny_homes.exe p [0..7]   and pictures of the homes, empty and furnished, in build_ny/homes/pic
//   ny_homes.exe t          and a sheet of pictures of every thing
#include "ny_walk.h"
#include "../src/world/NyHomes.h"
#include "../src/world/NyParts.h"
#include "../src/world/Roads.h"
#include <array>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
using namespace pm;

namespace {
int failed = 0;
void check(bool ok, const char* what, const char* where = "", const char* more = "") { if (!ok) { ++failed; std::printf("  FAILED %s: %s %s\n", what, where, more); } }

struct Box { Vec3 lo, hi; };
Box boxOf(const NewYork::Solid& s) { return { s.center - s.half, s.center + s.half }; }
bool meet(const Box& a, const Box& b, float by) { return a.lo.x < b.hi.x - by && b.lo.x < a.hi.x - by && a.lo.y < b.hi.y - by && b.lo.y < a.hi.y - by && a.lo.z < b.hi.z - by && b.lo.z < a.hi.z - by; }
size_t trisOf(const NyPart& p) { return p.tris(); }
double fingerprint(const NyDetail& d) {
    double sum = 0; size_t i = 0;
    for (const NyPart& p : d.parts) for (const SimpleMeshData& m : p.skin) for (const SimpleVertex& v : m.verts) sum += (double)(v.pos.x + 3.1f * v.pos.y + 7.7f * v.pos.z + v.col.x) * (double)(1 + i++ % 97);
    for (const NewYork::Solid& s : d.solids) sum += s.center.x * s.half.z + s.half.y;
    return sum;
}
// Faces of two colours in one plane, one over the other, would flicker. Seven points
// inside each triangle are looked for in the others of its plane. Prints the first few.
int flicker(const std::vector<NyPart>& parts, const char* who, const Vec3& from) {
    struct Tri { Vec3 a, b, c, n, col; int skin; };
    std::map<std::array<int, 4>, std::vector<Tri>> planes;
    auto add = [&](const SimpleMeshData& m, int skin) {
        for (size_t i = 0; i + 2 < m.idx.size(); i += 3) {
            Tri t{ m.verts[m.idx[i]].pos - from, m.verts[m.idx[i + 1]].pos - from, m.verts[m.idx[i + 2]].pos - from, Vec3(), m.verts[m.idx[i]].col, skin };
            const Vec3 n = cross(t.b - t.a, t.c - t.a);
            if (length(n) < 1e-5f) continue;
            t.n = normalize(n);
            planes[{ (int)std::lround(t.n.x * 200), (int)std::lround(t.n.y * 200), (int)std::lround(t.n.z * 200), (int)std::lround(dot(t.n, t.a) * 700) }].push_back(t);
        }
    };
    for (const NyPart& p : parts) { for (int s = 0; s < (int)NySkin::Count; ++s) add(p.skin[s], s); add(p.glow, 99); }
    int bad = 0;
    for (const auto& plane : planes)
        for (const Tri& s : plane.second)
            for (const Tri& t : plane.second) {
                if (&s == &t || (s.skin == t.skin && length(s.col - t.col) < .03f) || length(s.a - t.a) > 30) continue;
                bool hit = false;
                for (const Vec3& w : { Vec3(.34f, .33f, .33f), Vec3(.8f, .1f, .1f), Vec3(.1f, .8f, .1f), Vec3(.1f, .1f, .8f), Vec3(.45f, .45f, .1f), Vec3(.1f, .45f, .45f), Vec3(.45f, .1f, .45f) }) {
                    const Vec3 q = s.a * w.x + s.b * w.y + s.c * w.z;
                    const float u = dot(cross(t.b - t.a, q - t.a), t.n), v = dot(cross(t.c - t.b, q - t.b), t.n), x = dot(cross(t.a - t.c, q - t.c), t.n);
                    hit = hit || (u > 1e-6f && v > 1e-6f && x > 1e-6f);
                }
                if (hit && bad++ < 6) { const Vec3 q = (s.a + s.b + s.c) / 3.0f; std::printf("    %s: two in one plane at %.3f %.3f %.3f, facing %.1f %.1f %.1f\n", who, q.x, q.y, q.z, s.n.x, s.n.y, s.n.z); }
            }
    return bad;
}
// Something in every slot. way 0: the biggest that fits; otherwise by dice.
std::vector<HomePlaced> furnish(HomeKind k, int way) {
    std::vector<HomePlaced> all;
    const HomePlan& p = homePlan(k);
    uint32_t s = 77u * (uint32_t)way + (uint32_t)k + 1u;
    std::vector<bool> used((size_t)homeThings());
    for (int i = 0; i < (int)p.slots.size(); ++i) {
        int best = -1; float size = -1;
        for (int t = 0; t < homeThings(); ++t) {
            const HomeThing& h = homeThing(t);
            if (!h.fits(p.slots[(size_t)i])) continue;
            bool clash = false; for (const HomePlaced& q : all) clash = clash || homeClash(q, { k, i, t, 0 });
            if (clash) continue;
            s = s * 1664525u + 1013904223u;
            const float v = way ? (float)(s >> 12) - (used[(size_t)t] ? 1e7f : 0.0f) : h.w * h.d * h.h;
            if (v > size || best < 0) { size = v; best = t; }
        }
        if (best >= 0) { used[(size_t)best] = true; all.push_back({ k, i, best, (i + way) % homeThing(best).looks() }); }
    }
    return all;
}
}

int main(int argc, char** argv) {
    const auto t0 = std::chrono::steady_clock::now();
    const bool pics = argc > 1 && argv[1][0] == 'p', sheet = argc > 1 && argv[1][0] == 't';
    const int only = argc > 2 ? std::atoi(argv[2]) : -1;

    // ---- the things -------------------------------------------------------------------
    int forSale = 0; size_t most = 0, sum = 0; const char* heavy = "";
    for (int t = 0; t < homeThings(); ++t) {
        const HomeThing& h = homeThing(t);
        forSale += h.price > 0;
        check(homeFind(h.name) == t, "two things of one name", h.name);
        check((h.price == 0) == (h.award != HomeAward::None) && h.comfort > 0, "price or comfort", h.name);
        for (int l = 0; l < h.looks(); ++l) {
            std::vector<NyPart> part(1); NyDetail d;
            drawHomeThing(t, l, part[0], d);
            const NyFaults f = nyCheck(part, false);
            if (f.all()) { ++failed; std::printf("  FAILED drawing of %s: normals %d tints %d inside out %d\n", h.name, f.nan, f.tint, f.twisted); }
            if (l) continue;
            check(flicker(part, h.name, Vec3()) == 0, "two faces in one plane", h.name);
            if (part[0].tris() > most) { most = part[0].tris(); heavy = h.name; }
            sum += part[0].tris();
            // Drawn with its back at 0 when it has a place at a wall; round its middle otherwise.
            Vec3 lo(1e9f, 1e9f, 1e9f), hi(-1e9f, -1e9f, -1e9f); part[0].bounds(lo, hi);
            const Mat4 back = homePlacedAt({ HomeKind::Walkup, 0, 0, 0 }); (void)back;
            const float e = .012f;
            const bool centred = lo.z < -.06f && std::fabs(lo.z + hi.z) < .8f * h.d;
            const float z0 = centred ? -.5f * h.d : 0.0f;
            if (lo.x < -.5f * h.w - e || hi.x > .5f * h.w + e || lo.y < -.005f || hi.y > h.h + e || lo.z < z0 - e || hi.z > z0 + h.d + e) { ++failed; std::printf("  FAILED %s is larger than it says: x %.3f..%.3f of %.2f, y %.3f..%.3f of %.2f, z %.3f..%.3f of %.2f\n", h.name, lo.x, hi.x, h.w, lo.y, hi.y, h.h, lo.z, hi.z, h.d); }
            for (const NewYork::Solid& s : d.solids) if (std::fabs(s.center.x) + s.half.x > .5f * h.w + .03f || s.center.y + s.half.y > h.h + .03f || s.center.z - s.half.z < z0 - .03f || s.center.z + s.half.z > z0 + h.d + .03f) check(false, "its solid is larger than it", h.name);
        }
        int homes = 0;
        for (int k = 0; k < kHomes; ++k) { bool f = false; for (const HomeSlot& s : homePlan((HomeKind)k).slots) f = f || h.fits(s); homes += f; }
        if (homes < 2) { ++failed; std::printf("  FAILED %s fits in %d homes only\n", h.name, homes); }
    }
    std::printf("%d things, %d of them for sale; %zu triangles at most (%s), %zu on average\n", homeThings(), forSale, most, heavy, sum / (size_t)homeThings());

    // ---- the homes ----------------------------------------------------------------------
    RoadNet net; NewYork::layRoads(net);
    NewYork city; city.build(net);
    NyDetail others; if (!sheet) buildNyParts(city, net, others, NyWithoutHomes);
    const auto t1 = std::chrono::steady_clock::now();
    NyDetail d; buildNyHomes(d); { const auto m = makeNyHomes(); }
    std::printf("homes and furniture built in %.2f s\n", std::chrono::duration<double>(std::chrono::steady_clock::now() - t1).count());
    NyDetail twice; buildNyHomes(twice);
    check(fingerprint(d) == fingerprint(twice), "built twice, built differently");
    check(nyCheck(d).all() == 0, "faults in the homes");
    std::unique_ptr<HomeFurniture> mover = makeNyHomes();
    check(nyCheck([&] { std::vector<NyPart> all; for (const NyModel& m : mover->models) all.push_back(m.part); return all; }()).all() == 0, "faults in the models");

    NyDetail everything; everything.solids = others.solids; everything.solids.insert(everything.solids.end(), d.solids.begin(), d.solids.end());
    std::vector<Box> strange;                                       // what other parts draw
    for (const NyPart& p : others.parts) { auto g = [&](const SimpleMeshData& m) { for (size_t i = 0; i + 2 < m.idx.size(); i += 3) { const Vec3 a = m.verts[m.idx[i]].pos, b = m.verts[m.idx[i + 1]].pos, c = m.verts[m.idx[i + 2]].pos; const Vec3 lo = minV(a, minV(b, c)), hi = maxV(a, maxV(b, c)); if (hi.y > .25f && hi.x - lo.x < 30 && hi.z - lo.z < 30) strange.push_back({ lo, hi }); } }; for (const SimpleMeshData& s : p.skin) g(s); g(p.glow); }

    for (int k = 0; k < kHomes && !sheet; ++k) {
        if (only >= 0 && k != only) continue;
        const HomePlan& p = homePlan((HomeKind)k);
        Vec3 lo(1e9f, 1e9f, 1e9f), hi(-1e9f, -1e9f, -1e9f);
        for (const HomeRoomPlan& r : p.rooms) { lo = minV(lo, r.lo); hi = maxV(hi, r.hi); }
        const Vec3 mid = (lo + hi) * .5f;
        NyDetail own; { NyDetail tmp; buildNyHomes(tmp); for (NyPart& q : tmp.parts) { Vec3 a(1e9f, 1e9f, 1e9f), b(-1e9f, -1e9f, -1e9f); q.bounds(a, b); if (length((a + b) * .5f - mid) < 60) own.parts.push_back(q); } for (const NewYork::Solid& s : tmp.solids) if (length(s.center - mid) < 45) own.solids.push_back(s); }

        check(flicker(own.parts, p.name, p.origin) == 0, "two faces in one plane", p.name);
        // Nobody else's walls or things in the rooms.
        std::vector<NewYork::Solid> near_; city.solidsNear(mid, 60, near_);
        for (const NewYork::Solid& s : others.solids) if (length(s.center - mid) < 60) near_.push_back(s);
        for (const HomeRoomPlan& r : p.rooms) {
            const Box in{ r.lo + Vec3(0, .05f, 0), r.hi };
            for (const NewYork::Solid& s : near_) if (meet(in, boxOf(s), .03f)) { ++failed; std::printf("  FAILED %s: somebody's box in %s, at %.1f %.1f %.1f half %.1f %.1f %.1f\n", p.name, r.name, s.center.x, s.center.y, s.center.z, s.half.x, s.half.y, s.half.z); }
            int n = 0; Vec3 at; for (const Box& b : strange) if (meet(in, b, 0)) { ++n; at = b.lo; }
            if (n) { ++failed; std::printf("  FAILED %s: %d strange triangles in %s, near %.1f %.1f %.1f\n", p.name, n, r.name, at.x, at.y, at.z); }
        }

        // The slots: in their rooms, clear of what is fixed and of each other.
        for (size_t i = 0; i < p.slots.size(); ++i) {
            const HomeSlot& s = p.slots[i]; const HomeRoomPlan& r = p.rooms[(size_t)s.room];
            Box b; s.box(b.lo, b.hi);
            if (b.lo.x < r.lo.x - .02f || b.hi.x > r.hi.x + .02f || b.lo.z < r.lo.z - .02f || b.hi.z > r.hi.z + .02f || b.lo.y < r.lo.y - .02f || b.hi.y > r.hi.y + .02f) check(false, "slot out of its room", p.name, s.name);
            for (const NewYork::Solid& q : own.solids) if (meet(b, boxOf(q), .025f)) { ++failed; std::printf("  FAILED %s: %s (%s) stands in something fixed: %.2f %.2f %.2f .. %.2f %.2f %.2f\n", p.name, s.name, homeSlotName(s.kind), q.center.x - q.half.x - p.origin.x, q.center.y - q.half.y - p.origin.y, q.center.z - q.half.z - p.origin.z, q.center.x + q.half.x - p.origin.x, q.center.y + q.half.y - p.origin.y, q.center.z + q.half.z - p.origin.z); }
            for (size_t j = 0; j < i; ++j) { const HomeSlotKind o0 = p.slots[j].kind; if (s.kind == HomeSlotKind::Rug || o0 == HomeSlotKind::Rug || (o0 == HomeSlotKind::Bed && s.kind == HomeSlotKind::Wall)) continue; Box o; p.slots[j].box(o.lo, o.hi); if (meet(b, o, .005f)) { ++failed; std::printf("  FAILED %s: %s and %s overlap\n", p.name, s.name, p.slots[j].name); } }
            int fits = 0; for (int t = 0; t < homeThings(); ++t) fits += homeThing(t).price > 0 && homeThing(t).fits(s);
            if (fits < 3) { ++failed; std::printf("  FAILED %s: only %d things fit %s\n", p.name, fits, s.name); }
        }

        // From where one furnishes: inside, in nobody's wall, with the place in sight.
        for (size_t i = 0; i < p.slots.size(); ++i) {
            Vec3 e, t; Vec3 a, c; p.slots[i].box(a, c);
            const Vec3 m = (a + c) * .5f;
            bool ok = homeSlotView(p, (int)i, e, t) && p.holds(e) && length(m - e) < 9.0f;
            for (const NewYork::Solid& q : own.solids) { const Box o = boxOf(q); ok = ok && !(e.x > o.lo.x - .12f && e.x < o.hi.x + .12f && e.y > o.lo.y - .12f && e.y < o.hi.y + .12f && e.z > o.lo.z - .12f && e.z < o.hi.z + .12f); }
            // Along the line to its middle, all but the last half metre.
            for (float u = .02f; u < 1.0f - .9f / length(m - e); u += .02f) { const Vec3 x = lerp(e, m, u); for (const NewYork::Solid& q : own.solids) { const Box o = boxOf(q); if (x.x > o.lo.x && x.x < o.hi.x && x.y > o.lo.y && x.y < o.hi.y && x.z > o.lo.z && x.z < o.hi.z) ok = false; } }
            check(ok, "nowhere to see a place from", p.name, p.slots[i].name);
        }

        // Walks: from the street to the door, and everywhere inside, empty and full.
        size_t worst = 0; int pool = 0;
        for (int way = 0; way < 4; ++way) {
            const std::vector<HomePlaced> stuff = way ? furnish((HomeKind)k, way - 1) : std::vector<HomePlaced>();
            NyDetail all; all.solids = everything.solids;
            std::vector<NewYork::Solid> mine; for (const HomePlaced& q : stuff) homePlacedSolids(q, mine);
            all.solids.insert(all.solids.end(), mine.begin(), mine.end());
            const float room = p.lift ? 8.0f : 24.0f;
            NyWalker w(city, all, minV(lo, p.street) - Vec3(room, 0, room), maxV(hi, p.street) + Vec3(room, 0, room));
            w.landX = (HomeKind)k == HomeKind::Walkup || (HomeKind)k == HomeKind::Railroad || (HomeKind)k == HomeKind::Penthouse ? ny::kShoreX : -1e9f;
            if ((HomeKind)k == HomeKind::Houseboat || (HomeKind)k == HomeKind::Loft || (HomeKind)k == HomeKind::Brownstone || (HomeKind)k == HomeKind::OverShop || (HomeKind)k == HomeKind::Porch) w.landX = 1e9f;
            const int out = w.flood(p.street);
            check(out > 400, "the pavement before the door leads nowhere", p.name);
            if (p.lift) { check(!w.reached(p.inside), "walked up without the stair", p.name); check(w.flood(p.inside) > 100, "nowhere to stand inside", p.name); }
            for (const HomeSpot& s : p.spots) if (!w.reached(s.at, .45f)) check(false, way ? "furniture bars the way to a spot" : "a spot nobody can reach", p.name, std::to_string((int)s.kind).c_str());
            for (const HomeRoomPlan& r : p.rooms) { bool any = false; for (float x = r.lo.x + .4f; x < r.hi.x; x += .4f) for (float z = r.lo.z + .4f; z < r.hi.z; z += .4f) any = any || w.reached(Vec3(x, r.lo.y, z), .2f); if (!any) check(false, way ? "furniture bars the way to a room" : "a room nobody can enter", p.name, r.name); }
            if (way) for (const HomePlaced& q : stuff) { const HomeSlot& s = p.slots[(size_t)q.slot]; if (homeThing(q.thing).sort == HomeSort::Beds) { Box b; s.box(b.lo, b.hi); check(w.reached(Vec3(.5f * (b.lo.x + b.hi.x), s.at.y, .5f * (b.lo.z + b.hi.z)), 1.65f), "a bed one cannot get to", p.name); } }
            if (!p.lift) { w.flood(p.inside); check(w.reached(p.street), "no way out again", p.name); }

            // What is drawn with the eye in the middle of the home, and the boxes about it.
            mover->set(stuff); mover->update(12.5, 21.0f, mid);
            size_t n = 0; for (const NyPart& q : own.parts) n += trisOf(q); for (const NyModel& m : mover->models) n += trisOf(m.part) * m.at.size();
            worst = std::max(worst, n);
            NewYork with = city; with.addSolids(everything.solids); std::vector<NewYork::Solid> close; for (const Vec3& at : { mid, p.street }) { with.solidsNear(at, city.cfg.solidLoad, close); pool = std::max(pool, (int)(close.size() + mine.size())); }
        }
        check(worst <= 40000, "too many triangles", p.name); check(pool <= city.cfg.solidSlots, "too many boxes for the pool", p.name);
        std::printf("%-20s %2zu slots, %zu rooms; %5zu triangles furnished, %4d boxes of %d within %.0f m\n", p.name, p.slots.size(), p.rooms.size(), worst, pool, city.cfg.solidSlots, city.cfg.solidLoad);

        if (pics) {
            std::vector<NyPart> scene = nyStandIn(city);
            for (const NyPart& q : others.parts) { Vec3 a(1e9f, 1e9f, 1e9f), b(-1e9f, -1e9f, -1e9f); q.bounds(a, b); if (length((a + b) * .5f - mid) < 260 && (q.range == 0 || length((a + b) * .5f - mid) < q.range + 40)) scene.push_back(q); }
            for (const NyPart& q : d.parts) scene.push_back(q);
            const size_t bare = scene.size();
            for (int full = 0; full < 2; ++full) {
                scene.resize(bare);
                mover->set(full ? furnish((HomeKind)k, 2) : std::vector<HomePlaced>()); mover->update(12.5, 21.0f, mid); nyAppendMover(scene, *mover);
                for (size_t v = 0; v < p.views.size(); ++v) {
                    if (full && length(p.views[v].eye - mid) > 25) continue;
                    char f[120]; std::snprintf(f, sizeof f, "build_ny/homes/pic/h%d_%zu%s.bmp", k, v, full ? "f" : ""); nyPicture(scene, p.views[v].eye, p.views[v].look, 72, f);
                }
                if (full) for (size_t i = 0; i < p.slots.size(); ++i) { Vec3 e, t; homeSlotView(p, (int)i, e, t); char f[120]; std::snprintf(f, sizeof f, "build_ny/homes/pic/v%d_%02zu.bmp", k, i); nyPicture(scene, e, t, 72, f); }
                for (size_t r = 0; r < p.rooms.size(); ++r) {       // every room from two corners
                    const HomeRoomPlan& q = p.rooms[r]; const float y = q.lo.y + std::min(1.75f, .9f * (q.hi.y - q.lo.y));
                    for (int c = 0; c < 2; ++c) { const Vec3 e(c ? q.hi.x - .35f : q.lo.x + .35f, y, c ? q.lo.z + .35f : q.hi.z - .35f), t(c ? q.lo.x : q.hi.x, q.lo.y + .6f, c ? q.hi.z : q.lo.z); char f[120]; std::snprintf(f, sizeof f, "build_ny/homes/pic/r%d_%zu%c%s.bmp", k, r, 'a' + c, full ? "f" : ""); nyPicture(scene, e, t, 80, f); }
                }
            }
        }
    }
    if (sheet) {                                                    // twelve to a picture
        const int each = 12; int file = 0; std::vector<NyPart> all; all.reserve(400);
        auto wall = [&] { all.clear(); NyPart b; nymesh::facing(b.of(NySkin::Plaster), Vec3(0, 1, 0), Vec3(-9, 0, -4), Vec3(9, 0, -4), Vec3(9, 0, 9), Vec3(-9, 0, 9), Vec3(.50f, .48f, .44f)); all.push_back(b); };
        wall(); int n = 0; std::string names;
        for (int t = 0; t < homeThings(); ++t) {
            const HomeThing& h = homeThing(t); NyPart part; NyDetail s; drawHomeThing(t, 1 + t % 3, part, s);
            const float big = std::max({ h.w, h.h, h.d }), k = 1.5f / big, x = -4.05f + 1.62f * (float)(n % 6), y = n / 6 ? 0.0f : 1.95f;
            const Quat q = Quat::axisAngle(Vec3(0, 1, 0), h.slots & 1u << (int)HomeSlotKind::Wall ? .25f : .6f);
            const bool flat = h.sort == HomeSort::Rugs; const Quat tip = Quat::axisAngle(Vec3(1, 0, 0), flat ? 1.1f : .0f);
            auto put = [&](SimpleMeshData& m) { for (SimpleVertex& v : m.verts) { v.pos = rotate(tip, rotate(q, v.pos * k)) + Vec3(x, y + (flat ? .6f : 0), 0); v.nrm = rotate(tip, rotate(q, v.nrm)); } };
            for (SimpleMeshData& m : part.skin) put(m); put(part.glow);
            all.push_back(part); names += std::string(h.name) + " | ";
            if (++n == each || t + 1 == homeThings()) { char f[120]; std::snprintf(f, sizeof f, "build_ny/homes/pic/things%d.bmp", file); nyPicture(all, Vec3(0, 2.6f, 8.6f), Vec3(0, 1.55f, 0), 40, f); std::printf("%d: %s\n", file, names.c_str()); names.clear(); ++file; n = 0; wall(); }
        }
    }
    std::printf("%.1f s\n%d failed\n", std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(), failed);
    return failed ? 1 : 0;
}
