// =============================================================================
//  TowerDoings.h - what F does at a place in a tower.
//
//  Three sorts of thing. A moment: one stands there for some seconds and something comes of
//  it. A page: choices, sums and riddles (TowerPuzzles.h). A hand: a mark runs along a bar
//  and F has to fall inside the bright part, for rivets, seams, presses and dumb-bells.
//  Money and health go back through TowerDid; whoever ought not to do it is told on.
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include "TowerAccess.h"
#include "TowerAlarm.h"
#include "TowerFolk.h"
#include "TowerPage.h"
#include "TowerPuzzles.h"

namespace pm {

struct TowerDoingFeed {
    float  dt = 0, hour = 12;
    double seconds = 0;
    int    day = 0, cash = 0;
    float  health = 100;
    Vec3   player;
    float  yaw = 0, speed = 0;
    bool   press = false, held = false;
    int    tower = -1, storey = -1, room = -1;
    std::vector<std::string> news;           // what happens in the city today
};
struct TowerDid {
    int   cash = 0;
    float health = 0, hours = 0;
    bool  theft = false, damage = false;     // for the police, if somebody saw it
    std::vector<std::string> notes;
};

struct TowerDeed;
class TowerDoings {
public:
    // The thing within reach, null: none. A door's bell and its lock count as things.
    const TowerDo* at() const { return m_near >= 0 ? &m_copy : nullptr; }
    bool offer(char* line, size_t n) const;
    TowerDid update(const TowerDoingFeed& f, TowerStore& store, TowerFolk& folk, TowerAccess& access, TowerAlarm& alarm, TowerPage& page);
    void answer(int line, TowerPage& page, TowerFolk& folk, TowerAccess& access, TowerAlarm& alarm, TowerStore& store);
    void leave();                            // the player has gone away, or Escape

    // The figures of the safe on this storey, for whoever talks too much; false: there is none.
    bool safeOn(const TowerFloor& s, int day, int code[3]) const;
    bool busy() const { return m_kind != Kind::None; }
    // The bar, the moment, the words under them.
    void draw(DevUI& ui, float w, float h) const;
    // Through a telescope, or down from a cradle.
    bool view(Vec3& eye, Vec3& target, float& fov) const;
    bool extinguisher() const { return m_foam > 0; }
    bool spraying() const { return m_foam > 0 && m_spray; }
    // The window cleaners' cradle and the hoist: a floor that moves.
    struct Lift { int tower = -1; bool out = false; Vec3 at, face; float y0 = 0, y1 = 0; int way = 0; };
    const Lift& cradle() const { return m_cradle; }
    bool aboard() const { return m_aboard; }
    void cradleWay(int way) { m_cradle.way = way; }
    void cradleOut() { m_aboard = false; m_cradle.way = 0; m_aboardFor = 0; }

private:
    enum class Kind { None, Moment, Hand, Page };
    void begin(const TowerDo& d, const TowerDoingFeed& f, TowerStore& store, TowerFolk& folk, TowerAccess& access, TowerAlarm& alarm, TowerPage& page);
    void moment(const char* text, float seconds, const char* after, float health = 0, int cash = 0);
    void hand(const char* text, int rounds, float speed, float wide, int each);
    void desk(TowerPage& page, TowerAccess& access);
    void vend(TowerPage& page, int id);
    void computer(TowerPage& page, int id);
    void market(TowerPage& page);
    void mail(TowerPage& page);
    void safe(TowerPage& page);
    void story(TowerPage& page);
    void lawCase(TowerPage& page);
    void order(TowerPage& page);
    void service(TowerPage& page);
    void sights(TowerPage& page);
    void read(TowerPage& page, const TowerDo& d);
    void knock(const TowerDo& d, TowerStore& store, TowerFolk& folk, TowerAccess& access);
    uint32_t place(int id) const { return (uint32_t)(m_in.tower * 7919 + m_in.storey * 131 + id * 17 + m_in.day * 977 + 3); }

    TowerDoingFeed m_in;
    TowerDid  m_did;
    TowerDo   m_copy;
    int       m_near = -1, m_door = -1;
    Kind      m_kind = Kind::None;
    TowerAct  m_act = TowerAct::Read;
    int       m_id = 0;
    const TowerDeed* m_deed = nullptr;
    std::string m_text, m_after;
    float     m_time = 0, m_whole = 1, m_health = 0;
    int       m_cash = 0;
    int       m_round = 0, m_rounds = 0, m_hits = 0, m_each = 0;
    float     m_mark = 0, m_speed = 1, m_wide = .2f, m_at = .5f, m_flash = 0;
    bool      m_hit = false;
    TowerSafe   m_safe;
    int         m_dial[3] = { 0, 0, 0 }, m_dialAt = 0;
    TowerMarket m_market;
    int         m_marketDay = -1;
    TowerMail   m_mail;
    TowerCase   m_case;
    TowerOrder  m_order;
    int         m_orders = 0, m_served = 0;
    float       m_show = 0;
    TowerStory  m_story;
    std::vector<uint32_t> m_done;            // what can be done once a day: the safe, the paper, a case
    float     m_foam = 0;
    bool      m_spray = false;
    bool      m_view = false;
    Vec3      m_viewAt, m_viewTo;
    float     m_viewFov = .2f;
    Lift      m_cradle;
    float     m_aboardFor = 0;                                  // seconds he has stood in it
    bool      m_aboard = false;
    uint32_t  m_waiter = 0;
    int       m_waiterStep = 0;
    float     m_waiterIn = 0;
    std::string m_tray;
    float     m_trayHealth = 0;
};

// The words on boards, memos, logs, cards and screens: by the kind of house, what it is and which.
std::string towerWords(int tower, int storey, int id, uint32_t seed);
const char* towerLeaf(const std::string& prompt, uint32_t seed);        // what is written on the thing itself; null if it is just some paper
// A thing to do that has its own outcome: a while that passes, or strokes to be timed.
struct TowerDeed {
    const char* prompt;
    bool        hand;                        // timed strokes; else it only takes a while
    const char* doing;                       // null: the prompt itself
    float       length;                      // seconds, or strokes
    const char *good, *poor;
    float       health;
    int         cash;                        // paid once, or for each good stroke
};
const TowerDeed* towerDeed(const std::string& prompt);
int towerDeeds(const TowerDeed*& first);     // all of them, for the test
std::string towerMemo(TowerKind kind, uint32_t seed, int day);

} // namespace pm
