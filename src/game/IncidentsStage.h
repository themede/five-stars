// =============================================================================
//  IncidentsStage.h - what an incident is played with. Internal to Incidents*.cpp.
//
//  A kind is a class with a cast, a few things and a handful of stages: set() puts
//  them on the pavement, run() is asked every thirtieth of a second. It gives orders
//  (walk there, follow him, say this) and asks questions (has he pressed F here? is he
//  there yet?); the base class walks, talks, keeps the clock and tells the player what
//  can be done.
//
//  A question that waits for a key also announces it: press() puts the prompt on the
//  screen when the player is near enough, and is true in the step after he used it.
// =============================================================================
#pragma once
#include <initializer_list>
#include "Incidents.h"
#include "FolkBody.h"
#include "../world/NyHarbourKit.h"

namespace pm {

enum class IncidentSex : uint8_t { Man = 0, Woman, Boy, Girl };
// Whom of the townsfolk somebody is played by, by the name he has here (IncidentsCast.cpp).
struct IncidentPart { const char* member = nullptr; float scale = 1.0f; IncidentSex sex = IncidentSex::Man; bool known = false; };
IncidentPart incidentPart(const char* name, IncidentSex sex, uint32_t seed);

enum class IncidentHold : uint8_t { Chest = 0, Hip, Back, Hand, Head, Under };      // where a thing is on whoever has it

struct IncidentActor {
    std::string name;
    const char* member = nullptr;                         // of the townsfolk
    Vec3  pos, was;
    float yaw = 0.0f, yawWas = 0.0f, travel = 0.0f, travelWas = 0.0f, speed = 0.0f, settle = 1.0f;
    uint32_t seed = 1;
    float scale = 1.0f;
    AnimalKind beast = AnimalKind::Count;                 // Count: a person
    int   coat = 0;
    float up = 0.0f;                                      // a cat in a tree, a man in a cradle
    bool  sits = false;
    // what the body does when it stands
    EventPose pose = EventPose::Folk;
    FolkAct   act = FolkAct::Stand;
    FolkCarry carry = FolkCarry::Free;
    EventThing prop = EventThing::Count;
    FolkFit   fit;
    float level = 0.0f;
    // orders
    std::vector<Vec3> way;
    size_t leg = 0;
    float pace = 1.3f, top = 1.3f;                        // m/s: wanted now, wanted when nothing holds him up
    int   face = kAhead;                                  // an actor, kYou, or kAhead: as he stands
    bool  trails = false, leads = false, leaving = false, stays = false;
    float gap = 1.6f;
    size_t crumb = 0;
    bool  here = true, aboard = false;                    // not here: gone for good; aboard: in the player's car
    float shut = 0.0f;                                    // seconds until he looks for a way again
    static constexpr int kYou = -1, kAhead = -3;
    bool  walking() const { return leg < way.size(); }
};
struct IncidentProp {
    IncidentThing what = IncidentThing::Count;
    Vec3  pos, was;
    float yaw = 0, pitch = 0, roll = 0, scale = 1, yawWas = 0, rollWas = 0, pitchWas = 0;
    int   on = -9;                                        // -9: by itself; an actor, or kYou
    IncidentHold hold = IncidentHold::Chest;
    bool  here = true;
};
struct IncidentOption { const char* key; const char* label; };

class IncidentPlay {
public:
    typedef FolkAct A;
    typedef IncidentThing T;
    typedef IncidentHold H;
    typedef CityVoiceKind V;
    static constexpr int YOU = IncidentActor::kYou, STRANGER = -2;       // speakers without a body: the player, a voice off

    virtual ~IncidentPlay() = default;
    void begin(IncidentGround& g, const IncidentInfo& info, const IncidentPlace& at, const IncidentPlace& to, const IncidentFeed& f, uint32_t seed, const IncidentDebt* owed);
    void step(const IncidentFeed& f, float dt);
    bool over() const { return m_over; }
    bool empty() const;                                   // everybody has gone and nothing is left lying about
    const std::string& ending() const { return m_ending; }
    void clearUp() { m_clearing = true; }                 // whoever is still here goes when nobody looks

    // ---- for Incidents and for tests ----
    const IncidentPlace& place() const { return m_at; }
    const IncidentPlace& target() const { return m_to; }
    const IncidentInfo&  info() const { return *m_info; }
    const std::vector<IncidentActor>& cast() const { return m_cast; }
    const std::vector<IncidentProp>&  props() const { return m_props; }
    const std::vector<IncidentTask>&  tasks() const { return m_tasks; }
    int   stage() const { return m_stage; }
    float moment() const { return m_moment; }
    bool  engaged() const { return m_engaged; }
    const char* option(int i) const { return i < (int)m_options.size() ? m_options[(size_t)i].key : ""; }
    bool  seen() const { return m_seen; }                 // he has been near enough to know that something is on
    const std::string& prompt() const { return m_prompt; }
    const std::string& goal() const { return m_goal; }
    bool  marked(Vec3& at) const { at = m_mark; return m_marked; }
    float timeLeft() const { return m_limit; }
    float share() const { return m_share; }
    std::vector<std::string> choices() const;
    void  lines(std::vector<IncidentLine>& out) const;
    void  show(EventScene& s, std::vector<IncidentPiece>& things, std::vector<AnimalPose>& animals, float alpha, const IncidentFeed& f) const;
    void  roadUsers(std::vector<IncidentRoadUser>& out) const;
    int   riders() const { int n = 0; for (const IncidentActor& a : m_cast) n += a.aboard; return n; }
    std::string filled(const std::string& text) const;

    int   cash = 0, stars = 0;                            // since they were last taken
    std::vector<IncidentCall> calls;
    std::vector<std::string> notices;

protected:
    // What a kind fills in.
    virtual void set() = 0;
    virtual void run() = 0;
    virtual void undone() { end(m_info->undone); }        // he has walked by
    virtual void dropped() { end(m_info->dropped); }      // he had begun, and has gone
    virtual void dress(EventScene&, float) const {}       // flames, water, lamps

    // ---- cast and things ----
    enum Sort { Man, Woman, Boy, Girl };
    int   cast(const char* name, Sort sort, const Vec3& at, float yaw, FolkAct act = FolkAct::Stand);
    int   beast(const char* name, AnimalKind k, int coat, const Vec3& at, float yaw);
    int   put(IncidentThing w, const Vec3& at, float yaw = 0.0f);
    int   give(IncidentThing w, int who, IncidentHold h); // a new thing in somebody's hands
    void  pass(int prop, int who, IncidentHold h) { IncidentProp& p = m_props[(size_t)prop]; p.on = who; p.hold = h; }
    void  lay(int prop, const Vec3& at) { IncidentProp& p = m_props[(size_t)prop]; p.on = -9; p.pos = p.was = at; }
    void  lose(int prop) { m_props[(size_t)prop].here = false; }
    IncidentActor& who(int i) { return m_cast[(size_t)i]; }
    const IncidentActor& who(int i) const { return m_cast[(size_t)i]; }
    IncidentProp& prop(int i) { return m_props[(size_t)i]; }
    const IncidentProp& prop(int i) const { return m_props[(size_t)i]; }
    // A free place near these metres along the pavement and towards the houses.
    Vec3  spot(float along, float in, float r = .32f) const;
    Vec3  wall(float along) const { return spot(along, m_at.toWall - .1f, .28f); }
    Vec3  kerb(float along) const { return spot(along, -m_at.toKerb + .1f, .28f); }
    static float yawTo(const Vec3& a, const Vec3& b) { return std::atan2(b.x - a.x, b.z - a.z); }

    // ---- orders ----
    bool  walk(int i, const Vec3& to, float pace = 1.3f, bool leads = false);
    void  straight(int i, const Vec3& to, float pace);    // whatever is under the feet
    bool  flee(int i, float pace, float metres = 150.0f);
    void  follow(int i, float gap = 1.6f, float pace = 3.4f);
    void  halt(int i);
    void  leave(int i, float pace = 1.3f);
    void  does(int i, FolkAct a) { m_cast[(size_t)i].act = a; m_cast[(size_t)i].pose = EventPose::Folk; }
    void  does(int i, EventPose p, float level = 0.0f) { m_cast[(size_t)i].pose = p; m_cast[(size_t)i].level = level; }
    void  face(int i, int at) { m_cast[(size_t)i].face = at; }
    void  turn(int i, float yaw) { m_cast[(size_t)i].face = IncidentActor::kAhead; m_cast[(size_t)i].yaw = yaw; }
    bool  arrived(int i) const { return !m_cast[(size_t)i].walking(); }
    bool  board(int i);                                   // into the player's car, when it stands near
    void  alight(int i, const Vec3& to);

    // ---- talk ----
    void  say(int i, const char* text);
    void  say(int i, const std::string& text) { say(i, text.c_str()); }
    void  bark(int i, const char* text, float secs = 2.6f);              // over the head, at once
    void  tell(const char* text) { notices.push_back(filled(text)); }
    bool  talking() const { return !m_talk.empty(); }
    void  ask(std::initializer_list<IncidentOption> o);
    bool  picked(const char* key) const { return m_picked == key; }
    bool  asked() const { return m_asking || !m_picked.empty(); }        // it hangs in the air, or has been answered just now

    // ---- questions ----
    bool  press(const Vec3& at, float r, const char* prompt, int tag = 0);
    bool  press(int i, const char* prompt, float r = 2.2f) { return m_cast[(size_t)i].here && !m_cast[(size_t)i].aboard && press(m_cast[(size_t)i].pos, r, prompt, i); }
    bool  hold(const Vec3& at, float r, float secs, const char* prompt, int tag = 0);
    bool  there(const Vec3& at, float r, const char* goal, bool wheels = false);
    void  aim(const char* goal) { m_goalNow = filled(goal); }             // a line, and no place
    bool  near_(int i, float r) const { return !m_feed.driving && lengthXZ(m_cast[(size_t)i].pos - m_feed.player) < r; }
    bool  nearSpot(const Vec3& p, float r) const { return lengthXZ(p - m_feed.player) < r; }
    void  limit(float secs) { m_limit = secs; }
    void  noLimit() { m_limit = -1.0f; }
    bool  late() const { return m_limit == 0.0f; }
    float share_() const { return m_share; }

    // ---- stages ----
    void  go(int stage) { m_stage = stage; m_clock = 0.0f; m_fresh = true; m_picked.clear(); m_asking = false; m_options.clear(); m_holds.clear(); }
    bool  first() const { return m_first; }               // the first step of a stage
    float clock() const { return m_clock; }
    bool  every(float secs) const { return m_first || std::floor(m_clock / secs) != std::floor((m_clock - m_dt) / secs); }
    void  end(const char* key);
    bool  is(const char* key) const { return m_ending == key; }
    void  engage() { m_engaged = true; }

    // ---- the town ----
    void  star(int n) { stars += n; }
    void  money(int n) { cash += n; }
    void  call(WagonKind k) { calls.push_back({ k, m_at.road }); }
    void  noise(CityVoiceKind k, const Vec3& at, float gain, float secs, int variant = 0);
    void  hum(CityVoiceKind k, const Vec3& at, float gain, int variant = 0);       // for as long as it is asked for
    float rnd();
    float rnd(float a, float b) { return a + (b - a) * rnd(); }
    int   dice(int n) { return std::min((int)(rnd() * (float)n), n - 1); }

    IncidentGround* m_ground = nullptr;
    const IncidentInfo* m_info = nullptr;
    IncidentPlace m_at, m_to;
    IncidentFeed  m_feed;
    IncidentDebt  m_owed;                                 // for those who come back
    float m_dt = 1.0f / 30.0f;
    float m_moment = 1.0f;                                // for what has to be done at the right time: 1 is now
    float m_leash = 55.0f;                                // so far from everybody and everything he has given up
    std::string m_toName;
    bool  m_patient = false;                              // it does not mind where he is

private:
    struct Spot { Vec3 at; float r = 1; std::string prompt; float secs = 0; uint32_t id = 0; bool wheels = false; };
    struct Said { int who; std::string text; };
    struct Held { uint32_t id; float t; };
    struct Voice { EventNoise n; float left; };
    void  move(IncidentActor& a, int i);
    void  speech();
    void  choose();
    void  patience();
    static float lasts(const std::string& t) { return clampf(.8f + .052f * (float)t.size(), 1.5f, 6.5f); }
    Vec3  mouth(int i) const;
    Mat4  held(const IncidentProp& p, float alpha) const;

    std::vector<IncidentActor> m_cast;
    std::vector<IncidentProp>  m_props;
    std::vector<Vec3> m_trail;                            // where the player has walked, for those behind him
    std::vector<Said> m_talk;
    struct Bark { int who; std::string text; float left; };
    std::vector<Bark> m_barks;
    std::vector<IncidentOption> m_options;
    std::vector<Spot> m_spots;
    std::vector<IncidentTask> m_tasks;
    std::vector<Held> m_holds;
    std::vector<Voice> m_voices;
    std::string m_picked, m_prompt, m_goal, m_goalNow, m_ending;
    uint32_t m_now = 0, m_fired = 0, m_done = 0, m_rng = 1, m_seed = 1;
    Vec3  m_mark, m_playerWas;
    bool  m_marked = false, m_markWheels = false, m_asking = false, m_fresh = true, m_first = false, m_engaged = false, m_over = false, m_clearing = false, m_seen = false;
    int   m_stage = 0;
    float m_clock = 0, m_limit = -1.0f, m_line = 0, m_share = 0, m_alone = 0, m_age = 0, m_best = 1e9f, m_bestFor = 0, m_after = 0;
};

// The body of an animal that has gone so far: a trot out of the metres, or standing, or sitting.
AnimalPose incidentBeast(AnimalKind k, int coat, const Vec3& pos, float yaw, float travel, float speed, float scale, float t, bool sits);

template <class T> std::unique_ptr<IncidentPlay> incidentMake() { return std::make_unique<T>(); }
typedef std::vector<IncidentInfo> IncidentInfos;
// Each file of kinds adds its own.
void incidentsThieves(IncidentInfos& all);
void incidentsMarket(IncidentInfos& all);
void incidentsLost(IncidentInfos& all);
void incidentsFound(IncidentInfos& all);
void incidentsRoad(IncidentInfos& all);
void incidentsRides(IncidentInfos& all);
void incidentsCons(IncidentInfos& all);
void incidentsRescue(IncidentInfos& all);
void incidentsWorks(IncidentInfos& all);
void incidentsBeasts(IncidentInfos& all);
void incidentsErrands(IncidentInfos& all);
void incidentsArts(IncidentInfos& all);
void incidentsShow(IncidentInfos& all);
void incidentsNeighbours(IncidentInfos& all);
void incidentsHearts(IncidentInfos& all);
void incidentsAfter(IncidentInfos& all);

} // namespace pm
