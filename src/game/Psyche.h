// =============================================================================
//  Psyche.h - why people on the same pavement do different things.
//
//  Chatter (Chatter.h) gives the light people reflexes and words, Minds an errand. Here
//  they get a self. A shot is fired: one runs, one films, one stands with his mouth
//  open, one goes down behind a hydrant and tells the others to, and one, it is always
//  the same one, walks up to the man with the gun and tells him what he thinks of him.
//
//      PsycheWho      forty characters, twelve traits, and who has which
//      PsycheMemory   what they remember of whom, for how many days; and what they tell each other
//      PsycheSense    what they notice, how sure they are of it; needs and moods
//      PsycheChoice   what there is to do, weighed, with the reasons
//      PsychePlan     doing it step by step, and thinking better of it
//      PsycheGroup    crowds: the one who steps in, the one who films; fright that spreads
//      PsychePlayer   what the player does near them, and what they make of him by now
//      PsycheWords    their words, on sheets
//      PsychePlays    small plans with a stranger or alone, and the talk of those who belong together
//      PsycheBody     hands: a point, a wave, a shrug, laid over whoever stands
//      PsycheFolk     between this and Folk, Chatter and the screen
//
//      each frame:  psyche.update(feed, dt);
//                   psycheOrders(psyche, chat, orders);     // one list, one last word
//                   body.update(street, orders, ...);  hands.update(street, psyche, ...);
//
//  Everything is a bid: a ChatOrder in all but name, that ChatterBody carries out. A
//  self is not kept but made again from the face and the quarter, so the woman with the
//  violin on Fourth Avenue is the same woman tomorrow; only what she remembers is kept.
//
//  Those within kReach of the eye have a self. They think five times a second in turn;
//  what frightens them they notice in the same frame. Metres, seconds, hours 0..24.
// =============================================================================
#pragma once
#include <cmath>
#include <cstdint>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>
#include "../core/Math.h"

namespace pm {

class StandTops;
enum class PsyAt : uint8_t;

// ---- what they are made of (PsycheWho.cpp) -------------------------------------------------
enum class PsyTrait : uint8_t { Bold = 0, Kind, Curious, Hurried, Sociable, Honest, Hot, Vain, Nervy, Patient, Playful, Stubborn, Count };
constexpr int kPsyTraits = (int)PsyTrait::Count;
const char* psyTraitName(PsyTrait t);

enum class PsyKind : uint8_t {
    Samaritan = 0, Hero, Coward, Filmer, Gossip, Grump, Charmer, Thief, Busybody, Dreamer, Rusher, Peacemaker, Brawler, Joker, Philosopher,
    Peacock, MotherHen, Sceptic, WideEyed, OldSoldier, Shy, Romantic, Hypochondriac, Hustler, Patriot, Preacher, Sleuth, AnimalLover, Healer, Weary,
    Miser, Generous, Lonely, StarGazer, Superstitious, Prankster, TimidChild, Poet, Tidy, NightBird, Count
};
constexpr int kPsyKinds = (int)PsyKind::Count;
struct PsyCharacter {
    const char* name;                    // "a born samaritan"
    float often;                         // against the others
    float is[kPsyTraits];                // 0..1
    int   from, to;                      // ages they are found at
    int   sex;                           // -1 either, 0 men, 1 women
    const char* like;                    // names in the cast they fit best, one after the other; "" none in particular
    const char* habit;                   // one sentence, for the debug page
};
const PsyCharacter& psyCharacter(PsyKind k);

enum class PsyNeed : uint8_t { Rest = 0, Food, Shelter, Company, Quiet, Time, Fun, Safety, Count };           // Time: to be somewhere
constexpr int kPsyNeeds = (int)PsyNeed::Count;
const char* psyNeedName(PsyNeed n);

// ---- what can happen ------------------------------------------------------------------------
// The first sixteen are Chatter's, in its order (ChatWhat).
enum class PsyWhat : uint8_t {
    Bump = 0, Stare, Rush, Block, Gun, Rain, Famous, Shot, Fist, Crash, Siren, Horn, PavementCar, Down, Music, Police,
    Helped, Paid, Threat, Quarrel, Spill, Theft, Heroics, Greeted, Insulted, Count
};
constexpr int kPsyWhats = (int)PsyWhat::Count;
const char* psyWhatName(PsyWhat w);

// ---- what can be done about it ------------------------------------------------------------------
enum class PsyAct : uint8_t {
    None = 0,
    Glance, Stare, Gather, Film, CallLaw, CallHelp, Help, Comfort, StepIn, Shout, Warn, Flee, Hide, Duck, Freeze, HandsUp, Steal, Joke, Pray, Applaud,
    Advise, Scold, Forgive, Thank, Greet, Avoid, Admire, Beg, Ask, Tell, Shield, HoldBack, Investigate, Resist, GiveBack,
    // of their own accord, with nothing the matter
    CheckTime, LookUp, Yawn, Stretch, WaveTo, PickUp, Hum, PetTalk, Rehearse, Window, Fret, Snub, Play, Count
};
constexpr int kPsyActs = (int)PsyAct::Count;
const char* psyActName(PsyAct a);

// What the body is asked for: ChatDo, number for number.
enum class PsyDo : uint8_t { None = 0, Look, Stop, StepAside, Hurry, Flee, Duck, HandsUp, Call, Film, Gather, HelpUp, Listen };
// And the hands, over whoever stands (PsycheBody).
enum class PsyHand : uint8_t { None = 0, Point, Wave, Shrug, Facepalm, Fist, Calm, Clap, HandsToMouth, Hips, Watch, Yawn, Stretch, Pray, Beckon, Scold, Salute, Chin, Hug, Cap, Count };

struct PsyBid {                          // the same fields as ChatOrder
    uint32_t key = 0, life = 0;
    PsyDo    what = PsyDo::None;
    Vec3     target;
    float    seconds = 0.0f, pace = 1.0f, room = 0.0f;
    double   since = 0.0;
    uint32_t number = 0;                 // never one of Chatter's: bit 30 is set
    // and what ChatOrder has not
    PsyHand  hand = PsyHand::None;
    uint8_t  rank = 0;                   // as ChatDo counts: 1 a glance .. 7 hands up
    PsyAct   act = PsyAct::None;
};
enum class PsyTone : uint8_t { Plain = 0, Loud, Quiet, Phone, Cry, Answer };     // ChatTone, number for number
struct PsySpeech {
    uint32_t key = 0, life = 0;
    std::string text;
    PsyTone tone = PsyTone::Plain;
    Vec3    head;
    float   age = 0.0f, lasts = 3.0f, carry = 14.0f, away = 0.0f;
};

// ---- who there is ---------------------------------------------------------------------------------
struct PsyPerson {                       // one of those near the eye, as Folk or anybody shows them
    uint32_t key = 0, life = 0;
    uint32_t face = 0;                   // the same looks have the same number tomorrow
    const char* cast = nullptr;          // the name in the cast ("the nurse"), if there is one
    int      age = 35;
    bool     woman = false, child = false;
    Vec3     pos;
    float    yaw = 0.0f, high = 1.75f, speed = 0.0f;
    bool     walks = false, sits = false, calls = false, works = false, umbrella = false;
    uint32_t pair = 0;                   // two who are here together
    uint8_t  busy = 0;                   // rank of an order somebody else has given them (Chatter): lower ones of ours wait
    bool     speaks = false;             // somebody else has words over their head
    // One of the souls (Soul.h): then the character is theirs, and so is what they think of him.
    int      soul = -1;
    PsyKind  kind = PsyKind::Dreamer;
    const float* is = nullptr;
    float    joy = 0.5f, anger = 0.0f, fear = 0.0f, sorrow = 0.0f, regard = 0.0f;
};

struct PsyFeed {
    double seconds = 0.0;                // never runs back
    int    day = 0;
    float  hour = 12.0f, rain = 0.0f, snow = 0.0f, degrees = 16.0f;
    Vec3   eye;
    Vec3   player, velocity, look = Vec3(0, 0, 1);        // his feet, and where he looks
    bool   afoot = true, armed = false, aiming = false;
    bool   quiet = false;                // a story speaks: nobody begins anything
    int    stars = 0;
    float  known = 0.0f;                 // 0 nobody .. 1 everybody has seen his picture
    const std::vector<PsyPerson>* people = nullptr;
    const StandTops* tops = nullptr;     // for the shop windows; of the flat plan; may be null
};

// ---- what is kept of somebody ------------------------------------------------------------------------
struct PsyMemory {
    PsyWhat  what = PsyWhat::Bump;
    uint32_t about = 0;                  // 0 the player, else a soul
    int      day = 0;
    float    weight = 0.0f;              // -1 .. 1: what it says for or against them
    float    sure = 1.0f;
    uint8_t  hands = 0;                  // 0 seen with their own eyes, 1 told, 2 told by somebody who was told
};
struct PsySoul {                         // by the face and the quarter: PsycheMemory.cpp
    uint32_t id = 0;
    std::vector<PsyMemory> memories;
    int      met = 0, lastDay = 0;       // days they have seen him on
};

struct PsyReason { const char* why = ""; float weight = 0.0f; };
struct PsyChoice {                       // one thing weighed, for the page and the tests
    PsyAct act = PsyAct::None;
    float  score = 0.0f;
    PsyReason top[3];
};
struct PsyNotice {                       // something they know of
    PsyWhat  what = PsyWhat::Bump;
    int      event = -1;                 // which; -1: only a feeling
    Vec3     pos;
    float    size = 1.0f, sure = 1.0f, away = 0.0f;
    bool     player = false, seen = false;
    uint32_t who = 0;                    // to whom, a key
    double   at = -1e9;
};

struct PsySelf {                         // one with a self, for as long as they are near
    uint32_t key = 0, life = 0, soul = 0, seed = 1, rng = 1;
    PsyKind  kind = PsyKind::Dreamer;
    float    is[kPsyTraits] = {};
    float    need[kPsyNeeds] = {};
    float    joy = 0.4f, anger = 0.0f, fear = 0.0f, sorrow = 0.0f, calm = 0.0f;        // calm: somebody has seen to it
    float    regard = 0.0f;              // of the player, -1..1, out of what they remember
    int      age = 35;
    bool     woman = false, child = false, there = false;
    PsyPerson body;
    float    away = 1e9f;                // from the player
    // knowing
    PsyNotice on;                        // what they are at now
    PsyNotice next;                      // what is just getting through to them, and when it will have
    double   due = -1.0;
    double   at[kPsyWhats];
    std::vector<int> known;              // events
    // doing
    PsyAct   act = PsyAct::None;
    int      step = 0;
    float    left = 0.0f, since = 0.0f;
    PsyBid   bid;
    uint32_t other = 0;                  // a key: whom it is about, or for
    bool     thought = false;            // has looked again at what they saw, and may think otherwise
    PsyChoice choice[3];                 // the best three of the last time
    double   changed = -1e9, idle = 0.0, spoke = -1e9, told = -1e9, metAt = -1e9;
    int      changes = 0;
    // company
    uint32_t mate = 0;                   // a key
    uint8_t  tie = 0;                    // PsyTie
    float    stared = 0.0f, blocked = 0.0f, think = 0.0f, mateFear = 0.0f;
    std::string why;
    float trait(PsyTrait t) const { return is[(int)t]; }
    float roll() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return (float)(rng >> 8) / 16777216.0f; }
    PsySelf() { for (double& d : at) d = -1e9; }
};
enum class PsyTie : uint8_t { None = 0, Couple, Married, Family, Friends, Colleagues, Rivals, Strangers, Count };
const char* psyTieName(PsyTie t);

struct PsyScene {                        // something that has happened, and who has which part in it
    int      id = 0;
    PsyWhat  what = PsyWhat::Shot;
    Vec3     pos;
    float    size = 1.0f;
    bool     player = false, live = true;                  // live: it may still get worse
    uint32_t who = 0;                    // the one it happened to
    double   at = 0.0, last = 0.0;
    uint8_t  parts[kPsyActs] = {};       // how many do that now
    uint8_t  had[kPsyActs] = {};         // ... and have done, all told
    int      watchers = 0;
};

class Psyche {
public:
    void init(uint32_t seed = 0x9517u);
    void update(const PsyFeed& f, float dt);
    // Something has happened. `player`: his doing. `who`: the key of the one it happened to.
    void happened(PsyWhat what, const Vec3& pos, float size = 1.0f, bool player = false, uint32_t who = 0);

    // ---- what comes out ----
    const std::vector<PsyBid>& bids() const { return m_bids; }
    const PsyBid* bid(uint32_t key) const { const auto i = m_bidAt.find(key); return i == m_bidAt.end() ? nullptr : &m_bids[(size_t)i->second]; }
    const std::vector<PsySpeech>& speech() const { return m_speech; }
    // Somebody has robbed somebody, or rung somebody: for the police, the score, the story.
    struct Report { PsyWhat what; PsyAct act; Vec3 pos, by; bool player; uint32_t key; };
    bool take(Report& r);
    // What he has done to them and they will not forget: only of those who have a soul, which keeps it.
    struct Lasting { uint32_t key; PsyWhat what; float weight; };
    bool take(Lasting& l) { if (m_lasting.empty()) return false; l = m_lasting.back(); m_lasting.pop_back(); return true; }

    // ---- looking in ----
    const PsySelf* self(uint32_t key) const { const auto i = m_all.find(key); return i == m_all.end() ? nullptr : &i->second; }
    const std::unordered_map<uint32_t, PsySelf>& all() const { return m_all; }
    const std::vector<PsyScene>& scenes() const { return m_scenes; }
    std::string about(uint32_t key) const;                 // one page: who, how they are, what they do and why
    uint32_t nearest(const Vec3& p, float within = 12.0f) const;
    float    fame() const { return m_fame; }               // -1 the quarter fears him .. 1 is fond of him

    std::string save() const;
    bool load(const std::string& text);

    // For tests and pictures.
    int  only = -1;                                        // everybody is of this kind
    void recast(uint32_t key, PsyKind k);
    bool startPlay(int what, uint32_t a, uint32_t b = 0);              // PsychePlays.h
    int  playing() const { return (int)m_plays.size(); }
    bool talkative = true;
    float bustle = 1.0f;                                   // how much they do of their own accord
    static constexpr float kReach = 62.0f;
    static constexpr int   kMostSpeech = 2;
    static constexpr size_t kMostSouls = 400;

    struct Counts { long long acts[kPsyActs] = {}; long long words = 0, minds = 0, told = 0, notices = 0, passed = 0, plays = 0, talks = 0; } counts;      // minds: changed; passed: fright handed on

private:
    // --- PsycheWho.cpp
    void meet(PsySelf& s, const PsyPerson& p);
    // --- PsycheMemory.cpp
    PsySoul* soul(uint32_t id, bool make);
    void  remember(PsySelf& s, PsyWhat what, float weight, float sure, uint32_t about = 0, uint8_t hands = 0);
    float regard(uint32_t soul) const;
    void  gossip(PsySelf& a, PsySelf& b);
    void  forget();
    // --- PsycheSense.cpp
    void  people(float dt);                                // the list into the selves
    void  notice(PsySelf& s, const PsyScene& e, bool told = false);
    void  hear(PsySelf& s, const PsyNotice& n, float delay);         // it gets through to them after so long, if it matters more than what they are at
    void  feel(PsySelf& s, float dt);
    void  shock(PsySelf& s, const PsyNotice& n);
    float senses(const PsySelf& s, const PsyScene& e, bool& seen) const;
    // --- PsycheChoice.cpp
    void  weigh(PsySelf& s, const PsyNotice& n);
    bool  can(const PsySelf& s, PsyAct a, const PsyNotice& n, const PsyScene* e, const char*& no) const;
    // --- PsychePlan.cpp
    void  begin(PsySelf& s, PsyAct a, const PsyNotice& n, const char* why);
    void  goOn(PsySelf& s, float dt);
    void  enter(PsySelf& s);
    void  done(PsySelf& s);                                // a step has been brought to its end: what comes of it
    Vec3  where(const PsySelf& s, int at) const;
    void  end(PsySelf& s);
    void  rethink(PsySelf& s);
    // --- PsycheGroup.cpp
    PsyScene* scene(int id) { for (PsyScene& e : m_scenes) if (e.id == id) return &e; return nullptr; }
    const PsyScene* scene(int id) const { for (const PsyScene& e : m_scenes) if (e.id == id) return &e; return nullptr; }
    void  parts();
    void  spread(float dt);
    void  mates();
    void  street();                                        // what happens on a pavement without anybody's help: a quarrel, quick fingers
    void  after();                                         // when it is over: arms round shoulders
    void  meet2(PsySelf& a, PsySelf& b);                   // two who know each other
    void  idle(PsySelf& s);
    void  ofMate(PsySelf& s, PsyAct a);                    // the one beside them has something to say about it
    // --- PsychePlayer.cpp
    void  player(float dt);
    void  meeting(PsySelf& s);
    void  own(PsySelf& s, PsyWhat w, float size = 1.0f);      // he has done it to them
    // --- PsycheWords.cpp
    bool  say(PsySelf& s, PsyAct act, int step, PsyTone tone, float carry = 14.0f, bool must = false);
    void  speak(PsySelf& s, const std::string& text, PsyTone tone, float carry, bool must);
    void  voices(float dt);
    // --- PsychePlays.cpp
    struct Playing { int what = 0, beat = 0; bool talk = false, joined = false, goes = false; uint32_t a = 0, b = 0; float left = 0.0f, yaw = 0.0f, room = 0.0f; Vec3 home; PsyAt on = (PsyAt)0; };
    void  plays(float dt);
    void  play(PsySelf& s, PsyDo body, float secs, PsyHand hand, const Vec3& at, float room);
    Vec3  beatAt(const Playing& p, const PsySelf& s, PsyAt at) const;
    void  enterBeat(Playing& p);
    void  endPlay(size_t i);
    bool  startTalk(PsySelf& a, PsySelf& b);
    const char* playName(const Playing& p) const;
    std::vector<Playing> m_plays;
    std::map<int, double> m_played;
    double   m_playAt = 0.0, m_badAt = -1e9;
    PsyWhat  m_bad = PsyWhat::Crash;

    PsySelf* find(uint32_t key) { const auto i = m_all.find(key); return i == m_all.end() ? nullptr : &i->second; }
    template <class F> void nearTo(const Vec3& p, float r, F f) {
        const int a = (int)std::floor((p.x - r) / 8.0f), b = (int)std::floor((p.x + r) / 8.0f), c = (int)std::floor((p.z - r) / 8.0f), d = (int)std::floor((p.z + r) / 8.0f);
        for (int i = a; i <= b; ++i) for (int k = c; k <= d; ++k) { const auto g = m_grid.find(((long long)i << 32) ^ (uint32_t)k); if (g != m_grid.end()) for (PsySelf* s : g->second) if (lengthXZ(s->body.pos - p) < r) f(*s); }
    }

    PsyFeed m_f;
    std::unordered_map<uint32_t, PsySelf> m_all;
    std::unordered_map<uint32_t, PsySoul> m_souls;
    std::unordered_map<long long, std::vector<PsySelf*>> m_grid;
    std::vector<PsySelf*> m_near;                          // those there now
    std::vector<PsyScene> m_scenes;
    std::vector<PsyBid> m_bids;
    std::unordered_map<uint32_t, int> m_bidAt;
    std::vector<PsySpeech> m_speech;
    std::vector<Report> m_reports;
    std::vector<Lasting> m_lasting;
    std::map<uint32_t, double> m_said;
    double   m_spoken = -1e9, m_idleAt = 0.0, m_streetAt = -1.0, m_theftAt = 0.0, m_matesAt = 0.0, m_spreadAt = 0.0, m_afterAt = 0.0, m_bumpAt = -1e9, m_rainAt = -1e9;
    int      m_gun = 0;                                    // the scene of the gun in his hand
    float    m_fame = 0.0f;
    uint32_t m_seed = 1, m_rng = 1, m_number = 0;
    int      m_scene = 0, m_day = -1;
    float    m_loud = 0.0f;                                // how loud it is here, 0..1
    bool     m_wasArmed = false, m_wasAiming = false;
    float roll() { m_rng ^= m_rng << 13; m_rng ^= m_rng >> 17; m_rng ^= m_rng << 5; return (float)(m_rng >> 8) / 16777216.0f; }
};

inline float psyUnit(uint32_t a, uint32_t b) {
    uint32_t h = a * 2654435761u ^ (b + 0x9E3779B9u) * 2246822519u;
    h ^= h >> 15; h *= 3266489917u; h ^= h >> 13;
    return (float)(h >> 8) / 16777216.0f;
}

} // namespace pm
