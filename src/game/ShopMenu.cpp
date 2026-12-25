#include "ShopMenu.h"
#include <algorithm>
#include <cmath>
#include <cwchar>

namespace pm {
namespace {

const UiColor kInk(0.94f, 0.96f, 0.98f), kDim(0.60f, 0.66f, 0.74f), kGold(0.96f, 0.68f, 0.26f);
const UiColor kGood(0.47f, 0.80f, 0.52f), kBad(0.93f, 0.42f, 0.34f), kRow(0.045f, 0.058f, 0.080f, 0.88f), kRowOn(0.13f, 0.17f, 0.24f, 0.96f);

UiColor faded(UiColor c, float a) { c.a *= a; return c; }
// The catalogue is plain ASCII.
std::wstring wide(const std::string& s) { return std::wstring(s.begin(), s.end()); }
std::wstring money(int n) { return (n < 0 ? L"-$" : L"$") + std::to_wstring(std::abs(n)); }

// Breaks at spaces so that no line is longer than `most` pixels.
std::vector<std::wstring> folded(const DevUI& ui, const std::wstring& text, float most) {
    std::vector<std::wstring> out;
    std::wstring now, word;
    auto put = [&] {
        if (word.empty()) return;
        const std::wstring longer = now.empty() ? word : now + L" " + word;
        if (!now.empty() && ui.measureText(longer.c_str()) > most) { out.push_back(now); now = word; }
        else now = longer;
        word.clear();
    };
    for (wchar_t c : text) { if (c == L' ') put(); else word += c; }
    put();
    if (!now.empty()) out.push_back(now);
    return out;
}
// Cut with two dots where it would run into what stands to its right.
std::wstring fitted(const DevUI& ui, std::wstring t, float most) {
    if (ui.measureText(t.c_str()) <= most) return t;
    while (t.size() > 1 && ui.measureText((t + L"..").c_str()) > most) t.pop_back();
    return t + L"..";
}

// What the thing does, a line each, worked out from the numbers the game applies.
struct Effect { std::wstring text; UiColor col; };
std::vector<Effect> effects(const ShopItem& i, int price) {
    std::vector<Effect> e;
    wchar_t t[96];
    auto line = [&](const UiColor& c, const wchar_t* f, auto... v) { std::swprintf(t, 96, f, v...); e.push_back({ t, c }); };
    auto lasts = [](float s) { return s < 90 ? std::to_wstring((int)std::lround(s)) + L" s" : std::to_wstring((int)std::lround(s / 60)) + L" min"; };
    if (i.health > 0) line(kGood, L"+%d health", (int)std::lround(i.health));
    if (i.health < 0) line(kBad, L"%d health", (int)std::lround(i.health));
    if (i.mendFor > 0) line(kGood, L"+%d health over %ls", (int)std::lround(i.mend * i.mendFor), lasts(i.mendFor).c_str());
    if (i.breath > 0) line(kGood, L"Breath back: %d%%", (int)std::lround(100 * i.breath));
    if (i.breath < 0) line(kBad, L"Takes the breath: %d%%", (int)std::lround(-100 * i.breath));
    if (i.legsFor > 0 && i.legs > 0) line(kGood, L"Tires %d%% slower for %ls", (int)std::lround(100 * i.legs), lasts(i.legsFor).c_str());
    if (i.legsFor > 0 && i.legs < 0) line(kBad, L"Tires %d%% faster for %ls", (int)std::lround(-100 * i.legs), lasts(i.legsFor).c_str());
    if (i.core > 0) line(kGold, L"Warms you");
    if (i.core < 0) line(kGold, L"Cools you down");
    if (i.clo > 0) line(kGood, L"Keeps the cold out: +%.2f clo", (double)i.clo);
    if (i.ammo > 0) line(kGood, L"%d rounds", i.ammo);
    if (i.outfit >= 0) line(kGold, L"A new set of clothes");
    if (i.hair >= 0) line(kGold, L"A new head of hair");
    if (i.stars > 0) line(kGood, i.stars == 1 ? L"Loses one star, if nobody is looking" : L"Loses %d stars, if nobody is looking", i.stars);
    if (i.fit > 0) line(kGood, L"Fitter for good: +%d%%", (int)std::lround(100 * i.fit));
    if (i.odds > 0) line(kGold, L"Pays %ls at %d to 1", money(price * (i.odds + 1)).c_str(), i.odds);
    if (i.map) line(kGood, L"Marks every shop on the map");
    if (i.radio) line(kGood, L"The radio, on foot");
    if (i.dry) line(kGood, L"Keeps the rain off");
    if (i.song >= 0) line(kGold, L"Plays it on the radio");
    if (i.keep) line(kDim, L"Goes into the bag");
    return e;
}

// A little drawing for each sort of thing, in a square of side `a`: rectangles and lines, like the map's marks.
void picture(DevUI& ui, ShopSort k, float x, float y, float a, const UiColor& c) {
    const UiColor low = faded(c, .45f);
    auto box = [&](float x0, float y0, float x1, float y1, const UiColor& q) { ui.fillRect(x + a * x0, y + a * y0, a * (x1 - x0), a * (y1 - y0), q); };
    auto pen = [&](float x0, float y0, float x1, float y1) { ui.line2(x + a * x0, y + a * y0, x + a * x1, y + a * y1, c, std::max(1.5f, a * .07f)); };
    switch (k) {
    case ShopSort::Food:                                       // a sandwich
        box(.12f, .28f, .88f, .44f, c); box(.08f, .48f, .92f, .56f, low); box(.12f, .60f, .88f, .74f, c); break;
    case ShopSort::Drink:                                      // a cup with its handle
        box(.20f, .30f, .66f, .82f, c); box(.66f, .40f, .84f, .46f, c); box(.78f, .40f, .84f, .66f, c); box(.66f, .60f, .84f, .66f, c);
        pen(.32f, .10f, .32f, .22f); pen(.52f, .10f, .52f, .22f); break;
    case ShopSort::Wear:                                       // a shirt
        box(.28f, .22f, .72f, .86f, c); pen(.30f, .26f, .08f, .50f); pen(.70f, .26f, .92f, .50f); box(.42f, .20f, .58f, .30f, UiColor(.05f, .06f, .08f)); break;
    case ShopSort::Medicine: box(.40f, .14f, .60f, .86f, c); box(.14f, .40f, .86f, .60f, c); break;
    case ShopSort::Rounds:
        for (int i = 0; i < 3; ++i) { const float u = .16f + .26f * (float)i; box(u, .40f, u + .16f, .86f, c); box(u + .04f, .18f, u + .12f, .40f, low); } break;
    case ShopSort::Service:                                    // scissors, or as good as
        pen(.22f, .14f, .70f, .74f); pen(.78f, .14f, .30f, .74f); box(.18f, .70f, .36f, .88f, low); box(.64f, .70f, .82f, .88f, low); break;
    case ShopSort::Sport:                                      // a dumb-bell
        box(.10f, .28f, .26f, .72f, c); box(.74f, .28f, .90f, .72f, c); box(.26f, .46f, .74f, .54f, low); break;
    case ShopSort::Bet: box(.12f, .24f, .88f, .76f, low); pen(.26f, .60f, .42f, .42f); pen(.42f, .42f, .56f, .56f); pen(.56f, .56f, .76f, .34f); break;
    case ShopSort::Music: box(.62f, .14f, .68f, .70f, c); box(.44f, .62f, .68f, .80f, c); box(.62f, .14f, .86f, .24f, c); break;
    case ShopSort::Read: box(.12f, .22f, .48f, .80f, c); box(.52f, .22f, .88f, .80f, c); box(.18f, .34f, .42f, .38f, UiColor(.05f, .06f, .08f)); box(.58f, .34f, .82f, .38f, UiColor(.05f, .06f, .08f)); break;
    case ShopSort::Tool: box(.44f, .34f, .56f, .90f, low); box(.20f, .14f, .74f, .34f, c); break;
    case ShopSort::Gift: box(.14f, .36f, .86f, .84f, c); box(.44f, .36f, .56f, .84f, UiColor(.05f, .06f, .08f)); pen(.50f, .34f, .30f, .16f); pen(.50f, .34f, .70f, .16f); break;
    default: box(.10f, .26f, .90f, .78f, c); box(.18f, .36f, .56f, .68f, UiColor(.05f, .06f, .08f)); box(.66f, .38f, .80f, .46f, low); pen(.60f, .24f, .76f, .06f); break;
    }
}
}

void ShopMenu::open(const ShopAt& at) {
    *this = ShopMenu();
    m_at = at;
    m_open = true;
}

ShopMenu::Page ShopMenu::page(float w, float h, const DevUI& ui) const {
    Page p;
    p.s = std::max(ui.scale(), .75f);
    p.line = ui.lineHeight();
    const float pad = 18.0f * p.s, wide_ = std::min(w * .92f, 1120.0f * p.s), high = std::min(h * .86f, 600.0f * p.s);
    p.all = { .5f * (w - wide_), .5f * (h - high), wide_, high };
    const float top = p.all.y + 3.3f * p.line + 14.0f * p.s, foot = p.all.y + p.all.h - 2.2f * p.line;
    const float tabs = m_at.kind == ShopKind::Pawn ? 1.6f * p.line + 8.0f * p.s : 0.0f;
    for (int i = 0; i < 2; ++i) p.tab[i] = tabs > 0 ? Box{ p.all.x + pad + (float)i * 9.0f * p.line, top, 9.0f * p.line - 6.0f * p.s, 1.6f * p.line } : Box{};
    const float lw = .56f * (wide_ - 3 * pad);
    p.list = { p.all.x + pad, top + tabs, lw, foot - top - tabs - pad };
    p.side = { p.list.x + lw + pad, top + tabs, wide_ - 3 * pad - lw, p.list.h };
    p.rowH = 1.75f * p.line + 4.0f * p.s;
    p.rows = std::max(1, (int)((p.list.h + 4.0f * p.s) / p.rowH));
    p.act = { p.side.x + 14.0f * p.s, p.side.y + p.side.h - 2.6f * p.line, p.side.w - 28.0f * p.s, 1.9f * p.line };
    const float lx = ui.measureText(L"Leave") + 28.0f * p.s;
    p.leave = { p.all.x + p.all.w - pad - lx, foot + .15f * p.line, lx, 1.6f * p.line };
    float left = p.leave.x - 8.0f * p.s;
    if (m_asks) { const float a = ui.measureText(L"Ask for less") + 28.0f * p.s; p.ask = { left - a, p.leave.y, a, p.leave.h }; left -= a + 8.0f * p.s; }
    if (!owner.empty()) { const float a = ui.measureText(wide(owner).c_str()) + 28.0f * p.s; p.owner = { left - a, p.leave.y, a, p.leave.h }; }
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
    m_age += dt;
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
    const float s = p.s, line = p.line, pad = 18.0f * s;
    const ShopHours hours = shopHours(m_at);
    const bool open_ = hours.open(hour);
    const std::vector<ShopOffer> all = shown(shops, hour, cash);
    const int n = (int)all.size();

    // The room stays visible round the page: one is standing in it.
    ui.fillRect(0, 0, w, h, UiColor(0.0f, 0.0f, 0.0f, 0.34f));
    ui.fillRect(p.all.x, p.all.y, p.all.w, p.all.h, UiColor(0.022f, 0.030f, 0.045f, 0.95f));
    ui.strokeRect(p.all.x, p.all.y, p.all.w, p.all.h, UiColor(0.20f, 0.25f, 0.33f, 0.9f), std::max(1.0f, s));

    // Head: the name over the door, the hours, the purse.
    const float x0 = p.all.x + pad, x1 = p.all.x + p.all.w - pad, y0 = p.all.y + pad;
    ui.fillRect(x0, y0, 44.0f * s, 4.0f * s, kGold);
    ui.textAt(x0, y0 + 10.0f * s, wide(m_at.name).c_str(), kInk);
    const std::wstring kind = wide(shopKindName(m_at.kind)) + L"  -  ";
    ui.textAt(x0, y0 + 12.0f * s + line, kind.c_str(), kDim);
    ui.textAt(x0 + ui.measureText(kind.c_str()), y0 + 12.0f * s + line, ((open_ ? L"" : L"Closed now. ") + wide(shopHoursText(hours))).c_str(), open_ ? kDim : kBad);
    // The money counts to its new sum instead of jumping.
    const float t = std::min(1.0f, m_age / .55f);
    const std::wstring purse = money(cash - (int)std::lround((float)m_change * (1.0f - t)));
    ui.textRight(x1, y0 + 10.0f * s, purse.c_str(), kGold);
    if (m_change != 0 && m_age < 1.6f) ui.textRight(x1, y0 + 12.0f * s + line, ((m_change > 0 ? L"+" : L"") + money(m_change)).c_str(), faded(m_change > 0 ? kGood : kBad, std::min(1.0f, 2.0f * (1.6f - m_age))));

    if (m_at.kind == ShopKind::Pawn)
        for (int i = 0; i < 2; ++i) {
            const bool on = m_sell == (i == 1);
            ui.fillRect(p.tab[i].x, p.tab[i].y, p.tab[i].w, p.tab[i].h, on ? kRowOn : kRow);
            if (on) ui.fillRect(p.tab[i].x, p.tab[i].y + p.tab[i].h - 3.0f * s, p.tab[i].w, 3.0f * s, kGold);
            const wchar_t* what = i ? L"Pawn" : L"Buy";
            ui.textAt(p.tab[i].x + .5f * (p.tab[i].w - ui.measureText(what)), p.tab[i].y + .3f * line, what, on ? kInk : kDim);
        }

    // The list.
    for (int i = 0; i < p.rows && m_top + i < n; ++i) {
        const ShopOffer& o = all[(size_t)(m_top + i)];
        const Box b = rowBox(i, w, h, ui);
        const bool on = m_top + i == m_row, can = o.why == ShopWhy::Fine;
        ui.fillRect(b.x, b.y, b.w, b.h, on ? kRowOn : kRow);
        if (on) ui.fillRect(b.x, b.y, 4.0f * s, b.h, kGold);
        const float a = can ? 1.0f : .50f, ty = b.y + .5f * (b.h - line), icon = b.h - 12.0f * s;
        picture(ui, o.item().sort, b.x + 14.0f * s, b.y + 6.0f * s, icon, faded(on ? kGold : kDim, a));
        const std::wstring price = money(o.price);
        ui.textRight(b.x + b.w - 14.0f * s, ty, price.c_str(), o.why == ShopWhy::TooDear ? kBad : faded(on ? kGold : kInk, a));
        // The state stands before the price: why not, how few are left, whose it was.
        std::wstring note = o.pledge ? L"your ticket" : o.why == ShopWhy::SoldOut ? L"sold out" : o.why == ShopWhy::HaveIt ? L"you have it"
                          : m_sell && o.have > 1 ? L"x" + std::to_wstring(o.have) : !m_sell && o.left > 0 && o.left <= 3 ? L"last " + std::to_wstring(o.left) : L"";
        // Then what the price has to say for itself, if there is room.
        if (note.empty() && !m_sell && o.price != o.usual) note = wide(o.note);
        const float right = b.x + b.w - 14.0f * s - std::max(4.5f * .5f * line, ui.measureText(price.c_str())) - 12.0f * s;
        if (!note.empty()) ui.textRight(right, ty, note.c_str(), faded(o.why == ShopWhy::SoldOut ? kBad : kDim, .9f));
        const float tx = b.x + 14.0f * s + icon + 14.0f * s;
        ui.textAt(tx, ty, fitted(ui, wide(o.item().name), right - tx - (note.empty() ? 0.0f : ui.measureText(note.c_str()) + 10.0f * s)).c_str(), faded(kInk, a));
    }
    if (n > p.rows) {                                          // a bar for a list longer than the page
        const float bx = p.list.x + p.list.w + 4.0f * s, len = p.list.h * (float)p.rows / (float)n;
        ui.fillRect(bx, p.list.y, 3.0f * s, p.list.h, UiColor(0.12f, 0.15f, 0.20f));
        ui.fillRect(bx, p.list.y + (p.list.h - len) * (float)m_top / (float)(n - p.rows), 3.0f * s, len, kDim);
    }
    if (n == 0) ui.textAt(p.list.x, p.list.y + .3f * line, m_sell ? L"There is nothing in your bag he wants." : L"The shelves are bare.", kDim);

    // The chosen thing.
    ui.fillRect(p.side.x, p.side.y, p.side.w, p.side.h, kRow);
    if (n > 0) {
        const ShopOffer& o = all[(size_t)std::min(m_row, n - 1)];
        const ShopItem& item = o.item();
        const float x = p.side.x + 14.0f * s, in = p.side.w - 28.0f * s, a = 3.4f * line, stop = p.act.y - .4f * line;
        float y = p.side.y + 14.0f * s;
        ui.fillRect(x, y, a, a, UiColor(0.09f, 0.115f, 0.155f));
        picture(ui, item.sort, x + .16f * a, y + .16f * a, .68f * a, kGold);
        const float hx = x + a + 14.0f * s;
        const std::vector<std::wstring> title = folded(ui, wide(item.name), in - a - 14.0f * s);
        for (size_t i = 0; i < title.size() && i < 2; ++i) ui.textAt(hx, y + (float)i * line, title[i].c_str(), kInk);
        const std::wstring asks = (m_sell ? L"He gives " : L"") + money(o.price);
        ui.textAt(hx, y + a - line, asks.c_str(), o.why == ShopWhy::TooDear ? kBad : kGold);
        if (!m_sell && !o.pledge && o.price != o.usual)
            ui.textAt(hx + ui.measureText(asks.c_str()) + 10.0f * s, y + a - line,
                      fitted(ui, L"usually " + money(o.usual), in - a - 24.0f * s - ui.measureText(asks.c_str())).c_str(), o.price < o.usual ? kGood : kDim);
        y += a + .6f * line;
        for (const std::wstring& l : folded(ui, wide(item.line), in)) { if (y + line > stop) break; ui.textAt(x, y, l.c_str(), kDim); y += line * 1.05f; }
        y += .4f * line;
        if (!m_sell)
            for (const Effect& e : effects(item, o.price)) {
                if (y + line > stop) break;
                ui.fillRect(x, y + .42f * line, 5.0f * s, 5.0f * s, e.col);
                ui.textAt(x + 14.0f * s, y, fitted(ui, e.text, in - 14.0f * s).c_str(), e.col);
                y += line * 1.1f;
            }
        if (!m_sell && !o.note.empty() && y + line < stop) { ui.textAt(x, y, fitted(ui, wide(o.note), in).c_str(), o.price < o.usual ? kGood : kGold); y += line * 1.1f; }
        if (o.have > 0 && y + line < stop) ui.textAt(x, y + .2f * line, (L"In your bag: " + std::to_wstring(o.have)).c_str(), kDim);
        // The button says why not when it cannot.
        const bool can = o.why == ShopWhy::Fine;
        ui.fillRect(p.act.x, p.act.y, p.act.w, p.act.h, can ? UiColor(0.46f, 0.30f, 0.09f, 0.98f) : UiColor(0.09f, 0.10f, 0.125f, 0.98f));
        std::wstring act = can ? (m_sell ? L"Pawn it for " : item.odds > 0 ? L"Bet " : o.pledge ? L"Buy it back for " : L"Buy for ") + money(o.price)
                               : o.why == ShopWhy::TooDear ? L"You are " + money(o.price - cash) + L" short" : wide(shopWhyText(o.why));
        act = fitted(ui, act, p.act.w - 10.0f * s);
        ui.textAt(p.act.x + .5f * (p.act.w - ui.measureText(act.c_str())), p.act.y + .5f * (p.act.h - line), act.c_str(), can ? kInk : kDim);
    }

    // Foot: what was said last, the keys, the way out.
    const float fy = p.leave.y + .3f * line;
    const float room = (p.owner.w > 0 ? p.owner.x : p.ask.w > 0 ? p.ask.x : p.leave.x) - x0 - 14.0f * s;
    if (m_age < 5.0f && !m_said.empty()) ui.textAt(x0, fy, fitted(ui, wide(m_said), room).c_str(), faded(m_good ? kGood : kBad, std::min(1.0f, 5.0f - m_age)));
    else ui.textAt(x0, fy, fitted(ui, m_at.kind == ShopKind::Pawn ? L"Up / Down: choose   Left / Right: buy or pawn   Enter: take   Esc: leave" : p.owner.w > 0 ? L"Enter: buy   Left: the owner   Right: ask for less   Esc: leave" : p.ask.w > 0 ? L"Up / Down: choose   Enter: buy   Right: ask for less   Esc: leave" : L"Up / Down or mouse: choose   Enter or click: buy   Esc: leave", room).c_str(), kDim);
    ui.fillRect(p.leave.x, p.leave.y, p.leave.w, p.leave.h, p.leave.has(m_mouseX, m_mouseY) ? kRowOn : kRow);
    ui.textAt(p.leave.x + 14.0f * s, fy, L"Leave", kInk);
    for (int i = 0; i < 2; ++i) {
        const Box& b = i ? p.owner : p.ask;
        if (b.w <= 0) continue;
        ui.fillRect(b.x, b.y, b.w, b.h, b.has(m_mouseX, m_mouseY) ? kRowOn : kRow);
        ui.textAt(b.x + 14.0f * s, fy, i ? wide(owner).c_str() : L"Ask for less", i ? kGold : kInk);
    }
}

} // namespace pm
