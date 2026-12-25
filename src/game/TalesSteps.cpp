// TalesSteps.cpp - what there is to do in the tales that the story has not got: ringing
// up, going round, small work, a game, watching, hiding, the ferry, a passenger. One
// class for each. See Tales.h; the quarrels are in Tales.cpp, they are all talk.
#include "Tales.h"
#include "../world/Roads.h"
#include "../world/Sidewalks.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace pm {
void TaleDo::start(const TaleWorld& w, const Tale& t, const TaleStep& s, uint32_t seed, const TaleFeed& f) {
    m_world = &w;
    m_tale = &t;
    m_step = &s;
    m_place = &w.place(s.place);
    m_rng = JobRand(seed);
    begin(f);
}
void TaleDo::frame(const TaleFeed& f, TaleState& m) {
    if (m_done || !m_why.empty()) return;
    m_time += f.dt;
    m.s.objective = m_step->goal;
    if (m_clock >= 0.0f) m_clock = std::max(m_clock - f.dt, 0.0f);
    step(f, m);
    if (!m_done && m_clock == 0.0f) fail("Too late");
    m.s.timeLeft = m_done ? -1.0f : m_clock;
    m.s.timeFull = m_full;
}
void TaleDo::aim(TaleState& m, const StoryPlace& p, bool driving) const {
    m.s.hasTarget = true;
    m.s.targetDriving = driving;
    m.s.target = driving ? p.at : p.stand;
    m.s.targetRadius = driving ? jobtune::kKerbReach : jobtune::kHandReach;
}
bool TaleDo::stands(const TaleFeed& f, const Vec3& p, float reach) const {
    return f.travel == Travel::Foot && lengthXZ(f.pos - p) < reach && std::fabs(f.pos.y - p.y) < 1.6f;
}
void TaleDo::person(TaleState& m, int who, const Vec3& pos, float yaw) const {
    const TalePerson& p = m_tale->people[(size_t)who];
    TaleProp q;
    q.who = who; q.pos = pos; q.yaw = yaw; q.look = p.look; q.act = p.act;
    m.props.push_back(q);
}

namespace {
template <class... A> std::string text(const char* fmt, A... a) {
    char b[200];
    std::snprintf(b, sizeof b, fmt, a...);
    return b;
}

// ================================== the handset ==================================
class CallStep : public TaleDo {
    void step(const TaleFeed& f, TaleState& m) override {
        m.ringing = m_tale->people[(size_t)m_step->who].name;
        m.s.detail = "The handset is ringing";
        m.s.prompt = "answer it";
        if (f.use && m_time > 0.3f) m_done = true;
    }
};

// ==================================== a round =====================================
class RoundStep : public TaleDo {
    static constexpr float kMercy = 100.0f;              // seconds without a find, and the map tells
    int   m_last = -1;
    float m_since = 0.0f;
    void begin(const TaleFeed& f) override {
        const std::vector<TaleStop>& all = m_step->stops;
        m_left = (1u << all.size()) - 1u;
        if (m_step->slack <= 0.0f) return;
        // What an ordinary hand needs, always on to the nearest that is left.
        float sum = 0.0f;
        Vec3 at = f.pos;
        for (uint32_t left = m_left; left;) {
            const int i = nearest(at, left);
            sum += std::min(m_world->all().ordinary(at, m_world->place(all[(size_t)i].place), false), m_world->all().ordinary(at, m_world->place(all[(size_t)i].place), true) + 40.0f) + 4.0f;   // whoever has a car near takes it
            at = m_world->place(all[(size_t)i].place).stand;
            left &= ~(1u << i);
        }
        m_clock = m_full = sum * std::max(m_step->slack, 1.25f) + 30.0f;
    }
    int nearest(const Vec3& from, uint32_t left) const {
        int best = -1;
        float d = 1e9f;
        for (int i = 0; i < (int)m_step->stops.size(); ++i) {
            if (!(left >> i & 1u)) continue;
            const Vec3 to = m_world->place(m_step->stops[(size_t)i].place).stand - from;
            const float e = lengthXZ(to) + 3.0f * std::fabs(to.y);
            if (e < d) { d = e; best = i; }
        }
        return best;
    }
    void step(const TaleFeed& f, TaleState& m) override {
        if (!m_left) { m_done = true; return; }          // the lines of the last stop have been said
        m_since += f.dt;
        // The next one on the list, when they are told by riddles; else the nearest, kept until another is much nearer.
        int near_ = m_step->blind ? 0 : nearest(f.pos, m_left);
        if (m_step->blind) while (!(m_left >> near_ & 1u)) ++near_;
        else if (m_last >= 0 && (m_left >> m_last & 1u) && lengthXZ(m_world->place(m_step->stops[(size_t)m_last].place).stand - f.pos)
                 < lengthXZ(m_world->place(m_step->stops[(size_t)near_].place).stand - f.pos) + 25.0f) near_ = m_last;
        m_last = near_;
        const TaleStop& s = m_step->stops[(size_t)near_];
        const StoryPlace& p = m_world->place(s.place);
        int left = 0;
        for (uint32_t b = m_left; b; b &= b - 1) ++left;
        const bool told = !m_step->blind || m_since > kMercy;
        if (told) aim(m, p, false);
        m.s.detail = m_step->blind ? s.hint + (told ? " - " + p.name : "") : p.name + text("   %d to go", left);
        for (int i = 0; i < (int)m_step->stops.size(); ++i) {
            const TaleStop& q = m_step->stops[(size_t)i];
            const StoryPlace& at = m_world->place(q.place);
            if (!(m_left >> i & 1u) || lengthXZ(at.stand - f.pos) > 90.0f) continue;
            if (q.who > 0) person(m, q.who, at.person, at.yaw);
            else if (q.thing != TaleThing::None) { TaleProp t; t.thing = q.thing; t.pos = at.person; t.yaw = at.yaw; m.props.push_back(t); }
        }
        // Whatever stop one stands at will do, asked for or not.
        for (int i = 0; i < (int)m_step->stops.size(); ++i) {
            const StoryPlace& at = m_world->place(m_step->stops[(size_t)i].place);
            if (!(m_left >> i & 1u) || !(stands(f, at.stand, jobtune::kHandReach) || stands(f, at.person, 2.0f))) continue;
            m.s.prompt = m_step->stops[(size_t)i].prompt;
            if (!f.use) return;
            m_left &= ~(1u << i);
            m_stop = i;
            m_since = 0.0f;
            return;
        }
    }
};

// ================================== small work ====================================
class HandStep : public TaleDo {
    TaleHands m_work;
    bool m_on = false;
    void step(const TaleFeed& f, TaleState& m) override {
        aim(m, *m_place, false);
        m.s.detail = m_place->name;
        if (m_step->who > 0) person(m, m_step->who, m_place->person, m_place->yaw);
        const bool here = stands(f, m_place->stand, 3.4f) || stands(f, m_place->person, 3.0f);
        if (!here) { m_on = false; return; }             // from the beginning, when one has been away
        if (!m_on) {
            m.s.prompt = "set to work";
            if (!f.use) return;
            m_on = true;
            m_work.begin(m_step->hand, m_step->times, m_step->code, m_step->size, m_rng.next());
            m.hand = m_work.view();
            return;
        }
        m_work.update(f.dt, f.choice, f.use);
        m.hand = m_work.view();
        m.s.detail = m.hand.hint;
        if (m_work.done()) m_done = true;
        else if (m_work.spoiled()) fail("That did not go well");
    }
};

// ===================================== a game ======================================
class PlayStep : public TaleDo {
    int m_from = 0;
    int now(const TaleFeed& f) const { return m_step->win ? f.won[(int)m_step->game] : f.played[(int)m_step->game]; }
    void begin(const TaleFeed& f) override { m_from = now(f); }
    void step(const TaleFeed& f, TaleState& m) override {
        aim(m, *m_place, false);
        const int got = now(f) - m_from;
        if (got < 0) m_from = now(f);                    // another save's records
        m.s.detail = m_place->name;
        if (m_step->times > 1) m.s.detail += text("   %d of %d", std::max(got, 0), m_step->times);
        if (m_step->who > 0) person(m, m_step->who, m_place->person, m_place->yaw);
        if (got >= m_step->times) m_done = true;
    }
};

// Where somebody could step out round a place: on its own floor, in sight of it.
std::vector<Vec3> around(const TaleWorld& w, const StoryPlace& p, std::initializer_list<float> far_, size_t most) {
    std::vector<Vec3> out;
    for (float r : far_)
        for (int i = 0; i < 16 && out.size() < most; ++i) {
            const float a = TWO_PI * (float)((i * 5) % 16) / 16.0f;
            const Vec3 q = p.stand + Vec3(std::sin(a), 0, std::cos(a)) * r;
            float y;
            if (!w.stands(q, 0.35f, y) || std::fabs(y - p.stand.y) > 0.3f || (p.street && w.all().walks().onRoadway(q))) continue;
            if (w.all().jobs().sees(p.stand + Vec3(0, 1.5f, 0), q + Vec3(0, 1.3f, 0), 0.2f)) out.push_back(Vec3(q.x, y, q.z));
        }
    return out;
}

// ===================================== watching =====================================
// Something moves, somewhere round about. Whoever looks at it in time knows what it was.
class WatchStep : public TaleDo {
    static constexpr float kLook = 0.40f, kLong = 0.7f, kGiven = 9.0f;
    std::vector<Vec3> m_spots;
    int   m_out = -1, m_seen = 0, m_missed = 0, m_most = 3;
    float m_next = 4.0f, m_left_ = 0.0f, m_held = 0.0f, m_stood = 0.0f;
    bool  m_on = false;
    void begin(const TaleFeed&) override {
        m_heard = -2;
        m_spots = around(*m_world, *m_place, { 14.0f, 10.0f, 7.0f, 4.5f }, 7);
        if (m_spots.empty()) m_spots.push_back(m_place->person);
        m_most = std::max((int)m_step->onWay.size(), 3);
    }
    void step(const TaleFeed& f, TaleState& m) override {
        aim(m, *m_place, false);
        if (m_step->who > 0) person(m, m_step->who, m_place->person, m_place->yaw);
        const bool here = stands(f, m_place->stand, 5.0f);
        m_on = m_on || here;
        if (!here) {
            m.s.detail = m_on ? "Back to your place" : m_place->name;
            if (m_on && (m_stood -= f.dt) < -20.0f) fail("Nobody was there to see it");
            return;
        }
        m_stood = std::max(m_stood, 0.0f);
        m.s.barOf = "Missed";
        m.s.barBad = true;
        m.s.bar = (float)m_missed / 3.0f;
        m.s.detail = text("Look round. %d of %d seen", m_seen, m_most);
        if (m_out < 0) {
            if ((m_next -= f.dt) > 0.0f) return;
            // Not twice in the same place, and not where one is looking anyway if that can be helped.
            const int n = (int)m_spots.size();
            m_out = m_rng.dice(n);
            for (int i = 0; i < n && off(f, m_spots[(size_t)m_out]) < 0.8f; ++i) m_out = (m_out + 1) % n;
            m_left_ = kGiven;
            m_held = 0.0f;
        }
        const Vec3 at = m_spots[(size_t)m_out];
        TaleProp q;
        q.who = m_step->with > 0 ? m_step->with : -1;
        q.thing = q.who < 0 ? m_step->shape : TaleThing::None;
        q.pos = at;
        q.yaw = std::atan2(f.pos.x - at.x, f.pos.z - at.z);
        q.look = q.who > 0 ? m_tale->people[(size_t)q.who].look : 0;
        m.props.push_back(q);
        m.s.detail = "Something moved";
        m_left_ -= f.dt;
        m_held = off(f, at) < kLook ? m_held + f.dt : 0.0f;
        if (m_held >= kLong) {
            if (m_seen < (int)m_step->onWay.size()) m_heard = m_seen;
            ++m_seen;
            m_out = -1;
            m_next = m_rng.in(5.5f, 8.0f);
            if (m_seen >= m_most) m_done = true;
        } else if (m_left_ <= 0.0f) {
            m_out = -1;
            m_next = m_rng.in(3.0f, 5.0f);
            m.s.note = "Whatever it was, it is gone";
            if (++m_missed >= 3) fail("It all went on behind your back");
        }
    }
    static float off(const TaleFeed& f, const Vec3& at) {          // in the plane: nobody has to look at feet
        const float a = std::atan2(at.x - f.pos.x, at.z - f.pos.z) - f.look;
        return std::fabs(std::remainder(a, TWO_PI));
    }
};

// ====================================== hiding ======================================
class HideStep : public TaleDo {
    static constexpr float kPace = 1.35f, kSight = 10.5f, kCone = 0.95f, kZone = 26.0f;
    std::vector<Vec3> m_beat;
    Vec3  m_pos;
    size_t m_to = 0;
    float m_yaw = 0.0f, m_grace = 3.0f, m_seen = 0.0f, m_hid = 0.0f, m_out = 0.0f, m_pause = 0.0f;
    bool  m_on = false;
    void begin(const TaleFeed&) override {
        m_beat = around(*m_world, *m_place, { 11.0f, 7.0f, 4.0f }, 5);
        m_beat.push_back(m_place->person);
        m_pos = m_beat[0];
    }
    void step(const TaleFeed& f, TaleState& m) override {
        aim(m, *m_place, false);
        m.s.targetRadius = kZone;
        const float home = lengthXZ(f.pos - m_place->stand);
        const bool level = std::fabs(f.pos.y - m_place->stand.y) < 3.0f;
        if (!m_on) { m.s.detail = m_place->name; m_on = level && home < 12.0f; if (!m_on) return; }
        // From one corner to the next by way of the middle, where nothing is in his way.
        const Vec3 goal = m_to % 2 ? m_place->stand : m_beat[(m_to / 2) % m_beat.size()], d = goal - m_pos;
        const float len = lengthXZ(d);
        m_pause = std::max(m_pause - f.dt, 0.0f);
        if (m_pause > 0.0f) m_yaw += 0.9f * f.dt;
        else if (len < 0.2f) { ++m_to; m_pause = m_to % 2 ? 1.6f : 0.0f; }
        else {
            const float go = std::min(kPace * f.dt, len);
            m_pos = m_pos + d * (go / len);
            m_yaw = std::atan2(d.x, d.z);
        }
        person(m, m_step->who, m_pos, m_yaw);
        const float away = lengthXZ(f.pos - m_pos), side = std::fabs(std::remainder(std::atan2(f.pos.x - m_pos.x, f.pos.z - m_pos.z) - m_yaw, TWO_PI));
        const bool sees = (m_grace -= f.dt) < 0.0f && level && ((away < kSight && side < kCone) || away < 1.8f) && m_world->all().jobs().sees(m_pos + Vec3(0, 1.6f, 0), f.pos + Vec3(0, 1.2f, 0), 0.4f);
        m_seen = clampf(m_seen + (sees ? (away < 5.0f ? 0.75f : 0.40f) : -0.12f) * f.dt, 0.0f, 1.0f);
        const bool in = level && home < kZone;
        m_out = in ? 0.0f : m_out + f.dt;
        if (in && !sees) m_hid += f.dt;
        const float need = m_step->size > 0.0f ? m_step->size : 35.0f;
        m.s.barOf = "Seen";
        m.s.barBad = true;
        m.s.bar = m_seen;
        m.s.detail = !in ? "Not so far away" : sees ? "Out of sight, quickly" : text("Stay behind him   %d s more", (int)std::ceil(need - m_hid));
        if (m_seen >= 1.0f) fail("You were seen");
        else if (m_out > 10.0f) fail("You left before it was over");
        else if (m_hid >= need) m_done = true;
    }
};

// ==================================== over the river ====================================
class SailStep : public TaleDo {
    float m_aboard = 0.0f;
    void begin(const TaleFeed&) override { m_heard = -2; }
    void step(const TaleFeed& f, TaleState& m) override {
        const StoryPlace& from = m_world->place(m_step->from);
        if (f.ferry) {
            m_aboard += f.dt;
            m_heard = -1;
            m.s.detail = "Stay aboard until she is in";
            if (m_step->who > 0) person(m, m_step->who, f.pos + Vec3(std::sin(f.look + 0.7f), 0, std::cos(f.look + 0.7f)) * 1.6f, f.look + 2.4f);
            return;
        }
        const bool crossed = m_aboard > 10.0f && lengthXZ(f.pos - m_place->stand) < lengthXZ(f.pos - from.stand);
        aim(m, crossed ? *m_place : from, false);
        m.s.detail = crossed ? m_place->name : "By the ferry, from " + from.name;
        if (m_step->who > 0 && !crossed) person(m, m_step->who, from.person, from.yaw);
        if (crossed && stands(f, m_place->stand, 14.0f)) m_done = true;
    }
};

// ===================================== a passenger =====================================
class CabStep : public TaleDo {
    static constexpr float kFast = 17.0f;
    float m_ease = 1.0f, m_held = 0.0f, m_was = 0.0f;
    bool  m_in = false;
    void begin(const TaleFeed&) override { m_heard = -2; }
    void step(const TaleFeed& f, TaleState& m) override {
        const StoryPlace& from = m_world->place(m_step->from.empty() ? m_step->place : m_step->from);
        const std::string& name = m_tale->people[(size_t)m_step->who].name;
        const StoryPlace& to = m_in ? *m_place : from;
        aim(m, to, true);
        const bool wheel = f.travel == Travel::Car, stop = wheel && std::fabs(f.speed) < jobtune::kStill && lengthXZ(f.pos - to.at) < jobtune::kKerbReach;
        m_held = stop ? m_held + f.dt : 0.0f;
        m.s.hold = saturate(m_held / 1.6f);
        if (!m_in) {
            person(m, m_step->who, from.person, from.yaw);
            m.s.detail = wheel ? "Pick up " + name : "You need a car for this";
            if (m_held < 1.6f) return;
            m_in = true;
            m_heard = -1;
            m_held = 0.0f;
            if (m_step->slack > 0.0f) m_clock = m_full = m_world->all().ordinary(f.pos, *m_place, true) * std::max(m_step->slack, 1.35f) + 25.0f;
            return;
        }
        if (f.crashes > 0 && f.crashHard > 1.5f) { m_ease -= 0.14f + 0.03f * f.crashHard; m.s.note = "That was felt in the back"; }
        const float jolt = f.dt > 0.0f ? std::fabs(f.speed - m_was) / f.dt : 0.0f;
        if (wheel && (std::fabs(f.speed) > kFast || jolt > 9.0f)) m_ease -= 0.05f * f.dt;
        else m_ease = std::min(m_ease + 0.004f * f.dt, 1.0f);
        m.s.barOf = "At ease";
        m.s.bar = saturate(m_ease);
        m.s.detail = wheel ? m_place->name : name + " is waiting in the car";
        if (m_ease <= 0.0f) fail("Your passenger got out and walked");
        else if (m_held >= 1.6f) m_done = true;
        m_was = f.speed;
    }
};
}

std::unique_ptr<TaleDo> TaleDo::make(const TaleStep& s) {
    switch (s.act) {
    case TaleAct::Call:  return std::make_unique<CallStep>();
    case TaleAct::Round: return std::make_unique<RoundStep>();
    case TaleAct::Hand:  return std::make_unique<HandStep>();
    case TaleAct::Play:  return std::make_unique<PlayStep>();
    case TaleAct::Watch: return std::make_unique<WatchStep>();
    case TaleAct::Hide:  return std::make_unique<HideStep>();
    case TaleAct::Sail:  return std::make_unique<SailStep>();
    case TaleAct::Cab:   return std::make_unique<CabStep>();
    default:             return nullptr;
    }
}

} // namespace pm
