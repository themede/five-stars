#include "Journal.h"
#include "Settings.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {
using S = Stat;
using U = StatUnit;

const StatDef kStat[] = {
    { S::Played, "played", L"Time played", U::Time, false },
    { S::Walked, "walked", L"On foot", U::Distance, false },
    { S::Swum, "swum", L"Swimming", U::Distance, false },
    { S::Driven, "driven", L"At the wheel", U::Distance, false },
    { S::ByTrain, "bytrain", L"By train", U::Distance, false },
    { S::ByBus, "bybus", L"By bus", U::Distance, false },
    { S::ByCab, "bycab", L"By cab", U::Distance, false },
    { S::Highest, "highest", L"Highest point", U::Height, true },
    { S::TopSpeed, "topspeed", L"Top speed at the wheel", U::Speed, true },
    { S::MostMoney, "mostmoney", L"Most money at once", U::Money, true },
    { S::Night, "night", L"Out after midnight", U::Time, false },
    { S::InRain, "inrain", L"Out in the rain", U::Time, false },
    { S::Places, "places", L"Places found", U::Number, false },
    { S::Districts, "districts", L"Districts known to the last name", U::Number, false },
    { S::CarsTaken, "cars", L"Times behind a wheel", U::Number, false },
    { S::TrainsBoarded, "trains", L"Trains boarded", U::Number, false },
    { S::BusesBoarded, "buses", L"Buses boarded", U::Number, false },
    { S::CabsTaken, "cabs", L"Cabs taken", U::Number, false },
    { S::Swims, "swims", L"Times in the water", U::Number, false },
    { S::Busted, "busted", L"Arrests", U::Number, false },
    { S::Wasted, "wasted", L"Hospital visits", U::Number, false },
    { S::StarsLost, "starslost", L"Times the police lost you", U::Number, false },
    { S::MostStars, "moststars", L"Most stars at once", U::Number, true },
    { S::Jobs, "jobs", L"Jobs done", U::Number, false },
    { S::Bought, "bought", L"Things bought", U::Number, false },
};

const GoalDef kGoals[] = {
    { "firststeps", L"Around the block", L"Walk one kilometre.", S::Walked, 1000 },
    { "marathon", L"Marathon", L"Walk and run 42 kilometres in all.", S::Walked, 42195 },
    { "driver", L"Sunday driver", L"Drive ten kilometres.", S::Driven, 10000 },
    { "longhaul", L"Long haul", L"Drive a hundred kilometres.", S::Driven, 100000 },
    { "fast", L"Late for something", L"Reach 160 km/h at the wheel.", S::TopSpeed, 160 },
    { "rail", L"Mind the gap", L"Board a train ten times.", S::TrainsBoarded, 10 },
    { "commuter", L"Commuter", L"Ride twenty kilometres by train.", S::ByTrain, 20000 },
    { "bus", L"Next stop, please", L"Ride five kilometres by bus.", S::ByBus, 5000 },
    { "cab", L"Keep the change", L"Take five cabs.", S::CabsTaken, 5 },
    { "swim", L"Cold water", L"Swim five hundred metres.", S::Swum, 500 },
    { "high", L"Above the rooftops", L"Stand sixty metres up.", S::Highest, 60 },
    { "places", L"Sightseer", L"Find five places.", S::Places, 5 },
    { "district", L"Knows every corner", L"Find every place in a district.", S::Districts, 1 },
    { "night", L"Never sleeps", L"Spend half an hour outdoors after midnight.", S::Night, 1800 },
    { "rain", L"No umbrella", L"Spend fifteen minutes out in the rain.", S::InRain, 900 },
    { "lost", L"Gone round the corner", L"Lose the police three times.", S::StarsLost, 3 },
    { "stars", L"Known to the police", L"Have four stars at once.", S::MostStars, 4 },
    { "money", L"Rent is paid", L"Have five thousand dollars at once.", S::MostMoney, 5000 },
    { "job", L"Honest work", L"Finish a job.", S::Jobs, 1 },
    { "jobs", L"Regular employment", L"Finish twenty jobs.", S::Jobs, 20 },
};

const NoteDef kNotes[] = {
    { "walk", L"Getting about on foot",
      L"{sprint} runs and {walk} strolls. Running uses up your legs: they come back while you walk or stand. {jump} takes you over anything up to your chest, {crouch} keeps you low.",
      [](const PlayFeed& f) { return f.travel == Travel::Foot && !f.away; } },
    { "car", L"Cars",
      L"{use} by the door gets you in and out. {forward} is the throttle, {back} the brake, and reverse once you stand still; {jump} is the handbrake. What is bent stays bent: a hurt car pulls to one side and smokes.",
      [](const PlayFeed& f) { return f.travel == Travel::Car; } },
    { "map", L"The map",
      L"{map} opens it. A click sets a marker, and the way there is drawn along the streets, one-way ones the right way round. The next turn is written at the top of the screen.",
      [](const PlayFeed& f) { return f.marker; } },
    { "bus", L"Buses",
      L"They go round and round their lines and stand at every stop for a few seconds. Board by the open door with {use}, and leave the same way at the next stop.",
      [](const PlayFeed& f) { return f.travel == Travel::Bus; } },
    { "train", L"The elevated railway",
      L"The line runs above the avenue, with stairs up at every station. {use} by an open door takes you aboard; the doors stay open only while the train stands.",
      [](const PlayFeed& f) { return f.travel == Travel::Train; } },
    { "cab", L"Cabs",
      L"{cab} calls one, gets you in, and pays at the end. {cabto} chooses where to; with a marker on the map it goes there first. {cabskip} skips the ride for a little more money.",
      [](const PlayFeed& f) { return f.travel == Travel::Cab; } },
    { "water", L"In the water",
      L"Swimming takes strength as running does. {walk} dives, {jump} brings you back up. Cold water cools you quickly, and wet clothes go on doing it.",
      [](const PlayFeed& f) { return f.travel == Travel::Swim; } },
    { "police", L"Stars",
      L"Somebody has to see or hear a thing before the police know of it. Stars go out while nobody sees you, and several times quicker behind a door. Standing still next to an officer ends in a cell.",
      [](const PlayFeed& f) { return f.stars > 0; } },
    { "arms", L"Weapons",
      L"{gun1} to {gun6} choose one, {holster} puts it away. The gap in the crosshair is where the shots will go: it opens when you move and closes when you aim. {reload} reloads, {mode} changes how it fires.",
      [](const PlayFeed& f) { return f.armed; } },
    { "hospital", L"The hospital",
      L"Whoever goes down wakes up here, poorer. You can also walk in: {talk} at the desk mends you, and costs less the less there is to mend.",
      [](const PlayFeed& f) { return f.nearHospital || f.wasted; } },
    { "garage", L"The garage",
      L"{garage} leaves the car inside. On foot, the same key brings out the last one you left.",
      [](const PlayFeed& f) { return f.nearGarage; } },
    { "phone", L"The phone",
      L"{phone} answers, hangs up, or opens the list. {dial} calls the name chosen.",
      [](const PlayFeed& f) { return f.phoneRings; } },
    { "shops", L"Shops",
      L"Each keeps its own hours and its own prices, and its shelves are filled again in the morning.",
      [](const PlayFeed& f) { return f.nearShop; } },
    { "saving", L"Saving",
      L"{save} saves at once, into one place that is written over every time. The slots in the menu are yours to keep.",
      nullptr },
};

template <class T, size_t N> constexpr int countOf(const T (&)[N]) { return (int)N; }

float placeReach(const JournalPlace& p) {
    if (p.reach > 0.0f) return p.reach;
    return p.rank <= 0 ? 150.0f : p.rank == 1 ? 90.0f : 45.0f;
}
// Faster than this and the body was moved, not carried. By Travel, m/s.
const float kFastest[(int)Travel::Count] = { 14, 8, 110, 40, 35, 45 };
constexpr float kFade = 0.30f;
constexpr size_t kMostToasts = 6;
}

const StatDef& statDef(Stat s) { return kStat[(int)s]; }
int            goalCount() { return countOf(kGoals); }
const GoalDef& goalDef(int i) { return kGoals[i]; }
int            noteCount() { return countOf(kNotes); }
const NoteDef& noteDef(int i) { return kNotes[i]; }

void Journal::clear() {
    std::fill(std::begin(m_stat), std::end(m_stat), 0.0);
    m_ever.clear();
    m_whole.clear();
    m_goalAt.assign((size_t)goalCount(), -1.0);
    m_note.assign((size_t)noteCount(), 0);
    m_fresh = 0;
    m_have = false;
    dropToasts();
    match();
}

void Journal::setDistrict(const std::string& name, const std::vector<JournalPlace>& places) {
    m_district = name;
    m_places = places;
    m_have = false;
    match();
}

void Journal::match() {
    m_found.assign(m_places.size(), 0);
    m_near.assign(m_places.size(), 0.0f);
    for (size_t i = 0; i < m_places.size(); ++i)
        for (const FoundPlace& e : m_ever) if (e.district == m_district && e.name == m_places[i].name) m_found[i] = 1;
}

int Journal::foundHere() const { return (int)std::count(m_found.begin(), m_found.end(), (char)1); }
double Journal::foundAt(int place) const {
    for (const FoundPlace& e : m_ever)
        if (e.district == m_district && e.name == m_places[(size_t)place].name) return e.at;
    return -1.0;
}

void Journal::find(int place) {
    const std::string name = m_places[(size_t)place].name;
    m_ever.push_back({ m_district, name, m_stat[(int)S::Played] });
    match();                             // a name may stand on the map twice
    m_stat[(int)S::Places] = (double)m_ever.size();
    ++m_fresh;
    const int have = foundHere(), all = (int)m_places.size();
    say(ToastKind::Place, printable(name), have == all ? L"That was the last one here."
        : L"Found " + std::to_wstring(have) + L" of " + std::to_wstring(all));
    if (have == all && std::find(m_whole.begin(), m_whole.end(), m_district) == m_whole.end()) {
        m_whole.push_back(m_district);
        m_stat[(int)S::Districts] = (double)m_whole.size();
    }
}

void Journal::add(Stat s, double by) {
    if (!std::isfinite(by)) return;
    double& v = m_stat[(int)s];
    v = statDef(s).best ? std::max(v, by) : v + std::max(by, 0.0);
}
double Journal::travelled() const {
    double sum = 0;
    for (int i = (int)S::Walked; i <= (int)S::ByCab; ++i) sum += m_stat[i];
    return sum;
}

void Journal::update(const PlayFeed& f) {
    if (f.away || !(f.dt > 0.0f) || !std::isfinite(f.pos.x + f.pos.y + f.pos.z)) { m_have = false; return; }
    const float dt = std::min(f.dt, 0.25f);
    add(S::Played, dt);

    const bool same = m_have && m_last.travel == f.travel;
    if (same) {
        const float step = lengthXZ(f.pos - m_last.pos);
        // A tenth of a millimetre a frame is a body settling, not going.
        if (step > 1e-4f && step < kFastest[(int)f.travel] * dt + 0.3f) add((Stat)((int)S::Walked + (int)f.travel), step);
    }
    if (f.travel == Travel::Car) add(S::TopSpeed, f.speedKmh);
    // The height has to be stood at, or a load through the sky would be the record.
    if (same && std::fabs(f.pos.y - m_last.pos.y) < 6.0f * dt + 0.05f) add(S::Highest, f.pos.y);
    add(S::MostMoney, f.money);
    add(S::MostStars, f.stars);
    if (!f.indoors) {
        if (f.hour >= 0.0f && f.hour < 5.0f) add(S::Night, dt);
        if (f.rain && f.travel == Travel::Foot) add(S::InRain, dt);
    }

    // What begins this frame.
    const PlayFeed before = m_have ? m_last : f;
    if (f.travel != before.travel) {
        const Stat begun[] = { S::Count, S::Swims, S::CarsTaken, S::TrainsBoarded, S::BusesBoarded, S::CabsTaken };
        if (begun[(int)f.travel] != S::Count) add(begun[(int)f.travel]);
    }
    if (f.busted && !before.busted) add(S::Busted);
    if (f.wasted && !before.wasted) add(S::Wasted);
    if (before.stars > 0 && f.stars == 0 && !f.busted && !f.wasted && !before.busted && !before.wasted) add(S::StarsLost);

    // A name has to be stood by for a moment: driving past on the highway counts,
    // flying past does not.
    for (size_t i = 0; i < m_places.size(); ++i) {
        if (m_found[i]) continue;
        m_near[i] = lengthXZ(f.pos - m_places[i].pos) < placeReach(m_places[i]) ? m_near[i] + dt : 0.0f;
        if (m_near[i] > 0.8f) { find((int)i); break; }
    }
    for (size_t i = 0; i < m_note.size(); ++i)
        if (!m_note[i] && kNotes[i].learnt && kNotes[i].learnt(f)) { m_note[i] = 1; ++m_fresh; }
    judge(true);
    m_last = f;
    m_have = true;
}

void Journal::judge(bool aloud) {
    for (int i = 0; i < goalCount(); ++i) {
        if (done(i) || stat(kGoals[i].stat) < kGoals[i].enough) continue;
        m_goalAt[(size_t)i] = m_stat[(int)S::Played];
        if (!aloud) continue;
        ++m_fresh;
        say(ToastKind::Goal, kGoals[i].title, kGoals[i].text);
    }
}

float Journal::progress(int goal) const {
    if (done(goal)) return 1.0f;
    return (float)std::min(std::max(stat(kGoals[goal].stat) / kGoals[goal].enough, 0.0), 1.0);
}
int Journal::goalsDone() const {
    int n = 0;
    for (int i = 0; i < goalCount(); ++i) n += done(i);
    return n;
}
int Journal::notesKnown() const { return (int)std::count(m_note.begin(), m_note.end(), (char)1); }
void Journal::learn(const char* key) {
    for (int i = 0; i < noteCount(); ++i)
        if (std::string(kNotes[i].key) == key && !m_note[(size_t)i]) { m_note[(size_t)i] = 1; ++m_fresh; }
}

// ---- notices --------------------------------------------------------------------
void Journal::say(ToastKind kind, const std::wstring& title, const std::wstring& text) {
    // A flood is not read: the oldest that has not been shown yet goes.
    if (m_toasts.size() >= kMostToasts) m_toasts.erase(m_toasts.begin() + 1);
    m_toasts.push_back({ kind, printable(title), printable(text) });
}
void Journal::updateToasts(float dt, float seconds, bool quiet) {
    if (m_toasts.empty()) return;
    if (m_toastAge <= 0.0f) m_toastFor = seconds;
    const float all = m_toastFor + 2.0f * kFade;
    // One on its way out goes; one still to be read waits, unseen, and starts again.
    if (quiet && m_toastAge < all - kFade) { m_toastAge = std::max(0.0f, std::min(m_toastAge, kFade) - dt); return; }
    m_toastAge += dt;
    if (m_toastAge < all) return;
    m_toasts.pop_front();
    m_toastAge = 0.0f;
}
const Toast* Journal::toast(float& shown) const {
    shown = 0.0f;
    if (m_toasts.empty() || m_toastAge <= 0.0f) return nullptr;
    shown = saturate(std::min(m_toastAge, m_toastFor + 2.0f * kFade - m_toastAge) / kFade);
    return shown > 0.0f ? &m_toasts.front() : nullptr;
}

// ---- text -------------------------------------------------------------------------
std::string Journal::toText() const {
    std::string s = "person-journal " + std::to_string(kVersion) + "\n";
    for (const StatDef& d : kStat) s += std::string("stat ") + d.key + " " + std::to_string(stat(d.id)) + "\n";
    for (const FoundPlace& e : m_ever) s += "place " + std::to_string(e.at) + " " + e.district + "|" + e.name + "\n";
    for (const std::string& w : m_whole) s += "whole " + w + "\n";
    for (int i = 0; i < goalCount(); ++i)
        if (done(i)) s += std::string("goal ") + kGoals[i].key + " " + std::to_string(doneAt(i)) + "\n";
    for (int i = 0; i < noteCount(); ++i) if (m_note[(size_t)i]) s += std::string("note ") + kNotes[i].key + "\n";
    return s;
}

bool Journal::fromText(const std::string& text, int* skipped) {
    int lost = 0;
    bool known = false;
    Journal got;
    for (const std::string& line : textLines(text)) {
        std::string rest, tail;
        const std::string what = firstWord(line, rest);
        double v = 0;
        if (what.empty() || what[0] == '#') continue;
        if (what == "person-journal") { known = readNumber(rest, v) && v >= 1; continue; }
        if (!known) break;
        const std::string name = firstWord(rest, tail);
        const bool number = readNumber(tail, v) && v >= 0.0 && v < 1e12;
        bool took = false;
        if (what == "stat" && number) {
            for (const StatDef& d : kStat) if (name == d.key) { got.m_stat[(int)d.id] = v; took = true; }
        } else if (what == "goal" && number) {
            for (int i = 0; i < goalCount(); ++i) if (name == kGoals[i].key) { got.m_goalAt[(size_t)i] = v; took = true; }
        } else if (what == "note") {
            for (int i = 0; i < noteCount(); ++i) if (name == kNotes[i].key) { got.m_note[(size_t)i] = 1; took = true; }
        } else if (what == "whole" && !rest.empty() && rest.size() < 80 && got.m_whole.size() < 64) {
            took = true;
            if (std::find(got.m_whole.begin(), got.m_whole.end(), rest) == got.m_whole.end()) got.m_whole.push_back(rest);
        } else if (what == "place" && readNumber(name, v) && v >= 0.0 && got.m_ever.size() < 4096) {
            const size_t bar = tail.find('|');
            if (bar != std::string::npos && bar + 1 < tail.size() && tail.size() < 200) {
                const FoundPlace e{ tail.substr(0, bar), tail.substr(bar + 1), v };
                took = true;
                for (const FoundPlace& k : got.m_ever) took = took && !(k.district == e.district && k.name == e.name);
                if (took) got.m_ever.push_back(e);
            }
        }
        lost += !took;
    }
    if (skipped) *skipped = lost;
    if (!known) return false;
    // These two are counts of what is listed, whatever the file says.
    got.m_stat[(int)S::Places] = (double)got.m_ever.size();
    got.m_stat[(int)S::Districts] = (double)got.m_whole.size();
    got.judge(false);
    got.setDistrict(m_district, m_places);
    *this = got;
    return true;
}

const wchar_t* compassName(const Vec3& from, const Vec3& to) {
    const wchar_t* n[] = { L"north", L"north-east", L"east", L"south-east", L"south", L"south-west", L"west", L"north-west" };
    const float a = std::atan2(to.x - from.x, to.z - from.z);       // 0: +Z, the top of the map
    return n[((int)std::lround(a / (PI * 0.25f)) + 8) % 8];
}

} // namespace pm
