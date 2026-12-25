// =============================================================================
//  TradeMatters.h - somebody wants a word.
//
//  Owning a thing means that people come about it: a man who insures windows against
//  being broken by him, an inspector with a torch, a landlord, a regular who is short
//  this week, a critic in the corner, the shop across the street. Each comes to the
//  place itself, says what they want and waits for an answer, a day or a few. What is
//  answered has its price, now or later, and most of them come back with it.
//
//  A matter is one function (TradeMatters*.cpp). It says who, what and which answers,
//  and what each answer does; it is run once to show it and once more to carry out the
//  answer, so that what is offered and what happens cannot drift apart:
//
//      void window(MatterPlay& p) {
//          p.who("Two polite men");
//          p.says("...");
//          p.answer("Pay them", dollars(12), [&] { p.note("racket", 1); p.ends("..."); });
//          p.silence([&] { ... });                  // nobody answered in time
//      }
//
//  What people remember is a note: a word and a number, about one business or about
//  everybody (firm 0). What is to come later is a follow-up with a day.
// =============================================================================
#pragma once
#include <functional>
#include <string>
#include <vector>
#include "TradeTown.h"

namespace pm {

class TradeMatters;

struct Matter {
    int id = 0, kind = 0, firm = 0;                    // firm: a business or a flat; 0: about the player
    int day = 0, until = 0;
    uint32_t seed = 1;
    int worker = 0;
    Cents sum = 0;                                     // whatever the kind keeps: a wage asked for, a debt
};
struct MatterAnswer { std::string text; Cents cost = 0; bool can = true; };
struct MatterCard {
    int id = 0, firm = 0, days = 0;                    // days left to answer
    std::string who, says;
    std::vector<MatterAnswer> answers;                 // 2..4
};

// One run of a matter's function.
class MatterPlay {
public:
    MatterPlay(TradeMatters& a, TradeTown& t, const Matter& m, int chosen) : all(a), town(t), matter(m), firm(t.firm(m.firm)), flat(t.flats.find(m.firm)), dice(m.seed), m_chosen(chosen) {}
    TradeMatters& all;
    TradeTown& town;
    const Matter matter;
    TradeFirm* firm;
    Flat* flat;
    TradeRand dice;                                    // the same in every run of this matter: for what is said and asked

    void who(const std::string& t) { card.who = t; }
    void says(const std::string& t) { card.says = t; }
    // `effect` runs when this one is chosen, after its cost is paid. A business pays out of its box, the player out of his own.
    void answer(const std::string& text, Cents cost, const std::function<void()>& effect);
    void silence(const std::function<void()>& effect) { if (m_chosen == -2) { did = true; effect(); } }
    void ends(const std::string& t) { result = t; }

    // ---- for the effects
    bool  luck(float chance);                          // the town's own dice: not known beforehand
    int   note(const char* key) const;                 // about this business
    void  note(const char* key, int value);
    int   city(const char* key) const;                 // about the player
    void  city(const char* key, int value);
    void  later(const char* kind, int days, Cents sum = 0, int worker = 0);
    void  fame(float d);
    void  sway(float to);                              // people kept away or drawn, forgotten in some days
    void  lose(Cents c, const std::string& what);      // whether it is there or not
    void  gain(Cents c, const std::string& what);
    void  mood(float d);                               // of all who work here
    Worker* worker() { return firm ? firm->worker(matter.worker) : nullptr; }
    Worker* best();                                    // hand and manner
    std::string place() const;                         // the name over the door
    std::string one(std::initializer_list<std::string> of) { return *(of.begin() + dice.dice((int)of.size())); }
    Cents about(Cents c);                              // a round sum near it, the same in every run

    MatterCard card;
    std::string result;
    bool did = false;
private:
    int m_chosen;                                      // -1: only to show; -2: too late
    int m_at = 0;
};

struct MatterKind {
    const char* key;
    unsigned firms;                                    // a bit for each FirmKind; kMatterFlat: about a flat
    float weight;                                      // how often it comes by itself; 0: only when called
    int   days;                                        // to answer
    int   rest;                                        // days until it can come to the same place again
    float (*fits)(const TradeTown&, const TradeMatters&, int firm);          // nullptr: always; times the weight
    void  (*play)(MatterPlay&);
};
constexpr unsigned kMatterFlat = 1u << 30, kMatterAll = (1u << kFirmKinds) - 1u;
constexpr unsigned kMatterFood = 1u << (int)FirmKind::Cart | 1u << (int)FirmKind::Bodega | 1u << (int)FirmKind::Bar;
constexpr unsigned kMatterHouse = kMatterAll & ~(1u << (int)FirmKind::Cart);

const std::vector<MatterKind>& matterKinds();
int matterByKey(const std::string& key);               // -1
// The parts it is put together from.
void mattersOfRackets(std::vector<MatterKind>& all);
void mattersOfOffice(std::vector<MatterKind>& all);    // inspectors, landlords, the city
void mattersOfCustom(std::vector<MatterKind>& all);    // regulars, critics
void mattersOfTrade(std::vector<MatterKind>& all);     // rivals, those who deliver
void mattersOfHands(std::vector<MatterKind>& all);     // those who work there
void mattersOfRooms(std::vector<MatterKind>& all);     // tenants

class TradeMatters {
public:
    static constexpr int kOpen = 6;                    // no more than so many want something at once
    void reset() { *this = TradeMatters(); }

    const std::vector<Matter>& open() const { return m_open; }
    const Matter* at(int firm) const;                  // the oldest that waits there
    MatterCard card(TradeTown& t, const Matter& m);
    // What comes of it; empty when that cannot be answered so.
    std::string answer(TradeTown& t, int id, int which);
    bool begin(TradeTown& t, const char* key, int firm, Cents sum = 0, int worker = 0);

    // Each midnight, after the town's own.
    void day(TradeTown& t);

    int  note(int firm, const char* key) const;
    void note(int firm, const char* key, int value);
    void later(int day, const char* kind, int firm, Cents sum, int worker) { if (m_later.size() < 60) m_later.push_back({ day, matterByKey(kind), firm, worker, sum }); }
    int  answered() const { return m_answered; }

    void save(TradeWriter& w) const;
    bool take(TradeReader& r);

private:
    struct Note { int firm; std::string key; int value; };
    struct Later { int day, kind, firm, worker; Cents sum; };
    std::vector<Matter> m_open;
    std::vector<Note> m_notes;
    std::vector<Later> m_later;
    int m_next = 1, m_answered = 0, m_quiet = 0;       // days since the last one came
};

} // namespace pm
