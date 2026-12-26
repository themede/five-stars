#include "ShopMenu.h"
#include <algorithm>
#include <cmath>
#include <cwchar>
#include "PagePen.h"

namespace pm {
using namespace look;
namespace {

std::wstring money(int n) {
    std::wstring t = std::to_wstring(std::abs(n));
    for (int i = (int)t.size() - 3; i > 0; i -= 3) t.insert((size_t)i, L",");
    return (n < 0 ? L"-$" : L"$") + t;
}

// What the thing does, a line each, worked out from the numbers the game applies.
struct Effect { std::wstring text; UiColor col; };
std::vector<Effect> effects(const ShopItem& i, int price) {
    std::vector<Effect> e;
    wchar_t t[96];
    auto line = [&](const UiColor& c, const wchar_t* f, auto... v) { std::swprintf(t, 96, f, v...); e.push_back({ say(t), c }); };
    auto lasts = [](float s) { return s < 90 ? std::to_wstring((int)std::lround(s)) + L" s" : std::to_wstring((int)std::lround(s / 60)) + L" min"; };
    if (i.health > 0) line(kGood, L"+%d health", (int)std::lround(i.health));
    if (i.health < 0) line(kBad, L"%d health", (int)std::lround(i.health));
    if (i.mendFor > 0) line(kGood, L"+%d health over %ls", (int)std::lround(i.mend * i.mendFor), lasts(i.mendFor).c_str());
    if (i.breath > 0) line(kGood, L"Breath back: %d%%", (int)std::lround(100 * i.breath));
    if (i.breath < 0) line(kBad, L"Takes the breath: %d%%", (int)std::lround(-100 * i.breath));
    if (i.legsFor > 0 && i.legs > 0) line(kGood, L"Tires %d%% slower for %ls", (int)std::lround(100 * i.legs), lasts(i.legsFor).c_str());
    if (i.legsFor > 0 && i.legs < 0) line(kBad, L"Tires %d%% faster for %ls", (int)std::lround(-100 * i.legs), lasts(i.legsFor).c_str());
    if (i.core > 0) line(kLamp, L"Warms you");
    if (i.core < 0) line(kLamp, L"Cools you down");
    if (i.clo > 0) line(kGood, L"Keeps the cold out: +%.2f clo", (double)i.clo);
    if (i.ammo > 0) line(kGood, L"%d rounds", i.ammo);
    if (i.outfit >= 0) line(kLamp, L"A new set of clothes");
    if (i.hair >= 0) line(kLamp, L"A new head of hair");
    if (i.stars > 0) line(kGood, i.stars == 1 ? L"Loses one star, if nobody is looking" : L"Loses %d stars, if nobody is looking", i.stars);
    if (i.fit > 0) line(kGood, L"Fitter for good: +%d%%", (int)std::lround(100 * i.fit));
    if (i.odds > 0) line(kLamp, L"Pays %ls at %d to 1", money(price * (i.odds + 1)).c_str(), i.odds);
    if (i.map) line(kGood, L"Marks every shop on the map");
    if (i.radio) line(kGood, L"The radio, on foot");
    if (i.dry) line(kGood, L"Keeps the rain off");
    if (i.song >= 0) line(kLamp, L"Plays it on the radio");
    if (i.keep) line(kSoft, L"Goes into the bag");
    return e;
}

wchar_t markOf(const ShopItem& i) {
    if (i.dry) return uimark::Umbrella;
    switch (i.sort) {
    case ShopSort::Food:     return uimark::Food;
    case ShopSort::Drink:    return uimark::Cup;
    case ShopSort::Wear:     return uimark::Shirt;
    case ShopSort::Medicine: return uimark::Hospital;
    case ShopSort::Rounds:   return uimark::Round;
    case ShopSort::Service:  return uimark::Scissors;
    case ShopSort::Sport:    return uimark::Weights;
    case ShopSort::Bet:      return uimark::Ticket;
    case ShopSort::Music:    return uimark::Music;
    case ShopSort::Read:     return uimark::Journal;
    case ShopSort::Tool:     return uimark::Wrench;
    case ShopSort::Gift:     return uimark::Gift;
    default:                 return uimark::Radio;
    }
}
look::Box boxOf(const ShopMenu::Box& b) { return { b.x, b.y, b.w, b.h }; }
std::wstring who(const std::string& owner) { return phrase(owner); }
}

void ShopMenu::open(const ShopAt& at) {
    *this = ShopMenu();
    m_at = at;
    m_open = true;
}

ShopMenu::Page ShopMenu::page(float w, float h, const DevUI& ui) const {
    Page p;
    const float s = p.s = std::max(ui.scale(), 0.6f);
    p.line = ui.lineHeight(UiFont::Text);
    const float pad = 22.0f * s, wide = std::min(w * 0.92f, 1060.0f * s), high = std::min(h * 0.88f, 620.0f * s);
    p.all = { std::floor(0.5f * (w - wide)), std::floor(0.5f * (h - high)), wide, high };
    const float head = ui.lineHeight(UiFont::Display) + ui.lineHeight(UiFont::Text) + 14.0f * s, footH = 34.0f * s;
    const float top = p.all.y + 14.0f * s + head, foot = p.all.y + high - 14.0f * s - footH;
    const float tabs = m_at.kind == ShopKind::Pawn ? 42.0f * s : 0.0f;
    for (int i = 0; i < 2; ++i) p.tab[i] = tabs > 0 ? Box{ p.all.x + pad + (float)i * 128.0f * s, top, 120.0f * s, 34.0f * s } : Box{};
    const float gap = 20.0f * s, lw = std::floor(0.58f * (wide - 2 * pad - gap));
    p.list = { p.all.x + pad - 8.0f * s, top + tabs, lw, foot - top - tabs - 14.0f * s };
    p.side = { p.list.x + lw + gap, top + tabs, p.all.x + wide - pad - p.list.x - lw - gap, p.list.h };
    p.rowH = std::max(42.0f * s, p.line + 16.0f * s);
    p.rows = std::max(1, (int)((p.list.h + 4.0f * s) / p.rowH));
    p.act = { p.side.x + 16.0f * s, p.side.y + p.side.h - 60.0f * s, p.side.w - 32.0f * s, 44.0f * s };
    // From the right: the way out, then what else can be asked for here.
    float right = p.all.x + wide - pad;
    const auto key = [&](const std::wstring& t, float most) {
        const float bw = std::min(ui.wide(UiFont::Text, t.c_str()) + 30.0f * s, most);
        right -= bw;
        const Box b{ right, foot, bw, footH };
        right -= 8.0f * s;
        return b;
    };
    p.leave = key(say(L"Leave"), 200.0f * s);
    if (m_asks) p.ask = key(say(L"Ask for less"), 260.0f * s);
    if (!owner.empty()) p.owner = key(who(owner), 280.0f * s);
    return p;
}
ShopMenu::Box ShopMenu::rowBox(int row, float w, float h, const DevUI& ui) const {
    const Page p = page(w, h, ui);
    return { p.list.x, p.list.y + (float)row * p.rowH, p.list.w, p.rowH - 4.0f * p.s };
}
ShopMenu::Box ShopMenu::actBox(float w, float h, const DevUI& ui) const { return page(w, h, ui).act; }

std::vector<ShopOffer> ShopMenu::shown(const Shops& shops, float hour, int cash) const {
    return m_sell ? shops.wanted(m_at, hour) : shops.offers(m_at, hour, cash);
}

ShopResult ShopMenu::take(const ShopOffer& o, Shops& shops, float hour, int cash) {
    const ShopResult r = m_sell ? shops.sell(m_at, o.id, hour) : shops.buy(m_at, o.id, hour, cash, o.pledge);
    m_said = r.say;
    m_good = r.ok && (o.item().odds == 0 || r.won);
    m_age = 0;
    m_change = r.cash;
    return r;
}

ShopResult ShopMenu::update(const DevUIInput& in, float dt, Shops& shops, float hour, int cash, float w, float h, const DevUI& ui) {
    ShopResult none;
    if (!m_open) return none;
    m_age += dt; m_show += dt;
    m_asks = shops.quotes && shops.quotes->haggles() && !m_sell;
    const Page p = page(w, h, ui);
    const bool moved = in.mouseX != m_mouseX || in.mouseY != m_mouseY;
    m_mouseX = in.mouseX; m_mouseY = in.mouseY;
    if (in.mouseClicked && p.leave.has(in.mouseX, in.mouseY)) { m_open = false; return none; }
    // At a pawnbroker's left and right are the two tabs.
    const bool keys = m_at.kind != ShopKind::Pawn;
    if (!owner.empty() && ((in.mouseClicked && p.owner.has(in.mouseX, in.mouseY)) || (keys && in.navLeft))) { m_owner = true; return none; }
    const bool asks = m_asks && ((in.mouseClicked && p.ask.has(in.mouseX, in.mouseY)) || (keys && in.navRight));
    if (m_at.kind == ShopKind::Pawn) {
        bool sell = m_sell;
        if (in.navRight) sell = true;
        if (in.navLeft) sell = false;
        if (in.mouseClicked) for (int i = 0; i < 2; ++i) if (p.tab[i].has(in.mouseX, in.mouseY)) sell = i == 1;
        if (sell != m_sell) { m_sell = sell; m_row = m_top = 0; }
    }
    const std::vector<ShopOffer> all = shown(shops, hour, cash);
    const int n = (int)all.size();
    if (n == 0) { m_row = m_top = 0; return none; }
    if (in.navDown) m_row = m_row + 1 < n ? m_row + 1 : 0;
    if (in.navUp) m_row = m_row > 0 ? m_row - 1 : n - 1;
    m_row = std::min(std::max(m_row, 0), n - 1);
    const int last = std::max(0, n - p.rows);
    if (in.wheel != 0.0f && p.list.has(in.mouseX, in.mouseY)) {
        m_top = std::min(last, std::max(0, m_top - (int)std::lround(in.wheel)));
        m_row = std::min(std::max(m_row, m_top), m_top + p.rows - 1);
    }
    if (m_row < m_top) m_top = m_row;
    if (m_row >= m_top + p.rows) m_top = m_row - p.rows + 1;
    m_top = std::min(std::max(m_top, 0), last);

    if (asks && shopHours(m_at).open(hour)) {
        const ShopQuotes::Answer a = all[(size_t)m_row].pledge ? ShopQuotes::Answer{ false, "\"That is your own ticket. You signed it.\"" } : shops.quotes->ask(m_at, all[(size_t)m_row].id);
        m_said = a.say; m_good = a.yes; m_age = 0; m_change = 0;
        return none;
    }
    // A row is chosen by pointing at it and taken by clicking it; the big button takes the chosen one.
    bool take_ = in.navActivate;
    for (int i = 0; i < p.rows && m_top + i < n; ++i)
        if (rowBox(i, w, h, ui).has(in.mouseX, in.mouseY)) {
            if (moved || in.mouseClicked) m_row = m_top + i;
            take_ = take_ || in.mouseClicked;
        }
    if (in.mouseClicked && p.act.has(in.mouseX, in.mouseY)) take_ = true;
    return take_ ? take(all[(size_t)m_row], shops, hour, cash) : none;
}

void ShopMenu::draw(DevUI& ui, const Shops& shops, float hour, int cash, float w, float h) const {
    if (!m_open) return;
    const Page p = page(w, h, ui);
    Pen q(ui);
    // The room stays visible round the page: one is standing in it.
    q.show = m_show > 0.0f ? ease(m_show / 0.18f) : 1.0f;
    q.fill({ 0, 0, w, h }, UiColor(0.010f, 0.014f, 0.022f, 0.34f));
    q.dy = (1.0f - q.show) * q.u(12.0f);
    const float s = p.s, line = p.line, low = q.line(UiFont::Caption), pad = q.u(22.0f);
    const ShopHours hours = shopHours(m_at);
    const bool open_ = hours.open(hour);
    const std::vector<ShopOffer> all = shown(shops, hour, cash);
    const int n = (int)all.size();
    q.glass(boxOf(p.all), UiColor(kPlate.r, kPlate.g, kPlate.b, 0.82f));

    // Head: the name over the door, the hours, the purse.
    const float x0 = p.all.x + pad, x1 = p.all.x + p.all.w - pad, y0 = p.all.y + q.u(14.0f), high = q.line(UiFont::Display);
    // The money counts to its new sum instead of jumping.
    const float t = std::min(1.0f, m_age / 0.55f);
    const std::wstring purse = money(cash - (int)std::lround((float)m_change * (1.0f - t)));
    q.right(UiFont::Display, x1, y0, purse, kInk);
    if (m_change != 0 && m_age < 1.6f) q.right(UiFont::TextStrong, x1, y0 + high, (m_change > 0 ? L"+" : L"") + money(m_change), faded(m_change > 0 ? kGood : kBad, std::min(1.0f, 2.0f * (1.6f - m_age))));
    else q.right(UiFont::Text, x1, y0 + high, say(L"in your pocket"), kFaint);
    const float nameW = x1 - x0 - q.width(UiFont::Display, purse) - q.u(24.0f);
    q.text(UiFont::Display, x0, y0, q.fit(UiFont::Display, phrase(m_at.name), nameW), kInk);
    const std::wstring kind = phrase(shopKindName(m_at.kind));
    q.text(UiFont::Text, x0, y0 + high, kind, kSoft);
    const float hx = x0 + q.width(UiFont::Text, kind) + q.u(14.0f);
    q.fill({ hx - q.u(8.5f), y0 + high + 0.5f * line - q.u(1.5f), q.u(3.0f), q.u(3.0f) }, kFaint, q.u(1.5f));
    q.text(UiFont::Text, hx, y0 + high, (open_ ? std::wstring() : say(L"Closed now") + L". ") + phrase(shopHoursText(hours)), open_ ? kSoft : kBad);

    if (m_at.kind == ShopKind::Pawn)
        for (int i = 0; i < 2; ++i) {
            const look::Box b = boxOf(p.tab[i]);
            const bool on = m_sell == (i == 1), over = p.tab[i].has(m_mouseX, m_mouseY);
            q.inBox(UiFont::TextStrong, b, say(i ? L"Pawn" : L"Buy"), on ? kInk : over ? kSoft : kFaint);
            q.fill({ b.x, b.y + b.h - q.hair(), b.w, q.hair() }, kLine);
            if (on) { q.soft({ b.x + 0.2f * b.w, b.y + b.h - q.u(3.0f), 0.6f * b.w, q.u(3.0f) }, q.u(2.0f), q.u(9.0f), faded(kLamp, 0.5f)); q.fill({ b.x + 0.2f * b.w, b.y + b.h - q.u(3.0f), 0.6f * b.w, q.u(3.0f) }, kLamp, q.u(1.5f)); }
        }

    // The list.
    for (int i = 0; i < p.rows && m_top + i < n; ++i) {
        const ShopOffer& o = all[(size_t)(m_top + i)];
        const look::Box b = boxOf(rowBox(i, w, h, ui));
        const bool on = m_top + i == m_row, can = o.why == ShopWhy::Fine;
        if (on) q.lampRow(b, 1.0f); else q.fill({ b.x + q.u(8.0f), b.y + b.h + q.u(1.5f), b.w - q.u(16.0f), q.hair() }, faded(kLine, 0.5f));
        const float ty = b.y + 0.5f * (b.h - line), icon = q.markSize(), left = b.x + q.u(14.0f), end = b.x + b.w - q.u(12.0f);
        q.mark(markOf(o.item()), left, b.y + 0.5f * (b.h - icon), can ? (on ? kLamp : kSoft) : kFaint);
        const std::wstring price = money(o.price);
        q.right(UiFont::TextStrong, end, ty, price, o.why == ShopWhy::TooDear ? faded(kBad, 0.85f) : can ? kInk : kFaint);
        // The state stands before the price: why not, how few are left, whose it was.
        std::wstring note = o.pledge ? say(L"your ticket") : o.why == ShopWhy::SoldOut ? say(L"sold out") : o.why == ShopWhy::HaveIt ? say(L"you have it")
                          : m_sell && o.have > 1 ? L"\u00D7 " + std::to_wstring(o.have) : !m_sell && o.left > 0 && o.left <= 3 ? say(L"last " + std::to_wstring(o.left)) : L"";
        // Then what the price has to say for itself.
        if (note.empty() && !m_sell && o.price != o.usual) note = phrase(o.note);
        const float right = end - std::max(q.u(52.0f), q.width(UiFont::TextStrong, price)) - q.u(10.0f), tx = left + icon + q.u(13.0f);
        const std::wstring name = phrase(o.item().name);
        const float noteW = q.width(UiFont::Caption, note), nameW_ = q.width(UiFont::Text, name);
        // A name is never cut for a remark.
        const bool roomy = tx + nameW_ + q.u(12.0f) + noteW <= right;
        if (!note.empty() && roomy) q.right(UiFont::Caption, right, b.y + 0.5f * (b.h - low), note, o.why == ShopWhy::SoldOut ? faded(kBad, 0.85f) : kSoft);
        q.text(UiFont::Text, tx, ty, q.fit(UiFont::Text, name, right - tx), can ? kInk : kFaint);
    }
    if (n > p.rows) q.scroll({ p.list.x + p.list.w + q.u(5.0f), p.list.y, q.u(3.0f), p.list.h }, (float)m_top / (float)(n - p.rows), (float)p.rows / (float)n);
    if (n == 0) q.draw(q.flow(UiFont::Text, say(m_sell ? L"There is nothing in your bag he wants." : L"The shelves are bare."), p.list.w - q.u(16.0f)), p.list.x + q.u(8.0f), p.list.y + q.u(8.0f), kSoft);

    // The chosen thing.
    q.fill(boxOf(p.side), kSheet, q.u(kRound));
    if (n > 0) {
        const ShopOffer& o = all[(size_t)std::min(m_row, n - 1)];
        const ShopItem& item = o.item();
        const float x = p.side.x + q.u(16.0f), in = p.side.w - q.u(32.0f), a = q.u(58.0f), stop = p.act.y - q.u(8.0f);
        float y = p.side.y + q.u(16.0f);
        const look::Box tile{ x, y, a, a };
        q.fade(tile, UiColor(kLamp.r, kLamp.g, kLamp.b, 0.24f), UiColor(kLamp.r, kLamp.g, kLamp.b, 0.07f), true, q.u(13.0f));
        q.markIn(markOf(item), tile, kLamp, true);
        const float hx_ = x + a + q.u(14.0f);
        const Flow title = q.flow(UiFont::Head, phrase(item.name), p.side.x + p.side.w - q.u(16.0f) - hx_, 3);
        q.draw(title, hx_, y + std::max(0.0f, 0.5f * (a - title.high())), kInk);
        y += std::max(a, title.high()) + q.u(12.0f);
        const Flow line_ = q.flow(UiFont::Text, phrase(item.line), in, 4);
        q.draw(line_, x, y, kSoft); y += line_.high() + q.u(10.0f);
        const auto row = [&](const std::wstring& t_, const UiColor& c, bool dot) {
            const float tx = dot ? x + q.u(14.0f) : x;
            const Flow f = q.flow(UiFont::Text, t_, x + in - tx, 2);
            if (y + f.high() > stop) return;
            if (dot) q.fill({ x, y + 0.5f * f.pitch - q.u(2.5f), q.u(5.0f), q.u(5.0f) }, c, q.u(2.5f));
            q.draw(f, tx, y, c); y += f.high() + q.u(3.0f);
        };
        if (!m_sell) for (const Effect& e : effects(item, o.price)) row(e.text, e.col, true);
        y += q.u(4.0f);
        if (!m_sell && !o.pledge && o.price != o.usual) row(say(L"Usually " + money(o.usual)), o.price < o.usual ? kGood : kSoft, false);
        if (!m_sell && !o.note.empty()) row(capital(phrase(o.note)), o.price < o.usual ? kGood : kLamp, false);
        if (o.have > 0) row(say(L"In your bag: " + std::to_wstring(o.have)), kSoft, false);
        // The button says why not when it cannot.
        const bool can = o.why == ShopWhy::Fine;
        const look::Box b = boxOf(p.act);
        const std::wstring act = can ? say((m_sell ? L"Pawn it for " : item.odds > 0 ? L"Bet " : o.pledge ? L"Buy it back for " : L"Buy for ") + money(o.price))
                               : o.why == ShopWhy::TooDear ? say(L"You are " + money(o.price - cash) + L" short") : phrase(shopWhyText(o.why));
        if (can) {
            q.soft(b, q.u(kRound), q.u(14.0f), faded(kLamp, p.act.has(m_mouseX, m_mouseY) ? 0.42f : 0.20f));
            q.fill(b, kLamp, q.u(kRound));
        } else q.outline(b, kLine, q.u(kRound), q.hair());
        q.inBox(UiFont::TextStrong, b, q.fit(UiFont::TextStrong, act, b.w - q.u(16.0f)), can ? kOnLamp : o.why == ShopWhy::TooDear ? kBad : kSoft);
    }

    // Foot: what was said last, or the keys; then the ways out.
    const float fy = p.leave.y + 0.5f * p.leave.h, room = (p.owner.w > 0 ? p.owner.x : p.ask.w > 0 ? p.ask.x : p.leave.x) - x0 - q.u(14.0f);
    if (m_age < 5.0f && !m_said.empty()) {
        const Flow f = q.flow(UiFont::Text, phrase(m_said), room, 2);
        q.draw(f, x0, fy - 0.5f * f.high(), faded(m_good ? kGood : kBad, std::min(1.0f, 5.0f - m_age)));
    } else {
        std::vector<PromptPart> keys = { { { L"Enter" }, say(m_sell ? L"pawn" : L"buy") } };
        if (m_at.kind == ShopKind::Pawn) keys.push_back({ { L"\u2190", L"\u2192" }, say(L"buy or pawn") });
        else {
            if (p.owner.w > 0) keys.push_back({ { L"\u2190" }, say(L"the owner") });
            if (p.ask.w > 0) keys.push_back({ { L"\u2192" }, say(L"ask for less") });
        }
        keys.push_back({ { L"Esc" }, say(L"leave") });
        while (keys.size() > 1 && q.prompt(0, 0, keys, kSoft, true) > room) keys.pop_back();
        q.prompt(x0, fy - 0.5f * q.capHeight(), keys, kSoft, false, Cap::Menu, 0.0f);
    }
    const auto key = [&](const ShopMenu::Box& b, const std::wstring& t_, const UiColor& ink) {
        if (b.w <= 0) return;
        const bool over = b.has(m_mouseX, m_mouseY);
        q.fill(boxOf(b), over ? UiColor(1, 1, 1, 0.13f) : kSheet, q.u(kRoundSmall));
        q.outline(boxOf(b), over ? kLamp : kLine, q.u(kRoundSmall), q.hair());
        q.inBox(UiFont::Text, boxOf(b), q.fit(UiFont::Text, t_, b.w - q.u(16.0f)), over ? kInk : ink);
    };
    key(p.leave, say(L"Leave"), kInk);
    key(p.ask, say(L"Ask for less"), kInk);
    key(p.owner, who(owner), kLamp);
    (void)s;
}

} // namespace pm
