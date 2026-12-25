// Tales.cpp - the tales one after another and side by side: who waits where, talking,
// asking, quarrelling, failing, trying again, and what is left behind afterwards.
// What there is to do in a step is in TalesSteps.cpp and in Story's own files.
#include "Tales.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <sstream>

namespace pm {
namespace {
constexpr float kLetters = 55.0f;                // a second, as a line is written out
constexpr float kReach = 2.8f;
constexpr float kShown = 120.0f;                 // people of the tales are put in the street this near
constexpr float kEarshot = 12.0f;
constexpr float kTemper = 0.55f, kCalmBy = 0.18f, kHarm = 0.24f, kSettled = 0.45f;       // a quarrel: where it begins, what words do, and when it is over
constexpr const char* kStepOnFoot = "You are in no state to go on";

bool in(const std::vector<std::string>& v, const std::string& s) { return std::find(v.begin(), v.end(), s) != v.end(); }
std::string hourText(float h) {
    char b[16];
    const int m = (int)std::lround(std::fmod(h + 24.0f, 24.0f) * 60.0f) % 1440;
    std::snprintf(b, sizeof b, "%02d:%02d", m / 60, m % 60);
    return b;
}
const std::vector<Tale>& all() { return TaleScript::get().tales; }
}

float taleReading(const std::string& s) { return 1.3f + 0.058f * (float)s.size(); }

void Tales::build(const StoryWorld& story, const NewYork& city, const NyDetail& parts) {
    world.build(story, city, parts);
    // The first person has the place to themselves; whoever else may be there, and the
    // things that were left behind, stand beside, an arm's length from one another.
    std::map<std::string, std::vector<Vec3>> taken;
    m_traceAt.clear();
    for (int people : { 1, 0 }) {
        size_t n = 0;
        for (const Tale& t : all())
            for (const TaleTrace& r : t.traces) {
                if (m_traceAt.size() <= n) m_traceAt.push_back(Vec3());
                Vec3& at = m_traceAt[n++];
                if ((r.who > 0 ? 1 : 0) != people) continue;
                std::vector<Vec3>& here = taken[r.place];
                at = world.place(r.place).person;
                float best = here.empty() && people ? 1e9f : 0.0f;
                for (int k = 0; k < 12 && best < 0.7f; ++k) {
                    const Vec3 q = world.beside(r.place, k);
                    float room = lengthXZ(q - world.place(r.place).person);
                    for (const Vec3& o : here) room = std::min(room, lengthXZ(q - o));
                    if (room > best) { best = room; at = q; }
                }
                here.push_back(at);
            }
    }
}

int Tales::next(int t) const {
    const Tale& a = all()[(size_t)t];
    if (m_book.over(a)) return -1;
    for (int i = 0; i < (int)a.missions.size(); ++i)
        if (!m_book.finished(a, i) && m_book.holds(a.key, a.missions[(size_t)i].need)) return i;
    return -1;
}
int Tales::nextStep(int from) const {
    for (int i = from; i < (int)m_mission->steps.size(); ++i) if (m_book.holds(m_tale->key, m_mission->steps[(size_t)i].need)) return i;
    return -1;
}
// Story follows men only and says "him"; whom one follows here may be anybody.
static std::string anybody(const std::string& s) {
    static const char* const t[][2] = {
        { "You are losing him", "You are losing them" }, { "He is looking round: stand still", "Looking round: stand still" }, { "He is slowing down", "They are slowing down" },
        { "He is getting away", "They are getting away" }, { "Stay close behind him until he gives up", "Stay close behind until they give up" },
        { "He is running out of breath", "They are running out of breath" }, { "After him", "Keep after them" }, { "You lost sight of him", "You lost sight of them" }, { "He got away", "They got away" } };
    for (const auto& p : t) if (s == p[0]) return p[1];
    return s;
}
// Somebody at a window, five floors up, is heard in the street and not seen in it.
static std::string actAt(const TalePerson& a, const StoryPlace& p) { return a.act != "window" || p.key.rfind("c.44", 0) == 0 ? a.act : "stand"; }

void Tales::put(const Tale& t, int who, const StoryPlace& p, const Vec3* at) {
    const TalePerson& a = t.people[(size_t)who];
    TaleProp q;
    q.who = who; q.pos = at ? *at : p.person; q.yaw = at ? std::atan2(p.stand.x - at->x, p.stand.z - at->z) : p.yaw; q.look = a.look; q.act = actAt(a, p);
    m.props.push_back(q);
}

// ==================================== one frame ====================================
void Tales::update(const TaleFeed& feed) {
    TaleFeed f = feed;
    f.dt = std::isfinite(f.dt) ? clampf(f.dt, 0.0f, 0.25f) : 0.0f;
    if (!std::isfinite(lengthSq(f.pos)) || !std::isfinite(f.speed) || !std::isfinite(f.look) || !std::isfinite(f.hour)) f.away = true;
    if (!world.ready() || f.away) { m.s.note.clear(); m.s.prompt.clear(); return; }
    m_feed = f;
    m_giveUpSure = std::max(m_giveUpSure - f.dt, 0.0f);
    // Written afresh; only where things have got to is carried over.
    const StoryPhase phase = m.s.phase;
    const std::string why = m.whyText;
    m = TaleState();
    m.s.phase = phase;
    m.whyText = why;
    if (!m_mission) { m.s.phase = StoryPhase::Idle; idle(f); return; }
    m.tale = m_t;
    m.mission = m_i;
    m.s.mission = m_i;
    m.s.title = m_mission->title;
    for (int i = 0; i < (int)m_mission->steps.size(); ++i)
        if (m_book.holds(m_tale->key, m_mission->steps[(size_t)i].need)) { ++m.s.steps; m.s.step += i < m_at; }
    if (phase == StoryPhase::Failed) {
        m.s.objective = m.whyText;
        m.s.detail = m_mission->steps[(size_t)m_at].goal;
        if (f.health <= 0.0f || f.arrested) return;
        m.s.prompt = "try again";
        if (f.use) retry(); else if (f.giveUp) putAside();
        return;
    }
    if (f.health <= 0.0f) { failNow(kStepOnFoot); return; }
    if (f.arrested) { failNow("Arrested"); return; }
    if (f.giveUp) {
        if (m_giveUpSure > 0.0f) { putAside(); return; }
        m_giveUpSure = 4.0f;
        m.s.note = "Once more to put it aside";
    }
    switch (phase) {
    case StoryPhase::Saying: saying(f); break;
    case StoryPhase::Asking: asking(f); break;
    default: doing(f);
    }
}

// Nothing in hand: who waits where, and what earlier tales have left.
void Tales::idle(const TaleFeed& f) {
    mail();
    if (m_tracked >= 0 && next(m_tracked) < 0) m_tracked = -1;
    int start = -1;
    float closest = 1e9f;
    for (int t = 0; t < (int)all().size(); ++t) {
        const int i = next(t);
        if (i < 0) continue;
        const Tale& a = all()[(size_t)t];
        const TaleMission& s = a.missions[(size_t)i];
        const StoryPlace& p = world.place(s.place);
        const bool here = f.clockRate <= 0.0f || jobHourIn(f.hour, s.hour0, s.hour1);
        if (t == m_tracked) {
            m.tale = t;
            m.s.title = a.title;
            m.s.objective = "See " + a.people[(size_t)s.giver].name;
            m.s.detail = p.name;
            m.s.hasTarget = true;
            m.s.target = p.stand;
            m.s.targetRadius = kReach;
            if (!here) m.s.detail += ", from " + hourText(s.hour0) + " to " + hourText(s.hour1);
        }
        const float off = lengthXZ(f.pos - p.stand);
        if (here && off < kShown) {
            put(a, s.giver, p);
            TaleProp mark;
            mark.thing = TaleThing::Marker;
            mark.pos = p.person + Vec3(0, 2.15f, 0);
            m.props.push_back(mark);
        }
        const float at = std::min(off, lengthXZ(f.pos - p.person));
        if (f.travel != Travel::Foot || at > kReach || at > closest || std::fabs(f.pos.y - p.stand.y) > 1.6f) continue;
        closest = at;
        start = here ? t : -1;
        m.s.prompt = here ? "talk to " + a.people[(size_t)s.giver].name : "wait until " + hourText(s.hour0);
        if (!here && f.use) m_hourAsked = std::fmod(s.hour0 + 0.02f, 24.0f);
    }
    if (start >= 0 && f.use) { begin(start, next(start)); return; }
    traces(f);
}

void Tales::traces(const TaleFeed& f) {
    int n = -1, close = -1;
    float closest = 2.4f;
    std::string ask;
    for (const Tale& t : all())
        for (const TaleTrace& r : t.traces) {
            ++n;
            // Its own spot is within a few steps of the place, and no name has to be looked up for it.
            if (lengthXZ(f.pos - m_traceAt[(size_t)n]) > kShown + 12.0f) { if (n == m_reading) m_reading = -1; continue; }
            const StoryPlace& p = world.place(r.place);
            const float off = std::min(lengthXZ(f.pos - p.stand), lengthXZ(f.pos - p.person));
            if (off > kShown || !m_book.holds(t.key, r.need) || !jobHourIn(f.hour, r.hour0, r.hour1)) { if (n == m_reading) m_reading = -1; continue; }
            // Nobody is in two places: whoever waits with an errand has no time for small talk.
            if (r.who > 0) {
                bool there = false;
                for (const TaleProp& q : m.props) there = there || (q.who > 0 && lengthXZ(q.pos - m_traceAt[(size_t)n]) < 0.6f) || (q.who == r.who && q.look == t.people[(size_t)r.who].look);
                if (there) { if (n == m_reading) m_reading = -1; continue; }
                put(t, r.who, p, &m_traceAt[(size_t)n]);
            } else { TaleProp q; q.thing = r.thing; q.pos = m_traceAt[(size_t)n]; q.yaw = p.yaw; m.props.push_back(q); }
            const float to = lengthXZ(f.pos - m_traceAt[(size_t)n]);
            const bool near_ = f.travel == Travel::Foot && to < closest && std::fabs(f.pos.y - p.stand.y) < 1.6f;
            if (n == m_reading) {
                if (off > 9.0f) { m_reading = -1; continue; }
                while (m_readLine < r.says.size() && !m_book.holds(t.key, r.says[m_readLine].need)) ++m_readLine;
                if (m_readLine >= r.says.size()) { m_reading = -1; continue; }
                const TaleLine& l = r.says[m_readLine];
                const std::string& say = l.text;
                m_readTime += f.dt;
                m.who = l.who;
                m.colour = r.who > 0 ? t.people[(size_t)l.who].colour : Vec3(0.78f, 0.76f, 0.70f);
                m.s.speaker = r.who > 0 ? t.people[(size_t)l.who].name : "It says";
                m.s.line = say;
                m.s.over = true;
                m.s.shown = std::min((int)(m_readTime * kLetters), (int)say.size());
                if (m_readTime > taleReading(say) / std::max(f.reading, 0.5f)) { m_readTime = 0.0f; if (++m_readLine >= r.says.size()) m_reading = -1; }
            } else if (near_) {
                close = n;
                closest = to;
                ask = r.who > 0 ? "a word with " + t.people[(size_t)r.who].name : "read it";
            }
        }
    // The nearest of them, when nobody with an errand is as near.
    if (close < 0 || m_reading >= 0 || !m.s.prompt.empty()) return;
    m.s.prompt = ask;
    if (f.use) { m_reading = close; m_readLine = 0; m_readTime = 0.0f; }
}

void Tales::mail() {
    if ((m_mailIn -= std::max(m_feed.dt, 0.0f)) > 0.0f) return;            // a letter can wait half a second
    m_mailIn = 0.5f;
    for (const Tale& t : all())
        for (const TaleMessage& g : t.messages)
            if (m_book.holds(t.key, g.need) && !in(m_book.messages, g.key)) m_book.messages.push_back(g.key);
}
const TaleMessage* Tales::takeMessage(const Tale** from) {
    m_told = std::min(m_told, m_book.messages.size());
    if (m_told >= m_book.messages.size()) return nullptr;
    const std::string& key = m_book.messages[m_told++];
    for (const Tale& t : all()) for (const TaleMessage& g : t.messages) if (g.key == key) { if (from) *from = &t; return &g; }
    return nullptr;
}

// ================================= beginning and ending ================================
bool Tales::begin(int t, int i) {
    if (m_mission || !world.ready() || t < 0 || t >= (int)all().size()) return false;
    const Tale& a = all()[(size_t)t];
    if (i < 0 || i >= (int)a.missions.size() || m_book.finished(a, i) || !m_book.holds(a.key, a.missions[(size_t)i].need)) return false;
    bool fresh = true;
    for (int k = 0; k < (int)a.missions.size(); ++k) fresh = fresh && !m_book.finished(a, k);
    if (fresh) m_card = { a.title, a.blurb, false };
    m_before = m_book;
    m_tale = &a;
    m_mission = &a.missions[(size_t)i];
    m_t = t;
    m_i = i;
    m_reading = -1;
    m_book.mission = a.key + "." + m_mission->key;
    const int first = nextStep(0);
    enter(first, m_feed);
    // Whoever gives the errand has just been spoken to.
    const TaleStep& s = m_mission->steps[(size_t)first];
    if (s.act == TaleAct::Talk && s.who == m_mission->giver && s.place == m_mission->place) stepDone(m_feed);
    return true;
}
bool Tales::begin(int number) {
    if (m_mission) return false;
    for (int t = 0; t < (int)all().size(); ++t) {
        const Tale& a = all()[(size_t)t];
        if (number > (int)a.missions.size()) { number -= (int)a.missions.size(); continue; }
        if (number < 1) return false;
        for (int i = 0; i < number - 1; ++i) if (!m_book.finished(a, i)) m_book.done.push_back(a.key + "." + a.missions[(size_t)i].key);
        m_book.mend();                           // with the first answer to whatever was asked
        return begin(t, number - 1);
    }
    return false;
}

void Tales::shim(const TaleStep& s) {
    auto as = [&](int who) { return who == 0 ? StoryWho::You : who == s.who || s.who == 0 ? StoryWho::Guest : StoryWho::Guest2; };
    const int one = s.who, two = s.with;
    m_like = StoryStep();
    m_like.act = (StoryAct)(int)s.act;
    m_like.place = s.place.c_str();
    m_like.goal = s.goal;
    m_like.who = as(s.who);
    m_like.from = s.from.empty() ? nullptr : s.from.c_str();
    m_like.thing = s.thing.c_str();
    m_like.wheels = s.wheels;
    m_like.ride = s.ride;
    m_like.slack = s.slack;
    m_like.hour0 = s.hour0;
    m_like.hour1 = s.hour1;
    m_like.size = s.size;
    m_like.shop = s.shop;
    m_like.item = s.item;
    if (s.act == TaleAct::Listen) for (const TaleLine& l : s.onWay) m_like.onWay.push_back({ as(l.who), l.text.c_str() });
    m_as = StoryMission();
    m_as.guest = m_tale->people[(size_t)one].name.c_str();
    m_as.guest2 = m_tale->people[(size_t)two].name.c_str();
    m_as.guestLook = m_tale->people[(size_t)one].look;
}

void Tales::enter(int step, const TaleFeed& f) {
    if (step < 0) { finish(); return; }
    const TaleStep& s = m_mission->steps[(size_t)step];
    m_at = step;
    m_book.step = step;
    if (s.purse) {
        const std::string key = m_book.mission + ":" + std::to_string(step);
        if (!in(m_book.paid, key)) { m_due += s.purse; m_book.paid.push_back(key); m_before.paid.push_back(key); }
    }
    m_do.reset();
    m_own = TaleDo::make(s);
    const uint32_t seed = (uint32_t)(m_t * 977 + m_i * 131 + step + 7);
    if (m_own) m_own->start(world, *m_tale, s, seed, f);
    else if (s.act != TaleAct::Calm) {
        shim(s);
        m_do = StoryDo::make(m_like);
        m_do->start(world.all(), m_like, m_as, seed, f);
    }
    if (s.act == TaleAct::Calm) m_second = world.beside(s.place, 0);
    m_round = -1;
    m_resume = false;
    m_wayLine = 0;
    m_wayTime = 0.0f;
    m_wayGap = 1.6f;
    m.s.phase = StoryPhase::Doing;
    m.whyText.clear();
}

void Tales::finish() {
    const TaleMission& s = *m_mission;
    m_book.done.push_back(m_book.mission);
    m_book.mission.clear();
    m_book.step = 0;
    m_book.earned += s.reward;
    m_book.mend();
    m_due += s.reward;
    m_endedPay = s.reward;
    m_endedTitle = s.title;
    m_ended = true;
    if (const int e = m_book.ending(*m_tale); e >= 0) m_card = { m_tale->endings[(size_t)e].title, m_tale->endings[(size_t)e].text, true };
    m_tracked = m_book.over(*m_tale) ? -1 : m_t;
    m_mission = nullptr;
    m_tale = nullptr;
    m_t = m_i = -1;
    m_do.reset();
    m_own.reset();
    m = TaleState();
}

void Tales::failNow(const std::string& why) {
    const std::string title = m.s.title;
    const int step = m.s.step, steps = m.s.steps;
    m = TaleState();
    m.tale = m_t;
    m.mission = m_i;
    m.s.phase = StoryPhase::Failed;
    m.s.title = title;
    m.s.step = step;
    m.s.steps = steps;
    m.whyText = m.s.objective = anybody(why);
    m.s.detail = m_mission->steps[(size_t)m_at].goal;
    m_do.reset();
    m_own.reset();
}
void Tales::retry() { if (m_mission && m.s.phase == StoryPhase::Failed) enter(m_at, m_feed); }
void Tales::putAside() {
    if (!m_mission) return;
    m_book = m_before;
    m_tracked = m_t;
    m_mission = nullptr;
    m_tale = nullptr;
    m_t = m_i = -1;
    m_do.reset();
    m_own.reset();
    m = TaleState();
}

// ===================================== doing =======================================
// Whom and what one of Story's steps has put there, in the tale's own terms.
void Tales::people(const std::vector<StoryProp>& from) {
    const TaleStep& s = m_mission->steps[(size_t)m_at];
    for (size_t i = 0; i < from.size(); ++i) {
        const StoryProp& p = from[i];
        TaleProp q;
        q.pos = p.pos;
        q.yaw = p.yaw;
        q.look = p.id;
        if (p.thing == StoryThing::Car) q.car = true;
        else if (p.thing == StoryThing::Person) {
            if (i == 0 && s.who > 0) q.who = s.who;
            else if (i == 1 && s.act == TaleAct::Listen) q.who = s.with;
            if (q.who > 0) {
                q.look = m_tale->people[(size_t)q.who].look;
                q.act = s.act == TaleAct::Listen ? "talk" : actAt(m_tale->people[(size_t)q.who], world.place(s.place));
            }
        } else q.thing = s.shape;
        m.props.push_back(q);
    }
}

void Tales::doing(const TaleFeed& f) {
    const TaleStep& s = m_mission->steps[(size_t)m_at];
    if (!m_do && !m_own && s.act != TaleAct::Calm) { enter(m_at, f); if (!m_mission) return; }        // just loaded
    if (s.act == TaleAct::Calm) { quarrel(f); return; }
    if (m_own) {
        m_own->frame(f, m);
        if (!m_own->failed().empty()) { failNow(m_own->failed()); return; }
        if (const int stop = m_own->takeStop(); stop >= 0) {
            m_bound = false;
            say(s.stops[(size_t)stop].lines, false, true);
            return;
        }
        if (m_own->done()) { stepDone(f); return; }
    } else {
        m_do->frame(f, m.s);
        m.s.detail = anybody(m.s.detail);
        people(m.s.props);
        m.s.props.clear();
        if (m_do->failed() != StoryFail::None) { failNow(storyFailText(m_do->failed())); return; }
        if (s.act == TaleAct::Wait && !m.s.prompt.empty() && f.use) m_hourAsked = std::fmod(s.hour0 + 0.02f, 24.0f);
        if (m_do->done()) { stepDone(f); return; }
    }
    onTheWay(f);
}

void Tales::stepDone(const TaleFeed& f) {
    const TaleStep& s = m_mission->steps[(size_t)m_at];
    m_do.reset();
    m_own.reset();
    m.s.prompt.clear();
    m.props.clear();
    m.hand = TaleHandView();
    m.ringing.clear();
    if (!s.paper.empty()) m_paper = m_tale->paper(s.paper);
    m_bound = s.act == TaleAct::Talk || s.act == TaleAct::Protect || s.act == TaleAct::Calm;
    m_spot = world.place(s.place).person;
    m_round = -1;
    // Quicker than those who were still talking: they finish what they had to say.
    TaleLines rest;
    if (s.act != TaleAct::Listen && s.act != TaleAct::Watch && s.act != TaleAct::Follow && s.act != TaleAct::Chase && s.act != TaleAct::Hide) {
        size_t i = m_wayLine;
        if (i < s.onWay.size() && m_wayTime > 0.6f * taleReading(s.onWay[i].text)) ++i;
        for (; i < s.onWay.size() && rest.size() < 3; ++i) if (m_book.holds(m_tale->key, s.onWay[i].need)) rest.push_back(s.onWay[i]);
    }
    rest.insert(rest.end(), s.lines.begin(), s.lines.end());
    if (!rest.empty() || !s.options.empty()) say(rest, !s.options.empty(), false);
    else enter(nextStep(m_at + 1), f);
}

// Two of them, face to face, and somebody who steps in between.
void Tales::quarrel(const TaleFeed& f) {
    const TaleStep& s = m_mission->steps[(size_t)m_at];
    const StoryPlace& p = world.place(s.place);
    m.s.objective = s.goal;
    m.s.detail = p.name;
    m.s.hasTarget = true;
    m.s.target = p.stand;
    m.s.targetRadius = kReach;
    m.temper = kTemper;
    put(*m_tale, s.who, p);
    if (s.with > 0) { put(*m_tale, s.with, p); m.props.back().pos = m_second; }
    if (f.travel != Travel::Foot || std::min(lengthXZ(f.pos - p.stand), lengthXZ(f.pos - p.person)) > kReach || std::fabs(f.pos.y - p.stand.y) > 1.6f) { onTheWay(f); return; }
    m.s.prompt = "step in between them";
    if (!f.use) return;
    m_temper = kTemper;
    m_round = 0;
    m_bound = true;
    m_spot = p.person;
    say({ { s.rounds[0].who, s.rounds[0].text, "" } }, true, false);
}

// Words over the play: the handset, somebody in the next seat, what is overheard.
void Tales::onTheWay(const TaleFeed& f) {
    const TaleStep& s = m_mission->steps[(size_t)m_at];
    if (s.onWay.empty()) return;
    const int heard = m_own ? m_own->heard() : m_do ? m_do->heard() : -1;
    const bool told = s.act == TaleAct::Listen || s.act == TaleAct::Watch;
    if (told) {
        if (heard < 0) return;
        if ((size_t)heard != m_wayLine || m_wayTime <= 0.0f) { m_wayTime = (size_t)heard != m_wayLine ? 0.0f : m_wayTime; m_wayLine = (size_t)heard; }
        if (m_wayTime > taleReading(s.onWay[std::min(m_wayLine, s.onWay.size() - 1)].text) + 1.0f) return;
    } else {
        if (heard == -2) return;
        if (m_wayGap > 0.0f) { m_wayGap -= f.dt; return; }
        while (m_wayLine < s.onWay.size() && !m_book.holds(m_tale->key, s.onWay[m_wayLine].need)) ++m_wayLine;
        if (m_wayLine >= s.onWay.size()) return;
    }
    const TaleLine& l = s.onWay[std::min(m_wayLine, s.onWay.size() - 1)];
    m_wayTime += f.dt;
    m.who = l.who;
    m.colour = m_tale->people[(size_t)l.who].colour;
    m.s.speaker = m_tale->people[(size_t)l.who].name;
    m.s.line = l.text;
    m.s.over = true;
    m.s.shown = std::min((int)(m_wayTime * kLetters), (int)l.text.size());
    if (!told && m_wayTime > taleReading(l.text) / std::max(f.reading, 0.5f)) { ++m_wayLine; m_wayTime = 0.0f; m_wayGap = 0.7f; }
}

// ===================================== talking =====================================
void Tales::say(const TaleLines& lines, bool ask, bool resume) {
    m_lines.clear();
    for (const TaleLine& l : lines) if (m_book.holds(m_tale->key, l.need)) m_lines.push_back(l);
    m_line = 0;
    m_spoken = 0.0f;
    m_askAfter = ask;
    m_resume = resume;
    m.s.phase = StoryPhase::Saying;
    if (m_lines.empty()) after(m_feed);
}

// Everything has been said: what comes now.
void Tales::after(const TaleFeed& f) {
    const TaleStep& s = m_mission->steps[(size_t)m_at];
    if (m_askAfter) {
        m.s.phase = StoryPhase::Asking;
        if (m_round >= 0) {
            m_order.clear();
            const int n = (int)s.rounds[(size_t)m_round].options.size();
            for (int i = 0; i < n; ++i) m_order.push_back((i + m_round * 2 + m_i) % n);
        }
        return;
    }
    if (m_resume) { m_resume = false; m.s.phase = StoryPhase::Doing; return; }
    if (m_round < 0) { enter(nextStep(m_at + 1), f); return; }
    if (m_temper >= 1.0f) { failNow("It ended in shouting, and then in a slammed door"); return; }
    if (++m_round < (int)s.rounds.size()) { say({ { s.rounds[(size_t)m_round].who, s.rounds[(size_t)m_round].text, "" } }, true, false); return; }
    if (m_temper > kSettled) failNow("They ran out of words before they ran out of anger");
    else stepDone(f);
}

void Tales::saying(const TaleFeed& f) {
    const TaleStep& s = m_mission->steps[(size_t)m_at];
    if (m_line >= m_lines.size()) { after(f); return; }
    m.s.objective = s.goal;
    if (m_round >= 0) m.temper = m_temper;
    if (m_bound) {
        const StoryPlace& p = world.place(s.place);
        if (s.who > 0) put(*m_tale, s.who, p);
        if (s.act == TaleAct::Calm && s.with > 0) { put(*m_tale, s.with, p); m.props.back().pos = m_second; }
        if (lengthXZ(f.pos - m_spot) > kEarshot || std::fabs(f.pos.y - m_spot.y) > 4.0f) {
            m_spoken = 0.0f;                     // the line is said again from its beginning
            m.s.detail = m_tale->people[(size_t)s.who].name + " has not finished";
            m.s.hasTarget = true;
            m.s.target = p.stand;
            m.s.targetRadius = kReach;
            return;
        }
    }
    const TaleLine& l = m_lines[m_line];
    m.who = l.who;
    m.colour = m_tale->people[(size_t)l.who].colour;
    m.s.speaker = m_tale->people[(size_t)l.who].name;
    m.s.line = l.text;
    m_spoken += f.dt;
    const int size = (int)l.text.size();
    const bool out = m_spoken * kLetters >= (float)size;
    m.s.shown = out ? size : (int)(m_spoken * kLetters);
    if (f.skip) { m_line = m_lines.size(); return; }
    if (f.next && !out) { m_spoken = (float)size / kLetters; return; }
    if (!(f.next || (f.reading > 0.0f && m_spoken > taleReading(l.text) / f.reading))) return;
    ++m_line;
    m_spoken = 0.0f;
}

void Tales::asking(const TaleFeed& f) {
    const TaleStep& s = m_mission->steps[(size_t)m_at];
    const bool row = m_round >= 0;
    const std::vector<TaleOption>& options = row ? s.rounds[(size_t)m_round].options : s.options;
    if (options.empty()) { m_askAfter = false; after(f); return; }
    m.s.objective = s.goal;
    if (!m_lines.empty()) {
        const TaleLine& l = m_lines.back();
        m.who = l.who;
        m.colour = m_tale->people[(size_t)l.who].colour;
        m.s.speaker = m_tale->people[(size_t)l.who].name;
        m.s.line = l.text;
        m.s.shown = (int)l.text.size();
    }
    if (row) m.temper = m_temper;
    if (m_bound && s.who > 0) put(*m_tale, s.who, world.place(s.place));
    auto pick = [&](size_t i) -> const TaleOption& { return options[row && m_order.size() == options.size() ? (size_t)m_order[i] : i]; };
    for (size_t i = 0; i < options.size(); ++i) m.s.options.push_back(pick(i).label);
    if (f.choice < 0 || f.choice >= (int)options.size()) return;
    const TaleOption& o = pick((size_t)f.choice);
    m.s.options.clear();
    if (row) m_temper = saturate(m_temper + (o.worth > 0 ? -kCalmBy : o.worth < 0 ? kHarm : 0.02f));
    else if (!o.flag.empty()) m_book.flags.push_back(m_tale->key + "." + o.flag);
    say(o.reply, !row && o.flag.empty(), false);
}

bool Tales::load(const std::string& text, std::string& error) {
    TaleBook b;
    if (!b.load(text, error)) return false;
    m = TaleState();
    m_book = m_before = b;
    m_before.mission.clear();
    m_before.step = 0;
    m_before.mend();                             // without the answers given in this mission
    m_do.reset();
    m_own.reset();
    m_due = 0;
    m_ended = false;
    m_paper = nullptr;
    m_card = TaleCard();
    m_told = m_book.messages.size();
    m_tracked = m_reading = -1;
    m_round = -1;
    const bool on = TaleScript::get().find(b.mission, m_t, m_i);
    m_tale = on ? &all()[(size_t)m_t] : nullptr;
    m_mission = on ? &m_tale->missions[(size_t)m_i] : nullptr;
    m_at = b.step;
    if (m_mission) m.s.phase = StoryPhase::Doing;
    return true;
}

} // namespace pm
