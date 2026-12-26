// The cars of New York: that every one is a car - right way out, smooth, the size it says,
// inside its budget, standing on its wheels - and pictures of them all.
//   bash build_ny/cars/run.sh ny_cars src/world/NyCars*.cpp [-- pictures]
#include "ny_cars_view.cpp"
#include <chrono>
#include <string>
using namespace pm;

static int g_checks = 0, g_failed = 0;
static bool g_where = false;           // argument "where": print the places met from behind
static void check(bool ok, const std::string& what, double got) {
    ++g_checks;
    if (!ok) ++g_failed;
    if (!ok || what[0] != '.') std::printf("  %s  %-66s %.3f\n", ok ? "ok  " : "FAIL", what.c_str(), got);
}

// The first thing a ray meets among some meshes: how far, and whether its front is seen.
struct Hit { float t = 1e9f; bool front = true; int mesh = -1; };
static Hit cast(const std::vector<const SimpleMeshData*>& ms, const Vec3& o, const Vec3& d) {
    Hit h;
    for (size_t k = 0; k < ms.size(); ++k)
        for (size_t i = 0; i + 2 < ms[k]->idx.size(); i += 3) {
            const Vec3 &a = ms[k]->verts[ms[k]->idx[i]].pos, e1 = ms[k]->verts[ms[k]->idx[i + 1]].pos - a, e2 = ms[k]->verts[ms[k]->idx[i + 2]].pos - a;
            const Vec3 p = cross(d, e2);
            const float det = dot(e1, p);
            if (std::fabs(det) < 1e-9f) continue;
            const Vec3 s = o - a;
            const float u = dot(s, p) / det;
            if (u < 0 || u > 1) continue;
            const Vec3 q = cross(s, e1);
            const float v = dot(d, q) / det, t = dot(e2, q) / det;
            if (v < 0 || u + v > 1 || t < 0 || t >= h.t) continue;
            h = { t, dot(cross(e1, e2), d) < 0, (int)k };
        }
    return h;
}

static void geometry() {
    size_t bytes = 0;
    double slowest = 0, all = 0;
    for (int id = 0; id < kNyCars; ++id)
        for (int look = 0; look < kNyCarLooks; ++look)
            for (int lod = 0; lod < kNyCarLods; ++lod) {
                const auto t0 = std::chrono::steady_clock::now();
                const NyCarModel m = makeNyCar((NyCarId)id, lod, look);
                const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
                slowest = std::max(slowest, ms);
                all += ms;
                const NyCarInfo& f = nyCarInfo((NyCarId)id);
                const std::string tag = "." + std::string(f.name) + " lod " + std::to_string(lod) + " look " + std::to_string(look) + ": ";
                if (!look) std::printf("%s%-10s %5zu", lod ? "  " : "", lod ? "" : f.name, m.tris());
                if (!look) std::printf("(%zu %zu %zu %zu)", m.paint.idx.size() / 3, m.trim.idx.size() / 3, m.gloss.idx.size() / 3, m.wheels.idx.size() / 3);
                if (!look && lod == 2) std::printf("\n");
                static const size_t top[3] = { 8000, 1600, 400 }, low[3] = { 2600, 480, 110 };
                check(m.tris() < top[lod] && m.tris() > low[lod], tag + "triangles", (double)m.tris());
                std::vector<const SimpleMeshData*> solid{ &m.paint, &m.trim, &m.gloss, &m.wheels }, parts = solid;
                for (const SimpleMeshData& p : m.pane) parts.push_back(&p);
                for (const SimpleMeshData& p : m.shard) parts.push_back(&p);
                for (const SimpleMeshData& p : m.lit) parts.push_back(&p);
                parts.push_back(&m.wheel);
                int bad = 0, twisted = 0, tint = 0;
                Vec3 lo(9, 9, 9), hi(-9, -9, -9);
                for (size_t k = 0; k < parts.size(); ++k) {
                    const SimpleMeshData& q = *parts[k];
                    bytes += q.verts.size() * sizeof(SimpleVertex) + q.idx.size() * 4;
                    for (const SimpleVertex& v : q.verts) {
                        bad += !std::isfinite(v.pos.x + v.pos.y + v.pos.z + v.uv[0] + v.uv[1]) || std::fabs(length(v.nrm) - 1) > .02f;
                        tint += std::max({ v.col.x, v.col.y, v.col.z }) > 1.01f || std::min({ v.col.x, v.col.y, v.col.z }) < 0;
                        if (k < 4 && (k != 2 || v.pos.y < f.high)) { lo = minV(lo, v.pos); hi = maxV(hi, v.pos); }
                    }
                    for (size_t i = 0; i + 2 < q.idx.size(); i += 3) {
                        const SimpleVertex &a = q.verts[q.idx[i]], &b = q.verts[q.idx[i + 1]], &c = q.verts[q.idx[i + 2]];
                        const Vec3 n = cross(b.pos - a.pos, c.pos - a.pos);
                        if (length(n) > 1e-6f) twisted += dot(n, a.nrm) < 0 || dot(n, b.nrm) < 0 || dot(n, c.nrm) < 0;
                    }
                }
                check(bad == 0, tag + "numbers and normals", bad);
                check(twisted == 0, tag + "normals on the seen side", twisted);
                check(tint == 0, tag + "colours", tint);
                check(lo.y > -.01f && lo.y < .03f, tag + "stands on the road", lo.y);
                const bool racked = look == 1, box = f.sort == NyCarSort::Lorry || f.sort == NyCarSort::Tall;
                check(hi.y > f.high - (f.sort == NyCarSort::Open ? .09f : .062f) && hi.y < f.high + (racked ? .75f : f.sort == NyCarSort::Cab ? .20f : .08f) + (box ? .1f : 0), tag + "height", hi.y - f.high);
                check(std::fabs(hi.z - lo.z - f.len) < .36f, tag + "length", hi.z - lo.z - f.len);
                check(hi.x < .5f * f.wide + .30f && hi.x > .5f * f.wide - .06f, tag + "width", hi.x - .5f * f.wide);
                // From outside, wherever one stands, the first face met shows its front.
                std::vector<const SimpleMeshData*> seen = solid;
                if (!lod) for (const SimpleMeshData& p : m.pane) seen.push_back(&p);
                int rays = 0, back = 0, soft = 0, edges = 0;
                for (int i = 0; i < 260; ++i) {
                    const float a = 2.39996f * (float)i, h = .25f + 3.0f * (float)(i % 13) / 13.0f;
                    const Vec3 eye(7 * std::cos(a), h, 7 * std::sin(a)), at(.7f * f.wide * (.5f - (float)(i % 7) / 6.0f), .25f + (f.high - .35f) * (float)(i % 11) / 10.0f, f.len * .92f * (.5f - (float)(i % 17) / 16.0f));
                    const Hit q = cast(seen, eye, normalize(at - eye));
                    if (q.t > 1e8f) continue;
                    ++rays;
                    back += !q.front && q.mesh < 4;
                    if (!q.front && q.mesh < 4 && g_where) { const Vec3 w = eye + normalize(at - eye) * q.t; std::printf("%s mesh %d at %.2f %.2f %.2f\n", tag.c_str(), q.mesh, w.x, w.y, w.z); }
                }
                check((double)back / rays < (lod == 2 ? .024 : .022), tag + "faces met from behind, share", (double)back / rays);
                // Rounded: most edges of the paintwork are shaded across.
                for (size_t i = 0; i + 2 < m.paint.idx.size(); i += 3) {
                    const SimpleVertex &p = m.paint.verts[m.paint.idx[i]], &b = m.paint.verts[m.paint.idx[i + 1]], &c = m.paint.verts[m.paint.idx[i + 2]];
                    const Vec3 n = normalize(cross(b.pos - p.pos, c.pos - p.pos));
                    for (const SimpleVertex* v : { &p, &b, &c }) { ++edges; soft += dot(n, v->nrm) < .99995f; }
                }
                if (!lod) check(soft > edges * 45 / 100, tag + "corners with a rounded shade, share", (double)soft / edges);
                if (lod < 2) {
                    size_t least = 1u << 20;
                    for (const SimpleMeshData& p : m.lit) least = std::min(least, p.idx.size() / 3);
                    check(least >= 2, tag + "every lamp can shine", (double)least);
                    check(m.headAt[1].z > .3f * f.len && m.tailAt[1].z < -.3f * f.len && m.headAt[1].x > .2f, tag + "lamps at the ends", m.headAt[1].z);
                }
                for (const Vec3& w : m.wheelAt) check(std::fabs(w.y - f.wheel) < 1e-4f && std::fabs(std::fabs(w.x) + .5f * .15f - f.track) < .18f, tag + "hubs", w.x);
            }
    std::printf("%d models, two looks, three levels: %.1f MB of meshes, %.0f ms to make them all, the slowest %.1f ms\n", kNyCars, (double)bytes / 1048576.0, all, slowest);
    check(bytes < 60u << 20, "all of them, MB", (double)bytes / 1048576.0);
    check(kNyCars >= 24, "models", kNyCars);
    // Different: no two share a length, a height and a wheelbase.
    int twins = 0;
    for (int a = 0; a < kNyCars; ++a) for (int b = a + 1; b < kNyCars; ++b) {
        if ((NyCarId)b == NyCarId::Spare) continue;                                  // borrowed: a place for one more of the game's own
        const NyCarInfo &p = nyCarInfo((NyCarId)a), &q = nyCarInfo((NyCarId)b);
        twins += std::fabs(p.len - q.len) < .05f && std::fabs(p.high - q.high) < .03f;
    }
    check(twins == 0, "pairs of the same size", twins);
    const NyCarModel one = makeNyCar(NyCarId::Halden, 0, 1), two = makeNyCar(NyCarId::Halden, 0, 1);
    check(one.paint.verts.size() == two.paint.verts.size() && !memcmp(&one.paint.verts[0], &two.paint.verts[0], one.paint.verts.size() * sizeof(SimpleVertex)), "the same twice running", 0);
    SimpleMeshData merged;
    appendNyCar(merged, one, matFromQuatPos(Quat::rotY(1), Vec3(5, 0, 5)), Vec3(1, 0, 0));
    check(merged.idx.size() == one.paint.idx.size() + one.trim.idx.size() + one.gloss.idx.size() + one.wheels.idx.size(), "merged whole", (double)merged.idx.size() / 3);
    for (const SimpleMeshData& p : { makeNyCarClamp(), makeNyCarTicket(), makeNyCarCrumbs() }) check(!p.idx.empty() && p.idx.size() < 3 * 700, "loose thing, triangles", (double)p.idx.size() / 3);
}

static void pictures(int look, int lod, int from, int to) {
    static std::vector<NyCarModel> keep;
    keep.clear();
    keep.reserve(64);
    const int cols = 3, rows = 3, w = 560, h = 330;
    for (int page = from / 9; page * 9 < to; ++page) {
        for (int view = 0; view < 3; ++view) {
            carview::Canvas c(cols * w, rows * h);
            for (int i = 0; i < 9; ++i) {
                const int id = page * 9 + i;
                std::vector<carview::Item> items;
                std::vector<carview::Shade> shades;
                const int x = i % cols * w, y = i / cols * h;
                Vec3 eye(3, 1.6f, 6), at(0, .7f, 0);
                if (id < kNyCars) {
                    keep.push_back(makeNyCar((NyCarId)id, lod, look));
                    const NyCarInfo& f = nyCarInfo((NyCarId)id);
                    carview::addCar(items, shades, keep.back(), Mat4::identity(), f.paint[look]);
                    const float d = f.len * .86f + f.high * .55f;
                    at.y = .45f * f.high;
                    eye = view == 0 ? Vec3(.60f * d, 1.55f, .86f * d) : view == 1 ? Vec3(1.18f * d, 1.0f, .02f) : Vec3(-.58f * d, 1.75f, -.86f * d);
                }
                carview::shoot(c, x, y, x + w, y + h, items, shades, eye, at, 38);
            }
            char name[64];
            std::snprintf(name, sizeof name, "cars_%d_l%d_%d_%s.bmp", look, lod, page, view == 0 ? "front" : view == 1 ? "side" : "rear");
            c.save(name);
        }
    }
}
static void portrait(int id, int look, int broken) {
    carview::Canvas c(1500, 900);
    std::vector<carview::Item> items;
    std::vector<carview::Shade> shades;
    static NyCarModel m;
    m = makeNyCar((NyCarId)id, 0, look);
    const NyCarInfo& f = nyCarInfo((NyCarId)id);
    carview::addCar(items, shades, m, Mat4::identity(), f.paint[look], broken);
    const float d = f.len * .92f + f.high * .5f;
    carview::shoot(c, 0, 0, 750, 450, items, shades, Vec3(.55f * d, 1.5f, .80f * d), Vec3(0, .42f * f.high, .1f), 42);
    carview::shoot(c, 750, 0, 1500, 450, items, shades, Vec3(-.50f * d, 1.6f, -.80f * d), Vec3(0, .42f * f.high, -.1f), 42);
    carview::shoot(c, 0, 450, 750, 900, items, shades, Vec3(2.1f, 1.55f, f.axleF + .9f), Vec3(.3f, .7f, f.axleF - .6f), 60);
    carview::shoot(c, 750, 450, 1500, 900, items, shades, Vec3(1.7f, 1.65f, -.5f), Vec3(-.2f, .75f, .5f), 60);
    c.save("portrait.bmp");
}

int main(int argc, char** argv) {
    if (argc > 1 && std::string(argv[1]) == "one") { portrait(std::atoi(argv[2]), argc > 3 ? std::atoi(argv[3]) : 0, argc > 4 ? std::atoi(argv[4]) : 0); return 0; }
    if (argc > 1 && std::string(argv[1]) == "all") { pictures(argc > 2 ? std::atoi(argv[2]) : 0, argc > 3 ? std::atoi(argv[3]) : 0, 0, kNyCars); return 0; }
    g_where = argc > 1 && std::string(argv[1]) == "where";
    geometry();
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed != 0;
}
