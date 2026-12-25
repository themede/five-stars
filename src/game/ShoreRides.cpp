// ShoreRides.cpp - see ShoreRides.h.
#include "ShoreRides.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <sstream>

namespace pm {
using namespace nyshore;
namespace {
constexpr float kReach = 2.6f, kNotice = 14.0f;    // near enough to do it; near enough to be told of it
constexpr int kGlassesCents = 25, kScalesCents = 25;
constexpr float kLook = 70.0f;    // seconds a quarter buys at the telescope
const Vec3 kDesk(2929.0f, 0, -683.0f);
Vec3 lookOf(float yaw, float pitch) { return Vec3(std::sin(yaw) * std::cos(pitch), std::sin(pitch), std::cos(yaw) * std::cos(pitch)); }
bool openAt(float hour, float from, float to) { return to > from ? hour >= from && hour < to : hour >= from || hour < to; }
std::string bucks(int cents) {
    char s[24];
    std::snprintf(s, sizeof(s), cents % 100 ? "%d.%02d" : "%d bucks", cents / 100, cents % 100);
    return s;
}
}

const ShorePrize& shorePrize(int row) {
    static const ShorePrize all[kShorePrizes] = { { "a comb", 40 }, { "a whistle that only gulls mind", 60 }, { "sunglasses, nearly straight", 90 },
        { "a snow globe of the beach", 130 }, { "a rubber lobster", 180 }, { "a captain's cap", 260 }, { "a lamp shaped like a clam", 420 },
        { "a bear as big as a chair", 750 }, { "a bear as big as you", 1500 }, { "the radio", 4000 } };
    return all[std::clamp(row, 0, kShorePrizes - 1)];
}
const std::vector<Vec3>& shoreGlasses() {
    static const std::vector<Vec3> all = [] {
        std::vector<Vec3> v;
        for (float x : { 2790.0f, 2840.0f, 2890.0f, 2940.0f, 2990.0f, 3090.0f }) v.push_back(Vec3(x, kWalkY, kWalkZ0 + 1.75f));
        return v;
    }();
    return all;
}
const std::vector<Vec3>& shoreScales() {
    static const std::vector<Vec3> all{ Vec3(2874, kWalkY, -802.1f), Vec3(3012, kWalkY, -802.1f) };
    return all;
}

ShoreRides::ShoreRides() = default;
ShoreRides::~ShoreRides() = default;

// =================================== at the gate ===================================
const std::vector<ShoreOffer>& ShoreRides::offers(double t, float hour, const Vec3& feet) {
    m_offers.clear();
    using What = ShoreOffer::What;
    auto near_ = [&](const Vec3& p, float reach) { return lengthXZ(p - feet) < reach && std::fabs(p.y - feet.y) < 1.4f; };
    auto add = [&](What w, int i, const Vec3& p, int cents, bool open, std::string text) {
        m_offers.push_back({ w, i, std::move(text), p, cents, open });
    };
    if (feet.z > -560 || feet.x < 1990) return m_offers;
    auto gate = [&](bool old, int i) {
        const RideInfo& g = old ? oldRideInfo((OldRide)i) : rideInfo((Ride)i);
        if (!near_(g.gate, kNotice)) return;
        const std::string name = g.name;
        const What w = old ? What::OldRide : What::Ride;
        if (!openAt(hour, 10, 1)) {
            add(w, i, g.gate, g.cents, false, name + ": shut until ten");
            return;
        }
        const int seat = old ? oldFreeSeat((OldRide)i, t) : freeSeat((Ride)i, t);
        if (seat >= 0) {
            add(w, i, g.gate, g.cents, true, name + ": " + g.verb + " (" + bucks(g.cents) + ")");
            return;
        }
        // Not now: how long until the first car that comes home.
        float wait = 1e9f;
        const int step = old ? 4 : i == (int)Ride::Flume ? 4 : 2;
        for (int k = 0; k < g.seats; k += step) {
            const float left = old ? oldSeatLeft((OldRide)i, t, k) : seatLeft((Ride)i, t, k);
            if (left < 0) wait = std::min(wait, -left);
        }
        add(w, i, g.gate, g.cents, false, name + (wait < 1e8f ? ": the next in " + std::to_string((int)std::ceil(wait)) + " s" : ": in a moment"));
    };
    if (feet.x > kX0 - 30) {
        for (int i = 0; i < kRides; ++i) gate(false, i);
        for (int i = 0; i < kStalls; ++i) {
            const StallAt& s = stallAt((Stall)i);
            const Vec3 p = stallPoint((Stall)i, Vec3(0, 0, (Stall)i == Stall::Striker ? 1.5f : kStallHand));
            // A long counter is reached anywhere along it.
            const Vec3 r = stallWay((Stall)i, Vec3(1, 0, 0));
            const float along = clampf(dot(feet - p, r), -s.half + .6f, s.half - .6f);
            if (!near_(p + r * along, kNotice)) continue;
            const bool open = openAt(hour, 11, 1);
            add(What::Stall, i, near_(p + r * along, kReach) ? p + r * along : p, s.cents, open,
                std::string(s.name) + (open ? ": play (" + bucks(s.cents) + ")" : ": shutters down until eleven"));
        }
        if (near_(kDesk, kNotice)) add(What::Desk, 0, kDesk, 0, true, "PRIZES: change " + std::to_string(m_tickets) + " tickets");
        for (size_t i = 0; i < shoreGlasses().size(); ++i)
            if (near_(shoreGlasses()[i], 5)) add(What::Glasses, (int)i, shoreGlasses()[i], kGlassesCents, true, "Telescope: look out to sea (0.25)");
        for (size_t i = 0; i < shoreScales().size(); ++i)
            if (near_(shoreScales()[i], 5)) add(What::Scales, (int)i, shoreScales()[i], kScalesCents, true, "Your weight and your fortune (0.25)");
    }
    if (feet.x < 2360)
        for (int i = 0; i < kOldRides; ++i) gate(true, i);
    std::sort(
        m_offers.begin(), m_offers.end(), [&](const ShoreOffer& a, const ShoreOffer& b) { return lengthXZ(a.pos - feet) < lengthXZ(b.pos - feet); });
    return m_offers;
}

void ShoreRides::take(const ShoreFeed& f, const ShoreOffer& o) {
    using What = ShoreOffer::What;
    if (!o.open) {
        m_out.say = o.text;
        return;
    }
    if (f.cash < o.cents) {
        m_out.say = "You are short of " + bucks(o.cents);
        return;
    }
    m_from = f.feet;
    m_since = m_yaw = m_pitch = 0;
    m_moved = false;
    m_note.clear();
    switch (o.what) {
    case What::Ride:
    case What::OldRide: {
        m_old = o.what == What::OldRide;
        m_ride = o.index;
        m_seat = m_old ? oldFreeSeat((OldRide)o.index, f.t) : freeSeat((Ride)o.index, f.t);
        if (m_seat < 0) {
            m_out.say = "It has just gone";
            return;
        }
        m_at = At::Ride;
        if (!m_old && (Ride)m_ride == Ride::Dodgems) {
            const Dodgem d = dodgem(f.t, m_seat);
            m_car = { d.at, Vec3(), d.yaw, 0, 0 };
        }
        m_lastAt = seatPose(f.t).pos;
        m_lastV = Vec3();
        m_out.cue = ShoreCue::Board;
        break;
    }
    case What::Stall:
        m_at = At::Stall;
        m_game = ShoreStall::make((Stall)o.index, (uint32_t)(++m_plays) * 7919u + (uint32_t)(int64_t)f.t);
        m_out.cue = ShoreCue::Coin;
        break;
    case What::Desk: m_at = At::Desk; break;
    case What::Glasses:
        m_at = At::Glasses;
        m_from = shoreGlasses()[(size_t)o.index];
        m_out.cue = ShoreCue::Coin;
        break;
    case What::Scales: {
        static const char* const card[8] = { "Good news comes by water", "Do not lend him the ladder",
            "Somebody at the rail is thinking of you. It is a gull", "You will find what you lost, and wonder why you wanted it",
            "A short journey, uphill", "Buy the second ice", "Your lucky number is taken", "Tomorrow, but later" };
        char s[120];
        std::snprintf(s, sizeof(s), "%d pounds. \"%s\"", 171 + (int)(((int64_t)f.t / 60) % 5), card[(uint64_t)((int64_t)f.t / 7) % 8]);
        m_out.say = s;
        m_out.cue = ShoreCue::Coin;
        break;
    }
    }
    m_out.cueAt = o.pos;
    m_out.cash -= o.cents;
}

void ShoreRides::look(const ShoreFeed& f, float left, float right, float down, float up) {
    m_yaw = clampf(m_yaw + f.turn, -left, right);
    m_pitch = clampf(m_pitch + f.nod, -down, up);
}
void ShoreRides::off(const Vec3& feet, float yaw) {
    m_out.put = true;
    m_out.feet = feet;
    m_out.yaw = yaw;
    m_out.holds = false;
    m_at = At::Foot;
    m_game.reset();
}
void ShoreRides::drop() {
    m_at = At::Foot;
    m_game.reset();
    m_scene = ShoreScene{};
    m_out = ShoreAnswer{};
}

const ShoreOffer* ShoreRides::within(const std::vector<ShoreOffer>& all, const Vec3& feet) {
    for (const ShoreOffer& o : all)
        if (lengthXZ(o.pos - feet) < kReach) return &o;
    return nullptr;
}

const ShoreAnswer& ShoreRides::update(const ShoreFeed& f) {
    m_out = ShoreAnswer{};
    m_scene.flying.clear();
    m_scene.ride = m_scene.seat = m_scene.dodgem = m_scene.stall = m_scene.gun = -1;
    m_scene.jet = 0;
    m_since += f.dt;
    switch (m_at) {
    case At::Foot:
        if (f.use)
            if (const ShoreOffer* o = within(offers(f.t, f.hour, f.feet), f.feet)) take(f, *o);
        if (m_at != At::Foot) {
            ShoreFeed first = f;
            first.use = first.leave = first.fire = false;
            first.dt = first.turn = first.nod = 0;
            first.pick = -1;    // the camera is ours from this very frame
            m_at == At::Ride ? ride(first) : m_at == At::Stall ? stall(first) : m_at == At::Desk ? desk(first) : glasses(first);
        }
        break;
    case At::Ride: ride(f); break;
    case At::Stall: stall(f); break;
    case At::Desk: desk(f); break;
    case At::Glasses: glasses(f); break;
    }
    return m_out;
}

// ==================================== aboard ====================================
nyshore::Pose ShoreRides::seatPose(double t) const { return m_old ? oldSeat((OldRide)m_ride, t, m_seat) : seat((Ride)m_ride, t, m_seat); }
float ShoreRides::seatWait(double t) const { return m_old ? oldSeatLeft((OldRide)m_ride, t, m_seat) : seatLeft((Ride)m_ride, t, m_seat); }

void ShoreRides::ride(const ShoreFeed& f) {
    const bool drives = !m_old && (Ride)m_ride == Ride::Dodgems, wheel = m_old && (OldRide)m_ride == OldRide::Wheel;
    const RideInfo& info = m_old ? oldRideInfo((OldRide)m_ride) : rideInfo((Ride)m_ride);
    m_wait = seatWait(f.t);
    if (drives) {
        drive(f);
        m_scene.dodgem = m_seat;
    }
    nyshore::Pose p = seatPose(f.t);
    if (drives) {
        p.fwd = Vec3(std::sin(m_car.yaw), 0, std::cos(m_car.yaw));
        p.pos = m_car.at + Vec3(0, .50f, 0) - p.fwd * .30f;
    }
    m_scene.ride = m_old ? -1 : m_ride;
    m_scene.seat = m_old ? -1 : m_seat;

    m_out.holds = m_out.sits = true;
    m_out.hips = p.pos;
    m_out.facing = p.fwd;
    // The head: up from the hips, a little forward, and he may look about him. The view
    // leans with the seat, but only half as far: a whole tilt makes people ill.
    const Vec3 r = p.right();
    look(f, 2.4f, 2.4f, 1.1f, 1.1f);
    const Vec3 way = p.fwd * (std::cos(m_yaw) * std::cos(m_pitch)) + r * (std::sin(m_yaw) * std::cos(m_pitch)) + p.up * std::sin(m_pitch);
    m_out.eye = p.pos + p.up * .74f + p.fwd * .06f;
    m_out.target = m_out.eye + way * 10.0f;
    m_out.up = normalizeSafe(p.up + Vec3(0, 1, 0), Vec3(0, 1, 0));
    // What the body feels: shaking with the speed and with every jerk.
    if (f.dt > 1e-4f) {
        const Vec3 v = (p.pos - m_lastAt) * (1 / f.dt);
        const float jerk = length(v - m_lastV) / std::max(f.dt, .008f), speed = length(v);
        if (m_since > .3f) m_out.shake = clampf(.012f * std::max(0.0f, speed - 5) + .010f * std::max(0.0f, jerk - 9), 0, 1);
        m_out.fov = 65 + clampf(speed - 7, 0, 14) * .9f;
        m_lastV = v;
    }
    m_lastAt = p.pos;
    if (!m_old && (Ride)m_ride == Ride::Flume) {
        const float s = channel().when(f.t, m_seat / 4, kLogs), before = channel().when(f.t - f.dt, m_seat / 4, kLogs), at = flumeMarks().splash;
        if (before < at && s >= at) {
            m_out.cue = ShoreCue::Splash;
            m_out.cueAt = p.pos;
            m_out.say = "Soaked";
            m_out.shake = 1;
        }
    }
    if (drives && m_car.jolt > .95f) {
        m_out.cue = ShoreCue::Bump;
        m_out.cueAt = m_car.at;
    }
    if (drives) m_out.shake = std::max(m_out.shake, .6f * sq(m_car.jolt));

    if (m_wait < 0 && !m_moved) {
        m_moved = true;
        m_out.cue = ShoreCue::Start;
        m_out.cueAt = p.pos;
    }
    // Home again: it lets him out by itself. The wheel goes round and round, and is left at the platform when he likes.
    const bool still = m_wait > 0 && (!wheel || m_wait > .4f);
    if (m_moved && still && !wheel) {
        ++m_ridden;
        m_out.cue = ShoreCue::Stop;
        if (drives) {
            char s[64];
            std::snprintf(s, sizeof(s), m_car.bumps == 1 ? "One bump" : "%d bumps given and taken", m_car.bumps);
            m_out.say = s;
        }
        off(info.off, std::atan2(info.off.x - info.gate.x, info.off.z - info.gate.z));
        if (length(info.off - info.gate) < .1f || m_old) m_out.yaw = 0;    // out to the north, to the park
        return;
    }
    if (f.leave) {
        if (still) {
            if (m_moved) ++m_ridden;
            off(info.off, 0);
        } else m_out.say = wheel ? "Not up here. At the platform" : "Sit down! It is moving";
    }
}

// The dodgem is his: rubber tyres on a steel floor, a motor that pulls the way the
// wheel points, and eleven others who run by the clock and give way to nobody.
void ShoreRides::drive(const ShoreFeed& f) {
    m_car.jolt = std::max(0.0f, m_car.jolt - 2.4f * f.dt);
    const Plot floor = dodgemFloor();
    if (!dodgemsRun(f.t)) {
        // The current is off. Standing he waits in his own place; afterwards the car is walked back to it.
        const Dodgem home = dodgem(f.t, m_seat);
        if (m_moved) {
            m_car.at = home.at;
            m_car.yaw = home.yaw;
        }
        m_car.v = Vec3();
    }
    const int steps = std::clamp((int)std::ceil(f.dt * 120), 1, 30);
    const float dt = f.dt / (float)steps;
    for (int k = 0; k < steps && dodgemsRun(f.t); ++k) {
        const double t = f.t - (double)(dt * (float)(steps - 1 - k));
        const Vec3 fwd(std::sin(m_car.yaw), 0, std::cos(m_car.yaw)), right(fwd.z, 0, -fwd.x);
        const float along = dot(m_car.v, fwd), across = dot(m_car.v, right);
        m_car.yaw = wrapPi(m_car.yaw + clampf(f.steer, -1, 1) * 2.1f * dt * clampf(along / 1.4f, -1, 1) * (1 - .35f * m_car.jolt));
        const float pull = clampf(f.gas, -1, 1) * (f.gas > 0 ? 3.6f : 2.6f) - 1.05f * along;    // about 3.4 m/s at most
        m_car.v += (fwd * pull - right * (5.0f * across)) * dt;
        m_car.at += m_car.v * dt;
        float give = 4.5f * dt;
        auto hit = [&](const Vec3& n, float deep, const Vec3& other) {
            const float push = std::min(deep, give);    // squeezed between two, it is pushed out, not thrown out
            give -= push;
            m_car.at += n * push;
            const float in = dot(m_car.v - other, n);
            if (in >= 0) return;
            m_car.v -= n * (1.65f * in);
            if (in < -.45f && m_car.jolt < .7f) {
                m_car.jolt = 1;
                ++m_car.bumps;
                m_car.yaw += .22f * (dot(n, right) > 0 ? 1.0f : -1.0f);
            }
        };
        const float r = kDodgemR;
        if (m_car.at.x < floor.x0 + r) hit(Vec3(1, 0, 0), floor.x0 + r - m_car.at.x, Vec3());
        if (m_car.at.x > floor.x1 - r) hit(Vec3(-1, 0, 0), m_car.at.x - floor.x1 + r, Vec3());
        if (m_car.at.z < floor.z0 + r) hit(Vec3(0, 0, 1), floor.z0 + r - m_car.at.z, Vec3());
        if (m_car.at.z > floor.z1 - r) hit(Vec3(0, 0, -1), m_car.at.z - floor.z1 + r, Vec3());
        for (int i = 0; i < kDodgemCars; ++i) {
            if (i == m_seat) continue;
            const Dodgem d = dodgem(t, i);
            const Vec3 gap = m_car.at - d.at;
            const float between = lengthXZ(gap);
            if (between < 2 * r && between > 1e-3f)
                hit(Vec3(gap.x / between, 0, gap.z / between), 2 * r - between, Vec3(std::sin(d.yaw), 0, std::cos(d.yaw)) * d.speed);
        }
        const float v = length(m_car.v);
        if (v > 6) m_car.v = m_car.v * (6 / v);    // hit from two sides at once
        // Between a car and the rail there may be no room for all: the rail wins.
        m_car.at.x = clampf(m_car.at.x, floor.x0 + r, floor.x1 - r);
        m_car.at.z = clampf(m_car.at.z, floor.z0 + r, floor.z1 - r);
    }
    nyshore::Pose p;
    p.pos = m_car.at;
    p.fwd = Vec3(std::sin(m_car.yaw), 0, std::cos(m_car.yaw));
    m_scene.dodgemAt = p.mat();
}

// ================================ at the counter ================================
void ShoreRides::stall(const ShoreFeed& f) {
    const Stall s = m_game->game();
    const Vec3 x = stallWay(s, Vec3(1, 0, 0)), z = stallWay(s, Vec3(0, 0, 1));
    // The aim is held to what a counter lets one turn to; nobody's hand is quite steady.
    look(f, 1.0f, 1.0f, .7f, .9f);
    const float facing = std::atan2(-z.x, -z.z);
    const Vec3 way = lookOf(
        facing + m_yaw + .0035f * std::sin((float)std::fmod(f.t, 1000.0) * 1.9f), m_pitch + .0030f * std::sin((float)std::fmod(f.t, 1000.0) * 2.7f));
    ShoreAim a;
    a.t = f.t;
    a.dir = Vec3(dot(way, x), way.y, dot(way, z));
    a.held = f.fire;
    m_game->step(a, f.dt);
    m_game->show(f.t, m_scene);
    m_scene.stall = (int)s;
    m_out.holds = true;
    m_out.eye = stallPoint(s, m_game->eye());
    m_out.target = m_out.eye + way * 5.0f;
    m_out.fov = s == Stall::Gallery ? 46.0f : s == Stall::Striker ? 74.0f : 58.0f;
    const Vec3 at = stallPoint(s, Vec3(m_game->eye().x, 0, m_game->eye().z));
    m_out.feet = at;
    m_out.yaw = facing;
    m_out.cue = m_game->takeCue();
    m_out.cueAt = stallPoint(s, Vec3(0, 1.4f, -2.5f));
    if (m_game->over()) {
        const int won = m_game->prize(), paid = shoreTickets(won);
        static const char* const what[4] = { "Nothing this time.", "A small one.", "Very nice.", "The big one!" };
        m_tickets += paid;
        m_best[(int)s] = std::max(m_best[(int)s], m_game->score());
        m_out.say = std::string(what[won]) + " " + std::to_string(paid) + " tickets";
        off(at, facing);
    } else if (f.leave) off(at, facing);
}

void ShoreRides::desk(const ShoreFeed& f) {
    m_out.holds = true;
    m_out.eye = kDesk + Vec3(0, 1.62f, 0);
    m_out.target = kDesk + Vec3(4, 1.45f, 0);
    m_out.feet = kDesk;
    m_out.yaw = HALF_PI;
    if (f.pick >= 0 && f.pick < kShorePrizes) {
        const ShorePrize& p = shorePrize(f.pick);
        if (m_tickets < p.tickets) m_note = "For " + std::string(p.name) + " you need " + std::to_string(p.tickets - m_tickets) + " more";
        else {
            m_tickets -= p.tickets;
            m_owns.push_back(f.pick);
            m_note = "Yours: " + std::string(p.name);
            m_out.cue = ShoreCue::Ticket;
            m_out.cueAt = kDesk;
        }
        m_out.say = m_note;
    }
    if (f.leave) off(kDesk, HALF_PI);
}

void ShoreRides::glasses(const ShoreFeed& f) {
    ShoreFeed slow = f;    // through nine degrees the hand has to be slow
    slow.turn *= .16f;
    slow.nod *= .16f;
    look(slow, 1.2f, 1.2f, .22f, .35f);
    const float yaw = PI + m_yaw;
    m_out.holds = true;
    m_out.eye = m_from + Vec3(0, 1.45f, -.35f);
    m_out.target = m_out.eye + lookOf(yaw, m_pitch) * 50.0f;
    m_out.fov = 9.0f;
    m_out.feet = m_from;
    m_out.yaw = yaw;
    if (m_since > kLook) {
        m_out.say = "The shutter drops. Another quarter?";
        m_out.cue = ShoreCue::Clatter;
    }
    if (m_since > kLook || f.leave) off(m_from, yaw);
}

// ================================== in words ==================================
void ShoreRides::lines(std::vector<std::string>& out) const {
    out.clear();
    char s[160];
    switch (m_at) {
    case At::Foot: break;
    case At::Ride: {
        const bool drives = !m_old && (Ride)m_ride == Ride::Dodgems, wheel = m_old && (OldRide)m_ride == OldRide::Wheel;
        out.push_back((m_old ? oldRideInfo((OldRide)m_ride) : rideInfo((Ride)m_ride)).name);
        if (m_wait > 0 && wheel) out.push_back("At the platform: get off now, or go round again");
        else if (m_wait > 0) {
            std::snprintf(s, sizeof(s), "Starts in %d s. You can still get off", (int)std::ceil(m_wait));
            out.push_back(s);
        } else if (drives) {
            std::snprintf(s, sizeof(s), "%d bumps. %d s left", m_car.bumps, (int)std::ceil(-m_wait));
            out.push_back(s);
        } else {
            std::snprintf(s, sizeof(s), wheel ? "The platform in %d s" : "Home in %d s", (int)std::ceil(-m_wait));
            out.push_back(s);
        }
        break;
    }
    case At::Stall:
        out.push_back(stallAt(m_game->game()).name);
        m_game->line(s, (int)sizeof(s));
        out.push_back(s);
        break;
    case At::Desk:
        std::snprintf(s, sizeof(s), "%d tickets", m_tickets);
        out.push_back(s);
        if (!m_note.empty()) out.push_back(m_note);
        break;
    case At::Glasses:
        std::snprintf(s, sizeof(s), "%d s left", (int)std::ceil(std::max(0.0f, kLook - m_since)));
        out.push_back(s);
        break;
    }
}

std::string ShoreRides::save() const {
    std::ostringstream o;
    o << "shore 1\ntickets " << m_tickets << "\nridden " << m_ridden << "\nbest";
    for (int b : m_best) o << ' ' << b;
    o << "\nowns";
    for (int p : m_owns) o << ' ' << p;
    o << '\n';
    return o.str();
}
bool ShoreRides::load(const std::string& text) {
    std::istringstream in(text);
    std::string line, key;
    if (!std::getline(in, line) || line != "shore 1") return false;
    while (std::getline(in, line)) {
        std::istringstream l(line);
        int v;
        l >> key;
        if (key == "tickets" && l >> v) m_tickets = std::clamp(v, 0, 1000000);
        else if (key == "ridden" && l >> v) m_ridden = std::max(0, v);
        else if (key == "best") {
            for (int& b : m_best)
                if (l >> v) b = std::max(0, v);
        } else if (key == "owns") {
            m_owns.clear();
            while (l >> v)
                if (v >= 0 && v < kShorePrizes && m_owns.size() < 500) m_owns.push_back(v);
        }
    }
    return true;
}
}    // namespace pm
