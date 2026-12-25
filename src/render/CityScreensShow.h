// =============================================================================
//  CityScreensShow.h - what is on: adverts, trailers, news, scores, notices.
//
//  A programme is a function that paints one moment of itself. It keeps nothing
//  between two calls, so a screen may be painted late, twice or not at all, and a
//  picture of ten past nine is the same every time it is asked for.
//
//  Which one a screen shows is worked out from the clock as well (scheduler at the
//  end): each kind of place has its own mixture, no two screens beside each other
//  run the same thing, and a trailer for grown-ups is not on at noon.
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include "CityScreensPaint.h"

namespace pm {

// What the game tells the screens. Anything left empty is made up by the programmes.
struct CityScreensFeed {
    double seconds = 0;                        // a clock that only runs forward
    float  hour = 12;                          // of the day, 0..24
    int    day = 0;                            // since the story began
    float  celsius = 16, rain = 0, wind = 3;   // rain 0..1, wind in m/s
    bool   snow = false;
    std::vector<std::string> news;             // headlines, newest first
    std::string notice;                        // something everybody ought to know now
};

namespace cityscreen {

// The three proportions a screen can have; a programme says which it was made for.
enum Shape : int { Wide = 1, Tall = 2, Band = 4, Strip = 8 };      // 16:9, 9:16, 16:1, 8:3
enum class Sort : int { Advert, Show, News, Sport, Public, Art };

struct Scene {
    Canvas& c;
    float t, len;                              // seconds into it, and how long it runs
    const CityScreensFeed& feed;
    int   turn;                                // how many times this screen has been round: for variety
    float in(float from, float over = .5f) const { return saturate((t - from) / over); }       // 0 before, 1 after
    float out(float over = .5f) const { return saturate((len - t) / over); }
    // On between two moments, soft at both ends.
    float during(float a, float b, float soft = .3f) const { return std::min(saturate((t - a) / soft), saturate((b - t) / soft)); }
    int   hh() const { return (int)feed.hour % 24; }
    int   mm() const { return (int)(feed.hour * 60.0f) % 60; }
    float ss() const { return std::fmod(feed.hour * 3600.0f, 60.0f); }
};

struct Listing {
    const char* name;                          // for the test and for whoever looks for it
    Sort  sort;
    int   shapes;
    float len;
    void (*paint)(const Scene&);
    float from = 0, to = 24;                   // only at these hours; may run over midnight
};
const std::vector<Listing>& listings();

// The pieces of the list, one for each file of programmes.
void listFashion(std::vector<Listing>&);
void listTable(std::vector<Listing>&);         // food and drink
void listGoods(std::vector<Listing>&);
void listStage(std::vector<Listing>&);         // films, plays, concerts
void listCity(std::vector<Listing>&);          // news, weather, scores, notices
void listBands(std::vector<Listing>&);

// Where a screen hangs decides what it carries.
enum class Spot : int { Square, Shop, Shelter, Subway, Taxi, Count };
struct Slot { int listing, turn; float t; int before; float change; };     // `before` is fading out while change < 1
Slot whatIsOn(Spot spot, int shape, int screen, const CityScreensFeed& feed);
// Paints a screen as it is now, the change from the last programme included. `spare` is as large as `c`.
void paintNow(Canvas& c, Canvas& spare, const Slot& s, const CityScreensFeed& feed);
std::string clockText(float hour, bool blink);

// ---- things several programmes draw -----------------------------------------
// Name over a line, the way an advert ends. `y` is the middle of the block.
void lockup(Canvas& c, float x, float y, float width, const char* name, const char* line, Look face, const Vec3& ink, float in);
void bottle(Canvas& c, float x, float y, float high, const Vec3& glass, const Vec3& label, float fill = 1);     // stands on y
// radians from hanging straight down
struct Pose { float lean = 0, head = 0, armL = .2f, armR = -.2f, foreL = .1f, foreR = -.1f, legL = .1f, legR = -.1f, shinL = 0, shinR = 0; };
// A person of `high`, feet at y, in flat colour.
void figure(Canvas& c, float x, float y, float high, const Pose& p, const Vec3& skin, const Vec3& top, const Vec3& legs, bool skirt = false);
void skyline(Canvas& c, float base, float high, const Vec3& col, uint32_t seed, float shift = 0, const Vec3* windows = nullptr);

} // namespace cityscreen
} // namespace pm
