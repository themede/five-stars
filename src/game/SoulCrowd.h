// =============================================================================
//  SoulCrowd.h - when many of them want the same thing.
//
//  Somebody is run over at a corner. Forty people hear of it, and of those a dozen are
//  angry enough, or were fond enough of him, to stand at that corner the next evening.
//  Nobody has put a protest on the calendar: it comes when enough people believe the
//  same thing and mind it, and nobody comes who has not heard.
//
//      Vigil      where somebody has died: quiet, heads down, a word about who it was
//      Protest    against what keeps happening at a place, or a firm that throws people out
//      Watch      a street that has had enough of the player, or of shooting: they stand together at a door
//      Feast      a wedding, a rescue: people who are glad about the same thing
//
//  One of them leads, and calls; the others answer. They stand in half circles where there
//  is pavement. When it is over they go on with their day, and have it to tell.
//
//  And whoever stands about anywhere makes way for those who carry somebody.
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include "SoulTalk.h"

namespace pm {

enum class SoulCause : uint8_t { Vigil = 0, Protest, Watch, Feast, Count };
const char* soulCauseName(SoulCause c);

struct SoulGathering {
    SoulCause cause = SoulCause::Vigil;
    SoulTale  tale = SoulTale::Killed;
    int    root = -1;                    // the fact it is about; -1: none, somebody has called it by hand
    int    place = -1, lead = kSoulNobody, whom = kSoulNobody;
    Vec3   at, face = Vec3(0, 0, 1);     // where the one who leads stands, and which way he looks
    double from = 0.0, to = 0.0;
    std::string about;                   // what there is on the signs
    std::vector<int> members;            // who mean to come
    bool   called = false, over = false;
    int    came = 0;                     // the most there were at once
    // in the street
    struct Slot { Vec3 at; int soul = -1; double since = 0.0; bool there = false; };
    std::vector<Slot> slots;
    double next = 0.0;                   // the next call
    int    verse = 0;
};

struct SoulCrowdFeed {
    double seconds = 0.0;
    Vec3   player;
    float  rain = 0.0f;
    bool   quiet = false;
    std::vector<Vec3> movers, movesTo;   // who has to get through, and to where
};

class SoulCrowd {
public:
    void init(SoulCity& city, SoulTalk& talk, const MindsNet& net, uint32_t seed = 0xC20Du);
    void update(const SoulCrowdFeed& f, float dt);
    const std::vector<ChatOrder>& orders() const { return m_orders; }
    const std::vector<SoulGathering>& gatherings() const { return m_all; }
    // Now, here: for a story, a test, a picture. Those near who would come do.
    int   call(SoulCause c, SoulTale t, const Vec3& at, int whom = kSoulNobody, float hours = 3.0f);
    struct Counts { int causes = 0, called = 0, came = 0, ways = 0, chants = 0; } counts;

private:
    void  causes();
    float minds_(int soul, SoulCause c, const SoulBelief& b, const SoulFact& f) const;     // how much it is to them
    bool  layOut(SoulGathering& g);
    void  street(SoulGathering& g, float dt);
    void  chant(SoulGathering& g);
    void  makeWay();
    void  order(const SoulNear& n, ChatDo what, const Vec3& at, float seconds, float pace, float room);
    float roll() { m_rng ^= m_rng << 13; m_rng ^= m_rng >> 17; m_rng ^= m_rng << 5; return (float)(m_rng >> 8) / 16777216.0f; }

    SoulCity* m_city = nullptr;
    SoulTalk* m_talk = nullptr;
    const MindsNet* m_net = nullptr;
    SoulCrowdFeed m_f;
    uint32_t m_rng = 1, m_number = 0;
    std::vector<SoulGathering> m_all;
    std::vector<ChatOrder> m_orders;
    std::vector<int> m_done;             // roots that have had theirs
    double m_look = -1e9;
};

} // namespace pm
