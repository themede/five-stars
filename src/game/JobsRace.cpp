// JobsRace.cpp - the road for its own sake: against others, and against the clock.
#include "Jobs.h"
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
std::string minutes(float t) { return text("%d:%04.1f", (int)t / 60, (double)(t - 60.0f * std::floor(t / 60.0f))); }

// Gates in order, and how far down the road the player is.
class RoadJob : public Job {
protected:
    enum class Stage { Grid, Count, Run };
    Stage   m_stage = Stage::Grid;
    JobPace m_line;
    int     m_gate = 1, m_said = 0;
    float   m_count = 3.0f, m_clock = 0.0f, m_along = 0.0f, m_off = 0.0f, m_offTime = 0.0f;
    Vec3    m_from;

    virtual float hurry() const = 0;
    virtual float corner() const { return 3.0f; }
    virtual void  go(const JobFeed&) {}
    virtual void  run(const JobFeed& f) = 0;
    virtual void  through(const JobFeed& f) = 0;        // the last gate

    void begin(const JobFeed&) override {
        m_line = jobRoute(*m_world, m_offer.stops, hurry(), corner());
        m.steps = stops() - 1;
    }
    void step(const JobFeed& f) override {
        for (int i = std::max(m_gate, 1); i < std::min(m_gate + 2, stops()); ++i) prop(JobThing::Gate, stop(i).at, stop(i).yaw, i);
        m.step = m_gate - 1;
        if (m_stage == Stage::Grid) {
            aimAt(stop(0), true);
            m.objective = "Get to the start at " + stop(0).name;
            m.detail = text("%.1f km, %d gates", (double)(m_offer.metres * 0.001f), stops() - 1);
            if (hold(f, pulledUp(f, stop(0)), 1.5f)) { m_stage = Stage::Count; m_from = f.pos; m_count = 3.0f; go(f); }
            return;
        }
        aimAt(stop(m_gate), true);
        m.targetRadius = kGateReach;
        if (m_stage == Stage::Count) {
            m_count -= f.dt;
            m.objective = m_count > 0.0f ? text("%d", (int)std::ceil(m_count)) : "Go!";
            m.detail = "Wait for it";
            if (lengthXZ(f.pos - m_from) > 5.0f) { m_count = 3.0f; m_from = f.pos; say("Too early. Once more."); }
            if (m_count <= 0.0f) { m_stage = Stage::Run; clock(m_offer.limit); say("Go!"); }
            return;
        }
        m_clock += f.dt;
        if (!atWheel(f.vehicle)) { m.objective = "Back to the car"; m.targetRadius = 0.0f; }
        float off;
        const float at = m_line.along(f.pos, m_along, off);
        m_off = off;
        if (off < 30.0f) m_along = std::max(m_along, at);
        m.progress = saturate(m_along / std::max(m_line.length(), 1.0f));
        const JobSpot& gate = stop(m_gate);
        // The other carriageway is within reach of a gate on a highway, and does not count.
        const bool ahead = m_offer.kind != JobKind::TimeTrial || std::cos(f.yaw - gate.yaw) > 0.0f;
        if (atWheel(f.vehicle) && lengthXZ(f.pos - gate.at) < kGateReach && std::fabs(f.pos.y - gate.at.y) < 5.0f && ahead) {
            if (++m_gate == stops()) { m.progress = 1.0f; through(f); return; }
            say(text("Gate %d of %d   %s", m_gate - 1, stops() - 1, minutes(m_clock).c_str()));
        }
        m.objective = m_gate + 1 == stops() ? "To the finish" : text("Gate %d of %d", m_gate, stops() - 1);
        run(f);
    }
};

// ================================== the race ====================================
class RaceJob : public RoadJob {
    struct Rival { float slow, wave, phase, along; bool home; float yaw; Vec3 pos; };
    std::vector<Rival> m_rivals;

    float hurry() const override { return kRaceHurry; }
    float corner() const override { return kRaceCorner; }
    void go(const JobFeed&) override {
        earn("Entry", -m_offer.stake, true);
        const int n = m_offer.variant;
        for (int i = 0; i < n; ++i) {
            const float t = ((float)i + m_rng.in(0.15f, 0.85f)) / (float)n;
            m_rivals.push_back({ lerpf(kRivalBest, kRivalWorst, t) - kRivalLevel * (float)(m_offer.level - 1), m_rng.in(0.010f, 0.030f), m_rng.in(0.0f, TWO_PI), 0.0f, false, 0.0f, Vec3() });
        }
        m.field = n + 1;
    }
    void move() {
        for (Rival& r : m_rivals) {
            // Nobody drives a street the same way twice, but nobody waits for the player either.
            const float t = m_clock / r.slow * (1.0f + r.wave * std::sin(m_clock * 0.11f + r.phase));
            r.home = r.home || t >= m_line.time();
            r.pos = m_line.atTime(std::min(t, m_line.time()), &r.yaw);
            size_t i = (size_t)(std::upper_bound(m_line.t.begin(), m_line.t.end(), t) - m_line.t.begin());
            r.along = r.home ? m_line.length() : m_line.s[std::min(i, m_line.s.size() - 1)];
        }
    }
    void run(const JobFeed&) override {
        move();
        int place = 1, home = 0, id = 0;
        float ahead = 1e9f;
        for (const Rival& r : m_rivals) {
            home += r.home;
            if (r.home || r.along > m_along) { ++place; ahead = std::min(ahead, r.along - m_along); }
            if (!r.home) prop(JobThing::Rival, r.pos, r.yaw, id);
            ++id;
        }
        m.place = place;
        m.detail = place == 1 ? "In the lead" : text("%.0f m to the one in front", (double)ahead);
        if (home >= 3 && home == (int)m_rivals.size()) fail(JobFail::Beaten);
    }
    void through(const JobFeed&) override {
        move();
        int place = 1;
        for (const Rival& r : m_rivals) place += r.home;
        m.place = place;
        m.record = m_clock;
        if (place > 3) { fail(JobFail::Beaten); return; }
        static const char* const kPlace[3] = { "First place", "Second place", "Third place" };
        earn(kPlace[place - 1], (int)std::lround((float)m_offer.payMost * kPurse[place - 1]));
        finish(place == 1 ? 1.0f : place == 2 ? 0.7f : 0.45f);
    }
};

// ================================ the time trial =================================
class TrialJob : public RoadJob {
    float hurry() const override { return 1.0f; }
    float medal(int i) const { return m_offer.expect * (i == 0 ? kGold : i == 1 ? kSilver : kBronze); }
    void run(const JobFeed& f) override {
        m_offTime = m_off > kOffLine ? m_offTime + f.dt : 0.0f;
        if (m_offTime > kOffLineTime) { fail(JobFail::LeftRoute); return; }
        if (m_offer.best > 0.0f) {
            float yaw = 0.0f;
            const Vec3 g = m_line.atTime(m_clock * m_line.time() / m_offer.best, &yaw);
            if (m_clock < m_offer.best) prop(JobThing::Ghost, g, yaw);
        }
        static const char* const kMedal[3] = { "Gold", "Silver", "Bronze" };
        m.detail = minutes(m_clock);
        for (int i = 0; i < 3; ++i) if (m_clock < medal(i)) { m.detail += text("   %s until ", kMedal[i]) + minutes(medal(i)); break; }
        if (m_offTime > 2.0f) m.detail = text("Off the route: %.0f s", (double)(kOffLineTime - m_offTime));
    }
    void through(const JobFeed&) override {
        m.record = m_clock;
        const int i = m_clock <= medal(0) ? 0 : m_clock <= medal(1) ? 1 : 2;
        static const char* const kMedal[3] = { "Gold, ", "Silver, ", "Bronze, " };
        earn(kMedal[i] + minutes(m_clock), (int)std::lround((float)m_offer.pay * kMedalPay[i]));
        if (m_offer.best > 0.0f && m_clock < m_offer.best) earn("Your best so far", (int)std::lround(0.15f * (float)m_offer.pay));
        finish(i == 0 ? 1.0f : i == 1 ? 0.75f : 0.5f);
    }
};

} // namespace

std::unique_ptr<Job> makeRaceJob(JobKind k) {
    if (k == JobKind::Race) return std::make_unique<RaceJob>();
    return std::make_unique<TrialJob>();
}

} // namespace pm
