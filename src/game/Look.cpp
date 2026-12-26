// Look.cpp - the parts of the game's screens. See Look.h.
#include "Look.h"
#include <algorithm>
#include <cmath>
#include "../core/KeyMap.h"
#include "../core/Math.h"
#include "JobBoard.h"

namespace pm {
namespace look {

UiColor mixed(const UiColor& a, const UiColor& b, float t) {
    return UiColor(lerpf(a.r, b.r, t), lerpf(a.g, b.g, t), lerpf(a.b, b.b, t), lerpf(a.a, b.a, t));
}

std::wstring widen(const char* s) {
    std::wstring w;
    for (; s && *s; ++s) w += (wchar_t)(unsigned char)*s;
    return w;
}

std::wstring capital(std::wstring s) {
    if (s.empty()) return s;
    wchar_t& c = s[0];
    if ((c >= L'a' && c <= L'z') || (c >= 0x0430 && c <= 0x044F)) c = (wchar_t)(c - 0x20);
    else if (c == 0x0451) c = 0x0401;
    return s;
}

// ---- prompts ------------------------------------------------------------------
namespace {
// The name of a key the way the game asks for it, or 0.
int keyCalled(const std::wstring& t) {
    if (t.size() == 1 && ((t[0] >= L'A' && t[0] <= L'Z') || (t[0] >= L'0' && t[0] <= L'9') || t[0] == L'/' || t[0] == L'-'))
        return t[0] == L'/' ? VK_OEM_2 : t[0] == L'-' ? VK_OEM_MINUS : (int)t[0];
    if (t == L"Esc") return VK_ESCAPE;
    if (t == L"Enter") return VK_RETURN;
    if (t == L"Space") return VK_SPACE;
    if (t == L"Tab") return VK_TAB;
    if (t == L"Shift") return VK_SHIFT;
    if (t == L"Ctrl") return VK_CONTROL;
    return 0;
}
// "F", "W S", "E / Q": every word of it a key. A slash alone between two is no key.
bool keysOf(const std::wstring& t, std::vector<std::wstring>& out) {
    std::vector<std::wstring> w(1);
    for (wchar_t c : t) { if (c == L' ') w.emplace_back(); else w.back() += c; }
    out.clear();
    for (size_t i = 0; i < w.size(); ++i) {
        if (w[i] == L"/" && i > 0 && i + 1 < w.size()) continue;
        const int vk = keyCalled(w[i]);
        if (!vk) return false;
        const int now = keyMap().physical(vk);
        out.push_back(vk == VK_ESCAPE ? L"Esc" : say(KeyMap::keyName(now ? now : vk)));
    }
    return !out.empty();
}
}

std::vector<PromptPart> promptOf(const wchar_t* raw) {
    std::vector<PromptPart> all;
    if (!raw) return all;
    const std::wstring s(raw);
    for (size_t i = 0; i < s.size();) {
        size_t end = s.find(L"  ", i);
        if (end == std::wstring::npos) end = s.size();
        std::wstring t = s.substr(i, end - i);
        i = end;
        while (i < s.size() && s[i] == L' ') ++i;
        if (t.empty()) continue;
        std::vector<std::wstring> keys;
        if (keysOf(t, keys)) { all.push_back({ keys, L"" }); continue; }
        t = say(t);
        if (all.empty()) all.push_back({});
        std::wstring& to = all.back().text;
        to = to.empty() ? capital(t) : to + L" \u00B7 " + t;
    }
    return all;
}
bool hasKey(const std::vector<PromptPart>& p) {
    for (const PromptPart& q : p) if (!q.keys.empty()) return true;
    return false;
}

// ---- the pen -------------------------------------------------------------------
Pen::Pen(DevUI& u_, float show_) : ui(u_), s(std::max(u_.scale(), 0.6f)), show(show_) {}

std::wstring Pen::fit(UiFont f, const std::wstring& t, float room) const {
    if (width(f, t) <= room) return t;
    std::wstring c = t;
    while (!c.empty() && width(f, c + L"\u2026") > room) c.pop_back();
    while (!c.empty() && c.back() == L' ') c.pop_back();
    return c + L"\u2026";
}

namespace {
void note(std::vector<JobMark>* to, JobMark::What what, const Box& b, const UiColor& c, const std::wstring& s = L"") {
    if (!to) return;
    JobMark m;
    m.what = what; m.x0 = b.x; m.y0 = b.y; m.x1 = b.x + b.w; m.y1 = b.y + b.h; m.color = c; m.s = s;
    to->push_back(m);
}
}
void Pen::text(UiFont f, float x, float y, const std::wstring& t, const UiColor& c, float edge) const {
    if (t.empty()) return;
    ui.put(f, x + dx, y + dy, t.c_str(), faded(c, show), edge);
    note(trace, JobMark::Text, { x + dx, y + dy, width(f, t), line(f) }, faded(c, show), t);
}
void Pen::right(UiFont f, float x, float y, const std::wstring& t, const UiColor& c, float edge) const { text(f, x - width(f, t), y, t, c, edge); }
void Pen::middle(UiFont f, float x, float y, const std::wstring& t, const UiColor& c, float edge) const { text(f, x - 0.5f * width(f, t), y, t, c, edge); }
void Pen::inBox(UiFont f, const Box& b, const std::wstring& t, const UiColor& c, float edge) const {
    middle(f, b.x + 0.5f * b.w, b.y + 0.5f * (b.h - line(f)), t, c, edge);
}
void Pen::mark(wchar_t m, float x, float y, const UiColor& c, bool large, float edge) const {
    if (!m) return;
    const wchar_t t[2] = { m, 0 };
    ui.put(large ? UiFont::MarkLarge : UiFont::Mark, x + dx, y + dy, t, faded(c, show), edge);
}
void Pen::markIn(wchar_t m, const Box& b, const UiColor& c, bool large, float edge) const {
    const float k = markSize(large);
    mark(m, b.x + 0.5f * (b.w - k), b.y + 0.5f * (b.h - k), c, large, edge);
}

Flow Pen::flow(UiFont f, const std::wstring& t, float room, int most) const {
    Flow out;
    out.font = f;
    out.pitch = std::floor(line(f) * 1.14f + 0.5f);
    // Words first: a word is what stands between two spaces, and may be of a cap and a comma.
    struct Word { std::vector<FlowRun> runs; float w = 0; };
    std::vector<Word> words;
    Word now;
    FlowRun run;
    bool key = false, any = false;
    auto endRun = [&] {
        if (run.text.empty()) return;
        run.key = key;
        run.x = now.w;
        now.w += key ? capWidth(run.text) : width(f, run.text);
        now.runs.push_back(run);
        any = any || key;
        run = FlowRun();
    };
    auto endWord = [&] { endRun(); if (!now.runs.empty()) words.push_back(now); now = Word(); };
    for (wchar_t c : t) {
        if (c == 1) { endRun(); key = true; }
        else if (c == 2) { endRun(); key = false; }
        else if (c == L' ' && !key) endWord();
        else run.text += c;
    }
    endWord();
    if (any) out.pitch = std::max(out.pitch, capHeight() + u(3.0f));
    const float space = width(f, L" ");
    float x = 0.0f;
    for (size_t i = 0; i < words.size(); ++i) {
        const Word& w = words[i];
        const bool next = out.lines.empty() || x + space + w.w > room + 0.5f;
        if (next) {
            if ((int)out.lines.size() == most) {
                // No more room: the last line says that there was more.
                std::vector<FlowRun>& last = out.lines.back();
                FlowRun& r = last.back();
                if (!r.key) r.text = fit(f, r.text + L" " + w.runs[0].text + L"\u2026\u2026\u2026", std::max(room - r.x, width(f, L"\u2026")));
                break;
            }
            out.lines.emplace_back();
            x = 0.0f;
        } else x += space;
        for (const FlowRun& r : w.runs) {
            std::vector<FlowRun>& l = out.lines.back();
            // Plain words of one line are drawn as one string.
            if (!r.key && r.x == 0.0f && !l.empty() && !l.back().key && !next) l.back().text += L" " + r.text;
            else { l.push_back(r); l.back().x = x + r.x; }
        }
        x += w.w;
    }
    return out;
}

void Pen::draw(const Flow& f, float x, float y, const UiColor& c, float edge, Cap how) const {
    for (const std::vector<FlowRun>& l : f.lines) {
        for (const FlowRun& r : l) {
            if (r.key) cap(x + r.x, y + 0.5f * (f.pitch - capHeight()), r.text, how);
            else text(f.font, x + r.x, y + 0.5f * (f.pitch - line(f.font)), r.text, c, edge);
        }
        y += f.pitch;
    }
}

void Pen::fill(const Box& b, const UiColor& c, float radius) const {
    ui.fillRound(b.x + dx, b.y + dy, b.w, b.h, radius, faded(c, show));
    note(trace, JobMark::Fill, { b.x + dx, b.y + dy, b.w, b.h }, faded(c, show));
}
void Pen::outline(const Box& b, const UiColor& c, float radius, float t) const { ui.strokeRound(b.x + dx, b.y + dy, b.w, b.h, radius, faded(c, show), t); }
void Pen::fade(const Box& b, const UiColor& from, const UiColor& to, bool down, float radius) const {
    ui.fillFade(b.x + dx, b.y + dy, b.w, b.h, faded(from, show), faded(to, show), down, radius);
}
void Pen::soft(const Box& b, float radius, float blur, const UiColor& c) const { ui.fillSoft(b.x + dx, b.y + dy, b.w, b.h, radius, blur, faded(c, show)); }
void Pen::glass(const Box& b, const UiColor& tint, float radius) const {
    ui.glass(b.x + dx, b.y + dy, b.w, b.h, u(radius), tint, show);
    note(trace, JobMark::Fill, { b.x + dx, b.y + dy, b.w, b.h }, faded(tint, show));
    if (radius > 0.0f) outline(b, UiColor(1, 1, 1, 0.075f), u(radius), hair());
}

// ---- parts ----------------------------------------------------------------------
void Pen::lamp(float x, float y, float h, const UiColor& c) const {
    const float w = std::max(u(3.0f), 2.0f);
    soft({ x - u(3.0f), y, w + u(6.0f), h }, u(4.0f), u(12.0f), faded(c, 0.40f));
    fill({ x, y, w, h }, c, 0.5f * w);
}
void Pen::lampRow(const Box& b, float on, const UiColor& c) const {
    if (on <= 0.0f) return;
    fade(b, faded(c, 0.26f * on), faded(c, 0.02f * on), false, u(kRoundSmall));
    const float h = std::min(b.h - u(10.0f), u(26.0f)) * (0.4f + 0.6f * on);
    lamp(b.x, b.y + 0.5f * (b.h - h), h, faded(c, on));
}

float Pen::capWidth(const std::wstring& key) const { return std::max(width(UiFont::Caption, key) + u(11.0f), capHeight()); }
float Pen::cap(float x, float y, const std::wstring& key, Cap how) const {
    const Box b{ x, y, capWidth(key), capHeight() };
    const float r = u(kRoundSmall);
    if (how == Cap::Street) {
        soft({ b.x, b.y + u(1.0f), b.w, b.h }, r, u(7.0f), UiColor(0, 0, 0, 0.55f));
        fill(b, UiColor(kInk.r, kInk.g, kInk.b, 0.96f), r);
        fade({ b.x, b.y + b.h - u(5.0f), b.w, u(5.0f) }, UiColor(0, 0, 0, 0.0f), UiColor(0, 0, 0, 0.16f), true, r);
        inBox(UiFont::Caption, b, key, UiColor(0.07f, 0.08f, 0.10f));
    } else {
        fill(b, how == Cap::Lit ? kLamp : UiColor(1, 1, 1, 0.09f), r);
        if (how == Cap::Menu) outline(b, UiColor(1, 1, 1, 0.24f), r, hair());
        inBox(UiFont::Caption, b, key, how == Cap::Lit ? kOnLamp : kInk);
    }
    return b.w;
}

float Pen::prompt(float x, float y, const std::vector<PromptPart>& p, const UiColor& ink, bool dry, Cap how, float edge) const {
    const float from = x, h = capHeight(), ty = y + 0.5f * (h - line(UiFont::TextStrong));
    for (size_t i = 0; i < p.size(); ++i) {
        if (i) x += u(18.0f);
        for (const std::wstring& k : p[i].keys) x += (dry ? capWidth(k) : cap(x, y, k, how)) + u(4.0f);
        if (!p[i].keys.empty()) x += u(4.0f);
        if (p[i].text.empty()) continue;
        if (!dry) text(UiFont::TextStrong, x, ty, p[i].text, p[i].keys.empty() ? faded(ink, 0.82f) : ink, edge);
        x += width(UiFont::TextStrong, p[i].text);
    }
    return x - from;
}

void Pen::meter(const Box& b, float share, const UiColor& c, float edge) const {
    const float r = 0.5f * b.h;
    if (edge > 0.0f) soft({ b.x - u(1.0f), b.y - u(1.0f), b.w + u(2.0f), b.h + u(2.0f) }, r, u(6.0f), UiColor(0, 0, 0, 0.6f * edge));
    fill(b, edge > 0.0f ? UiColor(0.05f, 0.06f, 0.08f, 0.62f) : kGroove, r);
    share = saturate(share);
    if (share > 0.004f) fill({ b.x, b.y, std::max(b.w * share, b.h), b.h }, c, r);
}
void Pen::toggle(const Box& b, float on, bool lit) const {
    const float in = u(3.0f), d = b.h - 2.0f * in;
    fill(b, mixed(kGroove, kLamp, on), 0.5f * b.h);
    if (lit) outline(b, faded(kLamp, 0.55f * (1.0f - on)), 0.5f * b.h, hair());
    fill({ b.x + in + (b.w - 2.0f * in - d) * on, b.y + in, d, d }, mixed(lit ? kInk : kSoft, kOnLamp, on), 0.5f * d);
}
void Pen::slider(const Box& t, float share, float usual, bool lit) const {
    const float th = u(4.0f), cy = t.y + 0.5f * t.h, k = u(lit ? 7.0f : 6.0f), x = t.x + t.w * saturate(share);
    fill({ t.x, cy - 0.5f * th, t.w, th }, kGroove, 0.5f * th);
    if (usual >= 0.0f) fill({ t.x + t.w * usual - 0.5f * hair(), cy - u(6.0f), hair(), u(12.0f) }, UiColor(1, 1, 1, 0.30f));
    fill({ t.x, cy - 0.5f * th, std::max(x - t.x, 0.5f * th), th }, lit ? kLamp : faded(kLamp, 0.72f), 0.5f * th);
    if (lit) soft({ x - k, cy - k, 2 * k, 2 * k }, k, u(10.0f), faded(kLamp, 0.5f));
    fill({ x - k, cy - k, 2 * k, 2 * k }, kInk, k);
}
void Pen::scroll(const Box& t, float first, float seen) const {
    if (seen >= 1.0f) return;
    const float h = std::max(t.h * seen, u(28.0f));
    fill(t, faded(kGroove, 0.5f), 0.5f * t.w);
    fill({ t.x, t.y + (t.h - h) * saturate(first), t.w, h }, faded(kInk, 0.45f), 0.5f * t.w);
}


// ---- during play ------------------------------------------------------------------
float Pen::stack(DevUI::Dock at, float high, float gap) const {
    float& used = ui.dock(at);
    const bool low = at == DevUI::Dock::Bottom || at == DevUI::Dock::BottomRight;
    // The lower middle stands a little higher than the corners: it is read with the street.
    const float from = u(at == DevUI::Dock::Bottom ? 34.0f : kEdge) + used;
    used += high + u(gap);
    return low ? ui.viewH() - from - high : from;
}

void Pen::shade(const Box& b) const { soft({ b.x - u(4.0f), b.y - u(4.0f), b.w + u(8.0f), b.h + u(8.0f) }, u(16.0f), u(34.0f), UiColor(0.0f, 0.0f, 0.0f, 0.46f)); }

void Pen::offer(const std::vector<PromptPart>& q) const {
    if (!q.empty()) prompt(0.5f * (ui.viewW() - prompt(0, 0, q, kInk, true)), stack(DevUI::Dock::Bottom, capHeight()), q, kInk);
}

float Pen::cardWidth() const { return std::min(std::max(u(300.0f), 0.21f * ui.viewW()), 0.34f * ui.viewW()); }

float Pen::card(const TaskCard& c, float top) const {
    // A long text gets a wider card before it gets a tall one: the corner under it is the speed's.
    float w = cardWidth();
    const float in = u(13.0f);
    if (flow(UiFont::Text, c.body, w - in, 9).lines.size() > 4) w = std::min(1.3f * w, 0.36f * ui.viewW());
    const float x = ui.viewW() - u(kEdge) - w, room = w - in, r = x + w, gap = u(5.0f), bar = u(4.0f);
    const float clockW = c.clock.empty() ? 0.0f : width(UiFont::TextStrong, c.clock) + u(12.0f);
    const Flow title = flow(UiFont::Caption, c.title, room - clockW, 3), head = flow(UiFont::TextStrong, c.head, room, c.headMost),
               body = flow(UiFont::Text, c.body, room, c.bodyMost), note = flow(UiFont::Text, c.note, room, 5);
    std::vector<Flow> press;
    for (const TaskCard::Key& k : c.keys) press.push_back(flow(UiFont::Text, L"\x01" + k.key + L"\x02 " + k.text, room, 5));
    const float titleH = std::max(title.high(), c.clock.empty() ? 0.0f : line(UiFont::TextStrong)), row = line(UiFont::Text) + u(3.0f);
    float h = titleH + gap + head.high() + body.high();
    if (c.meter >= 0.0f) h += gap + row;
    if (c.hold > 0.0f) h += gap + bar;
    for (const Flow& f : press) h += gap + f.high();
    if (!c.count.empty() || !c.sum.empty()) h += gap + row;
    if (c.steps > 1 || c.progress >= 0.0f) h += gap + bar;
    if (!note.lines.empty()) h += gap + note.high();

    shade({ x, top, w, h });
    lamp(x, top + u(1.0f), h - u(2.0f), c.accent);
    const float tx = x + in;
    float y = top;
    draw(title, tx, y + 0.5f * (titleH - title.high()), c.accent, kOnStreet);
    if (!c.clock.empty()) right(UiFont::TextStrong, r, y + 0.5f * (titleH - line(UiFont::TextStrong)), c.clock, c.hurry ? kBad : kInk, kOnStreet);
    y += titleH + gap;
    draw(head, tx, y, c.headInk, kOnStreet); y += head.high();
    draw(body, tx, y, kPlain, kOnStreet); y += body.high();
    if (c.meter >= 0.0f) {
        y += gap;
        const float label = c.meterOf.empty() ? 0.0f : std::min(width(UiFont::Text, c.meterOf) + u(10.0f), 0.5f * room);
        if (label > 0.0f) text(UiFont::Text, tx, y, fit(UiFont::Text, c.meterOf, label), kPlain, kOnStreet);
        meter({ tx + label, y + 0.5f * (line() - bar), room - label, bar }, c.meter, c.meterInk, 1.0f);
        y += row;
    }
    if (c.hold > 0.0f) { y += gap; meter({ tx, y, room, bar }, c.hold, kWay, 1.0f); y += bar; }
    for (const Flow& f : press) { y += gap; draw(f, tx, y, kInk, kOnStreet, Cap::Street); y += f.high(); }
    if (!c.count.empty() || !c.sum.empty()) {
        y += gap;
        if (!c.count.empty()) text(UiFont::Text, tx, y, c.count, kPlain, kOnStreet);
        if (!c.sum.empty()) right(UiFont::TextStrong, r, y, c.sum, c.sumInk, kOnStreet);
        y += row;
    }
    if (c.steps > 1) {
        // The steps as beads: gone, now, to come.
        y += gap;
        const float each = (room + u(3.0f)) / (float)c.steps, bead = std::max(each - u(3.0f), 1.0f);
        for (int i = 0; i < c.steps; ++i) fill({ tx + each * (float)i, y, bead, bar }, i < c.step ? c.accent : i == c.step ? kInk : UiColor(0.05f, 0.06f, 0.08f, 0.6f), 0.5f * bar);
        y += bar;
    } else if (c.progress >= 0.0f) { y += gap; meter({ tx, y, room, bar }, c.progress, c.accent, 1.0f); y += bar; }
    if (!note.lines.empty()) { y += gap; draw(note, tx, y, c.accent, kOnStreet); y += note.high(); }
    ui.dock(DevUI::Dock::TopRight) = std::max(ui.dock(DevUI::Dock::TopRight), y - u(kEdge) + u(14.0f));
    return y;
}

float Pen::notice(wchar_t sign, const std::wstring& over, const std::wstring& title, const std::wstring& body, float top, float shown, const UiColor& c, int most) const {
    const float w = cardWidth(), in = u(13.0f), icon = sign ? markSize() + u(11.0f) : 0.0f, room = w - 2.0f * in - icon;
    const Flow t = flow(UiFont::TextStrong, title, room, 2), b = flow(UiFont::Text, body, room, most);
    const float upper = over.empty() ? 0.0f : line(UiFont::Caption) + u(1.0f), h = 2.0f * u(10.0f) + upper + t.high() + b.high();
    Pen p = *this;
    p.show *= ease(shown);
    p.dx += (1.0f - ease(shown)) * u(28.0f);
    const Box box{ ui.viewW() - u(kEdge) - w, top, w, h };
    p.glass(box);
    float y = top + u(10.0f);
    const float tx = box.x + in + icon;
    if (sign) p.mark(sign, box.x + in, y + 0.5f * ((upper > 0.0f ? upper : t.pitch) - markSize()), c);
    if (upper > 0.0f) { p.text(UiFont::Caption, tx, y, over, c); y += upper; }
    p.draw(t, tx, y, kInk); y += t.high();
    p.draw(b, tx, y, kSoft);
    // The room closes as it goes, so that what stands under it does not jump.
    ui.dock(DevUI::Dock::TopRight) = std::max(ui.dock(DevUI::Dock::TopRight), top - u(kEdge) + (h + u(8.0f)) * ease(shown));
    return top + h;
}

int Pen::speech(const Speech& t, const DevUIInput& in) const {
    // Between the small map and the speed, whatever the window.
    const float w = std::min(std::min(u(620.0f), 0.56f * ui.viewW()), ui.viewW() - 540.0f), cx = 0.5f * ui.viewW(), pad = u(16.0f), gap = u(7.0f);
    auto out = [&](Flow f) {                 // broken first and written out after, so that no word jumps to the next line
        size_t all = 0;
        for (const auto& l : f.lines) for (const FlowRun& r : l) all += r.text.size() + 1;
        size_t left = t.share >= 1.0f ? all : (size_t)std::ceil((float)all * saturate(t.share));
        for (auto& l : f.lines) for (FlowRun& r : l) {
            if (r.text.size() > left) r.text.resize(left);
            left -= std::min(left, r.text.size() + 1);
        }
        return f;
    };
    if (t.passing) {
        const Flow words = flow(UiFont::TextStrong, t.line, w - 2.0f * pad, 12);
        const float who = t.who.empty() ? 0.0f : line(UiFont::Caption) + u(2.0f), h = who + words.high();
        const float y = stack(DevUI::Dock::Bottom, h, 14.0f);
        float most = who > 0.0f ? width(UiFont::Caption, t.who) : 0.0f;
        for (const auto& l : words.lines) if (!l.empty()) most = std::max(most, l.back().x + width(UiFont::TextStrong, l.back().text));
        shade({ cx - 0.5f * most, y, most, h });
        if (who > 0.0f) middle(UiFont::Caption, cx, y, t.who, t.colour, kOnStreet);
        float ly = y + who;
        // Each line stands in the middle by its whole width, also while it is still being said.
        const Flow now = out(words);
        for (size_t i = 0; i < words.lines.size(); ++i, ly += words.pitch) {
            if (words.lines[i].empty() || now.lines[i].back().text.empty()) continue;
            const float lw = words.lines[i].back().x + width(UiFont::TextStrong, words.lines[i].back().text);
            text(UiFont::TextStrong, cx - 0.5f * lw, ly + 0.5f * (words.pitch - line(UiFont::TextStrong)), now.lines[i][0].text, kInk, kOnStreet);
        }
        return -1;
    }
    const float x = cx - 0.5f * w, face = line(UiFont::TextStrong) * 2.1f, tx = x + pad + face + u(13.0f), room = x + w - pad - tx;
    const Flow words = flow(UiFont::Text, t.line, room, 14);
    std::vector<Flow> rows;
    float answersH = 0.0f;
    const float keyRoom = u(38.0f);
    for (const std::wstring& a : t.answers) { rows.push_back(flow(UiFont::Text, a, w - 2.0f * pad - keyRoom, 6)); answersH += rows.back().high() + 2.0f * gap; }
    const float heat = t.temper >= 0.0f ? line(UiFont::Caption) + gap : 0.0f, footH = t.foot.empty() ? 0.0f : capHeight() + gap;
    const float said = std::max(line(UiFont::TextStrong) + u(2.0f) + words.high(), face);
    const float h = pad + heat + said + (rows.empty() ? 0.0f : gap + answersH) + footH + (rows.empty() ? pad : 0.6f * pad);
    const float y0 = stack(DevUI::Dock::Bottom, h, 14.0f);
    glass({ x, y0, w, h }, UiColor(kPlate.r, kPlate.g, kPlate.b, 0.74f));
    float y = y0 + pad;
    if (t.temper >= 0.0f) {
        const float label = width(UiFont::Caption, t.temperName) + u(12.0f), bx = x + pad + label, bw = w - 2.0f * pad - label, by = y + 0.5f * line(UiFont::Caption);
        text(UiFont::Caption, x + pad, y, t.temperName, kSoft);
        meter({ bx, by - u(2.0f), bw, u(4.0f) }, t.temper, t.temper > 0.75f ? kBad : t.temper > t.temperOf ? kLamp : kGood);
        fill({ bx + t.temperOf * bw, by - u(5.0f), std::max(u(2.0f), 1.0f), u(10.0f) }, kInk);
        y += heat;
    }
    // No portraits: a round in their own colour with their letters in it.
    std::wstring two;
    for (size_t i = 0; i < t.who.size(); ++i) if ((!i || t.who[i - 1] == L' ') && ((t.who[i] >= L'A' && t.who[i] <= L'Z') || (t.who[i] >= 0x0410 && t.who[i] <= 0x042F))) two += t.who[i];
    if (two.size() > 2) two = std::wstring() + two.front() + two.back();
    const Box round{ x + pad, y, face, face };
    fill(round, UiColor(t.colour.r * 0.30f, t.colour.g * 0.30f, t.colour.b * 0.30f, 0.95f), 0.5f * face);
    outline(round, faded(t.colour, 0.8f), 0.5f * face, std::max(u(1.5f), 1.0f));
    if (two.empty()) markIn(uimark::Person, round, t.colour); else inBox(UiFont::TextStrong, round, two, t.colour);
    text(UiFont::TextStrong, tx, y, t.who, t.colour);
    draw(out(words), tx, y + line(UiFont::TextStrong) + u(2.0f), kInk);
    y += said;
    int chosen = -1;
    if (!rows.empty()) y += gap;
    for (size_t i = 0; i < rows.size(); ++i) {
        const Box b{ x + 0.5f * pad, y, w - pad, rows[i].high() + 2.0f * gap - u(3.0f) };
        const bool over = b.has(in.mouseX, in.mouseY);
        if (over) { lampRow(b, 1.0f); if (in.mouseClicked) chosen = (int)i; } else fill(b, kSheet, u(kRoundSmall));
        cap(x + pad, y + 0.5f * (b.h - capHeight()), i < t.keys.size() ? t.keys[i] : std::to_wstring(i + 1), over ? Cap::Lit : Cap::Menu);
        draw(rows[i], x + pad + keyRoom, y + 0.5f * (b.h - rows[i].high()), over ? kInk : kSoft);
        y += rows[i].high() + 2.0f * gap;
    }
    if (footH > 0.0f) prompt(x + w - pad - prompt(0, 0, t.foot, kSoft, true), y + gap, t.foot, kSoft, false, Cap::Menu, 0.0f);
    return chosen;
}

} // namespace look
} // namespace pm
