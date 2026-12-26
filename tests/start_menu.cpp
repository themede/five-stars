// The screen before the game, at every size, every text size and in both languages: nothing
// over an edge, on something else or cut short; every item reached by the keys and by the
// mouse; a new game says what was chosen; a save opens; the settings are the player's before
// the city is built.
//   bash tools/city/test.sh start_menu        (pictures: tests/ui_look.cpp, start new host visit loading)
#include <windows.h>
#include "ui_words.h"
#include "../src/game/StartMenu.h"
#include <clocale>
#include <ctime>
#include <filesystem>
#include <set>
using namespace pm;

static int g_failed = 0;
static void check(bool ok, const char* what, double got = 1.0) {
    std::printf("  %s  %-70s %.3f\n", ok ? "ok  " : "FAIL", what, got);
    g_failed += !ok;
}
static const std::string kDir = "build_test/start_menu/desk";

struct Desk {
    Settings set; SaveSlots slots; StartMenu menu; DevUI ui;
    float w = 1280, h = 720, scale = 0, mx = -1, my = -1;
    StartDo last = StartDo::None;
    explicit Desk(bool saves, StartMode mode = StartMode::Alone) {
        std::error_code ec;
        std::filesystem::remove_all(kDir, ec);
        std::filesystem::create_directories(kDir, ec);
        slots.open(kDir + "/saves", kDir + "/person.sav");
        std::string error;
        WorldSave s; s.newYork = true; s.clockHours = 21.5f;
        SlotExtra x; x.money = 750; x.played = 98000; x.when = (int64_t)std::time(nullptr);
        if (saves) {
            x.place = "The corner of Seventeenth Street and the Avenue of the Americas"; slots.write(1, s, x, error);
            s.newYork = false; s.timesSquare = true; x.when -= 90000; x.place = "Duffy Square"; slots.write(3, s, x, error);
        }
        slots.refresh();
        menu.settings = &set; menu.slots = &slots; menu.mode = mode; menu.settingsPath = kDir + "/settings.txt";
        size(1280, 720, 1);
        menu.open();
        wait(80);
    }
    void size(float ww, float hh, float display) { w = ww; h = hh; const float k = set.overlayScale(display, (int)w, (int)h); if (k != scale) ui.initMeasured(scale = k); }
    PauseInput blank() const { PauseInput in; in.w = w; in.h = h; in.mouseX = mx; in.mouseY = my; return in; }
    StartDo step(const PauseInput& in) { const StartDo d = menu.update(in, ui); if (d != StartDo::None) last = d; return d; }
    void wait(int n) { for (int i = 0; i < n; ++i) step(blank()); }
    void key(bool PauseInput::*k) { PauseInput in = blank(); in.*k = true; in.held = k == &PauseInput::enter || k == &PauseInput::back; step(in); wait(1); }
    void click(const PauseBox& b, float fx = 0.5f) {
        mx = b.x + fx * b.w; my = b.y + 0.5f * b.h;
        step(blank());
        PauseInput in = blank();
        in.down = in.held = in.clicked = true; step(in);
        in.clicked = false; step(in);
        wait(20);
    }
    StartLayout at() const { return menu.layout(ui, w, h); }
    PauseBox item(StartItem i) const { const StartLayout L = at(); for (size_t k = 0; k < L.items.size(); ++k) if (L.items[k] == i) return L.itemBox[k]; return {}; }
    PauseBox row(StartRow r) const { const StartLayout L = at(); for (size_t k = 0; k < L.rows.size(); ++k) if (L.rows[k] == r) return L.rowBox[k]; return {}; }
};

struct Screen { float w, h, display; };
static const Screen kScreens[] = { { 1280, 720, 1 }, { 1440, 810, 1 }, { 1920, 1080, 1 }, { 1920, 1080, 1.5f }, { 2560, 1440, 2 }, { 3440, 1440, 1 }, { 3840, 2160, 2 } };

static int g_looks = 0;
static bool stands(Desk& d, const char* name, bool loading = false) {
    ++g_looks;
    const uiwords::Seen l = uiwords::look(d.ui, d.w, d.h, [&]() {
        if (loading) for (int k = 0; k < 1; ++k) drawLoading(d.ui, d.w, d.h, d.set, g_looks % 3, L"Laying out the streets", 0.5f, g_looks);
        else d.menu.draw(d.ui, d.w, d.h);
    });
    std::wstring bad = l.where;
    // A place with a name as long as a line may be shortened in the list of saves, as in the pause menu.
    if (l.cut && !(d.menu.pages().visible() && l.shortened.find(L"corner of") != std::wstring::npos)) bad = L"cut short: " + l.shortened;
    if (l.lines.size() < 3) bad = L"nothing to read";
    if (!loading && !d.menu.pages().visible()) {
        const StartLayout L = d.at();
        auto within = [&](const PauseBox& b, const PauseBox& in) { return b.x > in.x - 1 && b.y > in.y - 1 && b.x + b.w < in.x + in.w + 1 && b.y + b.h < in.y + in.h + 1; };
        for (const PauseBox& b : L.itemBox) if (!within(b, L.column)) bad = L"an item out of the column";
        for (const PauseBox& b : L.rowBox) if (!within(b, L.panel)) bad = L"a row out of the panel";
        if (!L.rows.empty() && (L.panel.x + L.panel.w > d.w || L.panel.y + L.panel.h > L.column.y + L.column.h + 1)) bad = L"the panel is too large";
        for (const uiwords::Line& t : l.lines) if (!L.rows.empty() && t.x < L.panel.x && t.right > L.panel.x && t.y < L.column.y + L.column.h) bad = L"past the column: " + t.text;
    }
    if (bad.empty()) return true;
    static std::set<std::wstring> told;
    if (told.size() < 20 && told.insert(bad).second) std::printf("        %s at %.0fx%.0f, scale %.2f: %ls\n", name, d.w, d.h, d.scale, bad.c_str());
    return false;
}

int main() {
    std::setlocale(LC_ALL, ".UTF8");
    std::printf("[every size, both languages]\n");
    int wrong = 0;
    for (int text = 0; text < 8; ++text)
        for (const Screen& sc : kScreens) {
            language() = text < 4 ? Lang::English : Lang::Russian;
            for (int kind = 0; kind < 4; ++kind) {
                Desk d(kind != 1, kind == 2 ? StartMode::Host : kind == 3 ? StartMode::Visit : StartMode::Alone);
                d.set.set(Opt::TextSize, (float)(text % 4));
                d.size(sc.w, sc.h, sc.display);
                wrong += !stands(d, "the first page");
                if (kind == 0) {
                    d.menu.show(StartItem::Load); d.wait(20); wrong += !stands(d, "the saves");
                    d.key(&PauseInput::back); d.wait(20);
                    d.menu.show(StartItem::Settings); d.wait(20); wrong += !stands(d, "the settings");
                    d.key(&PauseInput::back); d.wait(20);
                    for (int k = 0; k < noteCount(); ++k) wrong += !stands(d, "loading", true);
                }
                if (kind == 1) { d.menu.show(StartItem::New); d.wait(20); for (int k = 0; k < 9; ++k) { d.menu.sky = k; d.menu.hour = k % 4; d.menu.who = k % 2; wrong += !stands(d, "a new game"); } }
            }
        }
    check(wrong == 0, "nothing over an edge, on something else, or cut short", g_looks);

    language() = Lang::English;
    std::printf("[the keys]\n");
    {
        Desk d(true);
        check(d.menu.item() == StartItem::Continue, "with a save it stands on Continue");
        d.key(&PauseInput::enter);
        check(d.last == StartDo::Load && d.menu.slot == 1, "Enter goes on from the newest", d.menu.slot);
        std::set<int> seen;
        for (int i = 0; i < 5; ++i) { seen.insert((int)d.menu.item()); d.key(&PauseInput::below); }
        check(seen.size() == 5 && d.menu.item() == StartItem::Continue, "down reaches all five and comes round", (double)seen.size());
        d.last = StartDo::None;
        d.key(&PauseInput::right);
        check(d.last == StartDo::None, "the right arrow does not start the game by itself");
        d.key(&PauseInput::back);
        check(d.last == StartDo::Quit, "Escape leaves");
    }
    {
        Desk d(false);
        check(d.menu.item() == StartItem::New && d.at().items.size() == 3, "without saves: a new game, settings, quit", (double)d.at().items.size());
        d.key(&PauseInput::enter);
        check(d.menu.choosing() && d.last == StartDo::None && d.menu.row() == StartRow::District, "Enter opens the page");
        d.key(&PauseInput::right);
        d.key(&PauseInput::below); d.key(&PauseInput::right);
        d.key(&PauseInput::below); d.key(&PauseInput::left);
        d.key(&PauseInput::below); d.key(&PauseInput::right); d.key(&PauseInput::right);
        check(d.menu.district == 1 && d.menu.who == 1 && d.menu.hour == 3 && d.menu.sky == 2, "the arrows change what they stand on", d.menu.sky);
        check(d.menu.behind() == 1, "and the picture behind is that district's");
        d.key(&PauseInput::back);
        check(!d.menu.choosing() && d.last == StartDo::None, "Escape: back to the first page, not out");
        d.key(&PauseInput::enter); d.key(&PauseInput::enter);
        check(d.last == StartDo::New && d.menu.district == 1, "Enter twice starts, with what was chosen");
    }
    std::printf("[the mouse]\n");
    {
        Desk d(true);
        d.click(d.item(StartItem::New));
        check(d.menu.choosing() && d.last == StartDo::None, "a click opens the page of a new game");
        d.click(d.at().card[2]);
        check(d.menu.district == 2 && d.last == StartDo::None, "a click on a district chooses it");
        d.click(d.row(StartRow::Weather), 0.95f); d.click(d.row(StartRow::Weather), 0.95f); d.click(d.row(StartRow::Weather), 0.53f);
        check(d.menu.sky == 1, "the arrows of a value go both ways", d.menu.sky);
        d.click(d.item(StartItem::Settings));
        check(d.menu.pages().isOpen() && d.menu.pages().page() == PausePage::Settings && !d.menu.choosing(), "from there to the settings");
        d.click(d.item(StartItem::Load));
        check(d.menu.pages().isOpen() && d.menu.pages().page() == PausePage::Load, "and to the saves");
        d.click(d.item(StartItem::New));
        check(d.menu.choosing() && !d.menu.pages().isOpen(), "and back to a new game");
        d.click(d.row(StartRow::Go));
        check(d.last == StartDo::New && d.menu.district == 2 && d.menu.sky == 1, "the button starts it");
    }
    std::printf("[the saves]\n");
    {
        Desk d(true);
        d.menu.show(StartItem::Load); d.wait(20);
        d.key(&PauseInput::below); d.key(&PauseInput::enter);
        check(d.last == StartDo::Load && d.menu.slot == 3, "the second one opens at once, with nothing to lose", d.menu.slot);
        Desk e(true);
        e.menu.show(StartItem::Load); e.wait(20);
        for (int i = 0; i < 2; ++i) { e.key(&PauseInput::remove); e.key(&PauseInput::left); e.key(&PauseInput::enter); }
        e.wait(20);
        check(!e.slots.any() && e.at().items.size() == 3 && !e.menu.pages().isOpen() && e.menu.item() == StartItem::New, "all deleted: only a new game is left", (double)e.at().items.size());
        check(stands(e, "after deleting"), "and that is drawn");
    }
    std::printf("[the settings]\n");
    {
        Desk d(true);
        d.menu.show(StartItem::Settings); d.wait(20);
        for (int i = 0; i < 5; ++i) d.key(&PauseInput::pageOn);
        d.key(&PauseInput::right);
        check(d.last == StartDo::Settings && d.set.pick(Opt::Language) == 1, "the language can be changed before the city is built", d.set.pick(Opt::Language));
        d.key(&PauseInput::back); d.wait(20);
        Settings again; std::string error;
        check(again.load((kDir + "/settings.txt").c_str(), error) && again.pick(Opt::Language) == 1, "and is kept");
        check(!d.menu.pages().owns() && d.menu.item() == StartItem::Settings, "Escape comes back to the first page");
    }
    std::printf("[over the network]\n");
    {
        Desk h(false, StartMode::Host);
        check(h.menu.choosing() && h.menu.row() == StartRow::Go && h.at().rows.size() == 4, "the host is asked everything but the district", (double)h.at().rows.size());
        h.key(&PauseInput::enter);
        check(h.last == StartDo::New, "and one Enter opens the server");
        Desk v(false, StartMode::Visit);
        check(v.at().rows.size() == 2, "a guest is asked only who they are", (double)v.at().rows.size());
        v.key(&PauseInput::back);
        check(v.last == StartDo::Quit, "Escape leaves");
    }
    std::printf(g_failed ? "FAILED, %d failed\n" : "all good, %d failed\n", g_failed);
    return g_failed != 0;
}
