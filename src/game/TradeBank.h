// =============================================================================
//  TradeBank.h - First Avenue Savings: an account, savings, bonds and loans.
//
//  The bank takes the place of nothing: whoever wants to carry it all in the pocket
//  may. But the pocket is what thieves and hospitals reach into, a business is paid
//  for by transfer, and nobody lends to a stranger.
//
//  Trust is one number, 300 to 850. It goes up slowly with every payment made in time
//  and an account that is never empty, and down at once with one that is missed. It
//  decides what the bank lends and at what rate; the rate all others are counted from
//  is the city's, and wanders.
//
//  Loans are paid off every Friday, always the same sum. What is not there on Friday
//  is a payment missed: a fee, a letter, and after the fourth the bank takes what the
//  loan was given on.
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include "TradeKit.h"

namespace pm {

enum class LoanKind : int { Personal = 0, Business, Mortgage, Vehicle, Count };
const char* loanKindName(LoanKind k);

struct Loan {
    LoanKind kind = LoanKind::Personal;
    int   id = 0;
    int   firm = -1;                                   // what it was given on: a TradeFirm's number; -1: on trust
    Cents first = 0, left = 0, weekly = 0;
    float rate = 0.10f;                                // a year
    int   weeks = 0, paid = 0, missed = 0;             // agreed, done, missed in a row
    int   weeksLeft() const;
};
struct LoanTerms { bool ok = false; std::string why; float rate = 0; Cents weekly = 0, all = 0; };

struct Bond { Cents sum = 0; float rate = 0; int until = 0; };

struct BankEntry { int day = 0; Cents sum = 0, after = 0; std::string what; };

// What the bank did on its own that somebody should hear of.
struct BankWord { bool bad = false; int firm = -1; bool seized = false; std::string text; };

class TradeBank {
public:
    static constexpr int kEntries = 80, kLoans = 6, kBonds = 8;
    static constexpr Cents kOverdraft = 20000;          // as far as it goes below nothing, for those it trusts

    void reset() { *this = TradeBank(); }

    // ---- the account -----------------------------------------------------
    Cents balance() const { return m_balance; }
    Cents savings() const { return m_savings; }
    Cents reach() const { return m_balance + overdraft(); }          // what could be paid now
    Cents overdraft() const { return m_trust >= 620 ? kOverdraft : 0; }
    bool  pay(Cents sum, const std::string& what);      // false, and nothing happens, when it is not there
    void  take(Cents sum, const std::string& what);     // whatever it leaves
    void  receive(Cents sum, const std::string& what);
    bool  toSavings(Cents sum);                         // minus: back to the account
    bool  buyBond(Cents sum, int day, int days);
    static float bondRate(int days, float base);
    const std::vector<Bond>& bonds() const { return m_bonds; }
    const std::vector<BankEntry>& entries() const { return m_entries; }

    // ---- lending -----------------------------------------------------------
    int   trust() const { return (int)(m_trust + .5f); }
    const char* trustName() const;
    float base() const { return m_base; }               // the city's own rate, a year
    float savingRate() const { return m_base * .62f; }
    // `income`: what comes in in a week, `worth`: what the thing is worth it is lent on.
    LoanTerms terms(LoanKind k, Cents sum, int weeks, Cents income, Cents worth, int firm = -1) const;
    int   borrow(LoanKind k, Cents sum, int weeks, Cents income, Cents worth, int firm);       // its id, 0: refused
    bool  payOff(int id, Cents sum);                    // out of the account, any part of it
    const std::vector<Loan>& loans() const { return m_loans; }
    Cents owed() const;
    Cents weeklyDue() const;
    void  forget(int firm);                             // the thing was sold: its loan is paid out of the price
    Cents owedOn(int firm) const;

    // ---- the clock ---------------------------------------------------------
    // Each midnight. `purse`: what is in the pocket; if a payment is due and the account is short,
    // the clerk rings and it is brought over. Returns how much was taken out of it.
    Cents day(int day, Cents purse, std::vector<BankWord>& words);
    void  date(int day) { m_day = day; }               // the clock has turned over
    void  trustBy(float d);

    void save(TradeWriter& w) const;
    bool take(TradeReader& r);

private:
    void note(int day, Cents sum, const std::string& what);
    Cents m_balance = 0, m_savings = 0;
    double m_interest = 0;                              // of a cent, until it is one
    std::vector<Bond> m_bonds;
    std::vector<Loan> m_loans;
    std::vector<BankEntry> m_entries;
    float m_trust = 560, m_base = .055f;
    int   m_day = 0, m_nextId = 1;                  // m_day: what the statement is dated by
    TradeRand m_rng{ 0xBA2Cu };
};

// The sum that pays `sum` off in `weeks` equal parts at `rate` a year.
Cents loanWeekly(Cents sum, float rate, int weeks);

} // namespace pm
