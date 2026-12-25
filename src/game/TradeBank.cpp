#include "TradeBank.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {
constexpr int kFriday = 4;
constexpr float kPerWeek = 7.0f / 365.0f;
float clamp1(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
const char* const kKind[] = { "personal", "business", "mortgage", "vehicle" };
}

const char* loanKindName(LoanKind k) {
    static const char* const names[] = { "Personal loan", "Business loan", "Mortgage", "Vehicle loan" };
    return (int)k >= 0 && k < LoanKind::Count ? names[(int)k] : "Loan";
}
Cents loanWeekly(Cents sum, float rate, int weeks) {
    if (weeks < 1) return sum;
    const double r = rate * kPerWeek;
    if (r < 1e-9) return (sum + weeks - 1) / weeks;
    return (Cents)std::ceil((double)sum * r / (1.0 - std::pow(1.0 + r, -(double)weeks)));
}
int Loan::weeksLeft() const {
    if (left <= 0) return 0;
    const double r = rate * kPerWeek, x = 1.0 - (double)left * r / (double)std::max<Cents>(1, weekly);
    if (x <= 0) return 999;
    return r < 1e-9 ? (int)((left + weekly - 1) / std::max<Cents>(1, weekly)) : std::max(1, (int)std::ceil(-std::log(x) / std::log(1.0 + r) - 1e-6));
}

// ================================ the account =================================
void TradeBank::note(int day, Cents sum, const std::string& what) {
    m_entries.push_back({ day, sum, m_balance, what });
    if ((int)m_entries.size() > kEntries) m_entries.erase(m_entries.begin());
}
bool TradeBank::pay(Cents sum, const std::string& what) {
    if (sum < 0 || sum > reach()) return false;
    take(sum, what);
    return true;
}
void TradeBank::take(Cents sum, const std::string& what) {
    if (sum <= 0) return;
    m_balance = clampCents(m_balance - sum);
    note(m_day, -sum, what);
}
void TradeBank::receive(Cents sum, const std::string& what) {
    if (sum <= 0) return;
    m_balance = clampCents(m_balance + sum);
    note(m_day, sum, what);
}
bool TradeBank::toSavings(Cents sum) {
    if (sum > 0 ? sum > m_balance : -sum > m_savings) return false;
    if (sum == 0) return true;
    m_balance = clampCents(m_balance - sum);
    m_savings = clampCents(m_savings + sum);
    note(m_day, -sum, sum > 0 ? "To savings" : "From savings");
    return true;
}
float TradeBank::bondRate(int days, float base) { return base * (days >= 180 ? 1.25f : days >= 90 ? 1.05f : .85f); }
bool TradeBank::buyBond(Cents sum, int day, int days) {
    if (sum < 100 * kDollar || sum > m_balance || (int)m_bonds.size() >= kBonds) return false;
    m_balance -= sum;
    m_bonds.push_back({ sum, bondRate(days, m_base), day + days });
    note(day, -sum, "City bond, " + std::to_string(days) + " days");
    return true;
}

// ================================= lending ====================================
void TradeBank::trustBy(float d) { m_trust = clamp1(m_trust + d, 300, 850); }
const char* TradeBank::trustName() const {
    return m_trust >= 760 ? "Excellent" : m_trust >= 690 ? "Good" : m_trust >= 620 ? "Fair" : m_trust >= 540 ? "Unproven" : "Poor";
}
Cents TradeBank::owed() const { Cents c = 0; for (const Loan& l : m_loans) c += l.left; return c; }
Cents TradeBank::weeklyDue() const { Cents c = 0; for (const Loan& l : m_loans) c += std::min(l.weekly, l.left); return c; }
Cents TradeBank::owedOn(int firm) const { Cents c = 0; for (const Loan& l : m_loans) if (l.firm == firm && firm >= 0) c += l.left; return c; }

LoanTerms TradeBank::terms(LoanKind k, Cents sum, int weeks, Cents income, Cents worth, int firm) const {
    LoanTerms t;
    static const float over[(int)LoanKind::Count] = { .085f, .050f, .022f, .040f };
    static const int longest[(int)LoanKind::Count] = { 40, 80, 260, 60 };
    static const float share[(int)LoanKind::Count] = { 0, .65f, .80f, .75f };       // of what it is worth
    const int i = (int)k;
    t.rate = m_base + over[i] + .10f * clamp1((720.0f - m_trust) / 420.0f, 0, 1);
    weeks = std::min(std::max(weeks, 4), longest[i]);
    t.weekly = loanWeekly(sum, t.rate, weeks);
    t.all = t.weekly * weeks;
    if (sum < 50 * kDollar) { t.why = "We do not write out a paper for less than fifty dollars."; return t; }
    if ((int)m_loans.size() >= kLoans) { t.why = "You have as many loans as one person can remember."; return t; }
    if (m_trust < 440) { t.why = "With your record, not today."; return t; }
    for (const Loan& l : m_loans) if (l.missed) { t.why = "Pay what is late, then we shall talk."; return t; }
    // What is lent on it already is not lent on it again.
    if (firm >= 0) worth = std::max<Cents>(0, worth - shareOf(owedOn(firm), 1.0 / std::max(.01f, share[i])));
    if (k == LoanKind::Personal) {
        const Cents most = dollars(clamp1((m_trust - 440.0f) * 9.0f, 150, 3600));
        if (sum > most) { t.why = "On your word alone we go as far as " + tradeMoney(most) + "."; return t; }
    } else if (sum > shareOf(worth, share[i])) {
        t.why = "On that we lend " + tradeMoney(shareOf(worth, share[i])) + ", not more.";
        return t;
    }
    // What is due every week has to come out of what comes in. A first small loan is given on looks.
    const Cents room = std::max<Cents>(shareOf(income, .45), k == LoanKind::Personal ? 6000 : 0) - weeklyDue();
    if (t.weekly > room) { t.why = "Your income carries " + tradeMoney(std::max<Cents>(0, room)) + " a week. This would be " + tradeMoney(t.weekly) + "."; return t; }
    t.ok = true;
    return t;
}
int TradeBank::borrow(LoanKind k, Cents sum, int weeks, Cents income, Cents worth, int firm) {
    const LoanTerms t = terms(k, sum, weeks, income, worth, firm);
    if (!t.ok) return 0;
    Loan l;
    l.kind = k; l.id = m_nextId++; l.firm = firm; l.first = l.left = sum; l.weekly = t.weekly; l.rate = t.rate;
    l.weeks = (int)(t.all / std::max<Cents>(1, t.weekly));
    m_loans.push_back(l);
    receive(sum, loanKindName(k));
    trustBy(-4);                                       // whoever has just borrowed is a little less sure to pay
    return l.id;
}
bool TradeBank::payOff(int id, Cents sum) {
    for (size_t i = 0; i < m_loans.size(); ++i) {
        Loan& l = m_loans[i];
        if (l.id != id) continue;
        sum = std::min(sum, l.left);
        if (sum <= 0 || sum > m_balance) return false;
        take(sum, std::string(loanKindName(l.kind)) + ", paid down");
        l.left -= sum;
        if (l.left <= 0) { trustBy(12); m_loans.erase(m_loans.begin() + (std::ptrdiff_t)i); }
        return true;
    }
    return false;
}
void TradeBank::forget(int firm) {
    if (firm < 0) return;
    m_loans.erase(std::remove_if(m_loans.begin(), m_loans.end(), [&](const Loan& l) { return l.firm == firm; }), m_loans.end());
}

// ================================= the clock ==================================
Cents TradeBank::day(int day, Cents purse, std::vector<BankWord>& words) {
    m_day = day;
    Cents brought = 0;
    // The city's rate: it wanders about five and a half in the hundred.
    m_base = clamp1(m_base + .00018f * m_rng.bell() + .004f * (.055f - m_base), .02f, .11f);
    m_interest += (double)m_savings * savingRate() / 365.0;
    if (m_balance < 0) {
        const Cents fee = std::max<Cents>(50, shareOf(-m_balance, .0006));
        take(fee, "Overdraft");
        trustBy(-.8f);
    } else if (m_balance > 50 * kDollar) trustBy(m_trust < 700 ? .10f : .02f);
    // The first of the month: interest.
    if (TradeDate{ day }.dayOfMonth() == 1 && m_interest >= 1.0) {
        const Cents i = (Cents)m_interest;
        m_interest -= (double)i;
        m_savings = clampCents(m_savings + i);
        words.push_back({ false, -1, false, "Interest on your savings: " + tradeMoney(i, true) + "." });
    }
    for (size_t i = 0; i < m_bonds.size();) {
        if (day < m_bonds[i].until) { ++i; continue; }
        const Bond b = m_bonds[i];
        receive(b.sum, "City bond, paid back");
        m_bonds.erase(m_bonds.begin() + (std::ptrdiff_t)i);
        words.push_back({ false, -1, false, "A city bond has come due: " + tradeMoney(b.sum) + "." });
    }
    for (const Bond& b : m_bonds) m_interest += (double)b.sum * b.rate / 365.0;

    if (TradeDate{ day }.weekday() != kFriday) return brought;
    for (size_t i = 0; i < m_loans.size();) {
        Loan& l = m_loans[i];
        l.left += (Cents)std::llround((double)l.left * l.rate * kPerWeek);
        const Cents due = std::min(l.left, l.weekly * (1 + l.missed));
        // The bank looks into all its own drawers before it writes a letter: savings first, then the bonds.
        if (due > m_balance && m_savings > 0) toSavings(-std::min(m_savings, due - m_balance));
        while (due > reach() && !m_bonds.empty()) {
            receive(shareOf(m_bonds.back().sum, .97), "City bond, given back early");
            m_bonds.pop_back();
        }
        if (due > reach() && due - std::max<Cents>(0, m_balance) <= purse - brought) {
            const Cents more = due - std::max<Cents>(0, m_balance);
            brought += more;
            receive(more, "Brought to the counter");
        }
        if (due <= reach()) {
            take(due, loanKindName(l.kind));
            l.left -= due; ++l.paid;
            trustBy(l.missed ? 1.0f : 3.0f);
            l.missed = 0;
            if (l.left <= 0) {
                trustBy(14);
                words.push_back({ false, l.firm, false, std::string(loanKindName(l.kind)) + " paid off. The clerk shook my hand on your behalf." });
                m_loans.erase(m_loans.begin() + (std::ptrdiff_t)i);
                continue;
            }
        } else {
            ++l.missed;
            trustBy(-26.0f * (float)l.missed);
            l.left += 1200;                            // the fee, and the letter it comes in
            if (l.missed >= 4) {
                const bool thing = l.firm >= 0;
                words.push_back({ true, l.firm, thing, thing ? "Four payments missed. The bank has taken what the loan was given on."
                                                             : "Four payments missed. The bank has written the loan off, and you with it." });
                trustBy(-120);
                if (m_balance > 0) take(std::min(m_balance, l.left), "Taken by the bank");
                m_loans.erase(m_loans.begin() + (std::ptrdiff_t)i);
                continue;
            }
            static const char* const letters[] = { "", "A payment was missed. We are sure it slipped your mind.", "A second payment was missed. We are less sure.",
                                                   "A third. The next letter will be brought by two men." };
            words.push_back({ true, l.firm, false, letters[l.missed] });
        }
        ++i;
    }
    return brought;
}

// ================================= keeping ====================================
void TradeBank::save(TradeWriter& w) const {
    w.line("bank").num(m_balance).num(m_savings).real(m_interest, 4).real(m_trust, 2).real(m_base, 6).num(m_day).num(m_nextId).num(m_rng.s);
    for (const Bond& b : m_bonds) w.line("bond").num(b.sum).real(b.rate, 5).num(b.until);
    for (const Loan& l : m_loans) w.line("loan").word(kKind[(int)l.kind]).num(l.id).num(l.firm).num(l.first).num(l.left).num(l.weekly).real(l.rate, 5).num(l.weeks).num(l.paid).num(l.missed);
    for (const BankEntry& e : m_entries) w.line("entry").num(e.day).num(e.sum).num(e.after).rest(e.what);
}
bool TradeBank::take(TradeReader& r) {
    if (r.is("bank")) {
        reset();
        m_balance = r.num(-kMostCents, kMostCents); m_savings = r.num(0, kMostCents); m_interest = r.real(0, 1e9);
        m_trust = (float)r.real(300, 850, 560); m_base = (float)r.real(.02, .11, .055);
        m_day = (int)r.num(0, 1000000); m_nextId = (int)r.num(1, 1000000000, 1); m_rng.s = (uint32_t)r.num(1, 0xffffffffll, 1);
        return true;
    }
    if (r.is("bond")) {
        Bond b;
        b.sum = r.num(0, kMostCents); b.rate = (float)r.real(0, .2); b.until = (int)r.num(0, (int64_t)m_day + 400);
        if (b.sum > 0 && (int)m_bonds.size() < kBonds) m_bonds.push_back(b);
        return true;
    }
    if (r.is("loan")) {
        Loan l;
        const std::string k = r.token();
        int kind = -1;
        for (int i = 0; i < (int)LoanKind::Count; ++i) if (k == kKind[i]) kind = i;
        l.id = (int)r.num(1, 1000000000, 1); l.firm = (int)r.num(-1, 100000, -1);
        l.first = r.num(0, kMostCents); l.left = r.num(0, kMostCents); l.weekly = r.num(1, kMostCents, 1);
        l.rate = (float)r.real(0, 1, .1); l.weeks = (int)r.num(1, 1000, 1); l.paid = (int)r.num(0, 100000); l.missed = (int)r.num(0, 3);
        if (kind >= 0 && l.left > 0 && (int)m_loans.size() < kLoans) { l.kind = (LoanKind)kind; m_nextId = std::max(m_nextId, l.id + 1); m_loans.push_back(l); }
        return true;
    }
    if (r.is("entry")) {
        BankEntry e;
        e.day = (int)r.num(0, 1000000); e.sum = r.num(-kMostCents, kMostCents); e.after = r.num(-kMostCents, kMostCents); e.what = r.rest().substr(0, 60);
        if ((int)m_entries.size() < kEntries) m_entries.push_back(e);
        return true;
    }
    return false;
}

} // namespace pm
