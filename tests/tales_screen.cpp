// =============================================================================
//  tales_screen.cpp - the screens of the side stories, laid out without a window.
//
//  Every line anybody says, every question, quarrel, panel, small work, card, paper,
//  message and page of the book, at twelve windows and sizes of letters: nothing off the
//  screen, no text on another, nothing cut short, nothing in the corners the play overlay
//  uses. Then keys and mouse, and the models of the things. `-pictures <dir>` also paints
//  screens as BMP. Parts by name, one or several: said book hands things.
//
//  Built like tales_play.cpp, and with
//      src\game\TalesScreen.cpp TalesNotebook.cpp TalesPapers.cpp TalesProps.cpp TalesThings.cpp StoryPen.cpp JobBoard*.cpp
//      src\render\DevUI.cpp src\render\ShaderUtil.cpp src\gpu\Gfx.cpp src\gpu\Vk.cpp user32.lib gdi32.lib
// =============================================================================
#include "../src/core/Lang.h"
#include "../src/game/TalesFeed.h"
#include "../src/game/TalesProps.h"
#include "../src/game/TalesScreen.h"
#include "tales_bot.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <set>
#include <sstream>
using namespace pm;

static int g_failed = 0;
static void check(bool ok, const char* what, double got) {
    std::printf("  %s  %-66s %.3f\n", ok ? "ok  " : "FAIL", what, got);
    g_failed += !ok;
}
static TalesCity g_town;
static Tales g_tales;
static std::vector<JobMark> g_marks;
static std::string g_pictures;
static std::string narrow(const std::wstring& w) { std::string s; for (wchar_t k : w) s += (char)k; return s; }
static const std::vector<Tale>& all() { return TaleScript::get().tales; }

// ---- a look at it, by GDI ----
static void picture(const std::string& name, int w, int h, float cw, float ch) {
    if (g_pictures.empty()) return;
    BITMAPINFO bi = {};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = w; bi.bmiHeader.biHeight = -h; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32;
    void* bits = nullptr;
    HDC dc = CreateCompatibleDC(nullptr);
    HBITMAP bmp = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    HGDIOBJ was = SelectObject(dc, bmp);
    uint32_t* px = (uint32_t*)bits;
    for (int i = 0; i < w * h; ++i) px[i] = 0x5A6470;                  // some street behind it
    HFONT font = CreateFontW(-(int)(ch * 0.82f), (int)cw, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, FIXED_PITCH | FF_MODERN, L"Consolas");
    SelectObject(dc, font);
    SetBkMode(dc, TRANSPARENT);
    auto ref = [](const UiColor& c) { return RGB((int)(255 * saturate(c.r)), (int)(255 * saturate(c.g)), (int)(255 * saturate(c.b))); };
    auto fill = [&](float x0, float y0, float x1, float y1, const UiColor& c) {
        for (int y = std::max(0, (int)std::lround(y0)); y < std::min(h, (int)std::lround(y1)); ++y)
            for (int x = std::max(0, (int)std::lround(x0)); x < std::min(w, (int)std::lround(x1)); ++x) {
                uint32_t& q = px[y * w + x];
                const float a = saturate(c.a);
                auto mix = [&](int shift, float v) { return (uint32_t)((float)(q >> shift & 255) * (1 - a) + 255.0f * saturate(v) * a) << shift; };
                q = mix(16, c.r) | mix(8, c.g) | mix(0, c.b);
            }
    };
    for (const JobMark& m : g_marks) {
        GdiFlush();
        if (m.what == JobMark::Fill) fill(m.x0, m.y0, m.x1, m.y1, m.color);
        else if (m.what == JobMark::Edge) {
            fill(m.x0, m.y0, m.x1, m.y0 + m.thick, m.color); fill(m.x0, m.y1 - m.thick, m.x1, m.y1, m.color);
            fill(m.x0, m.y0, m.x0 + m.thick, m.y1, m.color); fill(m.x1 - m.thick, m.y0, m.x1, m.y1, m.color);
        } else if (m.what == JobMark::Line) {
            HPEN pen = CreatePen(PS_SOLID, std::max(1, (int)m.thick), ref(m.color));
            HGDIOBJ old = SelectObject(dc, pen);
            MoveToEx(dc, (int)m.x0, (int)m.y0, nullptr);
            LineTo(dc, (int)m.x1, (int)m.y1);
            SelectObject(dc, old);
            DeleteObject(pen);
        } else {
            SetTextColor(dc, ref(m.color));
            for (size_t i = 0; i < m.s.size(); ++i) TextOutW(dc, (int)(m.x0 + cw * (float)i), (int)m.y0, &m.s[i], 1);
        }
    }
    GdiFlush();
    BITMAPFILEHEADER fh = {};
    fh.bfType = 0x4D42; fh.bfOffBits = sizeof fh + sizeof bi.bmiHeader; fh.bfSize = fh.bfOffBits + (DWORD)(w * h * 4);
    FILE* f = nullptr;
    if (fopen_s(&f, (g_pictures + "/" + name + ".bmp").c_str(), "wb") == 0 && f) {
        fwrite(&fh, sizeof fh, 1, f); fwrite(&bi.bmiHeader, sizeof bi.bmiHeader, 1, f); fwrite(bits, 4, (size_t)(w * h), f);
        fclose(f);
    }
    SelectObject(dc, was);
    DeleteObject(font); DeleteObject(bmp); DeleteDC(dc);
}

// ---- what a screen must not do ----
struct Faults { int off = 0, over = 0, corner = 0, odd = 0, cut = 0, missing = 0, screens = 0; };
static void inspect(Faults& f, const std::string& name, float w, float h, bool playing) {
    ++f.screens;
    std::vector<const JobMark*> texts;
    for (const JobMark& m : g_marks) {
        const float x0 = std::min(m.x0, m.x1), x1 = std::max(m.x0, m.x1), y0 = std::min(m.y0, m.y1), y1 = std::max(m.y0, m.y1);
        const bool nan = !std::isfinite(x0 + x1 + y0 + y1);
        if ((nan || x0 < -0.6f || y0 < -0.6f || x1 > w + 0.6f || y1 > h + 0.6f) && !(m.what == JobMark::Fill && m.color.a < 0.5f))
            if (f.off++ < 6) std::printf("      off: %s %.0f,%.0f..%.0f,%.0f '%s'\n", name.c_str(), x0, y0, x1, y1, narrow(m.s).c_str());
        if (m.what == JobMark::Text) {
            texts.push_back(&m);
            for (wchar_t c : m.s) if ((c < 32 || c > 126) && c != L'\u00B7' && c != L'\u2190' && c != L'\u2192') if (f.odd++ < 6) std::printf("      letter %04x in '%s' %s\n", (unsigned)c, narrow(m.s).c_str(), name.c_str());
            if (m.s.size() > 2 && m.s.compare(m.s.size() - 2, 2, L"..") == 0 && m.s[m.s.size() - 3] != L'.')
                if (f.cut++ < 10) std::printf("      cut short: %s '%s'\n", name.c_str(), narrow(m.s).c_str());
        }
        // In play: the small map at the lower left, the speed at the lower right.
        if (playing && ((x0 < 230.0f && y1 > h - 260.0f) || (x1 > w - 260.0f && y1 > h - 130.0f)))
            if (f.corner++ < 6) std::printf("      corner: %s %.0f,%.0f..%.0f,%.0f '%s'\n", name.c_str(), x0, y0, x1, y1, narrow(m.s).c_str());
    }
    for (size_t i = 0; i < texts.size(); ++i)
        for (size_t k = 0; k < i; ++k) {
            const JobMark &a = *texts[i], &b = *texts[k];
            if (a.x0 < b.x1 - 0.5f && b.x0 < a.x1 - 0.5f && a.y0 < b.y1 - 1.0f && b.y0 < a.y1 - 1.0f)
                if (f.over++ < 10) std::printf("      over: %s '%s' on '%s'\n", name.c_str(), narrow(a.s).c_str(), narrow(b.s).c_str());
        }
}
static void verdict(const Faults& f, int least) {
    check(f.off == 0, "marks off the screen", f.off);
    check(f.over == 0, "texts on top of one another", f.over);
    check(f.corner == 0, "marks in the corners of the map and the speed", f.corner);
    check(f.odd == 0, "letters the font does not have", f.odd);
    check(f.cut == 0 && f.missing == 0, "texts cut short", f.cut + f.missing);
    check(f.screens > least, "screens looked at", f.screens);
}
// Every word of it is on the screen, in order, however the lines are broken.
static bool whole(const std::string& what) {
    std::string all, want;
    for (const JobMark& m : g_marks) if (m.what == JobMark::Text) for (wchar_t c : m.s) if (c != L' ') all += (char)c;
    for (char c : what) if (c != ' ' && c != '\n') want += c;
    return all.find(want) != std::string::npos;
}
static bool shown(const char* what) {
    for (const JobMark& m : g_marks) if (m.what == JobMark::Text && narrow(m.s).find(what) != std::string::npos) return true;
    return false;
}

// 0.85, 1, 1.25 and 1.5 of the letters, but never fewer than 92 by 27 of them on a page.
struct Size { int w, h; float cw, ch; };
static const Size kSizes[] = { { 1280, 720, 8, 17 }, { 1280, 720, 11, 22 }, { 1280, 720, 13.9f, 26.7f }, { 1600, 900, 9, 18 }, { 1600, 900, 14, 27 }, { 1920, 1080, 9, 18 }, { 1920, 1080, 14, 27 },
                               { 2560, 1440, 11, 22 }, { 2560, 1440, 18, 36 }, { 3440, 1440, 9, 18 }, { 3440, 1440, 14, 27 }, { 3440, 1440, 21, 41 } };
static std::string tag(const Size& z) { return "_" + std::to_string(z.w) + "x" + std::to_string((int)z.cw); }
static bool looked(const Size& z) { return z.w == 1280 || (z.w == 3440 && z.cw == 14); }

// ====================================== in play ======================================
static void said() {
    std::printf("[what is said and what is to be done]\n");
    Faults f;
    int pictures = 0;
    for (const Size& z : kSizes) {
        DevUI ui;
        ui.initHeadless(z.cw, z.ch);
        const float top = 18.0f * ui.scale() + 2.6f * z.ch;
        TaleScreen sc;
        sc.trace = &g_marks;
        auto put = [&](const TaleState& m, const std::string& name, const std::string& must, bool picture_) {
            g_marks.clear();
            ui.begin(z.w, z.h, DevUIInput());
            sc.draw(ui, m, StoryScreenInput(), (float)z.w, (float)z.h, top);
            inspect(f, name + tag(z), (float)z.w, (float)z.h, true);
            if (!whole(must) && f.missing++ < 8) std::printf("      not whole: %s '%s'\n", (name + tag(z)).c_str(), must.c_str());
            if (picture_ && pictures < 60) { picture(name + tag(z), z.w, z.h, z.cw, z.ch); ++pictures; }
        };
        int n = 0;
        for (const Tale& t : all()) {
            auto speaks = [&](TaleState& m, const TaleLine& l) { const TalePerson& p = t.people[(size_t)l.who]; m.who = l.who; m.colour = p.colour; m.s.speaker = p.name; m.s.line = l.text; m.s.shown = (int)l.text.size(); };
            const TaleMission* at = nullptr;
            auto line = [&](const TaleLine& l, bool over) {
                TaleState m;
                m.tale = 0;
                m.s.phase = over ? StoryPhase::Doing : StoryPhase::Saying;
                m.s.title = at ? at->title : "";
                m.s.over = over;
                speaks(m, l);
                if (over && at) {                 // with the fullest panel there is
                    m.s.objective = at->steps[0].goal; m.s.detail = g_tales.world.place(at->place).name;
                    m.s.timeLeft = 75; m.s.timeFull = 90; m.s.bar = 0.6f; m.s.barOf = "Noticed"; m.s.steps = 7; m.s.step = 3; m.s.prompt = "let the time pass";
                }
                put(m, "line" + std::to_string(n), l.text, looked(z) && n % 211 == 5);
                ++n;
            };
            auto ask = [&](const TaleLine& l, const std::vector<TaleOption>& options, const std::string& name, float temper, bool picture_) {
                TaleState m;
                m.s.phase = StoryPhase::Asking;
                m.s.title = at->title;
                m.temper = temper;
                speaks(m, l);
                for (const TaleOption& o : options) m.s.options.push_back(o.label);
                put(m, name, l.text, picture_);
                for (const TaleOption& o : options) if (!whole(o.label) && f.missing++ < 8) std::printf("      not whole: %s '%s'\n", name.c_str(), o.label.c_str());
            };
            for (const TaleMission& m : t.missions) {
                at = &m;
                int i = 0;
                for (const TaleStep& s : m.steps) {
                    ++i;
                    const std::string name = t.key + "_" + m.key + std::to_string(i);
                    for (const TaleLine& l : s.lines) line(l, false);
                    for (const TaleLine& l : s.onWay) line(l, true);
                    for (const TaleStop& q : s.stops) for (const TaleLine& l : q.lines) line(l, false);
                    for (const TaleOption& o : s.options) for (const TaleLine& l : o.reply) line(l, false);
                    for (const TaleRound& r : s.rounds) { ask({ r.who, r.text, "" }, r.options, "quarrel_" + name, 0.2f + 0.15f * (float)(i % 6), looked(z) && n % 7 == 1); for (const TaleOption& o : r.options) for (const TaleLine& l : o.reply) line(l, false); }
                    if (!s.options.empty()) ask(s.lines.empty() ? TaleLine() : s.lines.back(), s.options, "ask_" + name, -1.0f, looked(z) && n % 5 == 1);
                    // The panel while it is done, and when it has gone wrong.
                    TaleState p;
                    p.s.phase = StoryPhase::Doing;
                    p.s.title = m.title; p.s.objective = s.goal; p.s.steps = (int)m.steps.size(); p.s.step = i - 1;
                    p.s.detail = g_tales.world.place(s.place).name;
                    p.s.timeLeft = s.slack > 0.0f ? 8.0f : -1.0f; p.s.timeFull = 90;
                    p.s.bar = i % 2 ? 0.3f : -1.0f; p.s.barOf = "Whole"; p.s.hold = i % 3 ? 0.0f : 0.5f;
                    if (s.who > 0) p.s.prompt = "talk to " + t.people[(size_t)s.who].name;
                    if (s.act == TaleAct::Call) p.ringing = t.people[(size_t)std::max(s.who, 1)].name;
                    if (s.act == TaleAct::Hand) {
                        TaleHands hand;
                        hand.begin(s.hand, std::max(s.times, 3), s.code.empty() ? "123" : s.code, 12.0f, 7);
                        for (int k = 0; k < 30; ++k) hand.update(0.05f, k % 9 == 8 ? k % 3 : -1, false);
                        p.hand = hand.view();
                        p.hand.on = true;
                    }
                    put(p, "panel_" + name, s.goal, looked(z) && (s.act == TaleAct::Hand || n % 13 == 3));
                    for (const TaleStop& q : s.stops) {
                        p.s.detail = s.blind ? q.hint + " - " + g_tales.world.place(q.place).name : g_tales.world.place(q.place).name + "   7 to go";
                        p.s.prompt = q.prompt;
                        put(p, "stop_" + name, p.s.detail, looked(z) && s.blind && n % 5 == 1);
                    }
                    p.s.phase = StoryPhase::Failed;
                    p.s.detail = s.goal; p.s.prompt = "try again"; p.s.bar = -1; p.s.hold = 0; p.hand = TaleHandView(); p.ringing.clear();
                    for (const char* why : { "The ones on the line lost patience", "They noticed you listening", "You left before it was over" }) { p.whyText = p.s.objective = why; put(p, "failed_" + name, s.goal, false); }
                }
            }
            at = nullptr;
            for (const TaleTrace& r : t.traces) for (const TaleLine& l : r.says) line(l, true);
        }
    }
    verdict(f, 40000);
}

// ==================================== cards, papers ====================================
// Somebody's book: so many missions of every tale, one answer or the other to all of them.
static std::string bookAt(int upTo, int variant) {
    std::string t = "person-tales 1\nearned 1234\n";
    for (const Tale& a : all())
        for (int i = 0; i < std::min(upTo, (int)a.missions.size()); ++i) {
            t += "done " + a.key + "." + a.missions[(size_t)i].key + "\n";
            for (const TaleStep& s : a.missions[(size_t)i].steps) {
                std::vector<std::string> right;
                for (const TaleOption& o : s.options) if (!o.flag.empty()) right.push_back(o.flag);
                if (!right.empty()) t += "flag " + a.key + "." + right[(size_t)variant % right.size()] + "\n";
            }
        }
    return t + "end\n";
}
static void book() {
    std::printf("[papers, cards, messages and the book]\n");
    Faults f;
    std::string e;
    int up = 0;
    for (const Size& z : kSizes) {
        DevUI ui;
        ui.initHeadless(z.cw, z.ch);
        const float w = (float)z.w, h = (float)z.h, top = 18.0f * ui.scale() + 2.6f * z.ch;
        const bool look_ = (z.w == 1280 && z.cw != 11) || (z.w == 3440 && z.cw == 14);
        TaleScreen sc;
        sc.trace = &g_marks;
        int n = 0;
        for (const Tale& t : all()) for (const TalePaper& q : t.papers) {
            sc.showPaper(&q);
            g_marks.clear();
            ui.begin(z.w, z.h, DevUIInput());
            sc.frame(ui, g_tales, StoryScreenInput(), w, h, 0.02f);
            const std::string name = "paper_" + t.key + "_" + q.key + tag(z);
            inspect(f, name, w, h, false);
            if ((!whole(q.text) || !whole(q.foot) || (q.kind != TalePaperKind::News && q.kind != TalePaperKind::Poster && !whole(q.title))) && f.missing++ < 12) std::printf("      not whole: %s\n", name.c_str());
            if (look_ && ++n % 3 == 0) picture(name, z.w, z.h, z.cw, z.ch);
        }
        // Everything that can come up over the play, by itself: a card, then a message.
        for (const Tale& t : all()) {
            Tales quiet;
            auto over = [&](TaleScreen& one, const std::string& name, const std::string& a, const std::string& b, bool picture_) {
                for (int k = 0; k < 4; ++k) { g_marks.clear(); ui.begin(z.w, z.h, DevUIInput()); one.play(ui, quiet, StoryScreenInput(), w, h, top, 0.4f); }
                inspect(f, name + tag(z), w, h, true);
                if ((!whole(a) || !whole(b)) && f.missing++ < 12) std::printf("      not whole: %s\n", (name + tag(z)).c_str());
                if (picture_) picture(name + tag(z), z.w, z.h, z.cw, z.ch);
                ++up;
            };
            for (const TaleEnding& d : t.endings) { TaleScreen one; one.trace = &g_marks; one.showCard({ d.title, d.text, true }); over(one, "card_" + t.key, "", d.text, look_ && &d == &t.endings[0] && t.key < "d"); }
            { TaleScreen one; one.trace = &g_marks; one.showCard({ t.title, t.blurb, false }); over(one, "begun_" + t.key, "", t.blurb, look_ && t.key == "roof"); }
            for (const TaleMessage& g : t.messages) { TaleScreen one; one.trace = &g_marks; one.showMessage(t, g); over(one, "mail_" + t.key, g.text, "", look_ && t.key == "cab" && &g == &t.messages[0]); }
        }
        sc = TaleScreen();
        sc.trace = &g_marks;
        // The book of somebody who has just begun, is half way, has finished, both ways.
        struct Stage { int upTo, variant; };
        for (const Stage& a : { Stage{ 0, 0 }, Stage{ 1, 1 }, Stage{ 4, 0 }, Stage{ 99, 0 }, Stage{ 99, 1 }, Stage{ 99, 2 } }) {
            if (!g_tales.load(bookAt(a.upTo, a.variant), e)) { ++f.missing; continue; }
            TaleFeed quiet;
            quiet.dt = 1.0f;
            g_tales.update(quiet);                // the letters of all that has been done
            sc.open(g_tales);
            for (int page = 0; page < (int)TaleScreen::Page::Count; ++page)
                for (int k = 0; k < 26; ++k) {
                    StoryScreenInput in;
                    in.nextPage = page && !k;
                    in.ui.navDown = k > 0 && k % 3; in.ui.navRight = k > 0 && k % 3 == 0;
                    g_marks.clear();
                    ui.begin(z.w, z.h, in.ui);
                    sc.frame(ui, g_tales, in, w, h, 0.1f);
                    const std::string name = "book" + std::to_string(a.upTo) + "_" + std::to_string(a.variant) + "_" + std::to_string(page) + "_" + std::to_string(k) + tag(z);
                    // A list may shorten a name; the page beside it has it in full.
                    Faults g;
                    inspect(g, name, w, h, false);
                    f.off += g.off; f.over += g.over; f.odd += g.odd; ++f.screens;
                    if (look_ && k == 4 && (a.upTo == 4 || (a.upTo == 99 && !a.variant))) picture(name, z.w, z.h, z.cw, z.ch);
                }
        }
    }
    check(up > 500, "cards and messages over the play", up);
    verdict(f, 9000);
}

// ==================================== by hand ====================================
static void hands() {
    std::printf("[keys and mouse]\n");
    std::string e;
    DevUI ui;
    ui.initHeadless();
    TaleScreen sc;
    sc.trace = &g_marks;
    const float w = 1280, h = 720;
    auto step = [&](const StoryScreenInput& in) { g_marks.clear(); ui.begin(1280, 720, in.ui); sc.frame(ui, g_tales, in, w, h, 0.1f); };
    auto at = [&](const std::string& what, StoryScreenInput& in) {
        for (const JobMark& m : g_marks) if (m.what == JobMark::Text && narrow(m.s).rfind(what, 0) == 0) { in.ui.mouseX = 0.5f * (m.x0 + m.x1); in.ui.mouseY = 0.5f * (m.y0 + m.y1); return true; }
        return false;
    };
    auto key = [&](bool DevUIInput::*k) { StoryScreenInput in; in.ui.*k = true; step(in); step(StoryScreenInput()); };
    const StoryScreenInput none;
    g_tales.load(bookAt(3, 0), e);
    TaleFeed quiet;
    quiet.dt = 1.0f;
    g_tales.update(quiet);
    step(none);
    check(g_marks.empty() && !sc.isOpen(), "closed, it draws nothing", 1);
    sc.open(g_tales);
    step(none);
    const int was = g_tales.tracked();
    key(&DevUIInput::navDown);
    key(&DevUIInput::navActivate);
    check(g_tales.tracked() != was && g_tales.tracked() >= 0, "arrows and Enter go after another tale", g_tales.tracked());
    StoryScreenInput in;
    bool found = at("PAPERS", in);
    in.ui.mouseClicked = true;
    step(in);
    step(none);
    check(found && sc.page() == TaleScreen::Page::Papers, "the mouse turns the page", (double)(int)sc.page());
    key(&DevUIInput::navActivate);
    const bool up = shown("put it away");
    step(none); step(none); step(none);
    key(&DevUIInput::navActivate);
    check(up && shown("PAPERS"), "Enter holds a paper up and puts it away", up);
    in = StoryScreenInput();
    in.back = true;
    step(in);
    check(!sc.isOpen(), "Esc closes it", 1);

    TaleState m;                                  // an answer by the mouse
    m.s.phase = StoryPhase::Asking;
    m.who = 1; m.s.speaker = "Ines Falk"; m.s.line = "Is it him, or is it only the plumbing?"; m.s.shown = 99;
    m.s.options = { "One.", "Two.", "Three." };
    auto draw = [&](const StoryScreenInput& i) { g_marks.clear(); ui.begin(1280, 720, i.ui); return sc.draw(ui, m, i, w, h, 60.0f); };
    draw(none);
    in = StoryScreenInput();
    found = at("Two.", in);
    const int over = draw(in);
    in.ui.mouseClicked = true;
    const int click = draw(in);
    check(found && over == -1 && click == 1, "a click answers, being over it does not", click);

    TaleFeed feed;                                // what the games and the ferry tell the tales
    GameRecords r;
    r.value[GameRecords::ChessWon1] = 2; r.value[GameRecords::ChessLost] = 1; r.value[GameRecords::DartsLost] = 3; r.value[GameRecords::HoopMade] = 9;
    taleGames(feed, r);
    check(feed.won[(int)TaleGame::Chess] == 2 && feed.played[(int)TaleGame::Chess] == 3 && feed.won[(int)TaleGame::Darts] == 0 && feed.played[(int)TaleGame::Darts] == 3 && feed.won[(int)TaleGame::Hoops] == 9, "what was played reaches the tales", 1);
    const auto t0 = std::chrono::steady_clock::now();
    for (int i = 0; i < 2000; ++i) draw(none);
    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() / 2000.0;
    check(ms < 0.1, "a question on the screen, ms", ms);
}

// ==================================== things ====================================
// The models one by one, seen from a little above in front, by a small z-buffer.
static void look(const TaleProps& props) {
    const int w = 1280, h = 720, across = 7, down = 5;
    std::vector<float> depth((size_t)(w * h), 1e9f);
    std::vector<Vec3> shade((size_t)(w * h), Vec3(.36f, .39f, .44f));
    for (size_t k = 0; k < props.models.size(); ++k) {
        const NyPart& p = props.models[k].part;
        Vec3 lo, hi;
        p.bounds(lo, hi);
        const Vec3 mid = (lo + hi) * 0.5f;
        const float cx = (float)w / across * ((float)(k % across) + 0.5f), cy = (float)h / down * ((float)(k / across) + 0.5f), size = 130.0f / std::max(length(hi - lo), 0.01f);
        auto view = [&](const Vec3& v) {
            const Vec3 q = v - mid;
            const float x = 0.88f * q.x - 0.47f * q.z, z = 0.47f * q.x + 0.88f * q.z;         // turned, then tipped
            return Vec3(cx + size * x, cy - size * (0.91f * q.y - 0.42f * z), -(0.42f * q.y + 0.91f * z));
        };
        auto draw = [&](const SimpleMeshData& m, bool glows) {
            for (size_t i = 0; i + 2 < m.idx.size(); i += 3) {
                const SimpleVertex& v = m.verts[m.idx[i]];
                const Vec3 a = view(v.pos), b = view(m.verts[m.idx[i + 1]].pos), c = view(m.verts[m.idx[i + 2]].pos);
                const float area = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
                if (std::fabs(area) < 1e-6f) continue;
                const float light = glows ? 1.0f : 0.55f + 0.75f * std::max(dot(v.nrm, normalize(Vec3(-.3f, .8f, .6f))), 0.0f);
                for (int y = std::max((int)std::min({ a.y, b.y, c.y }), 0); y <= std::min((int)std::max({ a.y, b.y, c.y }), h - 1); ++y)
                    for (int x = std::max((int)std::min({ a.x, b.x, c.x }), 0); x <= std::min((int)std::max({ a.x, b.x, c.x }), w - 1); ++x) {
                        const float px = (float)x + 0.5f, py = (float)y + 0.5f;
                        const float u = ((c.x - b.x) * (py - b.y) - (c.y - b.y) * (px - b.x)) / area, t = ((a.x - c.x) * (py - c.y) - (a.y - c.y) * (px - c.x)) / area, s = 1.0f - u - t;
                        if (u < 0.0f || t < 0.0f || s < 0.0f) continue;
                        const float z = u * a.z + t * b.z + s * c.z;
                        if (z >= depth[(size_t)(y * w + x)]) continue;
                        depth[(size_t)(y * w + x)] = z;
                        const Vec3 col = v.col * light;
                        shade[(size_t)(y * w + x)] = Vec3(std::sqrt(saturate(col.x)), std::sqrt(saturate(col.y)), std::sqrt(saturate(col.z)));
                    }
            }
        };
        for (const SimpleMeshData& m : p.skin) draw(m, false);
        draw(p.glow, true);
    }
    g_marks.clear();
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w;) {
            const Vec3 c = shade[(size_t)(y * w + x)];
            int e = x;
            while (e < w && lengthSq(shade[(size_t)(y * w + e)] - c) < 1e-9f) ++e;
            JobMark m;
            m.what = JobMark::Fill; m.x0 = (float)x; m.x1 = (float)e; m.y0 = (float)y; m.y1 = (float)(y + 1); m.color = UiColor(c.x, c.y, c.z);
            g_marks.push_back(m);
            x = e;
        }
    picture("props", w, h, 8, 17);
}
static void things() {
    std::printf("[things and people]\n");
    TaleProps props;
    int bad = 0;
    size_t most = 0;
    for (size_t i = 1; i < props.models.size(); ++i) {
        const NyPart& p = props.models[i].part;
        Vec3 lo, hi;
        p.bounds(lo, hi);
        most = std::max(most, p.tris());
        const bool wrong = p.empty() || lo.y < -0.02f || hi.y > 2.45f || hi.x - lo.x > 1.9f || hi.z - lo.z > 1.9f || !std::isfinite(lo.x + hi.x);
        if (wrong && bad++ < 5) std::printf("      thing %d: %.2f %.2f %.2f .. %.2f %.2f %.2f\n", (int)i, lo.x, lo.y, lo.z, hi.x, hi.y, hi.z);
    }
    check(!bad, "models that are empty, sunk or too large", bad);
    check(most < 6000, "triangles of the largest", (double)most);
    TaleState s;
    for (int i = 1; i < kTaleThings; ++i) { TaleProp p; p.thing = (TaleThing)i; p.pos = Vec3((float)i, 0, 0); s.props.push_back(p); }
    std::set<std::string> dressed;
    int plain = 0, people = 0;
    for (const Tale& t : all()) for (size_t k = 1; k < t.people.size(); ++k) { TaleProp p; p.who = (int)k; p.look = t.people[k].look; p.act = t.people[k].act; p.pos = Vec3((float)people, 0, 5); s.props.push_back(p); people += p.act != "window"; }        // whoever sits at a window is not drawn
    props.show(s, 0.02f);
    props.update(12.5, 9.0f, Vec3());
    int placed = 0, none = 0;
    for (size_t i = 1; i < props.models.size(); ++i) { placed += (int)props.models[i].at.size(); none += props.models[i].at.empty(); }
    for (const EventPerson& p : props.people()) { if (p.member) dressed.insert(p.member); else ++plain; }
    check(none == 0 && placed == kTaleThings - 1 && (int)props.people().size() == people, "every thing has a model, people are people", placed);
    // The cast is in one file, and making it takes the whole of the tailoring: its names are read instead.
    std::stringstream cast;
    cast << std::ifstream("src/game/TownsfolkCast.cpp").rdbuf();
    int unknown = 0;
    for (const std::string& d : dressed) if (cast.str().find("(\"" + d + "\"") == std::string::npos) { ++unknown; std::printf("      nobody is called '%s'\n", d.c_str()); }
    check(plain == 0 && unknown == 0, "people nobody has dressed", plain + unknown);
    // Somebody who goes along walks, somebody who runs, runs, and then stands again.
    TaleState one;
    TaleProp w;
    w.who = 1; w.look = 38; w.act = "call";
    one.props.push_back(w);
    auto after = [&](float speed) { for (int i = 0; i < 60; ++i) { one.props[0].pos.z += speed * 0.05f; props.show(one, 0.05f); } return props.people()[0].pose; };
    const EventPose stand = after(0.0f), walk = after(1.4f), run = after(5.0f), again = after(0.0f);
    check(stand == EventPose::Folk && walk == EventPose::Walk && run == EventPose::Run && again == EventPose::Folk && props.people()[0].act == FolkAct::Call, "legs go with the ground", props.people()[0].travel);
    props.show(TaleState(), 0.02f);
    props.update(13.0, 9.0f, Vec3());
    placed = 0;
    for (const NyModel& m : props.models) placed += (int)m.at.size();
    check(placed == 0 && props.people().empty(), "and nothing is left behind", placed);
    const auto t0 = std::chrono::steady_clock::now();
    for (int i = 0; i < 2000; ++i) { props.show(s, 0.02f); props.update(0.1 * i, 9.0f, Vec3()); }
    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() / 2000.0;
    check(ms < 0.1, "all of them at once, ms", ms);
    if (!g_pictures.empty()) look(props);
}

int main(int argc, char** argv) {
    pm::language() = pm::Lang::English;             // the texts are looked for as they are written
    const auto t0 = std::chrono::steady_clock::now();
    std::set<std::string> want;
    for (int i = 1; i < argc; ++i) { if (!std::strcmp(argv[i], "-pictures") && i + 1 < argc) g_pictures = argv[++i]; else want.insert(argv[i]); }
    auto part = [&](const char* what) { return want.empty() || want.count(what) > 0; };
    g_town.build();
    g_tales.build(g_town.story, g_town.city, g_town.parts);
    if (part("said")) said();
    if (part("book")) book();
    if (part("hands")) hands();
    if (part("things")) things();
    std::printf("%s, %d failed, %.1f s\n", g_failed ? "FAILED" : "passed", g_failed, std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count());
    return g_failed != 0;
}
