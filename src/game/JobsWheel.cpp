// JobsWheel.cpp - work done at the wheel: the cab, the parcel round, the bus, the tow truck.
#include "Jobs.h"
#include "../world/LandHeight.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace pm {
using namespace jobtune;
namespace {

template <class... A> std::string text(const char* fmt, A... a) {
    char b[200];
    std::snprintf(b, sizeof b, fmt, a...);
    return b;
}
std::string metres(float d) { return d >= 995.0f ? text("%.1f km", d * 0.001f) : text("%.0f m", std::floor(d / 10.0f + 0.5f) * 10.0f); }

// What a passenger feels of the driving: speeding up, braking and cornering, with
// the shake of a single frame taken out of it.
struct Comfort {
    float v = 0.0f, along = 0.0f, across = 0.0f, yaw = 0.0f;
    bool  known = false;
    void feel(const JobFeed& f) {
        if (known) {
            const float a = (f.speed - v) / f.dt, turn = std::remainder(f.yaw - yaw, TWO_PI) / f.dt;
            along = damp(along, clampf(a, -30.0f, 30.0f), 5.0f, f.dt);
            across = damp(across, clampf(turn * f.speed, -30.0f, 30.0f), 5.0f, f.dt);
        }
        known = true;
        v = f.speed;
        yaw = f.yaw;
    }
    float felt() const { return std::sqrt(sq(along) + sq(across)); }
};

// ==================================== the cab ====================================
class CabJob : public Job {
    enum class Stage { Fetch, Board, Ride, Pay };
    enum Who { Easy = 0, Hurry, Nervous, Sights };
    Stage m_stage = Stage::Fetch;
    int   m_fare = 0, m_strikes = 0, m_paid = 0;
    float m_mood = 1.0f, m_moods = 0.0f, m_out = 0.0f, m_quiet = 0.0f;
    bool  m_late = false, m_seen = false;
    Comfort m_ride;

    const JobSpot& up() const { return stop(2 * m_fare); }
    const JobSpot& drop() const { return stop(2 * m_fare + 1); }
    int fares() const { return stops() / 2; }
    int who() const { return up().tag; }

    void begin(const JobFeed&) override { m.steps = fares(); fetch(); }
    void fetch() {
        m_stage = Stage::Fetch;
        m.aboard = 0;
        m.mood = -1.0f;
        aimAt(up(), true);
        // The first is there when you are; the others wait only so long.
        if (m_fare == 0) stopClock();
        else clock(jobLimit(JobKind::Cab, m_offer.level, up().due) + 25.0f);
    }
    void next(bool lost) {
        if (lost && ++m_strikes >= kStrikes) { fail(JobFail::WalkedOut); return; }
        if (++m_fare < fares()) { fetch(); return; }
        if (m_paid == 0) fail(JobFail::WalkedOut);
        else finish(m_moods / (float)fares());
    }
    void timeUp() override {
        if (m_stage == Stage::Fetch) { say("The passenger took another cab"); next(true); }
        else m_late = true;
    }
    void hello() {
        static const char* const kSay[4][3] = {
            { "\"%s, please. No hurry.\"", "\"Do you know %s? Take me there.\"", "\"%s. Lovely day for it.\"" },
            { "\"%s, and step on it!\"", "\"I should be at %s already.\"", "\"%s. There is something in it if you are quick.\"" },
            { "\"%s. Slowly, please, slowly.\"", "\"%s, and no racing. My stomach.\"", "\"Gently to %s, if you would.\"" },
            { "\"%s, but by way of something worth seeing.\"", "\"We are only here for a day. %s in the end.\"", "\"%s. Show us a little on the way.\"" } };
        say(text(kSay[who()][m_rng.dice(3)], drop().name.c_str()));
    }
    void upset(float by, const char* words) {
        m_mood -= by;
        if (m_quiet <= 0.0f && words) { say(words); m_quiet = 6.0f; }
    }
    void ride(const JobFeed& f) {
        m_ride.feel(f);
        m_quiet -= f.dt;
        const float care = who() == Nervous ? 1.7f : 1.0f;
        if (f.crashes > 0) upset(care * (kCrashMood + kCrashMoodPerMs * f.crashHard), "\"Look where you are going!\"");
        if (m_ride.felt() > kRoughAccel) upset(care * kRoughMood * (m_ride.felt() - kRoughAccel) * 0.4f * f.dt, "\"Easy!\"");
        if (who() == Nervous && f.speed > kNervousSpeed && std::fabs(Land::over(f.pos)) < 2.0f) upset(0.03f * f.dt, "\"Not so fast, please.\"");
        if (m_late) upset((who() == Hurry ? 1.6f : 1.0f) * kLateMood * f.dt, "\"This is taking for ever.\"");
        if (!atWheel(f.vehicle)) {
            m_out += f.dt;
            if (m_out > 8.0f) upset(0.05f * f.dt, "\"Hello? Where are you going?\"");
        } else m_out = 0.0f;
        if (who() == Sights && !m_seen && lengthXZ(f.pos - drop().look) < kSightPass) {
            m_seen = true;
            say("\"Look at that! " + drop().extra + "!\"");
        }
        m.mood = saturate(m_mood);
        if (m_mood <= 0.0f && std::fabs(f.speed) < 3.0f) {
            say("The passenger got out without paying");
            next(true);
            return;
        }
        // The one who wants the sights is driven past them first.
        const bool detour = who() == Sights && !m_seen;
        aimAt(drop(), true);
        if (detour) { m.target = drop().look; m.targetRadius = kSightPass; }
        m.objective = "Drive to " + (detour ? drop().extra : drop().name);
        static const char* const kHow[4] = { "in no hurry", "in a hurry", "nervous", "here for the sights" };
        m.detail = std::string("The passenger is ") + kHow[who()] + (m_late ? ", and late" : "");
        if (!pulledUp(f, drop())) return;
        m_stage = Stage::Pay;
        const float quick = m_late ? 0.0f : saturate(2.2f * m.timeLeft / std::max(m.timeFull, 1.0f));
        const int fare = jobPay(JobKind::Cab, m_offer.level, drop().metres, drop().due + kBoarding);
        float tip = (float)fare * kRate[(int)JobKind::Cab].bonus * saturate(m_mood);
        tip *= who() == Hurry ? quick : who() == Sights ? (m_seen ? 1.0f : 0.25f) : 0.4f + 0.6f * quick;
        earn("Fare to " + drop().name, fare, true);
        earn("Tip", (int)std::lround(tip), true);
        m_moods += saturate(m_mood);
        ++m_paid;
        stopClock();
        say(m_mood > 0.75f ? "\"Thank you! Keep the change.\"" : m_mood > 0.35f ? "\"Here you are.\"" : "\"I shall write to somebody about this.\"");
    }
    void step(const JobFeed& f) override {
        m.step = m_fare;
        m.progress = ((float)m_fare + (m_stage == Stage::Ride ? 0.4f : m_stage == Stage::Pay ? 0.9f : 0.0f)) / (float)fares();
        switch (m_stage) {
        case Stage::Fetch:
            prop(JobThing::Person, up().walk, up().yaw - HALF_PI, m_fare);
            m.objective = "Pick up the passenger at " + up().name;
            m.detail = atWheel(f.vehicle) ? metres(lengthXZ(f.pos - up().at)) + " away" : "You need a car for this";
            if (hold(f, pulledUp(f, up()), kBoarding)) {
                m_stage = Stage::Ride;
                m_mood = 1.0f;
                m_late = m_seen = false;
                m_out = m_quiet = 0.0f;
                m_ride = Comfort();
                m.aboard = who() == Sights ? 2 : 1;
                float given = jobLimit(JobKind::Cab, m_offer.level, drop().due);
                if (who() == Hurry) given *= 0.88f;
                clock(given);
                hello();
            }
            break;
        case Stage::Ride: ride(f); break;
        case Stage::Pay:
            m.objective = "Let the passenger out";
            m.detail.clear();
            if (hold(f, std::fabs(f.speed) < 3.0f, 2.0f)) next(false);
            break;
        default: break;
        }
    }
};

// ================================ the parcel round ================================
class ParcelJob : public Job {
    std::vector<char> m_done, m_broken;
    std::vector<float> m_by;                       // an express parcel's hour, in seconds from loading
    int   m_now = 1, m_broke = 0, m_expressOk = 0;
    float m_clock = -1.0f;
    Vec3  m_van;
    bool  m_haveVan = false;

    void begin(const JobFeed&) override {
        m_done.assign((size_t)stops(), 0);
        m_broken.assign((size_t)stops(), 0);
        m_by.assign((size_t)stops(), 0.0f);
        float t = 0.0f;
        for (int i = 1; i < stops(); ++i) { t += stop(i).due; if (stop(i).tag) m_by[(size_t)i] = 1.35f * t + 45.0f; }
        m.steps = stops() - 1;
    }
    int left() const { int n = 0; for (int i = 1; i < stops(); ++i) n += !m_done[(size_t)i]; return n; }
    void pick(int dir) {
        for (int k = 0; k < stops(); ++k) {
            m_now += dir;
            if (m_now >= stops()) m_now = 1;
            if (!m_done[(size_t)m_now]) return;
        }
    }
    void crash(const JobFeed& f) {
        if (f.crashes <= 0 || f.crashHard < kParcelBreak || !atWheel(f.vehicle)) return;
        // Something at the back falls over.
        std::vector<int> whole;
        for (int i = 1; i < stops(); ++i) if (!m_done[(size_t)i] && !m_broken[(size_t)i]) whole.push_back(i);
        if (whole.empty()) return;
        m_broken[(size_t)whole[(size_t)m_rng.dice((int)whole.size())]] = 1;
        ++m_broke;
        say("Something broke in the back");
        if (2 * m_broke > stops() - 1) fail(JobFail::Damaged);
    }
    void deliver() {
        const size_t i = (size_t)m_now;
        m_done[i] = 1;
        const int each = std::max(1, m_offer.pay / (stops() - 1));
        earn("Parcel, " + stop(m_now).name, m_broken[i] ? each / 3 : each);
        if (m_by[i] > 0.0f) {
            if (m_clock <= m_by[i]) { earn("Express, in time", (int)(kExpressPay * (1.0f + kLevelPay * (float)(m_offer.level - 1)))); ++m_expressOk; }
            else say("The express parcel came too late");
        } else say(m_broken[i] ? "\"This is in pieces.\"" : "Delivered");
        if (left()) { pick(1); return; }
        const float time = saturate(2.0f * m.timeLeft / std::max(m.timeFull, 1.0f)), whole = 1.0f - (float)m_broke / (float)(stops() - 1);
        const float well = 0.55f * whole + 0.45f * time;
        earn("For a round done well", (int)std::lround((float)m_offer.pay * kRate[(int)JobKind::Parcels].bonus * well));
        finish(well);
    }
    void step(const JobFeed& f) override {
        m.step = stops() - 1 - left();
        m.progress = (float)m.step / (float)m.steps;
        m.aboard = 0;
        if (atWheel(f.vehicle)) { m_van = f.pos; m_haveVan = true; }
        if (m_clock < 0.0f) {
            aimAt(stop(0), true);
            m.objective = "Load the van at the depot, " + stop(0).name;
            m.detail = text("%d parcels", stops() - 1);
            for (int i = 1; i < stops(); ++i) prop(JobThing::Parcel, stop(0).walk + Vec3(0.5f * (float)(i % 3), 0.4f * (float)(i / 3), 0), 0, i);
            if (hold(f, pulledUp(f, stop(0)), 4.0f)) { m_clock = 0.0f; clock(m_offer.limit); say("Loaded. Mind the corners."); }
            return;
        }
        m_clock += f.dt;
        crash(f);
        if (!m.running()) return;
        m.aboard = left();
        if (f.next) pick(1);
        // Whichever address you have stopped at is the one you mean.
        if (atWheel(f.vehicle))
            for (int i = 1; i < stops(); ++i) if (!m_done[(size_t)i] && pulledUp(f, stop(i))) { m_now = i; break; }
        const JobSpot& to = stop(m_now);
        const size_t n = (size_t)m_now;
        const bool parked = m_haveVan && lengthXZ(m_van - to.at) < kVanNear;
        m.detail = text("%d left%s", left(), left() > 1 ? "   next key: another address" : "");
        if (m_by[n] > 0.0f) m.detail = m_clock < m_by[n] ? text("Express: %.0f s left for this one", (double)(m_by[n] - m_clock)) : "Express, but too late for that";
        if (!parked) {
            aimAt(to, true);
            m.objective = "Drive to " + to.name;
            hold(f, false, 1.0f);
            if (!atWheel(f.vehicle) && m_haveVan) { m.objective = "Back to the van"; m.target = m_van; m.targetDriving = false; }
            return;
        }
        prop(JobThing::Person, to.walk + normalizeSafe(to.walk - to.at, Vec3(1, 0, 0)) * 0.9f, to.yaw - HALF_PI, m_now);
        aimAt(to, false);
        m.objective = atWheel(f.vehicle) ? "Get out and take the parcel to the door" : "Hand over the parcel at " + to.name;
        if (hold(f, standsAt(f, to.walk), 1.2f)) deliver();
    }
};

// ===================================== the bus =====================================
class BusJob : public Job {
    int   m_at = 0, m_missed = 0, m_on = 0, m_off = 0, m_wait = 0, m_onTime = 0, m_carried = 0;
    float m_clock = -1.0f, m_near = 1e9f, m_mood = 1.0f, m_quiet = 0.0f;
    bool  m_served = false, m_open = false;
    Comfort m_ride;

    void begin(const JobFeed& f) override { m.steps = stops(); people(f.hour); }
    // Who stands at the stop, by the hour, and who wants to get off there.
    void people(float hour) {
        const float rush = std::exp(-sq((hour - 8.5f) / 1.6f)) + std::exp(-sq((hour - 17.5f) / 1.8f));
        const float night = hour < 5.5f || hour > 22.5f ? 0.35f : 1.0f;
        const bool last = m_at + 1 == stops();
        m_wait = last ? 0 : std::max(1, (int)std::lround((2.0f + 7.0f * m_rng.unit()) * (0.8f + rush) * night));
        m_off = last ? m.aboard : m_at == 0 ? 0 : std::min(m.aboard, (int)std::lround((float)m.aboard * m_rng.in(0.15f, 0.5f)));
        m_on = std::min(m_wait, kBusSeats - m.aboard + m_off);
        m_served = m_open = false;
        m_near = 1e9f;
    }
    float leaveAt() const { return stop(m_at).due + kDoors + 6.0f; }
    void timeUp() override {}
    void onward(const JobFeed& f) {
        if (m_at + 1 < stops()) { ++m_at; people(f.hour); return; }
        const float punctual = (float)m_onTime / (float)stops(), well = saturate(0.55f * punctual + 0.45f * m_mood - 0.12f * (float)m_missed);
        earn("Shift on the line", m_offer.pay);
        earn(text("%d fares", m_carried), m_carried / 4);
        earn("To the timetable", (int)std::lround((float)m_offer.pay * kRate[(int)JobKind::Bus].bonus * well));
        finish(well);
    }
    void miss(const JobFeed& f) {
        say("Stop missed: " + stop(m_at).name);
        m_mood -= 0.1f;
        if (++m_missed >= kBusMissed) { fail(JobFail::MissedStops); return; }
        onward(f);
    }
    void step(const JobFeed& f) override {
        const JobSpot& to = stop(m_at);
        m.step = m_at;
        m.progress = (float)m_at / (float)stops();
        m.mood = saturate(m_mood);
        aimAt(to, true);
        m.timeLeft = -1.0f;
        for (int i = 0; i < std::min(m_open ? 0 : m_wait, 8); ++i)
            prop(JobThing::Person, to.walk - Vec3(std::sin(to.yaw), 0, std::cos(to.yaw)) * (0.9f * (float)i), to.yaw - HALF_PI, i);
        if (m_clock >= 0.0f) m_clock += f.dt;
        m_quiet -= f.dt;
        m_ride.feel(f);
        if (m.aboard > 0) {
            if (f.crashes > 0) { m_mood -= 0.12f + 0.02f * f.crashHard; say("The passengers are thrown about"); }
            else if (m_ride.felt() > kRoughAccel) {
                m_mood -= kRoughMood * 0.3f * (m_ride.felt() - kRoughAccel) * f.dt;
                if (m_quiet <= 0.0f) { say("\"Hold on tight!\""); m_quiet = 8.0f; }
            }
            m_mood = std::max(m_mood, 0.0f);
            if (m_mood <= 0.0f) { fail(JobFail::WalkedOut); return; }
        }
        const float away = lengthXZ(f.pos - to.at), late = m_clock - to.due;
        m_near = std::min(m_near, away);
        if (!m_served) {
            if (m_clock >= 0.0f) {
                m.timeLeft = std::max(-late, 0.0f);
                m.timeFull = std::max(m_at ? to.due - stop(m_at - 1).due : 1.0f, 1.0f);
            }
            m.objective = "Next stop: " + to.name;
            m.detail = m_clock < 0.0f ? "The clock starts when the doors open here"
                     : late > kBusPunctual ? text("%.0f s late, %d aboard", (double)late, m.aboard) : text("%d aboard, %d waiting", m.aboard, m_wait);
            if (late > kBusLost) { fail(JobFail::TimeUp); return; }
            if (f.next || (m_near < 40.0f && away > 95.0f && m_clock >= 0.0f)) { miss(f); return; }
            const bool here = pulledUp(f, to) && lengthXZ(f.pos - to.at) < kKerbReach;
            if (here && !m_open) {
                m_open = true;
                if (m_clock < 0.0f) m_clock = to.due;
                else if (late < kBusPunctual) ++m_onTime;
                if (m_at == 0) ++m_onTime;
            }
            if (here) m.objective = "Doors open: wait for everybody";
            if (hold(f, here, kDoors + kBoardEach * (float)m_on + kAlightEach * (float)m_off)) {
                m.aboard += m_on - m_off;
                m_carried += m_on;
                m_served = true;
                if (m_at + 1 == stops()) onward(f);
            }
            return;
        }
        // Loaded. Not before the timetable says so.
        const float wait = leaveAt() - m_clock;
        aimAt(stop(m_at + 1), true);
        m.objective = wait > 0.0f ? "Wait for the timetable" : "Drive on";
        m.detail = text("%d aboard, next: %s", m.aboard, stop(m_at + 1).name.c_str());
        if (wait > 0.0f) { m.timeLeft = wait; m.timeFull = 12.0f; }
        if (away > 12.0f) {
            if (wait > kBusEarly) { m_mood -= 0.08f; say("You left early: somebody is running after the bus"); }
            onward(f);
        }
    }
};

// ================================== the tow truck ==================================
class TowJob : public Job {
    bool  m_hooked = false, m_began = false;
    int   m_drops = 0;
    float m_strain = 0.0f, m_damage = 0.0f, m_quiet = 0.0f, m_yaw = 0.0f;
    Vec3  m_car;
    Comfort m_ride;

    void begin(const JobFeed&) override {
        m_car = stop(0).at;
        m_yaw = stop(0).yaw;
        m_damage = m_offer.variant == 2 ? 0.15f : 0.0f;
        m.steps = 2;
    }
    int most() const { return m_offer.variant == 1 ? kTowDrops - 1 : kTowDrops; }
    // The car hangs from the truck's tail by its own nose and is pulled after it.
    void drag(const JobFeed& f) {
        const Vec3 hitch = f.pos - Vec3(std::sin(f.yaw), 0, std::cos(f.yaw)) * 3.0f;
        const Vec3 d(hitch.x - m_car.x, 0, hitch.z - m_car.z);
        const float len = lengthXZ(d);
        if (len > 0.1f) {
            m_yaw = std::atan2(d.x, d.z);
            m_car = m_car + d * ((len - 2.4f) / len);
        }
        m_car.y = f.pos.y;
    }
    void step(const JobFeed& f) override {
        m.step = m_hooked ? 1 : 0;
        m.mood = saturate(1.0f - m_damage);
        m_quiet -= f.dt;
        if (!m_hooked) {
            prop(JobThing::DeadCar, m_car, m_yaw, m_offer.variant);
            JobSpot there = stop(0);
            there.at = m_car;
            aimAt(there, true);
            m.progress = 0.1f;
            m.objective = m_drops ? "Pick the car up again" : "Get to the car at " + stop(0).name;
            m.detail = "Stop beside or in front of it and stand still";
            if (!m_began && pulledUp(f, there)) { m_began = true; clock(m_offer.limit); }
            if (hold(f, pulledUp(f, there), kHookTime)) {
                m_hooked = true;
                m_strain = 0.0f;
                m_ride = Comfort();
                m_car = f.pos - Vec3(std::sin(f.yaw), 0, std::cos(f.yaw)) * 5.4f;
                say("Hooked up");
            }
            return;
        }
        drag(f);
        m_ride.feel(f);
        prop(JobThing::TowedCar, m_car, m_yaw, m_offer.variant);
        aimAt(stop(1), true);
        const float whole = std::max(lengthXZ(stop(1).at - stop(0).at), 1.0f);
        m.progress = 0.2f + 0.8f * saturate(1.0f - lengthXZ(stop(1).at - f.pos) / whole);
        m.objective = "Tow it to " + stop(1).name;
        m.aboard = 1;
        if (f.crashes > 0) {
            m_damage += (m_offer.variant == 2 ? 1.4f : 1.0f) * (kTowDamage + kTowDamagePerMs * f.crashHard);
            m_strain += 0.05f * f.crashHard;
            say("The car behind took that too");
            if (m_damage > 0.8f) { fail(JobFail::Damaged); return; }
        }
        const float over = std::max(std::fabs(m_ride.across) - kTowCorner, 0.0f) * 0.22f + std::max(f.speed - kTowSpeed, 0.0f) * 0.09f;
        m_strain = std::max(m_strain + (over > 0.0f ? over : -0.25f) * f.dt, 0.0f);
        m.detail = m_strain > 0.45f ? "The strap is slipping: slow down" : text("The strap holds   condition %d%%", (int)(100.0f * (1.0f - m_damage)));
        if (m_strain > 0.45f && m_quiet <= 0.0f) { say("The strap creaks"); m_quiet = 5.0f; }
        if (m_strain >= 1.0f) {
            m_hooked = false;
            m.aboard = 0;
            m_damage += 0.08f;
            if (++m_drops >= most()) { fail(JobFail::Dropped); return; }
            say("The strap slipped and the car is loose");
            return;
        }
        if (pulledUp(f, stop(1))) {
            const float well = saturate(1.0f - m_damage - 0.2f * (float)m_drops) * (0.6f + 0.4f * saturate(2.5f * m.timeLeft / std::max(m.timeFull, 1.0f)));
            earn("Towing", m_offer.pay);
            earn("For the state it came in", (int)std::lround((float)m_offer.pay * kRate[(int)JobKind::Tow].bonus * well));
            if (m_damage > 0.3f) earn("Damage on the way", -(int)std::lround((float)m_offer.pay * 0.3f * m_damage));
            finish(well);
        }
    }
};

} // namespace

std::unique_ptr<Job> makeWheelJob(JobKind k) {
    switch (k) {
    case JobKind::Cab:     return std::make_unique<CabJob>();
    case JobKind::Parcels: return std::make_unique<ParcelJob>();
    case JobKind::Bus:     return std::make_unique<BusJob>();
    default:               return std::make_unique<TowJob>();
    }
}

} // namespace pm
