// TaskLook.h - private to StoryScreen.cpp and TalesScreen.cpp: a StoryState as the shared
// card and the shared speech of Look.h.
#pragma once
#include "Look.h"
#include "JobBoardPen.h"
#include "Story.h"

namespace pm {
namespace look {

inline TaskCard taskOf(const StoryState& m) {
    const bool failed = m.phase == StoryPhase::Failed;
    TaskCard t;
    t.title = say(widen(m.title));
    t.head = say(widen(m.objective));
    t.body = failed ? say(L"Back to:") + L" " + say(widen(m.detail)) : say(widen(m.detail));
    if (failed) { t.accent = kBad; t.headInk = kBad; }
    if (m.timeLeft >= 0.0f && !failed) {
        t.clock = widen(jobClock(m.timeLeft));
        t.hurry = m.timeLeft < std::max(0.2f * m.timeFull, 10.0f);
    }
    if (m.bar >= 0.0f && !failed) {
        const bool well = m.barBad ? m.bar < 0.4f : m.bar > 0.5f, badly = m.barBad ? m.bar > 0.75f : m.bar < 0.25f;
        t.meter = m.bar;
        t.meterOf = say(widen(m.barOf));
        t.meterInk = badly ? kBad : well ? kGood : kLamp;
    }
    t.hold = m.hold;
    t.steps = m.steps;
    t.step = m.step;
    return t;
}

inline Speech speechOf(const StoryState& m, const UiColor& colour) {
    Speech t;
    t.who = say(widen(m.speaker));
    t.colour = colour;
    t.line = say(widen(m.line));
    t.share = m.line.empty() ? 1.0f : (float)m.shown / (float)m.line.size();
    t.passing = m.over;
    for (const auto& o : m.options) t.answers.push_back(say(widen(o)));
    return t;
}

} // namespace look
} // namespace pm
