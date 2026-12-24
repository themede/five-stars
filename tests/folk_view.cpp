// folk_view.cpp - pictures of every pose the folk know, to be looked at.
//   bash build_ny/part.sh folk_view src/game/Folk{Body,PoseStand,PoseSit,PoseWork,Gait,Props}.cpp src/anim/...
//   build_ny/folk_view.exe [first act] [seed] [time]
#include "folk_draw.h"
#include "folk_fit.h"
#include "../src/game/FolkGait.h"
#include <cstdlib>
using namespace pm;
using namespace pm::nymesh;

int main(int argc, char** argv) {
    const int first = argc > 1 ? std::atoi(argv[1]) : -1;
    const uint32_t seed = argc > 2 ? (uint32_t)std::atoi(argv[2]) : 3u;
    const float t0 = argc > 3 ? (float)std::atof(argv[3]) : 5.0f;
    FolkMesh mesh[2];
    if (!mesh[0].load("assets/character/ped_man/resident.mesh") || !mesh[1].load("assets/character/ped_woman/resident.mesh")) { std::printf("no mesh\n"); return 1; }
    FolkProps props;
    const int per = 6;
    for (int sheet = 0; sheet * per < kFolkActs; ++sheet) {
        if (first >= 0 && first / per != sheet) continue;
        std::vector<NyPart> parts(1);
        NyPart& g = parts[0];
        box(g.of(NySkin::Plaster), Vec3(0, -0.05f, 2), Vec3(8, 0.05f, 6), Vec3(.30f, .30f, .30f));
        for (int k = 0; k < per * 2; ++k) {
            const int a = sheet * per + k % per;
            if (a >= kFolkActs) continue;
            const FolkAct act = (FolkAct)a;
            const FolkFit fit = folkFitFor(act);
            FolkWho who;
            who.seed = seed * 77u + (uint32_t)a; who.scale = k % 2 ? 0.93f : 1.0f; who.pair = 9; who.role = 0;
            FolkPose p;
            folkPose(act, t0 + (k >= per ? 3.0f : 0.0f), who, fit, p);
            // Front row three quarters on, the row behind and above from the side.
            const Mat4 at = folkPlace(Vec3(-3.9f + 1.55f * (float)(k % per), k >= per ? 2.15f : 0.0f, k >= per ? 2.0f : 0.0f), k >= per ? HALF_PI + 0.15f : PI - 0.45f);
            mesh[k % 2].draw(g, p, at, Vec3(.42f, .16f, .12f) * (k % 2 ? 1.0f : 1.4f));
            mesh[0].things(g, p, at, props);
            NyPart stage;
            const Vec3 grey(.33f, .33f, .36f);
            if (k >= per) box(stage.of(NySkin::Plaster), Vec3(0, -0.02f, 0), Vec3(.7f, .02f, .7f), Vec3(.30f, .30f, .30f));
            if (folkSits(act) && act != FolkAct::Buckets) box(stage.of(NySkin::Plaster), Vec3(0, fit.seat - 0.03f, -0.05f), Vec3(.21f, .03f, .20f), grey);
            if (act == FolkAct::Kneel) box(stage.of(NySkin::Plaster), Vec3(0, fit.seat * 0.5f, -0.10f), Vec3(.25f, fit.seat * 0.5f, .14f), grey);
            if (fit.table > 0) box(stage.of(NySkin::Plaster), Vec3(0, fit.table - 0.02f, fit.tableAt + 0.20f), Vec3(.35f, .02f, .20f), grey);
            if (act == FolkAct::Lean) box(stage.of(NySkin::Plaster), Vec3(0, 0.95f, -fit.wall - 0.03f), Vec3(.35f, .95f, .03f), grey);
            if (act == FolkAct::Strap) rod(stage.of(NySkin::Metal), Vec3(-.4f, fit.hold.y, fit.hold.z), Vec3(.4f, fit.hold.y, fit.hold.z), .016f, .016f, grey);
            if (act == FolkAct::Pole) rod(stage.of(NySkin::Metal), Vec3(fit.hold.x, 0, fit.hold.z), Vec3(fit.hold.x, 2.05f, fit.hold.z), .016f, .016f, grey);
            FolkMesh::append(g, stage, at);
            if (k < per) std::printf("%s  ", folkActName(act));
        }
        char file[64];
        std::snprintf(file, sizeof(file), "build_ny/folk_%d.bmp", sheet);
        nyPicture(parts, Vec3(0, 2.6f, -13.0f), Vec3(0, 1.98f, 0), 22.5f, file);
        std::printf("-> %s\n", file);
    }
    if (first >= 0) return 0;
    // A walk from the side, a tenth of a second between the figures, and up a stair.
    struct Way : FolkFeet::Floor {
        bool stairs = false;
        float under(float, float z, float) const override { return stairs ? 0.16f * clampf(std::floor((z - 2.0f) / 0.30f), 0.0f, 30.0f) : 0.0f; }
    } way;
    std::vector<NyPart> parts(1);
    for (int row = 0; row < 2; ++row) {
        way.stairs = row == 1;
        FolkWho who;
        who.seed = 12;
        FolkFeet feet;
        feet.place(Vec3(), 0, 1, who.seed);
        Vec3 pos;
        for (int k = 0; k < 60 * 5; ++k) {
            const float v = std::min(1.2f, (float)k / 50.0f) * (row ? 0.55f : 1.0f);
            pos.z += v / 60.0f; pos.y = way.under(0, pos.z, 0);
            feet.step(1.0f / 60.0f, pos, 0, Vec3(0, 0, v), way);
            if (k < 180 || k % 8) continue;
            const int n = (k - 180) / 8;
            FolkStride st;
            feet.stride(st);
            FolkPose p;
            folkWalk(st, row ? FolkCarry::Bag : (FolkCarry)(n % 8), (float)k / 60.0f, who, p);
            // Seen from its left, drawn side by side.
            const Vec3 shift(-5.2f + 0.74f * (float)n, row ? 2.6f : 0.0f, row ? 2.0f : 0.0f);
            const Mat4 at = folkPlace(Vec3(shift.x, shift.y + feet.at().y - pos.y, shift.z), HALF_PI);
            mesh[0].draw(parts[0], p, at, Vec3(.42f, .16f, .12f));
            mesh[0].things(parts[0], p, at, props);
            for (int s = -3; s <= 3; ++s) {
                const float z = pos.z + 0.1f * (float)s, y = way.under(0, z, 0) - pos.y;
                box(parts[0].of(NySkin::Plaster), shift + Vec3(0.1f * (float)s, y - 0.02f, 0), Vec3(0.05f, 0.02f, 0.25f), Vec3(.3f, .3f, .3f));
            }
        }
    }
    nyPicture(parts, Vec3(0, 2.6f, -13.0f), Vec3(0, 1.98f, 0), 22.5f, "build_ny/folk_walk.bmp");
    return 0;
}
