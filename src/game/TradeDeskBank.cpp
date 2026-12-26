// TradeDeskBank.cpp - the bank's counter, the tax form, a flat, the room of the auction house. See TradeDesk.h.
#include "TradeDeskFrame.h"

namespace pm {
using namespace pageink;
namespace { const int kSums[] = { 20, 100, 500, 2000, 10000 }; }

void TradeDesk::account(Frame& f) {
    Trade& t = f.t; PagePen& p = f.p; TradeBank& b = t.town.bank;
    const float L = f.L, col = .42f * f.w0, bw = (col - 24 * p.s) / 5;
    float y = f.y0;
    f.pair(f.x0, y, col, "Account", tradeMoney(b.balance(), true), b.balance() >= 0 ? kInk : kBad);
    f.pair(f.x0, y, col, "Savings, at " + tradePercent(b.savingRate()), tradeMoney(b.savings(), true));
    Cents bonds = 0; for (const Bond& k : b.bonds()) bonds += k.sum;
    f.pair(f.x0, y, col, "Bonds", tradeMoney(bonds));
    f.pair(f.x0, y, col, "Owed", tradeMoney(b.owed()), b.owed() ? kBad : kInk);
    f.pair(f.x0, y, col, "All you have, less what is owed", tradeMoney(t.town.owned()), kGood);
    f.gauge(f.x0, y, col, "What the bank thinks of you", (float)(b.trust() - 300) / 550.0f, std::to_string(b.trust()) + ", " + b.trustName(), kGold);
    y += .4f * L;
    f.head(f.x0, y, "How much");
    for (int i = 0; i < 5; ++i) if (f.button(f.x0 + (bw + 6 * p.s) * (float)i, y, bw, tradeMoney(dollars(kSums[i])), true, kInk, m_amount == i)) m_amount = i;
    y += 2.0f * L;
    const Cents c = dollars(kSums[m_amount]);
    const float hw = (col - 6 * p.s) / 2;
    auto two = [&](int i, const std::string& s, bool can) { return f.button(f.x0 + (hw + 6 * p.s) * (float)(i % 2), y + 1.85f * L * (float)(i / 2), hw, s, can, kInk); };
    if (two(0, "Pay in", t.town.pocket() >= c)) say(t.town.deposit(c), tradeMoney(c) + " over the counter. It is counted twice.");
    if (two(1, "Take out", b.balance() >= c)) say(t.town.withdraw(c), tradeMoney(c) + ", in new notes.");
    if (two(2, "Into savings", b.balance() >= c)) say(b.toSavings(c), "Put by.");
    if (two(3, "Out of savings", b.savings() >= c)) say(b.toSavings(-c), "Back in the account.");
    if (two(4, "All of the pocket", t.town.pocket() >= kDollar)) { const Cents a = t.town.pocket() / kDollar * kDollar; say(t.town.deposit(a), tradeMoney(a) + " paid in."); }
    y += 5.9f * L;
    f.head(f.x0, y, "Bonds: it stays there, and grows");
    static const int days[3] = { 28, 91, 182 };
    const float tw = (col - 12 * p.s) / 3;
    for (int i = 0; i < 3; ++i) if (f.button(f.x0 + (tw + 6 * p.s) * (float)i, y, tw, std::to_string(days[i] / 7) + " wk, " + tradePercent(TradeBank::bondRate(days[i], b.base())), b.balance() >= c && (int)b.bonds().size() < TradeBank::kBonds, kInk)) say(b.buyBond(c, t.town.day(), days[i]), "A bond, with an eagle on it.");
    // ---- the statement
    const float x = f.x0 + col + .04f * f.w0, w = f.w0 - col - .04f * f.w0;
    y = f.y0;
    f.head(x, y, "Statement");
    const std::vector<BankEntry>& e = b.entries();
    const int rows = std::max(1, (int)((f.h0 - 1.5f * L) / (1.18f * L))), top = std::min(m_top, std::max(0, (int)e.size() - rows));
    if (e.empty()) p.text(x, y, "Nothing yet. The page is very white.", kDim, w);
    for (int i = top; i < (int)e.size() && i < top + rows; ++i) {
        const BankEntry& k = e[e.size() - 1 - (size_t)i];
        p.text(x, y, tradeDateText(k.day), kFaint); p.text(x + 12 * p.cell, y, k.what, kInk, w - 38 * p.cell);
        p.right(x + w - 13 * p.cell, y, tradeMoney(k.sum, true), k.sum >= 0 ? kGood : kBad); p.right(x + w, y, tradeMoney(k.after), kDim); y += 1.18f * L;
    }
}

void TradeDesk::loans(Frame& f) {
    Trade& t = f.t; PagePen& p = f.p; TradeBank& b = t.town.bank;
    const float L = f.L, col = .47f * f.w0;
    float y = f.y0;
    f.head(f.x0, y, "What you owe");
    if (b.loans().empty()) { p.text(f.x0, y, "Nothing, to nobody.", kGood, col); y += 1.6f * L; }
    int pay = 0; Cents sum = 0;
    for (const Loan& l : b.loans()) {
        p.fill(f.x0, y, col, 4.7f * L, kRow, p.u(9));
        const float x = f.x0 + p.cell, w = col - 2 * p.cell; float q = y + .25f * L;
        const TradeSpot* s = l.firm > 0 ? t.town.sites.find(l.firm) : nullptr;
        f.pair(x, q, w, std::string(loanKindName(l.kind)) + (s ? ", " + s->name() : "") + ", " + tradePercent(l.rate), tradeMoney(l.left), kInk);
        f.pair(x, q, w, "Fridays " + tradeMoney(l.weekly, true) + (l.missed ? jobText(", missed %d", l.missed) : ""), std::to_string(l.weeksLeft()) + " weeks", l.missed ? kBad : kDim);
        const float bw = (w - 6 * p.s) / 2; q += .1f * L;
        const Cents part = std::min(l.left, dollars(kSums[m_amount]));
        if (f.button(x, q, bw, "Pay " + tradeMoney(part) + " of it", b.balance() >= part, kInk)) { pay = l.id; sum = part; }
        if (f.button(x + bw + 6 * p.s, q, bw, "Pay it all", b.balance() >= l.left, kGood)) { pay = l.id; sum = l.left; }
        y += 5.0f * L;
    }
    if (pay) { const bool ok = b.payOff(pay, sum); say(ok, ok ? "The clerk stamps it, and then his own hand." : "It is not in the account."); }
    // ---- a new one
    const float x = f.x0 + col + .05f * f.w0, w = f.w0 - col - .05f * f.w0;
    y = f.y0;
    f.head(x, y, "A loan on your name");
    static const int sum_[4] = { 500, 1500, 4000, 10000 }, weeks[3] = { 13, 26, 52 };
    const float qw = (w - 18 * p.s) / 4, tw = (w - 12 * p.s) / 3;
    for (int i = 0; i < 4; ++i) if (f.button(x + (qw + 6 * p.s) * (float)i, y, qw, tradeMoney(dollars(sum_[i])), true, kInk, m_loan == i)) m_loan = i;
    y += 1.9f * L;
    for (int i = 0; i < 3; ++i) if (f.button(x + (tw + 6 * p.s) * (float)i, y, tw, std::to_string(weeks[i]) + " weeks", true, kInk, m_share == i)) m_share = i;
    y += 2.2f * L;
    m_loan = std::min(m_loan, 3); m_share = std::min(m_share, 2);
    const Cents c = dollars(sum_[m_loan]);
    const LoanTerms k = b.terms(LoanKind::Personal, c, weeks[m_share], t.town.weekly(), 0);
    if (k.ok) { f.pair(x, y, w, "Rate, a year", tradePercent(k.rate)); f.pair(x, y, w, "Every Friday", tradeMoney(k.weekly, true)); f.pair(x, y, w, "In the end", tradeMoney(k.all), kDim); } else y += p.block(x, y, w, 3, k.why, kBad);
    y += .3f * L;
    if (f.main(x, y, w, "Sign for " + tradeMoney(c), k.ok)) { const int id = b.borrow(LoanKind::Personal, c, weeks[m_share], t.town.weekly(), 0, -1); say(id != 0, id ? "It is in the account. So is the first Friday, in a manner of speaking." : "The bank regrets."); }
    y += 2.4f * L;
    f.pair(x, y, w, "Your income, as the bank reckons it", tradeMoney(t.town.weekly()) + " a week");
    f.pair(x, y, w, "Due every Friday", tradeMoney(b.weeklyDue(), true), b.weeklyDue() ? kBad : kInk);
    y += .4f * L;
    p.block(x, y, w, 4, "A business or a flat is lent on where it is bought. A Friday missed is a fee and a letter; after the fourth the bank comes for the thing itself.", kDim);
}

void TradeDesk::tax(Frame& f) {
    Trade& t = f.t; PagePen& p = f.p; TradeTax& x_ = t.town.tax;
    const float L = f.L, col = .47f * f.w0;
    float y = f.y0;
    f.head(f.x0, y, "This quarter so far");
    const TaxForm& r = x_.running();
    f.pair(f.x0, y, col, "Earned by businesses", tradeMoney(r.profit)); f.pair(f.x0, y, col, "Rents", tradeMoney(r.rents)); f.pair(f.x0, y, col, "Things sold for more", tradeMoney(r.sold)); f.pair(f.x0, y, col, "Interest and dues", tradeMoney(-r.costs), kDim);
    f.pair(f.x0, y, col, "Would be taxed with", tradeMoney(TradeTax::due(r.income())), kBad);
    f.pair(f.x0, y, col, "Form in", std::to_string(std::max(0, x_.daysLeft(t.town.day()))) + " days");
    f.pair(f.x0, y, col, "Sales tax held for the city", tradeMoney(x_.held(), true), kDim);
    f.gauge(f.x0, y, col, "Your name at the office", x_.record(), x_.record() < .1f ? "nobody knows it" : x_.record() < .5f ? "it is on a list" : "it is on the wall", x_.record() < .3f ? kGood : kBad);
    const float x = f.x0 + col + .05f * f.w0, w = f.w0 - col - .05f * f.w0;
    y = f.y0;
    if (x_.audit().on && x_.audit().day <= t.town.day()) {
        f.head(x, y, "The man at the table");
        y += p.block(x, y, w, 5, "He has your form in front of him, and next to it another one, which he has filled in himself. He turns both round so that you can read them. \"There are " + tradeMoney(x_.audit().missing) + " between these two,\" he says.", kInk) + .6f * L;
        for (int i = 0; i < 2; ++i) { if (f.button(x, y, w, i ? "Argue every line of it" : "Tell him", true, kInk)) { std::string said; const Cents c = x_.answer(i == 0, t.town.rand, said); if (c > 0 && !t.town.pay(c, "City tax office")) { t.town.bank.take(c, "City tax office"); t.town.bank.trustBy(-25); } say(i == 0, said); } y += 1.9f * L; }
        return;
    }
    f.head(x, y, "The form");
    if (!x_.waiting()) { p.block(x, y, w, 3, x_.audit().on ? "Somebody from the office has said that he will come by. He did not say why." : "There is none to fill in today. It comes by post, in a grey envelope, four times a year.", kDim); return; }
    const TaxForm& q = x_.form();
    f.pair(x, y, w, "What it really was", tradeMoney(q.income()));
    f.pair(x, y, w, "To be handed in by", tradeDateText(x_.deadline()), x_.deadline() - t.town.day() < 3 ? kBad : kInk);
    y += .4f * L;
    static const float share[4] = { 1.0f, .85f, .6f, .3f };
    static const char* const n[4] = { "All of it", "Most of it", "A part of it", "\"It was a bad year\"" };
    for (int i = 0; i < 4; ++i) {
        const Cents c = TradeTax::due(shareOf(q.income(), share[i]));
        const float risk = x_.risk(share[i]);
        if (f.button(x, y, .52f * w, n[i], true, i ? kInk : kGood)) { const Cents d = x_.hand(share[i], t.town.day()); if (d > 0 && !t.town.pay(d, "City tax office")) { t.town.bank.take(d, "City tax office"); t.town.bank.trustBy(-25); } say(true, "Stamped. " + tradeMoney(d) + "."); }
        p.text(x + .55f * w, y + .27f * L, tradeMoney(c) + (i ? ", asked about: " + tradePercent(risk) : ", and sleep"), i ? kDim : kGood, .45f * w); y += 1.9f * L;
    }
}

void TradeDesk::flat(Frame& f) {
    Trade& t = f.t; PagePen& p = f.p; Flat& k = *t.town.flats.find(m_site);
    const TradeSpot& s = *t.town.sites.find(m_site);
    const float L = f.L, col = .44f * f.w0; const int day = t.town.day();
    float y = f.y0;
    f.gauge(f.x0, y, col, "The rooms", k.fit, k.fit > .8f ? "like new" : k.fit > .5f ? "lived in" : k.fit > .3f ? "tired" : "one does not touch the walls", k.fit > .5f ? kGood : kBad);
    f.pair(f.x0, y, col, "Rent, a week", tradeMoney(k.let() ? k.who.offer : k.rent), kGold);
    f.pair(f.x0, y, col, "What it could ask", tradeMoney(shareOf(s.flat.rent, TradeFlats::worth(s.flat, k) * t.town.market.index())), kDim);
    f.pair(f.x0, y, col, "Has brought", tradeMoney(k.got), kGood); f.pair(f.x0, y, col, "Has cost", tradeMoney(k.spent), kBad);
    f.pair(f.x0, y, col, "Somebody would give", tradeMoney(t.town.worth(m_site)));
    if (const Cents o = t.town.bank.owedOn(m_site)) f.pair(f.x0, y, col, "Owed on it", tradeMoney(o), kBad);
    y += .4f * L;
    const float bw = (col - 6 * p.s) / 2; int n = 0;
    auto act = [&](const std::string& a, bool can, const UiColor& c) { const bool r = f.button(f.x0 + (bw + 6 * p.s) * (float)(n % 2), y + 1.85f * L * (float)(n / 2), bw, a, can, c); ++n; return r; };
    if (act("Rent down 5%", true, kInk)) { t.town.flats.setRent(m_site, shareOf(k.let() ? k.who.offer : k.rent, .95) / 50 * 50); say(true, "A new figure in the book."); }
    if (act("Rent up 5%", true, kInk)) { t.town.flats.setRent(m_site, shareOf(k.let() ? k.who.offer : k.rent, 1.05) / 50 * 50); say(true, k.let() ? "It is told on the stairs before it is told to them." : "A new figure in the book."); }
    if (act("Paint and floors " + tradeMoney(9000 + 7000 * (Cents)s.flat.rooms), k.fit < .95f, kInk)) { Cents c = 0; const bool ok = t.town.flats.doUp(m_site, t.town.bank, s.flat.rooms, c); say(ok, ok ? "It smells of paint, and of a new start." : "The bank account does not reach."); }
    if (k.fault != FlatFault::None && act("Mend " + tradeMoney(flatFaultCost(k.fault, 2)), true, kGold)) { Cents c = 0; const bool ok = t.town.flats.mend(m_site, t.town.bank, c); say(ok, ok ? "Done, and the stairs swept." : "The bank account does not reach."); }
    if (act(m_sure ? "Yes, sell it" : "Sell it", true, kBad)) {
        if (!m_sure) { m_sure = true; say(false, "For " + tradeMoney(shareOf(t.town.worth(m_site), .94)) + ". Press again if you mean it."); }
        else { m_sure = false; if (t.town.sell(m_site)) m_leave = true; else say(false, "What is owed on it is more than it brings."); }
        return;
    }
    if (k.fault != FlatFault::None) p.text(f.x0, y + 1.85f * L * (float)((n + 1) / 2) + .3f * L, std::string("Broken: ") + flatFaultName(k.fault), kBad, col);
    // ---- whoever lives there, or would like to
    const float x = f.x0 + col + .05f * f.w0, w = f.w0 - col - .05f * f.w0;
    y = f.y0;
    if (k.let()) {
        const TenantInfo& i = tenantInfo(k.who.kind);
        f.head(x, y, k.who.name());
        y += p.block(x, y, w, 2, i.what, kInk) + .2f * L;
        y += p.block(x, y, w, 3, std::string("\"") + i.says + "\"", kDim) + .3f * L;
        if (day - k.who.since >= 25) y += p.block(x, y, w, 3, i.known, kGold) + .3f * L;
        f.pair(x, y, w, "Here since", tradeDateText(k.who.since));
        f.gauge(x, y, w, "What they think of you", k.who.mood, k.who.mood > .7f ? "leaves you cake" : k.who.mood > .4f ? "says good morning" : k.who.mood > .22f ? "says good morning to the wall" : "is packing", k.who.mood > .4f ? kGood : kBad);
        f.pair(x, y, w, "Behind with", k.who.behind ? std::to_string(k.who.behind) + " weeks, " + tradeMoney(k.owes()) : "nothing", k.who.behind ? kBad : kGood);
        if (k.notice >= 0) f.pair(x, y, w, "Moves out", tradeDateText(k.notice), kGold);
        y += .4f * L;
        if (k.who.behind && f.button(x, y, w, "Forget what is owed", true, kInk)) { t.town.flats.forgive(m_site); say(true, "They do not know what to say, and say it for a quarter of an hour."); }
        y += 1.9f * L;
        if (f.button(x, y, w, "Give notice", k.notice < 0, kBad)) say(t.town.flats.giveNotice(m_site, day), "It is put under the door.");
        return;
    }
    f.head(x, y, "Those who came to look");
    int let = -1, c = 0;
    for (int i = 0; i < 3; ++i) {
        const Tenant& q = k.looks[i];
        if (!q.seed) continue;
        ++c;
        const TenantInfo& in_ = tenantInfo(q.kind);
        p.fill(x, y, w, 5.3f * L, kRow, p.u(9));
        p.text(x + p.cell, y + .25f * L, q.name(), kInk, w * .6f); p.right(x + w - p.cell, y + .25f * L, tradeMoney(q.offer) + " a week", q.offer >= k.rent ? kGood : kGold);
        p.text(x + p.cell, y + 1.3f * L, in_.what, kDim, w - 2 * p.cell);
        p.block(x + p.cell, y + 2.35f * L, w - 20 * p.cell, 2, std::string("\"") + in_.says + "\"", kInk);
        if (f.button(x + w - 17 * p.cell, y + 3.3f * L, 16 * p.cell, "Give the key", true, kGood)) let = i;
        y += 5.6f * L;
    }
    if (let >= 0) { const std::string who = k.looks[let].name(); say(t.town.flats.letTo(m_site, let, day, t.town.rand), who + " takes the key, and looks at it for a while."); }
    if (!c) p.block(x, y, w, 3, "Nobody this time. Others come in a few days; a lower rent brings more of them.", kDim);
}

// ================================ the auction =================================
void TradeDesk::room(Frame& f) {
    Trade& t = f.t; PagePen& p = f.p; TradeAuction& a = t.auction;
    const float L = f.L, col = .40f * f.w0;
    float y = f.y0;
    f.head(f.x0, y, "The catalogue");
    for (int i = 0; i < (int)a.lots().size(); ++i) {
        const Lot& l = a.lots()[(size_t)i];
        const bool now = a.sitting() && i == a.at(), gone = a.sitting() && i < a.at();
        p.fill(f.x0, y, col, 2.5f * L, now ? kPicked : kRow, p.u(9));
        p.text(f.x0 + p.cell, y + .15f * L, std::to_string(i + 1) + "  " + l.name, gone ? kFaint : now ? kGold : kInk, col - 2 * p.cell);
        p.text(f.x0 + 4 * p.cell, y + 1.2f * L, gone ? "gone" : "estimate " + tradeMoney(l.guess), kDim, col - 5 * p.cell);
        y += 2.65f * L;
    }
    const float x = f.x0 + col + .05f * f.w0, w = f.w0 - col - .05f * f.w0;
    y = f.y0;
    if (!a.sitting()) { p.block(x, y, w, 4, a.open(t.town.day(), (float)t.town.hour()) ? "The room is filling." : "The sale is over. The next one is on Saturday, at two.", kDim); return; }
    y += p.block(x, y, w, 4, a.said(), kInk) + .6f * L;
    if (a.at() < 0 || a.at() >= (int)a.lots().size()) return;
    const Lot& l = a.lots()[(size_t)a.at()];
    y += p.block(x, y, w, 3, l.line, kDim) + .6f * L;
    f.pair(x, y, w, "Bid", a.leader() < 0 ? "none yet" : tradeMoney(a.bid()), kGold);
    f.pair(x, y, w, "By", a.leader() < 0 ? "-" : TradeAuction::bidder(a.leader()), a.leader() == 0 ? kGood : kInk);
    f.gauge(x, y, w, "The hammer", a.left() / 9.0f, "", a.left() < 2.5f ? kBad : kGold);
    y += .4f * L;
    if (f.main(x, y, w, a.leader() == 0 ? "Yours, for the moment" : "Put your hand up: " + tradeMoney(a.next()), a.leader() != 0 && t.town.wealth() >= a.next())) a.raise(t.town);
    y += 2.4f * L;
    f.pair(x, y, w, "You could go to", tradeMoney(t.town.wealth()), kDim);
}
void TradeDesk::curios(Frame& f) {
    Trade& t = f.t; PagePen& p = f.p;
    const float L = f.L, rh = 4.4f * L;
    float y = f.y0;
    if (t.curios.empty()) { p.block(f.x0, y, f.w0, 3, "Nothing yet. Most people have a cupboard for it.", kDim); return; }
    const int fit = std::max(1, (int)(f.h0 / rh)), top = std::min(m_top, std::max(0, (int)t.curios.size() - fit));
    int look = -1, sell = -1, hang = -1;
    for (int i = top; i < (int)t.curios.size() && i < top + fit; ++i) {
        const Curio& c = t.curios[(size_t)i];
        p.fill(f.x0, y, f.w0, rh - 6 * p.s, kRow, p.u(9));
        p.text(f.x0 + p.cell, y + .2f * L, c.name(), kInk, .6f * f.w0); p.right(f.x0 + f.w0 - p.cell, y + .2f * L, "cost " + tradeMoney(c.paid) + (c.known ? ", worth " + tradeMoney(c.worth()) : ", catalogue " + tradeMoney(c.guess())), c.known ? (c.worth() > c.paid ? kGood : kBad) : kDim);
        p.text(f.x0 + p.cell, y + 1.25f * L, c.story(), c.known ? kGold : kDim, f.w0 - 2 * p.cell);
        const float bw = 24 * p.cell, by = y + 2.35f * L;
        const TradeFirm* at = c.shownAt ? t.town.firm(c.shownAt) : nullptr;
        if (f.button(f.x0 + p.cell, by, bw, "Have it looked at $20", !c.known, kInk)) look = i;
        if (f.button(f.x0 + p.cell + bw + 6 * p.s, by, bw, at ? "Hangs in " + at->name : "Hang it in a business", !t.town.firms.empty(), kInk)) hang = i;
        if (f.button(f.x0 + p.cell + 2 * (bw + 6 * p.s), by, bw, "Sell through the house", true, kBad)) sell = i;
        y += rh;
    }
    if (look >= 0) { const bool ok = t.appraise(look); say(ok, ok ? t.curios[(size_t)look].story() : "Twenty dollars, please."); }
    if (hang >= 0) { Curio& c = t.curios[(size_t)hang]; size_t k = 0; while (k < t.town.firms.size() && t.town.firms[k].id != c.shownAt) ++k; k = c.shownAt && k < t.town.firms.size() ? k + 1 : 0; c.shownAt = k < t.town.firms.size() ? t.town.firms[k].id : 0; say(true, c.shownAt ? "It hangs in " + t.town.firms[k].name + " now, and people come to look at it." : "Back into the cupboard."); }
    if (sell >= 0) { Cents c = 0; say(t.consign(sell, c), tradeMoney(c) + ", less the house's part."); }
}

} // namespace pm
