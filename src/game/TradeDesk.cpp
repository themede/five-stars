// TradeDesk.cpp - see TradeDesk.h. The business itself; the bank, the flat and the auction are in TradeDeskBank.cpp.
#include "TradeDeskFrame.h"

namespace pm {
using namespace pageink;

// ================================ the window ==================================
bool TradeDesk::Frame::press(float x, float y, float w, float h, const std::string& text, bool can, bool& lit) {
    const int i = (int)d.m_boxes.size();
    d.m_boxes.push_back({ x, y, w, h, text, can });
    const bool over = jobInside(in, x, y, w, h);
    if (over && moved) { d.m_focus = i; d.m_keys = false; }
    lit = i == d.m_focus && (over || d.m_keys);
    const bool hit = !taken && ((over && in.mouseClicked) || (i == d.m_focus && d.m_keys && in.navActivate));
    if (hit) taken = true;
    return hit;
}
bool TradeDesk::Frame::button(float x, float y, float w, const std::string& text, bool can, const UiColor& ink, bool on) {
    const float h = 1.55f * L, r = p.u(look::kRoundSmall);
    bool lit = false;
    const bool hit = press(x, y, w, h, text, can, lit);
    if (filled) p.q.soft({ x, y, w, h }, r, p.u(12), look::faded(kGold, lit ? .42f : .20f));
    p.fill(x, y, w, h, filled ? kGold : (on || lit) && can ? kPicked : can ? kRow : look::faded(kRow, 0.4f), r);
    if (!filled && !lit) p.q.outline({ x, y, w, h }, on ? look::faded(kGold, .7f) : can ? look::kLine : look::faded(look::kLine, 0.4f), r, p.q.hair());
    if (lit) p.edge(x, y, w, h, on || filled ? kInk : can ? kGold : kFaint, std::max(1.0f, 1.4f * p.s), r);
    const UiColor c = filled ? look::kOnLamp : on ? kGold : can ? ink : kFaint;
    const UiFont face = on || filled ? UiFont::TextStrong : UiFont::Text;
    const float pad = std::min(.8f * p.cell, .1f * w);
    // A sentence begins at the left; a word or two stand in the middle.
    if (sentences) p.text(x + 1.2f * p.cell, y + .27f * L, text, c, w - 2.4f * p.cell, face);
    else p.q.inBox(face, { x, y, w, h }, p.fit(text, w - 2 * pad, face), c);
    return hit && can;
}
bool TradeDesk::Frame::tab(float x, float y, float w, const std::string& text, bool waits, bool on) {
    const float h = 1.9f * L;
    bool lit = false;
    const bool hit = press(x, y, w, h, text, true, lit);
    if (lit) p.edge(x, y, w, h, d.m_keys ? kGold : look::faded(kGold, 0.0f), std::max(1.0f, 1.4f * p.s), p.u(look::kRoundSmall));
    p.q.inBox(UiFont::TextStrong, { x, y, w, h }, p.fit(text, w - p.cell, UiFont::TextStrong), waits ? kGold : on || lit ? kInk : kDim);
    if (on) {
        const look::Box b{ x + .15f * w, y + h - p.u(3), .7f * w, p.u(3) };
        p.q.soft(b, p.u(2), p.u(9), look::faded(kGold, 0.5f)); p.q.fill(b, kGold, p.u(1.5f));
    }
    return hit;
}
bool TradeDesk::Frame::pick(float x, float y, float w, float h, bool on) {
    bool lit = false;
    const bool hit = press(x, y, w, h, "", true, lit);
    p.fill(x, y, w, h, on ? kPicked : kRow, p.u(look::kRoundSmall));
    if (lit) p.edge(x, y, w, h, kGold, std::max(1.0f, 1.4f * p.s), p.u(look::kRoundSmall));
    return hit;
}
void TradeDesk::Frame::pair(float x, float& y, float w, const std::string& a, const std::string& b, const UiColor& c) {
    const std::wstring say = p.fit(b, .72f * w);
    p.text(x, y, a, kDim, w - p.width(say) - p.cell); p.right(x + w, y, say, c); y += 1.22f * L;
}
void TradeDesk::Frame::gauge(float x, float& y, float w, const std::string& a, float v, const std::string& b, const UiColor& c) {
    const std::wstring say = p.fit(b, .72f * w);
    p.text(x, y, a, kDim, w - p.width(say) - p.cell); p.right(x + w, y, say, kInk);
    p.bar(x, y + 1.14f * L, w, std::max(2.0f, .2f * L), v, c); y += 1.62f * L;
}
void TradeDesk::Frame::head(float x, float& y, const std::string& text) { p.text(x, y, text, kGold, PagePen::kAll, UiFont::TextStrong); y += 1.45f * L; }

void TradeDesk::open(TradePlace what, int site, Trade& t) {
    const std::vector<JobMark>* keep = trace;
    *this = TradeDesk();
    trace = const_cast<std::vector<JobMark>*>(keep);
    m_what = what; m_site = site;
    if (what == TradePlace::Site) {
        if (!t.town.owns(site)) { m_talk.begin(t.town.asked(site), .35f + t.career.asking() * 4.0f, true, tradeMix((uint32_t)site * 71u + (uint32_t)t.town.day()));
            if (t.isOut(site)) m_talk.end(); }
        else if (t.matters.at(site)) m_tab = tabs(t) - 1;                  // whoever waits comes first
    }
    if (what == TradePlace::Auction) t.auction.sit(t.town.day());
}
void TradeDesk::close(Trade& t) { if (m_what == TradePlace::Auction) t.auction.leave(); m_what = TradePlace::None; m_talk.end(); }

namespace {
std::vector<std::string> tabNames(TradePlace what, int site, const Trade& t) {
    if (what == TradePlace::Bank) return { "Account", "Loans", "Taxes" };
    if (what == TradePlace::Auction) return { "The room", "Your own things" };
    if (!t.town.owns(site)) return {};
    int n = 0; for (const Matter& m : t.matters.open()) n += m.firm == site;
    const std::string word = n ? "A word (" + std::to_string(n) + ")" : "A word";
    if (t.town.flats.find(site)) return { "The flat", word };
    int c = 0; for (const Contract& k : t.contracts.all()) c += k.firm == site && !k.signed_;
    return { "Today", "Goods", "Staff", "Fittings", c ? "Contracts (" + std::to_string(c) + ")" : "Contracts", "Books", word };
}
}
int TradeDesk::tabs(const Trade& t) const { return std::max(1, (int)tabNames(m_what, m_site, t).size()); }

void TradeDesk::frame(DevUI& ui, Trade& t, const DevUIInput& in, float w, float h, float dt) {
    if (!isOpen()) return;
    m_age += dt;
    // The pages want so many lines: where the window has fewer, the letters give way.
    const float us = std::max(ui.scale(), 0.6f), zoom = std::min({ 1.0f, .95f * w / (1160 * us), .94f * h / (730 * us) });
    PagePen pen(ui, w, h, trace, zoom);
    const bool moved = in.mouseX != m_mx || in.mouseY != m_my;
    m_mx = in.mouseX; m_my = in.mouseY;
    // The arrows: to the nearest button that way, going by where they were a frame ago.
    if ((in.navUp || in.navDown || in.navLeft || in.navRight) && !m_boxes.empty()) {
        m_focus = std::min(std::max(m_focus, 0), (int)m_boxes.size() - 1);
        if (m_keys) {
            const Box& a = m_boxes[(size_t)m_focus];
            const float ax = a.x + .5f * a.w, ay = a.y + .5f * a.h;
            int best = -1; float most = 1e9f;
            for (int i = 0; i < (int)m_boxes.size(); ++i) {
                if (i == m_focus) continue;
                const Box& b = m_boxes[(size_t)i];
                const float dx = b.x + .5f * b.w - ax, dy = b.y + .5f * b.h - ay;
                const float go = in.navUp ? -dy : in.navDown ? dy : in.navLeft ? -dx : dx;
                const float off = in.navUp || in.navDown ? std::max(0.0f, std::fabs(dx) - .5f * (a.w + b.w)) + .05f * std::fabs(dx) : std::fabs(dy) * 3.0f;
                if (go > 2.0f && go + 2.5f * off < most) { most = go + 2.5f * off; best = i; }
            }
            if (best >= 0) m_focus = best;
        }
        m_keys = true;
    }
    m_boxes.clear();
    ui.fillRect(0, 0, w, h, UiColor(0.010f, 0.014f, 0.022f, .42f));
    Frame f(*this, t, pen, in, moved);
    const float s = pen.s, L = pen.line, pad = 22 * s, W = std::min(w * .95f, 1260 * s), H = std::min(h * .94f, 780 * s), X = std::floor(.5f * (w - W)), Y = std::floor(.5f * (h - H));
    pen.q.glass({ X, Y, W, H }, UiColor(look::kPlate.r, look::kPlate.g, look::kPlate.b, 0.86f));
    // The head: what it is, and the money.
    const TradeSpot* spot = m_what == TradePlace::Site ? t.town.sites.find(m_site) : nullptr;
    const std::string name = m_what == TradePlace::Bank ? "First Avenue Savings" : m_what == TradePlace::Auction ? "The auction house" : spot ? spot->name() : "";
    const float big = ui.lineHeight(UiFont::Display), low = ui.lineHeight(UiFont::Caption), top = Y + 12 * s;
    float purse = X + W - pad;
    const auto sum = [&](const char* label, Cents c, const UiColor& ink) {
        const std::wstring m = look::widen(tradeMoney(c));
        const float wide = std::max(pen.width(m, UiFont::Head), pen.width(std::string(label), UiFont::Caption));
        pen.right(purse, top + 3 * s, std::string(label), kDim, UiFont::Caption);
        pen.right(purse, top + 3 * s + low, m, ink, UiFont::Head);
        purse -= wide + 26 * s;
    };
    sum("In the bank", t.town.bank.balance(), t.town.bank.balance() < 0 ? kBad : kInk);
    sum("In your pocket", t.town.pocket(), kInk);
    pen.text(X + pad, top, name, kInk, purse - X - pad, UiFont::Display);
    pen.text(X + pad, top + big, tradeDateText(std::max(0, t.town.day())) + (spot ? "   " + (spot->isFlat ? spot->flat.street : spot->site.street) : m_what == TradePlace::Bank ? "   the city's rate " + tradePercent(t.town.bank.base()) : ""), kDim, W - 2 * pad);
    const std::vector<std::string> tab = tabNames(m_what, m_site, t);
    float y = top + big + 1.6f * L;
    m_tab = std::min(std::max(m_tab, 0), std::max(0, (int)tab.size() - 1));
    if (!tab.empty()) {
        pen.fill(X + pad, y + 1.9f * L - pen.q.hair(), W - 2 * pad, pen.q.hair(), look::kLine);
        const float tw = std::min((W - 2 * pad) / (float)tab.size(), 190 * s);
        for (int i = 0; i < (int)tab.size(); ++i)
            if (f.tab(X + pad + tw * (float)i, y, tw, tab[(size_t)i], tab[(size_t)i].back() == ')', i == m_tab)) { m_tab = i; m_top = m_pick = 0; m_sure = false; }
        y += 2.5f * L;
    }
    f.x0 = X + pad; f.y0 = y; f.w0 = W - 2 * pad; f.h0 = Y + H - 2.6f * L - y;
    if (in.wheel != 0) m_top = std::max(0, m_top - (int)(in.wheel > 0 ? 1 : -1));
    if (m_what == TradePlace::Bank) { if (m_tab == 0) account(f); else if (m_tab == 1) loans(f); else tax(f); }
    else if (m_what == TradePlace::Auction) { if (m_tab == 0) room(f); else curios(f); }
    else if (!spot) m_leave = true;
    else if (!t.town.owns(m_site)) sale(f);
    else if (t.town.flats.find(m_site)) { if (m_tab == 0) flat(f); else letters(f); }
    else switch (m_tab) { case 0: overview(f); break; case 1: goods(f); break; case 2: people(f); break; case 3: fittings(f); break; case 4: contracts(f); break; case 5: books(f); break; default: letters(f); }
    // The foot: the last word, and the way out.
    f.sentences = false;
    const float fy = Y + H - 2.1f * L, lw = std::max(11 * pen.cell, pen.width(std::string("Leave")) + 3 * pen.cell);
    if (m_age < 9 && !m_said.empty()) pen.text(X + pad, fy + .27f * L, m_said, m_good ? kGood : kBad, W - 3 * pad - lw);
    else pen.q.prompt(X + pad, fy + .5f * (1.55f * L - pen.q.capHeight()), { { { L"\u2190", L"\u2191", L"\u2192", L"\u2193" }, look::say(L"choose") }, { { L"Enter" }, look::say(L"press") }, { { L"Esc" }, look::say(L"leave") } }, look::kSoft, false, look::Cap::Menu, 0.0f);
    if (f.button(X + W - pad - lw, fy, lw, "Leave", true, kInk)) m_leave = true;
}

void TradeDesk::chart(Frame& f, float x, float y, float w, float h, const float* v, int n, const std::string& title) {
    PagePen& p = f.p;
    p.fill(x, y, w, h, kRow, p.u(9));
    p.text(x + p.cell, y + .3f * f.L, title, kDim, w - 2 * p.cell);
    if (n < 2) { p.text(x + p.cell, y + .5f * h, "The first figures come at midnight.", kFaint, w - 2 * p.cell); return; }
    float lo = 0, hi = 0;
    for (int i = 0; i < n; ++i) { lo = std::min(lo, v[i]); hi = std::max(hi, v[i]); }
    if (hi - lo < 1) hi = lo + 1;
    const float top = y + 1.7f * f.L, high = h - 2.1f * f.L, step = (w - 2 * p.cell) / (float)n, zero = top + high * hi / (hi - lo);
    for (int i = 0; i < n; ++i) { const float a = top + high * (hi - v[i]) / (hi - lo); p.fill(x + p.cell + step * (float)i, std::min(a, zero), std::max(1.0f, step * .74f), std::max(1.0f, std::fabs(zero - a)), look::faded(v[i] >= 0 ? kGood : kBad, .85f), std::min(.18f * step, p.u(3))); }
    p.fill(x + p.cell, zero, w - 2 * p.cell, 1, kFaint);
    p.right(x + w - p.cell, y + .3f * f.L, tradeMoney((Cents)(hi * 100)), kDim);
}

// ================================ to be had ===================================
void TradeDesk::sale(Frame& f) {
    Trade& t = f.t; PagePen& p = f.p;
    const TradeSpot& s = *t.town.sites.find(m_site);
    const float col = .47f * f.w0, L = f.L;
    float y = f.y0;
    auto words = [](float v) { return v > 1.12f ? "a great many" : v > .97f ? "many" : v > .87f ? "enough" : "not so many"; };
    if (s.isFlat) {
        f.head(f.x0, y, "A flat to let out");
        y += p.block(f.x0, y, col, 4, "It brings its rent every Sunday, if whoever lives in it can and will. Three people come to look at it as soon as it is yours.", kInk) + .6f * L;
        f.pair(f.x0, y, col, "Rooms", std::to_string(s.flat.rooms));
        f.gauge(f.x0, y, col, "Light", s.flat.light, s.flat.light > .7f ? "all day" : s.flat.light > .4f ? "in the mornings" : "one hour, in June");
        f.gauge(f.x0, y, col, "Quiet", s.flat.quiet, s.flat.quiet > .7f ? "one hears clocks" : s.flat.quiet > .3f ? "a street" : "the train, every six minutes");
        f.pair(f.x0, y, col, "Usual rent", tradeMoney(s.flat.rent) + " a week", kGood);
        f.pair(f.x0, y, col, "Dues and heat", tradeMoney(shareOf(s.flat.rent, .16)) + " a week", kBad);
        f.pair(f.x0, y, col, "Pays for itself in", std::to_string((int)(s.flat.price / std::max<Cents>(1, shareOf(s.flat.rent, .72)))) + " weeks");
    } else {
        const FirmInfo& i = firmInfo(s.site.kind);
        f.head(f.x0, y, i.name);
        y += p.block(f.x0, y, col, 3, i.line, kInk) + .6f * L;
        f.gauge(f.x0, y, col, "People who pass", s.site.foot / 1.4f, words(s.site.foot));
        f.gauge(f.x0, y, col, "What they have on them", s.site.purse / 1.4f, words(s.site.purse));
        f.gauge(f.x0, y, col, "Offices about", s.site.offices, s.site.offices > .6f ? "busy at noon" : "few");
        f.gauge(f.x0, y, col, "People who live here", s.site.homes, s.site.homes > .6f ? "mornings and evenings" : "few");
        f.gauge(f.x0, y, col, "The night", s.site.night, s.site.night > .5f ? "awake" : "asleep");
        f.pair(f.x0, y, col, "Rent for the ground", tradeMoney(s.site.rent) + " a week", kBad);
        f.pair(f.x0, y, col, "Usual hours", std::to_string(i.open) + ":00 - " + std::to_string(i.shut) + ":00");
        y += .4f * L;
        const std::string pay = tradeMoney(t.career.wage(s.site.kind));
        if (f.button(f.x0, y, col, "Work a shift here: about " + pay + " and what is in the jar", true, kWay)) { const char* no = t.startWork(m_site); if (no) say(false, no); else m_leave = true; }
        y += 1.9f * L;
        p.text(f.x0, y, std::string("You are: ") + workRankName(t.career.rank()) + ", " + std::to_string(t.career.shifts) + " shifts", kDim, col);
    }
    // ---- the talk
    const float x = f.x0 + col + .06f * f.w0, w = f.w0 - col - .06f * f.w0;
    y = f.y0;
    f.head(x, y, "The price");
    const Cents asks = m_talk.state() == TradeHaggle::Idle ? t.town.asked(m_site) : m_talk.asks();
    f.pair(x, y, w, "He asks", tradeMoney(asks), kInk);
    if (asks < m_talk.first()) f.pair(x, y, w, "At first", tradeMoney(m_talk.first()), kFaint);
    f.gauge(x, y, w, "His patience", m_talk.patience(), "", m_talk.patience() > .5f ? kGood : kBad);
    y += p.block(x, y, w, 3, m_talk.said(), kInk) + .5f * L;
    if (m_talk.state() == TradeHaggle::Talking) {
        const float bw = (w - 12 * p.s) / 3;
        for (int i = 0; i < 3; ++i) { const Cents c = m_talk.offerFor(i); if (f.button(x + (bw + 6 * p.s) * (float)i, y, bw, "Offer " + tradeMoney(c), true, kInk)) m_talk.offer(c); }
        y += 1.85f * L;
        static const char* const what[] = { "", "Point at what is wrong", "Put money on the table", "Praise it", "Go to the door" };
        for (int i = 1; i < 5; ++i) if (f.button(x + (i % 2 ? 0 : (w + 6 * p.s) * .5f), y + (i > 2 ? 1.85f * L : 0), (w - 6 * p.s) * .5f, what[i], m_talk.can((HaggleMove)i), kInk)) m_talk.move((HaggleMove)i);
        y += 3.9f * L;
    }
    if (m_talk.state() == TradeHaggle::Gone && !t.isOut(m_site)) t.walkedOut(m_site);
    if (t.isOut(m_site)) { p.block(x, y, w, 2, "He will not talk about it any more today. Tomorrow is another day.", kDim); return; }
    // ---- how it is paid
    f.head(x, y, "Paid with");
    static const double part[3] = { 0, .4, .7 };
    const float bw = (w - 12 * p.s) / 3;
    for (int i = 0; i < 3; ++i) if (f.button(x + (bw + 6 * p.s) * (float)i, y, bw, i ? "Loan " + tradeMoney(shareOf(asks, part[i])) : "Your own", true, kInk, m_loan == i)) m_loan = i;
    y += 1.9f * L;
    const Cents loan = shareOf(asks, part[m_loan]);
    LoanTerms terms;
    if (loan > 0) {
        terms = t.town.bank.terms(s.isFlat ? LoanKind::Mortgage : LoanKind::Business, loan, s.isFlat ? 104 : 52, t.town.weekly(), asks, m_site);
        if (terms.ok) f.pair(x, y, w, tradePercent(terms.rate) + " a year", tradeMoney(terms.weekly, true) + " every Friday");
        else y += p.block(x, y, w, 2, "The bank: " + terms.why, kBad);
    }
    const Cents own = asks - loan;
    f.pair(x, y, w, "Out of your own", tradeMoney(own), own <= t.town.wealth() ? kGood : kBad);
    y += .3f * L;
    const char* no = t.town.cannotBuy(m_site);
    const bool can = !no && own <= t.town.wealth() && (loan == 0 || terms.ok);
    if (f.main(x, y, w, no ? no : "Take it for " + tradeMoney(asks), can)) {
        t.town.agree(m_site, asks, 2);
        if (t.town.buy(m_site, loan)) { say(true, "It is yours. The keys are heavier than they look."); m_talk.end(); m_tab = 0; }
        else say(false, "The bank has thought better of it.");
    }
}

// ================================ today =======================================
void TradeDesk::overview(Frame& f) {
    Trade& t = f.t; PagePen& p = f.p; TradeFirm& k = *t.town.firm(m_site);
    const float L = f.L, col = .36f * f.w0, gap = .03f * f.w0, x2 = f.x0 + col + gap, w2 = f.w0 - col - gap;
    float y = f.y0;
    const bool sealed = k.sealed >= t.town.day();
    p.text(f.x0, y, sealed ? "Closed by the city until " + tradeDateText(k.sealed + 1) : k.shut ? "Shut, by you" : k.isOpen(t.town.day(), t.town.hour()) ? "Open now" : "Shut until " + std::to_string(k.open) + ":00", sealed || k.shut ? kBad : kGood, col); y += 1.5f * L;
    f.gauge(f.x0, y, col, "What people say", k.fame, jobText("%.1f of 5", (double)k.stars()), kGold);
    f.gauge(f.x0, y, col, "What you hand over the counter", k.quality, tradePercent(k.quality), kGood);
    f.gauge(f.x0, y, col, "Clean", k.clean, tradePercent(k.clean), k.clean > .5f ? kGood : kBad);
    f.gauge(f.x0, y, col, "In working order", k.fit, tradePercent(k.fit), k.fit > .5f ? kGood : kBad);
    if (k.rival > .02f) f.gauge(f.x0, y, col, "Gone to the rival", k.rival, tradePercent(k.rival), kBad);
    f.pair(f.x0, y, col, "In the box", tradeMoney(k.box, true));
    if (k.owed > 0) f.pair(f.x0, y, col, "Rent owed", tradeMoney(k.owed), kBad);
    f.pair(f.x0, y, col, "Rent, a week", tradeMoney(k.site.rent));
    f.pair(f.x0, y, col, "Licence until", tradeDateText(k.licenceTill), k.licenceTill - t.town.day() < 15 ? kBad : kInk);
    if (k.info().units) f.pair(f.x0, y, col, std::string(k.info().unit) + "s", std::to_string(k.units) + " of " + std::to_string(k.info().unitsMost));
    f.pair(f.x0, y, col, "Somebody would give", tradeMoney(k.value(t.town.market)), kGood);
    // ---- the figures
    float yy = f.y0;
    const float third = (w2 - 2 * gap) / 3;
    auto book = [&](float x, const char* name, const DayBook& b) {
        float q = yy;
        p.fill(x, q, third, 7.3f * L, kRow, p.u(9));
        const float in_ = 1.3f * p.cell, third_ = third - 2 * in_; x += in_; q += .55f * L;
        p.text(x, q, name, kGold, third_, UiFont::TextStrong); q += 1.45f * L;
        f.pair(x, q, third_, "Sales", tradeMoney(b.sales)); f.pair(x, q, third_, "Costs, tax", tradeMoney(-(b.costs() + b.tax)), kDim);
        f.pair(x, q, third_, "Left over", tradeMoney(b.profit()), b.profit() >= 0 ? kGood : kBad); f.pair(x, q, third_, std::string(1, (char)std::toupper(k.info().custom[0])) + (k.info().custom + 1), std::to_string(b.served));
    };
    book(x2, "Today so far", k.today); book(x2 + third + gap, "Yesterday", k.yesterday); book(x2 + 2 * (third + gap), "This week", k.week);
    yy += 7.8f * L;
    chart(f, x2, yy, w2, 7.0f * L, k.trailProfit.v, k.trailProfit.n, "What was left, day by day"); yy += 7.5f * L;
    // Why people went away: the one thing to see to.
    const DayBook& b = k.yesterday.served + k.yesterday.away > 0 ? k.yesterday : k.today;
    std::string why = "Nobody was sent away yesterday.";
    if (b.away > b.dear && b.away > b.none && b.away > b.served / 12) why = std::to_string(b.away) + " did not want to wait. More hands on the shift, or quicker ones.";
    else if (b.none > b.dear && b.none > b.served / 12) why = std::to_string(b.none) + " asked for what was gone. Order for more days.";
    else if (b.dear > b.served / 12) why = std::to_string(b.dear) + " thought it too dear.";
    if (!k.onShift(t.town.day(), Shift::Morning) && !k.onShift(t.town.day(), Shift::Evening)) why = "Nobody works here today. A door without anybody behind it sells nothing.";
    yy += p.block(x2, yy, w2, 2, why, kInk) + .5f * L;
    // ---- what can be done
    const float bw = (w2 - 12 * p.s) / 3;
    int n = 0;
    auto act = [&](const std::string& s, bool can, const UiColor& c) { const bool r = f.button(x2 + (bw + 6 * p.s) * (float)(n % 3), yy + 1.85f * L * (float)(n / 3), bw, s, can, c); ++n; return r; };
    if (act("Stand there yourself", !sealed, kWay)) { const char* no = t.startWork(m_site); if (no) say(false, no); else m_leave = true; }
    if (act(k.shut ? "Open again" : "Shut for now", true, kInk)) { k.shut = !k.shut; say(true, k.shut ? "The sign is turned round." : "Open now."); }
    const Cents sc = t.town.serviceCost(k);
    if (act("Clean and mend " + tradeMoney(sc), k.fit < .97f, kInk)) say(t.town.service(m_site), "Everything runs, and everything shines.");
    if (k.info().units && act(std::string("One more ") + k.info().unit + " " + tradeMoney(shareOf(k.info().unitCents, t.town.market.index())), k.units < k.info().unitsMost, kInk)) { const bool ok = t.town.unit(m_site); say(ok, ok ? "It is delivered in the afternoon." : "There is not enough for it."); }
    for (int i = 0; i < 2; ++i) if (act((i ? "Posters " : "Leaflets ") + tradeMoney(TradeTown::leafletCost(i ? 2 : 1)), k.advert < (i ? .6f : .3f), kInk)) { const bool ok = t.town.leaflets(m_site, i ? 2 : 1); say(ok, ok ? "By evening half the street has read it, and the other half has stepped on it." : "There is not enough for it."); }
    if (act(k.insured ? "Insured. End it" : "Insure it", true, k.insured ? kGood : kInk)) { k.insured = !k.insured; say(true, k.insured ? "Glass, fire, and people who fall over things." : "From tonight every window is your own."); }
    if (act("Box to the bank", k.box > 0, kInk)) { t.town.bank.receive(k.box, k.name + ": the box"); k.box = 0; say(true, "Counted, twice, and carried over."); }
    if (act(m_sure ? "Yes, sell it" : "Sell it", true, kBad)) {
        if (!m_sure) { m_sure = true; say(false, "For " + tradeMoney(shareOf(t.town.worth(m_site), .94)) + ", at once. Press again if you mean it."); }
        else { const bool ok = t.town.sell(m_site); m_sure = false; if (ok) m_leave = true; else say(false, "What is owed on it is more than it brings."); }
    }
}

// ================================ goods =======================================
void TradeDesk::goods(Frame& f) {
    Trade& t = f.t; PagePen& p = f.p; TradeFirm& k = *t.town.firm(m_site);
    const float L = f.L, s = p.s, col = .60f * f.w0;
    const std::vector<Ware>& ws = firmWares(k.kind);
    float y = f.y0;
    const float bx = f.x0 + col - 17.5f * p.cell - 8 * s, c3 = bx - 3 * p.cell, c2 = c3 - 9 * p.cell, c1 = c2 - 9 * p.cell;
    p.text(f.x0, y, "On the card", kGold); p.right(c1, y, "goods", kDim); p.right(c2, y, "usual", kDim); p.right(c3, y, "yours", kDim); y += 1.4f * L;
    const float rh = std::min(1.95f * L, (f.h0 - 1.4f * L) / (float)std::max<size_t>(1, ws.size()));
    for (int i = 0; i < (int)ws.size(); ++i) {
        const Ware& w = ws[(size_t)i];
        const bool can = w.needs < 0 || k.has(w.needs);
        const float ty = y + .27f * L;
        p.text(f.x0, ty, w.name, !can ? kFaint : k.sells[i] ? kInk : kDim, can ? c1 - 8 * p.cell - f.x0 : .30f * col);
        if (!can) { p.text(f.x0 + .33f * col, ty, "needs: " + std::string(firmGear(k.kind)[(size_t)w.needs].name), kFaint, .6f * col); y += rh; continue; }
        p.right(c1, ty, tradeMoney(t.town.market.cost(w.of), true), kDim);
        p.right(c2, ty, tradeMoney(k.usual(i), true), kDim);
        p.right(c3, ty, tradeMoney(k.asks(i, t.town.market), true), k.price[i] > 1.12f ? kBad : k.price[i] < .92f ? kGood : kInk);
        const float b = 3.2f * p.cell;
        if (f.button(bx, y, b, "-", k.price[i] > .55f, kInk)) k.price[i] = std::max(.5f, k.price[i] - .05f);
        if (f.button(bx + b + 4 * s, y, b, "+", k.price[i] < 1.95f, kInk)) k.price[i] = std::min(2.0f, k.price[i] + .05f);
        if (f.button(bx + 2 * (b + 4 * s), y, 10 * p.cell, k.sells[i] ? "sold" : "not sold", true, k.sells[i] ? kGood : kDim)) k.sells[i] = !k.sells[i];
        y += rh;
    }
    // ---- what is in the stores
    const float x = f.x0 + col + .03f * f.w0, w = f.w0 - col - .03f * f.w0;
    y = f.y0;
    f.head(x, y, "In the stores");
    std::vector<Good> use;
    for (const Ware& q : ws) if (q.needs < 0 || k.has(q.needs)) for (int i = 0; i < q.of.parts(); ++i) if (std::find(use.begin(), use.end(), q.of.part[i].good) == use.end()) use.push_back(q.of.part[i].good);
    const int fits = std::max(3, (int)((f.h0 - 9.2f * L) / (2.15f * L)));
    const int top = std::min(m_top, std::max(0, (int)use.size() - fits));
    for (int i = top; i < (int)use.size() && i < top + fits; ++i) {
        const Good g = use[(size_t)i];
        const float need = k.needs(g), days = need > 0 ? k.pantry[(int)g] / need : k.pantry[(int)g] > 0 ? 9.0f : 0;
        const float lv = t.town.market.level(g);
        const std::string why = t.town.market.why(g);
        const float bw = 8.5f * p.cell, ty = y;
        p.text(x, ty, look::capital(phrase(goodInfo(g).name)), kInk, w - bw - 16 * p.cell);
        p.right(x + w - bw - p.cell, ty, jobText("%.1f days", (double)std::min(days, 99.0f)), days < .7f ? kBad : kDim);
        p.text(x, ty + .98f * L, tradeMoney((Cents)(t.town.market.price(g) * k.deal[(int)g]), true) + "/" + goodInfo(g).unit + (k.deal[(int)g] < .99f ? ", by contract" : lv > 1.12f ? why.empty() ? ", dear" : ", " + why : lv < .9f ? ", cheap" : ""), lv > 1.12f ? kBad : lv < .9f ? kGood : kFaint, w - bw - p.cell);
        const float amount = std::max(1.0f, std::floor(std::max(need, .5f) * 2.0f));
        if (f.button(x + w - bw, y, bw, "2 days", true, kInk)) { const Cents c = k.orderCost(t.town.market, g, amount); const bool ok = k.buyGoods(t.town.market, t.town.bank, g, amount); say(ok, ok ? tradeCount(amount) + " " + goodInfo(g).unit + " for " + tradeMoney(c, true) : "There is not enough for it."); }
        y += 2.15f * L;
    }
    if ((int)use.size() > fits) { p.text(x, y, jobText("%d more: the wheel", (int)use.size() - fits), kFaint, w * .6f); if (f.button(x + w - 11 * p.cell, y, 11 * p.cell, "Next", true, kDim)) m_top = top + fits >= (int)use.size() ? 0 : top + fits; }
    y = f.y0 + f.h0 - 5.4f * L;
    f.head(x, y, "The morning's order");
    if (f.button(x, y, .52f * w, k.orders ? "made by itself" : "only by hand", true, k.orders ? kGood : kBad)) k.orders = !k.orders;
    if (f.button(x + .55f * w, y, .10f * w, "-", k.cover > .7f, kInk)) k.cover = std::max(.6f, k.cover - .2f);
    if (f.button(x + .66f * w, y, .10f * w, "+", k.cover < 6, kInk)) k.cover = std::min(6.0f, k.cover + .2f);
    p.text(x + .78f * w, y + .27f * L, jobText("%.1f days", (double)k.cover), kInk, .22f * w); y += 1.9f * L;
    p.text(x, y, jobText("There is room for %.1f days", (double)k.store()), kFaint, w);
}

// ================================ people ======================================
void TradeDesk::people(Frame& f) {
    Trade& t = f.t; PagePen& p = f.p; TradeFirm& k = *t.town.firm(m_site);
    const float L = f.L, s = p.s, col = .485f * f.w0, x2 = f.x0 + .515f * f.w0;
    const int day = t.town.day();
    float y = f.y0;
    f.head(f.x0, y, "Those who work here");
    if (k.staff.empty()) p.block(f.x0, y, col, 2, "Nobody. The keys hang on their nail.", kBad);
    const float rh = 4.05f * L;
    const int fit = std::max(1, (int)((f.h0 - 1.4f * L) / rh)), top = std::min(m_top, std::max(0, (int)k.staff.size() - fit));
    auto feel = [](float m) { return m > .8f ? "would not work anywhere else" : m > .55f ? "content" : m > .35f ? "grumbles" : m > .18f ? "looks at the door" : "has one foot outside"; };
    auto grade = [](float v) { return v > .8f ? "excellent" : v > .6f ? "good" : v > .4f ? "fair" : v > .22f ? "poor" : "hopeless"; };
    int gone = -1;
    for (int i = top; i < (int)k.staff.size() && i < top + fit; ++i) {
        Worker& w = k.staff[(size_t)i];
        p.fill(f.x0, y, col, rh - 5 * s, kRow, p.u(9));
        const float x = f.x0 + .7f * p.cell, ww = col - 1.4f * p.cell;
        p.text(x, y + .15f * L, w.name() + ", " + workRoleName(w.role), kInk, ww * .72f); p.right(x + ww, y + .15f * L, tradeMoney(w.wage, true), kGold);
        const std::string hand = w.known(day) ? std::string("hand ") + grade(w.hand) + ", manner " + grade(w.manner) + (w.honest < .45f ? ", counts slowly" : "") : "too new to say";
        p.text(x, y + 1.15f * L, hand + (w.trait != WorkTrait::None && w.known(day) ? ". " + std::string(traitInfo(w.trait).name) : ""), kDim, ww);
        const bool ill = w.sickTill >= day, away = w.awayTill >= day;
        p.text(x, y + 2.52f * L, ill ? "in bed" : away ? "not here today" : feel(w.mood), ill || w.mood < .35f ? kBad : kGood, ww - 3 * 9.6f * p.cell - 10 * s);
        const float bw = 9.6f * p.cell, by = y + 2.25f * L, bx = x + ww;
        if (f.button(bx - 3 * bw - 8 * s, by, bw, shiftName(w.shift), true, kInk)) { w.shift = (Shift)(((int)w.shift + 1) % 3); say(true, w.first() + ": from tomorrow, " + shiftName(w.shift) + "."); }
        if (f.button(bx - 2 * bw - 4 * s, by, bw, "+ 5%", w.asked < day, kInk)) { w.wage = shareOf(w.wage, 1.05); w.asked = day; w.mood = std::min(1.0f, w.mood + .10f); say(true, w.first() + " says thank you, and means it."); }
        if (f.button(bx - bw, by, bw, "Let go", true, kBad)) gone = w.id;
        y += rh;
    }
    if (gone >= 0) { const Worker* w = k.worker(gone); const std::string n = w ? w->first() : ""; t.town.fire(m_site, gone); say(true, n + " hangs up the apron."); }
    if ((int)k.staff.size() > fit) { if (f.button(f.x0 + col - 11 * p.cell, f.y0 - .3f * L, 11 * p.cell, "Next", true, kDim)) m_top = top + fit >= (int)k.staff.size() ? 0 : top + fit; }
    // ---- those who would like to
    y = f.y0;
    f.head(x2, y, "Looking for work");
    const std::vector<Worker> all = t.town.hands.all();
    int shown = 0;
    static const Shift sh[3] = { Shift::Morning, Shift::Evening, Shift::Night };
    for (int round = 0; round < 2; ++round) for (const Worker& w : all) {
        const bool fits = w.role == k.info().role;
        if (fits != (round == 0) || y + rh > f.y0 + f.h0) continue;
        if (round == 1 && w.role != WorkRole::Porter && w.role != WorkRole::Guard && !(k.kind == FirmKind::CabFirm && w.role == WorkRole::Dispatcher)) continue;
        ++shown;
        p.fill(x2, y, col, rh - 5 * s, kRow, p.u(9));
        const float x = x2 + .7f * p.cell, ww = col - 1.4f * p.cell;
        p.text(x, y + .15f * L, w.name() + ", " + workRoleName(w.role), kInk, ww * .72f); p.right(x + ww, y + .15f * L, tradeMoney(w.wage, true), kGold);
        // What they say of themselves, not what is so.
        const float claim = 1.0f + .01f * (float)w.claims;
        p.text(x, y + 1.15f * L, std::string("says: hand ") + grade(std::min(1.0f, w.hand * claim)) + ", manner " + grade(std::min(1.0f, w.manner * claim)), kDim, ww);
        const float bw = 11.0f * p.cell, by = y + 2.25f * L;
        for (int i = 0; i < 3; ++i) if (f.button(x + (bw + 4 * s) * (float)i, by, bw, shiftName(sh[i]), !fits || t.town.freeSpot(k, sh[i]) > 0, kGood)) { const bool ok = t.town.hire(m_site, w.id, sh[i]); say(ok, ok ? w.first() + " begins tomorrow." : "There is no room on that shift."); }
        y += rh;
    }
    if (!shown) p.block(x2, y, col, 3, std::string("No ") + workRoleName(k.info().role) + " is looking for work this week. New ones come every few days.", kDim);
}

// ================================ fittings ====================================
void TradeDesk::fittings(Frame& f) {
    Trade& t = f.t; PagePen& p = f.p; TradeFirm& k = *t.town.firm(m_site);
    const std::vector<Gear>& g = firmGear(k.kind);
    const float L = f.L, col = .49f * f.w0, rh = std::min(4.4f * L, f.h0 / (float)((g.size() + 1) / 2));
    for (int i = 0; i < (int)g.size(); ++i) {
        const float x = f.x0 + (i % 2 ? .51f * f.w0 : 0), y = f.y0 + rh * (float)(i / 2);
        const bool have = k.has(i);
        p.fill(x, y, col, rh - 6 * p.s, have ? look::faded(kGood, .11f) : kRow, p.u(9));
        p.text(x + p.cell, y + .2f * L, g[(size_t)i].name, have ? kGood : kInk, col - 2 * p.cell);
        std::string does;
        auto add = [&](float v, const char* n) { if (v > .001f) does += (does.empty() ? "" : ", ") + std::string(n) + " +" + std::to_string((int)(v * 100 + .5f)) + "%"; };
        add(g[(size_t)i].speed, "speed"); add(g[(size_t)i].taste, "quality"); add(g[(size_t)i].draw, "people"); add(g[(size_t)i].watch, "eyes on the till");
        if (g[(size_t)i].store > 0) does += (does.empty() ? "" : ", ") + std::string("room for goods");
        const Cents c = shareOf(g[(size_t)i].cents, t.town.market.index());
        const float bw = 15 * p.cell;
        p.block(x + p.cell, y + 1.2f * L, col - 2 * p.cell, 1, g[(size_t)i].line, kDim);
        p.text(x + p.cell, y + 2.4f * L, does, kWay, col - bw - 3 * p.cell);
        if (have) p.right(x + col - p.cell, y + 2.4f * L, "there", kGood);
        else if (f.button(x + col - bw - p.cell, y + 2.25f * L, bw, "Buy " + tradeMoney(c), t.town.wealth() >= c, kGold)) { const bool ok = t.town.gear(m_site, i); say(ok, ok ? std::string(g[(size_t)i].name) + ": it stands there as if it always had." : "There is not enough for it."); }
    }
}

// ================================ contracts ===================================
void TradeDesk::contracts(Frame& f) {
    Trade& t = f.t; PagePen& p = f.p; TradeFirm& k = *t.town.firm(m_site);
    const float L = f.L, rh = 4.6f * L;
    float y = f.y0;
    y += p.block(f.x0, y, f.w0, 2, "So many a day at a price that does not move. What it costs to make moves with the market: that is the risk, and the pleasure.", kDim) + .5f * L;
    int n = 0, act = -1; bool sign = false;
    for (const Contract& c : t.contracts.all()) {
        if (c.firm != m_site || y + rh > f.y0 + f.h0) continue;
        ++n;
        const Cents cost = t.contracts.costToday(t.town, c);
        p.fill(f.x0, y, f.w0, rh - 6 * p.s, kRow, p.u(9));
        const float x = f.x0 + p.cell, w = f.w0 - 2 * p.cell, bw = 20 * p.cell;
        p.text(x, y + .2f * L, std::string(1, (char)std::toupper(c.with[0])) + c.with.substr(1), c.signed_ ? kGood : kGold, w * .6f);
        p.right(x + w, y + .2f * L, c.signed_ ? jobText("%d days left", c.left) : jobText("%d weeks", c.days / 7), kDim);
        p.text(x, y + 1.35f * L, std::to_string(c.aDay) + " a day: " + firmWares(k.kind)[(size_t)std::min<int>(c.ware, (int)firmWares(k.kind).size() - 1)].name + ", at " + tradeMoney(c.each, true) + ". Today one costs " + tradeMoney(cost, true) + " to make", kInk, w);
        const Cents left = (c.each - cost) * c.aDay;
        p.text(x, y + 2.75f * L, tradeMoney(left) + " a day, as things are" + (c.missed ? jobText(". Missed: %d", c.missed) : ""), left >= 0 ? kGood : kBad, w - 2 * bw);
        if (!c.signed_ && f.button(x + w - 2 * bw - 6 * p.s, y + 2.5f * L, bw, "Sign", true, kGood)) { act = c.id; sign = true; }
        if (f.button(x + w - bw, y + 2.5f * L, bw, c.signed_ ? "Out of it: " + tradeMoney(c.penalty) : "No, thank you", true, kBad)) act = c.id;
        y += rh;
    }
    if (act >= 0) { if (sign) say(t.contracts.sign(act), "Signed. The first van goes tomorrow."); else { const bool ok = t.contracts.drop(t.town, act); say(ok, ok ? "That is that." : "The penalty is more than you have."); } }
    if (!n) p.text(f.x0, y, "Nobody has asked yet. They ask of places that have a name.", kDim, f.w0);
}

// ================================ the books ===================================
void TradeDesk::books(Frame& f) {
    Trade& t = f.t; PagePen& p = f.p; TradeFirm& k = *t.town.firm(m_site);
    const float L = f.L, col = .56f * f.w0;
    float y = f.y0;
    const DayBook* b[4] = { &k.yesterday, &k.week, &k.lastWeek, &k.all };
    static const char* const n[4] = { "yesterday", "this week", "last week", "in all" };
    const float cw = (col - .30f * col) / 4;
    auto row = [&](const std::string& a, auto get, const UiColor& c) { p.text(f.x0, y, a, kDim, .3f * col); for (int i = 0; i < 4; ++i) { const Cents v = get(*b[i]); p.right(f.x0 + .3f * col + cw * (float)(i + 1), y, v ? tradeMoney(v) : "-", v ? c : kFaint); } y += 1.22f * L; };
    for (int i = 0; i < 4; ++i) p.right(f.x0 + .3f * col + cw * (float)(i + 1), y, n[i], kGold);
    y += 1.5f * L;
    row("Sales", [](const DayBook& q) { return q.sales; }, kInk);
    row("The city's part", [](const DayBook& q) { return -q.tax; }, kDim);
    for (int c = 0; c < kCosts; ++c) row(costName((Cost)c), [c](const DayBook& q) { return -q.cost[c]; }, kDim);
    p.fill(f.x0, y, col, 1, kFaint); y += .4f * L;
    p.text(f.x0, y, "Left over", kInk); for (int i = 0; i < 4; ++i) { const Cents v = b[i]->profit(); p.right(f.x0 + .3f * col + cw * (float)(i + 1), y, tradeMoney(v), v >= 0 ? kGood : kBad); } y += 1.7f * L;
    auto count = [&](const char* a, auto get) { p.text(f.x0, y, a, kDim, .3f * col); for (int i = 0; i < 4; ++i) p.right(f.x0 + .3f * col + cw * (float)(i + 1), y, tradeCount(get(*b[i])), kInk); y += 1.22f * L; };
    count("Served", [](const DayBook& q) { return q.served; }); count("Would not wait", [](const DayBook& q) { return q.away; }); count("Too dear", [](const DayBook& q) { return q.dear; }); count("Was gone", [](const DayBook& q) { return q.none; });
    const float x = f.x0 + col + .04f * f.w0, w = f.w0 - col - .04f * f.w0;
    chart(f, x, f.y0, w, .30f * f.h0, k.trailSales.v, k.trailSales.n, "Sales");
    chart(f, x, f.y0 + .33f * f.h0, w, .30f * f.h0, k.trailProfit.v, k.trailProfit.n, "What was left");
    y = f.y0 + .67f * f.h0;
    p.text(x, y, "Lately", kGold); y += 1.35f * L;
    const std::vector<TownWord>& log = t.town.log();
    for (size_t i = log.size(); i-- > 0 && y + 2.2f * L < f.y0 + f.h0;) if (log[i].firm == m_site) y += p.block(x, y, w, 2, phrase(tradeDateText(log[i].day)) + L": " + phrase(log[i].text), log[i].bad ? kBad : kDim) + .15f * L;
}

// ================================ a word ======================================
void TradeDesk::letters(Frame& f) {
    Trade& t = f.t; PagePen& p = f.p;
    const float L = f.L;
    float y = f.y0;
    const Matter* m = t.matters.at(m_site);
    const float w = std::min(f.w0, 92 * p.cell);
    f.sentences = true;
    if (m) {
        const Matter one = *m;
        const MatterCard c = t.matters.card(t.town, one);
        p.fill(f.x0, y, w, 1.9f * L, kRow, p.u(9));
        p.text(f.x0 + p.cell, y + .4f * L, c.who, kGold, .7f * w); p.right(f.x0 + w - p.cell, y + .4f * L, c.days <= 1 ? "today" : jobText("%d days to answer", c.days), c.days <= 1 ? kBad : kDim);
        y += 2.5f * L;
        y += p.block(f.x0 + p.cell, y, w - 2 * p.cell, 6, c.says, kInk) + 1.0f * L;
        for (int i = 0; i < (int)c.answers.size(); ++i) {
            const MatterAnswer& a = c.answers[(size_t)i];
            if (f.button(f.x0 + p.cell, y, w - 2 * p.cell, a.text + (a.cost > 0 ? "   " + tradeMoney(a.cost) : ""), a.can, kInk)) { const std::string r = t.matters.answer(t.town, one.id, i); say(!r.empty(), r.empty() ? "It cannot be done." : r); if (!r.empty()) m_pick = 1; }
            y += 1.95f * L;
        }
        y += .8f * L;
    } else { p.text(f.x0, y, "Nobody is waiting.", kDim, f.w0); y += 2 * L; }
    // The last answer in full: some are longer than the line at the foot.
    if (m_pick == 1 && !m_said.empty()) y += p.block(f.x0 + p.cell, y, w - 2 * p.cell, 4, m_said, kGood) + L;
    p.text(f.x0, y, "Lately", kGold); y += 1.4f * L;
    const std::vector<TownWord>& log = t.town.log();
    for (size_t i = log.size(); i-- > 0 && y + 2.3f * L < f.y0 + f.h0;) if (log[i].firm == m_site) y += p.block(f.x0, y, f.w0, 2, phrase(tradeDateText(log[i].day)) + L": " + phrase(log[i].text), log[i].bad ? kBad : kDim) + .2f * L;
}

} // namespace pm
