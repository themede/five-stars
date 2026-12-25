// =============================================================================
//  TradeTax.h - what the city takes, and what happens to those who forget to mention it.
//
//  Wages are taxed before one sees them. What a business earns is not: four times a
//  year a form has to be filled in. The figures are known to the last cent, for the
//  books are kept by the game; what is written on the form is the player's affair.
//  Whoever writes down less saves the tax on it, and may be asked about it: the more
//  is missing and the bigger the business, the sooner. The till's own tax (a part of
//  every sale) is collected for the city and handed over every month.
//
//  A form that is not filled in is filled in by a clerk, honestly, and costs a fee.
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include "TradeKit.h"

namespace pm {

constexpr double kSalesTax = .0825;                    // of what goes over a counter
constexpr double kWageTax = .11;                       // held back from a wage

struct TaxForm {
    int   from = 0, to = 0;                            // days it is about
    Cents profit = 0, rents = 0, sold = 0;             // of the businesses, of flats, things sold for more than they cost
    Cents costs = 0;                                   // interest paid, dues: comes off
    Cents income() const { return profit + rents + sold - costs; }
};
struct TaxWord { bool bad = false; std::string text; };
struct TaxAudit { bool on = false; int day = 0; Cents missing = 0; int about = 0; };   // the day he comes; `about`: the day the form was sent

class TradeTax {
public:
    static constexpr int kQuarter = 91, kTime = 10;    // days a form covers, and days to hand it in

    void reset() { *this = TradeTax(); }

    void earned(Cents profit) { m_now.profit += profit; }         // a day's result of a business, minus too
    void rent(Cents c) { m_now.rents += c; }
    void gained(Cents c) { m_now.sold += c; }
    void cost(Cents c) { m_now.costs += c; }
    void till(Cents c) { m_till += c; }                // tax out of sales, held for the city
    Cents held() const { return m_till; }

    // Of a quarter's income: nothing on the first of it, more on each slice above.
    static Cents due(Cents income);

    const TaxForm& running() const { return m_now; }
    bool  waiting() const { return m_wait; }           // a form lies on the table
    const TaxForm& form() const { return m_form; }
    int   deadline() const { return m_form.to + kTime; }
    int   daysLeft(int day) const { return m_from + kQuarter - day; }     // of the quarter

    // Hands it in, with `share` of the truth on it (1: all of it). What has to be paid.
    Cents hand(float share, int day);
    float risk(float share) const;                     // of being asked about it, 0..1
    const TaxAudit& audit() const { return m_audit; }
    // The man at the table: tell him, or argue. What it costs in the end.
    Cents answer(bool tell, TradeRand& r, std::string& said);
    float record() const { return m_record; }          // 0 clean .. 1 known to the office

    // Each midnight. What has to be paid today comes back; `words` says what for.
    Cents day(int day, std::vector<TaxWord>& words, TradeRand& r);

    void save(TradeWriter& w) const;
    bool take(TradeReader& r);

private:
    TaxForm m_now, m_form;
    bool  m_wait = false, m_tillAsked = false;
    int   m_from = 0;
    Cents m_till = 0;
    TaxAudit m_audit;
    float m_record = 0;
    int   m_forms = 0;
};

} // namespace pm
