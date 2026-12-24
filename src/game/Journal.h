// =============================================================================
//  Journal.h - what the player has seen and done, remembered.
//
//  The game tells it one PlayFeed a frame - where the body is, how it is being
//  carried, what is going on - and everything else follows: which names on the map
//  have been walked up to, how far by each kind of travel, the highest point, the
//  achievements, the notes about how things work. Rules are rows of a table: an
//  achievement is a sum and how much of it is enough.
//
//  A distance is the way between two frames, so a body that is put somewhere else
//  (a load, a hospital, a skipped cab ride) must not count: no step longer than the
//  travel at hand can make is taken.
//
//  Hints read the same feed (Hints.h). Pictures: PauseMenuDraw.cpp.
// =============================================================================
#pragma once
#include <deque>
#include <string>
#include <vector>
#include "../core/Math.h"

namespace pm {

enum class Travel : int { Foot = 0, Swim, Car, Train, Bus, Cab, Count };

struct PlayFeed {
    float  dt = 1.0f / 60.0f;
    Vec3   pos;                          // the feet, or the car
    Travel travel = Travel::Foot;
    float  speedKmh = 0.0f;
    float  hour = 12.0f;                 // 0..24
    int    money = 0;
    int    stars = 0;                    // wanted
    float  health = 100.0f;
    bool   busted = false, wasted = false;       // while it lasts; counted as it begins
    bool   fighting = false;             // blows or shots in the last seconds
    bool   talking = false;              // somebody's words are on the screen
    bool   away = false;                 // a menu, the map, a scene: the player is not playing
    bool   armed = false, emptyGun = false;
    bool   indoors = false;
    bool   rain = false;
    bool   marker = false;               // there is one on the map
    bool   carHurt = false;              // the car being driven, badly
    bool   phoneRings = false;
    // What is within reach. False for whatever the district does not have.
    bool   nearCar = false, nearBusStop = false, nearStation = false, nearShop = false, nearWater = false;
    bool   nearHospital = false, nearGarage = false, nearTalk = false, nearLedge = false, nearTrouble = false;
};

enum class Stat : int {
    Played = 0,                          // seconds
    Walked, Swum, Driven, ByTrain, ByBus, ByCab,     // metres, in the order of Travel
    Highest, TopSpeed, MostMoney,        // the best so far: metres, km/h, dollars
    Night, InRain,                       // seconds outdoors between midnight and five; in the rain
    Places, Districts,                   // found; districts with nothing left to find
    CarsTaken, TrainsBoarded, BusesBoarded, CabsTaken, Swims,
    Busted, Wasted, StarsLost, MostStars,
    Jobs, Bought,                        // told by add()
    Count
};
constexpr int kStats = (int)Stat::Count;
enum class StatUnit : int { Time = 0, Distance, Height, Speed, Money, Number };
struct StatDef { Stat id; const char* key; const wchar_t* title; StatUnit unit; bool best; };
const StatDef& statDef(Stat s);

struct GoalDef { const char* key; const wchar_t* title; const wchar_t* text; Stat stat; double enough; };
int            goalCount();
const GoalDef& goalDef(int i);

// {use} and its like stand for keys: Settings::withKeys.
struct NoteDef { const char* key; const wchar_t* title; const wchar_t* text; bool (*learnt)(const PlayFeed&); };
int            noteCount();
const NoteDef& noteDef(int i);

// A name on the map. rank as in MapName: 0 a neighbourhood, 1 a landmark, 2 a corner.
// `reach`: how near counts as there, m; 0 goes by the rank.
struct JournalPlace { std::string name; Vec3 pos; int rank = 1; float reach = 0.0f; };
struct FoundPlace { std::string district, name; double at = 0.0; };      // seconds played when it was found

enum class ToastKind : int { Place = 0, Goal, Info };
struct Toast { ToastKind kind = ToastKind::Info; std::wstring title, text; };

class Journal {
public:
    static constexpr int kVersion = 1;
    Journal() { clear(); }

    void clear();                                    // a new life; the district stays
    // The names of the district being played. Those found in others are kept.
    void setDistrict(const std::string& name, const std::vector<JournalPlace>& places);
    void update(const PlayFeed& f);

    double stat(Stat s) const { return m_stat[(int)s]; }
    void   add(Stat s, double by = 1.0);             // for a "best" one: the new candidate
    double travelled() const;                        // by every means

    const std::string& district() const { return m_district; }
    const std::vector<JournalPlace>& places() const { return m_places; }
    bool   found(int place) const { return m_found[(size_t)place]; }
    int    foundHere() const;
    double foundAt(int place) const;
    const std::vector<FoundPlace>& foundEver() const { return m_ever; }

    bool   done(int goal) const { return m_goalAt[(size_t)goal] >= 0.0; }
    double doneAt(int goal) const { return m_goalAt[(size_t)goal]; }
    float  progress(int goal) const;                 // 0..1
    int    goalsDone() const;

    bool   knows(int note) const { return m_note[(size_t)note]; }
    int    notesKnown() const;
    void   learn(const char* key);                   // for a thing the feed does not show

    // What is new since the journal was last looked at.
    int    fresh() const { return m_fresh; }
    void   looked() { m_fresh = 0; }

    // ---- notices ----
    void   say(ToastKind kind, const std::wstring& title, const std::wstring& text);
    // One at a time. `quiet`: hold them back (a fight, a menu). `seconds`: how long each stays.
    void   updateToasts(float dt, float seconds, bool quiet);
    const Toast* toast(float& shown) const;          // shown: 0..1, fading in and out
    void   dropToasts() { m_toasts.clear(); m_toastAge = 0.0f; }

    std::string toText() const;
    bool        fromText(const std::string& text, int* skipped = nullptr);

private:
    void find(int place);
    void match();                                    // m_found from m_ever
    void judge(bool aloud);

    double m_stat[kStats] = {};
    std::string m_district;
    std::vector<JournalPlace> m_places;
    std::vector<char> m_found;
    std::vector<float> m_near;                       // seconds within reach
    std::vector<FoundPlace> m_ever;
    std::vector<std::string> m_whole;                // districts found to the last name
    std::vector<double> m_goalAt;
    std::vector<char> m_note;
    std::deque<Toast> m_toasts;
    float m_toastAge = 0.0f, m_toastFor = 7.0f;
    int   m_fresh = 0;

    bool   m_have = false;                           // m_last is a frame ago
    PlayFeed m_last;
};

// "400 m to the north-east": the way from a to b, by the same north as the map.
const wchar_t* compassName(const Vec3& from, const Vec3& to);

} // namespace pm
