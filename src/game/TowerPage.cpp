// See TowerPage.h.
#include "TowerPage.h"
#include <algorithm>
#include <cmath>
#include <sstream>

namespace pm {
namespace {
const UiColor kInk(.90f, .92f, .95f), kDim(.56f, .61f, .69f), kGold(.95f, .74f, .32f), kRow(.055f, .070f, .095f, .9f), kRowOn(.11f, .145f, .20f, .96f);
std::wstring wide(const std::string& s) { return std::wstring(s.begin(), s.end()); }
UiColor faded(UiColor c, float a) { c.a *= a; return c; }
}

void TowerPage::open(int who, const std::string& title, const std::string& sub, std::vector<TowerLine> all) {
    m_who = who; m_title = title; m_sub = sub; m_lines = std::move(all);
    m_body.clear(); m_said.clear();
    m_at = m_top = 0; m_columns = 1;
    m_mx = m_my = -1;
}
void TowerPage::pick(int id) {
    for (size_t i = 0; i < m_lines.size(); ++i) if (m_lines[i].id == id) m_at = (int)i;
}
std::vector<std::string> TowerPage::wrapped(float wide_, float cell) const {
    // The body face has letters of one width, so a line is so many letters.
    const size_t most = (size_t)std::max(12.0f, wide_ / std::max(1.0f, cell));
    std::vector<std::string> out;
    std::istringstream in(m_body);
    for (std::string para; std::getline(in, para);) {
        std::istringstream words(para);
        std::string line;
        for (std::string w; words >> w;) {
            if (!line.empty() && line.size() + 1 + w.size() > most) { out.push_back(line); line.clear(); }
            line += (line.empty() ? "" : " ") + w;
        }
        out.push_back(line);
    }
    return out;
}
TowerPage::Shape TowerPage::shape(float w, float h, const DevUI& ui) const {
    Shape p;
    p.s = std::max(ui.scale(), .75f);
    p.line = ui.lineHeight();
    const float pad = 18 * p.s, wide_ = std::min(w * .92f, (m_columns > 1 ? 900.0f : 700.0f) * p.s);
    p.bodyLines = m_body.empty() ? 0 : (int)wrapped(wide_ - 2 * pad, ui.measureText(L"nnnnnnnnnn") * .1f).size();
    p.row = 1.5f * p.line + 4 * p.s;
    const int need = ((int)m_lines.size() + m_columns - 1) / m_columns;
    const float head = 2.6f * p.line + 20 * p.s + (p.bodyLines ? ((float)p.bodyLines + .8f) * p.line : 0.0f), foot = 1.9f * p.line + pad;
    p.rows = std::max(1, std::min(need, (int)((h * .88f - head - foot) / p.row)));
    const float high = head + foot + (float)p.rows * p.row;
    p.all = { .5f * (w - wide_), .5f * (h - high), wide_, high };
    p.list = { p.all.x + pad, p.all.y + head, wide_ - 2 * pad, (float)p.rows * p.row };
    p.col = p.list.w / (float)m_columns;
    return p;
}
TowerPage::Box TowerPage::cell(const Shape& p, int i) const {
    const int k = i - m_top * m_columns;
    return { p.list.x + p.col * (float)(k % m_columns), p.list.y + p.row * (float)(k / m_columns), p.col - (m_columns > 1 ? 6 * p.s : 0), p.row - 4 * p.s };
}

int TowerPage::update(const DevUIInput& in, float w, float h, const DevUI& ui) {
    if (!isOpen() || m_lines.empty()) return -1;
    const Shape p = shape(w, h, ui);
    const int n = (int)m_lines.size(), rows = (n + m_columns - 1) / m_columns;
    if (in.navUp) m_at = std::max(0, m_at - m_columns);
    if (in.navDown) m_at = std::min(n - 1, m_at + m_columns);
    if (m_columns > 1) { if (in.navLeft) m_at = std::max(0, m_at - 1); if (in.navRight) m_at = std::min(n - 1, m_at + 1); }
    if (in.wheel != 0) m_top = std::max(0, std::min(rows - p.rows, m_top - (in.wheel > 0 ? 1 : -1)));
    else if (in.navUp || in.navDown) { if (m_at / m_columns < m_top) m_top = m_at / m_columns; if (m_at / m_columns >= m_top + p.rows) m_top = m_at / m_columns - p.rows + 1; }
    bool hit = in.navActivate;
    const bool moved = in.mouseX != m_mx || in.mouseY != m_my;
    m_mx = in.mouseX; m_my = in.mouseY;
    if (moved || in.mouseClicked)
        for (int i = m_top * m_columns; i < std::min(n, (m_top + p.rows) * m_columns); ++i)
            if (cell(p, i).has(in.mouseX, in.mouseY)) { m_at = i; hit = hit || in.mouseClicked; }
    if (!hit || m_at < 0 || m_at >= n || !m_lines[(size_t)m_at].on) return -1;
    return m_lines[(size_t)m_at].id;
}

void TowerPage::draw(DevUI& ui, float w, float h) const {
    if (!isOpen()) return;
    const Shape p = shape(w, h, ui);
    const float s = p.s, pad = 18 * s, x0 = p.all.x + pad;
    ui.fillRect(0, 0, w, h, UiColor(0, 0, 0, .26f));
    ui.fillRect(p.all.x, p.all.y, p.all.w, p.all.h, UiColor(.022f, .030f, .045f, .95f));
    ui.strokeRect(p.all.x, p.all.y, p.all.w, p.all.h, UiColor(.20f, .25f, .33f, .9f), std::max(1.0f, s));
    ui.fillRect(x0, p.all.y + pad, 44 * s, 4 * s, kGold);
    ui.textAt(x0, p.all.y + pad + 8 * s, wide(m_title).c_str(), kInk);
    ui.textAt(x0, p.all.y + pad + 8 * s + p.line, wide(m_sub).c_str(), kDim);
    float y = p.all.y + pad + 8 * s + 2.5f * p.line;
    if (p.bodyLines) for (const std::string& l : wrapped(p.list.w, ui.measureText(L"nnnnnnnnnn") * .1f)) { ui.textAt(x0, y, wide(l).c_str(), UiColor(.78f, .81f, .86f)); y += p.line; }
    const int n = (int)m_lines.size(), rows = (n + m_columns - 1) / m_columns;
    for (int i = m_top * m_columns; i < std::min(n, (m_top + p.rows) * m_columns); ++i) {
        const TowerLine& l = m_lines[(size_t)i];
        const Box b = cell(p, i);
        const bool on = i == m_at;
        ui.fillRect(b.x, b.y, b.w, b.h, on ? kRowOn : kRow);
        if (on || l.lit) ui.fillRect(b.x, b.y, 4 * s, b.h, l.lit ? UiColor(1, .55f, .15f) : kGold);
        const float a = l.on ? 1.0f : .45f, ty = b.y + .5f * (b.h - p.line);
        const std::wstring note = wide(l.note);
        const float nw = note.empty() ? 0.0f : ui.measureText(note.c_str());
        std::wstring t = wide(l.text);
        const float room = b.w - 26 * s - nw - (nw > 0 ? 12 * s : 0);
        while (t.size() > 3 && ui.measureText(t.c_str()) > room) t.pop_back();
        ui.textAt(b.x + 14 * s, ty, t.c_str(), faded(l.lit ? kGold : kInk, a));
        if (nw > 0) ui.textRight(b.x + b.w - 12 * s, ty, note.c_str(), faded(kDim, a));
    }
    if (rows > p.rows) {
        const float bx = p.all.x + p.all.w - 9 * s, len = p.list.h * (float)p.rows / (float)rows;
        ui.fillRect(bx, p.list.y, 3 * s, p.list.h, UiColor(.12f, .15f, .20f));
        ui.fillRect(bx, p.list.y + (p.list.h - len) * (float)m_top / (float)(rows - p.rows), 3 * s, len, kDim);
    }
    const float fy = p.all.y + p.all.h - 1.6f * p.line;
    if (!m_said.empty()) ui.textAt(x0, fy, wide(m_said).c_str(), kGold);
    ui.textRight(p.all.x + p.all.w - pad, fy, L"Esc  leave", kDim);
}

} // namespace pm
