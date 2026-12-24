// JobsSight.cpp - work that is about looking: showing people the city, and taking its picture.
#include "Jobs.h"
#include "../world/NewYork.h"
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
constexpr float kEye = 1.65f;

// How far off the middle of the view a thing is, in radians.
float offView(const JobFeed& f, const Vec3& at) {
    const Vec3 d = normalizeSafe(at - (f.pos + Vec3(0, kEye, 0)), Vec3(0, 0, 1));
    const Vec3 v(std::sin(f.look) * std::cos(f.pitch), std::sin(f.pitch), std::cos(f.look) * std::cos(f.pitch));
    return std::acos(clampf(dot(d, v), -1.0f, 1.0f));
}

// =================================== the guide ===================================
// The questions are about what is really there: the answers are read off the plan
// of the district at the place where they are asked.
struct Quiz {
    std::string ask, answer[3];
    int right = 0;
};
class Asker {
public:
    bool next(const JobWorld& w, const JobSpot& here, JobRand& r, Quiz& q) {
        for (int i = 0; i < 24; ++i) {
            const int t = r.dice(8);
            if (m_asked >> t & 1u) continue;
            std::string a[3];
            if (!make(t, w, here, r, q.ask, a)) continue;
            m_asked |= 1u << t;
            q.right = r.dice(3);
            const int other = r.dice(2);
            for (int k = 0, n = 0; k < 3; ++k) q.answer[k] = k == q.right ? a[0] : a[1 + (n++ + other) % 2];
            return true;
        }
        return false;
    }
private:
    unsigned m_asked = 0;
    // a[0] is the truth.
    static bool make(int t, const JobWorld& w, const JobSpot& here, JobRand& r, std::string& ask, std::string* a) {
        const Vec3 p = here.walk;
        int ave = 0, st = 0;
        for (int i = 1; i < ny::kAvenues; ++i) if (std::fabs(p.x - ny::kAvenueX[i]) < std::fabs(p.x - ny::kAvenueX[ave])) ave = i;
        for (int k = 1; k < ny::kStreets; ++k) if (std::fabs(p.z - ny::streetZ(k)) < std::fabs(p.z - ny::streetZ(st))) st = k;
        auto street = [](int k) { char b[32]; ny::streetName(k, b, 32); return std::string(b); };
        switch (t) {
        case 0: {
            ask = "\"What are we looking at?\"";
            a[0] = here.name;
            const int n = (int)w.sights().size(), from = r.dice(n);
            int k = 1;
            for (int i = 0; i < n && k < 3; ++i) { const std::string& s = w.sights()[(size_t)((from + i) % n)].name; if (s != here.name) a[k++] = s; }
            return k == 3;
        }
        case 1:
            ask = "\"Which avenue is nearest to us?\"";
            a[0] = ny::avenueName(ave); a[1] = ny::avenueName((ave + 2) % ny::kAvenues); a[2] = ny::avenueName((ave + 4) % ny::kAvenues);
            return true;
        case 2: {
            ask = "\"If we walk two blocks north, which street is that?\"";
            const int to = st + 2;
            if (st >= ny::kCross - 2 && st <= ny::kCross) return false;           // the expressway counts for one, and nobody agrees which
            if (to + 1 >= ny::kStreets || std::fabs(p.z - ny::streetZ(st)) > 25.0f) return false;
            a[0] = street(to); a[1] = street(to + 1); a[2] = street(std::max(st - 1, 0));
            return true;
        }
        case 3:
            ask = "\"What does the expressway turn into?\"";
            a[0] = "Kings Bridge"; a[1] = "River Drive"; a[2] = "a tunnel";
            return true;
        case 4: {
            ask = "\"How far is it to the river from here?\"";
            const int d = std::max((int)((ny::kShoreX - p.x) / 100.0f + 0.5f), 1);
            a[0] = text("about %d m", d * 100); a[1] = text("about %d m", d * 100 + 700); a[2] = d > 6 ? text("about %d m", d * 50) : text("about %d m", d * 100 + 1500);
            return true;
        }
        case 5:
            ask = "\"Which avenue does the elevated railway run over?\"";
            a[0] = ny::avenueName(4); a[1] = ny::avenueName(1); a[2] = ny::avenueName(3);
            return true;
        case 6: {
            ask = "\"Is the park uptown or downtown of us?\"";
            const float z = 0.5f * (ny::kParkZ0 + ny::kParkZ1);
            if (std::fabs(p.z - z) < 220.0f) return false;
            a[0] = p.z < z ? "Uptown, to the north" : "Downtown, to the south"; a[1] = p.z < z ? "Downtown, to the south" : "Uptown, to the north"; a[2] = "Across the river";
            return true;
        }
        default:
            ask = "\"What is that park called?\"";
            a[0] = "Hamilton Green"; a[1] = "Aldric Common"; a[2] = "Tannery Gardens";
            return true;
        }
    }
};

class GuideJob : public Job {
    enum class Stage { Meet, Walk, Show, Ask };
    Stage m_stage = Stage::Meet;
    int   m_at = 1, m_party = 0, m_first = 0, m_right = 0;
    float m_away = 0.0f, m_ask = 0.0f, m_quiet = 0.0f;
    Vec3  m_group;
    std::vector<Vec3> m_trail;
    size_t m_next = 0;
    Asker m_asker;
    Quiz  m_quiz;

    void begin(const JobFeed&) override {
        m_party = m_first = m_offer.variant;
        m_group = stop(0).walk;
        m.steps = stops() - 1;
    }
    // They follow in the guide's footsteps, at their own pace.
    void follow(const JobFeed& f) {
        if (m_trail.empty() || lengthXZ(m_trail.back() - f.pos) > 1.0f) m_trail.push_back(f.pos);
        float step = kGroupPace * f.dt;
        while (m_next < m_trail.size() && step > 0.0f && lengthXZ(f.pos - m_group) > 2.5f) {
            const Vec3 d = m_trail[m_next] - m_group;
            const float len = length(d);
            if (len <= step) { m_group = m_trail[m_next++]; step -= len; }
            else { m_group = m_group + d * (step / len); step = 0.0f; }
        }
        const float lag = lengthXZ(f.pos - m_group);
        m_quiet -= f.dt;
        if (lag > kGroupLost || !(f.vehicle == JobVehicle::Foot)) {
            m_away += f.dt;
            if (m_quiet <= 0.0f) { say("\"Wait for us!\""); m_quiet = 6.0f; }
            if (m_away > kGroupPatience) {
                m_away = 0.0f;
                --m_party;
                say("Somebody has had enough and gone home");
                if (2 * m_party <= m_first) fail(JobFail::LostGroup);
            }
        } else m_away = std::max(m_away - 2.0f * f.dt, 0.0f);
        m.mood = saturate(1.0f - m_away / kGroupPatience) * (float)m_party / (float)std::max(m_first, 1);
    }
    void step(const JobFeed& f) override {
        m.step = m_at - 1;
        m.progress = (float)(m_at - 1) / (float)m.steps;
        for (int i = 0; i < m_party; ++i)
            prop(JobThing::Person, m_group + Vec3(0.8f * std::sin(2.4f * (float)i), 0, 0.8f * std::cos(2.4f * (float)i)) * (float)(i > 0), f.yaw, i);
        if (m_stage == Stage::Meet) {
            aimAt(stop(0), false);
            m.objective = "Meet the group at " + stop(0).name;
            m.detail = text("%d people, all on foot", m_party);
            if (!hold(f, standsAt(f, stop(0).walk), 1.5f)) return;
            m_stage = Stage::Walk;
            m.aboard = m_party;
            clock(m_offer.limit);
            say("\"Lead the way!\"");
            return;
        }
        follow(f);
        if (!m.running()) return;
        m.aboard = m_party;
        const JobSpot& to = stop(m_at);
        const float lag = lengthXZ(f.pos - m_group);
        aimAt(to, false);
        m.targetRadius = 7.0f;
        if (m_stage == Stage::Ask) {
            m_ask -= f.dt;
            m.objective = "Answer: 1, 2 or 3";
            m.detail = text("%.0f s to think", (double)std::max(m_ask, 0.0f));
            if (f.choice >= 0 && f.choice < 3) {
                const bool right = f.choice == m_quiz.right;
                m_right += right;
                say(right ? "\"So that is it! Thank you.\"" : "\"Really? The book says " + m_quiz.answer[m_quiz.right] + ".\"");
            } else if (m_ask > 0.0f) return;
            m.question.clear();
            m_stage = Stage::Walk;
            if (++m_at < stops()) return;
            const float well = saturate(0.6f * (float)m_right / (float)(stops() - 1) + 0.4f * (float)m_party / (float)m_first);
            earn("The tour", m_offer.pay);
            earn(text("Tips from %d people", m_party), (int)std::lround((float)m_offer.pay * kRate[(int)JobKind::Guide].bonus * well));
            finish(well);
            return;
        }
        const bool here = standsAt(f, to.walk, 7.0f);
        if (!here || lag > kGroupNear) {
            m.objective = here ? "Wait until everybody is here" : "Lead them to " + to.name;
            m.detail = lag > 0.6f * kGroupLost ? "They are falling behind" : text("%d with you", m_party);
            hold(f, false, 1.0f);
            return;
        }
        m.objective = "Show them " + to.name;
        m.detail = "Look at it";
        Vec3 level = to.look;
        level.y = f.pos.y + kEye;                       // facing it is enough
        JobFeed flat = f;
        flat.pitch = 0.0f;
        if (!hold(f, offView(flat, level) < 0.6f, kShowTime)) return;
        if (m_asker.next(*m_world, to, m_rng, m_quiz)) {
            m_stage = Stage::Ask;
            m_ask = kAskTime;
            m.question = m_quiz.ask;
            for (int i = 0; i < 3; ++i) m.answer[i] = m_quiz.answer[i];
        }
    }
};

// ================================= the photographer ================================
class PhotoJob : public Job {
    int   m_at = 0, m_film = kFilm;
    float m_sum = 0.0f;

    void begin(const JobFeed&) override { m.steps = stops() - 1; }
    bool river() const { return m_offer.variant == 1; }
    void shoot(const JobFeed& f, const JobSpot& to) {
        --m_film;
        const float framing = saturate(1.0f - offView(f, to.look) / (24.0f * DEG2RAD)), steady = saturate(1.0f - f.speed / 1.5f);
        const float light = !m_offer.anyHour() ? 1.0f : jobHourIn(f.hour, 6.0f, 20.0f) ? 0.9f : 0.6f;
        const float score = saturate(0.55f * framing + 0.20f * steady + 0.25f * light - 0.20f * f.rain);
        const char* wrong = framing < 0.35f ? "It is not in the picture" : steady < 0.4f ? "Blurred: stand still" : score < kShotFair ? "Too dark to print" : nullptr;
        if (wrong) {
            say(wrong);
            if (m_film <= 0) fail(JobFail::NoFilm);
            return;
        }
        m_sum += score;
        m_film = kFilm;
        say(score > 0.85f ? "That is the cover" : score > 0.65f ? "A good one" : "It will do");
        earn("Picture of " + to.name, m_offer.pay / (stops() - 1));
        if (++m_at < stops()) return;
        const float well = saturate((m_sum / (float)(stops() - 1) - kShotFair) / (0.95f - kShotFair));
        earn("For the eye", (int)std::lround((float)m_offer.pay * kRate[(int)JobKind::Photo].bonus * well));
        finish(0.2f + 0.8f * well);
    }
    void step(const JobFeed& f) override {
        const JobSpot& to = stop(m_at);
        const bool foot = f.vehicle == JobVehicle::Foot;
        aimAt(to, !river() && !foot);
        m.step = std::max(m_at - 1, 0);
        m.progress = (float)m.step / (float)m.steps;
        if (m_at == 0) {
            m.objective = "Fetch the film at " + to.name;
            m.detail = "The clock starts when you have it";
            if (hold(f, standsAt(f, to.walk) || (!river() && pulledUp(f, to)), 1.5f)) { ++m_at; clock(m_offer.limit); }
            return;
        }
        m.aboard = m_film;
        if (!m_offer.anyHour() && !jobHourIn(f.hour, m_offer.hour0, m_offer.hour1 + 1.5f)) { fail(JobFail::LightGone); return; }
        const float d = lengthXZ(f.pos - to.walk);
        if (!foot || d > 7.0f || std::fabs(f.pos.y - to.walk.y) > kStorey) {
            m.objective = "Get to the spot for " + to.name;
            m.detail = !foot && d < 25.0f ? "Get out and walk to the mark" : text("%d frames", m_film);
            m.targetRadius = foot ? 7.0f : kKerbReach;
            return;
        }
        const float off = offView(f, to.look);
        m.objective = "Take the picture: " + to.name;
        m.hold = saturate(1.0f - off / (24.0f * DEG2RAD));
        m.detail = m.hold < 0.35f ? "Point the camera at it" : f.speed > 0.9f ? "Stand still" : "Now";
        if (f.use) { m.hold = 0.0f; shoot(f, to); }
    }
};

} // namespace

std::unique_ptr<Job> makeSightJob(JobKind k) {
    if (k == JobKind::Guide) return std::make_unique<GuideJob>();
    return std::make_unique<PhotoJob>();
}

} // namespace pm
