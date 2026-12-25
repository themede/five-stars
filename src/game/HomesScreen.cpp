#include "HomesScreen.h"
#include <algorithm>
#include <cmath>
#include <cwctype>
#include "HomesScreenPen.h"

namespace pm {
using namespace homeink;

std::string homeMoney(int n) {
    std::string t = std::to_string(std::abs(n));
    for (int i = (int)t.size() - 3; i > 0; i -= 3) t.insert((size_t)i, ",");
    return (n < 0 ? "-$" : "$") + t;
}
std::string homeHour(float hour) {
    const int m = (int)std::floor(hour * 60.0f + .01f);
    return std::to_string(m / 60 % 24) + (m % 60 < 10 ? ":0" : ":") + std::to_string(m % 60);
}

namespace {
UiColor faded(UiColor c, float a) { c.a *= a; return c; }
std::wstring wide(const std::string& s) { return std::wstring(s.begin(), s.end()); }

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
std::wstring fitted(const DevUI& ui, std::wstring t, float most) {
    if (ui.measureText(t.c_str()) <= most) return t;
    while (t.size() > 1 && ui.measureText((t + L"..").c_str()) > most) t.pop_back();
    return t + L"..";
}
UiColor screenTint(const Vec3& c) {                       // the scene is linear, the page is not
    auto g = [](float v) { return std::pow(clampf(v, 0.0f, 1.0f), 1.0f / 2.2f); };
    return UiColor(g(c.x), g(c.y), g(c.z));
}
}

void HomesScreen::turn(HomePage to) {
    m_page = to;
    m_row = m_top = m_button = 0;
    m_look = m_moving = -1;
    m_sure = false;
}

void HomesScreen::open(const HomeReach& at, const Homes& homes, const HomesFeed& f) {
    if (at.page == HomePage::None || at.page == HomePage::Play) return;
    *this = HomesScreen();
    m_home = at.home;
    turn(at.page);
    if (m_page == HomePage::Desk) m_row = (int)m_home;
    if (m_page == HomePage::Sleep) {                       // till seven, or if that is no night at all, eight hours
        const int now = (int)std::floor(f.hour), toSeven = (7 - now + 24) % 24;
        m_row = (toSeven >= 4 && toSeven <= 13 ? toSeven : 8) - 1;
    }
    if (m_page == HomePage::Furnish) {                     // the first place with nothing in it
        const int n = (int)homePlan(m_home).slots.size();
        for (int i = 0; i < n; ++i) if (homes.at(m_home, i) < 0) { m_slot = i; break; }
    }
}

bool HomesScreen::back(const HomesFeed&, const Homes&) {
    if (m_page != HomePage::Furnish) return false;
    if (m_moving >= 0) { m_moving = -1; m_row = m_top = m_button = 0; return true; }
    if (m_from != HomePage::Desk) return false;
    turn(HomePage::Desk);
    m_row = (int)m_home;
    return true;
}

// ---- where everything is ------------------------------------------------------------------

HomesScreen::Page HomesScreen::layout(const Sheet& sh, float w, float h, const DevUI& ui) const {
    Page p;
    const float s = p.s = std::max(ui.scale(), .75f), line = p.line = ui.lineHeight(), pad = 18.0f * s, in = 14.0f * s;
    const bool aside = m_page == HomePage::Furnish;
    p.rowH = (aside ? 1.45f : 1.75f) * line + 4.0f * s;
    const int n = (int)sh.buttons.size();
    const float bh = (aside ? 1.6f : 1.9f) * line, gap = 6.0f * s;
    if (aside) {                                           // a column at the left edge, the room beside it
        const float ww = std::min(w * .44f, 500.0f * s), hh = std::min(h * .94f, 860.0f * s);
        p.all = { std::min(.02f * w, 24.0f * s), .5f * (h - hh), ww, hh };
        const float x = p.all.x + pad, in_ = ww - 2 * pad;
        float y = p.all.y + 2.2f * line + 16.0f * s;
        p.place = { x, y, in_, m_moving >= 0 ? 0.0f : 2.5f * line };
        const float ax = 1.6f * line;
        p.prev = { x, y, ax, p.place.h };
        p.next = { x + in_ - ax, y, ax, p.place.h };
        y += p.place.h + (m_moving >= 0 ? 0.0f : 8.0f * s);
        const float foot = p.all.y + p.all.h - 2.1f * line;
        const float side = std::min(13.6f * line + 40.0f * s, .55f * (foot - y));
        p.side = { x, foot - side - 6.0f * s, in_, side };
        p.list = { x, y, in_, p.side.y - y - 8.0f * s };
        // Two buttons to a line.
        const float bw = .5f * (in_ - 2 * in - gap);
        const int lines = (n + 1) / 2;
        for (int i = 0; i < n; ++i) {
            const bool alone = i == n - 1 && n % 2 == 1;
            p.buttons.push_back({ x + in + (float)(i % 2) * (bw + gap), p.side.y + p.side.h - in - (float)(lines - i / 2) * (bh + gap) + gap, alone ? 2 * bw + gap : bw, bh });
        }
        if (sh.art == Art::Swatches) {
            const float a = 1.5f * line, sy = p.side.y + p.side.h - in - 2.0f * (bh + gap) - a - 2.0f * s;
            for (int i = 0; i < kHomeLooks; ++i) p.swatch.push_back({ x + in + (float)i * (a + gap), sy, a, a });
        }
        const float lx = ui.measureText(L"Leave") + 28.0f * s;
        p.leave = { p.all.x + ww - pad - lx, foot + .2f * line, lx, 1.55f * line };
    } else {
        const float ww = std::min(w * .92f, 1120.0f * s), hh = std::min(h * .86f, 600.0f * s);
        p.all = { .5f * (w - ww), .5f * (h - hh), ww, hh };
        const float top = p.all.y + 3.3f * line + 14.0f * s, foot = p.all.y + hh - 2.2f * line, lw = .52f * (ww - 3 * pad);
        p.list = { p.all.x + pad, top, lw, foot - top - pad };
        p.side = { p.list.x + lw + pad, top, ww - 3 * pad - lw, p.list.h };
        const int lines = n > 3 ? (n + 1) / 2 : n;
        const float bw = n > 3 ? .5f * (p.side.w - 2 * in - gap) : p.side.w - 2 * in;
        for (int i = 0; i < n; ++i) {
            const int col = n > 3 ? i % 2 : 0, r = n > 3 ? i / 2 : i;
            const bool alone = n > 3 && i == n - 1 && n % 2 == 1;
            p.buttons.push_back({ p.side.x + in + (float)col * (bw + gap), p.side.y + p.side.h - in - (float)(lines - r) * (bh + gap) + gap, alone ? 2 * bw + gap : bw, bh });
        }
        if (sh.art != Art::None) {
            const float a = std::min(.30f * p.side.h, .5f * p.side.w);
            p.art = { p.side.x + in, p.side.y + in, sh.art == Art::Plan ? p.side.w - 2 * in : a, a };
        }
        const float lx = ui.measureText(L"Leave") + 28.0f * s;
        p.leave = { p.all.x + ww - pad - lx, foot + .15f * line, lx, 1.6f * line };
    }
    p.rows = std::max(1, (int)((p.list.h + 4.0f * s) / p.rowH));
    return p;
}

HomesScreen::Box HomesScreen::buttonBox(int b, const Homes& homes, const HomesFeed& f, float w, float h, const DevUI& ui) const {
    const Page p = layout(sheet(homes, f), w, h, ui);
    return b >= 0 && b < (int)p.buttons.size() ? p.buttons[(size_t)b] : Box{};
}
HomesScreen::Box HomesScreen::rowBox(int row, const Homes& homes, const HomesFeed& f, float w, float h, const DevUI& ui) const {
    const Page p = layout(sheet(homes, f), w, h, ui);
    return { p.list.x, p.list.y + (float)row * p.rowH, p.list.w, p.rowH - 4.0f * p.s };
}
int HomesScreen::rows(const Homes& homes, const HomesFeed& f) const { return (int)sheet(homes, f).rows.size(); }

// ---- a frame of input -------------------------------------------------------------------------

HomesOut HomesScreen::update(const DevUIInput& in, float dt, Homes& homes, const HomesFeed& f, float w, float h, const DevUI& ui) {
    HomesOut none;
    if (!isOpen()) return none;
    m_age += dt;
    // A lock can be changed while one stands at the telephone.
    if (m_page != HomePage::Offer && m_page != HomePage::Caller && !homes.lives(m_home)) { close(); return none; }
    if (m_page == HomePage::Caller && !homes.caller().here && m_age > 3.0f) { close(); return none; }
    if (m_moving >= (int)homes.items().size()) m_moving = -1;

    Sheet s = sheet(homes, f);
    Page p = layout(s, w, h, ui);
    const bool moved = in.mouseX != m_mouseX || in.mouseY != m_mouseY;
    m_mouseX = in.mouseX; m_mouseY = in.mouseY;
    if (in.mouseClicked && p.leave.has(in.mouseX, in.mouseY)) { close(); return none; }

    const bool aside = m_page == HomePage::Furnish;
    const int n = (int)s.rows.size(), was = m_row, slotWas = m_slot;
    if (aside && m_moving < 0) {
        const int slots = (int)homePlan(m_home).slots.size();
        int step = 0;
        if (!in.navFast) step = (in.navRight ? 1 : 0) - (in.navLeft ? 1 : 0);
        if (in.mouseClicked) step = p.next.has(in.mouseX, in.mouseY) ? 1 : p.prev.has(in.mouseX, in.mouseY) ? -1 : step;
        if (step) { m_slot = (m_slot + step + slots) % slots; m_row = m_top = m_button = 0; m_look = -1; }
        int item = -1, look = 0;
        const int thing = step ? -1 : chosenThing(s, homes, item, look);
        if (thing >= 0 && homeThing(thing).looks() > 1) {
            if (in.navFast && (in.navLeft || in.navRight)) m_look = (look + (in.navRight ? 1 : kHomeLooks - 1)) % kHomeLooks;
            if (in.mouseClicked) for (size_t i = 0; i < p.swatch.size(); ++i) if (p.swatch[i].has(in.mouseX, in.mouseY)) m_look = (int)i;
        }
    }
    const bool rowKeys = !(aside && in.navFast);
    if (n > 0 && slotWas == m_slot) {
        if (rowKeys && in.navDown) m_row = m_row + 1 < n ? m_row + 1 : 0;
        if (rowKeys && in.navUp) m_row = m_row > 0 ? m_row - 1 : n - 1;
        const int last = std::max(0, n - p.rows);
        if (in.wheel != 0.0f && p.list.has(in.mouseX, in.mouseY)) {
            m_top = std::min(last, std::max(0, m_top - (int)std::lround(in.wheel)));
            m_row = std::min(std::max(m_row, m_top), m_top + p.rows - 1);
        }
        for (int i = 0; i < p.rows && m_top + i < n; ++i) {
            const Box b{ p.list.x, p.list.y + (float)i * p.rowH, p.list.w, p.rowH - 4.0f * p.s };
            // A sofa changes only for a click: the pointer crosses the list on its way to the room.
            if (b.has(in.mouseX, in.mouseY) && (in.mouseClicked || (moved && !aside))) m_row = m_top + i;
        }
        m_row = std::min(std::max(m_row, 0), n - 1);
        if (m_row < m_top) m_top = m_row;
        if (m_row >= m_top + p.rows) m_top = m_row - p.rows + 1;
        m_top = std::min(std::max(m_top, 0), last);
    }
    if (m_row != was || m_slot != slotWas) {
        m_sure = false; m_button = 0;
        if (m_row != was) m_look = -1;
    }
    s = sheet(homes, f);                                   // what was chosen may have other buttons
    p = layout(s, w, h, ui);
    const int buttons = (int)s.buttons.size();
    if (buttons == 0) return none;
    m_button = std::min(m_button, buttons - 1);
    const bool nextB = aside ? in.navFast && in.navDown : in.navRight, prevB = aside ? in.navFast && in.navUp : in.navLeft;
    if (nextB) { m_button = (m_button + 1) % buttons; m_sure = false; }
    if (prevB) { m_button = (m_button + buttons - 1) % buttons; m_sure = false; }
    int hit = in.navActivate ? m_button : -1;
    for (int i = 0; i < buttons; ++i)
        if (p.buttons[(size_t)i].has(in.mouseX, in.mouseY)) {
            if (moved || in.mouseClicked) m_button = i;
            if (in.mouseClicked) hit = i;
        }
    if (hit < 0 || !s.buttons[(size_t)hit].can) return none;
    const HomesOut o = press(s.buttons[(size_t)hit], s, homes, f);
    if (!o.say.empty() || o.cash) { m_said = o.say; m_good = o.good; m_age = 0; m_change = o.cash; }
    return o;
}

HomesOut HomesScreen::press(const Button& b, const Sheet& s, Homes& homes, const HomesFeed& f) {
    HomesOut o;
    const int id = s.rows.empty() ? 0 : s.rows[(size_t)std::min(m_row, (int)s.rows.size() - 1)].id;
    const HomeKind on = m_page == HomePage::Desk ? (HomeKind)id : m_home;
    int item = -1, look = 0;
    const int thing = m_page == HomePage::Furnish ? chosenThing(s, homes, item, look) : -1;
    // The row a piece is on moves when the piece does: follow it.
    auto follow = [&](int which) {
        m_row = m_top = m_button = 0;
        const Sheet now = sheet(homes, f);
        for (size_t i = 0; i < now.rows.size(); ++i) if (now.rows[i].id == -which - 1) m_row = (int)i;
        m_look = -1;
    };
    switch (b.what) {
    case Press::Rent: o = homes.rent(m_home, f); if (o.good) close(); break;
    case Press::Buy:  o = homes.buy(on, f); if (o.good && m_page == HomePage::Offer) close(); break;
    case Press::Leave:
        if (!m_sure) { m_sure = true; return o; }
        m_sure = false;
        o = homes.leave(on, f);
        if (o.good && on == m_home) close();
        break;
    case Press::Pay:      o = homes.pay(on, f); break;
    case Press::Standing: homes.setStanding(on, !homes.state(on).standing); break;
    case Press::Furnish: {
        const HomeReach r{ HomePage::Furnish, m_home, -1, "" };
        open(r, homes, f);
        m_from = HomePage::Desk;
        break;
    }
    case Press::BuyThing: o = homes.buyThing(thing, look, m_home, m_slot, f); if (o.good) follow((int)homes.items().size() - 1); break;
    case Press::Place:
        // In the colour it is shown in, if that was chosen and can be paid.
        o = homes.place(item, m_home, m_slot, f);
        if (o.good) follow(item);
        break;
    case Press::Paint: o = homes.paint(item, look, f); if (o.good) m_look = -1; break;
    case Press::Move: m_moving = item; m_row = m_top = m_button = 0; break;
    case Press::MoveHere: {
        const int what = m_moving;
        o = homes.place(what, m_home, id, f);
        if (o.good) { m_moving = -1; m_slot = id; follow(what); }
        break;
    }
    case Press::Back: m_moving = -1; m_row = m_top = m_button = 0; break;
    case Press::Box:  o = homes.box(item); if (o.good) follow(item); break;
    case Press::Sell: o = homes.sell(item); if (o.good) { m_row = m_top = m_button = 0; m_look = -1; } break;
    case Press::Sleep: o = homes.sleep(m_home, (float)id, f); if (o.good) close(); break;
    case Press::Cook:  o = homes.cook(m_home, id, f); break;
    case Press::Wear:  o = homes.wear(id, f); break;
    case Press::Stash: o = homes.putBy(m_home, id, f); break;
    case Press::Yes: case Press::No: o = homes.answer(b.what == Press::Yes ? 0 : 1, f); if (!homes.caller().here) close(); break;
    }
    return o;
}

// ---- furnishing, in the room itself --------------------------------------------------------------

bool HomesScreen::furniture(const Homes& homes, const HomesFeed& f, std::vector<HomePlaced>& out) const {
    if (m_page != HomePage::Furnish) return false;
    const Sheet s = sheet(homes, f);
    int item = -1, look = 0;
    const int thing = chosenThing(s, homes, item, look);
    if (thing < 0 || (m_moving >= 0 && s.rows.empty())) { homes.standing(out); return true; }
    const int slot = m_moving >= 0 ? s.rows[(size_t)std::min(m_row, (int)s.rows.size() - 1)].id : m_slot;
    homes.tried({ m_home, slot, thing, look }, item, out);
    return true;
}

bool HomesScreen::eye(Vec3& from, Vec3& to) const {
    if (m_page != HomePage::Furnish) return false;
    return homeSlotView(homePlan(m_home), m_slot, from, to);
}

// ---- drawing -----------------------------------------------------------------------------------------

// The rooms from above, north at the top; what stands is filled in. A second floor is drawn beside the first.
void HomesScreen::drawPlan(DevUI& ui, const Box& b, const Homes& homes, HomeKind k) const {
    const HomePlan& p = homePlan(k);
    ui.fillRect(b.x, b.y, b.w, b.h, UiColor(0.09f, 0.115f, 0.155f));
    float low = 1e9f;
    for (const HomeRoomPlan& r : p.rooms) low = std::min(low, r.lo.y);
    auto level = [&](float y) { return y > low + 1.9f ? 1 : 0; };
    Vec3 lo[2] = { Vec3(1e9f, 0, 1e9f), Vec3(1e9f, 0, 1e9f) }, hi[2] = { Vec3(-1e9f, 0, -1e9f), Vec3(-1e9f, 0, -1e9f) };
    auto grow = [&](int l, const Vec3& a, const Vec3& c) { lo[l] = minV(lo[l], a); hi[l] = maxV(hi[l], c); };
    for (const HomeRoomPlan& r : p.rooms) grow(level(r.lo.y), r.lo, r.hi);
    for (const HomeSlot& q : p.slots) if (level(q.at.y)) { Vec3 a, c; q.box(a, c); grow(1, a - Vec3(.4f, 0, .4f), c + Vec3(.4f, 0, .4f)); }
    const bool two = hi[1].x > lo[1].x;
    const float gap = .08f * b.w, inW = b.w * .92f - (two ? gap : 0.0f), inH = b.h * .86f;
    const float wide_ = hi[0].x - lo[0].x + (two ? hi[1].x - lo[1].x : 0.0f);
    const float deep = std::max(hi[0].z - lo[0].z, two ? hi[1].z - lo[1].z : 0.0f), m = std::min(inW / wide_, inH / deep);
    float x = b.x + .5f * (b.w - wide_ * m - (two ? gap : 0.0f));
    for (int l = 0; l <= (two ? 1 : 0); ++l) {
        const float top = b.y + .5f * (b.h - (hi[l].z - lo[l].z) * m);
        auto box = [&](const Vec3& a, const Vec3& c) { return Box{ x + (a.x - lo[l].x) * m, top + (hi[l].z - c.z) * m, (c.x - a.x) * m, (c.z - a.z) * m }; };
        // A gallery is no room of its own; its edge is drawn round what stands on it.
        bool room = false;
        for (const HomeRoomPlan& r : p.rooms) room = room || level(r.lo.y) == l;
        if (!room) { const Box q = box(lo[l], hi[l]); ui.fillRect(q.x, q.y, q.w, q.h, UiColor(.15f, .19f, .25f)); ui.strokeRect(q.x, q.y, q.w, q.h, faded(kDim, .9f), std::max(1.0f, ui.scale())); }
        for (const HomeRoomPlan& r : p.rooms) {
            if (level(r.lo.y) != l) continue;
            const Box q = box(r.lo, r.hi);
            ui.fillRect(q.x, q.y, q.w, q.h, r.outdoors ? UiColor(.10f, .17f, .13f) : UiColor(.15f, .19f, .25f));
            ui.strokeRect(q.x, q.y, q.w, q.h, faded(kDim, r.outdoors ? .45f : .9f), std::max(1.0f, ui.scale()));
        }
        for (size_t i = 0; i < p.slots.size(); ++i) {
            const HomeSlot& t = p.slots[i];
            if (level(t.at.y) != l || t.kind == HomeSlotKind::Wall || t.kind == HomeSlotKind::Rug || t.kind == HomeSlotKind::Top) continue;
            Vec3 a, c;
            t.box(a, c);
            const Box q = box(a, c);
            if (homes.at(k, (int)i) >= 0) ui.fillRect(q.x, q.y, q.w, q.h, faded(kGold, .8f));
            else ui.strokeRect(q.x, q.y, q.w, q.h, faded(kGold, .4f));
        }
        x += (hi[l].x - lo[l].x) * m + gap;
    }
}

// Twelve hours round; the hours to be slept are the filled ones, the second round further in.
void HomesScreen::drawClock(DevUI& ui, const Box& b, float from, float hours) const {
    const float r = .46f * std::min(b.w, b.h), cx = b.x + .5f * b.w, cy = b.y + .5f * b.h, thick = std::max(1.0f, ui.scale());
    ui.fillRect(b.x, b.y, b.w, b.h, UiColor(0.09f, 0.115f, 0.155f));
    auto at = [&](float hour, float k, float& x, float& y) { const float a = hour * TWO_PI / 12.0f; x = cx + r * k * std::sin(a); y = cy - r * k * std::cos(a); };
    float x0, y0, x1, y1;
    for (int i = 0; i < 60; ++i) { at((float)i * .2f, 1, x0, y0); at((float)(i + 1) * .2f, 1, x1, y1); ui.line2(x0, y0, x1, y1, faded(kDim, .8f), thick); }
    for (int i = 0; i < 12; ++i) { at((float)i, .90f, x0, y0); at((float)i, i % 3 ? .96f : 1.0f, x1, y1); ui.line2(x0, y0, x1, y1, kDim, (i % 3 ? 1.0f : 2.0f) * thick); }
    for (float t = 0; t < hours; t += .1f) {
        const float in = t < 12 ? .62f : .44f;
        at(from + t, in, x0, y0); at(from + t, in + .14f, x1, y1);
        ui.line2(x0, y0, x1, y1, faded(kGold, .85f), 2.2f * thick);
    }
    at(from + hours, .80f, x1, y1);
    ui.line2(cx, cy, x1, y1, kInk, 2.0f * thick);
    at(from, .36f, x1, y1);
    ui.line2(cx, cy, x1, y1, kDim, 2.0f * thick);
}

void HomesScreen::draw(DevUI& ui, const Homes& homes, const HomesFeed& f, float w, float h) const {
    if (!isOpen()) return;
    const Sheet sh = sheet(homes, f);
    const Page p = layout(sh, w, h, ui);
    const bool aside = m_page == HomePage::Furnish;
    const float s = p.s, line = p.line, pad = 18.0f * s, in = 14.0f * s;
    const int n = (int)sh.rows.size();

    if (!aside) ui.fillRect(0, 0, w, h, UiColor(0.0f, 0.0f, 0.0f, 0.34f));
    ui.fillRect(p.all.x, p.all.y, p.all.w, p.all.h, UiColor(0.022f, 0.030f, 0.045f, 0.95f));
    ui.strokeRect(p.all.x, p.all.y, p.all.w, p.all.h, UiColor(0.20f, 0.25f, 0.33f, 0.9f), std::max(1.0f, s));
    const float x0 = p.all.x + pad, x1 = p.all.x + p.all.w - pad, y0 = p.all.y + (aside ? 12.0f * s : pad);
    ui.fillRect(x0, y0, 44.0f * s, 4.0f * s, kGold);
    const float t = std::min(1.0f, m_age / .55f);
    const std::wstring purse = wide(homeMoney(f.cash - (int)std::lround((float)m_change * (1.0f - t))));
    ui.textRight(x1, y0 + 10.0f * s, purse.c_str(), kGold);
    ui.textAt(x0, y0 + 10.0f * s, fitted(ui, wide(sh.title), x1 - x0 - ui.measureText(purse.c_str()) - 20.0f * s).c_str(), kInk);
    if (!aside) {
        const std::wstring change = m_change != 0 && m_age < 1.6f ? wide((m_change > 0 ? "+" : "") + homeMoney(m_change)) : L"";
        if (!change.empty()) ui.textRight(x1, y0 + 12.0f * s + line, change.c_str(), faded(m_change > 0 ? kGood : kBad, std::min(1.0f, 2.0f * (1.6f - m_age))));
        ui.textAt(x0, y0 + 12.0f * s + line, fitted(ui, wide(sh.under), x1 - x0 - ui.measureText(change.c_str()) - 20.0f * s).c_str(), kDim);
    } else if (m_moving < 0) {                             // which place: arrows, its name, its room
        const HomePlan& plan = homePlan(m_home);
        const HomeSlot& slot = plan.slots[(size_t)m_slot];
        ui.fillRect(p.place.x, p.place.y, p.place.w, p.place.h, kRowOn);
        for (int i = 0; i < 2; ++i) {
            const Box& b = i ? p.next : p.prev;
            const float mx = b.x + .5f * b.w, my = b.y + .5f * b.h, a = .28f * line * (i ? 1.0f : -1.0f);
            const UiColor c = b.has(m_mouseX, m_mouseY) ? kGold : kInk;
            ui.line2(mx - a, my - .45f * line, mx + a, my, c, 2.0f * s);
            ui.line2(mx + a, my, mx - a, my + .45f * line, c, 2.0f * s);
        }
        const float tx = p.prev.x + p.prev.w + 4.0f * s, room = p.next.x - tx - 4.0f * s;
        const std::wstring count = std::to_wstring(m_slot + 1) + L"/" + std::to_wstring(plan.slots.size());
        ui.textRight(p.next.x - 4.0f * s, p.place.y + 1.28f * line, count.c_str(), kDim);
        std::wstring name = wide(slot.name);
        name[0] = (wchar_t)std::towupper(name[0]);
        ui.textAt(tx, p.place.y + .22f * line, fitted(ui, name, room).c_str(), kInk);
        ui.textAt(tx, p.place.y + 1.28f * line, fitted(ui, wide(std::string(plan.rooms[(size_t)slot.room].name) + "  -  " + homeSlotName(slot.kind)), room - ui.measureText(count.c_str()) - 12.0f * s).c_str(), kDim);
    }

    // The list, or what is said instead of one.
    for (int i = 0; i < p.rows && m_top + i < n; ++i) {
        const Row& r = sh.rows[(size_t)(m_top + i)];
        const Box b{ p.list.x, p.list.y + (float)i * p.rowH, p.list.w, p.rowH - 4.0f * s };
        const bool on = m_top + i == m_row;
        const float a = r.can ? 1.0f : .50f, ty = b.y + .5f * (b.h - line);
        ui.fillRect(b.x, b.y, b.w, b.h, on ? kRowOn : kRow);
        if (on) ui.fillRect(b.x, b.y, 4.0f * s, b.h, kGold);
        float tx = b.x + in;
        if (r.tint) { const float q = b.h - 12.0f * s; ui.fillRect(tx, b.y + 6.0f * s, q, q, screenTint(r.color)); tx += q + in; }
        float right = b.x + b.w - in;
        if (!r.right.empty()) {
            const std::wstring v = fitted(ui, wide(r.right), .5f * b.w);
            ui.textRight(right, ty, v.c_str(), faded(on ? kGold : kInk, a));
            right -= ui.measureText(v.c_str()) + 14.0f * s;
        }
        if (!r.note.empty()) { ui.textRight(right, ty, wide(r.note).c_str(), faded(kDim, .9f)); right -= ui.measureText(wide(r.note).c_str()) + 10.0f * s; }
        ui.textAt(tx, ty, fitted(ui, wide(r.name), right - tx).c_str(), faded(kInk, a));
    }
    if (n > p.rows) {
        const float bx = p.list.x + p.list.w + 4.0f * s, len = p.list.h * (float)p.rows / (float)n;
        ui.fillRect(bx, p.list.y, 3.0f * s, p.list.h, UiColor(0.12f, 0.15f, 0.20f));
        ui.fillRect(bx, p.list.y + (p.list.h - len) * (float)m_top / (float)(n - p.rows), 3.0f * s, len, kDim);
    }
    if (n == 0) {
        float y = p.list.y + .3f * line;
        for (const std::wstring& l : folded(ui, wide(sh.bare), p.list.w - 8.0f * s)) { if (y + line > p.list.y + p.list.h) break; ui.textAt(p.list.x, y, l.c_str(), kInk); y += 1.2f * line; }
    }

    // The chosen thing and its buttons.
    ui.fillRect(p.side.x, p.side.y, p.side.w, p.side.h, kRow);
    const float x = p.side.x + in, room = p.side.w - 2 * in;
    float y = p.side.y + in * (aside ? .7f : 1.0f), stop = p.side.y + p.side.h - in;
    if (!p.buttons.empty()) stop = p.buttons[0].y - .3f * line;
    if (!p.swatch.empty()) stop = p.swatch[0].y - .3f * line;
    const HomeKind k = m_page == HomePage::Desk ? (HomeKind)std::min(std::max(m_row, 0), kHomes - 1) : m_home;
    if (sh.art == Art::Plan) { drawPlan(ui, p.art, homes, k); y = p.art.y + p.art.h + .5f * line; }
    if (sh.art == Art::Clock) { const HomeSleep z = homes.sleepTill(m_home, (float)sh.rows[(size_t)std::min(m_row, n - 1)].id, f); drawClock(ui, p.art, f.hour, z.hours); y = p.art.y + p.art.h + .5f * line; }
    if (sh.art == Art::Cloth) {                            // a shirt, seen flat
        const UiColor c = screenTint(sh.rows[(size_t)std::min(m_row, n - 1)].color);
        const Box& b = p.art;
        ui.fillRect(b.x, b.y, b.w, b.h, UiColor(0.09f, 0.115f, 0.155f));
        auto put = [&](float u0, float v0, float u1, float v1, const UiColor& q) { ui.fillRect(b.x + b.w * u0, b.y + b.h * v0, b.w * (u1 - u0), b.h * (v1 - v0), q); };
        put(.30f, .16f, .70f, .88f, c); put(.14f, .18f, .30f, .62f, c); put(.70f, .18f, .86f, .62f, c);
        put(.42f, .16f, .58f, .24f, UiColor(.05f, .06f, .08f)); put(.49f, .24f, .51f, .88f, UiColor(0, 0, 0, .35f));
        y = b.y + b.h + .5f * line;
    }
    const std::wstring sum = wide(sh.sum);
    if (!sum.empty()) ui.textRight(x + room, y, sum.c_str(), kGold);
    ui.textAt(x, y, fitted(ui, wide(sh.head), room - ui.measureText(sum.c_str()) - 14.0f * s).c_str(), kInk);
    y += 1.35f * line;
    for (const Line& l : sh.lines) {
        const float off = l.dot ? in : 0.0f;
        const std::vector<std::wstring> parts = folded(ui, wide(l.text), room - off);
        if (y + line > stop) break;
        if (l.dot) ui.fillRect(x, y + .42f * line, 5.0f * s, 5.0f * s, l.col);
        for (size_t i = 0; i < parts.size(); ++i) {
            if (y + line > stop) break;
            // The last line there is room for says that there was more.
            const bool cut = i + 1 < parts.size() && y + 2.05f * line > stop;
            ui.textAt(x + off, y, (cut ? fitted(ui, parts[i] + L" ..", room - off) : parts[i]).c_str(), l.col);
            y += 1.05f * line;
        }
        y += (aside ? .05f : .15f) * line;
    }
    if (!p.swatch.empty() && n > 0) {
        int item = -1, look = 0;
        const int thing = chosenThing(sh, homes, item, look);
        for (int i = 0; i < kHomeLooks && thing >= 0; ++i) {
            const Box& b = p.swatch[(size_t)i];
            const HomeLook& c = homeLook(homeThing(thing).coat, i);
            ui.fillRect(b.x, b.y, b.w, b.h, screenTint(c.a));
            ui.fillRect(b.x, b.y + .7f * b.h, b.w, .3f * b.h, screenTint(c.b));
            ui.strokeRect(b.x, b.y, b.w, b.h, i == look ? kGold : faded(kDim, .5f), (i == look ? 3.0f : 1.0f) * s);
        }
        const Box& e = p.swatch.back();
        const float tx = e.x + e.w + in;
        if (thing >= 0) ui.textAt(tx, e.y + .5f * (e.h - line), fitted(ui, wide(homeLook(homeThing(thing).coat, look).name), x + room - tx).c_str(), kDim);
    }
    for (size_t i = 0; i < p.buttons.size(); ++i) {
        const Box& b = p.buttons[i];
        const Button& q = sh.buttons[i];
        const bool on = (int)i == std::min(m_button, (int)p.buttons.size() - 1);
        ui.fillRect(b.x, b.y, b.w, b.h, !q.can ? UiColor(0.09f, 0.10f, 0.125f, 0.98f) : on ? UiColor(0.46f, 0.30f, 0.09f, 0.98f) : UiColor(0.15f, 0.18f, 0.24f, 0.98f));
        const std::wstring label = fitted(ui, wide(q.label), b.w - 10.0f * s);
        ui.textAt(b.x + .5f * (b.w - ui.measureText(label.c_str())), b.y + .5f * (b.h - line), label.c_str(), q.can ? kInk : kDim);
    }

    const float fy = p.leave.y + .5f * (p.leave.h - line), space = p.leave.x - x0 - in;
    if (m_age < 5.0f && !m_said.empty()) ui.textAt(x0, fy, fitted(ui, wide(m_said), space).c_str(), faded(m_good ? kGood : kBad, std::min(1.0f, 5.0f - m_age)));
    else ui.textAt(x0, fy, fitted(ui, wide(sh.keys), space).c_str(), kDim);
    ui.fillRect(p.leave.x, p.leave.y, p.leave.w, p.leave.h, p.leave.has(m_mouseX, m_mouseY) ? kRowOn : kRow);
    ui.textAt(p.leave.x + in, fy, L"Leave", kInk);
}

} // namespace pm
