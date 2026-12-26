// =============================================================================
//  TradeScene.h - the businesses as they stand in the street: who serves, who waits, what
//  has been put up, what the van has left on the kerb.
//
//  A stand is manned when somebody is on shift there, and shuttered when nobody is. The
//  queue is as long as the hour is good. Customers come along the pavement on their feet
//  from out of sight, wait their turn, are served and walk on; nobody appears in front
//  of the player. Only what is within eighty metres of the eye is thought about.
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include "CityEvents.h"
#include "IncidentsThings.h"
#include "TradeTown.h"
#include "../world/NyTradeThings.h"

namespace pm {

struct TradeLine { std::string text; Vec3 pos; float left = 0; int site = 0; };      // over somebody's head

class TradeScene {
public:
    static constexpr float kFar = 90.0f, kNear = 55.0f;                 // things, people
    void init(IncidentGround* ground, const TradeSites& sites);
    void clear() { m_stand.clear(); m_ready = false; }
    // `work`: the site where the player is serving, -1: none. `waiting`: sites where somebody wants a word.
    void update(float dt, double seconds, const Vec3& eye, const TradeTown& town, int work, const std::vector<int>& waiting);
    void addTo(EventScene& all) const;
    const std::vector<TradePiece>& things() const { return m_things; }
    const std::vector<IncidentPiece>& cars() const { return m_cars; }
    const std::vector<TradeLine>& lines() const { return m_lines; }
    void say(int site, const std::string& text, float seconds);         // whoever serves there, or is first in the queue
    int  people() const { return (int)m_scene.people.size(); }
    struct Park { Vec3 at; float yaw; };
    const std::vector<Park>* parks(int site) const;

private:
    struct Caller { std::vector<Vec3> way; float d = 0, wait = 0; uint32_t seed = 1; int slot = 0; bool leaves = false; Vec3 at; float yaw = 0, walked = 0, settle = 0; bool moves = true; };
    struct Stand { int site = 0; std::vector<Caller> in; std::vector<Park> parks; std::vector<Vec3> ends; float next = 1; bool looked = false, near_ = false; };
    void look(Stand& s, const TradeSpot& spot);
    void callers(Stand& s, const TradeSpot& spot, float dt, int want, bool serving);
    IncidentGround* m_ground = nullptr;
    std::vector<Stand> m_stand;
    EventScene m_scene;
    std::vector<TradePiece> m_things;
    std::vector<IncidentPiece> m_cars;
    std::vector<TradeLine> m_lines;
    TradeRand m_r{ 0x5CE1u };
    bool m_ready = false;
};

} // namespace pm
