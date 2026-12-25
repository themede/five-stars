// =============================================================================
//  TradeDesk.h - the page one sits down to: a business and its figures, a flat, the bank's
//  counter, the room of the auction house.
//
//  It shows what Trade knows and passes on what is pressed; it decides nothing. Each page
//  is laid out from the window's size and the height of a line, and a button is drawn and
//  asked in one call, so that what lights up is what is done. Mouse, or the arrow keys
//  and Enter: the arrows go to the nearest button on that side.
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include "JobBoardPen.h"
#include "Trade.h"

namespace pm {

class TradeDesk {
public:
    void open(TradePlace what, int site, Trade& t);
    void close(Trade& t);
    bool isOpen() const { return m_what != TradePlace::None; }
    TradePlace what() const { return m_what; }
    int  site() const { return m_site; }
    void frame(DevUI& ui, Trade& t, const DevUIInput& in, float w, float h, float dt);
    bool leaves() { const bool l = m_leave; m_leave = false; return l; }              // the button at the bottom

    // For a test: what was drawn, and where the buttons are.
    struct Box { float x, y, w, h; std::string text; bool can; };
    const std::vector<Box>& buttons() const { return m_boxes; }
    std::vector<JobMark>* trace = nullptr;
    int  tab() const { return m_tab; }
    void tab(int i) { m_tab = i; m_top = 0; }
    int  tabs(const Trade& t) const;
    const std::string& said() const { return m_said; }

private:
    struct Frame;                                      // of one frame: pen, input, where the body is
    void sale(Frame& f), overview(Frame& f), goods(Frame& f), people(Frame& f), fittings(Frame& f), contracts(Frame& f), books(Frame& f), letters(Frame& f);
    void flat(Frame& f);
    void account(Frame& f), loans(Frame& f), tax(Frame& f);
    void room(Frame& f), curios(Frame& f);
    void chart(Frame& f, float x, float y, float w, float h, const float* v, int n, const std::string& title);
    void say(bool good, const std::string& t) { m_said = t; m_good = good; m_age = 0; }

    TradePlace m_what = TradePlace::None;
    int   m_site = 0, m_tab = 0, m_top = 0, m_pick = 0, m_loan = 0, m_share = 0, m_amount = 2;
    bool  m_leave = false, m_good = false, m_sure = false;
    float m_age = 99, m_mx = -1, m_my = -1;
    int   m_focus = 0;
    bool  m_keys = false;                              // the arrows were used last, not the mouse
    TradeHaggle m_talk;
    std::string m_said;
    std::vector<Box> m_boxes;
};

} // namespace pm
