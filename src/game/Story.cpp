// Story.cpp - the missions one after another: beginning, talking, asking, failing,
// trying again. The steps themselves are in StoryErrands.cpp and StoryShadow.cpp.
#include "Story.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace pm {
namespace {
constexpr float kLetters = 55.0f;                // a second, as a line is written out
constexpr float kReach = 2.8f;
constexpr float kShown = 130.0f;                 // people of the story are put in the street this near
constexpr float kEarshot = 12.0f;                // further off than this the talk stops
constexpr const char* kLastMission = "last.page";

// How long a line stays: a breath, and the time it takes to read it.
float readingTime(const std::string& s) { return 1.3f + 0.058f * (float)s.size(); }
std::string hourText(float h) {
    char b[16];
    const int m = (int)std::lround(std::fmod(h + 24.0f, 24.0f) * 60.0f) % 1440;
    std::snprintf(b, sizeof b, "%02d:%02d", m / 60, m % 60);
    return b;
}
bool allDay(const StoryMission& m) { return m.hour1 - m.hour0 >= 24.0f; }
}

// The way Ambrose Tull says it, and everybody else who has been near him for long.
std::string storyClock(float hour) {
    static const char* const n[] = { "twelve", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten", "eleven", "twelve", "thirteen", "fourteen",
                                     "fifteen", "sixteen", "seventeen", "eighteen", "nineteen", "twenty" };
    const int all = (int)std::floor(std::fmod(hour + 24.0f, 24.0f) * 60.0f) % 1440;
    const int h = all / 60, min = all % 60;
    auto name = [&](int at) { at %= 24; return std::string(at == 0 ? "midnight" : at == 12 ? "noon" : n[at % 12]); };
    if (min == 0) return name(h) + (h % 12 ? " exactly" : "");
    if (min == 30) return "half past " + name(h);
    const int by = min < 30 ? min : 60 - min;
    const std::string to = min < 30 ? " past " + name(h) : " to " + name(h + 1);
    if (by == 15) return "a quarter" + to;
    const std::string word = by <= 20 ? n[by] : std::string("twenty-") + n[by - 20];
    return word + (by % 5 == 0 ? "" : by == 1 ? " minute" : " minutes") + to;
}

const char* storyFailText(StoryFail f) {
    static const char* const t[(int)StoryFail::Count] = {
        "", "Too late", "You were seen", "You lost sight of him", "They caught up with you", "It is in pieces", "He got away",
        "Out of film", "They noticed you listening", "It was too much for them, alone", "You left them to it", "You are in no state to go on", "Arrested" };
    return t[(int)f];
}

void Story::build(const JobWorld& jobs, const WalkNet& walk, const NewYork& city, const NyDetail& parts) {
    world.build(jobs, walk, city, parts);
    m_book.derive();
}

std::string Story::named(StoryWho w) const {
    if (m_mission && w == StoryWho::Guest) return m_mission->guest;
    if (m_mission && w == StoryWho::Guest2) return m_mission->guest2;
    return storyPerson(w).name;
}

std::string Story::worded(const StoryLine& l) const {
    std::string s = l.text;
    const size_t at = s.find("{now}");
    if (at != std::string::npos) s.replace(at, 5, storyClock(m_said));
    return s;
}

std::vector<int> Story::open() const {
    std::vector<int> v;
    const std::vector<StoryMission>& all = StoryScript::get().missions;
    for (int i = 0; i < (int)all.size(); ++i)
        if (all[(size_t)i].chapter > 0 && !m_book.finished(all[(size_t)i].key) && m_book.holds(all[(size_t)i].need)) v.push_back(i);
    return v;
}
bool Story::over() const { return m_book.finished(kLastMission); }

int Story::nextStep(int from) const {
    for (int i = from; i < (int)m_mission->steps.size(); ++i) if (m_book.holds(m_mission->steps[(size_t)i].need)) return i;
    return -1;
}

// ==================================== one frame ====================================
void Story::update(const StoryFeed& feed) {
    StoryFeed f = feed;
    f.dt = std::isfinite(f.dt) ? clampf(f.dt, 0.0f, 0.25f) : 0.0f;
    if (!world.ready() || f.away) { m.note.clear(); m.prompt.clear(); return; }
    m_feed = f;
    m_giveUpSure = std::max(m_giveUpSure - f.dt, 0.0f);
    // The state is written afresh; only where things have got to is carried over.
    const StoryPhase phase = m.phase;
    const StoryFail why = m.why;
    m = StoryState();
    m.phase = phase;
    m.why = why;
    if (!m_mission) { m.phase = StoryPhase::Idle; idle(f); return; }
    m.mission = m_index;
    m.chapter = m_mission->chapter;
    m.title = m_mission->title;
    for (int i = 0; i < (int)m_mission->steps.size(); ++i)
        if (m_book.holds(m_mission->steps[(size_t)i].need)) { ++m.steps; m.step += i < m_at; }
    if (m.phase == StoryPhase::Failed) {
        m.objective = storyFailText(m.why);
        m.detail = m_mission->steps[(size_t)m_keptAt].goal;
        if (f.health <= 0.0f || f.arrested) return;          // not until one is on one's feet
        m.prompt = "try again";
        if (f.use) retry(); else if (f.giveUp) putAside();
        return;
    }
    if (f.health <= 0.0f) { failNow(StoryFail::Died); return; }
    if (f.arrested) { failNow(StoryFail::Arrested); return; }
    if (f.giveUp) {
        if (m_giveUpSure > 0.0f) { putAside(); return; }
        m_giveUpSure = 4.0f;
        m.note = "Once more to put it aside";
    }
    switch (m.phase) {
    case StoryPhase::Saying: saying(f); break;
    case StoryPhase::Asking: asking(f); break;
    default: doing(f);
    }
}

// Nobody's errand in hand: whose is next, and who stands about in the street.
void Story::idle(const StoryFeed& f) {
    const std::vector<StoryMission>& all = StoryScript::get().missions;
    const std::vector<int> can = open();
    if (std::find(can.begin(), can.end(), m_tracked) == can.end()) m_tracked = can.empty() ? -1 : can[0];
    auto here = [&](const StoryPlace& p) {
        return f.travel == Travel::Foot && std::min(lengthXZ(f.pos - p.stand), lengthXZ(f.pos - p.person)) < kReach && std::fabs(f.pos.y - p.stand.y) < 1.6f;
    };
    auto put = [&](const StoryMission& s, const StoryPlace& p) {
        m.props.push_back({ StoryThing::Person, p.person, p.yaw, storyLook(s.giver, s) });
        m.props.push_back({ StoryThing::Marker, p.person + Vec3(0, 2.15f, 0), 0.0f, s.chapter });
    };
    int start = -1;
    for (int i : can) {
        const StoryMission& s = all[(size_t)i];
        const StoryPlace& p = world.place(s.place);
        // With the clock standing still nobody keeps office hours.
        const bool in = f.clockRate <= 0.0f || jobHourIn(f.hour, s.hour0, s.hour1);
        if (i == m_tracked) {
            m.chapter = s.chapter;
            m.title = s.title;
            m.objective = std::string("See ") + storyPerson(s.giver).name;
            m.detail = p.name;
            m.hasTarget = true;
            m.target = p.stand;
            m.targetRadius = kReach;
            if (!in) m.detail += ", from " + hourText(s.hour0) + " to " + hourText(s.hour1);
        }
        if (in && lengthXZ(f.pos - p.stand) < kShown) put(s, p);
        if (!here(p)) continue;
        if (in) { start = i; m.prompt = std::string("talk to ") + storyPerson(s.giver).name; }
        else {
            m.prompt = "wait until " + hourText(s.hour0);
            if (f.use) m_hourAsked = std::fmod(s.hour0 + 0.02f, 24.0f);
        }
    }
    for (int i = 0; i < (int)all.size(); ++i) {
        const StoryMission& s = all[(size_t)i];
        if (s.chapter > 0 || m_book.finished(s.key) || !m_book.holds(s.need) || !jobHourIn(f.hour, s.hour0, s.hour1)) continue;
        const StoryPlace& p = world.place(s.place);
        if (lengthXZ(f.pos - p.stand) > kShown) continue;
        put(s, p);
        if (start < 0 && here(p)) { start = i; m.prompt = std::string("talk to ") + s.guest; }
    }
    if (start >= 0 && f.use) begin(start);
}

// ================================= beginning and ending ================================
bool Story::begin(int mission) {
    const StoryScript& script = StoryScript::get();
    if (m_mission || !world.ready() || mission < 0 || mission >= (int)script.missions.size()) return false;
    const StoryMission& s = script.missions[(size_t)mission];
    if (m_book.finished(s.key) || !m_book.holds(s.need)) return false;
    // The first errand of a chapter turns the page.
    bool fresh = s.chapter > 0;
    for (const StoryMission& o : script.missions) fresh = fresh && !(o.chapter == s.chapter && m_book.finished(o.key));
    if (fresh) m_card = s.chapter;
    m_before = m_book;
    m_mission = &s;
    m_index = mission;
    m_book.mission = s.key;
    m_keptAt = -1;
    const int first = nextStep(0);
    enter(first, m_feed);
    // Whoever gives the errand has just been spoken to.
    const StoryStep& t = s.steps[(size_t)first];
    if (t.act == StoryAct::Talk && t.who == s.giver && std::string(t.place) == s.place) stepDone(m_feed);
    return true;
}

void Story::enter(int step, const StoryFeed& f) {
    if (step < 0) { finish(); return; }
    const StoryStep& s = m_mission->steps[(size_t)step];
    const bool keep = s.keep || m_keptAt < 0;
    m_at = step;
    m_book.step = step;
    m_book.derive();
    if (s.purse) {
        const std::string key = std::string(m_mission->key) + ":" + std::to_string(step);
        if (std::find(m_book.paid.begin(), m_book.paid.end(), key) == m_book.paid.end()) {
            m_due += s.purse;
            for (StoryBook* b : { &m_book, &m_kept, &m_before }) {      // once, however it goes
                b->paid.push_back(key);
                std::sort(b->paid.begin(), b->paid.end());
            }
        }
    }
    if (keep) { m_kept = m_book; m_keptAt = step; }
    m_do = StoryDo::make(s);
    m_do->start(world, s, *m_mission, (uint32_t)(m_index * 131 + step + 7), f);
    m_wayLine = 0;
    m_wayTime = 0.0f;
    m_wayGap = 1.6f;
    m.phase = StoryPhase::Doing;
    m.why = StoryFail::None;
}

void Story::finish() {
    const StoryMission& s = *m_mission;
    m_book.mission.clear();
    m_book.step = 0;
    m_book.done.push_back(s.key);
    m_book.earned += s.reward;
    m_book.mend();                               // in the order of the script, as it is read back
    m_due += s.reward;
    m_endedPay = s.reward;
    m_endedTitle = s.title;
    m_ended = true;
    if (std::string(s.key) == kLastMission) m_card = StoryScript::kChapters + 1;
    m_mission = nullptr;
    m_index = m_tracked = -1;
    m_do.reset();
    m = StoryState();
}

void Story::failNow(StoryFail why) {
    m.phase = StoryPhase::Failed;
    m.why = why;
    m.line.clear();
    m.options.clear();
    m.props.clear();
    m.prompt.clear();
    m.hasTarget = false;
    m.timeLeft = m.bar = -1.0f;
    m.hold = 0.0f;
    m.objective = storyFailText(why);
    m.detail = m_mission->steps[(size_t)m_keptAt].goal;
    m_do.reset();
}
void Story::retry() {
    if (!m_mission || m.phase != StoryPhase::Failed) return;
    m_book = m_kept;
    enter(m_keptAt, m_feed);
}
void Story::putAside() {
    if (!m_mission) return;
    m_book = m_before;
    m_book.derive();
    m_mission = nullptr;
    m_index = -1;
    m_do.reset();
    m = StoryState();
}

// ===================================== doing =======================================
void Story::doing(const StoryFeed& f) {
    const StoryStep& s = m_mission->steps[(size_t)m_at];
    if (!m_do) { enter(m_at, f); if (!m_mission) return; }        // just loaded
    m_do->frame(f, m);
    if (m_do->failed() != StoryFail::None) { failNow(m_do->failed()); return; }
    if (s.act == StoryAct::Wait && !m.prompt.empty() && f.use) m_hourAsked = std::fmod(s.hour0 + 0.02f, 24.0f);
    if (m_do->done()) { stepDone(f); return; }
    onTheWay(f);
}

void Story::stepDone(const StoryFeed& f) {
    const StoryStep& s = m_mission->steps[(size_t)m_at];
    m_do.reset();
    m.prompt.clear();
    m.props.clear();
    if (s.paper) m_paper = s.paper;
    m_spotBound = s.act == StoryAct::Talk || s.act == StoryAct::Protect;
    m_spot = world.place(s.place).person;
    if (!s.lines.empty() || !s.options.empty()) say(s.lines, !s.options.empty());
    else enter(nextStep(m_at + 1), f);
}

// Words over the play: the paper's telephone, somebody in the next seat, what is heard.
void Story::onTheWay(const StoryFeed& f) {
    const StoryStep& s = m_mission->steps[(size_t)m_at];
    if (s.onWay.empty()) return;
    const int heard = m_do->heard();
    if (s.act == StoryAct::Listen) {
        if (heard < 0) return;
        if ((size_t)heard != m_wayLine) { m_wayLine = (size_t)heard; m_wayTime = 0.0f; }
    } else {
        if (m_wayGap > 0.0f) { m_wayGap -= f.dt; return; }
        while (m_wayLine < s.onWay.size() && !m_book.holds(s.onWay[m_wayLine].need)) ++m_wayLine;
        if (m_wayLine >= s.onWay.size()) return;
    }
    const StoryLine& l = s.onWay[std::min(m_wayLine, s.onWay.size() - 1)];
    m_wayTime += f.dt;
    m.who = l.who;
    m.speaker = named(l.who);
    if (m_wayTime <= f.dt) m_said = f.hour;
    m.line = worded(l);
    m.over = true;
    m.shown = std::min((int)(m_wayTime * kLetters), (int)m.line.size());
    if (s.act != StoryAct::Listen && m_wayTime > readingTime(m.line) / std::max(f.reading, 0.5f)) { ++m_wayLine; m_wayTime = 0.0f; m_wayGap = 0.7f; }
}

// ===================================== talking =====================================
void Story::say(StoryLines lines, bool ask) {
    m_lines.clear();
    for (StoryLine& l : lines) if (m_book.holds(l.need)) m_lines.push_back(l);
    m_line = 0;
    m_spoken = 0.0f;
    m_askAfter = ask;
    m.phase = m_lines.empty() ? StoryPhase::Asking : StoryPhase::Saying;
    if (m_lines.empty() && !ask) { m.phase = StoryPhase::Doing; enter(nextStep(m_at + 1), m_feed); }
}

void Story::saying(const StoryFeed& f) {
    const StoryStep& s = m_mission->steps[(size_t)m_at];
    if (m_line >= m_lines.size()) {              // nothing left: what comes after it
        if (m_askAfter) { m.phase = StoryPhase::Asking; asking(f); }
        else enter(nextStep(m_at + 1), f);
        return;
    }
    m.objective = s.goal;
    if (s.act == StoryAct::Talk || s.act == StoryAct::Protect) {
        const StoryPlace& p = world.place(s.place);
        m.props.push_back({ StoryThing::Person, p.person, p.yaw, storyLook(s.who, *m_mission) });
    }
    if (m_spotBound && (lengthXZ(f.pos - m_spot) > kEarshot || std::fabs(f.pos.y - m_spot.y) > 4.0f)) {
        m_spoken = 0.0f;                         // the line is said again from its beginning
        m.detail = named(s.who) + " has not finished";
        m.hasTarget = true;
        m.target = world.place(s.place).stand;
        m.targetRadius = kReach;
        return;
    }
    const StoryLine& l = m_lines[m_line];
    m.who = l.who;
    m.speaker = named(l.who);
    if (m_spoken <= 0.0f) m_said = f.hour;
    m.line = worded(l);
    m_spoken += f.dt;
    const int all = (int)m.line.size();
    const bool out = m_spoken * kLetters >= (float)all;
    m.shown = out ? all : (int)(m_spoken * kLetters);
    if (f.skip) { m_line = m_lines.size(); return; }
    if (f.next && !out) { m_spoken = (float)all / kLetters; return; }
    if (!(f.next || (f.reading > 0.0f && m_spoken > readingTime(m.line) / f.reading))) return;
    ++m_line;
    m_spoken = 0.0f;
}

void Story::asking(const StoryFeed& f) {
    const StoryStep& s = m_mission->steps[(size_t)m_at];
    if (s.options.empty()) { enter(nextStep(m_at + 1), f); return; }
    m.objective = s.goal;
    if (!m_lines.empty()) {
        m.who = m_lines.back().who;
        m.speaker = named(m.who);
        m.line = worded(m_lines.back());
        m.shown = (int)m.line.size();
    }
    if (s.act == StoryAct::Talk) {
        const StoryPlace& p = world.place(s.place);
        m.props.push_back({ StoryThing::Person, p.person, p.yaw, storyLook(s.who, *m_mission) });
    }
    for (const StoryOption& o : s.options) m.options.push_back(o.label);
    if (f.choice < 0 || f.choice >= (int)s.options.size()) return;
    const StoryOption& o = s.options[(size_t)f.choice];
    m.options.clear();
    if (o.flag) m_book.flags.push_back(o.flag);
    say(o.reply, o.flag == nullptr);
}

// ===================================== the save ====================================
bool Story::load(const std::string& text, std::string& error) {
    StoryBook b;
    if (!b.load(text, error)) return false;
    m = StoryState();
    m_book = m_kept = b;
    m_before = b;
    m_before.mission.clear();
    m_before.step = 0;
    m_before.mend();                             // without the answers given in this mission
    m_do.reset();
    m_due = m_card = 0;
    m_ended = false;
    m_paper.clear();
    m_tracked = -1;
    m_index = StoryScript::get().find(b.mission);
    m_mission = m_index >= 0 ? &StoryScript::get().missions[(size_t)m_index] : nullptr;
    m_at = m_keptAt = b.step;
    if (m_mission) m.phase = StoryPhase::Doing;
    return true;
}

} // namespace pm
