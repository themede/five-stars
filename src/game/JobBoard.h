// =============================================================================
//  JobBoard.h - the screens of the work in the city. See Jobs.h.
//
//      the board     work of the day by kind, with a map of where it goes; the
//                    journal of every kind; records and the hidden tiles
//      the summary   what a job that has just ended came to
//      in play       a small panel at the right: what to do, the clock, the pay;
//                    under it the tour's question or the card table
//
//  The board is laid out and answered in one call a frame: the same rectangle that
//  is drawn is the one that is clicked. It asks JobCenter to take or give up a job
//  and nothing else. All text is ASCII, all sizes follow the font.
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include "../render/DevUI.h"
#include "Jobs.h"

namespace pm {

class JobPen;

struct JobBoardInput {
    DevUIInput ui;                    // mouse, wheel, arrows, Enter
    bool nextPage = false;            // Tab
    bool back = false;                // Esc
    bool giveUp = false;              // X; asks once more before it does it
};
enum class JobBoardAct : int { None = 0, Took, Refused, GaveUp, Closed };

// What was drawn, for a test that looks for things off the screen or on top of
// each other. A shadow under a text is not written down.
struct JobMark {
    enum What { Fill = 0, Edge, Line, Text } what = Fill;
    float x0 = 0, y0 = 0, x1 = 0, y1 = 0;         // a line from end to end, the rest corner to corner
    UiColor color;
    float thick = 1.0f;
    std::wstring s;
};

class JobBoard {
public:
    enum class Page : int { Offers = 0, Journal, Records, Count };

    void open(Page p = Page::Offers);
    void close() { m_open = false; }
    bool isOpen() const { return m_open; }        // the player stands still meanwhile
    Page page() const { return m_page; }

    // The board, while it is open: reads the input, draws, says what happened.
    JobBoardAct frame(DevUI& ui, JobCenter& c, const JobBoardInput& in, float w, float h, float dt);

    // In play, every frame the board is not open. `top` is the first free pixel at
    // the right edge, under the money. Shows the summary by itself when a job ends;
    // `dismiss` is Enter, which puts it away early.
    void play(DevUI& ui, JobCenter& c, float w, float h, float top, float dt, bool dismiss);
    bool summaryUp() const { return m_summary > 0.0f; }

    // Keys as the player knows them, for the hints. Set once.
    std::string keyUse = "E", keyNext = "N", keyBoard = "J";

    std::vector<JobMark>* trace = nullptr;

private:
    void offers(JobPen& p, JobCenter& c, const JobBoardInput& in, JobBoardAct& act);
    void journal(JobPen& p, const JobCenter& c);
    void records(JobPen& p, const JobCenter& c, const JobBoardInput& in);
    void route(JobPen& p, const JobCenter& c, const JobOffer& o, float x, float y, float w, float h);
    void working(JobPen& p, const JobCenter& c, float top, float dt);
    void table(JobPen& p, const JobState& s);
    void question(JobPen& p, const JobState& s);
    void summary(JobPen& p, const JobCenter& c);
    std::string keys(std::string s) const;        // "next key" becomes the key

    bool  m_open = false;
    Page  m_page = Page::Offers;
    int   m_kind = 0, m_pick = 0;
    float m_mx = -1.0f, m_my = -1.0f;             // the mouse a frame ago: only moving it picks
    float m_sure = 0.0f;                          // seconds left to confirm giving up
    float m_told = 0.0f;                          // and to read why not
    std::string m_why;
    // The way of the offer that is shown, worked out once.
    uint32_t m_routeOf = 0;
    int   m_routeKind = -1;
    std::vector<std::vector<Vec3>> m_legs;
    float m_summary = 0.0f, m_note = 0.0f;
    std::string m_noteText;
};

} // namespace pm
