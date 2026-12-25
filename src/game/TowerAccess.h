// =============================================================================
//  TowerAccess.h - who may be where, and what comes of it when the player may not.
//
//  Rooms have a zone. A pass from the desk is good for the storeys it names until the
//  evening, a badge comes with a job, a key opens a door. Where the player has none of
//  them it takes somebody to see him: first a question, then a call downstairs, then a
//  guard who walks him to the street, and for whoever runs from the guard the police.
//  Nothing happens to somebody nobody sees.
// =============================================================================
#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "TowerFolk.h"
#include "TowerStore.h"

namespace pm {

enum class TowerMood : uint8_t { Calm = 0, Watched, Asked, Called, Escort };

struct TowerAccessFeed {
    float dt = 0, hour = 12;
    int   day = 0;
    Vec3  player;
    float speed = 0;
    int   tower = -1, storey = -1, room = -1, car = -1;
    bool  afoot = true, alarm = false, dark = false;
};
struct TowerAccessGive {                     // what the game has to do
    bool out = false;                        // put him on the pavement
    bool police = false;                     // he ran from a guard
    std::string note;
};

class TowerAccess {
public:
    TowerAccessGive update(const TowerAccessFeed& f, TowerStore& store, TowerFolk& folk);

    // ---- what he carries ----
    void pass(int tower, int storey, int day);
    void badge(int tower, int day) { m_badge = tower; m_badgeDay = day; }
    void key(int tower, int storey, int door, int day, int nights);        // a room taken, a door opened by its owner
    void askKey(int tower, int storey, int day, int nights) { m_wanted = { tower, storey, -1, day + nights }; }      // the door is chosen once the storey is there
    void unlock(int tower, int storey, int door);                          // forced, or by somebody inside: until the storey is made anew
    bool mayBe(int tower, int storey, int room, TowerZone zone, int day) const;
    bool hasKey(int tower, int storey, int door, int day) const;
    bool hasPass(int tower, int day) const;
    bool banned(int tower, int day) const { return m_banned == tower && m_banDay == day; }
    // Where his room is, for the desk to say; false: he has none.
    bool myRoom(int tower, int day, int& storey, std::string& number) const;

    // ---- the talk ----
    TowerMood mood() const { return m_mood; }
    bool asked() const { return m_mood == TowerMood::Asked || (m_mood == TowerMood::Called && m_guard != 0); }
    // His answers: 0 the pass, 1 a name from the board, 2 "I am lost", 3 "none of your business", 4 a note folded small.
    // Returns money spent.
    int  answer(int which, int cash, const TowerAccessFeed& f, TowerFolk& folk);
    std::vector<std::pair<int, std::string>> answers(const TowerAccessFeed& f, int cash) const;
    const std::string& question() const { return m_question; }
    void crime(float how) { m_heat = std::min(1.5f, m_heat + how); }       // caught at something worse than walking
    float heat() const { return m_heat; }
    void calm();

private:
    struct Key { int tower = -1, storey = -1, door = -1, until = -1; char number[24] = ""; };
    TowerOne* witness(const TowerAccessFeed& f, const TowerFloor& s, TowerFolk& folk, float& weight) const;
    void open(TowerStore& store, int day);
    std::vector<Key> m_keys, m_forced;
    Key  m_wanted;
    std::vector<Key> m_passes;
    int  m_badge = -1, m_badgeDay = -1, m_banned = -1, m_banDay = -1;
    TowerMood m_mood = TowerMood::Calm;
    float m_heat = 0, m_since = 0, m_grace = 0, m_reach = 0, m_repath = 0;
    int   m_lies = 0, m_lieStorey = -1;
    uint32_t m_who = 0, m_guard = 0;
    int   m_at = -1;                         // the tower all this is about
    std::string m_question;
};

} // namespace pm
