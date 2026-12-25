// =============================================================================
//  SoulKnow.h - what they know, what they think they know, and how it gets about.
//
//  Something happens once. Those who were there know it; whoever they tell knows it less
//  surely; and with every mouth it may change: the sum grows, the name is another's, a
//  quarrel becomes a fight. So a piece of news is a small tree: the thing itself, and what
//  has been made of it. Somebody believes one branch of it at a time, and gives it up for
//  a better one when somebody they trust more, or who was there, says otherwise.
//
//      SoulFact      a thing said: what, who, to whom, where, when, how bad; and out of which
//                    other saying it was made
//      SoulBelief    somebody's hold on one: how sure, from whom, seen or told, how much they
//                    are bursting to tell it
//      SoulKnow      the facts, everybody's beliefs, the telling
//        .cpp        facts and beliefs, the save
//        Tell        who tells whom what, and what becomes of it on the way
//        Source      where news comes from: the lives of the souls, the street, the radio
//        Effect      what it does to whoever believes it
//
//  Nobody has news of everything: a dozen things at the most, the stalest first to go.
//  Hours since the midnight before day 0, as in Soul.h.
// =============================================================================
#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "Soul.h"

namespace pm {

constexpr int kSoulStranger = -3;        // somebody; one does not know who

enum class SoulTale : uint8_t {
    // between people
    Quarrel = 0, MadeUp, Pair, Parted, Wed, Affair, StoodUp, Fired, Hired, Raise, Debt, Broke, Ill, Moved, Birthday, Party, Kind, Crook, Drinks,
    // places
    Shut, Sold, GoodFood, BadFood, Danger,
    // the street
    Fight, Shot, Killed, Crash, Fire, Theft, Damage, Threat, Reckless, Hurt, Rescue, Arrest, Event, Count
};
constexpr int kSoulTales = (int)SoulTale::Count;
struct SoulTaleInfo {
    const char* key;                     // for the page
    float       good;                    // -1 .. 1: what it says for whoever it is about
    float       juicy;                   // how glad one is to have it to tell
    float       days;                    // until half of the zest is gone
    SoulTale    worse;                   // what it becomes when it is blown up; itself: nothing
    bool        street;                  // concerns everybody, whoever it was
};
const SoulTaleInfo& soulTaleInfo(SoulTale t);

// How somebody looked who has no name: what is remembered of it.
struct SoulLooks {
    int8_t coat = -2;                    // -2 unknown, -1 what he came in, 0..11 the player's coats
    int8_t paint = -1;                   // of his car, 0..7
    bool   armed = false;
    bool any() const { return coat > -2 || paint >= 0; }
};

struct SoulFact {
    SoulTale tale = SoulTale::Quarrel;
    int      root = -1, out = -1;        // the thing itself, and the saying this one was made from; itself: -1
    int      who = kSoulNobody, whom = kSoulNobody, place = -1;
    double   at = 0.0;
    float    size = 0.3f;                // 0 hardly worth it .. 1 the talk of the town
    float    amount = 0.0f;              // dollars, dead, hours
    SoulLooks looks;                     // when it was the player, or a stranger
    enum Wrong : uint8_t { Who = 1, Whom = 2, Place = 4, Size = 8, Tale_ = 16, Made = 32, Looks = 64 };
    uint8_t  wrong = 0;                  // what is not as it was; Made: there is nothing in it at all
    int      heads = 0;                  // how many hold it now
    int      ever = 0;                   // ... and have held it
    int      branches = 0;               // sayings made out of it
};

struct SoulBelief {
    int      fact = -1;
    float    sure = 0.5f;                // 0..1
    int      from = kSoulNobody;         // who said so; nobody: seen, or the radio
    uint8_t  hands = 0;                  // 0 with their own eyes, 1 told, 2 told by somebody who was told
    uint8_t  told = 0;                   // to how many
    double   at = 0.0;                   // when they learnt it
    float    heat = 0.5f;                // how much they want to tell it, at `at`
};

class SoulKnow : public SoulLore {
public:
    void init(Souls& souls, uint32_t seed = 0x2B0Bu);
    void update();                       // each frame, after souls.update

    // ---- where news comes from ----
    // Something seen: the fact is made once, by whoever says so first; the others get it with see().
    int  fact(SoulTale t, int who, int whom, int place, float size, float amount = 0.0f, const SoulLooks* looks = nullptr);
    void see(int soul, int fact, float sure);
    // The radio, the paper: one in so many hears of it in the next hours.
    void broadcast(int fact, float share, float sure = 0.75f);

    // ---- looking in ----
    const SoulFact& fact(int i) const { return m_facts[(size_t)i]; }
    bool   is(int fact) const { return fact >= 0 && fact < (int)m_facts.size() && m_facts[(size_t)fact].root >= 0; }
    const std::vector<SoulFact>& facts() const { return m_facts; }
    const std::vector<SoulBelief>& of(int soul) const { return m_of[(size_t)soul]; }
    const SoulBelief* holds(int soul, int root) const;               // any branch of it
    const SoulBelief* about(int soul, int who) const;                // the weightiest thing they believe of somebody
    float  heat(const SoulBelief& b) const;                          // ... that is left of it now
    float  shuns(int soul, int place) const override;
    std::string line(int soul, const SoulBelief& b) const;           // for the page: "Tara quarrelled with Tony (told by Ann, 60 %)"

    // ---- telling ----
    // What a would tell b now: -1 nothing. An index into of(a).
    int   choice(int a, int b, uint64_t not_ = 0) const;             // not_: kinds of news to leave out, as bits
    // a tells b so: what b has made of it. The fact that was heard may be another than the one that was meant.
    struct Told { int fact = -1; bool news = false, doubted = false, corrected = false; float sure = 0.0f; };
    Told  tell(int a, int b, int belief);
    void  chat(int a, int b, float hours, float warmth);             // all that passes between two who stand together
    void  drop(int soul, int fact);

    // Those who have news of the player, for SoulYou: which soul, and which belief. Taken once.
    struct OfYou { int soul; int fact; float sure; bool seen; int from; };
    bool  takeOfYou(OfYou& o);

    std::string save() const;            // only what is said of the player and what is new and big: the rest is stale by tomorrow
    bool  load(const std::string& text, double shift = 0.0);

    static constexpr int kMost = 12;     // beliefs in one head
    struct Counts { long long facts = 0, told = 0, news = 0, bent = 0, doubted = 0, corrected = 0, made = 0, forgotten = 0, shunned = 0, wishes = 0, jealous = 0, cleared = 0; } counts;

private:
    int   fresh(const SoulFact& f);
    void  hold(int soul, int fact, float sure, int from, uint8_t hands, float heat);
    void  release(int fact);
    int   root(int fact) const { return m_facts[(size_t)fact].root; }
    // --- SoulKnowTell.cpp
    int   bend(int fact, int teller, int hearer, const SoulBelief& b);
    int   makeUp(int teller, int about);
    int   mistakes(int who, int teller, uint32_t n) const;           // somebody one might take for them
    float interest(int a, int b, const SoulBelief& k) const;
    // --- SoulKnowSource.cpp
    void  lives();
    void  talks();
    void  onAir();
    // --- SoulKnowEffect.cpp
    void  sinksIn(int soul, const SoulBelief& b, bool news);
    float valence(const SoulFact& f) const { return soulTaleInfo(f.tale).good * (0.4f + 0.6f * f.size); }
    float roll() { m_rng ^= m_rng << 13; m_rng ^= m_rng >> 17; m_rng ^= m_rng << 5; return (float)(m_rng >> 8) / 16777216.0f; }

    Souls* m_souls = nullptr;
    uint32_t m_rng = 1;
    std::vector<SoulFact> m_facts;
    std::vector<int>      m_free;
    std::vector<std::vector<SoulBelief>> m_of;
    struct Air { int fact; float left, sure; };                      // left: how many are still to hear it
    std::vector<Air>      m_air;
    std::vector<int>      m_said[4];                                 // by place: what is said of it, Shut to BadFood
    std::vector<OfYou>    m_you;
    size_t m_news = 0, m_talked = 0;
    int    m_day = -1;
    size_t m_sweep = 0;
};

} // namespace pm
