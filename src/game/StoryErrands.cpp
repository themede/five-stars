// StoryErrands.cpp - the steps one does by oneself: going, meeting, carrying, looking,
// waiting, buying. One class for each. See Story.h.
#include "Story.h"
#include "../world/NewYork.h"
#include "../world/Roads.h"
#include "../world/Sidewalks.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace pm {

// ================================== the common part ==================================
std::unique_ptr<StoryDo> StoryDo::make(const StoryStep& s) {
    std::unique_ptr<StoryDo> d = makeStoryErrand(s);
    return d ? std::move(d) : makeStoryShadow(s);
}

int storyLook(StoryWho w, const StoryMission& m) {
    return w == StoryWho::Guest ? m.guestLook : w == StoryWho::Guest2 ? m.guestLook + 5 : storyPerson(w).look;
}

void StoryDo::start(const StoryWorld& w, const StoryStep& s, const StoryMission& m, uint32_t seed, const StoryFeed& f) {
    m_world = &w;
    m_step = &s;
    m_mission = &m;
    m_place = &w.place(s.place);
    m_rng = JobRand(seed);
    begin(f);
}

void StoryDo::frame(const StoryFeed& f, StoryState& m) {
    if (m_done || m_why != StoryFail::None) return;
    m_time += f.dt;
    m.objective = m_step->goal;
    if (m_left >= 0.0f) m_left = std::max(m_left - f.dt, 0.0f);
    step(f, m);
    // Arriving in the last moment is arriving.
    if (!m_done && m_left == 0.0f) fail(StoryFail::TimeUp);
    m.timeLeft = m_done ? -1.0f : m_left;
    m.timeFull = m_full;
}

void StoryDo::aim(StoryState& m, const StoryPlace& p, bool driving) const {
    m.hasTarget = true;
    m.targetDriving = driving || p.road;
    m.target = m.targetDriving ? p.at : p.stand;
    m.targetRadius = m.targetDriving ? jobtune::kKerbReach : jobtune::kHandReach;
}
bool StoryDo::stands(const StoryFeed& f, const Vec3& p, float reach) const {
    return f.travel == Travel::Foot && lengthXZ(f.pos - p) < reach && std::fabs(f.pos.y - p.y) < 1.6f;
}
bool StoryDo::pulledUp(const StoryFeed& f, const StoryPlace& p) const {
    return f.travel == Travel::Car && std::fabs(f.speed) < jobtune::kStill + (p.road ? 40.0f : 0.0f) &&       // on the bridge nobody stops
           lengthXZ(f.pos - p.at) < jobtune::kKerbReach * (p.road ? 2.5f : 1.0f) && std::fabs(f.pos.y - p.at.y) < jobtune::kStorey;
}
bool StoryDo::hold(const StoryFeed& f, StoryState& m, bool on, float need) {
    m_held = on ? m_held + f.dt : 0.0f;
    m.hold = saturate(m_held / std::max(need, 0.01f));
    if (m_held < need) return false;
    m_held = m.hold = 0.0f;
    return true;
}
float StoryDo::offView(const StoryFeed& f, const Vec3& at) {
    const Vec3 d = normalizeSafe(at - (f.pos + Vec3(0, 1.65f, 0)), Vec3(0, 0, 1));
    const Vec3 v(std::sin(f.look) * std::cos(f.pitch), std::sin(f.pitch), std::cos(f.look) * std::cos(f.pitch));
    return std::acos(clampf(dot(d, v), -1.0f, 1.0f));
}

namespace {

template <class... A> std::string text(const char* fmt, A... a) {
    char b[200];
    std::snprintf(b, sizeof b, fmt, a...);
    return b;
}
std::string hourText(float h) {
    const int m = (int)std::lround(std::fmod(h + 24.0f, 24.0f) * 60.0f) % 1440;
    return text("%02d:%02d", m / 60, m % 60);
}

// ===================================== going =====================================
// How far one has come by the railway or the bus asked for, so that a ride is a ride.
class GoStep : public StoryDo {
protected:
    static constexpr float kRide = 150.0f;       // metres aboard that count as having come that way
    float m_ridden = 0.0f;
    Vec3  m_was;
    bool  m_told = false;

    void begin(const StoryFeed& f) override { m_was = f.pos; }
    bool rides() const { return m_step->ride == Travel::Train || m_step->ride == Travel::Bus; }
    // True when there; the note about the way of coming is made here.
    bool there(const StoryFeed& f, StoryState& m) {
        const float moved = length(f.pos - m_was);
        m_was = f.pos;
        if (f.travel == m_step->ride && moved < 60.0f * std::max(f.dt, 0.02f)) m_ridden += moved;
        if (rides() && m_ridden < kRide) {
            const bool aboard = f.travel == m_step->ride;
            const StoryPlace& start = m_world->place(m_step->from);
            aim(m, aboard ? *m_place : start, false);
            m.detail = aboard ? "Get off for " + m_place->name
                              : (m_step->ride == Travel::Train ? "By train, from " : "By bus, from ") + start.name;
            if (!m_told && stands(f, m_place->stand, 6.0f)) { m.note = "Not on foot: the way there is what matters"; m_told = true; }
            return false;
        }
        const bool wheels = m_step->wheels || m_place->road || m_step->ride == Travel::Car;
        aim(m, *m_place, wheels);
        if (wheels) {
            m.detail = f.travel == Travel::Car ? "Pull up at the kerb" : "You need a car for this";
            if (m_place->road) m.detail = f.travel == Travel::Car ? "Straight over, no need to stop" : "You need a car for this";
            return pulledUp(f, *m_place);
        }
        if (m.detail.empty()) m.detail = m_place->name;
        return stands(f, m_place->stand, jobtune::kHandReach);
    }
    void step(const StoryFeed& f, StoryState& m) override { if (hold(f, m, there(f, m), 0.4f)) done_(); }
};

// The same against the clock. The time is reckoned from where the player is as it
// begins, so there is always enough of it.
class ReachStep : public GoStep {
    void begin(const StoryFeed& f) override {
        GoStep::begin(f);
        clock(m_world->ordinary(f.pos, *m_place, m_step->wheels) * std::max(m_step->slack, 1.2f) + 20.0f);
    }
};

// ==================================== meeting =====================================
class TalkStep : public StoryDo {
    void step(const StoryFeed& f, StoryState& m) override {
        aim(m, *m_place, false);
        m.detail = m_place->name;
        m.props.push_back({ StoryThing::Person, m_place->person, m_place->yaw, storyLook(m_step->who, *m_mission) });
        const bool by = stands(f, m_place->stand, jobtune::kHandReach) || stands(f, m_place->person, jobtune::kHandReach);
        if (!by) return;
        m.prompt = std::string("talk to ") + (m_step->who == StoryWho::Guest ? m_mission->guest : m_step->who == StoryWho::Guest2 ? m_mission->guest2 : storyPerson(m_step->who).name);
        if (f.use) done_();
    }
};

// Nothing to do but answer; the question itself is the engine's.
class ChooseStep : public StoryDo {
    void step(const StoryFeed&, StoryState&) override { done_(); }
};

// ==================================== carrying ====================================
class CarryStep : public StoryDo {
    static constexpr float kRunning = 4.4f;      // m/s it does not mind
    float m_whole = 1.0f;

    void begin(const StoryFeed& f) override {
        if (m_step->slack > 0.0f) clock(m_world->ordinary(f.pos, *m_place, m_step->wheels) * std::max(m_step->slack, 1.4f) + 25.0f);
    }
    void step(const StoryFeed& f, StoryState& m) override {
        aim(m, *m_place, m_step->wheels);
        m.detail = m_step->wheels && f.travel != Travel::Car ? "By car, and gently" : "Do not run, do not fall";
        if (f.crashes > 0 && f.crashHard > 1.5f) {
            m_whole -= 0.16f + 0.035f * f.crashHard;
            m.note = m_whole > 0.0f ? "That did it no good" : "";
        }
        if (f.travel == Travel::Foot && f.speed > kRunning) m_whole -= 0.11f * f.dt * std::min(f.speed / kRunning, 2.0f);
        m.bar = saturate(m_whole);
        m.barOf = "Whole";
        if (m_whole <= 0.0f) { fail(StoryFail::Broken); return; }
        if (hold(f, m, m_step->wheels ? pulledUp(f, *m_place) : stands(f, m_place->stand, jobtune::kHandReach), 1.2f)) done_();
    }
};

// ==================================== seeking =====================================
class FindStep : public StoryDo {
    Vec3  m_middle, m_at;
    float m_last = 1e9f, m_tell = 0.0f;
    float m_yaw = 0.0f;
    std::string m_heat;

    void begin(const StoryFeed&) override {
        // The circle has it somewhere inside, never in the middle. In a room there is
        // a little room to choose; the thing itself is where a body can stand.
        m_at = m_place->stand;
        for (int i = 0; i < 40; ++i) {
            const float a = m_rng.in(0.0f, TWO_PI), d = m_rng.in(0.0f, 0.55f * m_step->size);
            const Vec3 q = m_place->stand + Vec3(std::sin(a), 0, std::cos(a)) * d;
            float y;
            if (!m_world->stands(q, 0.35f, y) || std::fabs(y - q.y) > 0.2f || (m_place->street && m_world->walks().onRoadway(q))) continue;
            // In plain reach of where one can get to for certain.
            if (!m_world->jobs().sees(m_place->stand + Vec3(0, 0.9f, 0), q + Vec3(0, 0.9f, 0), 0.0f)) continue;
            m_at = Vec3(q.x, y, q.z);
            break;
        }
        const float a = m_rng.in(0.0f, TWO_PI);
        m_yaw = a;
        m_middle = m_at + Vec3(std::sin(a), 0, std::cos(a)) * (0.5f * m_step->size);
    }
    void step(const StoryFeed& f, StoryState& m) override {
        const float d = lengthXZ(f.pos - m_at);
        const bool level = std::fabs(f.pos.y - m_at.y) < 1.6f, inside = level && lengthXZ(f.pos - m_middle) < m_step->size + 2.0f;
        m.hasTarget = true;
        m.targetDriving = false;
        m.target = inside ? m_middle : m_place->stand;
        m.targetRadius = m_step->size;
        m.props.push_back({ m_step->shape, m_at, m_yaw, 0 });
        if (!inside) { m.detail = m_place->name; return; }
        m_tell -= f.dt;
        if (m_tell <= 0.0f) {
            m_heat = d < 3.0f ? "It has to be right here" : d < m_last - 0.4f ? "Warmer" : d > m_last + 0.4f ? "Colder" : "Look around";
            m_last = d;
            m_tell = 1.2f;
        }
        m.detail = m_heat;
        if (!stands(f, m_at, 1.7f)) return;
        switch (m_step->shape) {
        case StoryThing::Marks:  m.prompt = "look closer"; break;
        case StoryThing::Cat:    m.prompt = "feel behind it"; break;
        case StoryThing::Barrel: m.prompt = "open it"; break;
        case StoryThing::Dog:    m.prompt = "pick him up"; break;
        default:                 m.prompt = "pick it up";
        }
        if (f.use) done_();
    }
};

class PhotoStep : public StoryDo {
    static constexpr int kFilm = 5;
    int   m_left_ = kFilm;
    float m_wait = 0.0f;

    void step(const StoryFeed& f, StoryState& m) override {
        aim(m, *m_place, false);
        m.targetRadius = 6.0f;
        const float most = m_step->size > 0.0f ? m_step->size : 12.0f;
        const Vec3 eye = f.pos + Vec3(0, 1.65f, 0);
        const float off = offView(f, m_place->look);
        const bool hours = jobHourIn(f.hour, m_step->hour0, m_step->hour1);
        const bool near_ = length(eye - m_place->look) < most && lengthXZ(f.pos - m_place->stand) < std::max(8.0f, 0.12f * most) && std::fabs(f.pos.y - m_place->stand.y) < 3.0f;
        m.detail = !hours ? "Between " + hourText(m_step->hour0) + " and " + hourText(m_step->hour1) + ", for the light"
                 : !near_ ? m_place->name : off < 0.22f ? "Hold still" : "Look at it";
        if (near_) m.detail += text("   %d frames left", m_left_);
        m_wait = std::max(m_wait - f.dt, 0.0f);
        if (!near_ || f.travel != Travel::Foot) return;
        m.prompt = "take the picture";
        if (!f.use || m_wait > 0.0f) return;
        m_wait = 0.8f;
        --m_left_;
        if (!hours) m.note = "Too dark to be of any use";
        else if (off >= 0.22f) m.note = "A fine picture of something else";
        else if (!m_world->jobs().sees(eye, m_place->look, m_place->spare)) m.note = "Something stands in the way";
        else if (f.speed > 2.5f) m.note = "Blurred";
        else { m.note = "Got it"; done_(); return; }
        if (m_left_ <= 0) fail(StoryFail::NoFilm);
    }
};

// ===================================== waiting ====================================
class WaitStep : public StoryDo {
    static constexpr float kStanding = 20.0f;    // seconds that will do when the clock stands still
    float m_here = 0.0f;
    void step(const StoryFeed& f, StoryState& m) override {
        aim(m, *m_place, false);
        const bool here = stands(f, m_place->stand, 9.0f);
        if (m_step->who != StoryWho::You) m.props.push_back({ StoryThing::Person, m_place->person, m_place->yaw, storyLook(m_step->who, *m_mission) });
        if (!here) { m.detail = m_place->name; m_here = 0.0f; return; }
        m_here += f.dt;
        const bool now = jobHourIn(f.hour, m_step->hour0, m_step->hour1);
        m.detail = "It is " + hourText(f.hour) + "; wait until " + hourText(m_step->hour0);
        if (now || (f.clockRate <= 0.0f && m_here > kStanding)) { done_(); return; }
        m.prompt = "let the time pass";
    }
};

// ===================================== buying ======================================
class BuyStep : public StoryDo {
    StoryPlace m_shop;                           // the nearest; any of its kind will do
    void begin(const StoryFeed& f) override { m_shop = m_world->shopNear(m_step->shop, f.pos, *m_place); }
    void step(const StoryFeed& f, StoryState& m) override {
        aim(m, m_shop, false);
        m.detail = m_shop.name + ", or any shop like it";
        if (f.bought < 0) return;
        if (f.bought / 100 == m_step->shop && (m_step->item < 0 || f.bought == m_step->item)) done_();
        else m.note = std::string("Not what was asked for: ") + m_step->thing;
    }
};
}

std::unique_ptr<StoryDo> makeStoryErrand(const StoryStep& s) {
    switch (s.act) {
    case StoryAct::Go:     return std::make_unique<GoStep>();
    case StoryAct::Reach:  return std::make_unique<ReachStep>();
    case StoryAct::Talk:   return std::make_unique<TalkStep>();
    case StoryAct::Choose: return std::make_unique<ChooseStep>();
    case StoryAct::Carry:  return std::make_unique<CarryStep>();
    case StoryAct::Find:   return std::make_unique<FindStep>();
    case StoryAct::Photo:  return std::make_unique<PhotoStep>();
    case StoryAct::Wait:   return std::make_unique<WaitStep>();
    case StoryAct::Buy:    return std::make_unique<BuyStep>();
    default:               return nullptr;
    }
}

} // namespace pm
