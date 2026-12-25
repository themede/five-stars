// =============================================================================
//  ShoreRides.h - the player at Halcyon Shore and in the old park beside it: aboard
//  ten rides, at six stalls, at the prize desk, at a coin telescope.
//
//  The world knows nothing of him: every ride runs by the clock and he takes a seat
//  in it. The one thing he drives, a dodgem, and whatever he throws or shoots come
//  out as a ShoreScene, which the park's mover draws.
//
//      offers()   what there is to do near the feet, each with its place
//      update()   every frame. While `holds` is set the player's own walking and
//                 his own camera rest: the answer says where the eye is
//      scene()    for NyShoreMover::show(), before its update()
//      hud()      the lines on the screen, the meter, the prize list
//
//  Money is in cents, as everywhere. Prizes are paid in tickets, tickets are changed
//  at the desk in Pennyland.
// =============================================================================
#pragma once
#include <memory>
#include <string>
#include <vector>
#include "../world/NyShoreOld.h"
#include "../world/NyShoreScene.h"
#include "ShoreRidesStalls.h"

namespace pm {
class DevUI;

struct ShoreOffer {
    enum class What : uint8_t { Ride, OldRide, Stall, Desk, Glasses, Scales };
    What what = What::Ride;
    int index = 0;       // which ride, stall, telescope, scales
    std::string text;    // "Sawmill Run: take a log (8.00)", or why not now
    Vec3 pos;
    int cents = 0;
    bool open = true;    // false: the car is out, or it is shut
};

struct ShoreFeed {
    double t = 0;    // the district's clock, the one the movers are given
    float dt = 0, hour = 12;
    Vec3 feet;
    float turn = 0, nod = 0;            // how far the mouse turned the view this frame, radians: right and up are +
    int cash = 0;                       // cents he has
    bool use = false, leave = false;    // pressed this frame
    float steer = 0, gas = 0;           // the dodgem: right and forward are +
    bool fire = false;                  // held
    int pick = -1;                      // a row of the prize list, by number key or pointer
};

struct ShoreAnswer {
    bool holds = false;    // he sits, or stands at a counter: eye, target and fov are the camera
    Vec3 eye, target, up{ 0, 1, 0 };
    float fov = 65.0f;
    bool sits = false;    // draw him sitting at `hips`, or not at all; else he stands at feet
    Vec3 hips, facing;
    bool put = false;    // this frame: set him down at `feet`, looking along `yaw`
    Vec3 feet;
    float yaw = 0;
    int cash = 0;       // cents to add; below 0: he paid
    float shake = 0;    // 0..1
    ShoreCue cue = ShoreCue::None;
    Vec3 cueAt;
    std::string say;    // a line for the screen; empty: nothing new
};

class ShoreRides {
public:
    ShoreRides();
    ~ShoreRides();

    const std::vector<ShoreOffer>& offers(double t, float hour, const Vec3& feet);
    // The one that `use` would take from here; null: only to be read, or nothing.
    static const ShoreOffer* within(const std::vector<ShoreOffer>& all, const Vec3& feet);
    const ShoreAnswer& update(const ShoreFeed& f);
    const ShoreScene& scene() const { return m_scene; }
    bool busy() const { return m_at != At::Foot; }
    void drop();    // he was hurt, or taken elsewhere: everything ends, nothing is said
    // His seat, so that nobody else is put in it: for shoreSeats(ride, t, out, but).
    int seatOn(nyshore::Ride r) const { return m_at == At::Ride && !m_old && m_ride == (int)r ? m_seat : -1; }

    void hud(DevUI& ui, float w, float h) const;
    // The same words without a screen: what a test reads and the HUD prints.
    void lines(std::vector<std::string>& out) const;

    int tickets() const { return m_tickets; }
    int ridden() const { return m_ridden; }
    int best(nyshore::Stall s) const { return m_best[(int)s]; }
    const std::vector<int>& owns() const { return m_owns; }    // rows of shorePrize() taken home
    std::string save() const;
    bool load(const std::string& text);    // false when it is not such a text

private:
    enum class At { Foot, Ride, Stall, Desk, Glasses };
    struct Car {
        Vec3 at, v;
        float yaw = 0, jolt = 0;
        int bumps = 0;
    };    // the dodgem he drives

    void take(const ShoreFeed& f, const ShoreOffer& o);
    void ride(const ShoreFeed& f);
    void drive(const ShoreFeed& f);
    void stall(const ShoreFeed& f);
    void desk(const ShoreFeed& f);
    void glasses(const ShoreFeed& f);
    void look(const ShoreFeed& f, float left, float right, float down, float up);
    void off(const Vec3& feet, float yaw);
    nyshore::Pose seatPose(double t) const;
    float seatWait(double t) const;

    std::vector<ShoreOffer> m_offers;
    ShoreAnswer m_out;
    ShoreScene m_scene;
    At m_at = At::Foot;
    bool m_old = false;
    int m_ride = 0, m_seat = 0;
    bool m_moved = false;             // the ride has started since he sat down
    float m_yaw = 0, m_pitch = 0;     // the look, from straight ahead of the seat or the counter
    float m_wait = 0, m_since = 0;    // seconds to the start; since he came
    Vec3 m_lastV, m_lastAt;
    Car m_car;
    std::unique_ptr<ShoreStall> m_game;
    Vec3 m_from;    // where he stood
    int m_tickets = 0, m_ridden = 0, m_plays = 0;
    int m_best[nyshore::kStalls] = {};
    std::vector<int> m_owns;
    std::string m_note;    // what the desk or the scales said last
};

// What tickets buy, the row on the desk's list.
struct ShorePrize {
    const char* name;
    int tickets;
};
constexpr int kShorePrizes = 10;
const ShorePrize& shorePrize(int row);
// The coin telescopes along the rail, and the weighing machines.
const std::vector<Vec3>& shoreGlasses();
const std::vector<Vec3>& shoreScales();
}    // namespace pm
