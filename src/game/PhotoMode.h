// =============================================================================
//  PhotoMode.h - the world held still, and a camera in the hand.
//
//  The game stops, the player's own camera comes loose and can be carried about: as
//  far as an arm and a ladder would reach, never into a wall. It has a lens, a focus,
//  an aperture and an exposure; the light, the weather, a pose and a face can be asked
//  for. What comes of it is judged: which of the things it was told about are in the
//  frame, in sight and large enough, and how they stand in it. Forty-nine of them
//  make a quest, with up to three stars each.
//
//  It moves nobody and draws only its own panel and frames. What the camera should be
//  is camera(), what the picture should look like is look(): apply() writes that into
//  whatever has fields of the names of PostSettings. Solid things are asked about
//  through one callback, the file is written through another.
//
//      photo.open(feed);
//      each frame while photo.isOpen():
//          photo.frame(ui, feed, input, w, h, dt);
//          view from photo.camera();  photo.look().apply(gfx.postfx().settings());
//
//  Units: metres, radians, hours 0..24. Left handed, yaw 0 looks along +z.
// =============================================================================
#pragma once
#include <functional>
#include <string>
#include <vector>
#include "JobBoardPen.h"

namespace pm {

// ---- what there is to see -----------------------------------------------------------
enum class PhotoKind : int { Landmark = 0, Person, Animal, Vehicle, Train, Boat, Count };
struct PhotoThing {
    PhotoKind kind = PhotoKind::Landmark;
    std::string label;                // as on the map: "Harlan Terminal"; "pigeon", "cab"
    Vec3  pos;                        // its middle
    Vec3  half = Vec3(0.3f, 0.9f, 0.3f);
    std::string doing;                // of a person: "chess", "umbrella", "you"
};

struct PhotoFeed {
    float hour = 12.0f;
    int   sky = 0;                    // WeatherKind, as a number
    float snow = 0.0f;                // 0..1 lying
    Vec3  player;                     // the feet
    Vec3  eye; float yaw = 0, pitch = 0, fov = 1.0f;      // the game's camera as it is let go; fov is the vertical one
    // How much of the way from a to b a ball of radius r can go, 0..1. Null: all of it.
    std::function<float(const Vec3& a, const Vec3& b, float r)> trace;
    // The floor under a point, for the lowest the camera may be. Null: 0.
    std::function<float(const Vec3& p)> floor;
    const std::vector<PhotoThing>* things = nullptr;
};

struct PhotoCamera {
    Vec3  eye;
    float yaw = 0.0f, pitch = 0.0f, roll = 0.0f;
    float mm = 35.0f;                 // of a 24 x 36 frame
    float fovY() const { return 2.0f * std::atan(12.0f / mm); }
    Vec3  forward() const { return Vec3(std::sin(yaw) * std::cos(pitch), std::sin(pitch), std::cos(yaw) * std::cos(pitch)); }
    void  basis(Vec3& right, Vec3& up) const;             // with the roll in them
    // Where a point falls: -1..1 each way, y up. False behind the camera.
    bool  project(const Vec3& p, float aspect, float& x, float& y, float& depth) const;
};

// Names are those of PostSettings, one for one.
struct PhotoLook {
    float exposureComp = 0.0f, contrast = 1.13f, saturation = 1.10f, grain = 0.020f, bloomStrength = 0.055f;
    bool  dof = true;
    float focusDist = 0.0f, focusRange = 9.0f, maxCoc = 0.009f;
    template <class Post> void apply(Post& s) const {
        s.exposureComp = exposureComp; s.contrast = contrast; s.saturation = saturation; s.grain = grain; s.bloomStrength = bloomStrength;
        s.dof = dof; s.focusDist = focusDist; s.focusRange = focusRange; s.maxCoc = maxCoc;
        s.motionBlur = false;                              // nothing moves
    }
};
struct PhotoFilter { const char* name; float exposure, contrast, saturation, grain, bloom; };     // added to, times, times, added, times
const std::vector<PhotoFilter>& photoFilters();
enum class PhotoFrame : int { None = 0, White, Film, Wide, Square, Postcard, Paper, Count };
const char* photoFrameName(PhotoFrame f);
const std::vector<const char*>& photoPoses();              // the game knows them by their place here
const std::vector<const char*>& photoFaces();

// ---- the judge ----------------------------------------------------------------------------
struct PhotoSeen {
    int   thing = -1;                 // of the feed's
    PhotoKind kind = PhotoKind::Landmark;
    std::string label, doing;
    float x = 0, y = 0;               // its middle in the frame, -1..1
    float wide = 0, high = 0;         // what it takes of the frame each way, 0..1
    float whole = 0;                  // how much of it is inside the frame
    float clear = 0;                  // how much of it nothing stands before
    float metres = 0;
};
struct PhotoVerdict {
    std::vector<PhotoSeen> seen;      // the largest first
    int   subject = -1;               // of `seen`: what the picture is of
    float place = 0, level = 0, light = 0, space = 0;     // 0..1: where it stands, the horizon, the hour, the room round it
    int   points = 0;                 // of 100
    std::string title, word;          // "Harlan Terminal, a dog and three people"; one sentence of advice
};
PhotoVerdict judgePhoto(const PhotoFeed& f, const PhotoCamera& c, float aspect);

// A name on the map as a thing with a size. `top`: its height when the game knows it.
PhotoThing photoLandmark(const std::string& label, const Vec3& pos, float top = 0.0f);

struct PhotoSubject { const char* key; const char* title; const char* hint; const char* third; };     // third: what the last star asks
const std::vector<PhotoSubject>& photoSubjects();
// Stars a picture earns for a subject, 0..3.
int photoStars(int subject, const PhotoFeed& f, const PhotoCamera& c, const PhotoVerdict& v);

struct PhotoShot {
    std::string title, file;
    int   points = 0, day = 1, sky = 0, stars = 0;        // stars: the best of those it earned
    float hour = 12.0f;
    int   subject = -1;               // of photoSubjects(), or none
    struct Mark { int kind; float x, y, w, h; };          // for the small picture in the album
    std::vector<Mark> marks;
    float horizon = 0.0f;             // -1..1
};
// The album and the quest: what is kept.
class PhotoAlbum {
public:
    static constexpr int kVersion = 1, kMost = 60;
    std::vector<PhotoShot> shots;     // the newest first
    std::vector<int> stars;           // for each subject
    PhotoAlbum();
    int  found() const, total() const;                     // subjects with a star; stars in all
    std::string save() const;
    bool load(const std::string& text, std::string& error);        // text that is not an album changes nothing
};
// A small picture of what a shot was of, drawn from its marks.
void photoSketch(JobPen& p, const PhotoShot& s, float x, float y, float w, float h);

// ---- the mode itself --------------------------------------------------------------------------
struct PhotoInput {
    DevUIInput ui;                    // up and down pick a line, left and right change it, Enter
    float moveRight = 0, moveUp = 0, moveAhead = 0;        // keys, -1..1
    float lookX = 0, lookY = 0;       // radians, from the mouse, while the look button is held
    float turn = 0;                   // keys that tilt, -1..1
    bool  fast = false;
    bool  snap = false, hide = false, back = false, nextPage = false, reset = false, focusHere = false;
};
enum class PhotoAct : int { None = 0, Snapped, Closed };

class PhotoMode {
public:
    enum class Page : int { Lens = 0, Light, People, Print, Quest, Count };
    static constexpr float kReach = 24.0f, kBall = 0.28f;  // how far from the player; how near a wall

    PhotoAlbum album;
    // Writes what is on the screen under a name without a folder; false when it could not.
    std::function<bool(const std::string& name)> save;
    int day = 1;                      // for the back of the picture

    void open(const PhotoFeed& f);
    void close() { m_open = false; }
    bool isOpen() const { return m_open; }
    PhotoAct frame(DevUI& ui, const PhotoFeed& f, const PhotoInput& in, float w, float h, float dt);

    const PhotoCamera& camera() const { return m_cam; }
    PhotoLook look() const;
    const PhotoVerdict& verdict() const { return m_verdict; }
    // What the game is asked for: -1 leaves it as it was.
    float hour() const { return m_hour; }
    int   sky() const { return m_sky; }
    int   pose() const { return m_pose; }
    int   face() const { return m_face; }
    bool  playerShown() const { return m_player; }
    bool  hidden() const { return m_hidden || m_shutter > 0; }     // nothing but the frame is drawn: also while a picture is taken
    Page  page() const { return m_page; }
    std::vector<JobMark>* trace = nullptr;

private:
    void  move(const PhotoFeed& f, const PhotoInput& in, float dt);
    void  shoot(const PhotoFeed& f, float aspect);
    void  panel(JobPen& p, const PhotoFeed& f, const PhotoInput& in, float dt);
    void  quest(JobPen& p, const PhotoInput& in, float x, float y, float w, float h);
    void  paint(JobPen& p) const;                          // the frame round the picture, the grid
    void  told(JobPen& p) const;                           // the verdict on the last one

    bool  m_open = false, m_hidden = false, m_player = true, m_auto = true, m_judged = false;
    Page  m_page = Page::Lens;
    PhotoCamera m_cam, m_first;
    Vec3  m_home;
    int   m_line = 0, m_top = 0;
    float m_stop = 2.8f, m_focus = 0.0f, m_exposure = 0.0f;            // the aperture; 0: focus on the middle
    int   m_filter = 0, m_grid = 1;
    PhotoFrame m_frame = PhotoFrame::None;
    float m_hour = -1.0f;
    int   m_sky = -1, m_pose = 0, m_face = 0;
    int   m_shutter = 0;                                    // frames until the picture is written
    float m_told = 0.0f, m_flash = 0.0f, m_mx = -1.0f, m_my = -1.0f, m_since = 0.0f;
    int   m_earned = -1, m_earnedStars = 0, m_number = 0;
    bool  m_wrote = true;
    PhotoVerdict m_verdict;
};

} // namespace pm
