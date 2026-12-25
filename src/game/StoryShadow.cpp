// StoryShadow.cpp - the steps that need somebody else: following, being followed,
// catching, standing by, listening. One class for each. See Story.h.
//
// The other person walks the pavements or drives the lanes by the same maps the player
// has. They are props: nobody collides with them, and nobody is hurt.
#include "Story.h"
#include "CityMap.h"
#include "LaneRider.h"
#include "../world/NewYork.h"
#include "../world/Roads.h"
#include "../world/Sidewalks.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace pm {
namespace {

// Somebody on foot, on a line of points.
struct Walker {
    std::vector<Vec3> line;
    size_t at = 0;
    Vec3  pos;
    float yaw = 0.0f;
    void set(std::vector<Vec3> l) { line = std::move(l); at = 1; if (!line.empty()) pos = line[0]; }
    // Keeps where he is; the line leads on from there.
    void turnTo(std::vector<Vec3> l) { line = std::move(l); at = 1; }
    bool arrived() const { return at >= line.size(); }
    void walk(float step) {
        while (step > 0.0f && !arrived()) {
            const Vec3 d = line[at] - pos;
            const float len = length(d);
            if (len > 1e-3f) yaw = std::atan2(d.x, d.z);
            if (len <= step) { pos = line[at++]; step -= len; }
            else { pos = pos + d * (step / len); step = 0.0f; }
        }
    }
};
bool seesBody(const StoryWorld& w, const Vec3& from, const Vec3& to) {
    if (std::fabs(from.y - to.y) > 4.0f) return false;             // another storey
    return w.jobs().sees(from + Vec3(0, 1.6f, 0), to + Vec3(0, 1.3f, 0), 0.4f);
}
constexpr float kHidden = 25.0f;                 // nearer than this a wall between does not lose anybody

// ==================================== following ====================================
class FollowStep : public StoryDo {
    static constexpr float kFootPace = 1.45f, kFar = 62.0f, kFarDriving = 170.0f, kPatience = 11.0f;
    Walker m_man;
    LaneRider m_car;
    float m_seen = 0.0f, m_lost = 0.0f, m_next = 0.0f, m_looking = 0.0f;
    bool  m_away = false, m_ends = false;        // has set off; has got there

    void begin(const StoryFeed&) override {
        const StoryPlace& from = m_world->place(m_step->from);
        m_next = m_rng.in(12.0f, 18.0f);
        if (m_step->wheels) {
            m_car.cfg.hurry = 0.80f;
            m_car.place(m_world->jobs().roads(), from.at);
        } else m_man.set(m_world->path(from.person, m_place->person));
    }
    void step(const StoryFeed& f, StoryState& m) override {
        const bool wheels = m_step->wheels;
        const Vec3 him = wheels ? m_car.pos() : m_man.pos;
        const float yaw = wheels ? m_car.yaw() : m_man.yaw;
        if (wheels) m.props.push_back({ StoryThing::Car, him, yaw, 3 });
        else m.props.push_back({ StoryThing::Person, him, m_looking > 0.0f ? yaw + PI : yaw, storyLook(m_step->who, *m_mission) });
        const float d = lengthXZ(f.pos - him);
        m.hasTarget = true;
        m.targetDriving = wheels;
        m.target = him;
        m.targetRadius = wheels ? 40.0f : 25.0f;
        m.barOf = "Noticed";
        m.barBad = true;
        m.bar = saturate(m_seen);
        if (!m_away) {                           // he waits until there is somebody to follow him
            m.detail = wheels ? (f.travel == Travel::Car ? "Come up behind the car, not too near" : "You need a car for this") : "Come nearer, but not too near";
            if (d > (wheels ? 70.0f : 34.0f) || (wheels && f.travel != Travel::Car)) return;
            m_away = true;
            if (wheels) m_car.go(m_world->jobs().map(), m_place->at);
        }
        if (wheels) { m_car.update(f.dt); m_ends = m_car.arrived(); }
        else {
            // Every so often he stops and looks over his shoulder.
            m_next -= f.dt;
            m_looking = std::max(m_looking - f.dt, 0.0f);
            if (m_next <= 0.0f) { m_looking = 2.6f; m_next = m_rng.in(15.0f, 23.0f); }
            if (m_looking <= 0.0f) m_man.walk(kFootPace * f.dt);
            m_ends = m_man.arrived();
        }
        const bool sight = seesBody(*m_world, him, f.pos);
        float worry = -0.05f;
        // Whom he meets coming the other way, and who stands about, is nobody to him.
        if (wheels) { if (d < 11.0f && f.speed > 2.0f) worry = 0.16f; }
        else {
            if (sight && d < 5.0f && f.speed > 0.6f) worry = 0.45f;
            else if (sight && m_looking > 0.4f && m_looking < 2.2f && d < 30.0f && f.speed > 0.6f) worry = 0.42f;
        }
        m_seen = clampf(m_seen + worry * f.dt, 0.0f, 1.0f);
        const bool gone = d > (wheels ? kFarDriving : kFar) || (!wheels && !sight && d > kHidden);
        m_lost = gone ? m_lost + f.dt : std::max(m_lost - 2.0f * f.dt, 0.0f);
        m.detail = gone ? "You are losing him" : m_looking > 0.0f ? "He is looking round: stand still" : m_next < 2.0f && !wheels ? "He is slowing down"
                 : d < (wheels ? 16.0f : 8.0f) ? "Too near" : "Keep your distance";
        m.bar = saturate(m_seen);
        if (m_seen >= 1.0f) { fail(StoryFail::Seen); return; }
        if (m_lost > kPatience) { fail(StoryFail::LostSight); return; }
        if (m_ends && d < (wheels ? kFarDriving : kFar)) done_();
    }
};

// ==================================== getting away ====================================
class EscapeStep : public StoryDo {
    static constexpr float kPace = 3.3f, kFree = 95.0f, kHideFor = 9.0f;
    Walker m_man;
    LaneRider m_car;
    float m_plan = 0.0f, m_hid = 0.0f, m_touch = 0.0f, m_climb = 0.0f;
    Vec3  m_goal = Vec3(1e9f, 0, 0), m_start;    // standing still is not getting away
    bool  m_ran = false;

    void begin(const StoryFeed& f) override {
        m_start = f.pos;
        const JobWorld& w = m_world->jobs();
        // Out of a doorway some way off, never on top of the player.
        const JobSpot* best = nullptr;
        const float want = m_step->wheels ? 75.0f : 32.0f;
        for (const JobSpot& s : w.spots()) {
            const float d = lengthXZ(s.walk - f.pos);
            if (d > 0.7f * want && (!best || std::fabs(d - want) < std::fabs(lengthXZ(best->walk - f.pos) - want))) best = &s;
        }
        if (!best) return;
        if (m_step->wheels) { m_car.cfg.hurry = 1.0f; m_car.place(w.roads(), best->at); }
        else m_man.set({ best->walk });
    }
    void step(const StoryFeed& f, StoryState& m) override {
        const bool wheels = m_step->wheels;
        const Vec3 him = wheels ? m_car.pos() : m_man.pos;
        const float d = lengthXZ(f.pos - him);
        const bool sight = !wheels ? seesBody(*m_world, him, f.pos) : d < 45.0f || seesBody(*m_world, him, f.pos);
        const bool carried = f.travel == Travel::Train || f.travel == Travel::Bus || f.travel == Travel::Cab || (!wheels && f.travel == Travel::Car);
        m_plan -= f.dt;
        if (m_plan <= 0.0f) {
            m_plan = wheels ? 3.0f : 1.0f;
            if (wheels) m_car.go(m_world->jobs().map(), Vec3(f.pos.x, 0, f.pos.z));
            // A new way only when the old one leads nowhere near: thought over every
            // second, it begins every time with a step back to the last crossing.
            else if (m_man.arrived() || lengthXZ(f.pos - m_goal) > 6.0f + 0.2f * d) { m_goal = f.pos; m_man.turnTo(m_world->path(him, Vec3(f.pos.x, him.y, f.pos.z))); }
        }
        if (wheels) m_car.update(f.dt); else m_man.walk(kPace * f.dt);
        // Stairs and lifts take him a while, and then he is up there as well.
        const bool above = !wheels && d < 6.0f && std::fabs(f.pos.y - him.y) > 2.0f;
        m_climb = above ? m_climb + f.dt : 0.0f;
        if (m_climb > 7.0f) { m_man.set({ Vec3(him.x, f.pos.y, him.z) }); m_climb = m_plan = 0.0f; }
        m_ran = m_ran || lengthXZ(f.pos - m_start) > 25.0f;
        if (wheels) m.props.push_back({ StoryThing::Car, him, m_car.yaw(), 3 });
        else m.props.push_back({ StoryThing::Person, him, m_man.yaw, storyLook(m_step->who, *m_mission) });

        const bool hidden = (m_ran && !sight && d > 12.0f) || (carried && f.speed > 3.0f) || d > (wheels ? 1.7f * kFree : kFree);
        m_hid = hidden ? m_hid + f.dt * (carried ? 2.0f : 1.0f) : std::max(m_hid - 1.5f * f.dt, 0.0f);
        const bool caught = wheels ? d < 7.0f && std::fabs(f.speed) < 2.0f : d < 1.6f && std::fabs(f.pos.y - him.y) < 1.5f;
        m_touch = caught ? m_touch + f.dt : 0.0f;
        m.hasTarget = false;
        m.barOf = "Hidden";
        m.bar = saturate(m_hid / kHideFor);
        m.detail = hidden ? "Keep out of sight" : d < 14.0f ? "Right behind you" : wheels ? "Turn off, and keep turning" : "Round a corner, into a crowd, onto a train";
        if (m_touch > (wheels ? 2.0f : 0.5f)) fail(StoryFail::Caught);
        else if (m_hid >= kHideFor) done_();
    }
};

// ====================================== catching ======================================
class ChaseStep : public StoryDo {
    static constexpr float kBurst = 5.7f, kTired = 2.8f, kTiresIn = 45.0f;
    static constexpr float kLost = 75.0f, kLostDriving = 230.0f;
    Walker m_man;
    JobPace m_road;
    float m_ran = 0.0f, m_away = 0.0f, m_near = 0.0f, m_end = 0.0f;
    bool  m_off = false;

    void begin(const StoryFeed& f) override {
        const StoryPlace& from = m_world->place(m_step->from);
        // Never within arm's reach to begin with: that would be no chase at all.
        const float start = lengthXZ(f.pos - from.person) < 60.0f ? 22.0f : 0.0f;
        if (m_step->wheels) {
            JobSpot a, b;
            a.at = from.at; a.yaw = from.atYaw; b.at = m_place->at;
            m_road = jobRoute(m_world->jobs(), { a, b }, 0.78f);
            m_ran = m_road.when(2.0f * start);
        } else {
            m_man.set(m_world->path(from.person, m_place->person));
            m_man.walk(start);
        }
    }
    void step(const StoryFeed& f, StoryState& m) override {
        const bool wheels = m_step->wheels;
        float yaw = m_man.yaw;
        Vec3 him = m_man.pos;
        if (wheels) him = m_road.p.empty() ? m_place->at : m_road.atTime(m_ran, &yaw);
        const float d = length(f.pos - him);
        m.props.push_back({ wheels ? StoryThing::Car : StoryThing::Person, him, yaw, wheels ? 5 : storyLook(m_step->who, *m_mission) });
        m.hasTarget = true;
        m.targetDriving = wheels;
        m.target = him;
        m.targetRadius = wheels ? 12.0f : 2.5f;
        if (!m_off) {                            // runs when he sees who is coming
            m.detail = wheels && f.travel != Travel::Car ? "You need a car for this" : m_world->place(m_step->from).name;
            if (d > (wheels ? 45.0f : 20.0f) || (wheels && f.travel != Travel::Car)) return;
            m_off = true;
        }
        m_ran += f.dt;
        bool ends;
        if (wheels) ends = m_ran >= m_road.time();
        else {
            m_man.walk(lerpf(kBurst, kTired, saturate(m_ran / kTiresIn)) * f.dt);
            ends = m_man.arrived();
        }
        const float lost = wheels ? kLostDriving : kLost;
        m_away = d > lost ? m_away + f.dt : 0.0f;
        m_near = d < (wheels ? 16.0f : 2.4f) ? m_near + f.dt : std::max(m_near - f.dt, 0.0f);
        const float need = wheels ? 4.0f : 0.15f;
        m.barOf = wheels ? "On his bumper" : "Ahead by";
        m.bar = wheels ? saturate(m_near / need) : saturate(d / lost);
        m.barBad = !wheels;
        m.detail = d > 0.6f * lost ? "He is getting away" : wheels ? "Stay close behind him until he gives up" : m_ran > 25.0f ? "He is running out of breath" : "After him";
        if (m_near >= need) { done_(); return; }
        // Where he was running to there is a door, and then he is through it.
        m_end = ends ? m_end + f.dt : 0.0f;
        if (m_away > 5.0f || m_end > 5.0f) fail(StoryFail::GotAway);
    }
};

// ==================================== standing by ======================================
class ProtectStep : public StoryDo {
    static constexpr float kPace = 1.25f, kStare = 0.35f, kEvery = 8.5f;
    struct Pest { Walker way; bool off = false; int look = 0; float stared = 0.0f; };
    std::vector<Pest> m_pests;
    std::vector<Vec3> m_from;                    // where they can come from
    float m_nerve = 1.0f, m_wave = 3.0f, m_alone = 0.0f, m_stood = 0.0f;
    int   m_sent = 0;
    bool  m_on = false;

    void begin(const StoryFeed&) override {
        const Vec3 c = m_place->person;
        for (float r : { 17.0f, 13.0f, 9.0f, 6.0f })
            for (int i = 0; i < 16 && m_from.size() < 6; ++i) {
                const float a = TWO_PI * (float)i / 16.0f;
                const Vec3 q = c + Vec3(std::sin(a), 0, std::cos(a)) * r;
                float y;
                if (!m_world->stands(q, 0.3f, y) || std::fabs(y - c.y) > 0.3f || (m_place->street && m_world->walks().onRoadway(q))) continue;
                if (m_world->jobs().sees(c + Vec3(0, 0.6f, 0), q + Vec3(0, 0.6f, 0), 0.2f)) m_from.push_back(q);
            }
        if (m_from.empty()) m_from.push_back(m_place->stand);
    }
    void step(const StoryFeed& f, StoryState& m) override {
        const Vec3 ward = m_place->person;
        m.props.push_back({ StoryThing::Person, ward, m_place->yaw, storyLook(m_step->who, *m_mission) });
        aim(m, *m_place, false);
        m.targetRadius = 12.0f;
        const float d = lengthXZ(f.pos - ward);
        const bool level = std::fabs(f.pos.y - ward.y) < 3.0f;
        if (!m_on) { m.detail = m_place->name; m_on = level && d < 6.0f; return; }
        m_stood += f.dt;
        m_wave -= f.dt;
        if (m_wave <= 0.0f && m_step->size - m_stood > 6.0f) {
            Pest p;
            p.way.set({ m_from[(size_t)m_rng.dice((int)m_from.size())], ward });
            p.look = storyLook(StoryWho::GreyHat, *m_mission) + 2 * (m_sent % 3);
            m_pests.push_back(p);
            ++m_sent;
            m_wave = kEvery * m_rng.in(0.85f, 1.15f);
        }
        bool coming = false;
        for (Pest& p : m_pests) {
            const float mine = lengthXZ(f.pos - p.way.pos), his = lengthXZ(ward - p.way.pos);
            if (!p.off) {
                coming = true;
                // One look from somebody who is not going anywhere is enough.
                p.stared = mine < 2.6f && level && f.travel == Travel::Foot ? p.stared + f.dt : 0.0f;
                if (p.stared > kStare) { p.off = true; m.note = "He thinks better of it"; }
                else if (his < 1.7f) { p.off = true; m_nerve -= 0.36f; m.note = "He had his say"; }
                if (p.off) p.way.turnTo({ p.way.pos, m_from[(size_t)m_rng.dice((int)m_from.size())] });
            }
            p.way.walk((p.off ? 1.6f : kPace) * f.dt);
            m.props.push_back({ StoryThing::Person, p.way.pos, p.way.yaw, p.look });
        }
        m_pests.erase(std::remove_if(m_pests.begin(), m_pests.end(), [](const Pest& p) { return p.off && p.way.arrived(); }), m_pests.end());
        m_alone = d > 30.0f || !level ? m_alone + f.dt : 0.0f;
        m.barOf = "Nerve";
        m.bar = saturate(m_nerve);
        m.timeLeft = -1.0f;
        m.detail = coming ? "Stand in his way" : "Stay close";
        char left[48];
        std::snprintf(left, sizeof left, "   %d s more", (int)std::ceil(std::max(m_step->size - m_stood, 0.0f)));
        m.detail += left;
        if (m_nerve <= 0.0f) fail(StoryFail::LostHeart);
        else if (m_alone > 9.0f) fail(StoryFail::LeftAlone);
        else if (m_stood >= m_step->size) done_();
    }
};

// ====================================== listening ======================================
class ListenStep : public StoryDo {
    static constexpr float kHear = 13.0f, kNotice = 4.6f;
    Vec3  m_one, m_two;
    float m_said = 0.0f, m_seen = 0.0f, m_gap = 0.0f;
    int   m_line = -1;

    void begin(const StoryFeed&) override {
        // The two of them stand past the place, so that the place itself is where to stop.
        const Vec3 out = m_place->person - m_place->stand;
        m_one = m_place->person;
        for (float d : { 7.5f, 6.8f, 6.0f, 5.4f })
            for (int i = 0; i < 16; ++i) {
                const float a = std::atan2(out.x, out.z) + TWO_PI * (float)((i + 1) / 2) * (i % 2 ? 1.0f : -1.0f) / 16.0f;
                const Vec3 q = m_place->stand + Vec3(std::sin(a), 0, std::cos(a)) * d, side(std::cos(a), 0, -std::sin(a));
                float y0, y1;
                if (!m_world->stands(q, 0.3f, y0) || !m_world->stands(q + side * 1.1f, 0.3f, y1) || std::fabs(y0 - q.y) > 0.3f || std::fabs(y1 - y0) > 0.1f) continue;
                if (m_place->street && (m_world->walks().onRoadway(q) || m_world->walks().onRoadway(q + side * 1.1f))) continue;
                if (!m_world->jobs().sees(m_place->stand + Vec3(0, 1.5f, 0), q + Vec3(0, 1.5f, 0), 0.2f)) continue;
                m_one = Vec3(q.x, y0, q.z);
                m_two = m_one + side * 1.1f;
                return;
            }
        m_two = m_one + Vec3(0.9f, 0, 0);
    }
    int heard() const override { return m_line; }
    void step(const StoryFeed& f, StoryState& m) override {
        const Vec3 way = m_two - m_one;
        const float yaw = std::atan2(way.x, way.z);
        // Whoever speaks first and whoever answers him.
        StoryWho a = m_step->who, b = StoryWho::GreyHat;
        for (const StoryLine& l : m_step->onWay) if (l.who != a) { b = l.who; break; }
        m.props.push_back({ StoryThing::Person, m_one, yaw, storyLook(a, *m_mission) });
        m.props.push_back({ StoryThing::Person, m_two, yaw + PI, storyLook(b, *m_mission) });
        aim(m, *m_place, false);
        const Vec3 mid = (m_one + m_two) * 0.5f;
        const float d = lengthXZ(f.pos - mid);
        const bool level = std::fabs(f.pos.y - mid.y) < 2.0f, hears = level && d < kHear && f.travel == Travel::Foot;
        const float worry = level && d < kNotice ? 0.42f : hears && f.speed > 3.2f ? 0.25f : -0.12f;
        m_seen = clampf(m_seen + worry * f.dt, 0.0f, 1.0f);
        m.barOf = "Noticed";
        m.barBad = true;
        m.bar = m_seen;
        m.detail = !hears ? (m_line < 0 ? m_place->name : "Too far off to hear") : level && d < kNotice ? "Too near" : "Stand still and listen";
        if (m_seen >= 1.0f) { fail(StoryFail::Noticed); return; }
        if (!hears) return;
        m_said -= f.dt;
        if (m_said > 0.0f) return;
        if (++m_line >= (int)m_step->onWay.size()) { done_(); return; }
        m_said = 1.4f + 0.062f * (float)std::char_traits<char>::length(m_step->onWay[(size_t)m_line].text);
    }
};
}

std::unique_ptr<StoryDo> makeStoryShadow(const StoryStep& s) {
    switch (s.act) {
    case StoryAct::Follow:  return std::make_unique<FollowStep>();
    case StoryAct::Escape:  return std::make_unique<EscapeStep>();
    case StoryAct::Chase:   return std::make_unique<ChaseStep>();
    case StoryAct::Protect: return std::make_unique<ProtectStep>();
    case StoryAct::Listen:  return std::make_unique<ListenStep>();
    default:                return nullptr;
    }
}

} // namespace pm
