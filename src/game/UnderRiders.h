// =============================================================================
//  UnderRiders.h - the people of the subway, from the pavement to the pavement.
//
//  One station and the trains in it are alive at a time: the one the player is in,
//  above, or on the way to. Somebody comes down a stair, pays or does not, goes to
//  where the doors of his train will be, lets the others off, finds a seat or a
//  pole; somebody else gets up a stop too early. All of it follows the timetable:
//  they wait because the train is not there yet, and for no other reason.
//
//  Those whose work or whose trouble is down here - who sweeps, who plays, who is
//  lost - walk the same floors by the same rules; what they do there is in
//  UnderStaff.cpp.
// =============================================================================
#pragma once
#include <future>
#include <memory>
#include <string>
#include <vector>
#include "CityEvents.h"
#include "../world/NyUnder.h"
#include "../world/NyUnderWays.h"

namespace pm {

enum class UnderRole : uint8_t {
    Rider = 0, Cleaner, Police, Busker, Preacher, Platform,      // of a station
    Conductor, Dancer, Seller, Beggar,                           // of a train
    Child, Parent, Count
};
const char* underRoleName(UnderRole r);

struct UnderPerson {
    enum State : uint8_t {
        Coming = 0,                        // on the pavement, towards the stair
        OnStair, Walking, Paying, Waiting, Resting,       // Resting: on a bench, up when the train comes
        Boarding, InCar, Seated, AtDoor, Leaving,
        Working, Gone
    };
    uint32_t  id = 0, seed = 1;
    UnderRole role = UnderRole::Rider;
    State     state = Walking;
    double    since = 0.0;                 // when this state began
    Vec3      pos;
    float     yaw = 0, speed = 0, travel = 0, pace = 1.3f, scale = 1.0f;
    const char* member = nullptr;

    // ---- where to ---------------------------------------------------------------
    int   goal = -1;                       // of the station's ways
    int   exit = -1;                       // the street stair, once off the train
    int   link = -1;                       // the stair one is on
    float along = 0;                       // of it, from where one stepped on
    bool  down = false, stands = false;    // stands: lets the moving stair do it
    float aside = 0;                       // of the middle of a stair; keeps right
    int   edge = -1, train = -1, bound = -1;          // the platform, the train meant, its last stop
    double due = 0;                        // when that train is to come
    Vec3  spot;                            // where to stand for its door
    int   bench = -1;
    bool  paid = false, jumps = false;
    float stuck = 0;

    // ---- aboard -----------------------------------------------------------------
    int   car = -1, seat = -1, to = -1;    // to: the station where one gets off
    Vec3  in;                              // in the car: x across, z along
    float inYaw = 0;
    Vec3  way[4];                          // where to next, in the car
    int   ways = 0;
    float door = 0;                        // the door's place along the car

    FolkAct   act = FolkAct::Stand;
    FolkCarry carry = FolkCarry::Free;
    FolkFit   fit;
    EventPose pose = EventPose::Folk;
    float     level = 0;

    // ---- a part to play (UnderStaff.cpp) -----------------------------------------
    int    part = 0, partner = -1;         // what of it; the one it is done with, by id
    double next = 0;                       // when something else is to be done
    std::string says;                      // over the head, while it lasts
    double saidAt = -1e9, saysFor = 0;
    bool aboard() const { return train >= 0 && car >= 0; }
};

struct UnderRidersFeed {
    double seconds = 0;
    float  dt = 0, hour = 12, rain = 0;
    int    day = 0;
    Vec3   eye, fwd = Vec3(0, 0, 1), player;
    bool   afoot = true;
    int    train = -1, car = 0;            // the player's own, when aboard
    Vec3   playerIn;                       // ... and where in it
    bool   weekend = false;
    uint32_t shutStairs = 0;               // of the active station: bit for each of its street stairs
    float  quiet = 1.0f;                   // fewer when something is wrong: 0..1
};

class UnderRiders {
public:
    void init(const NyDetail& detail, const std::vector<NewYork::Solid>& solids);
    void update(const UnderRidersFeed& f);
    void clear();
    // Everybody near enough to be drawn, for CityEventsDraw.
    void show(const Vec3& eye, std::vector<EventPerson>& out) const;

    const std::vector<std::unique_ptr<UnderPerson>>& people() const { return m_all; }
    std::vector<std::unique_ptr<UnderPerson>>& people() { return m_all; }
    UnderPerson* find(uint32_t id);
    const UnderWays* ways() const { return m_ways.get(); }
    int  station() const { return m_ways ? m_ways->station : -1; }
    bool ready() const { return m_ways != nullptr; }
    static float crowd(float hour, bool weekend);        // 0 the middle of the night .. 1 the worst of the morning
    // Is a seat free in the player's car; which is the nearest to him?
    int  freeSeat(int train, int car, const Vec3& in) const;
    struct Seat { Vec3 in; float yaw; int kind; };        // kind 0 a bench, 1 a strap, 2 a pole
    static const std::vector<Seat>& seats();
    // Coins in the case, change in the hand: what the player gives comes back as a word.
    struct Counts { int down = 0, paid = 0, jumped = 0, boarded = 0, left = 0, up = 0, missed = 0, changed = 0; };
    const Counts& counts() const { return m_counts; }
    struct Sound { CityVoiceKind kind; Vec3 pos; float gain; uint32_t id; };
    std::vector<Sound> sounds;             // of this frame
    int reunited = 0;                      // children brought back, for whoever counts and thanks
    int cap = 104;

    // For UnderStaff.cpp.
    float unit() { return unitOf(m_dice = mix(m_dice, 7u)); }
    static uint32_t mix(uint32_t a, uint32_t b);
    static float unitOf(uint32_t v) { return (float)(v & 0xFFFFFFu) / 16777216.0f; }
    UnderPerson& add(UnderRole role, const Vec3& at, UnderPerson::State s, double now);
    void go(UnderPerson& p, UnderPerson::State s, double now) { p.state = s; p.since = now; }
    void walkTo(UnderPerson& p, int goal, double now) { p.goal = goal; p.link = -1; p.stuck = 0; go(p, UnderPerson::Walking, now); }
    void say(UnderPerson& p, const std::string& text, double now, double lasts = 3.4) { p.says = text; p.saidAt = now; p.saysFor = lasts; }
    bool walk(UnderPerson& p, const UnderRidersFeed& f);         // towards its goal; true when there
    bool stroll(UnderPerson& p, const Vec3& to, const UnderRidersFeed& f, float pace, bool careful = false);     // straight, on one floor
    void strollIn(UnderPerson& p, float dt, float pace);         // along `way`, in the car
    void leaveBy(UnderPerson& p, double now);                    // for the street
    bool enter(UnderPerson& p, int train, int car, int seat, const UnderRidersFeed& f);
    // The trains that stand in this station now, and when each of them shuts its doors.
    const std::vector<nysub::Arrival>& standing() const { return m_stand; }

private:
    void choose(const UnderRidersFeed& f);
    void fill(const UnderRidersFeed& f);
    void trains(const UnderRidersFeed& f);
    void newcomers(const UnderRidersFeed& f);
    void step(UnderPerson& p, const UnderRidersFeed& f);
    void stepAboard(UnderPerson& p, const UnderRidersFeed& f);
    bool plan(UnderPerson& p, const UnderRidersFeed& f);         // which train, which door
    void pickSpot(UnderPerson& p, const nysub::Arrival& a);
    void dress(UnderPerson& p);
    bool seen(const Vec3& p, const UnderRidersFeed& f) const;
    int  takeSeat(int train, int car, uint32_t seed, float nearZ, bool any);
    void staff(const UnderRidersFeed& f);                        // UnderStaff.cpp
    void hire(const UnderRidersFeed& f);
    void work(UnderPerson& p, const UnderRidersFeed& f);
    void perform(const UnderRidersFeed& f);
    const nysub::Car& carNow(int train, int car, double seconds);

    std::vector<NewYork::Solid> m_solids;
    std::vector<NyPlace> m_benches;
    std::shared_ptr<const UnderWays> m_ways;
    std::future<std::shared_ptr<const UnderWays>> m_coming;
    int m_asked = -1;
    std::vector<int> m_here;               // benches of this station
    std::vector<uint32_t> m_benchBy;
    std::vector<std::unique_ptr<UnderPerson>> m_all;
    std::vector<int> m_filled;             // cars (train * 16 + car) whose people are out
    struct Known { double at = -1; nysub::Car c; };
    std::vector<Known> m_cars;
    std::vector<std::vector<nysub::Arrival>> m_due;               // for each of the station's edges' stations
    std::vector<nysub::Arrival> m_stand;
    double m_standAt = -1e9, m_dueAt = -1e9, m_nextIn = 0, m_nextShow = 0;
    uint32_t m_ids = 1, m_dice = 0x51AB1E5u;
    Counts m_counts;
    bool m_hired = false;
    friend class UnderTest;
};

} // namespace pm
