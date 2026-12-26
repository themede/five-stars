#include "Hints.h"
#include "Settings.h"
#include <algorithm>

namespace pm {
namespace {
bool walking(const PlayFeed& f) { return f.travel == Travel::Foot; }

const HintDef kHints[] = {
    { "move", L"On foot", L"{forward} {left} {back} {right} to walk, {sprint} to run, the mouse to look around.", 1,
      [](const PlayFeed& f) { return walking(f); }, nullptr },
    { "menu", L"The menu", L"Esc opens the menu: saving, settings, all the keys, and a journal of what you have found.", 0,
      [](const PlayFeed& f) { return walking(f) && f.speedKmh < 1.0f; }, nullptr },
    { "map", L"A big place", L"{map} opens the map. Click anywhere on it and the way there is shown along the streets.", 0,
      [](const PlayFeed& f) { return !f.indoors && !f.marker; }, [](const PlayFeed& f) { return f.marker; } },
    { "car", L"A car", L"{use} by the door gets you in.", 5,
      [](const PlayFeed& f) { return walking(f) && f.nearCar; }, [](const PlayFeed& f) { return f.travel == Travel::Car; } },
    { "drive", L"At the wheel", L"{forward} drives, {back} brakes and then reverses, {jump} is the handbrake. {use} gets you out.", 7,
      [](const PlayFeed& f) { return f.travel == Travel::Car; }, nullptr },
    { "seat", L"From the driver's seat", L"{view} changes between the seat and the view from behind. {crouch} and {radioback} turn the radio.", 1,
      [](const PlayFeed& f) { return f.travel == Travel::Car && f.speedKmh > 20.0f; }, nullptr },
    { "parts", L"A better car", L"{parts} in a car that stands still shows its parts: what each would change, and what it costs.", 1,
      [](const PlayFeed& f) { return f.travel == Travel::Car && f.speedKmh < 1.0f; }, nullptr },
    { "hurtcar", L"That was hard", L"A hurt car pulls to one side and runs hot. Leave it before it burns.", 6,
      [](const PlayFeed& f) { return f.travel == Travel::Car && f.carHurt; }, nullptr },
    { "busstop", L"A bus stop", L"Wait here: the bus opens its doors for a few seconds, and {use} takes you aboard.", 4,
      [](const PlayFeed& f) { return walking(f) && f.nearBusStop; }, [](const PlayFeed& f) { return f.travel == Travel::Bus; } },
    { "onbus", L"On the bus", L"The next stop is written top left. {use} lets you off while the doors are open.", 7,
      [](const PlayFeed& f) { return f.travel == Travel::Bus; }, nullptr },
    { "station", L"A station", L"Up the stairs the trains stop on both sides. {use} by an open door takes you aboard.", 4,
      [](const PlayFeed& f) { return walking(f) && f.nearStation; }, [](const PlayFeed& f) { return f.travel == Travel::Train; } },
    { "ontrain", L"On the train", L"Stay on as long as you like. {use} lets you off while it stands at a platform.", 7,
      [](const PlayFeed& f) { return f.travel == Travel::Train; }, nullptr },
    { "cab", L"Too far to walk?", L"{cab} calls a cab. With a marker on the map it goes straight there.", 2,
      [](const PlayFeed& f) { return walking(f) && f.marker; }, [](const PlayFeed& f) { return f.travel == Travel::Cab; } },
    { "shop", L"A shop", L"Step up to the counter and press {use}. Every shop keeps its own hours.", 4,
      [](const PlayFeed& f) { return walking(f) && f.nearShop; }, nullptr },
    { "talk", L"Somebody to talk to", L"{talk} starts, and goes on to the next line. {second} is the other answer.", 5,
      [](const PlayFeed& f) { return walking(f) && f.nearTalk; }, [](const PlayFeed& f) { return f.talking; } },
    { "water", L"Water", L"You can swim. {walk} dives, {jump} brings you up. Mind the cold.", 3,
      [](const PlayFeed& f) { return f.travel == Travel::Swim || (walking(f) && f.nearWater); }, nullptr },
    { "ledge", L"Over it", L"{jump} in front of a wall or a fence climbs it.", 2,
      [](const PlayFeed& f) { return walking(f) && f.nearLedge; }, nullptr },
    { "stars", L"The police are looking", L"Get out of sight and stay there. Behind a door the stars go out much sooner.", 9,
      [](const PlayFeed& f) { return f.stars > 0; }, nullptr },
    { "gun", L"Armed", L"The right button aims, the left one shoots. {holster} puts the weapon away: people notice it.", 5,
      [](const PlayFeed& f) { return walking(f) && f.armed; }, nullptr },
    { "empty", L"Nothing left in it", L"{reload} reloads.", 8,
      [](const PlayFeed& f) { return walking(f) && f.armed && f.emptyGun; }, [](const PlayFeed& f) { return f.armed && !f.emptyGun; } },
    { "hurt", L"You are hurt", L"Rest mends a little. The hospital mends the rest: {talk} at the desk, for money.", 6,
      [](const PlayFeed& f) { return walking(f) && f.health < 45.0f; }, nullptr },
    { "hospital", L"The hospital", L"{talk} at the desk mends you. The less there is to mend, the less it costs.", 3,
      [](const PlayFeed& f) { return walking(f) && f.nearHospital && f.health < 95.0f; }, nullptr },
    { "garage", L"A garage", L"Drive in and press {garage} to leave the car. The same key on foot brings it out.", 4,
      [](const PlayFeed& f) { return f.nearGarage; }, nullptr },
    { "phone", L"The phone is ringing", L"{phone} answers.", 8,
      [](const PlayFeed& f) { return f.phoneRings; }, nullptr },
    { "trouble", L"Trouble on the street", L"You can walk past. Or step in, and whoever you help will not forget it.", 3,
      [](const PlayFeed& f) { return walking(f) && f.nearTrouble; }, nullptr },
};
constexpr int kCount = (int)(sizeof(kHints) / sizeof(kHints[0]));
constexpr float kFade = 0.25f;
constexpr float kReadLeast = 2.5f;       // seconds after which it counts as read
}

int hintCount() { return kCount; }
const HintDef& hintDef(int i) { return kHints[i]; }

void Hints::forget() {
    m_now = -1;
    m_age = m_shown = m_gap = m_calm = 0.0f;
    m_going = false;
    m_useful.assign((size_t)kCount, 0.0f);
    m_spent.assign((size_t)kCount, 0);
}
int Hints::spentCount() const { return (int)std::count(m_spent.begin(), m_spent.end(), (char)1); }

void Hints::update(const PlayFeed& f, bool on, float seconds) {
    const float dt = clampf(f.dt, 0.0f, 0.25f);
    m_calm = f.fighting ? 0.0f : m_calm + dt;
    const bool hush = !on || f.fighting || f.talking || f.away || f.busted || f.wasted;

    // Whoever does the thing unasked has no need of the hint.
    if (!f.away)
        for (int i = 0; i < kCount; ++i)
            if (!m_spent[(size_t)i] && kHints[i].learnt && kHints[i].learnt(f)) {
                m_spent[(size_t)i] = 1;
                if (i == m_now) m_going = true;
            }

    if (m_now >= 0) {
        m_age += dt;
        if (hush || m_age > seconds) m_going = true;
        if (m_age > kReadLeast) m_spent[(size_t)m_now] = 1;
        m_shown = clampf(m_shown + (m_going ? -dt : dt) / kFade, 0.0f, 1.0f);
        if (m_going && m_shown <= 0.0f) {
            m_now = -1;
            m_gap = kPause;
        }
        return;
    }
    m_gap = std::max(m_gap - dt, 0.0f);

    int best = -1;
    for (int i = 0; i < kCount; ++i) {
        float& t = m_useful[(size_t)i];
        t = !hush && kHints[i].when(f) ? t + dt : 0.0f;
        if (m_spent[(size_t)i] || t < kSettle) continue;
        if (best < 0 || kHints[i].weight > kHints[best].weight) best = i;
    }
    if (best < 0 || m_gap > 0.0f || m_calm < kCalm) return;
    m_now = best;
    m_age = m_shown = 0.0f;
    m_going = false;
}

std::string Hints::toText() const {
    std::string s = "person-hints " + std::to_string(kVersion) + "\n";
    for (int i = 0; i < kCount; ++i) if (m_spent[(size_t)i]) s += std::string("hint ") + kHints[i].key + "\n";
    return s;
}
bool Hints::fromText(const std::string& text, int* skipped) {
    int lost = 0;
    bool known = false;
    Hints got;
    for (const std::string& line : textLines(text)) {
        std::string rest;
        const std::string what = firstWord(line, rest);
        double v = 0;
        if (what.empty() || what[0] == '#') continue;
        if (what == "person-hints") { known = readNumber(rest, v) && v >= 1; continue; }
        if (!known) break;
        bool took = false;
        for (int i = 0; what == "hint" && i < kCount; ++i) if (rest == kHints[i].key) { got.m_spent[(size_t)i] = 1; took = true; }
        lost += !took;
    }
    if (skipped) *skipped = lost;
    if (known) *this = got;
    return known;
}

} // namespace pm
