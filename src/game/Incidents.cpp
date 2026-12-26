// The director of the small things: how long the street stays quiet, what comes next and
// where, and what the player is told, paid and shown. The incidents themselves are in
// Incidents<Theme>.cpp, their common ground in IncidentsStage.cpp.
//
// relief: all of those think on the plan, where the street is y = 0 (PlanLand.h). The player
// is put down on it in update(), and everything that is asked for from here is put back up.
#include "IncidentsStage.h"
#include "PlanLand.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace pm {
namespace { bool hourIn(float h, float a, float b) { return a <= b ? h >= a && h < b : h >= a || h < b; } }

const std::vector<IncidentInfo>& incidentKinds() {
    static const std::vector<IncidentInfo> all = [] {
        std::vector<IncidentInfo> v;
        for (auto add : { incidentsThieves, incidentsMarket, incidentsLost, incidentsFound, incidentsRoad, incidentsRides, incidentsCons, incidentsRescue, incidentsWorks,
                          incidentsBeasts, incidentsErrands, incidentsArts, incidentsShow, incidentsNeighbours, incidentsHearts, incidentsAfter }) add(v);
        return v;
    }();
    return all;
}
int incidentKind(const std::string& key) {
    const std::vector<IncidentInfo>& all = incidentKinds();
    for (size_t i = 0; i < all.size(); ++i) if (key == all[i].key) return (int)i;
    return -1;
}

Incidents::Incidents() = default;
Incidents::~Incidents() = default;
void Incidents::init(const NewYork& city, const RoadNet& roads, const StandTops& tops, const NyDetail* detail, const WalkNet& walk, uint32_t seed) {
    m_ground.init(city, roads, tops, detail, walk);
    m_rng = seed | 1u;
    stop();
}
float Incidents::rnd() { return nykit::rnd(m_rng); }
bool Incidents::over() const { return m_play && m_play->over(); }

// ---- when and what -----------------------------------------------------------------------------------
float Incidents::gap(const IncidentFeed& f, NyZone z) {
    // A minute or two after one there is room for the next; at night and in the yards there is less to meet.
    float s = 130.0f + 150.0f * rnd();
    if (hourIn(f.hour, 0.5f, 6.0f)) s *= 1.9f; else if (hourIn(f.hour, 11.0f, 14.0f) || hourIn(f.hour, 17.0f, 20.0f)) s *= .8f;
    const uint32_t b = incidentzone::bit(z);
    if (b & incidentzone::busy) s *= .85f; else if (b & incidentzone::yards) s *= 1.3f;
    return s * (1.0f + .35f * std::max(f.rain, f.snow));
}
float Incidents::weigh(int kind, const IncidentFeed& f, NyZone z) const {
    const IncidentInfo& k = incidentKinds()[(size_t)kind];
    if (k.weight <= 0 || !(k.zones & incidentzone::bit(z)) || !hourIn(f.hour, k.hour0, k.hour1)) return 0.0f;
    const bool wet = f.rain > .15f || f.snow > .3f;
    if ((k.sky == incidentsky::dry && wet) || (k.sky == incidentsky::wet && !wet) || (k.sky == incidentsky::hot && (wet || f.hour < 11.0f || f.hour > 19.0f))) return 0.0f;
    if (f.driving != k.wheels && (f.driving || k.wheels)) return 0.0f;
    if (k.crime && (f.police || f.stars > 0)) return 0.0f;
    // Nothing twice within the week, and what has not been seen at all comes first.
    const int since = m_book.day - m_book.last[(size_t)kind];
    if (since < 7) return 0.0f;
    return k.weight * std::min(1.0f, (float)since / 25.0f) / (1.0f + 2.0f * (float)m_book.times[(size_t)kind]);
}

bool Incidents::plan(const IncidentFeed& f) {
    const std::vector<IncidentInfo>& all = incidentKinds();
    if (m_wantKind < 0) {
        const NyZone z = m_ground.zone(f.player);
        std::vector<float> w(all.size());
        float sum = 0;
        for (size_t i = 0; i < all.size(); ++i) sum += w[i] = weigh((int)i, f, z);
        // At the wheel only what needs a car; and when all of that is done, whoever stands about on the way.
        if (sum <= 0) { m_book.quiet = 20.0f; return false; }
        float u = rnd() * sum;
        for (size_t i = 0; i < all.size(); ++i) { if (w[i] <= 0) continue; m_wantKind = (int)i; if ((u -= w[i]) <= 0) break; }
        m_wantTries = 0; m_haveAt = false; m_owes = false;
    }
    // One look a step: feeling out a street costs a little, and nobody waits for it.
    const IncidentInfo& k = all[(size_t)m_wantKind];
    const float least = f.driving ? 45.0f : 26.0f, most = f.driving ? 150.0f : 75.0f;
    if (++m_wantTries > 150) { m_wantKind = -1; m_book.quiet = std::max(m_book.quiet, 6.0f); return false; }
    if (!m_haveAt) {
        if (!m_ground.find(k.spot, f.player, least, most, m_rng, m_wantAt, k.shops)) return false;
        const Vec3 d = m_wantAt.at - f.eye;
        const bool inView = dot(normalizeSafe(Vec3(d.x, 0, d.z), Vec3(0, 0, 1)), normalizeSafe(Vec3(f.aim.x, 0, f.aim.z), Vec3(0, 0, 1))) > .45f;
        // Nobody may come out of nothing before his eyes.
        if (!(k.zones & incidentzone::bit(m_wantAt.zone)) || (inView && lengthXZ(d) < (f.driving ? 80.0f : 48.0f))) return false;
        m_haveAt = true;
        if (k.to1 > 0) return false;
    }
    if (k.to1 > 0) {
        if (!m_ground.find(k.to, m_wantAt.at, k.to0, k.to1, m_rng, m_wantTo)) return false;
        std::vector<Vec3> way;
        if (!m_ground.path(m_wantAt.at, m_wantTo.at, way)) { m_haveAt = false; return false; }
    }
    return true;
}

// What was left open some days ago. A word comes by itself; people have to be met.
bool Incidents::debts(const IncidentFeed& f) {
    m_book.debts.erase(std::remove_if(m_book.debts.begin(), m_book.debts.end(), [&](const IncidentDebt& d) { return m_book.day > d.until; }), m_book.debts.end());
    if ((m_wordIn -= kStep) <= 0) {
        m_wordIn = 45.0f;
        if (hourIn(f.hour, 9.0f, 21.0f) && !m_play) for (size_t i = 0; i < m_book.debts.size(); ++i) {
            const IncidentDebt d = m_book.debts[i];
            const IncidentEnding& e = m_book.of(d);
            if (e.after != IncidentAfter::Word || m_book.day < d.due) continue;
            say(std::string(e.who) + ": " + e.text);
            m_cash += e.worth;
            m_book.debts.erase(m_book.debts.begin() + (long long)i);
            break;
        }
    }
    if (m_book.quiet > 0 || m_wantKind >= 0 || f.driving || !hourIn(f.hour, 8.0f, 23.0f)) return false;
    for (const IncidentDebt& d : m_book.debts) {
        const IncidentAfter a = m_book.of(d).after;
        if (m_book.day < d.due || (a != IncidentAfter::Thanks && a != IncidentAfter::Rival) || (a == IncidentAfter::Rival && f.police)) continue;
        m_wantKind = incidentKind(a == IncidentAfter::Thanks ? "thanks" : "rival");
        m_wantTries = 0; m_haveAt = false; m_owes = true; m_wantDebt = d;
        return true;
    }
    return false;
}

bool Incidents::begin(int kind, const Vec3& around, float least, float most, const IncidentDebt* owed) {
    if (kind < 0 || kind >= (int)incidentKinds().size()) return false;
    stop();
    const IncidentInfo& k = incidentKinds()[(size_t)kind];
    m_feed.player = landDown(around);
    for (int go = 0; go < 4000; ++go) {
        if (!m_ground.find(k.spot, around, least, most, m_rng, m_wantAt, k.shops)) continue;
        if (k.to1 > 0) {
            bool found = false;
            for (int t = 0; t < 60 && !found; ++t) found = m_ground.find(k.to, m_wantAt.at, k.to0, k.to1, m_rng, m_wantTo);
            std::vector<Vec3> way;
            if (!found || !m_ground.path(m_wantAt.at, m_wantTo.at, way)) continue;
        }
        m_kind = kind; m_settled = false;
        m_play = k.make();
        m_play->begin(m_ground, k, m_wantAt, m_wantTo, m_feed, m_rng, owed);
        return true;
    }
    return false;
}
void Incidents::stop() {
    m_play.reset();
    m_kind = m_wantKind = -1;
    m_haveAt = m_owes = m_settled = false;
    m_scene.clear(); m_things.clear(); m_animals.clear(); m_inRoad.clear(); m_lines.clear(); m_choices.clear(); m_goal.clear();
}

// ---- one step -------------------------------------------------------------------------------------------
void Incidents::settleUp(const IncidentFeed& f) {
    m_settled = true;
    m_lastEnding = m_play->ending();
    const IncidentInfo& k = m_play->info();
    const int e = k.ending(m_lastEnding);
    if (e < 0) return;
    const IncidentEnding& end = k.endings[(size_t)e];
    m_book.quiet = gap(f, m_play->place().zone);
    // What he has never been near he has not walked away from: it may still happen to him.
    if (!m_play->seen() && !m_play->engaged()) return;
    m_cash += end.pay;
    if (m_owes) {
        for (size_t i = 0; i < m_book.debts.size(); ++i)
            if (m_book.debts[i].kind == m_wantDebt.kind && m_book.debts[i].due == m_wantDebt.due) { m_book.debts.erase(m_book.debts.begin() + (long long)i); break; }
        m_owes = false;
    }
    m_book.add(m_kind, e, m_play->place().at, m_rng);
    if (m_play->engaged()) say(m_play->filled(end.note));
    if (end.after == IncidentAfter::Discount) say(std::string(end.who) + ": " + end.text);
}

void Incidents::think(const IncidentFeed& f) {
    if (m_ground.ready()) m_ground.warm(f.player);
    if (m_play) {
        m_play->step(f, kStep);
        m_cash += m_play->cash; m_stars += m_play->stars;
        m_play->cash = m_play->stars = 0;
        for (const IncidentCall& c : m_play->calls) m_calls.push_back(c);
        m_play->calls.clear();
        for (const std::string& s : m_play->notices) say(s);
        m_play->notices.clear();
        if (m_play->over() && !m_settled) settleUp(f);
        if (m_play->over() && m_play->empty()) { m_play.reset(); m_kind = -1; }
        return;
    }
    const bool calm = !f.busy && !f.danger && f.stars == 0 && !(f.driving && lengthXZ(f.velocity) > 16.0f);
    if (!calm) { m_wantKind = -1; m_owes = false; m_book.quiet = std::max(m_book.quiet, 12.0f); return; }
    if (m_book.quiet > 0) m_book.quiet -= kStep;
    debts(f);
    if (m_book.quiet > 0 || !m_ground.ready()) return;
    if (!plan(f)) return;
    m_kind = m_wantKind; m_wantKind = -1; m_settled = false; m_haveAt = false;
    m_play = incidentKinds()[(size_t)m_kind].make();
    m_play->begin(m_ground, incidentKinds()[(size_t)m_kind], m_wantAt, m_wantTo, f, (uint32_t)(rnd() * 4e9f), m_owes ? &m_wantDebt : nullptr);
}

void Incidents::update(const IncidentFeed& f, float dt) {
    const bool pressed = m_feed.press || f.press;
    const int chosen = f.choice >= 0 ? f.choice : m_feed.choice;
    m_feed = f; m_feed.press = pressed; m_feed.choice = chosen;
    m_feed.player = landDown(f.player); m_feed.eye = landDown(f.eye);
    if (f.day >= 0) m_book.day = f.day;
    else if (m_hourWas >= 0 && f.hour < m_hourWas - 12.0f) ++m_book.day;
    m_hourWas = f.hour;
    if (f.away) { m_feed.press = false; m_feed.choice = -1; return; }
    m_left += std::min(dt, .25f);
    while (m_left >= kStep) {
        m_left -= kStep;
        think(m_feed);
        m_feed.press = false; m_feed.choice = -1;             // a key counts in one step only
    }
    show(m_feed);
}

// ---- what is seen ------------------------------------------------------------------------------------------
void Incidents::show(const IncidentFeed& f) {
    m_scene.clear(); m_things.clear(); m_animals.clear(); m_inRoad.clear(); m_lines.clear(); m_choices.clear(); m_goal.clear();
    if (!m_play) return;
    m_play->show(m_scene, m_things, m_animals, m_left / kStep, f);
    m_play->roadUsers(m_inRoad);
    m_play->lines(m_lines);
    m_choices = m_play->choices();
    m_goal = m_play->goal();
    landUp(m_scene);
    for (IncidentRoadUser& r : m_inRoad) r.pos = landUp(r.pos);
    for (IncidentLine& l : m_lines) l.pos = landUp(l.pos);
}
void Incidents::addTo(EventScene& all) const {
    auto join = [](auto& to, const auto& from) { to.insert(to.end(), from.begin(), from.end()); };
    join(all.people, m_scene.people); join(all.things, m_scene.things); join(all.wagons, m_scene.wagons); join(all.puffs, m_scene.puffs);
    join(all.lights, m_scene.lights); join(all.noise, m_scene.noise); join(all.solids, m_scene.solids);
}
bool Incidents::offer(char* out, int n) const {
    if (!m_play || m_play->prompt().empty()) return false;
    std::snprintf(out, (size_t)n, "%s", m_play->prompt().c_str());
    return true;
}
float Incidents::timeLeft() const { return m_play && !m_play->over() ? m_play->timeLeft() : -1.0f; }
float Incidents::share() const { return m_play ? m_play->share() : 0.0f; }
int   Incidents::passengers() const { return m_play ? m_play->riders() : 0; }
const std::vector<IncidentTask>& Incidents::tasks() const { 
    static const std::vector<IncidentTask> none;
    if (!m_play) return none;
    if (!Land::floor) return m_play->tasks();
    m_tasks = m_play->tasks();
    for (IncidentTask& t : m_tasks) t.at = landUp(t.at);
    return m_tasks;
}
bool Incidents::notice(char* out, int n) {
    if (m_notices.empty()) return false;
    std::snprintf(out, (size_t)n, "%s", m_notices.front().c_str());
    m_notices.erase(m_notices.begin());
    return true;
}
bool Incidents::takeCall(IncidentCall& out) {
    if (m_calls.empty()) return false;
    out = m_calls.front(); out.at = landUp(out.at);
    m_calls.erase(m_calls.begin());
    return true;
}
void Incidents::marks(std::vector<IncidentMark>& out) const {
    out.clear();
    if (!m_play || m_play->over()) return;
    Vec3 at;
    if (m_play->marked(at)) out.push_back({ landUp(at), m_play->goal(), true });
    else if (m_play->seen()) out.push_back({ landUp(m_play->cast().empty() ? m_play->place().at : m_play->cast()[0].pos), m_play->info().title, false });
}
std::vector<IncidentEntry> Incidents::notebook() const {
    std::vector<IncidentEntry> out;
    for (size_t i = m_book.notes.size(); i-- > 0;) {
        const IncidentNote& n = m_book.notes[i];
        const IncidentInfo& k = incidentKinds()[(size_t)n.kind];
        std::string text = k.endings[(size_t)n.ending].note;
        const size_t at = text.find("{street}");
        if (at != std::string::npos) text.replace(at, 8, m_ground.ready() ? m_ground.where(Vec3(n.x, 0, n.z)) : std::string("the street"));
        out.push_back({ k.title, text, n.day });
    }
    return out;
}
bool Incidents::load(const std::string& text) {
    if (!m_book.load(text)) return false;
    stop();
    return true;
}

} // namespace pm
