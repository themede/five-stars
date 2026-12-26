// =============================================================================
//  SoulTalk.h - what is said in the street by those who live here, and to the player.
//
//  Two stop for each other. How it goes between them has been settled already by who
//  they are (Souls::speak); here one hears it. What they tell each other they really tell:
//  whoever stands beside them long enough learns what they have learnt, and the one who
//  was told goes on and tells it with the player listening or not.
//
//      SoulTalk          who speaks now, and the plates over their heads
//        .cpp            two who stand together, one alone, one on the telephone, one
//                        who is asked by an officer, one who sees the player come
//        You             the player's own talk: what there is to ask, and what they answer
//
//      each frame:  talk.update(feed, dt);
//                   for (t : talk.speech()) chatScreen.also.push_back(t);
//
//  Three voices at once, those near the player and before him first.
// =============================================================================
#pragma once
#include <deque>
#include <string>
#include <vector>
#include "Chatter.h"
#include "ChatterScreen.h"
#include "SoulCity.h"
#include "SoulSay.h"

namespace pm {

struct SoulTalkFeed {
    double seconds = 0.0;
    Vec3   player, look = Vec3(0, 0, 1);
    bool   afoot = true, quiet = false, talkative = true;
    float  hour = 12.0f, rain = 0.0f, snow = 0.0f, degrees = 15.0f;
    int    cash = 0;                     // what he has on him
};

class SoulTalk : public ChatOther {
public:
    void init(SoulCity& city, uint32_t seed = 0x7A1Cu);
    void update(const SoulTalkFeed& f, float dt);
    const std::vector<ChatSpeech>& speech() const { return m_speech; }
    void officer(const SoulCity::Statement& s);              // one has told the police something: one hears what

    // ---- the player's talk: for ChatterScreen ----
    bool has(uint32_t key) const override;
    void open(uint32_t key) override;
    bool on() const override { return m_you.soul >= 0; }
    std::string title() const override;
    std::vector<std::string> rows() const override;
    ChatOtherDoes choose(int row) override;
    bool back() override;                // a page further up; false: there is none
    void close(bool bye) override;
    bool busy() const override { return !m_you.say.empty(); }
    int  takeCash() { const int c = m_cash; m_cash = 0; return c; }                        // given away, dollars
    int  partner() const { return m_you.soul; }

    // Somebody says so, now or in a moment, whatever the others are at: for SoulCrowd and SoulJudge.
    void still(int soul) { for (Lately& l : m_solo) if (l.soul == soul) { l.at = m_f.seconds; return; } m_solo.push_back({ soul, m_f.seconds }); }     // no muttering for a while
    void aloud(int soul, const std::string& text, ChatTone tone, float carry, float later);
    std::string didToYou(const char* did, bool third) const; // "helped me", as said to him or of him

    SoulSay say;
    struct Counts { int talks = 0, rows = 0, solo = 0, phones = 0, hails = 0, lines = 0, told = 0, yours = 0; } counts;
    static constexpr float kHear = 15.0f;

    // The whole of a talk between two at once, for the page and the tests.
    std::vector<std::string> script(int a, int b, float seconds);

private:
    enum class Move : uint8_t { Say = 0, Tell, React };
    struct Turn { int who; std::string text; ChatTone tone = ChatTone::Plain; };
    struct Two {
        int a = -1, b = -1;
        bool phone = false;              // b is at the other end, and is not heard
        double next = 0.0, end = 0.0;
        std::deque<Turn> turns;
        int  topics = 0, had = 0;        // had: bits of what has been spoken of
        uint64_t tales = 0;              // ... and of the kinds of news
        bool row = false, closed = false, together = false, nook = false;                  // together: they came together, and neither greet nor part
        Souls::Chat how;
        bool over = false;
    };
    float roll() { m_rng ^= m_rng << 13; m_rng ^= m_rng >> 17; m_rng ^= m_rng << 5; return (float)(m_rng >> 8) / 16777216.0f; }
    SoulCtx ctx(int me, int you) const { SoulCtx c; c.me = me; c.you = you; return c; }
    void put(Two& t, int who, const std::string& s, ChatTone tone = ChatTone::Plain) { if (!s.empty()) t.turns.push_back({ who, s, tone }); }
    void line(Two& t, int who, SoulOn on, const SoulCtx& c, ChatTone tone = ChatTone::Plain) { put(t, who, say.line(on, c), tone); }
    void begin(Two& t);
    bool topic(Two& t);                  // something else to speak of; false: nothing
    void news(Two& t, int from, int to, int belief);
    void row(Two& t);
    void close(Two& t);
    std::string isHow(int me, int you, bool last);           // last: does not ask back
    void speak(int soul, const std::string& text, ChatTone tone, float carry = 14.0f);
    void pairs();
    void alone();
    void hail(const SoulNear& n);
    int  voices() const;
    bool quietAbout(int soul) const;
    SoulSeen seenNow() const;
    // --- SoulTalkYou.cpp
    enum class Row : uint8_t { How = 0, Off, News, Name, About, Saw, Sorry, Praise, Insult, Way, Give, GiveMore, Topic, Work, Home, Kin, Me, Place, Back, Bye };
    struct Item { Row row; std::string text; int arg = -1; };
    struct You {
        int soul = -1;
        int page = 0;
        int asked = 0, news = 0;         // how often, and how much they have told
        double next = 0.0;
        std::deque<std::string> say;
        std::vector<Item> items;
        std::vector<int> people, places; // spoken of: one can ask after them
        std::vector<int> told;           // the roots of what he has been told
        int  hadNews = 0;                // beliefs told, as bits
        bool named = false, sorry = false;
    } m_you;
    void items();
    void answer(SoulOn on, const SoulCtx& c) { const std::string s = say.line(on, c); if (!s.empty()) m_you.say.push_back(s); }
    float open_() const;                 // how much they would tell him, 0..1
    void about(const SoulBelief& b, bool lead);
    void spokenOf(const SoulFact& f);

    SoulCity* m_city = nullptr;
    SoulTalkFeed m_f;
    uint32_t m_rng = 1;
    std::vector<ChatSpeech> m_speech;
    std::vector<Two> m_two;
    struct Lately { int soul; double at; };
    std::vector<Lately> m_solo, m_hailed;
    struct Later { double at; int soul; std::string text; ChatTone tone; float carry; };
    std::vector<Later> m_later;
    double m_nextAlone = 0.0, m_nextHail = 0.0;
    size_t m_met = 0;
    int    m_cash = 0;
};

} // namespace pm
