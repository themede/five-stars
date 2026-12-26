#include "TradeTax.h"
#include <algorithm>
#include <cmath>

namespace pm {

Cents TradeTax::due(Cents income) {
    // A quarter: the first $900 are free, then 12, 20, 27 and 33 in the hundred.
    static const struct { Cents upTo; double rate; } slice[] = { { 90000, 0 }, { 300000, .12 }, { 900000, .20 }, { 2500000, .27 }, { kMostCents, .33 } };
    Cents tax = 0, from = 0;
    for (const auto& s : slice) {
        if (income <= from) break;
        tax += shareOf(std::min(income, s.upTo) - from, s.rate);
        from = s.upTo;
    }
    return tax;
}
float TradeTax::risk(float share) const {
    share = std::min(1.0f, std::max(0.0f, share));
    const double hidden = (double)(due(m_form.income()) - due((Cents)((double)m_form.income() * share)));
    if (hidden <= 0) return .015f + .05f * m_record;   // now and then they ask an honest man
    return (float)std::min(.92, .04 + .9 * (1.0 - share) * (1.0 - share) + .22 * (1.0 - std::exp(-hidden / 60000.0)) + .35 * m_record);
}
Cents TradeTax::hand(float share, int day) {
    if (!m_wait) return 0;
    share = std::min(1.0f, std::max(0.0f, share));
    const Cents truth = due(m_form.income()), said = due((Cents)((double)std::max<Cents>(0, m_form.income()) * share));
    m_wait = false;
    ++m_forms;
    // Whether they ask is decided by the form alone: loading an older day changes nothing.
    TradeRand r(tradeMix((uint32_t)(m_form.to * 7919 + m_forms) ^ (uint32_t)m_form.income()) + (uint32_t)(share * 1000));
    if (!m_audit.on && r.chance(risk(share))) m_audit = { true, day + 6 + r.dice(12), std::max<Cents>(0, truth - said), day };
    return said;
}
Cents TradeTax::answer(bool tell, TradeRand& r, std::string& said) {
    if (!m_audit.on) return 0;
    const Cents missing = m_audit.missing;
    m_audit.on = false;
    if (missing <= 0) {
        m_record = std::max(0.0f, m_record - .1f);
        said = tell ? "He adds it all up twice, thanks you for the coffee and is gone." : "You argue for an hour. He agrees with you. It was in order all along.";
        return 0;
    }
    if (tell) {
        m_record = std::min(1.0f, m_record + .12f);
        said = "He nods at every word, as if he had known. The tax, and a fifth on top.";
        return shareOf(missing, 1.2);
    }
    if (r.chance(.30f)) {
        said = "He closes the book and says that he can prove nothing. He says it as if it were a promise.";
        m_record = std::min(1.0f, m_record + .25f);
        return 0;
    }
    m_record = std::min(1.0f, m_record + .40f);
    said = "He finds it on page nine. The tax, and as much again.";
    return missing * 2;
}

Cents TradeTax::day(int day, std::vector<TaxWord>& words, TradeRand& r) {
    Cents pay = 0;
    const TradeDate d{ day };
    if (d.dayOfMonth() == 1 && m_till > 0) {
        pay += m_till;
        words.push_back({ false, "Sales tax of last month handed over: " + tradeMoney(m_till) + "." });
        m_till = 0;
    }
    if (day >= m_from + kQuarter) {
        if (m_wait) pay += hand(1.0f, day);            // two at once is one too many
        m_form = m_now;
        m_form.from = m_from; m_form.to = day;
        m_now = TaxForm();
        m_from = day;
        // A loss is carried over; there is no form for having nothing.
        if (m_form.income() <= 0) { m_now.profit = m_form.income(); m_form = TaxForm(); }
        else {
            m_wait = true;
            words.push_back({ false, "The tax form for the quarter has come. " + std::to_string(kTime) + " days to hand it in." });
        }
        m_record = std::max(0.0f, m_record - .06f);
    }
    if (m_wait && day == deadline() - 2) words.push_back({ true, "The tax form is still on the table. Two days." });
    if (m_wait && day >= deadline()) {
        const Cents c = hand(1.0f, day) + 2500;
        pay += c;
        words.push_back({ true, "A clerk has filled in your tax form for you: " + tradeMoney(c) + ", and he charges for it." });
    }
    if (m_audit.on && day == m_audit.day) words.push_back({ true, "A man from the tax office is coming today. He has asked for a table and a lamp." });
    if (m_audit.on && day >= m_audit.day + 3) {
        // Nobody talked to him: he has read the books by himself.
        std::string said;
        TradeRand quiet = r;
        const Cents c = answer(true, quiet, said) + 1500;
        pay += c;
        words.push_back({ true, "Nobody was in for the tax office. They went through it alone: " + tradeMoney(c) + "." });
    }
    return pay;
}

void TradeTax::save(TradeWriter& w) const {
    w.line("tax").num(m_from).num(m_till).real(m_record, 3).num(m_forms).num(m_wait).num(m_audit.on).num(m_audit.day).num(m_audit.missing).num(m_audit.about);
    for (const TaxForm* f : { &m_now, &m_form }) w.line("taxform").num(f == &m_form).num(f->from).num(f->to).num(f->profit).num(f->rents).num(f->sold).num(f->costs);
}
bool TradeTax::take(TradeReader& r) {
    if (r.is("tax")) {
        reset();
        m_from = (int)r.num(0, 1000000); m_till = r.num(0, kMostCents); m_record = (float)r.real(0, 1); m_forms = (int)r.num(0, 1000000);
        m_wait = r.flag(); m_audit.on = r.flag(); m_audit.day = (int)r.num(0, 1000100); m_audit.missing = r.num(0, kMostCents); m_audit.about = (int)r.num(0, 1000000);
        return true;
    }
    if (r.is("taxform")) {
        TaxForm& f = r.flag() ? m_form : m_now;
        f.from = (int)r.num(0, 1000000); f.to = (int)r.num(0, 1000000);
        f.profit = r.num(-kMostCents, kMostCents); f.rents = r.num(-kMostCents, kMostCents); f.sold = r.num(-kMostCents, kMostCents); f.costs = r.num(-kMostCents, kMostCents);
        return true;
    }
    return false;
}

} // namespace pm
