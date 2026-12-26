// PagePen.cpp - see PagePen.h.
#include "PagePen.h"
#include <algorithm>
#include <cwctype>

namespace pm {

// ---- words ------------------------------------------------------------------------
namespace {
bool letter(wchar_t c) { return (c >= L'a' && c <= L'z') || (c >= L'A' && c <= L'Z'); }
// What may stay as it is inside a translated line: a figure, or a name of a few words.
bool stays(const std::wstring& t) {
    int words = 1;
    bool any = false;
    for (wchar_t c : t) { words += c == L' '; any = any || letter(c); }
    return !any || (words <= 5 && !(t[0] >= L'a' && t[0] <= L'z'));
}
bool known(const std::wstring& t, std::wstring& out) {
    if (t.empty()) return false;
    out = look::say(t);
    if (out != t) return true;
    // A day: "Mon 5 Jan".
    static const wchar_t* const en[] = { L"Mon", L"Tue", L"Wed", L"Thu", L"Fri", L"Sat", L"Sun", L"Jan", L"Feb", L"Mar", L"Apr", L"May", L"Jun", L"Jul", L"Aug", L"Sep", L"Oct", L"Nov", L"Dec" };
    static const wchar_t* const ru[] = { L"\u043F\u043D", L"\u0432\u0442", L"\u0441\u0440", L"\u0447\u0442", L"\u043F\u0442", L"\u0441\u0431", L"\u0432\u0441", L"\u044F\u043D\u0432.", L"\u0444\u0435\u0432\u0440.", L"\u043C\u0430\u0440\u0442\u0430",
                                         L"\u0430\u043F\u0440.", L"\u043C\u0430\u044F", L"\u0438\u044E\u043D\u044F", L"\u0438\u044E\u043B\u044F", L"\u0430\u0432\u0433.", L"\u0441\u0435\u043D\u0442.", L"\u043E\u043A\u0442.", L"\u043D\u043E\u044F\u0431.", L"\u0434\u0435\u043A." };
    if (language() == Lang::Russian && t.size() >= 9 && t.size() <= 10 && t[3] == L' ' && t[t.size() - 4] == L' ') {
        int day = -1, month = -1;
        for (int i = 0; i < 7; ++i) if (t.compare(0, 3, en[i]) == 0) day = i;
        for (int i = 7; i < 19; ++i) if (t.compare(t.size() - 3, 3, en[i]) == 0) month = i;
        if (day >= 0 && month >= 0) { out = std::wstring(ru[day]) + t.substr(3, t.size() - 6) + ru[month]; return true; }
    }
    // "Lately." is "Lately" and a full stop.
    const wchar_t end = t.back();
    if (t.size() > 1 && (end == L'.' || end == L':')) { const std::wstring bare = t.substr(0, t.size() - 1), s = look::say(bare); if (s != bare) { out = s + end; return true; } }
    return false;
}
bool parts(const std::wstring& t, std::wstring& out, int deep) {
    if (known(t, out)) return true;
    if (deep > 5) return false;
    static const wchar_t* const between[] = { L". ", L": ", L"; ", L", " };
    for (const wchar_t* b : between) {
        for (size_t at = t.find(b); at != std::wstring::npos; at = t.find(b, at + 1)) {
            const std::wstring left = t.substr(0, at), right = t.substr(at + 2);
            if (left.empty() || right.empty()) continue;
            std::wstring l = left, r = right;
            const bool a = parts(left, l, deep + 1), c = parts(right, r, deep + 1);
            if ((a || c) && (a || stays(left)) && (c || stays(right))) { out = l + b + r; return true; }
        }
    }
    return false;
}
}

std::wstring phrase(const std::string& t) { return phrase(look::widen(t)); }
std::wstring phrase(const std::wstring& w) {
    if (language() == Lang::English) return w;
    // Three spaces stand between things that have nothing to do with one another.
    std::wstring all;
    for (size_t at = 0; at < w.size();) {
        const size_t end = std::min(w.find(L"   ", at), w.size());
        const std::wstring one = w.substr(at, end - at);
        std::wstring out;
        all += parts(one, out, 0) ? out : one;
        if (end < w.size()) all += L"   ";
        at = end + 3;
    }
    return all;
}
UiColor onTop(const UiColor& c) { return c.r + c.g + c.b > 1.2f ? look::kOnLamp : look::kInk; }

// ---- the pen ------------------------------------------------------------------------
PagePen::PagePen(DevUI& u, float w_, float h_, std::vector<JobMark>* t, float zoom)
    : m_smaller(u, zoom), q(u), ui(u), w(w_), h(h_), s(q.s * zoom), line(u.lineHeight(UiFont::Text)), cell(u.wide(UiFont::Text, L"0")) {
    q.s = s;
    if (t) q.trace = t;
}
void PagePen::edge(float x, float y, float ww, float hh, const UiColor& c, float t, float radius) const {
    q.outline({ x, y, ww, hh }, c, radius, t);
    if (!q.trace) return;
    JobMark m;
    m.what = JobMark::Edge; m.x0 = x; m.y0 = y; m.x1 = x + ww; m.y1 = y + hh; m.color = c; m.thick = t;
    q.trace->push_back(m);
}
std::vector<std::wstring> PagePen::wrap(const std::wstring& t, float room, int most, UiFont f) const {
    // A word longer than the line is broken where the line ends: a player may write one.
    std::wstring all;
    float now = 0.0f;
    for (wchar_t c : t) {
        const wchar_t one[2] = { c, 0 };
        if (c == L' ') now = 0.0f;
        else if ((now += ui.wide(f, one)) > room) { all += L' '; now = ui.wide(f, one); }
        all += c;
    }
    std::vector<std::wstring> out;
    for (const std::vector<look::FlowRun>& l : q.flow(f, all, room, most).lines) out.push_back(l.empty() ? std::wstring() : l[0].text);
    return out;
}
float PagePen::block(float x, float y, float room, int most, const std::string& t, const UiColor& c, UiFont f) const { return block(x, y, room, most, phrase(t), c, f); }
float PagePen::block(float x, float y, float room, int most, const std::wstring& t, const UiColor& c, UiFont f) const {
    const std::vector<std::wstring> l = wrap(t, room, most, f);
    const float pitch = 1.15f * ui.lineHeight(f);
    for (size_t i = 0; i < l.size(); ++i) q.text(f, x, y + pitch * (float)i, l[i], c);
    return pitch * (float)l.size();
}

} // namespace pm
