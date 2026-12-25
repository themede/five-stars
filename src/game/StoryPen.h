// StoryPen.h - private to StoryScreen*.cpp and StoryNotebook.cpp: the jobs' pen, with
// ink for paper, letters as large as one likes and a small emblem for everybody.
#pragma once
#include "JobBoardPen.h"
#include "Story.h"

namespace pm {
namespace storyink {
const UiColor kSheet(0.90f, 0.87f, 0.79f), kNews(0.84f, 0.83f, 0.79f), kPrint(0.10f, 0.10f, 0.12f), kFaded(0.38f, 0.35f, 0.31f), kRule(0.62f, 0.66f, 0.72f, 0.6f);
}

class StoryPen : public JobPen {
public:
    StoryPen(DevUI& u, float w_, float h_, std::vector<JobMark>* t) : JobPen(u, w_, h_, t), m_marks(t) {}
    // On paper there is no shadow under the letters.
    void ink(float x, float y, const std::string& t, const UiColor& c);
    // Capitals drawn out of squares, `high` pixels tall. What the letters do not
    // have is left blank.
    static float largeWidth(const std::string& t, float high) { return t.empty() ? 0.0f : high / 7.0f * (6.0f * (float)t.size() - 1.0f); }
    void large(float x, float y, float high, const std::string& t, const UiColor& c);
    // As large as fits into `room`, at most `high`, broken into at most `most` lines.
    // Returns the height used; draws nothing when `dry`.
    float headline(float x, float y, float room, float high, int most, const std::string& t, const UiColor& c, bool centred, bool dry = false);
    void emblem(float x, float y, float size, StoryWho who);
    static UiColor colour(StoryWho who);
    void disc(float cx, float cy, float r, const UiColor& c);
    // A clock face with hands; `lit` from inside.
    void clock(float cx, float cy, float r, float hour, const UiColor& face, const UiColor& hands);
    // Lines at the spaces, '\n' kept.
    std::vector<std::string> lines(const std::string& t, float room) const;
private:
    std::vector<JobMark>* m_marks;
};

} // namespace pm
