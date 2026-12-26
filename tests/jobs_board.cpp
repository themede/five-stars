// =============================================================================
//  jobs_board.cpp - the screens of the work, laid out without a window.
//
//  Every page, every kind, every panel a job can show and every summary, at four
//  sizes of window and three of letters: nothing off the screen, no text on top of
//  another, nothing in the corners the play overlay uses. Then the board is worked
//  with keys and with the mouse. `-pictures <dir>` also paints the screens as BMP.
//
//  Build (build_ny\t.bat, all on one line, with /I%VULKAN_SDK%\Include):
//    t.bat jobs_board.cpp and the files of jobs_play.cpp, and
//      src\game\JobBoard*.cpp src\render\DevUI.cpp src\render\ShaderUtil.cpp src\gpu\Gfx.cpp src\gpu\Vk.cpp
//      user32.lib gdi32.lib
// =============================================================================
#include "../src/core/Lang.h"
#include "../src/game/CityFleet.h"
#include "../src/game/CityMap.h"
#include "../src/game/JobBoard.h"
#include "../src/world/NyParts.h"
#include "../src/world/Roads.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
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
static JobCenter g_jobs;
static std::vector<JobMark> g_marks;
static std::string g_pictures;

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
struct Faults { int off = 0, over = 0, corner = 0, odd = 0, screens = 0; };
static std::string narrow(const std::wstring& w) { std::string s; for (wchar_t c : w) s += (char)c; return s; }
static void inspect(Faults& f, const std::string& name, float w, float h, bool playing) {
    ++f.screens;
    std::vector<const JobMark*> texts;
    for (const JobMark& m : g_marks) {
        const float x0 = std::min(m.x0, m.x1), x1 = std::max(m.x0, m.x1), y0 = std::min(m.y0, m.y1), y1 = std::max(m.y0, m.y1);
        const bool nan = !std::isfinite(x0 + x1 + y0 + y1);
        if (nan || x0 < -0.6f || y0 < -0.6f || x1 > w + 0.6f || y1 > h + 0.6f)
            if (f.off++ < 6) std::printf("      off: %s %.0f,%.0f..%.0f,%.0f '%s'\n", name.c_str(), x0, y0, x1, y1, narrow(m.s).c_str());
        if (m.what == JobMark::Text) {
            texts.push_back(&m);
            for (wchar_t c : m.s) if ((c < 32 || c > 126) && c != L'\u00B7' && c != L'\u2190' && c != L'\u2192') if (f.odd++ < 6) std::printf("      letter %04x in '%s' %s\n", (unsigned)c, narrow(m.s).c_str(), name.c_str());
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
static bool shown(const char* what) {
    for (const JobMark& m : g_marks) if (m.what == JobMark::Text && narrow(m.s).find(what) != std::string::npos) return true;
    return false;
}

struct Size { int w, h; float cw, ch; };
static const Size kSizes[] = { { 1280, 720, 8, 17 }, { 1280, 720, 9, 18 }, { 1440, 810, 9, 18 }, { 1440, 810, 11, 23 }, { 1920, 1080, 9, 18 }, { 1920, 1080, 12, 24 }, { 2560, 1440, 9, 18 }, { 2560, 1440, 16, 32 } };

static JobFeed noon() {
    JobFeed f;
    f.pos = Vec3(-60, 0, -100);
    f.hour = 12.0f;
    f.money = 12345;
    f.dt = 0.1f;
    return f;
}
static void day(int d) {
    std::string e;
    g_jobs.career.newDay(d);
    g_jobs.load(g_jobs.save(), e);
    JobFeed f = noon();
    for (int i = 0; i < kJobKinds + 2; ++i) g_jobs.update(f);
}
// What a level and a name for oneself look like from the inside.
static void career(int xp, int reputation, uint64_t found) {
    JobCareer c;
    c.reputation = reputation;
    c.found = found;
    for (int k = 0; k < kJobKinds; ++k) {
        JobRecord& r = c.record[k];
        r.xp = xp;
        if (!xp) continue;
        r.done = 123 + k; r.failed = 17; r.abandoned = 9; r.bestStreak = 31; r.earned = 123456 - 999 * k; r.bestPay = 1250; r.seconds = 86000.0f + 900.0f * (float)k; r.metres = 420000.0f;
    }
    if (xp) for (int i = 0; i < 12; ++i) c.routes.push_back({ i < 8 ? i : 92 + i, 151.25f + 9.0f * (float)i });
    g_jobs.career = c;
}

static void board() {
    std::printf("[the board]\n");
    Faults f;
    int kinds = 0;
    for (const Size& z : kSizes) {
        DevUI ui;
        ui.initHeadless(z.cw, z.ch);
        for (int life = 0; life < 3; ++life) {
            career(life == 0 ? 0 : life == 1 ? 9 : 90, life == 0 ? 0 : life == 1 ? 25 : 1234, life == 0 ? 0 : life == 1 ? 0x1234567ull : 0xFFFFFFFFFFull);
            for (int d = 1; d <= 3; ++d) {
                day(life * 10 + d);
                JobBoard b;
                b.trace = &g_marks;
                b.open();
                for (int page = 0; page < 3; ++page) {
                    for (int k = 0; k < (page ? 1 : kJobKinds); ++k)
                        for (int pick = 0; pick < (page ? 1 : 3); ++pick) {
                            JobBoardInput in;
                            in.ui.mouseX = 0.7f * (float)z.w; in.ui.mouseY = 0.4f * (float)z.h;
                            g_marks.clear();
                            ui.begin(z.w, z.h, in.ui);
                            b.frame(ui, g_jobs, in, (float)z.w, (float)z.h, 0.1f);
                            const std::string name = "board" + std::to_string(page) + "_" + std::to_string(k) + "_" + std::to_string(pick) + "_life" + std::to_string(life) + "_" + std::to_string(z.w) + "x" + std::to_string((int)z.cw);
                            inspect(f, name, (float)z.w, (float)z.h, false);
                            kinds += page == 0 && shown(jobName((JobKind)k));
                            if (d == 1 && pick == (k % 3) && (z.cw == 9 || z.cw == 16) && z.w != 1920 && (page || k % 2 == life % 2)) picture(name, z.w, z.h, z.cw, z.ch);
                            JobBoardInput key;
                            key.ui.navRight = pick < 2;
                            key.ui.navDown = pick == 2;
                            if (page == 0) { ui.begin(z.w, z.h, key.ui); b.frame(ui, g_jobs, key, (float)z.w, (float)z.h, 0.1f); }
                        }
                    JobBoardInput key;
                    key.nextPage = true;
                    ui.begin(z.w, z.h, key.ui);
                    b.frame(ui, g_jobs, key, (float)z.w, (float)z.h, 0.1f);
                }
            }
        }
    }
    check(f.off == 0, "marks off the screen", f.off);
    check(f.over == 0, "texts on top of one another", f.over);
    check(f.odd == 0, "letters the font does not have", f.odd);
    check(kinds > 900, "screens looked at", f.screens);
}

// Somebody who is always where the job wants him, and does everything at random:
// not a test of the work but a way to every line a job can say.
static void inPlay() {
    std::printf("[in play]\n");
    Faults f;
    std::map<std::string, int> seen;
    int tables = 0, questions = 0, summaries = 0, pictures = 0, ends[2] = {};
    for (const Size& z : kSizes) {
        DevUI ui;
        ui.initHeadless(z.cw, z.ch);
        for (int d = 0; d < 5; ++d) {
            career(4 + 16 * d, 900, 0);
            day(40 + d);
            for (int k = 0; k < kJobKinds; ++k) {
                JobRand r((uint32_t)(k * 31 + d));
                JobBoard b;
                b.trace = &g_marks;
                JobFeed g = noon();
                int which = -1;
                for (int i = 0; i < (int)g_jobs.offers().size(); ++i) if ((int)g_jobs.offers()[(size_t)i].kind == k && (which < 0 || r.dice(2))) which = i;
                if (which < 0) continue;
                const JobOffer o = g_jobs.offers()[(size_t)which];
                if (!o.anyHour()) g.hour = std::fmod(o.hour0 + 0.5f, 24.0f);
                g_jobs.update(g);
                g_jobs.takeEnded();
                if (g_jobs.take(which) != JobRefusal::None) { ++seen["refused"]; continue; }
                for (int i = 0; i < 1500; ++i) {
                    const JobState& s = g_jobs.state();
                    g.dt = 0.25f;
                    g.speed = r.dice(12) ? 0.0f : r.in(0.0f, 30.0f);
                    if (k == (int)JobKind::Guide && s.aboard) {               // at a pace the group can follow
                        const Vec3 way = s.target - g.pos;
                        const float far_ = lengthXZ(way);
                        if (far_ > 1.0f) g.pos = g.pos + way * std::min(1.0f, 1.9f * g.dt / far_);
                    } else if (s.hasTarget && r.dice(3)) g.pos = s.target;
                    g.vehicle = s.targetDriving || k == (int)JobKind::Race || k == (int)JobKind::TimeTrial ? JobVehicle::Car : JobVehicle::Foot;
                    g.yaw = r.in(-3.0f, 3.0f); g.look = r.in(-3.0f, 3.0f);
                    if (k == (int)JobKind::Guide || (r.dice(3) == 0 && k == (int)JobKind::Photo)) for (const JobSpot& h : o.stops) if (lengthXZ(h.walk - g.pos) < 7.0f) {
                        const Vec3 v = h.look - (g.pos + Vec3(0, 1.65f, 0));
                        g.look = std::atan2(v.x, v.z); g.pitch = std::atan2(v.y, lengthXZ(v)); }
                    g.crashes = r.dice(60) == 0; g.crashHard = r.in(1.0f, 8.0f);
                    g.use = r.dice(4) == 0; g.next = r.dice(40) == 0;
                    g.choice = r.dice(9) == 0 ? r.dice(3) : -1;
                    g_jobs.update(g);
                    if (i % 5 && g_jobs.working() && g_jobs.state().note.empty()) continue;
                    g_marks.clear();
                    ui.begin(z.w, z.h, DevUIInput());
                    b.play(ui, g_jobs, (float)z.w, (float)z.h, 18.0f + 2.6f * z.ch, 0.25f, false);
                    const JobState& t = g_jobs.state();
                    const std::string name = "play_" + std::to_string(k) + "_" + std::to_string(d) + "_" + std::to_string(i) + "_" + std::to_string(z.w) + "x" + std::to_string((int)z.cw);
                    inspect(f, name, (float)z.w, (float)z.h, true);
                    ++seen[t.objective.substr(0, 12)];
                    tables += t.table.live; questions += !t.question.empty();
                    const bool end = !g_jobs.working();
                    if (z.cw == 9 && z.w == 1280 && d == 3 && (end || i % 60 == 0 || !t.question.empty() || t.table.cards > 3) && pictures < 150) { picture(name, z.w, z.h, z.cw, z.ch); ++pictures; }
                    if (!end) continue;
                    summaries += b.summaryUp() && shown("In all");
                    ++ends[t.phase == JobPhase::Done];
                    break;
                }
                if (g_jobs.working()) { g_jobs.abandon(); g_jobs.takeEnded(); }
            }
        }
    }
    check(f.off == 0, "marks off the screen", f.off);
    check(f.over == 0, "texts on top of one another", f.over);
    check(f.corner == 0, "marks in the corners of the map and the speed", f.corner);
    check(f.odd == 0, "letters the font does not have", f.odd);
    check(f.screens > 3000 && seen.size() > 30, "screens looked at", f.screens);
    check(tables > 100, "of them with a card table or dice", tables);
    check(questions > 50, "of them with a question", questions);
    check(summaries == ends[0] + ends[1] && ends[0] > 20 && ends[1] > 20, "a summary for each end, good or bad", summaries);
}

// ---- by hand ----
static void hands() {
    std::printf("[keys and mouse]\n");
    career(9, 500, 0);
    day(3);
    g_jobs.takeEnded();
    DevUI ui;
    ui.initHeadless();
    JobBoard b;
    b.trace = &g_marks;
    const float w = 1280, h = 720;
    auto step = [&](const JobBoardInput& in) { g_marks.clear(); ui.begin((int)w, (int)h, in.ui); return b.frame(ui, g_jobs, in, w, h, 0.1f); };
    auto at = [&](const std::string& what, JobBoardInput& in) {
        for (const JobMark& m : g_marks) if (m.what == JobMark::Text && narrow(m.s).rfind(what, 0) == 0) { in.ui.mouseX = 0.5f * (m.x0 + m.x1); in.ui.mouseY = 0.5f * (m.y0 + m.y1); return true; }
        return false;
    };
    const JobBoardInput none;
    const bool shut = step(none) == JobBoardAct::None && g_marks.empty();
    check(shut, "closed, it draws nothing", 1);
    b.open();
    step(none);
    JobBoardInput in;
    in.ui.navDown = true;
    step(in);                                                   // down to the courier
    in = JobBoardInput();
    in.ui.navActivate = true;
    JobBoardAct a = step(in);
    check(a == JobBoardAct::Took && !b.isOpen() && g_jobs.working() && g_jobs.offer()->kind == JobKind::Courier, "arrows and Enter take a courier's job", (double)(int)a);
    b.open();
    step(none);
    in = JobBoardInput();
    in.giveUp = true;
    a = step(in);
    const bool still = g_jobs.working() && a == JobBoardAct::None;
    a = step(in);
    check(still && a == JobBoardAct::GaveUp && !g_jobs.working(), "X asks once and gives up the second time", (double)(int)a);

    step(none);
    in = JobBoardInput();
    bool found = at("Tow truck", in);
    in.ui.mouseClicked = true;
    step(in);
    step(none);
    in = JobBoardInput();
    found = at("Enter: take it", in) && found;
    step(in);                                                   // only over it: nothing
    const bool calm = !g_jobs.working();
    in.ui.mouseClicked = true;
    a = step(in);
    check(found && calm && a == JobBoardAct::Took && g_jobs.offer()->kind == JobKind::Tow, "the mouse takes a tow job", (double)(int)a);
    g_jobs.abandon();
    g_jobs.takeEnded();

    b.open();
    g_jobs.career.reputation = 0;
    step(none);
    in = JobBoardInput();
    found = at("Street race", in);
    in.ui.mouseClicked = true;
    step(in);
    in = JobBoardInput();
    in.ui.navActivate = true;
    a = step(in);
    check(found && a == JobBoardAct::Refused && b.isOpen() && shown("reputation 0 of 60"), "a locked kind says what it wants", (double)(int)a);
    step(none);
    in = JobBoardInput();
    found = at("RECORDS", in);
    in.ui.mouseClicked = true;
    step(in);
    check(found && b.page() == JobBoard::Page::Records, "pages by the mouse", (double)(int)b.page());
    in = JobBoardInput();
    in.back = true;
    check(step(in) == JobBoardAct::Closed && !b.isOpen(), "Esc closes it", 1);

    // The summary goes by itself, or at once when told.
    JobFeed f = noon();
    g_jobs.update(f);
    for (int way = 0; way < 2; ++way) {
        g_jobs.career.reputation = 500;
        g_jobs.take(0);
        g_jobs.abandon();
        float t = 0.0f;
        bool up = false;
        for (; t < 30.0f; t += 0.1f) {
            b.play(ui, g_jobs, w, h, 60.0f, 0.1f, way == 1 && t > 0.95f);
            if (!b.summaryUp()) break;
            up = true;
        }
        check(up && (way ? t < 1.2f : t > 7.0f && t < 12.0f), way ? "Enter puts the summary away, after s" : "the summary leaves by itself, after s", t);
    }
}

int main(int argc, char** argv) {
    pm::language() = pm::Lang::English;             // the texts are looked for as they are written
    for (int i = 1; i + 1 < argc; ++i) if (!std::strcmp(argv[i], "-pictures")) g_pictures = argv[i + 1];
    NewYork::layRoads(g_net);
    g_city.build(g_net);
    buildNyParts(g_city, g_net, g_parts);
    g_city.addSolids(g_parts.solids);
    g_city.addLabels(g_parts.labels);
    g_city.addUnder(g_parts.cuts, g_parts.vaults);
    g_map.setRoads(&g_net);
    g_fleet.build(g_net, g_map, 1);
    g_jobs.build(g_net, g_map, g_city, &g_fleet);
    board();
    inPlay();
    hands();
    std::printf("%s (%d failed)\n", g_failed ? "FAILED" : "all good", g_failed);
    return g_failed != 0;
}
