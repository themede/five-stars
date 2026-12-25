// =============================================================================
//  TalesScreen.h - the screens of the side stories. See Tales.h.
//
//      in play       the panel at the right, what is said over the lower edge, the
//                    answers, the temper of a quarrel, the small work for the hands,
//                    a message on the handset, the card of a tale begun or ended
//      a paper       a letter, a front page, a poster, a ledger, music, a photograph
//      the book      the twelve tales, the notes, the people, papers and messages
//
//  Like StoryScreen, and with its pen: laid out and answered in one call a frame, the
//  rectangle that is drawn is the one that is clicked. All text is ASCII.
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include "StoryScreen.h"
#include "Tales.h"

namespace pm {

class TaleScreen {
public:
    enum class Page : int { Tales = 0, Notes, People, Papers, Messages, Count };

    // At the tale in hand or marked, if there is one.
    void open(const Tales& s, Page p = Page::Tales);
    void close() { m_open = false; }
    // The book or a paper is up: the player stands still, the tales wait (TaleFeed::away).
    bool isOpen() const { return m_open || m_paper; }
    Page page() const { return m_page; }
    void showPaper(const TalePaper* p) { m_paper = p; m_paperTime = 0.0f; }
    void showCard(const TaleCard& c) { m_card = c; m_cardLeft = kCard; }
    void showMessage(const Tale& from, const TaleMessage& t);

    // The book or the paper, while one is up.
    void frame(DevUI& ui, Tales& s, const StoryScreenInput& in, float w, float h, float dt);
    // In play, every frame nothing else covers the screen. Takes from the tales what is
    // shown once. The answer clicked on, 0..2, for TaleFeed::choice; or -1. `panel` false
    // leaves out the panel, for as long as a job or the story has that place.
    int play(DevUI& ui, Tales& s, const StoryScreenInput& in, float w, float h, float top, float dt, bool panel = true);
    // The same from a state by itself.
    int draw(DevUI& ui, const TaleState& m, const StoryScreenInput& in, float w, float h, float top, bool panel = true);
    bool cardUp() const { return m_cardLeft > 0.0f; }
    bool messageUp() const { return m_mailLeft > 0.0f; }

    // Keys as the player knows them, for the hints. Set once.
    std::string keyUse = "E", keyNext = "Enter", keySkip = "Q", keyGiveUp = "X", keyBook = "-";
    std::vector<JobMark>* trace = nullptr;

private:
    static constexpr float kCard = 7.0f;
    struct Area { float x, y, w, h; };
    struct Note { std::string text; int tone; };          // 0 plain, 1 a heading, 2 dim
    struct Mail { std::string from, text; };

    int   shown(StoryPen& p, const TaleState& m, const StoryScreenInput& in, float top, bool withPanel);
    float panel(StoryPen& p, const TaleState& m, float top);              // where it ends
    float ended(StoryPen& p, float top);
    void  mail(StoryPen& p, float top);
    int   talk(StoryPen& p, const TaleState& m, const StoryScreenInput& in);
    void  hands(StoryPen& p, const TaleHandView& v);
    void  card(StoryPen& p);
    void  face(StoryPen& p, float x, float y, float size, const std::string& name, const Vec3& colour);

    // In TalesPapers.cpp.
    void paper(StoryPen& p, const TalePaper& s);
    void picture(StoryPen& p, TalePicture what, float x, float y, float w, float h, const Vec3& ink);

    // The pages of the book, in TalesNotebook.cpp.
    void tales(StoryPen& p, Tales& s, const StoryScreenInput& in, const Area& a);
    void pages(StoryPen& p, const Tales& s, const StoryScreenInput& in, const Area& a);
    void people(StoryPen& p, const Tales& s, const StoryScreenInput& in, const Area& a);
    void papers(StoryPen& p, const Tales& s, const StoryScreenInput& in, const Area& a);
    void messages(StoryPen& p, const Tales& s, const StoryScreenInput& in, const Area& a);
    bool list(StoryPen& p, const StoryScreenInput& in, const Area& a, const std::vector<std::string>& rows, const std::vector<std::string>& tails);
    void notes(StoryPen& p, const StoryScreenInput& in, const Area& a, const std::vector<Note>& all, bool arrows = false);

    bool  m_open = false;
    Page  m_page = Page::Tales;
    int   m_pick = 0, m_first = 0, m_scroll = 0, m_picked = -1;
    const TalePaper* m_paper = nullptr;
    float m_paperTime = 0.0f;
    TaleCard m_card;
    float m_cardLeft = 0.0f, m_endedLeft = 0.0f, m_noteLeft = 0.0f, m_mailLeft = 0.0f;
    std::string m_endedText, m_endedPay, m_note;
    std::vector<Mail> m_mails;                            // the first of them is on the screen
};

} // namespace pm
