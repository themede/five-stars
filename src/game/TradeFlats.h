// =============================================================================
//  TradeFlats.h - flats that are let to somebody.
//
//  A flat brings its rent every Sunday, or it does not; it depends on who lives there.
//  Three people come to look when it stands empty. Each says what they do and what
//  they would pay, and something can be seen of what they are like; the rest comes out
//  with the months. A tenant has a purse of his own that goes up and down, and a
//  patience for what is broken. Rooms wear, pipes burst, and a flat that is looked
//  after can ask for more.
//
//  Putting somebody out takes notice, and is talked about on the stairs.
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include "TradeKit.h"

namespace pm {

class TradeBank;
class TradeTax;
struct FlatSite;

enum class TenantKind : int { Clerk = 0, Student, Sax, Widow, Family, Cook, Painter, Gambler, Nurse, Actor, Cats, Boxer, Professor, Smuggler, Baker, Count };
constexpr int kTenantKinds = (int)TenantKind::Count;
struct TenantInfo {
    const char* key; const char* what; const char* says;     // what they do; what they say at the door
    float pays, steady;                                // how gladly, and how regular their money is
    float noise, care;                                 // to the neighbours; of the flat
    float asks;                                        // against the rent asked: what they offer
    const char* known;                                 // what comes out later
};
const TenantInfo& tenantInfo(TenantKind k);

struct Tenant {
    uint32_t seed = 0;                                 // 0: nobody
    TenantKind kind = TenantKind::Clerk;
    Cents offer = 0;                                   // a week
    float purse = 1.0f, mood = .7f;                    // of what they need; of the landlord
    int   since = 0, behind = 0;                       // the day they moved in; weeks owed
    std::string name() const;
};
struct FlatWord { int flat = 0; bool bad = false; std::string text; };
enum class FlatFault : int { None = 0, Tap, Boiler, Window, Wires, Roof, Mice, Count };
const char* flatFaultName(FlatFault f);
Cents flatFaultCost(FlatFault f, int rooms);

struct Flat {
    int    id = 0, since = 0;
    Cents  paidFor = 0, rent = 0, got = 0, spent = 0;
    float  fit = .75f;
    Tenant who;
    Tenant looks[3];                                   // those who came to see it
    int    looksDay = -10, notice = -1;                // -1: none given; else the day the flat is free
    FlatFault fault = FlatFault::None; int faultDay = 0;
    bool   let() const { return who.seed != 0; }
    Cents  owes() const { return who.offer * who.behind; }
};

class TradeFlats {
public:
    std::vector<Flat>& all() { return m_all; }
    const std::vector<Flat>& all() const { return m_all; }
    Flat* find(int id);
    const Flat* find(int id) const { return const_cast<TradeFlats*>(this)->find(id); }
    void  buy(const FlatSite& s, int day, Cents paid, TradeRand& r);
    void  drop(int id);
    static float worth(const FlatSite& s, const Flat& f);          // of the rent of an ordinary one: how good it is now
    static Cents value(const FlatSite& s, const Flat& f, float index);
    bool  letTo(int id, int which, int day, TradeRand& r);
    bool  giveNotice(int id, int day);                  // four weeks; those who never paid go sooner
    bool  mend(int id, TradeBank& bank, Cents& cost);
    bool  doUp(int id, TradeBank& bank, int rooms, Cents& cost);   // paint, floors: fit goes up by a third
    void  forgive(int id);
    void  setRent(int id, Cents weekly);

    // Each midnight.
    void  day(int day, const std::vector<const FlatSite*>& sites, TradeBank& bank, TradeTax& tax, float index, TradeRand& r, std::vector<FlatWord>& out);

    void  save(TradeWriter& w) const;
    bool  take(TradeReader& r);
private:
    void  callers(Flat& f, const FlatSite& s, int day, float index, TradeRand& r);
    std::vector<Flat> m_all;
};

} // namespace pm
