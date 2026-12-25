// JobsFoot.cpp - work done on foot or by bicycle: letters, papers, the harbour, lost things.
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

// Somebody pays for a thing to be carried by hand. A cab or a bus somebody else
// drives is a fair trick; a wheel in one's own hands is not.
class OnFoot : public Job {
protected:
    float m_wheel = 0.0f;
    // False once it has gone on too long and the job is lost.
    bool onFoot(const JobFeed& f) {
        if (atWheel(f.vehicle) && std::fabs(f.speed) > 2.0f) m_wheel += f.dt;
        if (m_wheel > kNotOnFoot) { fail(JobFail::WrongVehicle); return false; }
        if (atWheel(f.vehicle)) m.detail = text("Not by car: %.0f s and the customer hears of it", (double)std::max(kNotOnFoot - m_wheel, 0.0f));
        return true;
    }
    float inTime() const { return saturate(2.0f * m.timeLeft / std::max(m.timeFull, 1.0f)); }
};

// ================================ the courier =================================
class CourierJob : public OnFoot {
    enum { Single = 0, Several, Return, Fragile };
    int m_at = 0, m_knocks = 0;

    void begin(const JobFeed&) override { m.steps = stops() - 1; }
    void step(const JobFeed& f) override {
        const JobSpot& to = stop(m_at);
        aimAt(to, false);
        m.step = std::max(m_at - 1, 0);
        m.progress = (float)m.step / (float)m.steps;
        m.aboard = m_at > 0 ? 1 : 0;
        prop(JobThing::Person, to.walk + normalizeSafe(Vec3(to.look.x - to.walk.x, 0, to.look.z - to.walk.z), Vec3(1, 0, 0)) * 0.9f, to.yaw - HALF_PI, m_at);
        if (m_at == 0) {
            m.objective = "Collect it at " + to.name;
            m.detail = "The clock starts when it is in your hands";
            if (hold(f, standsAt(f, to.walk), kHandOver)) { ++m_at; clock(m_offer.limit); say("Do not lose it."); }
            return;
        }
        const bool back = m_offer.variant == Return && m_at + 1 == stops();
        m.objective = (back ? "Bring it back to " : "Take it to ") + to.name;
        m.detail = m_offer.variant == Fragile ? (m_knocks ? "It rattles already" : "Do not fall, do not run into anything")
                 : text("%d to go", stops() - m_at);
        if (!onFoot(f)) return;
        if (m_offer.variant == Fragile) {
            if (f.crashes > 0 && f.crashHard > 1.5f) { say("Something cracked"); m_knocks += f.crashHard > 6.0f ? 2 : 1; }
            m.mood = saturate(1.0f - (float)m_knocks / (float)kKnocks);
            if (m_knocks >= kKnocks) { fail(JobFail::Damaged); return; }
        }
        // A signature takes a little longer than a letter.
        const float need = m_offer.variant == Return && !back ? 2.0f * kHandOver : kHandOver;
        if (!hold(f, standsAt(f, to.walk), need)) return;
        const int each = m_offer.pay / (stops() - 1);
        earn((back ? "Signed papers, " : "Delivered, ") + to.name, each);
        if (++m_at < stops()) { say("Delivered"); return; }
        const float well = saturate(inTime()) * (1.0f - 0.3f * (float)m_knocks);
        earn("For being quick", (int)std::lround((float)m_offer.pay * kRate[(int)JobKind::Courier].bonus * well));
        if (f.rain > 0.3f) earn("In that weather", (int)std::lround((float)m_offer.pay * kRainPay));
        finish(0.35f + 0.65f * well);
    }
};

// ================================ the papers ==================================
class PapersJob : public OnFoot {
    std::vector<char> m_done;
    int   m_left = 0, m_hits = 0, m_row = 0, m_bestRow = 0;
    bool  m_began = false;

    void begin(const JobFeed&) override {
        m_done.assign((size_t)stops(), 0);
        m_left = stops() + 3;
        m.steps = stops();
    }
    bool enough() const { return (float)m_hits >= kPapersEnough * (float)stops(); }
    void end() {
        if (!enough()) { fail(JobFail::NoPapers); return; }
        const float share = (float)m_hits / (float)stops();
        const float well = saturate(0.5f * (share - kPapersEnough) / (1.0f - kPapersEnough) + 0.3f * inTime() + 0.2f * (float)m_bestRow / (float)stops());
        earn(text("%d of %d papers", m_hits, stops()), (int)std::lround((float)m_offer.pay * share));
        earn("For a good arm", (int)std::lround((float)m_offer.pay * kRate[(int)JobKind::Papers].bonus * well));
        finish(0.2f + 0.8f * well);
    }
    void timeUp() override { if (enough()) end(); else fail(JobFail::TimeUp); }
    void toss(const JobFeed& f) {
        if (m_left <= 0) return;
        --m_left;
        const float cone = std::max(kThrowCone - kThrowConePerMs * std::max(f.speed - 1.5f, 0.0f), 5.0f) * DEG2RAD;
        int best = -1;
        float bestOff = cone;
        for (int i = 0; i < stops(); ++i) {
            if (m_done[(size_t)i]) continue;
            const Vec3 d = stop(i).look - f.pos;
            if (lengthXZ(d) > kThrowReach) continue;
            const float off = std::fabs(std::remainder(std::atan2(d.x, d.z) - f.look, TWO_PI));
            if (off < bestOff) { bestOff = off; best = i; }
        }
        if (best < 0) { m_row = 0; say(m_left ? "Into the bushes" : "That was the last one"); return; }
        m_done[(size_t)best] = 1;
        ++m_hits;
        m_bestRow = std::max(m_bestRow, ++m_row);
        say(bestOff < 0.35f * cone ? "Right on the mat" : "On the stoop");
    }
    void step(const JobFeed& f) override {
        // The next house along the round that has none yet.
        int next = 0;
        while (next < stops() && m_done[(size_t)next]) ++next;
        for (int i = 0; i < stops(); ++i)
            if (!m_done[(size_t)i] && lengthXZ(stop(i).walk - f.pos) < 40.0f) prop(JobThing::Paper, stop(i).look, 0, i);
        m.step = m_hits;
        m.progress = (float)m_hits / (float)stops();
        m.aboard = m_left;
        if (next < stops()) aimAt(stop(next), false); else noTarget();
        if (!m_began) {
            m.objective = "Start the round at " + stop(0).name;
            m.detail = text("%d papers for %d doors", m_left, stops());
            if (standsAt(f, stop(0).walk, 6.0f)) { m_began = true; clock(m_offer.limit); say("Look at the door and throw."); }
            return;
        }
        m.objective = next < stops() ? "Throw a paper to " + stop(next).name : "That was the last door";
        m.detail = text("%d papers left%s", m_left, enough() ? "   next key: call it a night" : "");
        if (!onFoot(f)) return;
        if (f.use) toss(f);
        if (m_hits == stops() || m_left == 0 || (f.next && enough())) end();
    }
};

// ================================ the harbour ==================================
class HarbourJob : public OnFoot {
    enum { Messages = 0, Crates, Ferry };
    int   m_at = 0, m_drops = 0;
    float m_grip = 1.0f;
    bool  m_down = false;             // the crate lies where it fell
    Vec3  m_lies;

    void begin(const JobFeed&) override { m.steps = stops() - 1; }
    bool loaded() const { return m_offer.variant != Crates ? m_at > 0 : m_at > 0 && stop(m_at).tag == 1; }
    void carry(const JobFeed& f) {
        const bool run = f.speed > kHeavySpeed;
        m_grip = saturate(m_grip + (run ? -kHeavyGrip * (f.speed / kHeavySpeed) : 0.35f) * f.dt);
        if (f.crashes > 0 && f.crashHard > 1.5f) m_grip -= 0.12f * f.crashHard;
        m.mood = saturate(m_grip);
        if (run && m_grip < 0.6f) m.detail = "It is slipping out of your hands: slow down";
        if (m_grip > 0.0f) return;
        m_grip = 1.0f;
        if (++m_drops >= 3) { fail(JobFail::Dropped); return; }
        m_down = true;
        m_lies = f.pos;
        say("You dropped the crate");
    }
    void step(const JobFeed& f) override {
        const JobSpot& to = stop(m_at);
        aimAt(to, false);
        m.step = std::max(m_at - 1, 0);
        m.progress = (float)m.step / (float)m.steps;
        m.aboard = loaded() && !m_down ? 1 : 0;
        if (m_down) {
            prop(JobThing::Crate, m_lies);
            m.target = m_lies;
            m.objective = "Pick the crate up again";
            m.detail = text("Dropped %d of 3 times", m_drops);
            if (hold(f, standsAt(f, m_lies, 2.2f), 1.0f)) m_down = false;
            return;
        }
        static const char* const kFirst[3] = { "Get the messages at ", "Get the first crate at ", "Fetch the luggage at " };
        static const char* const kThen[3] = { "Take the message to ", "Carry the crate to ", "Run to the ferry at " };
        prop(JobThing::Person, to.walk + Vec3(1.2f, 0, 0), -HALF_PI, m_at);
        if (m_at == 0) {
            m.objective = kFirst[m_offer.variant] + to.name;
            m.detail = m_offer.variant == Ferry ? "She sails when the clock runs out" : "The clock starts when you have it";
            if (hold(f, standsAt(f, to.walk), kHandOver)) { ++m_at; clock(m_offer.limit); }
            return;
        }
        m.objective = (loaded() ? kThen[m_offer.variant] : "Go back for a crate at ") + to.name;
        m.detail = m_offer.variant == Ferry ? "She will not wait" : text("%d to go", stops() - m_at);
        if (!onFoot(f)) return;
        if (m_offer.variant == Crates && loaded()) { carry(f); if (!m.running() || m_down) return; }
        if (!hold(f, standsAt(f, to.walk), kHandOver)) return;
        if (loaded()) {
            int paid = 0;
            for (int i = 1; i < stops(); ++i) paid += m_offer.variant != Crates || stop(i).tag == 1;
            earn(m_offer.variant == Ferry ? "Luggage aboard" : "Delivered, " + to.name, m_offer.pay / std::max(paid, 1));
            say("Delivered");
        } else say("Mind your back");
        m_grip = 1.0f;
        if (++m_at < stops()) return;
        const float well = saturate(inTime() - 0.25f * (float)m_drops);
        earn("For being quick", (int)std::lround((float)m_offer.pay * kRate[(int)JobKind::Harbour].bonus * well));
        if (f.rain > 0.3f) earn("In that weather", (int)std::lround((float)m_offer.pay * kRainPay));
        finish(0.35f + 0.65f * well);
    }
};

// ================================ lost tiles =====================================
class FindsJob : public Job {
    int m_warm = 0;
    void begin(const JobFeed&) override { m.steps = 1; }
    void step(const JobFeed& f) override {
        const JobSpot& s = stop(0);
        m.hasTarget = true;
        m.target = s.look;
        m.targetRadius = kFindLead;
        m.objective = "Search the circle for a painted tile";
        const float d = lengthXZ(f.pos - s.walk);
        if (d < 40.0f) prop(JobThing::Tile, s.walk, 0, m_offer.variant);
        const int warm = d < 7.0f ? 4 : d < 15.0f ? 3 : d < 28.0f ? 2 : lengthXZ(f.pos - s.look) < kFindLead ? 1 : 0;
        static const char* const kHow[5] = { "", "Cold", "Warm", "Hot", "Burning" };
        m.detail = f.vehicle != JobVehicle::Foot && warm ? "You will have to get out and look" : warm ? kHow[warm] : m_offer.title;
        if (warm > m_warm && warm >= 2) say(kHow[warm]);
        m_warm = warm;
        if (f.vehicle != JobVehicle::Foot || d > kFindReach || std::fabs(f.pos.y - s.walk.y) > 1.5f) return;
        earn("A lost tile", m_offer.pay);
        finish(1.0f);
    }
};

} // namespace

std::unique_ptr<Job> makeFootJob(JobKind k) {
    switch (k) {
    case JobKind::Courier: return std::make_unique<CourierJob>();
    case JobKind::Papers:  return std::make_unique<PapersJob>();
    case JobKind::Harbour: return std::make_unique<HarbourJob>();
    default:               return std::make_unique<FindsJob>();
    }
}

} // namespace pm
