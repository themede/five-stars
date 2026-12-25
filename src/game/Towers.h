// =============================================================================
//  Towers.h - the twelve towers while the game runs: which storeys there are, what of
//  them is solid, lit and drawn, the lifts, and everybody and everything in them.
//
//  main.cpp gives it the player and the clock once a frame and takes back what the player
//  got (money, health, a word for the journal). Outside, away from all twelve, update() is
//  a dozen comparisons and nothing is kept.
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include "../world/StandTops.h"
#include "CityEvents.h"
#include "Interior.h"
#include "TowerAccess.h"
#include "TowerAlarm.h"
#include "TowerDoings.h"
#include "TowerFolk.h"
#include "TowerPage.h"
#include "TowerRender.h"
#include "TowerTalk.h"

namespace pm {

struct TowerFeed {
    float  dt = 0, hour = 12;
    double seconds = 0;
    int    day = 0, cash = 0;
    float  health = 100;
    std::vector<std::string> news;                             // what happens in the city today, for the papers
    Vec3   player, eye, fwd;
    float  yaw = 0, speed = 0;
    bool   afoot = true, press = false, held = false;           // F went down; F is down
    bool   wait = false;                                       // for pictures: everything there at once
};
// What came of it, once a frame.
struct TowerGive {
    int   cash = 0;
    float health = 0, hours = 0;
    bool  trespass = false, theft = false;                     // for the police: somebody saw it
    bool  moved = false;                                       // the player is somewhere else now
    Vec3  to;
    float yaw = 0;
    std::vector<std::string> notes;
};

class Towers {
public:
    void init(const NyTiles& tiles);
    void update(Renderer& gfx, const TowerFeed& f);
    void draw(Renderer& gfx, bool depthOnly, const Vec3& eye) { m_render.draw(gfx, depthOnly, eye); }
    void release() { m_render.release(); m_store.forget(); }
    TowerGive take() { TowerGive g = std::move(m_give); m_give = TowerGive(); return g; }

    // ---- where the player is ----
    bool inside() const { return m_tower >= 0; }
    int  tower() const { return m_tower; }
    int  storey() const { return m_storey; }
    const Room* room() const { return m_inRoom ? &m_room : nullptr; }
    const char* roomName() const { return m_room.name; }

    // ---- what a body stands on and runs into ----
    // Changes when the solids round the player do: refreshPool has to run again.
    uint32_t version() const { return m_version; }
    void solids(const Vec3& at, std::vector<NewYork::Solid>& near_) const;       // takes the tower's own out, puts the storeys' in
    const StandTops* tops() const { return m_tower >= 0 ? &m_tops : nullptr; }
    bool rides(const Vec3& p, float& floor) const;               // in a lift: its floor
    void movers(std::vector<EventSolid>& out) const;             // walls and doors of the lifts, by the player
    // The lamps of the storey instead of the street's; false: outside.
    bool lights(Renderer& gfx, const Vec3& eye) const;

    // ---- F and the page ----
    bool offer(char* line, size_t n) const;
    TowerPage& page() { return m_page; }
    void answer(int line);                                     // a line of the page was chosen
    // Straight there, for a picture or a test: tower, storey, room (-1: the lift lobby).
    bool visit(int tower, int storey, int room, Vec3& at, float& yaw);
    // A room by its name ("Typing pool"), on the storey or, for -1, on the first that has one.
    bool named(int tower, int& storey, const std::string& name, int& room);

    // A bad day by name, for a picture or a test: fire, cut, stuck, bell. Also: ride and panel put the
    // player into a lift, hoist before the cradle or the hoist of the storey.
    void bad(const std::string& what);
    // Smoke, flames' light, bells, the hum of the place, and the lift's chime.
    void scene(EventScene& out) const;
    // Through the telescope: the eye is somewhere else.
    bool view(Vec3& eye, Vec3& target, float& fov) const { return m_doings.view(eye, target, fov); }
    // Out of the corner of a lift, turned as the view is: a car is too small to follow anybody about in.
    bool cabView(float yaw, float pitch, Vec3& eye, Vec3& target, float& fov) const;
    void overlay(DevUI& ui, float w, float h) const { m_doings.draw(ui, w, h); }
    void people(const Vec3& eye, std::vector<EventPerson>& out) const;
    // Two men and a bucket on the front of a tower, from eight to four in dry hours: where they hang now.
    bool cleaners(int tower, float hour, double seconds, TowerDraw::Cradle& at) const;
    std::vector<TowerWord> words(const Vec3& ear) const { std::vector<TowerWord> w; m_folk.words(ear, w); return w; }

    const TowerStore&  store() const { return m_store; }
    TowerLifts&        lifts() { return m_lifts; }
    TowerFolk&         folk() { return m_folk; }
    TowerAccess&       access() { return m_access; }
    TowerAlarm&        alarm() { return m_alarm; }
    TowerDoings&       doings() { return m_doings; }
    const TowerRender& render() const { return m_render; }

private:
    void where(const TowerFeed& f);
    void solidsChanged();
    void doors(const TowerFeed& f);
    void openPanel(int car);
    void openAsk();
    void happen(const TowerFeed& f);                           // the talk, the alarm, what he does: after everybody has moved
    TowerAccessFeed asking() const;
    TowerTalkFeed talking() const;
    TowerFloor* here() { return m_tower >= 0 ? m_store.get(m_tower, m_storey) : nullptr; }

    TowerStore  m_store;
    TowerRender m_render;
    TowerLifts  m_lifts;
    TowerPage   m_page;
    TowerFolk   m_folk;
    TowerAccess m_access;
    TowerAlarm  m_alarm;
    TowerDoings m_doings;
    TowerTalk   m_talk;
    int         m_roomAt = -1;               // the place he stands in, of the storey's own list
    bool        m_press = false;             // asked for by bad(): for a picture of a page
    float       m_pressIn = 0;               // ... or in so many seconds, when he stands where he has been put
    float       m_chime = 0;
    Vec3        m_chimeAt;
    TowerFeed   m_in;
    TowerGive   m_give;
    int   m_tower = -1, m_storey = -1;       // where the player's feet are
    int   m_car = -1;                        // ... and which lift he stands in
    int   m_eyeTower = -1, m_eyeStorey = -1;
    bool  m_eyeStair = false;
    Room  m_room;
    char  m_roomName[40] = "";
    bool  m_inRoom = false;
    std::vector<uint32_t> m_solidIds;        // the storeys the solids were made of
    int   m_band = 0;
    uint32_t m_version = 1;
    StandTops m_tops;
};

} // namespace pm
