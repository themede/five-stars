// The clothes page of the character screen. See Dresser.h.
#include "Dresser.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {

// The items of a kind in table order; -1, nothing worn, comes first.
std::vector<int> itemsOf(int slot) {
    std::vector<int> v(1, -1);
    for (int i = 0; i < wearItemCount(); ++i) if (wearItem(i).slot == slot) v.push_back(i);
    return v;
}
bool inside(const DevUI::Rect& r, float x, float y) { return x >= r.x && y >= r.y && x < r.x + r.w && y < r.y + r.h; }
UiColor paint(uint32_t c) { return UiColor(((c >> 16) & 255) / 255.f, ((c >> 8) & 255) / 255.f, (c & 255) / 255.f); }
void put(Outfit& o, int slot, int item) { if (o.item[slot] != item) { o.item[slot] = (int16_t)item; o.dye[slot] = 0; } }

} // namespace

bool Dresser::update(const DresserInput& in, float dt, bool& woman, Outfit& outfit) {
    const bool was = woman; const Outfit before = outfit;
    m_mx = in.mouseX; m_my = in.mouseY;
    if (in.up)   row = (row + WS_COUNT) % (WS_COUNT + 1);
    if (in.down) row = (row + 1) % (WS_COUNT + 1);
    if (row == 0) { if (in.left || in.right) woman = !woman; }
    else {
        const int slot = row - 1; const std::vector<int> all = itemsOf(slot); const int n = (int)all.size();
        int at = (int)(std::find(all.begin(), all.end(), (int)outfit.item[slot]) - all.begin()); if (at >= n) at = 0;
        if (in.left)  put(outfit, slot, all[(at + n - 1) % n]);
        if (in.right) put(outfit, slot, all[(at + 1) % n]);
        if ((in.colourBack || in.colourOn) && outfit.item[slot] >= 0) {
            const int c = wearItem(outfit.item[slot]).dyes.count; outfit.dye[slot] = (uint8_t)((outfit.dye[slot] + (in.colourOn ? 1 : c - 1)) % c);
        }
    }
    const bool over = inside(m_panel, in.mouseX, in.mouseY);
    if (in.mouseClicked && over) for (const Hit& h : m_hits) if (inside(h.r, in.mouseX, in.mouseY)) {
        if (h.kind == HIT_ROW) row = h.value;
        else if (h.kind == HIT_PERSON) woman = h.value != 0;
        else if (row > 0 && h.kind == HIT_ITEM) put(outfit, row - 1, h.value);
        else if (row > 0) outfit.dye[row - 1] = (uint8_t)h.value;
        break;
    }
    // Beside the panel the mouse turns the person, and the wheel comes closer.
    if (in.mouseClicked) { m_drag = !over; m_lastX = in.mouseX; }
    if (!in.mouseDown) m_drag = false;
    if (m_drag) { turn += (in.mouseX - m_lastX) * 0.008f; m_lastX = in.mouseX; }
    if (in.wheel != 0) { if (over) m_scroll -= (int)in.wheel * 2; else zoom = clampf(zoom * std::pow(0.88f, in.wheel), 0.5f, 1.4f); }

    static const float kLook[WS_COUNT + 1][2] = { {0.99f,2.65f}, {1.22f,1.75f}, {1.10f,2.10f}, {0.62f,2.00f}, {0.22f,1.35f}, {1.62f,1.15f},
                                                  {1.63f,0.90f}, {1.42f,1.25f}, {1.02f,1.35f}, {1.15f,2.00f}, {0.88f,1.40f}, {0.92f,1.25f} };
    const float k = dt > 0 ? 1 - std::exp(-7 * dt) : 1;
    height += (kLook[row][0] - height) * k; reach += (kLook[row][1] * zoom - reach) * k;
    return woman != was || outfit != before;
}

void Dresser::draw(DevUI& ui, float screenW, float screenH, bool woman, const Outfit& outfit, bool ready) {
    const float s = ui.scale(), line = ui.lineHeight(), small = ui.lineHeight(UiFont::Small), pad = 14 * s;
    const UiColor ink(0.95f, 0.96f, 0.98f), accent(1.0f, 0.78f, 0.32f), dark(0.06f, 0.06f, 0.07f), dim(0.66f, 0.70f, 0.77f);
    const UiColor plate(0.04f, 0.05f, 0.07f, 0.90f), hover(1, 1, 1, 0.07f);
    m_hits.clear();
    auto fit = [&](UiFont f, const wchar_t* t, float w) { std::wstring o = t; if (ui.measureText(f, o.c_str()) <= w) return o;
        while (o.size() > 1 && ui.measureText(f, (o + L"\u2026").c_str()) > w) o.pop_back(); return o + L"\u2026"; };

    // ---- who, and the kinds of clothing ----
    const float w1 = 214 * s, w2 = 244 * s, rowH = line + small + 7 * s, foot = (hair.empty() ? 2 : 5.8f) * small + 14 * s;
    const float h = std::min(screenH - 24 * s, pad * 2 + line + 12 * s + line + 12 * s + WS_COUNT * rowH + foot);
    const float x = screenW * 0.03f, y = (screenH - h) * 0.5f;
    const float each = std::min(rowH, (h - (pad * 2 + 2 * line + 24 * s + foot)) / WS_COUNT);
    m_panel = { x, y, w1 + (row > 0 ? w2 + 6 * s : 0), h };
    ui.fillRound(x, y, w1, h, 10 * s, plate);
    ui.textAt(UiFont::Strong, x + pad, y + pad, L"ПЕРСОНАЖ", accent);
    float t = y + pad + line + 8 * s;
    for (int i = 0; i < 2; ++i) {
        const float bw = (w1 - 2 * pad - 6 * s) * 0.5f, bx = x + pad + i * (bw + 6 * s); const bool on = woman == (i == 1);
        const wchar_t* name = i ? L"Женщина" : L"Мужчина";
        ui.fillRound(bx, t, bw, line + 8 * s, 6 * s, on ? accent : UiColor(1, 1, 1, 0.08f));
        if (row == 0) ui.strokeRound(bx - 2 * s, t - 2 * s, bw + 4 * s, line + 12 * s, 8 * s, on ? ink : UiColor(1, 1, 1, 0.15f), 1.5f * s);
        ui.textAt(bx + (bw - ui.measureText(name)) * 0.5f, t + 4 * s, name, on ? dark : ink);
        m_hits.push_back({ { bx, t, bw, line + 8 * s }, HIT_PERSON, i });
    }
    t += line + 16 * s;
    for (int k = 0; k < WS_COUNT; ++k, t += each) {
        const bool on = row == k + 1; const DevUI::Rect r = { x + 6 * s, t, w1 - 12 * s, each - 2 * s };
        if (on) ui.fillRound(r.x, r.y, r.w, r.h, 6 * s, accent); else if (inside(r, m_mx, m_my)) ui.fillRound(r.x, r.y, r.w, r.h, 6 * s, hover);
        const int it = outfit.item[k]; const float ty = t + (each - 2 * s - line - small) * 0.5f;
        ui.textAt(x + pad, ty, kWearSlotNames[k], on ? dark : ink);
        ui.textAt(UiFont::Small, x + pad, ty + line, fit(UiFont::Small, it < 0 ? L"\u2014" : wearItem(it).name, w1 - 2 * pad - 18 * s).c_str(), on ? UiColor(0.2f, 0.15f, 0.05f) : dim);
        if (it >= 0) { const Dye& d = wearItem(it).dyes.dyes[outfit.dye[k]]; ui.fillRound(x + w1 - pad - 13 * s, t + (each - 15 * s) * 0.5f, 13 * s, 13 * s, 4 * s, paint(d.c[0])); }
        m_hits.push_back({ r, HIT_ROW, k + 1 });
    }
    if (!hair.empty()) { float hy = y + h - pad - 5.6f * small; for (size_t a = 0; a < hair.size(); hy += small) { const size_t e = std::min(hair.find(L'\n', a), hair.size()); ui.textAt(UiFont::Small, x + pad, hy, fit(UiFont::Small, hair.substr(a, e - a).c_str(), w1 - 2 * pad).c_str(), ink); a = e + 1; } }
    const float fy = y + h - pad - 2 * small;
    ui.textAt(UiFont::Small, x + pad, fy, ready ? L"Enter  надеть и выйти" : L"Модель недоступна", ready ? ink : accent);
    ui.textAt(UiFont::Small, x + pad, fy + small, L"Esc  вернуть как было", dim);
    if (row == 0) return;

    // ---- the items of the kind on show ----
    const int slot = row - 1; const std::vector<int> all = itemsOf(slot); const int n = (int)all.size();
    const float x2 = x + w1 + 6 * s, ih = line + 7 * s;
    ui.fillRound(x2, y, w2, h, 10 * s, plate);
    ui.textAt(UiFont::Strong, x2 + pad, y + pad, kWearSlotNames[slot], accent);
    wchar_t num[16]; swprintf_s(num, L"%d", n - 1); ui.textRight(x2 + w2 - pad, y + pad, num, dim);
    const int cur = outfit.item[slot], dyes = cur >= 0 ? wearItem(cur).dyes.count : 0;
    const float sw = 24 * s, sg = 6 * s; const int per = std::max(1, (int)((w2 - 2 * pad + sg) / (sw + sg))), rows = 2;
    const float dyeH = small + 8 * s + line + 4 * s + rows * (sw + sg), top = y + pad + line + 8 * s, listH = h - (top - y) - dyeH - small - pad - 12 * s;
    m_visible = std::max(1, (int)(listH / ih));
    const int at = (int)(std::find(all.begin(), all.end(), cur) - all.begin()), key = slot * 1000 + at;
    if (key != m_shown) { m_shown = key; if (at < m_scroll) m_scroll = at; if (at >= m_scroll + m_visible) m_scroll = at - m_visible + 1; }
    m_scroll = std::max(0, std::min(m_scroll, n - m_visible));
    for (int k = m_scroll; k < std::min(n, m_scroll + m_visible); ++k) {
        const float ty = top + (k - m_scroll) * ih; const DevUI::Rect r = { x2 + 6 * s, ty, w2 - 16 * s, ih - 1 * s }; const bool on = all[k] == cur;
        if (on) ui.fillRound(r.x, r.y, r.w, r.h, 6 * s, accent); else if (inside(r, m_mx, m_my)) ui.fillRound(r.x, r.y, r.w, r.h, 6 * s, hover);
        ui.textAt(x2 + pad, ty + 3 * s, fit(UiFont::Body, all[k] < 0 ? L"Без вещи" : wearItem(all[k]).name, w2 - 2 * pad - 8 * s).c_str(), on ? dark : all[k] < 0 ? dim : ink);
        m_hits.push_back({ r, HIT_ITEM, all[k] });
    }
    if (n > m_visible) { const float bh = m_visible * ih, k = bh * m_visible / n; ui.fillRound(x2 + w2 - 7 * s, top, 3 * s, bh, 1.5f * s, hover); ui.fillRound(x2 + w2 - 7 * s, top + (bh - k) * m_scroll / (n - m_visible), 3 * s, k, 1.5f * s, dim); }
    // ---- its colours ----
    float cy = y + h - pad - small - 8 * s - dyeH; ui.fillRect(x2 + pad, cy, w2 - 2 * pad, 1 * s, UiColor(1, 1, 1, 0.12f)); cy += 8 * s;
    if (cur >= 0) {
        ui.textAt(UiFont::Small, x2 + pad, cy, L"Цвет", dim); ui.textAt(x2 + pad, cy + small, fit(UiFont::Body, wearItem(cur).dyes.dyes[outfit.dye[slot]].name, w2 - 2 * pad).c_str(), ink); cy += small + line + 7 * s;
        for (int k = 0; k < dyes; ++k) {
            const Dye& d = wearItem(cur).dyes.dyes[k]; const DevUI::Rect r = { x2 + pad + (k % per) * (sw + sg), cy + (k / per) * (sw + sg), sw, sw };
            ui.fillRound(r.x, r.y, sw, sw, 6 * s, paint(d.c[0]));
            if (d.c[1] != d.c[0]) ui.fillRound(r.x + sw * 0.5f, r.y + sw * 0.5f, sw * 0.5f, sw * 0.5f, 4 * s, paint(d.c[1]));
            ui.strokeRound(r.x - 1 * s, r.y - 1 * s, sw + 2 * s, sw + 2 * s, 7 * s, k == outfit.dye[slot] ? accent : UiColor(1, 1, 1, 0.18f), (k == outfit.dye[slot] ? 2.5f : 1.f) * s);
            m_hits.push_back({ r, HIT_DYE, k });
        }
    }
    ui.textAt(UiFont::Small, x2 + pad, y + h - pad - small, L"\u2190 \u2192 вещь   Q E цвет", dim);
}

} // namespace pm
