// =============================================================================
//  story_screen.cpp - the screens of the story, laid out without a window.
//
//  Every line anybody says, every question, every step's panel, every chapter card,
//  every paper and every page of the notebook, at five windows and up to four sizes
//  of letters: nothing off the screen, no text on another, nothing cut short, nothing
//  in the corners the play overlay uses. Then keys and mouse. `-pictures <dir>` also
//  paints screens as BMP.
//
//  Build (build_ny\t.bat, all on one line, with /I%VULKAN_SDK%\Include):
//    t.bat story_screen.cpp and the files of story_play.cpp, and
//      src\game\StoryPen.cpp src\game\StoryScreen.cpp src\game\StoryNotebook.cpp src\game\StoryPapers.cpp src\game\StoryProps.cpp
//      src\game\JobBoard*.cpp src\render\DevUI.cpp src\render\ShaderUtil.cpp src\gpu\Gfx.cpp src\gpu\Vk.cpp
//      user32.lib gdi32.lib
// =============================================================================
#include "../src/core/Lang.h"
#include "../src/game/CityFleet.h"
#include "../src/game/CityMap.h"
#include "../src/game/StoryProps.h"
#include "../src/game/StoryScreen.h"
#include "../src/world/NyParts.h"
#include "../src/world/Roads.h"
#include "../src/world/Sidewalks.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <set>
using namespace pm;

static int g_failed = 0;
static void check(bool ok, const char* what, double got) {
    std::printf("  %s  %-66s %.3f\n", ok ? "ok  " : "FAIL", what, got);
    g_failed += !ok;
}
static RoadNet g_net;
static NewYork g_city;
static NyDetail g_parts;
static CityMap g_map;
static CityFleet g_fleet;
static JobWorld g_world;
static WalkNet g_walk;
static Story g_story;
static std::vector<JobMark> g_marks;
static std::string g_pictures;
static std::string narrow(const std::wstring& w) { std::string s; for (wchar_t c : w) s += (char)c; return s; }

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
            for (wchar_t c : m.s) if (c < 32 || c > 126) ++f.odd;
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
static std::string filled(const char* t) { std::string s = t; const size_t at = s.find("{now}"); if (at != std::string::npos) s.replace(at, 5, storyClock(22.55f)); return s; }

// ====================================== in play ======================================
static void said() {
    std::printf("[what is said and what is to be done]\n");
    Faults f;
    int pictures = 0;
    const StoryScript& script = StoryScript::get();
    for (const Size& z : kSizes) {
        DevUI ui;
        ui.initHeadless(z.cw, z.ch);
        const float top = 18.0f * ui.scale() + 2.6f * z.ch;
        StoryScreen sc;
        sc.trace = &g_marks;
        auto put = [&](const StoryState& m, const std::string& name, const std::string& must, bool picture_) {
            g_marks.clear();
            ui.begin(z.w, z.h, DevUIInput());
            sc.draw(ui, m, StoryScreenInput(), (float)z.w, (float)z.h, top);
            inspect(f, name + tag(z), (float)z.w, (float)z.h, true);
            if (!whole(must) && f.missing++ < 5) std::printf("      not whole: %s '%s'\n", (name + tag(z)).c_str(), must.c_str());
            if (picture_ && pictures < 60) { picture(name + tag(z), z.w, z.h, z.cw, z.ch); ++pictures; }
        };
        int n = 0;
        const bool looked = z.w == 1280 || (z.w == 3440 && z.cw == 14);
        for (const StoryMission& m : script.missions) {
            auto speaker = [&](StoryWho w) { return std::string(w == StoryWho::Guest ? m.guest : w == StoryWho::Guest2 ? m.guest2 : storyPerson(w).name); };
            auto line = [&](const StoryLine& l, bool over) {
                StoryState s;
                s.phase = over ? StoryPhase::Doing : StoryPhase::Saying;
                s.title = m.title;
                s.who = l.who; s.speaker = speaker(l.who); s.line = filled(l.text); s.shown = (int)s.line.size(); s.over = over;
                if (over) {                       // with the fullest panel there is
                    s.objective = m.steps[0].goal; s.detail = g_story.world.place(m.steps[0].place).name;
                    s.timeLeft = 75; s.timeFull = 90; s.bar = 0.6f; s.barOf = "Noticed"; s.steps = 7; s.step = 3; s.prompt = "let the time pass";
                }
                put(s, "line" + std::to_string(n), s.line, looked && n % 97 == 5);
                ++n;
            };
            for (size_t i = 0; i < m.steps.size(); ++i) {
                const StoryStep& t = m.steps[i];
                for (const StoryLine& l : t.lines) line(l, false);
                for (const StoryLine& l : t.onWay) line(l, true);
                for (const StoryOption& o : t.options) for (const StoryLine& l : o.reply) line(l, false);
                if (!t.options.empty()) {
                    StoryState s;
                    s.phase = StoryPhase::Asking;
                    s.title = m.title;
                    if (!t.lines.empty()) { s.who = t.lines.back().who; s.speaker = speaker(s.who); s.line = filled(t.lines.back().text); s.shown = (int)s.line.size(); }
                    std::string must = s.line;
                    for (const StoryOption& o : t.options) { s.options.push_back(o.label); }
                    put(s, std::string("ask_") + m.key, must, looked && z.cw != 11);
                    for (const std::string& o : s.options) if (!whole(o)) ++f.missing;
                }
                // The panel while it is done, and when it has gone wrong.
                StoryState s;
                s.phase = StoryPhase::Doing;
                s.title = m.title; s.objective = t.goal; s.steps = (int)m.steps.size(); s.step = (int)i;
                s.detail = t.act == StoryAct::Buy ? g_story.world.place(t.place).name + ", or any shop like it" : t.ride == Travel::Train ? "By train, from " + g_story.world.place(t.from).name : g_story.world.place(t.place).name;
                s.timeLeft = t.act == StoryAct::Reach ? 8.0f : -1.0f; s.timeFull = 90;
                s.bar = i % 2 ? 0.3f : -1.0f; s.barOf = "Whole"; s.hold = i % 3 ? 0.0f : 0.5f;
                s.prompt = t.act == StoryAct::Talk ? "talk to " + speaker(t.who) : "";
                put(s, std::string("panel_") + m.key + std::to_string(i), t.goal, looked && z.cw == 11 && n % 31 == 7);
                s.phase = StoryPhase::Failed;
                s.objective = storyFailText((StoryFail)(1 + (int)(i % ((size_t)StoryFail::Count - 1))));
                s.detail = t.goal; s.prompt = "try again"; s.bar = -1; s.hold = 0;
                put(s, std::string("failed_") + m.key + std::to_string(i), t.goal, looked && n % 73 == 9);
            }
        }
    }
    verdict(f, 8000);
}

// ==================================== cards, papers ====================================
static std::string bookAt(int upTo, int variant, int step) {
    std::string t = "person-story 1\nearned 1234\n";
    const StoryScript& s = StoryScript::get();
    std::set<std::string> flags;
    for (int i = 0; i < (int)s.missions.size() && (i < upTo || !s.missions[(size_t)i].chapter); ++i) {
        t += std::string("done ") + s.missions[(size_t)i].key + "\n";
        for (const StoryStep& e : s.missions[(size_t)i].steps) {
            std::vector<const char*> right;
            for (const StoryOption& o : e.options) if (o.flag) right.push_back(o.flag);
            if (!right.empty()) t += std::string("flag ") + right[(size_t)variant % right.size()] + "\n";
        }
    }
    if (step >= 0 && upTo < (int)s.missions.size()) t += std::string("now ") + s.missions[(size_t)upTo].key + " " + std::to_string(step) + "\n";
    return t + "end\n";
}
static void papers() {
    std::printf("[papers and the notebook]\n");
    Faults f;
    std::string e;
    const StoryScript& script = StoryScript::get();
    for (const Size& z : kSizes) {
        DevUI ui;
        ui.initHeadless(z.cw, z.ch);
        const float w = (float)z.w, h = (float)z.h;
        const bool looked = (z.w == 1280 && z.cw != 11) || (z.w == 3440 && z.cw == 14);
        StoryScreen sc;
        sc.trace = &g_marks;
        for (const StoryPaper& q : StoryScript::papers()) {
            sc.showPaper(q.key);
            g_marks.clear();
            ui.begin(z.w, z.h, DevUIInput());
            sc.frame(ui, g_story, StoryScreenInput(), w, h, 0.02f);
            const std::string name = std::string("paper_") + q.key + tag(z);
            inspect(f, name, w, h, false);
            if (!whole(q.text) || !whole(q.foot) || (q.kind != StoryPaperKind::Front && !whole(q.title))) if (f.missing++ < 9) std::printf("      not whole: %s\n", name.c_str());
            if (looked) picture(name, z.w, z.h, z.cw, z.ch);
        }
        sc = StoryScreen();
        sc.trace = &g_marks;
        // The notebook of somebody who has just begun, is half way, has finished, both ways.
        const int all = script.find("last.page") + 1;
        struct Stage { int upTo, variant, step; };
        for (const Stage& a : { Stage{ 0, 0, -1 }, Stage{ 6, 1, 1 }, Stage{ 13, 0, 5 }, Stage{ 20, 1, -1 }, Stage{ 24, 0, 2 }, Stage{ all, 0, -1 }, Stage{ all, 1, -1 } }) {
            if (!g_story.load(bookAt(a.upTo, a.variant, a.step), e)) { ++f.missing; continue; }
            sc.open();
            for (int page = 0; page < (int)StoryScreen::Page::Count; ++page)
                for (int k = 0; k < 30; ++k) {
                    StoryScreenInput in;
                    in.nextPage = page && !k;
                    in.ui.navDown = k > 0 && k % 3; in.ui.navRight = k > 0 && k % 3 == 0;
                    g_marks.clear();
                    ui.begin(z.w, z.h, in.ui);
                    sc.frame(ui, g_story, in, w, h, 0.1f);
                    const std::string name = "book" + std::to_string(a.upTo) + "_" + std::to_string(a.variant) + "_" + std::to_string(page) + "_" + std::to_string(k) + tag(z);
                    // A list may shorten a name; the page beside it has it in full.
                    Faults g;
                    inspect(g, name, w, h, false);
                    f.off += g.off; f.over += g.over; f.odd += g.odd; ++f.screens;
                    if (looked && k == 4 && (a.upTo == 13 || a.upTo == all)) picture(name, z.w, z.h, z.cw, z.ch);
                }
        }
        // The cards of the chapters, half way through their time.
        for (int c = 1; c <= 5; ++c) {
            static const char* const kFirst[] = { "", "hole", "fortieth", "extra", "all.stops", "last.page" };
            StoryScreen one;
            one.trace = &g_marks;
            const int i = script.find(kFirst[c]);
            g_story.load(bookAt(i, 0, -1), e);
            if (c == 5) {                         // the last one comes when all is done
                const StoryMission& m = script.missions[(size_t)i];
                g_story.load(bookAt(i, 0, (int)m.steps.size() - 1), e);
                StoryFeed feed;
                for (int k = 0; k < 4000 && g_story.mission(); ++k) {
                    feed.pos = g_story.world.place(m.steps.back().place).stand; feed.use = k % 2; feed.next = true; feed.dt = 0.05f;
                    g_story.update(feed);
                }
            } else { StoryFeed feed; g_story.update(feed); g_story.begin(i); }
            for (int k = 0; k < 4; ++k) {
                g_marks.clear();
                ui.begin(z.w, z.h, DevUIInput());
                one.play(ui, g_story, StoryScreenInput(), w, h, 60.0f, 0.4f, false);
            }
            if (one.cardUp() && !g_story.state().talking()) { inspect(f, "card" + std::to_string(c) + tag(z), w, h, true); if (looked) picture("card" + std::to_string(c) + tag(z), z.w, z.h, z.cw, z.ch); }
            else if (!one.cardUp()) ++f.missing;
            g_story.putAside();
        }
    }
    verdict(f, 6000);
}

// ==================================== by hand ====================================
static void hands() {
    std::printf("[keys and mouse]\n");
    std::string e;
    DevUI ui;
    ui.initHeadless();
    StoryScreen sc;
    sc.trace = &g_marks;
    const float w = 1280, h = 720;
    auto step = [&](const StoryScreenInput& in) { g_marks.clear(); ui.begin(1280, 720, in.ui); sc.frame(ui, g_story, in, w, h, 0.1f); };
    auto at = [&](const std::string& what, StoryScreenInput& in) {
        for (const JobMark& m : g_marks) if (m.what == JobMark::Text && narrow(m.s).rfind(what, 0) == 0) { in.ui.mouseX = 0.5f * (m.x0 + m.x1); in.ui.mouseY = 0.5f * (m.y0 + m.y1); return true; }
        return false;
    };
    const StoryScreenInput none;
    g_story.load(bookAt(3, 0, -1), e);
    g_story.update(StoryFeed());
    step(none);
    check(g_marks.empty() && !sc.isOpen(), "closed, it draws nothing", 1);
    // Two missions are open after the third: the arrows and Enter mark the other one.
    sc.open();
    step(none);
    const int was = g_story.tracked(), n = (int)g_story.open().size();
    StoryScreenInput in;
    in.ui.navDown = true;
    step(in);
    in = StoryScreenInput();
    in.ui.navActivate = true;
    step(in);
    check(n >= 2 && g_story.tracked() != was, "arrows and Enter go after another mission", n);
    in = StoryScreenInput();
    bool found = at("PAPERS", in);
    in.ui.mouseClicked = true;
    step(in);
    step(none);
    check(found && sc.page() == StoryScreen::Page::Papers && shown("Harlan Terminal"), "the mouse turns the page", (double)(int)sc.page());
    in = StoryScreenInput();
    in.ui.navActivate = true;
    step(in);
    step(none);
    const bool up = shown("put it away");
    step(none); step(none); step(none);
    in = StoryScreenInput();
    in.ui.navActivate = true;
    step(in);
    step(none);
    check(up && shown("PAPERS"), "Enter holds a paper up and puts it away", up);
    in = StoryScreenInput();
    in.back = true;
    step(in);
    check(!sc.isOpen(), "Esc closes it", 1);

    // An answer by the mouse.
    StoryState m;
    m.phase = StoryPhase::Asking;
    m.who = StoryWho::Rosa; m.speaker = "Rosa Delmar"; m.line = "If a man is sorry for a thing, did he do it?"; m.shown = 99;
    m.options = { "One.", "Two.", "Three." };
    auto draw = [&](const StoryScreenInput& i) { g_marks.clear(); ui.begin(1280, 720, i.ui); return sc.draw(ui, m, i, w, h, 60.0f); };
    draw(none);
    in = StoryScreenInput();
    found = at("Two.", in);
    const int over = draw(in);
    in.ui.mouseClicked = true;
    const int click = draw(in);
    check(found && over == -1 && click == 1, "a click answers, being over it does not", click);
}

// ==================================== things ====================================
// The models one by one, seen from a little above in front, by a small z-buffer.
static void look(const StoryProps& props) {
    const int w = 1280, h = 720, across = 5, down = 2;
    std::vector<float> depth((size_t)(w * h), 1e9f);
    std::vector<Vec3> shade((size_t)(w * h), Vec3(.36f, .39f, .44f));
    for (size_t k = 0; k < props.models.size(); ++k) {
        const NyPart& p = props.models[k].part;
        Vec3 lo, hi;
        p.bounds(lo, hi);
        const Vec3 mid = (lo + hi) * 0.5f;
        const float cx = (float)w / across * ((float)(k % across) + 0.5f), cy = (float)h / down * ((float)(k / across) + 0.5f), size = 200.0f / std::max(length(hi - lo), 0.01f);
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
    std::printf("[things]\n");
    StoryProps props;
    int bad = 0;
    size_t most = 0;
    for (const NyModel& m : props.models) {
        Vec3 lo, hi;
        m.part.bounds(lo, hi);
        most = std::max(most, m.part.tris());
        bad += m.part.empty() || lo.y < -0.02f || hi.y > 1.5f || hi.x - lo.x > 1.8f || hi.z - lo.z > 1.8f || !std::isfinite(lo.x + hi.x);
    }
    check(!bad, "models that are empty, sunk or too large", bad);
    check(most < 6000, "triangles of the largest", (double)most);
    StoryState s;
    for (int i = 0; i < (int)StoryThing::Count; ++i) s.props.push_back({ (StoryThing)i, Vec3((float)i, 0, 0), 0.5f, i });
    s.props.push_back({ StoryThing::Marker, Vec3(), 0.0f, 0 });
    props.show(s);
    props.update(12.5, 9.0f, Vec3());
    int placed = 0, none = 0;
    for (const NyModel& m : props.models) { placed += (int)m.at.size(); none += m.at.empty(); }
    check(none == 0 && placed == (int)s.props.size() - 2 && props.people().size() == 1, "every thing has a model, people are people", placed);
    props.show(StoryState());
    props.update(13.0, 9.0f, Vec3());
    placed = 0;
    for (const NyModel& m : props.models) placed += (int)m.at.size();
    check(placed == 0 && props.people().empty(), "and nothing is left behind", placed);
    if (!g_pictures.empty()) look(props);
}

int main(int argc, char** argv) {
    pm::language() = pm::Lang::English;             // the texts are looked for as they are written
    const auto t0 = std::chrono::steady_clock::now();
    for (int i = 1; i + 1 < argc; ++i) if (!std::strcmp(argv[i], "-pictures")) g_pictures = argv[i + 1];
    NewYork::layRoads(g_net);
    g_city.build(g_net);
    buildNyParts(g_city, g_net, g_parts);
    g_city.addSolids(g_parts.solids);
    g_city.addLabels(g_parts.labels);
    g_city.addUnder(g_parts.cuts, g_parts.vaults);
    g_map.setRoads(&g_net);
    g_fleet.build(g_net, g_map, 1);
    g_world.build(g_net, g_map, g_city, &g_fleet);
    g_walk.build(g_net);
    g_story.build(g_world, g_walk, g_city, g_parts);
    said();
    papers();
    hands();
    things();
    std::printf("%s, %d failed, %.1f s\n", g_failed ? "FAILED" : "passed", g_failed, std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count());
    return g_failed != 0;
}
