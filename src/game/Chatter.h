// =============================================================================
//  Chatter.h - what goes on in the heads of the light people, and what they say.
//
//  Folk (Folk.h) puts three hundred people on the pavements who walk, wait and lean.
//  This gives those near the player a character, a mood and a memory, tells them
//  what happens round them, and decides who says something, who stops, who runs,
//  who rings the police and who only films it.
//
//      Chatter        the minds, the events, the talk; knows no renderer and no Folk
//      ChatterWords   some two thousand lines and the choice among them
//      ChatterWay     how to get to a place, in words, by the streets that are there
//      ChatterBody    carries the orders out on Folk's people, from outside
//      ChatterScreen  words over heads, and the small menu of what one can say
//
//      each frame:  chatPeople(street, folk, list);  chat.update(feed, dt);
//                   body.update(street, chat.orders(), dt);  screen.draw(...)
//
//  Only a few talk at once, and a line that has been heard is not heard again for a
//  long time: when there is nothing new to say, nobody says anything.
//  Units: metres, seconds, hours 0..24.
// =============================================================================
#pragma once
#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>
#include "../core/Math.h"
#include "ChatterWords.h"

namespace pm {

class ChatterWay;

// Somebody Folk shows, as far as this needs to know them.
struct ChatPerson {
    uint32_t key = 0, life = 0;        // together: one person, for as long as they are there
    Vec3     pos;                      // the feet
    float    yaw = 0.0f, high = 1.75f; // how tall
    bool     woman = false;
    bool     walks = false, sits = false, calls = false, umbrella = false, works = false;
    uint32_t pair = 0;                 // two who stand and talk share it; 0: nobody
    int      role = 0;                 // ... and are 0 and 1
    float    speed = 0.0f;
};

// What can happen. Up to `Rain` the player's own doings, found out here from the
// feed; the rest is told by whoever knows (Chatter::happened).
enum class ChatWhat : int {
    Bump = 0, Stare, Rush, Block, Gun, Rain, Famous,
    Shot, Fist, Crash, Siren, Horn, PavementCar, Down, Music, Police, Count
};
constexpr int kChatWhats = (int)ChatWhat::Count;

// What somebody is told to do. Folk needs to know nothing of it: ChatterBody.h.
enum class ChatDo : int {
    None = 0,
    Look,                              // turn the head, and the body when it is far round
    Stop,                              // stand still, facing the target
    StepAside,                         // one pace away from the target, then stand
    Hurry,                             // on their way, faster, for as long as it lasts
    Flee,                              // along the pavement away from the target, or through a door
    Duck,                              // down, arms over the head
    HandsUp,
    Call,                              // stand and telephone
    Film,                              // stand and hold the phone up at the target
    Gather,                            // walk to within a few metres of the target and look
    HelpUp,                            // go to the target and bend down to it
    Listen,                            // stay and nod to the music
    Count
};
struct ChatOrder {
    uint32_t key = 0, life = 0;
    ChatDo   what = ChatDo::None;
    Vec3     target;
    float    seconds = 0.0f;           // for how long, counted from `since`
    float    pace = 1.0f;              // m/s, for those who move
    float    room = 0.0f;              // Gather, HelpUp: how near they go
    double   since = 0.0;
    uint32_t number = 0;               // a new order has a new one
};

// Somebody has rung the police and got to the end of the sentence.
struct ChatReport {
    ChatWhat what = ChatWhat::Shot;
    Vec3     where;                    // what they saw, and where
    Vec3     caller;
    float    size = 1.0f;
    bool     player = false;           // it was the player's doing
    std::string words;
};

// Something said, for as long as it is to be read.
enum class ChatTone : int { Plain = 0, Loud, Quiet, Phone, Cry, Answer };
struct ChatSpeech {
    uint32_t key = 0, life = 0;
    std::string text;
    ChatTone tone = ChatTone::Plain;
    Vec3     head;                     // follows the speaker
    float    age = 0.0f, lasts = 3.0f;
    float    carry = 14.0f;            // metres it can be heard
    int      line = -1;                // which of the words; -1: put together on the spot
    float    away = 0.0f;              // from the player
};

enum class ChatAsk : int { Way = 0, Greet, Compliment, Insult, Bye, Count };

struct ChatFeed {
    double seconds = 0.0;              // the clock everything is counted by; never runs back
    int    day = 0;
    float  hour = 12.0f;
    float  rain = 0.0f, snow = 0.0f;   // 0..1
    float  degrees = 15.0f, wind = 1.0f;
    Vec3   player, velocity;           // his feet
    Vec3   look = Vec3(0, 0, 1);       // where he looks: the view's direction
    bool   afoot = true;               // on his feet among them
    bool   armed = false, aiming = false;     // a gun in the hand; pointed
    bool   quiet = false;              // a story speaks, a menu is up: nobody begins anything
    int    stars = 0;                  // of the wanted level
    float  known = 0.0f;               // 0 nobody .. 1 everybody has seen his picture
    const std::vector<ChatPerson>* people = nullptr;
    // What the city has heard of: PhoneFacts ("cab.done" 5, "story.rosa" 1), and
    // "event.<kind>" 1 while something of CityEvents is on. May be null.
    const std::map<std::string, int>* facts = nullptr;
};

class Chatter {
public:
    void init(uint32_t seed = 0xC4A7u, const ChatterWay* way = nullptr);
    // Something happened that the feed does not show. `size` 0..1.
    // `player`: it was his doing. `who`: the key of somebody it happened to, or 0.
    void happened(ChatWhat what, const Vec3& pos, float size = 1.0f, bool player = false, uint32_t who = 0);
    void update(const ChatFeed& f, float dt);

    const std::vector<ChatOrder>&  orders() const { return m_orders; }
    const std::vector<ChatSpeech>& speech() const { return m_speech; }
    bool takeReport(ChatReport& r);

    // ---- speaking to somebody ----
    // The one he could speak to now: near, and in front of him. 0: nobody.
    uint32_t offered() const { return m_offered; }
    uint32_t speakingTo() const { return m_partner; }
    bool     speaking() const { return m_partner != 0; }
    void     speakTo(uint32_t key);
    void     hold() { m_partnerAt = m_f.seconds; }           // it is not over: somebody else is putting the words in their mouth
    void     leave();                                        // ... and now it is; they go on without a word
    // Whoever has things of their own to say (SoulTalk.h) does not chat from the book.
    std::function<bool(uint32_t key)> elsewhere;
    // `place`: for Way, a number of ChatterWay::places().
    void     ask(ChatAsk what, int place = -1);
    // Where the answer to the last question for the way really leads, for the map.
    bool     takeWay(Vec3& to, std::string& name);

    struct Mind {
        uint32_t key = 0, life = 0, seed = 1;
        ChatType type = ChatType::Office;
        bool   woman = false;
        float  temper = 0.0f;          // -1 sour .. 1 sunny
        float  nerve = 0.5f;           // 0 jumps at a horn .. 1 has seen it all
        float  hurry = 0.3f, nosy = 0.5f, kind = 0.5f, joker = 0.0f;
        float  fear = 0.0f, anger = 0.0f;                    // now; both die down
        float  stared = 0.0f, blocked = 0.0f;
        int    bumps = 0, talks = 0, insults = 0;
        uint32_t noticed = 0;          // bits of ChatWhat
        double at[kChatWhats];         // when last
        double spoke = -1e9, seen = 0.0, until = 0.0, turned = -1e9, known = 0.0;
        ChatOrder order;
        // on the phone to the police
        bool   reporting = false;
        ChatReport report;
        Vec3   pos;
        float  yaw = 0.0f, high = 1.75f, away = 1e9f;
        bool   there = false, walks = false, sits = false, calls = false, umbrella = false, works = false;
        uint32_t pair = 0;
        int    role = 0;
        Mind() { for (double& d : at) d = -1e9; }
    };
    const Mind* mind(uint32_t key) const { const auto i = m_minds.find(key); return i == m_minds.end() ? nullptr : &i->second; }
    const std::unordered_map<uint32_t, Mind>& minds() const { return m_minds; }
    static const char* typeName(ChatType t);

    // Off: nobody says anything by themselves. They still duck and run, and still
    // answer when spoken to.
    bool  talkative = true;
    float bustle = 1.0f;               // 0.3 a quiet town .. 2 a loud one
    static constexpr float kReach = 60.0f;           // whoever is further has no mind
    static constexpr int   kMostSpeech = 3;          // at once, besides an answer to the player

    // What has been said lately goes into the save, or every evening would begin alike.
    std::string save() const { return m_words.save(f_seconds()); }
    bool load(const std::string& t) { return m_words.load(t, f_seconds()); }

    struct Counts { int lines = 0, orders = 0, silent = 0, events = 0, talks = 0; } counts;

private:
    struct Event { ChatWhat what; Vec3 pos; float size; bool player; uint32_t who; double at; uint32_t number; bool warned = false; };
    struct Talk {                      // two who talk, or one on the phone
        int      script = -1, step = 0;
        uint32_t who[2] = { 0, 0 }, life[2] = { 0, 0 };
        double   next = 0.0;
        bool     phone = false;
    };
    double f_seconds() const { return m_f.seconds; }
    float  roll() { m_rng ^= m_rng << 13; m_rng ^= m_rng >> 17; m_rng ^= m_rng << 5; return (float)(m_rng >> 8) / 16777216.0f; }

    void meet(Mind& m, const ChatPerson& p) const;           // who they are
    void take(const ChatFeed& f, float dt);                  // the list into the minds
    void watch(float dt);                                    // what the player does
    void spread(const Event& e);                             // who notices, and what they do
    void react(Mind& m, const Event& e, float d, float strong);
    void scared(Mind& m, const Event& e, float d);
    void curious(Mind& m, const Event& e, float d, float strong);
    void give(Mind& m, ChatDo what, const Vec3& at, float seconds, float pace = 1.0f, float room = 0.0f);
    int  doing(ChatDo what) const;
    void after(Mind& m);                                     // an order has run out

    ChatMoment moment(const Mind& m) const;
    bool say(Mind& m, ChatOn on, ChatTone tone, float gap = 0.0f, float carry = 14.0f);
    void speak(Mind& m, const std::string& text, ChatTone tone, float carry, int line);
    std::string fill(const char* text, const Mind& m) const;
    bool audible(const Mind& m, float carry) const { return m.there && m.away < carry; }
    int  voices() const;
    void small(float dt);                                    // talk about nothing
    bool begin(const Mind& a, const Mind* b);
    void goOn();
    void hush(uint32_t key);
    void tellNews();
    void partner(float dt);
    Mind* find(uint32_t key) { const auto i = m_minds.find(key); return i == m_minds.end() ? nullptr : &i->second; }

    ChatFeed m_f;
    const ChatterWay* m_way = nullptr;
    ChatterWords m_words;
    uint32_t m_rng = 1, m_seed = 1, m_number = 0;
    std::unordered_map<uint32_t, Mind> m_minds;
    std::vector<ChatOrder>  m_orders;
    std::vector<ChatSpeech> m_speech;
    std::vector<ChatReport> m_reports;
    std::vector<Event> m_events;
    std::vector<Talk>  m_talks;
    std::vector<uint32_t> m_near;                            // keys, the nearest first
    double m_spokenAt[(int)ChatOn::Count];                   // each kind of remark has a pause of its own
    double m_nextSmall = 0.0, m_lastLoud = -1e9, m_newsAt = 0.0, m_shock = -1e9;
    float  m_rainWas = 0.0f, m_sort = 0.0f;
    Vec3   m_shockAt;
    std::map<std::string, int> m_heard;                      // facts as they were
    bool   m_first = true;

    uint32_t m_offered = 0, m_partner = 0;
    double   m_partnerAt = 0.0, m_answerAt = 0.0;
    std::vector<std::string> m_answer;                       // still to be said
    struct { bool have = false; Vec3 to; std::string name; } m_led;
};

} // namespace pm
