// =============================================================================
//  StoryScreen.h - the screens of the story. See Story.h.
//
//      in play       a panel at the right in the look of the jobs: what to do, the
//                    clock, what is at stake; what is said, over the lower edge,
//                    written out at reading speed; answers, by key or by mouse;
//                    the card of a new chapter
//      a paper       a letter, a front page, a photograph, a ledger, held up to the eye
//      the notebook  the case so far, people met, clues, papers, strangers
//
//  Like JobBoard, laid out and answered in one call a frame: the rectangle that is
//  drawn is the one that is clicked. All text is ASCII, all sizes follow the font.
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include "../render/DevUI.h"
#include "JobBoard.h"
#include "Story.h"

namespace pm {

class StoryPen;

struct StoryScreenInput {
    DevUIInput ui;                // mouse, wheel, arrows, Enter
    bool nextPage = false;        // Tab
    bool back = false;            // Esc
};

class StoryScreen {
public:
    enum class Page : int { Case = 0, People, Clues, Papers, Strangers, Count };

    void open(Page p = Page::Case);
    void close() { m_open = false; }
    // The notebook or a paper is up: the player stands still, and the story waits
    // (StoryFeed::away).
    bool isOpen() const { return m_open || !m_paper.empty(); }
    Page page() const { return m_page; }
    void showPaper(const std::string& key) { m_paper = key; }

    // The notebook or the paper, while one is up.
    void frame(DevUI& ui, Story& s, const StoryScreenInput& in, float w, float h, float dt);

    // In play, every frame nothing else covers the screen. `top` is the first free
    // pixel at the right edge. Takes from the story what is to be shown once: papers,
    // cards, a mission done. The answer clicked on, 0..2, for StoryFeed::choice; or -1.
    // `panel` false leaves out the panel, for as long as a job has that place.
    int play(DevUI& ui, Story& s, const StoryScreenInput& in, float w, float h, float top, float dt, bool panel = true);
    bool cardUp() const { return m_cardLeft > 0.0f; }
    // The same from a state by itself: the panel, or what is being said.
    int draw(DevUI& ui, const StoryState& m, const StoryScreenInput& in, float w, float h, float top, bool panel = true);

    // Keys as the player knows them, for the hints. Set once.
    std::string keyUse = "E", keyNext = "Enter", keySkip = "Q", keyGiveUp = "X", keyBook = "/";

    std::vector<JobMark>* trace = nullptr;

private:
    int  shown(StoryPen& p, const StoryState& m, const StoryScreenInput& in, float top, bool withPanel);
    void panel(StoryPen& p, const StoryState& m, float top);
    void ended(StoryPen& p, float top);
    int  talk(StoryPen& p, const StoryState& m, const StoryScreenInput& in);
    void card(StoryPen& p);
    void paper(StoryPen& p, const StoryPaper& s);
    void picture(StoryPen& p, const StoryPaper& s, float x, float y, float w, float h);
    // The pages of the notebook, in StoryNotebook.cpp.
    struct Area { float x, y, w, h; };
    void theCase(StoryPen& p, Story& s, const StoryScreenInput& in, const Area& a);
    void people(StoryPen& p, const Story& s, const StoryScreenInput& in, const Area& a);
    void clues(StoryPen& p, const Story& s, const StoryScreenInput& in, const Area& a);
    void papers(StoryPen& p, const Story& s, const StoryScreenInput& in, const Area& a);
    // A list down the left; true when the one picked is asked for.
    bool list(StoryPen& p, const StoryScreenInput& in, const Area& a, const std::vector<std::string>& rows, const std::vector<std::string>& tails);
    struct Note { std::string text; int tone; };          // 0 plain, 1 a heading, 2 dim
    void notes(StoryPen& p, const StoryScreenInput& in, const Area& a, const std::vector<Note>& all, bool arrows = false);

    bool  m_open = false;
    Page  m_page = Page::Case;
    int   m_pick = 0, m_first = 0;                // the row picked, and the first one shown
    int   m_scroll = 0;                           // lines the notes are moved up by
    float m_mx = -1.0f, m_my = -1.0f;
    std::string m_paper;                          // held up to the eye
    float m_paperTime = 0.0f;
    int   m_card = 0;
    float m_cardLeft = 0.0f;
    float m_endedLeft = 0.0f, m_noteLeft = 0.0f;
    std::string m_endedText, m_endedPay, m_note;
};

} // namespace pm
