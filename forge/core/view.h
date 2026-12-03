// view.h - the one viewer: renders a draft (draft.h) through the game's own
// renderer, so what the forge shows is what the game shows, from a fixed list
// of shots, and lays the shots and the check tiles out on ONE contact sheet.
//
// Fixed shots and fixed light are the point: two runs of the same recipe give
// the same sheet, so a change can be judged by comparing two sheets.
//
// The sheet's shots: the recipe's own, or five framed from the bounds (front
// three quarter, front, side, back three quarter, close-up), then always the
// same four: against the light, night (moon and one lamp), 15 metres away at
// the level of detail the game shows from there, and the data shot with the
// gameplay data drawn in lines (collision cyan, kerb edges yellow, action
// points green with the way the person faces, sockets as red/green/blue axes).
#pragma once
#include "atlas.h"
#include "thing.h"
#include "image.h"

enum { kDay = 0, kBacklit = 1, kNight = 2 };
struct ViewShot { std::string name; int pose; float yaw, pitch, dist, fy, fov; float fx = 0, fz = 0; bool overlay = false; int light = kDay; int lod = 0; };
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
    int width = 1000, height = 1250;                    // asked for; the screen may give less
    int poses = 1;
    std::function<void(int pose, ViewPose&)> pose;
    std::vector<ViewShot> shots;                        // none: framed from the bounds
    bool hasFocus = false; Vec3 focus;                  // where the close-up looks (default: upper front of the bounds)
};
// The five framing shots for the box [lo,hi] (the thing faces +Z); `aspect` is
// the window's width over height.
std::vector<ViewShot> autoShots(const Vec3& lo, const Vec3& hi, float aspect, float fov = 30, const Vec3* focus = nullptr);
// The whole list for a sheet: `own` (or autoShots), then backlit, night, 15 m, data.
std::vector<ViewShot> sheetShots(const std::vector<ViewShot>& own, const Vec3& lo, const Vec3& hi, float aspect, bool hasThing, const float lodDist[3], int levels, const Vec3* focus);
// Stage scale that keeps a thing of this size inside the backdrop.
float stageFor(const Vec3& lo, const Vec3& hi);

struct Draft;
class Viewer {
public:
    Viewer(); ~Viewer();
    bool open(const std::string& title, int width, int height, std::string& error);
    void close();
    bool load(const Draft& d, std::string& error);       // replaces what is shown
    int width() const; int height() const;
    // Renders one shot until it has settled and reads it back. False if the window was closed.
    bool shot(const ViewShot& s, Image& out, int frames = 16);
    // One frame of the live view: left mouse orbits, right mouse pans, wheel
    // zooms, 1-9 jump to the sheet's shots, L cycles day / against the light /
    // night, D shows the data. `status` lines go top left, `errors` in red over
    // the picture. Returns false when the window closes; `key` gets a key the
    // caller handles (R rebuild, S sheet now, Esc), else 0.
    bool frame(const std::vector<std::string>& status, const std::vector<std::string>& errors, int* key);
    void setShots(const std::vector<ViewShot>& s);       // what 1-9 jump to
    // The window as it was last drawn, text included (for agents, who cannot see it).
    bool grab(Image& out);
private:
    struct Impl; Impl* m;
};

// The sheet: shots, then the draft's tiles, captions, then the head lines, the
// numbers, the check lines (coloured by level) and the knobs.
Image sheetImage(const Draft& d, const std::vector<std::string>& names, const std::vector<Image>& renders, const std::vector<std::string>& head);
// Triangles of a draft's pose 0, every atlas (for the wire tile).
struct Soup;
void draftSoup(const Draft& d, int level, Soup& out);
