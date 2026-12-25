// =============================================================================
//  Hints.h - one line about a thing, the first time it matters.
//
//  A hint is a row: when it is useful, what it says, and when it has done its work.
//  It waits for a calm moment, comes alone, and is spent once it has been on the
//  screen long enough to read or the player has done what it says. One that a fight
//  cut short comes again another time. What was spent is kept with the journal.
//
//  The feed is the journal's (PlayFeed). Pictures: PauseMenuDraw.cpp.
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include "Journal.h"

namespace pm {

struct HintDef {
    const char*    key;
    const wchar_t* title;
    const wchar_t* text;                         // {use} and its like: Settings::withKeys
    int            weight;                       // of two at once the heavier is said
    bool         (*when)(const PlayFeed&);
    bool         (*learnt)(const PlayFeed&);     // null: only time will tell
};
int            hintCount();
const HintDef& hintDef(int i);

class Hints {
public:
    static constexpr int   kVersion = 1;
    static constexpr float kPause = 14.0f;       // seconds between two hints
    static constexpr float kSettle = 0.7f;       // how long a thing has to stay useful first
    static constexpr float kCalm = 4.0f;         // seconds after a fight

    Hints() { forget(); }
    void forget();                               // all of them may come again

    // `on`: the switch in the settings. `seconds`: how long one stays.
    void update(const PlayFeed& f, bool on, float seconds);

    // The one on the screen, or -1; shown 0..1, fading in and out.
    int  current(float& shown) const { shown = m_shown; return m_shown > 0.0f ? m_now : -1; }
    bool spent(int i) const { return m_spent[(size_t)i] != 0; }
    int  spentCount() const;

    std::string toText() const;
    bool        fromText(const std::string& text, int* skipped = nullptr);

private:
    int   m_now = -1;
    float m_age = 0.0f, m_shown = 0.0f, m_gap = 0.0f, m_calm = 0.0f;
    bool  m_going = false;
    std::vector<float> m_useful;                 // seconds each has been useful on end
    std::vector<char>  m_spent;
};

// Is one of the stops (CityFleet::lines()) within r of p?
template <class Fleet> bool nearBusStop(const Fleet& fleet, const Vec3& p, float r = 14.0f) {
    for (const auto& line : fleet.lines())
        for (const auto& stop : line.stops) if (lengthXZ(stop.at - p) < r) return true;
    return false;
}

} // namespace pm
