// =============================================================================
//  nav_path.cpp - does a body actually go around the crate?
//
//  WalkNet already routes people along pavements. This is the other half:
//  a raster over XZ, A* around boxes, a follower that does not corner every
//  cell. Everything measured here is a number.
//
//  Build (from the repo root, inside a VS x64 developer prompt):
//      cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /c tests\nav_path.cpp ^
//         /Fobuild\tobj\nav_path.obj
//      cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /c src\game\Nav.cpp ^
//         /Fobuild\tobj\Nav_mod.obj
//      cl /nologo build\tobj\nav_path.obj build\tobj\Nav_mod.obj ^
//         /Fe:build\nav_path.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include "../src/game/Nav.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-52s got %.3f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-52s %.3f\n", what, got);
}

static NavGrid makeYard() {
    NavGrid g;
    g.init(Vec3(-1, 0, -1), 1.0f, 12, 12);
    return g;
}

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);

    // -------------------------------------------------------- empty yard ----
    {
        std::printf("[open ground]\n");
        NavGrid g = makeYard();
        check(g.nx() == 12 && g.nz() == 12, "12 x 12 cells", (double)g.nx());
        check(g.blocked() == 0, "fresh grid is open", (double)g.blocked());

        NavPath p;
        const bool ok = g.findPath(Vec3(0.5f, 0, 0.5f), Vec3(9.5f, 0, 0.5f), p, false);
        check(ok, "open yard finds a path", ok ? 1.0 : 0.0);
        check(p.count() >= 2, "at least start and goal", (double)p.count());
        check(lengthXZ(p.pts.front() - Vec3(0.5f, 0, 0.5f)) < 0.01f,
              "first point is the start", lengthXZ(p.pts.front() - Vec3(0.5f, 0, 0.5f)));
        check(lengthXZ(p.pts.back() - Vec3(9.5f, 0, 0.5f)) < 0.01f,
              "last point is the goal", lengthXZ(p.pts.back() - Vec3(9.5f, 0, 0.5f)));
        check(p.length() < 11.5f, "open path is near the straight 9 m", p.length());
    }

    // ----------------------------------------------------- same cell --------
    {
        std::printf("[already there]\n");
        NavGrid g = makeYard();
        NavPath p;
        check(g.findPath(Vec3(3.2f, 0, 3.1f), Vec3(3.4f, 0, 3.2f), p),
              "same cell still returns a path", p.count() > 0 ? 1.0 : 0.0);
        check(p.length() < 0.5f, "and it is short", p.length());
    }

    // ----------------------------------------------------- wall + gap -------
    {
        std::printf("[wall with a door]\n");
        NavGrid g = makeYard();
        // A wall down x = 5, one cell open at z = 8.
        for (int z = 0; z < 12; ++z) {
            if (z == 8) continue;
            g.setWalkable(5, z, false);
        }
        NavPath p;
        const bool ok = g.findPath(Vec3(1.5f, 0, 2.5f), Vec3(9.5f, 0, 2.5f), p, false);
        check(ok, "a door in the wall is a path", ok ? 1.0 : 0.0);
        bool throughDoor = false;
        bool throughWall = false;
        for (int i = 0; i < p.count(); ++i) {
            int ix = 0, iz = 0;
            g.worldToCell(p.pts[(size_t)i], ix, iz);
            if (ix == 5 && iz == 8) throughDoor = true;
            if (ix == 5 && iz != 8) throughWall = true;
        }
        check(throughDoor, "the path uses the open cell", throughDoor ? 1.0 : 0.0);
        check(!throughWall, "and never a blocked one", throughWall ? 1.0 : 0.0);
        check(p.length() > 11.0f, "the detour is longer than 9 m", p.length());
    }

    // ----------------------------------------------------- closed room ------
    {
        std::printf("[sealed room]\n");
        NavGrid g = makeYard();
        for (int z = 2; z <= 6; ++z) {
            g.setWalkable(2, z, false);
            g.setWalkable(6, z, false);
        }
        for (int x = 2; x <= 6; ++x) {
            g.setWalkable(x, 2, false);
            g.setWalkable(x, 6, false);
        }
        NavPath p;
        const bool ok = g.findPath(Vec3(4.2f, 0, 4.2f), Vec3(9.5f, 0, 9.5f), p);
        check(!ok, "a sealed room cannot reach the yard", ok ? 1.0 : 0.0);
        check(p.empty(), "and the path stays empty", (double)p.count());
    }

    // ----------------------------------------------------- no corner cut ----
    {
        std::printf("[no corner cut]\n");
        NavGrid g = makeYard();
        // Two blocked cells sharing a corner: the diagonal between the open
        // cells that touch that corner must not be taken.
        g.setWalkable(4, 4, false);
        g.setWalkable(5, 5, false);
        check(!g.lineClear(4, 5, 5, 4),
              "LOS refuses the blocked corner",
              g.lineClear(4, 5, 5, 4) ? 1.0 : 0.0);
        check(g.lineClear(3, 4, 3, 6),
              "LOS still walks a free column",
              g.lineClear(3, 4, 3, 6) ? 1.0 : 0.0);
    }

    // ----------------------------------------------------- stamp box --------
    {
        std::printf("[stamp]\n");
        NavGrid g = makeYard();
        g.stampBox(Vec3(5.5f, 1.0f, 5.5f), Vec3(1.4f, 1.0f, 1.4f), 0.0f);
        check(g.blocked() >= 4, "a crate paints several cells", (double)g.blocked());
        check(!g.walkable(5, 5), "the cell under the crate is shut",
              g.walkable(5, 5) ? 1.0 : 0.0);

        NavGrid kerb = makeYard();
        kerb.stampSolid(Vec3(5.5f, 0.08f, 5.5f), Vec3(1.4f, 0.08f, 1.4f), 0.35f);
        check(kerb.blocked() == 0, "a kerb is not a wall", (double)kerb.blocked());

        NavGrid roof = makeYard();
        roof.stampSolid(Vec3(5.5f, 4.0f, 5.5f), Vec3(1.4f, 0.4f, 1.4f), 0.35f);
        check(roof.blocked() == 0, "a high roof is walked under", (double)roof.blocked());

        NavGrid far = makeYard();
        far.stampBox(Vec3(80.0f, 1.0f, 80.0f), Vec3(2, 1, 2), 0.0f);
        check(far.blocked() == 0, "a box off the grid does not paint the rim",
              (double)far.blocked());
    }

    // ----------------------------------------------------- around a crate ---
    {
        std::printf("[around a crate]\n");
        NavGrid g = makeYard();
        g.stampSolid(Vec3(5.5f, 1.0f, 5.5f), Vec3(1.6f, 1.0f, 1.6f), 0.35f);
        NavPath raw, sm;
        const bool a = g.findPath(Vec3(1.2f, 0, 5.5f), Vec3(9.5f, 0, 5.5f), raw, false);
        const bool b = g.findPath(Vec3(1.2f, 0, 5.5f), Vec3(9.5f, 0, 5.5f), sm,  true);
        check(a && b, "both raw and smoothed find a way", (a && b) ? 1.0 : 0.0);
        check(raw.length() > 8.2f, "the raw path is longer than the gap", raw.length());
        check(sm.count() <= raw.count(), "smoothing never adds corners",
              (double)sm.count());
        bool hitCrate = false;
        for (int i = 0; i < sm.count(); ++i) {
            int ix = 0, iz = 0;
            if (g.worldToCell(sm.pts[(size_t)i], ix, iz) && !g.walkable(ix, iz))
                hitCrate = true;
        }
        check(!hitCrate, "smoothed waypoints stay on open cells", hitCrate ? 1.0 : 0.0);
    }

    // ----------------------------------------------------- closest open -----
    {
        std::printf("[closest walkable]\n");
        NavGrid g = makeYard();
        g.setWalkable(3, 3, false);
        int ix = -1, iz = -1;
        check(g.closestWalkable(Vec3(3.4f, 0, 3.4f), ix, iz, 3),
              "a blocked start snaps to a neighbour", ix >= 0 ? 1.0 : 0.0);
        check(!(ix == 3 && iz == 3), "and that neighbour is not the blocked cell",
              (ix == 3 && iz == 3) ? 1.0 : 0.0);
    }

    // ----------------------------------------------------- follower ---------
    {
        std::printf("[follow]\n");
        NavPath p;
        p.pts.push_back(Vec3(0, 0, 0));
        p.pts.push_back(Vec3(4, 0, 0));
        p.pts.push_back(Vec3(4, 0, 6));
        NavFollow f;
        f.lookAhead = 1.5f;
        f.arriveR = 0.4f;
        f.waypointR = 0.5f;
        f.setPath(p);
        check(!f.arrived(), "a fresh path is not arrived", f.arrived() ? 1.0 : 0.0);

        Vec3 pos(0.1f, 0, 0.0f);
        const Vec3 d0 = f.steer(pos);
        check(d0.x > 0.7f && std::fabs(d0.z) < 0.5f,
              "first steer is along +X", d0.x);

        // Walk the polyline the way a body would.
        for (int i = 0; i < 400 && !f.arrived(); ++i) {
            const Vec3 d = f.steer(pos);
            if (lengthXZ(d) < 1e-5f) break;
            pos += d * 0.08f;
        }
        check(f.arrived(), "the follower reaches the end", f.arrived() ? 1.0 : 0.0);
        check(lengthXZ(pos - Vec3(4, 0, 6)) < 0.7f,
              "and it is standing on the goal", lengthXZ(pos - Vec3(4, 0, 6)));
        check(f.remaining(pos) < 0.8f, "remaining collapses at the end",
              f.remaining(pos));
    }

    // ----------------------------------------------------- empty follow -----
    {
        std::printf("[empty follow]\n");
        NavFollow f;
        const Vec3 d = f.steer(Vec3(1, 0, 1));
        check(lengthXZ(d) < 1e-6f, "no path is a zero steer", lengthXZ(d));
        check(f.arrived(), "and it reports arrived", f.arrived() ? 1.0 : 0.0);
    }

    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
