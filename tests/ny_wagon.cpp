// The working vehicles of New York as geometry and as pictures: every kind in every
// livery is sound, inside its size and cheap enough, near and far; its pieces move.
//   bash build_ny/part.sh ny_wagon src/world/NyWagon*.cpp   (without NyWagonRender.cpp)
//   build_ny/ny_wagon.exe pictures [first] [count]          writes build_ny/wagon_*.bmp
#include "ny_view.h"
#include "../src/world/NyWagon.h"
#include <cstdlib>
#include <cstring>
#include <string>
using namespace pm;

static int g_failed = 0;
static void check(bool ok, const char* what, float got) {
    if (!ok || got >= 0) std::printf("  %s  %-58s %.3f\n", ok ? "ok  " : "FAIL", what, got);
    g_failed += !ok;
}

static void put(std::vector<NyPart>& out, const NyPart& part, const Mat4& at) {
    NyPart p = part;
    auto move = [&](SimpleMeshData& m) {
        const Vec3 o = transformPoint(at, Vec3());
        for (SimpleVertex& v : m.verts) { v.pos = transformPoint(at, v.pos); v.nrm = normalizeSafe(transformPoint(at, v.nrm) - o, Vec3(0, 1, 0)); }
    };
    for (SimpleMeshData& m : p.skin) move(m);
    move(p.glow);
    out.push_back(std::move(p));
}
static void nearAt(std::vector<NyPart>& out, const WagonModel& m, const WagonState& s) {
    for (const WagonPiece& p : m.pieces) {
        std::vector<Mat4> at;
        poseWagon(p, s, at);
        for (const Mat4& t : at) put(out, p.part, t);
    }
}
static void farAt(std::vector<NyPart>& out, const WagonModel& m, const WagonState& s) {
    put(out, m.whole, wagonAt(s));
    if (!m.farTrailer.empty()) put(out, m.farTrailer, wagonTrailerAt(s));
    for (const WagonPiece& p : m.pieces) {
        if (!p.always) continue;
        std::vector<Mat4> at;
        poseWagon(p, s, at);
        for (const Mat4& t : at) put(out, p.part, t);
    }
}
static WagonState standing(WagonKind k, const Vec3& at, float yaw, float work) {
    WagonState s;
    s.pos = at; s.yaw = yaw; s.work = work; s.steer = -.25f; s.spin = .4f; s.turn = .9f; s.clock = .03f;
    s.lamps = s.brake = s.flash = s.right = s.left = true;
    const Vec3 f(std::sin(yaw), 0, std::cos(yaw));
    s.tpos = at + f * wagon::hitch(k).pin;
    s.tyaw = yaw;
    return s;
}

int main(int argc, char** argv) {
    if (argc > 1 && !std::strcmp(argv[1], "pictures")) {
        const int first = argc > 2 ? std::atoi(argv[2]) : 0, count = argc > 3 ? std::atoi(argv[3]) : kWagonKinds;
        for (int i = first; i < std::min(first + count, kWagonKinds); ++i) {
            const WagonKind k = (WagonKind)i;
            const WagonSize& z = wagonSize(k);
            const bool open = argc > 5;             // both at work
            const int look = argc > 4 ? std::atoi(argv[4]) : i % wagon::kLooks;
            const WagonModel m = makeWagon(k, look);
            // On the left its front and kerb side, on the right its tail and the other side.
            const bool long_ = k == WagonKind::Artic, tows = k == WagonKind::Tow;
            const float len = z.half + (long_ ? 4.1f : tows ? 2.0f : 0.0f), back = long_ ? 4.1f : tows ? 2.0f : 0.0f;
            std::vector<NyPart> n, f;
            for (int side = 0; side < 2; ++side) {
                const float yaw = side ? -.95f : 2.25f;
                const Vec3 at = Vec3(side ? 1.12f * len : -1.12f * len, 0, 0) + Vec3(std::sin(yaw), 0, std::cos(yaw)) * back;
                nearAt(n, m, standing(k, at, yaw, side || open ? 1.0f : 0.0f));
                farAt(f, m, standing(k, at, yaw, side || open ? 1.0f : 0.0f));
            }
            const Vec3 eye(0, .5f * z.high + .75f * len, -4.1f * len), look_(0, .48f * z.high, 0);
            char name[96];
            std::snprintf(name, 96, "build_ny/wagon_%02d_near.bmp", i);
            nyPicture(n, eye, look_, 36.0f, name);
            std::snprintf(name, 96, "build_ny/wagon_%02d_far.bmp", i);
            nyPicture(f, eye, look_, 36.0f, name);
        }
        return 0;
    }
    size_t mostNear = 0, mostFar = 0;
    int faults = 0, slivers = 0;
    float over = 0, under = 1e9f;
    std::string worst;
    for (int i = 0; i < kWagonKinds; ++i)
        for (int look = 0; look < wagon::kLooks; ++look) {
            const WagonKind k = (WagonKind)i;
            const WagonSize& z = wagonSize(k);
            const WagonModel m = makeWagon(k, look);
            std::vector<NyPart> all;
            for (const WagonPiece& p : m.pieces) all.push_back(p.part);
            all.push_back(m.whole); all.push_back(m.farTrailer);
            const NyFaults f = nyCheck(all, false);
            const size_t n = m.nearTris(), a = m.farTris();
            if (look == 0) std::printf("  %-13s near %6zu  far %5zu  pieces %2zu\n", z.name, n, a, m.pieces.size());
            if (f.all() + f.sliver) std::printf("  !! %s %d: normals %d tints %d inside out %d wide %d slivers %d\n", z.name, look, f.nan, f.tint, f.twisted, f.wide, f.sliver);
            if (f.twisted && argc > 1) for (const NyPart& p : all) for (const SimpleMeshData& d : p.skin) for (size_t q = 0; q + 2 < d.idx.size(); q += 3) {
                const SimpleVertex &u = d.verts[d.idx[q]], &v = d.verts[d.idx[q + 1]], &w = d.verts[d.idx[q + 2]];
                if (dot(cross(v.pos - u.pos, w.pos - u.pos), u.nrm) < 0) std::printf("     (%.3f %.3f %.3f) (%.3f %.3f %.3f) (%.3f %.3f %.3f)\n", u.pos.x, u.pos.y, u.pos.z, v.pos.x, v.pos.y, v.pos.z, w.pos.x, w.pos.y, w.pos.z);
            }
            faults += f.all(); slivers += f.sliver;
            if (n > mostNear) mostNear = n;
            if (a > mostFar) mostFar = a;
            // The body is the size the driver was told, and stands on the road.
            for (const NyPart* p : { &m.pieces[0].part, &m.whole }) {
                Vec3 lo(1e9f, 1e9f, 1e9f), hi(-1e9f, -1e9f, -1e9f);
                p->bounds(lo, hi);
                const float o = std::max({ hi.z - z.half, -z.half - lo.z, hi.x - z.wide - .34f, hi.y - z.high });
                if (o > .15f) std::printf("  !! %s reaches z %.2f..%.2f x %.2f y %.2f\n", z.name, lo.z, hi.z, hi.x, hi.y);
                if (o > over) { over = o; worst = z.name; }
                under = std::min(under, lo.y);
                if (p == &m.whole && (std::max(hi.z, -lo.z) < z.half - .22f || hi.y < z.high - .4f)) { std::printf("  !! %s is smaller than it says: z %.2f..%.2f, y %.2f\n", z.name, lo.z, hi.z, hi.y); ++g_failed; }
            }
        }
    check(faults == 0, "normals, tints and winding", (float)faults);
    check(slivers == 0, "no slivers", (float)slivers);
    check(mostNear < 12000, "near model, triangles", (float)mostNear);
    check(mostFar < 1200, "far model, triangles", (float)mostFar);
    check(over < .16f, ("within its size, m over: " + worst).c_str(), over);
    check(under > -.03f, "nothing under the road, m", under);

    // Pieces: the wheels stand on the road whichever way they are turned, a pedalling
    // foot stays on its pedal, and what is off is off.
    float gap = 0, foot = 0;
    int shown = 0;
    for (int i = 0; i < kWagonKinds; ++i) {
        const WagonModel m = makeWagon((WagonKind)i, 0);
        for (float t = 0; t < 6.3f; t += .37f) {
            WagonState s;
            s.turn = t; s.spin = 2 * t; s.steer = .4f * std::sin(t);
            std::vector<Mat4> up, low;
            for (const WagonPiece& p : m.pieces) {
                std::vector<Mat4> at;
                poseWagon(p, s, at);
                if (p.move == WagonMove::Steer || p.move == WagonMove::Roll) {
                    float least = 1e9f;
                    for (const SimpleVertex& v : p.part.skin[(int)NySkin::Metal].verts) least = std::min(least, transformPoint(at[0], v.pos).y);
                    gap = std::max(gap, std::fabs(least));
                }
                if (p.move == WagonMove::Upper) up = at;
                if (p.move == WagonMove::Lower) {
                    for (size_t q = 0; q < at.size(); ++q) {
                        foot = std::max(foot, length(transformPoint(up[q], Vec3(0, -p.bone1, 0)) - transformPoint(at[q], Vec3())));      // the knee is one
                        const float a = p.at[q].phase - t;
                        Vec3 want(p.at[q].pos.x, p.foot.y + p.rise * std::sin(a), p.foot.z + p.reach * std::cos(a));
                        if (p.ground) want.y = std::max(want.y, p.foot.y);
                        foot = std::max(foot, length(transformPoint(at[q], Vec3(0, -p.bone2, 0)) - want));
                    }
                }
                if (p.move == WagonMove::Brake || p.move == WagonMove::FlashA || p.move == WagonMove::Head) shown += (int)at.size();
            }
        }
    }
    check(gap < .02f, "wheels on the road, m", gap);
    check(foot < .03f, "feet on the pedals and the road, m", foot);
    check(shown == 0, "no lamp is lit that is not asked for", (float)shown);
    for (int i = 0; i < 3; ++i) { const NyFaults f = nyCheck({ makeBagPile(i) }, false); check(f.all() + f.sliver == 0 && f.tris < 2600, "a pile of bags, triangles", (float)f.tris); }
    std::printf("%d failed\n", g_failed);
    return g_failed != 0;
}
