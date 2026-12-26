// The director: counts the days, shuts and opens the roads, sets the scenes that can be
// seen and lets the player have a hand in them. Calendar, stages and poses are elsewhere.
#include "CityEventsStage.h"
#include "../world/Roads.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <sstream>

namespace pm {
using namespace cityevent;

void EventScene::clear() {
    people.clear(); things.clear(); wagons.clear(); puffs.clear(); lights.clear(); noise.clear(); bangs.clear(); solids.clear(); dark.clear();
    snow = 0.0f;
}

float EventPlayState::share(const EventInfo& i) const {
    if (done) return 1.0f;
    if (i.play == EventPlay::Follow || i.play == EventPlay::Aim) return saturate(held / i.hold);
    return saturate(((float)got + (i.hold > 0 ? .999f * saturate(held / i.hold) : 0.0f)) / (float)i.count);
}

void CityEvents::init(const NewYork& city, const RoadNet& net, const StandTops& tops, const NyDetail* detail, uint32_t seed) {
    m_ground.init(city, net, tops, detail);
    m_seed = seed;
    m_sites.clear(); m_plan.clear();
    for (int k = 0; k < kCityEventKinds; ++k) {
        m_byKind[k].clear();
        for (int i = 0; i < 6; ++i) {
            EventSite s;
            s.kind = (CityEventKind)k;
            if (!work(s.kind).prepare(s, m_ground, i)) continue;
            s.good = true;
            m_byKind[k].push_back((int)m_sites.size());
            m_plan.push_back(s);
            eventland::lift(s.at);
            for (EventGate& g : s.gates) eventland::lift(g.pos);
            for (EventStander& w : s.crowd) { eventland::lift(w.at); eventland::lift(w.from); }
            m_sites.push_back(std::move(s));
        }
    }
    m_kept.clear();
    setDay(0);
}

void CityEvents::setDay(int day) {
    m_day = day;
    m_today = dayPlan(day);
    m_phase.assign(m_today.size(), EventPhase::Before);
    m_forced = false;
    m_here = -1;
    // What was done weeks ago is history.
    m_kept.erase(std::remove_if(m_kept.begin(), m_kept.end(), [&](const Kept& k) { return std::abs(k.number / 8 - day) > 8; }), m_kept.end());
}

bool CityEvents::force(CityEventKind k, float hour, int which) {
    const std::vector<int>& at = m_byKind[(int)k];
    if (at.empty()) return false;
    const EventInfo& info = cityEventInfo(k);
    EventPlan p;
    p.kind = k; p.day = m_day; p.site = at[(size_t)(which % (int)at.size())];
    p.number = m_day * 8 + 7; p.seed = mix(m_seed, (uint32_t)k + 600u);
    p.run = hour; p.build = hour - info.hours[1]; p.from = p.build - info.hours[0];
    p.clear = hour + info.hours[2]; p.over = p.clear + info.hours[3];
    m_today.assign(1, p);
    m_phase.assign(1, EventPhase::Before);
    m_kept.erase(std::remove_if(m_kept.begin(), m_kept.end(), [&](const Kept& q) { return q.number == p.number; }), m_kept.end());
    m_forced = true;
    m_here = -1;
    return true;
}

EventPlayState& CityEvents::state(int number) {
    for (Kept& k : m_kept) if (k.number == number) return k.s;
    m_kept.push_back({ number, {} });
    return m_kept.back().s;
}
const EventPlayState& CityEvents::play(int number) const {
    static const EventPlayState none;
    for (const Kept& k : m_kept) if (k.number == number) return k.s;
    return none;
}

bool CityEvents::isClosed(int link) const { return std::binary_search(m_closed.begin(), m_closed.end(), link); }

void CityEvents::marks(std::vector<EventMark>& out) const {
    out.clear();
    for (size_t i = 0; i < m_today.size(); ++i)
        if (m_phase[i] != EventPhase::Over) out.push_back({ site(m_today[i]).at, cityEventInfo(m_today[i].kind).name, m_today[i].number, m_phase[i] != EventPhase::Before });
}

void CityEvents::say(const char* text) { if (m_say.size() < 4) m_say.push_back(text); }
bool CityEvents::notice(char* out, int n) {
    if (m_say.empty()) return false;
    std::snprintf(out, (size_t)n, "%s", m_say.front().c_str());
    m_say.erase(m_say.begin());
    return true;
}

void CityEvents::stage(const EventPlan& p, const EventFeed& f, const EventPlayState& play, EventScene& out, std::vector<EventSpot>* spots, float* beat, Vec3* aim) const {
    const EventSite& at = m_plan[(size_t)p.site];
    // relief: played on the plan, and what is new in the lists goes up to where the ground is.
    const bool hill = Land::street && at.area.x0 < Land::x1 + 60 && at.area.x1 > Land::x0 - 60 && at.area.z0 < Land::z1 + 60 && at.area.z1 > Land::z0 - 60;
    EventFeed flat;
    if (hill) { flat = f; flat.eye = Land::plan(f.eye); flat.player = Land::plan(f.player); }
    const size_t had[8] = { out.people.size(), out.things.size(), out.wagons.size(), out.puffs.size(), out.lights.size(), out.noise.size(), out.bangs.size(), out.solids.size() };
    EventStage s(p, at, hill ? flat : f, play, m_ground, out);
    if (s.phase == EventPhase::Before || s.phase == EventPhase::Over) return;
    s.gates();
    work(p.kind).stage(s);
    if (hill) {
        for (size_t i = had[0]; i < out.people.size(); ++i) eventland::lift(out.people[i]);
        for (size_t i = had[1], k = 0; i < out.things.size(); ++i) {
            if (k < s.whole.size() && s.whole[k] == i) { ++k; continue; }
            if (eventland::spans(out.things[i].what)) eventland::liftSpan(out.things[i].at);
            else eventland::lift(out.things[i].at);
        }
        for (size_t i = had[2]; i < out.wagons.size(); ++i) eventland::lift(out.wagons[i]);
        for (size_t i = had[3]; i < out.puffs.size(); ++i) eventland::lift(out.puffs[i].pos);
        for (size_t i = had[4]; i < out.lights.size(); ++i) eventland::lift(out.lights[i].pos);
        for (size_t i = had[5]; i < out.noise.size(); ++i) eventland::lift(out.noise[i].pos);
        for (size_t i = had[6]; i < out.bangs.size(); ++i) eventland::lift(out.bangs[i].pos);
        for (size_t i = had[7]; i < out.solids.size(); ++i) eventland::lift(out.solids[i]);
        for (EventSpot& q : s.spots) eventland::lift(q.pos);
        eventland::lift(s.aim);
    }
    if (spots) *spots = std::move(s.spots);
    if (beat) *beat = s.beat;
    if (aim) *aim = s.aim;
}

void CityEvents::update(const EventFeed& f, float dt) {
    if (f.day >= 0) { if (f.day != m_day) setDay(f.day); }
    else if (m_hourWas >= 0 && f.hour < m_hourWas - 12.0f) setDay(m_day + 1);
    m_hourWas = f.hour;
    m_playerAt = f.player;

    m_scene.clear();
    m_closed.clear(); m_gates.clear();
    const int was = m_here;
    m_here = -1;
    m_spots.clear();
    float nearest = 1e9f;
    for (size_t i = 0; i < m_today.size(); ++i) {
        const EventPlan& p = m_today[i];
        const EventSite& s = site(p);
        const EventPhase ph = p.phase(f.hour);
        if (ph != m_phase[i]) {
            // Only what is met as it happens is told, not what was over before the game was loaded.
            if (ph == EventPhase::Running && m_phase[i] == EventPhase::Building) {
                char line[160];
                std::snprintf(line, sizeof line, "%s: %s", cityEventInfo(p.kind).name, s.name);
                say(line);
            }
            m_phase[i] = ph;
        }
        if (p.kind == CityEventKind::FirstSnow) m_scene.snow = smoothstep01((f.hour - p.from) / 1.5f);
        if (ph == EventPhase::Before || ph == EventPhase::Over) continue;
        m_closed.insert(m_closed.end(), s.links.begin(), s.links.end());
        m_gates.insert(m_gates.end(), s.gates.begin(), s.gates.end());
        auto away = [&](const Vec3& q) { return std::sqrt(sq(std::max({ s.area.x0 - q.x, q.x - s.area.x1, 0.0f })) + sq(std::max({ s.area.z0 - q.z, q.z - s.area.z1, 0.0f }))); };
        const bool far_ = p.kind == CityEventKind::Fireworks || p.kind == CityEventKind::PowerCut || p.kind == CityEventKind::FairNight;
        if (away(f.eye) > (far_ ? 2200.0f : reach)) continue;
        std::vector<EventSpot> spots;
        float beat = 0;
        Vec3 aim;
        stage(p, f, play(p.number), m_scene, &spots, &beat, &aim);
        const float d = away(f.player);
        if (d < 15.0f && d < nearest) { nearest = d; m_here = (int)i; m_spots = std::move(spots); m_beatWas = was == (int)i ? m_beat : beat; m_aim = aim; m_beat = beat; }
    }
    std::sort(m_closed.begin(), m_closed.end());
    if (m_here != was) m_inTake = false;
    if (m_here >= 0 && m_phase[(size_t)m_here] == EventPhase::Running) playOn(f, dt);
}

void CityEvents::playOn(const EventFeed& f, float dt) {
    const EventPlan& p = m_today[(size_t)m_here];
    const EventInfo& info = cityEventInfo(p.kind);
    EventPlayState& s = state(p.number);
    s.since += dt;
    const int had = s.got;
    if (s.done || m_spots.empty() || !f.afoot) return;
    auto at = [&](size_t i) { return i < m_spots.size() && m_spots[i].on && lengthXZ(m_spots[i].pos - f.player) < m_spots[i].radius && std::fabs(m_spots[i].pos.y - f.player.y) < 1.6f; };
    int here_ = -1;
    float best = 1e9f;
    for (size_t i = 0; i < m_spots.size(); ++i) { const float d = lengthXZ(m_spots[i].pos - f.player); if (at(i) && d < best) { best = d; here_ = (int)i; } }

    switch (info.play) {
    case EventPlay::Visit:
        // The work on a spot stays done for a while: a slipped finger costs a second, not all of it.
        if (here_ >= 0 && f.held) {
            s.held += dt;
            if (s.held >= info.hold) { s.held = 0; s.mask |= 1u << here_; ++s.got; }
        } else s.held = std::max(0.0f, s.held - .5f * dt);
        break;
    case EventPlay::Carry:
        if (!f.press) break;
        if (!s.carrying) { if (at(0)) s.carrying = true; }
        else if (here_ > 0) { s.carrying = false; s.mask |= 1u << here_; ++s.got; }
        break;
    case EventPlay::Follow: if (at(0) && f.held) s.held += dt; if (s.held >= info.hold) s.got = info.count; break;
    case EventPlay::Aim: {
        const Vec3 to = normalizeSafe(m_aim - f.eye, Vec3(0, 0, 1));
        if (at(0) && f.held && dot(to, normalizeSafe(f.aim, Vec3(0, 0, 1))) > .985f) s.held += dt;
        if (s.held >= info.hold) s.got = info.count;
        break;
    }
    case EventPlay::Timing:
        if (at(0) && f.press) { if (m_beat > .7f) ++s.got; else say(m_beat > .35f ? "Nearly." : "Not yet."); }
        break;
    case EventPlay::Cue:
        // beat: 0 waiting, 1 from "action" to "cut".
        if (m_beat > .5f && m_beatWas <= .5f) m_inTake = at(0);
        if (m_beat <= .5f) m_inTake = false;
        if (m_inTake && at(1)) s.got = info.count;
        break;
    }
    if (s.got != had) s.since = 0.0f;
    if (s.got >= info.count) {
        s.done = true;
        if (!s.paid) { s.paid = true; m_reward += info.reward; say(info.thanks); }
    }
}

bool CityEvents::offer(char* out, int n) const {
    if (m_here < 0 || m_phase[(size_t)m_here] != EventPhase::Running) return false;
    const EventPlan& p = m_today[(size_t)m_here];
    const EventInfo& info = cityEventInfo(p.kind);
    const EventPlayState& s = play(p.number);
    if (s.done) return false;
    int here_ = -1;
    float best = 1e9f;
    for (size_t i = 0; i < m_spots.size(); ++i) {
        const float d = lengthXZ(m_spots[i].pos - m_playerAt);
        if (m_spots[i].on && d < m_spots[i].radius && d < best) { best = d; here_ = (int)i; }
    }
    if (here_ < 0) {
        if (m_inTake) { std::snprintf(out, (size_t)n, "Walk to the far mark, and do not look at the camera"); return true; }
        return false;
    }
    const int share = (int)(100.0f * s.share(info));
    switch (info.play) {
    case EventPlay::Visit: std::snprintf(out, (size_t)n, "Hold F  %s  (%d of %d)", info.offer, s.got, info.count); return true;
    case EventPlay::Carry:
        if (!s.carrying && here_ != 0) return false;
        if (s.carrying && here_ == 0) return false;
        if (s.carrying) std::snprintf(out, (size_t)n, "F  put it down  (%d of %d)", s.got, info.count);
        else std::snprintf(out, (size_t)n, "F  %s", info.offer);
        return true;
    case EventPlay::Follow: case EventPlay::Aim: std::snprintf(out, (size_t)n, "Hold F  %s  (%d%%)", info.offer, share); return here_ == 0;
    case EventPlay::Timing: std::snprintf(out, (size_t)n, m_beat > .7f ? "F  %s  - now!" : "F  %s", info.offer); return here_ == 0;
    case EventPlay::Cue: std::snprintf(out, (size_t)n, "%s", here_ ? "Go back to the mark and wait for the word" : m_beat > .5f ? "Action! Walk to the far mark" : "You are on the mark. Wait for the word"); return true;
    }
    return false;
}

std::string CityEvents::save() const {
    std::string out = "events1 " + std::to_string(m_day);
    char b[96];
    for (const Kept& k : m_kept) {
        if (!k.s.got && k.s.held <= 0 && !k.s.done) continue;
        std::snprintf(b, sizeof b, " %d %d %u %.2f %d %d", k.number, k.s.got, k.s.mask, k.s.held, k.s.done ? 1 : 0, k.s.paid ? 1 : 0);
        out += b;
    }
    return out;
}
bool CityEvents::load(const std::string& text) {
    std::istringstream in(text);
    std::string word;
    int day = 0;
    if (!(in >> word >> day) || word != "events1" || day < 0) return false;
    std::vector<Kept> kept;
    for (Kept k; in >> k.number; kept.push_back(k)) {
        int d = 0, y = 0;
        if (!(in >> k.s.got >> k.s.mask >> k.s.held >> d >> y) || !(k.s.held >= 0 && k.s.held < 1000) || k.s.got < 0) return false;
        k.s.done = d != 0; k.s.paid = y != 0;
    }
    m_kept = std::move(kept);
    setDay(day);
    return true;
}

} // namespace pm
