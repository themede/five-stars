// chatter_screen.cpp - what the street says, laid out without a window: every line there
// is, at six windows and four sizes of letters, in a crowd, with the menu open. Nothing
// off the screen, over the overlay's places, over another plate, or cut short.
//   bash build_ny/chatter/t.sh chatter_screen src/game/Chatter{Mind,Talk,Way,Body,Screen}.cpp src/game/CityMap.cpp <words> <the world>
//        src/render/DevUI.cpp src/render/ShaderUtil.cpp src/gpu/Gfx.cpp src/gpu/Vk.cpp
//   -pictures: some of them as BMP into build_ny/chatter/
#include "../src/core/Lang.h"
#include "../src/game/ChatterScreen.h"
#include "../src/game/CityMap.h"
#include "../src/world/NyParts.h"
#include "../src/world/Roads.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
using namespace pm;

static int g_failed = 0, g_checks = 0;
static void check(bool ok, const char* what, const std::string& got) {
    ++g_checks;
    if (!ok) ++g_failed;
    std::printf("  %s  %-62s %s\n", ok ? "ok  " : "FAIL", what, got.c_str());
}
static std::string fmt(const char* f, double a, double b = 0, double c = 0) { char t[160]; std::snprintf(t, sizeof(t), f, a, b, c); return t; }
static std::vector<JobMark> g_marks;
static bool g_paint = false;
static std::string narrow(const std::wstring& w) { std::string s; for (wchar_t c : w) s += (char)c; return s; }

// ---- a look at it, by GDI ----
static void picture(const std::string& name, int w, int h, float cw, float ch) {
    if (!g_paint) return;
    BITMAPINFO bi = {};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = w; bi.bmiHeader.biHeight = -h; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32;
    void* bits = nullptr;
    HDC dc = CreateCompatibleDC(nullptr);
    HBITMAP bmp = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    HGDIOBJ was = SelectObject(dc, bmp);
    uint32_t* px = (uint32_t*)bits;
    for (int i = 0; i < w * h; ++i) px[i] = 0x5A6470;                  // some street behind it
    HFONT font = CreateFontW(-(int)(ch * 0.82f), (int)cw, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY,
        FIXED_PITCH | FF_MODERN, L"Consolas");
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
    if (fopen_s(&f, ("build_ny/chatter/" + name + ".bmp").c_str(), "wb") == 0 && f) {
        fwrite(&fh, sizeof fh, 1, f); fwrite(&bi.bmiHeader, sizeof bi.bmiHeader, 1, f); fwrite(bits, 4, (size_t)(w * h), f);
        fclose(f);
    }
    SelectObject(dc, was);
    DeleteObject(font); DeleteObject(bmp); DeleteDC(dc);
}

struct Faults { int off = 0, over = 0, hud = 0, odd = 0, cut = 0, screens = 0, texts = 0; };
static void inspect(Faults& f, const std::string& name, float w, float h, float s) {
    ++f.screens;
    std::vector<ChatBox> hud;
    ChatterScreen::hud(w, h, s, hud);
    std::vector<const JobMark*> texts;
    for (const JobMark& m : g_marks) {
        const float x0 = std::min(m.x0, m.x1), x1 = std::max(m.x0, m.x1), y0 = std::min(m.y0, m.y1), y1 = std::max(m.y0, m.y1);
        if (!std::isfinite(x0 + x1 + y0 + y1) || x0 < -0.6f || y0 < -0.6f || x1 > w + 0.6f ||
            y1 > h + 0.6f) if (f.off++ < 6) std::printf("      off: %s %.0f,%.0f..%.0f,%.0f '%s'\n", name.c_str(), x0, y0, x1, y1,
            narrow(m.s).c_str());
        if (m.what == JobMark::Line) continue;
        for (const ChatBox& b : hud) if (x0 < b.x1 - 0.5f && b.x0 < x1 - 0.5f && y0 < b.y1 - 0.5f && b.y0 < y1 - 0.5f) {
            if (f.hud++ < 8) std::printf("      over the overlay: %s %.0f,%.0f..%.0f,%.0f '%s'\n", name.c_str(), x0, y0, x1, y1,
            narrow(m.s).c_str()); break; }
        if (m.what != JobMark::Text) continue;
        ++f.texts;
        texts.push_back(&m);
        for (wchar_t c : m.s) if (c < 32 || c > 126) ++f.odd;
        if (m.s.size() > 2 && m.s.compare(m.s.size() - 2, 2, L"..") == 0 &&
            m.s[m.s.size() - 3] != L'.') if (f.cut++ < 10) std::printf("      cut short: %s '%s'\n", name.c_str(), narrow(m.s).c_str());
    }
    for (size_t i = 0; i < texts.size(); ++i) for (size_t k = 0; k < i; ++k) {
        const JobMark &a = *texts[i], &b = *texts[k];
        if (a.x0 < b.x1 - 0.5f && b.x0 < a.x1 - 0.5f && a.y0 < b.y1 - 1.0f &&
            b.y0 < a.y1 - 1.0f) if (f.over++ < 10) std::printf("      over: %s '%s' on '%s'\n", name.c_str(), narrow(a.s).c_str(),
            narrow(b.s).c_str());
    }
}

int main(int argc, char** argv) {
    pm::language() = pm::Lang::English;             // the texts are looked for as they are written
    g_paint = argc > 1 && !std::strcmp(argv[1], "-pictures");
    static RoadNet net; static NewYork city; static NyDetail parts; static CityMap map; static ChatterWay way;
    NewYork::layRoads(net); city.build(net); buildNyParts(city, net, parts); city.addLabels(parts.labels);
    map.setRoads(&net); way.init(city, net, map);

    // A crowd of thirty before the eye, talking far more than any street does.
    std::vector<ChatPerson> people;
    const Vec3 feet(-68, 0, 40);
    uint32_t rng = 77; auto roll = [&] { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return (float)(rng >> 8) / 16777216.0f; };
    for (int i = 0; i < 40; ++i) {
        ChatPerson p; p.key = 1u + (uint32_t)i; p.life = 1; p.woman = i & 1; p.yaw = PI; p.high = 1.75f; p.walks = i % 3 != 0; p.calls = i % 5 == 0;
        p.pos = feet + (i ? Vec3(12.0f * (roll() - 0.5f), 0, 2.0f + 13.0f * roll()) : Vec3(0.2f, 0, 1.7f));
        if (i == 6 || i == 9) { p.pair = 5; p.role = i == 9; p.pos = feet + Vec3(-2.0f, 0, i == 9 ? 5.0f : 5.8f); p.walks = p.calls = false; }
        people.push_back(p);
    }
    const int sizes[][2] = { { 1280, 720 }, { 1920, 1080 }, { 2560, 1440 }, { 1024, 768 }, { 3440, 1440 }, { 800, 600 } };
    const float cells[][2] = { { 8, 16 }, { 9, 18 }, { 12, 24 }, { 16, 32 } };
    Faults all;
    int answers = 0, answersSeen = 0, drawn = 0, left = 0, lines = 0, flips = 0; double cost = 0; int frames = 0;
    for (const auto& wh : sizes)
        for (int z = 0; z < 4; ++z) {
            // Letters of 32 pixels belong to a window of 1440 lines, not to one of 600.
            if (cells[z][1] > (float)wh[1] / 30.0f && z > 1) continue;
            DevUI ui; ui.initHeadless(cells[z][0], cells[z][1]);
            Chatter chat; chat.init(5u + (uint32_t)z, &way); chat.bustle = 4.0f;
            ChatterScreen screen;
            ChatFeed f; f.player = feet; f.people = &people; f.seconds = 100; f.hour = 15;
            ChatView v; v.eye = feet + Vec3(0.7f, 1.75f, -2.6f); v.tanHalf = std::tan(0.5f);
            const std::string size = std::to_string(wh[0]) + "_" + std::to_string((int)cells[z][1]);
            JobMark lastAnswer; std::string was;
            for (int i = 0; i < 2400; ++i) {
                f.seconds += 0.1;
                const float a = 0.25f * std::sin((float)i * 0.01f);
                f.look = v.fwd = Vec3(std::sin(a), 0, std::cos(a)); v.right = Vec3(v.fwd.z, 0, -v.fwd.x);
                if (i % 700 == 300) chat.happened(ChatWhat::Crash, feet + Vec3(4, 0, 8), 0.7f);
                if (i % 700 == 600) chat.happened(ChatWhat::Horn, feet + Vec3(4, 0, 3), 0.7f);
                if (chat.speech().size() < 2 && i % 40 == 0) { chat.happened(ChatWhat::Stare, feet, 0.5f, true, 2u + (uint32_t)(roll() * 38)); }
                chat.update(f, 0.1f);
                ChatKeys k;
                const int at = i % 500;
                k.talk = at == 40 || at == 420; k.digit = at == 60 ? 2 : at == 120 ? 1 : at == 135 ? 1 + i / 500 : at == 340 ? 3 : 0;
                    k.back = at == 128 && i / 500 == 2;
                screen.input(chat, way, feet, k);
                ui.begin(wh[0], wh[1], DevUIInput());
                g_marks.clear();
                const auto t0 = std::chrono::steady_clock::now();
                screen.draw(ui, (float)wh[0], (float)wh[1], v, chat, way, &g_marks);
                cost += std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); ++frames;
                ui.end();
                drawn += screen.drawn(); left += screen.left();
                const std::string name = size + " " + std::to_string(i);
                inspect(all, name, (float)wh[0], (float)wh[1], std::max(ui.scale(), 0.75f));
                for (const ChatSpeech& s : chat.speech()) {
                    if (s.age > 0.31f && s.age < 0.45f) ++lines;
                    if (s.tone != ChatTone::Answer || s.age < 0.2f || s.lasts - s.age < 0.4f) continue;
                    // Every word of an answer is there to be read.
                    ++answers;
                    std::string shown; for (const JobMark& m : g_marks) if (m.what == JobMark::Text) shown += narrow(m.s) + " ";
                    answersSeen += shown.find(s.text) != std::string::npos;
                }
                if (z == 1 && (i == 130 || i == 175 || i == 330) && (wh[0] == 1920 ||
                    wh[0] == 1280)) picture("screen_" + size + "_" + std::to_string(i), wh[0], wh[1], cells[z][0], cells[z][1]);
                if (z == 3 && i == 130) picture("screen_" + size + "_" + std::to_string(i), wh[0], wh[1], cells[z][0], cells[z][1]);
            }
        }
    (void)flips;
    check(all.off == 0, "nothing off the screen", fmt("%.0f of %.0f screens", all.off, all.screens));
    check(all.over == 0, "no text on another", fmt("%.0f of %.0f texts", all.over, all.texts));
    check(all.hud == 0, "nothing over the map, the money, the clock", fmt("%.0f", all.hud));
    check(all.odd == 0 && all.cut == 0, "nothing cut short, no letters the font lacks", fmt("%.0f, %.0f", all.cut, all.odd));
    check(answers > 500 && answersSeen == answers, "every answer is seen, whole", fmt("%.0f of %.0f", answersSeen, answers));
    check(left < drawn / 12, "few plates find no room", fmt("%.0f left out, %.0f drawn", left, drawn));
    check(cost / frames < 0.0002, "cheap to draw", fmt("%.4f ms", 1000.0 * cost / frames));

    // Every line there is, at the narrowest: nothing longer than its plate.
    {
        DevUI ui; ui.initHeadless(12, 24);
        ChatterWords w; int cut = 0, high = 0; size_t most = 0;
        ui.begin(800, 600, DevUIInput());
        std::vector<std::string> every;
        for (const auto& l : w.lines()) every.push_back(l.text);
        for (const auto& s : w.scripts()) for (const char* t : s.s->lines) every.push_back(t);
        for (std::string t : every) {
            for (size_t at; (at = t.find("{here}")) != std::string::npos;) t.replace(at, 6, "Breakwater Beach");
            const size_t n = (size_t)(std::min(32.0f * 12, 0.36f * 800) / 12), rows = [&] { size_t at = 0, r = 0; while (at < t.size()) { ++r;
                if (t.size() - at <= n) break; size_t c = t.rfind(' ', at + n); if (c == std::string::npos || c <= at) c = at + n; at = c + 1;
                } return r; }();
            most = std::max(most, rows); cut += rows > 6; high += rows > 5;
        }
        ui.end();
        check(cut == 0, "every line fits a plate in the smallest window", fmt("%.0f rows at the most, %.0f of 6", (double)most, high));
    }
    // Off means off; an answer still comes.
    {
        DevUI ui; ui.initHeadless(9, 18); Chatter chat; chat.init(3, &way); chat.bustle = 4; ChatterScreen screen; screen.bubbles = false;
        ChatFeed f; f.player = feet; f.people = &people; f.seconds = 50; ChatView v; v.eye = feet + Vec3(0, 1.7f, -2.5f);
        int quiet = 0, spoke = 0;
        for (int i = 0; i < 1500; ++i) {
            f.seconds += 0.1; chat.update(f, 0.1f);
            ChatKeys k; k.talk = i == 1000; k.digit = i == 1010 ? 2 : 0; screen.input(chat, way, feet, k);
            ui.begin(1280, 720, DevUIInput()); g_marks.clear(); screen.draw(ui, 1280, 720, v, chat, way, &g_marks); ui.end();
            (i < 1000 ? quiet : spoke) += (int)g_marks.size();
        }
        check(quiet == 0 && spoke > 0 && chat.counts.lines > 5, "switched off, only an answer is shown", fmt("%.0f marks, then %.0f", quiet, spoke));
        ChatView bad; bad.eye = Vec3(NAN, 0, 0); bad.tanHalf = 0;
        ui.begin(1280, 720, DevUIInput()); g_marks.clear(); screen.bubbles = true; screen.draw(ui, 1280, 720, bad, chat, way, &g_marks);
            screen.draw(ui, 0, 0, v, chat, way, &g_marks); ui.end();
        Faults odd; inspect(odd, "broken view", 1280, 720, 1);
        check(odd.off == 0, "a broken view draws nothing broken", fmt("%.0f", odd.off));
    }
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed != 0;
}
