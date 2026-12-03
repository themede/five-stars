// view.h - the one viewer: renders the built pieces through the game's own
// renderer (so what the forge shows is what the game shows), from a fixed list
// of shots, and writes every shot plus ONE contact sheet with them all.
//
// Fixed shots and fixed light are the point: two runs of the same recipe give
// the same sheet, so a change can be judged by comparing two sheets.
//
// A recipe that gives no shots gets autoShots: the thing framed from its bounds
// from eight sides, the last one with its gameplay data drawn over it in lines
// (collision cyan, kerb edges yellow, action points green with the way the
// person faces, sockets as red/green/blue axes).
#pragma once
#include "atlas.h"
#include "thing.h"

struct ViewShot { std::string name; int pose; float yaw, pitch, dist, fy, fov; float fx = 0, fz = 0; bool overlay = false; };
// How each atlas's pieces are placed for one pose: skinned by bone matrices, or
// rigid in a frame (o + x*p.x + y*p.y + z*p.z). With no pose function every
// atlas is rigid where it was built.
struct ViewPose {
    std::vector<Mat4> bones;
    bool rigid[kMaxAtlases] = {};
    Vec3 o[kMaxAtlases], x[kMaxAtlases], y[kMaxAtlases], z[kMaxAtlases];
};
struct ViewSetup {
    std::string title = "forge";
    int width = 1000, height = 1250;
    int atlases = 1;
    std::vector<std::string> mapDirs;                   // one folder of maps per atlas
    int poses = 1;
    std::function<void(int pose, ViewPose&)> pose;
    std::vector<ViewShot> shots;
    int only = -1;                                      // render just this shot
    std::string sheet = "sheet.png";                    // contact sheet path
    std::vector<std::string> notes;                     // lines under the tiles
    const ThingData* thing = nullptr;                   // drawn in overlay shots
    float stage = 1;                                    // floor, backdrop and shadow range scale
};
// Eight shots that frame the box [lo,hi] (the thing faces +Z): front three
// quarter, front, side, back three quarter, back, top, low, and the data shot.
// `aspect` is the window's width over height.
std::vector<ViewShot> autoShots(const Vec3& lo, const Vec3& hi, float aspect, float fov = 30);
// Stage scale that keeps a thing of this size inside the backdrop.
float stageFor(const Vec3& lo, const Vec3& hi);
// Opens the window, renders, writes <shot name>.bmp per shot and the sheet.
// Returns 0 on success; on failure writes the reason to `log`.
int runViewer(const ViewSetup& s, FILE* log);
