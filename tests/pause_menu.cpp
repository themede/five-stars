// The menu over the game, looked at on every screen and at every text size: nothing
// hangs over an edge or lies on something else, the keys reach every row, the mouse
// hits what is drawn, and no press of the menu's gets through to the game.
//   build_ny\t.bat pause_menu.cpp src\game\PauseMenu.cpp src\game\PauseMenuDraw.cpp src\game\Settings.cpp src\game\SaveSlots.cpp src\game\Save.cpp src\game\Journal.cpp src\game\Hints.cpp src\render\DevUI.cpp src\render\ShaderUtil.cpp src\gpu\Gfx.cpp src\gpu\Vk.cpp
// With `pictures` it also writes the screens to build_ny/ui_test/*.bmp.
#include "ui_raster.h"
#include "../src/game/PauseMenu.h"
#include <ctime>
#include <cstring>
#include <filesystem>
#include <set>
using namespace pm;

static int g_failed = 0;
static void check(bool ok, const char* what, double got = 1.0) {
    std::printf("  %s  %-66s %.3f\n", ok ? "ok  " : "FAIL", what, got);
    g_failed += !ok;
}

static const std::string kDir = "build_ny/ui_test";

// A game around the menu: two days in, some places found, some slots filled.
struct Desk {
    Settings set;
    SaveSlots slots;
    Journal journal;
    Hints hints;
    PauseMenu menu;
    DevUI ui;
    float w = 1280, h = 720;
    std::vector<PauseEvent> events;

    Desk() {
        std::error_code ec;
        std::filesystem::remove_all(kDir + "/menu", ec);
        std::filesystem::create_directories(kDir + "/menu", ec);
        slots.open(kDir + "/menu/saves", kDir + "/menu/person.sav");
        journal.setDistrict("New York", { { "MIDTOWN", Vec3(70, 0, -200), 0 }, { "Hamilton Green", Vec3(-195, 0, 560), 1 }, { "Rock Island", Vec3(1480, 0, 400), 1 },
                                          { "Riverfront Walk", Vec3(752, 0, -120), 2 }, { "ALPHABET YARDS", Vec3(430, 0, -800), 0 } });
        const char* past = "person-journal 1\nstat played 98765\nstat walked 41000\nstat driven 188000\nstat bytrain 9100\nstat bybus 3000\nstat bycab 2500\nstat swum 130\n"
                           "stat highest 64\nstat topspeed 187\nstat mostmoney 12850\nstat night 700\nstat trains 7\nstat cabs 2\nstat moststars 3\nstat starslost 2\n"
                           "place 300 New York|MIDTOWN\nplace 4000 New York|Hamilton Green\nplace 9000 Times Square|Duffy Square, by the red steps\n";
        journal.fromText(past);
        for (int i = 0; i < noteCount(); i += 2) journal.learn(noteDef(i).key);
        std::string error;
        WorldSave s;
        s.newYork = true; s.clockHours = 21.5f;
        SlotExtra x;
        x.money = 750; x.played = 98000; x.when = (int64_t)std::time(nullptr) + 20000;
        x.place = "Hamilton Green"; slots.write(1, s, x, error);
        x.place = "The corner of Seventeenth Street and the Avenue of the Americas"; x.when -= 90000; x.money = 1234567; slots.write(3, s, x, error);
        x.place = "Riverfront Walk"; x.when += 80000; slots.write(0, s, x, error);
        s.newYork = false;
        saveWorld((kDir + "/menu/person.sav").c_str(), s, error);
        writeTextFile((kDir + "/menu/saves/slot4.sav").c_str(), "person-save 77\nfeet 0 0 0\n", error);
        slots.refresh();
        menu.settings = &set; menu.slots = &slots; menu.journal = &journal;
        menu.settingsPath = kDir + "/menu/settings.txt";
        menu.snapshot = [](WorldSave& v, SlotExtra& e) { v.newYork = true; v.feet = Vec3(1, 2, 3); e.place = "Broadway"; e.money = 42; e.played = 60; };
        menu.moment.place = L"7th Avenue"; menu.moment.district = L"New York"; menu.moment.hour = 14.25f; menu.moment.money = 750;
        size(1280, 720, 1);
    }
    void size(float ww, float hh, float display) { w = ww; h = hh; uitest::prepare(ui, set.overlayScale(display, (int)w, (int)h)); }
    PauseInput blank() const { PauseInput in; in.w = w; in.h = h; in.mouseX = m_x; in.mouseY = m_y; return in; }
    void step(PauseInput in) {
        menu.update(in, ui);
        PauseEvent e;
        while (menu.next(e)) events.push_back(e);
    }
    void wait(int frames) { for (int i = 0; i < frames; ++i) step(blank()); }
    void key(bool PauseInput::*k) { PauseInput in = blank(); in.*k = true; in.held = k == &PauseInput::enter || k == &PauseInput::back; step(in); step(blank()); }
    void click(const PauseBox& b, float fx = 0.5f, float fy = 0.5f) {
        m_x = b.x + fx * b.w; m_y = b.y + fy * b.h;
        PauseInput in = blank();
        step(in);
        in.down = in.held = in.clicked = true;
        step(in);
        in.clicked = false;
        step(in);
        step(blank());
    }
    void press(int vk) { PauseInput in = blank(); in.key = vk; step(in); step(blank()); }
    void show(PauseItem at) {
        if (menu.isOpen()) menu.close();
        m_x = m_y = -1;
        wait(30);
        menu.open(at);
        wait(30);
        events.clear();
    }
    void draw() {
        DevUIInput none;
        ui.begin((int)w, (int)h, none);
        menu.draw(ui, w, h);
        ui.end();
    }
    bool had(PauseDo what) const { for (const PauseEvent& e : events) if (e.what == what) return true; return false; }
    float m_x = -1, m_y = -1;
};

struct Screen { float w, h, display; };
static const Screen kScreens[] = { { 1280, 720, 1 }, { 1440, 810, 1 }, { 1920, 1080, 1 }, { 1920, 1080, 1.5f }, { 2560, 1440, 1 }, { 2560, 1440, 2 }, { 3440, 1440, 1 }, { 3440, 1440, 1.5f } };

static std::wstring g_where;
static int g_looks = 0;
// The one look every screen has to stand.
static bool stands(Desk& d, const wchar_t* name, bool whole) {
    d.draw();
    const uitest::Look l = uitest::look(d.ui, d.w, d.h);
    const PauseLayout L = d.menu.layout(d.ui, d.w, d.h);
    ++g_looks;
    std::wstring bad = l.where;
    // Every box that can be pressed is a plate of the same size, or has its sign in it.
    for (const PauseHit& hit : L.hits) {
        const PauseBox& b = hit.box;
        const bool plate = hit.kind == HitKind::Item || hit.kind == HitKind::Tab || hit.kind == HitKind::Row || hit.kind == HitKind::Answer;
        bool found = !plate;
        for (const uitest::Quad& q : l.plain)
            found = found || (std::fabs(q.x0 - b.x) < 1 && std::fabs(q.y0 - b.y) < 1 && std::fabs(q.x1 - b.x - b.w) < 1 && std::fabs(q.y1 - b.y - b.h) < 1);
        const PauseBox& in = hit.kind == HitKind::Item ? L.column : L.panel;
        if (!found) bad = L"no plate under a hit box";
        if (b.x < in.x - 1 || b.y < in.y - 1 || b.x + b.w > in.x + in.w + 1 || b.y + b.h > in.y + in.h + 1) bad = L"a hit box out of its panel";
    }
    // Words stay inside the panel they belong to, and a fixed text is never cut short.
    for (const uitest::Line& t : l.lines) {
        if (t.x >= L.panel.x && t.right > L.panel.x + L.panel.w + 1) bad = L"past the panel: " + t.text;
        if (t.x < L.panel.x && t.right > L.panel.x && t.y < d.h - 2.3f * L.line) bad = L"past the column: " + t.text;
        if (whole && t.text.size() > 2 && t.text.substr(t.text.size() - 2) == L"..") bad = L"cut short: " + t.text;
        if (t.text.find(L'?') != std::wstring::npos && d.menu.asking() == PauseAsk::None && whole) bad = L"a letter the font lacks: " + t.text;
    }
    if (bad.empty()) return true;
    if (g_where.empty()) g_where = std::wstring(name) + L" at " + std::to_wstring((int)d.w) + L"x" + std::to_wstring((int)d.h) + L", scale " + std::to_wstring(d.ui.scale()) + L": " + bad;
    return false;
}

// Walks a page with the arrow keys, looking all the way; says whether every row was reached.
static bool walk(Desk& d, const wchar_t* name, bool whole, bool& looks) {
    std::set<int> want, got;
    const PauseLayout L = d.menu.layout(d.ui, d.w, d.h);
    for (int i = 0; i < (int)L.rows.size(); ++i) if (L.rows[(size_t)i].live()) want.insert(i);
    looks = stands(d, name, whole) && looks;
    for (size_t k = 0; k < want.size(); ++k) {
        const int r = d.menu.row();
        got.insert(r);
        const PauseLayout now = d.menu.layout(d.ui, d.w, d.h);
        if (std::find(now.shown.begin(), now.shown.end(), r) == now.shown.end()) {
            if (g_where.empty()) g_where = std::wstring(name) + L": the chosen row is not on the screen";
            looks = false;
        }
        looks = stands(d, name, whole) && looks;
        d.key(&PauseInput::below);
    }
    return got == want;
}

static void everyScreen() {
    std::printf("[every page on every screen]\n");
    bool looks = true, reached = true, asks = true, opening = true, slots = true;
    for (int text = 0; text < 4; ++text)
        for (const Screen& sc : kScreens) {
            Desk d;
            d.set.set(Opt::TextSize, (float)text);
            d.size(sc.w, sc.h, sc.display);
            d.menu.moment.online = text == 1;
            d.show(PauseItem::Resume);
            looks = stands(d, L"root", true) && looks;
            for (int t = 0; t < (int)SettingsPage::Count; ++t) {
                d.show(PauseItem::Settings);
                for (int k = 0; k < t; ++k) d.key(&PauseInput::pageOn);
                reached = walk(d, settingsPageName((SettingsPage)t), true, looks) && d.menu.tab() == t && reached;
            }
            for (int t = 0; t < 4; ++t) {
                d.show(PauseItem::Journal);
                for (int k = 0; k < t; ++k) d.key(&PauseInput::pageOn);
                reached = walk(d, L"journal", true, looks) && reached;
            }
            d.menu.moment.noSave = text == 2 ? L"Not while the police are after you." : nullptr;
            for (PauseItem i : { PauseItem::Save, PauseItem::Load }) {
                d.show(i);
                reached = walk(d, L"slots", false, slots) && reached;
            }
            d.menu.moment.noSave = nullptr;
            // The questions.
            d.show(PauseItem::Save);
            d.key(&PauseInput::enter);
            asks = d.menu.asking() == PauseAsk::Overwrite && stands(d, L"overwrite", false) && asks;
            d.show(PauseItem::Save);
            for (int k = 0; k < 2; ++k) d.key(&PauseInput::below);
            d.key(&PauseInput::remove);
            asks = d.menu.asking() == PauseAsk::Erase && stands(d, L"erase", false) && asks;
            d.show(PauseItem::Start); asks = d.menu.asking() == PauseAsk::Start && stands(d, L"start", true) && asks;
            d.show(PauseItem::Quit); asks = d.menu.asking() == PauseAsk::Quit && stands(d, L"quit", true) && asks;
            d.show(PauseItem::Controls);
            for (int k = 0; k < 3; ++k) d.key(&PauseInput::below);
            d.key(&PauseInput::enter);
            asks = d.menu.asking() == PauseAsk::KeyWait && stands(d, L"key", true) && asks;
            d.press(VK_F3);
            asks = d.menu.asking() == PauseAsk::KeyWait && stands(d, L"key refused", true) && asks;
            d.press('M');
            asks = d.menu.asking() == PauseAsk::KeyClash && stands(d, L"key clash", true) && asks;
            d.key(&PauseInput::back);
            d.menu.close();
            for (int k = 0; k < 12; ++k) { d.step(d.blank()); d.draw(); opening = uitest::look(d.ui, d.w, d.h).fine() && opening; }
        }
    check(looks, "nothing over an edge, on something else, or cut short", g_looks);
    check(slots, "nor in the lists of slots, with a name far too long");
    check(asks, "nor in any question");
    check(opening, "nor on the way out");
    check(reached, "the arrow keys reach every row of every page");
    if (!g_where.empty()) std::printf("        %ls\n", g_where.c_str());
}

static void hands() {
    std::printf("[the mouse and the keys]\n");
    bool rows = true, less = true, slide = true, tabs = true, items = true;
    int pressed = 0;
    for (const Screen& sc : { kScreens[0], kScreens[3], kScreens[6] }) {
        for (int t = 0; t < (int)SettingsPage::Count; ++t) {
            Desk d;
            d.size(sc.w, sc.h, sc.display);
            d.show(PauseItem::Settings);
            const PauseLayout L = d.menu.layout(d.ui, d.w, d.h);
            for (const PauseHit& hit : L.hits) if (hit.kind == HitKind::Tab && hit.ref == t) d.click(hit.box);
            tabs = tabs && d.menu.tab() == t;
            const PauseLayout P = d.menu.layout(d.ui, d.w, d.h);
            for (const PauseHit& hit : P.hits) {
                if (hit.kind == HitKind::Item || hit.kind == HitKind::Tab) continue;
                const PauseRow& r = P.rows[(size_t)hit.ref];
                if (r.kind != RowKind::Option) continue;
                const Opt o = (Opt)r.ref;
                d.set.set(o, optDef(o).kind == OptKind::Slider ? optDef(o).lo : optDef(o).def);
                const float before = d.set.get(o);
                ++pressed;
                if (hit.kind == HitKind::Row) {
                    d.click(hit.box, 0.2f);
                    rows = rows && d.menu.row() == hit.ref && (d.set.get(o) != before) == (optDef(o).kind != OptKind::Slider);
                } else if (hit.kind == HitKind::Slide) {
                    d.click(hit.box, 0.999f); slide = slide && d.set.get(o) == optDef(o).hi;
                    d.click(hit.box, 0.001f); slide = slide && d.set.get(o) == optDef(o).lo;
                    // Held and drawn off the track it still follows, and lets go with the button.
                    PauseInput in = d.blank();
                    in.down = in.clicked = true; d.step(in);
                    in.clicked = false; in.mouseX = d.w - 1; in.mouseY = 5; d.step(in);
                    slide = slide && d.set.get(o) == optDef(o).hi;
                    in.down = false; d.step(in);
                    in.mouseX = 0; d.step(in);
                    slide = slide && d.set.get(o) == optDef(o).hi;
                } else {
                    d.click(hit.box);
                    const int n = (int)optDef(o).hi + 1, by = hit.kind == HitKind::More ? 1 : -1;
                    less = less && d.set.pick(o) == ((int)before + by + n) % n;
                }
            }
        }
        Desk d;
        d.size(sc.w, sc.h, sc.display);
        const PausePage to[] = { PausePage::Root, PausePage::Root, PausePage::Journal, PausePage::Settings, PausePage::Settings, PausePage::Save, PausePage::Load };
        for (int i = 2; i < 7; ++i) {
            d.show(PauseItem::Resume);
            d.click(d.menu.layout(d.ui, d.w, d.h).items[i]);
            items = items && d.menu.page() == to[i] && (int)d.menu.item() == i;
        }
    }
    check(rows, "a click on a row chooses it and changes what it can", pressed);
    check(less, "the arrows go one back and one on");
    check(slide, "a slider goes from end to end, and follows a held button");
    check(tabs && items, "pages and the column open by a click");

    Desk d;
    d.show(PauseItem::Settings);
    d.key(&PauseInput::right);
    check(d.set.quality() == Quality::Ultra && !d.had(PauseDo::Settings), "at the best there is nothing better");
    d.key(&PauseInput::left);
    check(d.set.quality() == Quality::High && d.had(PauseDo::Settings), "a step down is told to the game");
    d.key(&PauseInput::back);
    Settings kept;
    std::string error;
    check(d.menu.page() == PausePage::Root && kept.load(d.menu.settingsPath.c_str(), error) && kept.quality() == Quality::High, "and is on the disk once the page is left");

    d.show(PauseItem::Controls);
    const int jump = keyByName("jump");
    for (int k = 0; k < 60; ++k) {
        const PauseLayout L = d.menu.layout(d.ui, d.w, d.h);
        if (L.rows[(size_t)d.menu.row()].kind == RowKind::Key && L.rows[(size_t)d.menu.row()].ref == jump) break;
        d.key(&PauseInput::below);
    }
    d.key(&PauseInput::enter);
    d.press(VK_NUMPAD0);
    check(d.set.key(jump) == VK_NUMPAD0 && d.menu.asking() == PauseAsk::None, "a key is changed by pressing the new one");
    d.key(&PauseInput::enter);
    d.press('F');
    const bool asked = d.menu.asking() == PauseAsk::KeyClash;
    d.key(&PauseInput::enter);
    check(asked && d.set.key(jump) == 'F' && d.set.key(keyByName("use")) == VK_NUMPAD0, "a taken one is asked about, then exchanged");
    d.key(&PauseInput::enter);
    d.key(&PauseInput::back);
    check(d.menu.asking() == PauseAsk::None && d.menu.isOpen() && d.set.key(jump) == 'F', "Esc leaves the question, not the menu");
}

static void slots() {
    std::printf("[slots in the menu]\n");
    Desk d;
    d.show(PauseItem::Save);
    d.key(&PauseInput::below);
    d.key(&PauseInput::enter);
    check(d.slots.slot(2).sound && d.slots.slot(2).extra.place == "Broadway" && d.menu.asking() == PauseAsk::None, "an empty slot is filled at once");
    d.key(&PauseInput::up);
    d.key(&PauseInput::enter);
    d.key(&PauseInput::enter);
    check(d.slots.slot(1).extra.place == "Hamilton Green", "Enter twice does not write over a day");
    d.key(&PauseInput::enter); d.key(&PauseInput::left); d.key(&PauseInput::enter);
    check(d.slots.slot(1).extra.place == "Broadway", "a yes does");
    d.key(&PauseInput::right);
    const bool on = d.menu.onErase();
    d.key(&PauseInput::enter); d.key(&PauseInput::left); d.key(&PauseInput::enter);
    check(on && !d.slots.slot(1).used, "the button beside it deletes, by the keys");
    for (const PauseHit& hit : d.menu.layout(d.ui, d.w, d.h).hits) if (hit.kind == HitKind::Erase && d.menu.layout(d.ui, d.w, d.h).rows[(size_t)hit.ref].ref == 2) { d.click(hit.box); break; }
    const bool asks = d.menu.asking() == PauseAsk::Erase;
    d.click(d.menu.layout(d.ui, d.w, d.h).hits[0].box);
    check(asks && !d.slots.slot(2).used, "and by the mouse");
    d.menu.moment.noSave = L"Not while the police are after you.";
    d.key(&PauseInput::enter);
    d.draw();
    check(!d.slots.slot(1).used && uitest::look(d.ui, d.w, d.h).says(L"Not while the police"), "when saving is not possible it says why");

    d.show(PauseItem::Load);
    const PauseLayout L = d.menu.layout(d.ui, d.w, d.h);
    int damagedRow = -1;
    for (int i = 0; i < (int)L.rows.size(); ++i) if (L.rows[(size_t)i].ref == 4) damagedRow = i;
    check(L.rows[0].ref == 0 && damagedRow >= 0 && !L.rows[(size_t)damagedRow].able && L.rows.size() == 4, "the newest first, the damaged one listed, the old single save too", (double)L.rows.size());
    while (d.menu.row() != damagedRow) d.key(&PauseInput::below);
    d.key(&PauseInput::enter);
    check(d.menu.asking() == PauseAsk::None && !d.had(PauseDo::Load), "a damaged one cannot be loaded");
    while (d.menu.row() != 0) d.key(&PauseInput::below);
    d.key(&PauseInput::enter);
    d.key(&PauseInput::enter);
    bool right = false;
    for (const PauseEvent& e : d.events) right = right || (e.what == PauseDo::Load && e.slot == 0);
    check(right && !d.menu.isOpen(), "loading is asked, told, and the menu goes");
}

static void owns() {
    std::printf("[whose press it is]\n");
    Desk d;
    PauseInput esc = d.blank();
    esc.back = esc.held = true;
    d.menu.open();
    d.step(esc);
    check(d.menu.isOpen(), "the press that opened it does not close it");
    d.wait(20);
    d.step(esc);
    check(!d.menu.isOpen() && d.had(PauseDo::Resume) && d.menu.visible(), "the next one does, softly");
    PauseInput held = d.blank();
    held.held = true;
    for (int i = 0; i < 60; ++i) d.step(held);
    const bool still = d.menu.owns() && !d.menu.visible();
    d.wait(1);
    check(still && !d.menu.owns(), "the game gets nothing until the key is let go");

    d.events.clear();
    d.menu.open();
    d.wait(20);
    d.click(d.menu.layout(d.ui, d.w, d.h).items[(int)PauseItem::Map]);
    check(d.events.size() == 2 && d.events[0].what == PauseDo::Resume && d.events[1].what == PauseDo::Map, "the map: closed, and then the map", (double)d.events.size());

    d.show(PauseItem::Quit);
    d.key(&PauseInput::enter);
    check(d.menu.isOpen() && !d.had(PauseDo::Quit), "Enter twice does not quit");
    d.key(&PauseInput::enter); d.key(&PauseInput::right); d.key(&PauseInput::enter);
    check(d.had(PauseDo::Quit), "a yes does");

    d.show(PauseItem::Journal);
    d.key(&PauseInput::pageOn);
    d.key(&PauseInput::enter);
    check(d.events.size() == 1 && d.events[0].what == PauseDo::Marker && d.events[0].at.x == 70, "a place found can be marked on the map", (double)d.events.size());

    // A cat on the keyboard and the mouse, for a while.
    uint32_t seed = 77;
    auto rnd = [&](int n) { seed = seed * 1664525u + 1013904223u; return (int)((seed >> 8) % (uint32_t)n); };
    int pages = 0;
    bool sane = true;
    for (int i = 0; i < 60000; ++i) {
        if (!d.menu.isOpen()) d.menu.open((PauseItem)rnd(2));
        PauseInput in = d.blank();
        in.mouseX = (float)rnd((int)d.w); in.mouseY = (float)rnd((int)d.h);
        in.clicked = !rnd(5); in.down = in.clicked || !rnd(3);
        in.up = !rnd(6); in.below = !rnd(4); in.left = !rnd(6); in.right = !rnd(6); in.enter = !rnd(8); in.back = !rnd(40); in.remove = !rnd(30);
        in.pageOn = !rnd(20); in.wheel = rnd(9) ? 0.0f : (float)(rnd(3) - 1);
        if (!rnd(9)) in.key = rnd(256);
        d.step(in);
        pages |= 1 << (int)d.menu.page();
        if (i % 97 == 0) { d.draw(); sane = sane && uitest::look(d.ui, d.w, d.h).outside == 0; }
        for (int k = 0; k < kOpts; ++k) sane = sane && d.set.get((Opt)k) >= optDef((Opt)k).lo && d.set.get((Opt)k) <= optDef((Opt)k).hi;
        if (i % 500 == 0) d.size(d.w, d.h, 1);
    }
    check(sane && pages == 31, "sixty thousand wild presses", pages);
}

static void notices() {
    std::printf("[notices and hints]\n");
    bool fine = true, apart = true;
    for (int text = 0; text < 4; ++text)
        for (const Screen& sc : kScreens)
            for (int i = 0; i < hintCount(); ++i) {
                Settings set;
                set.set(Opt::TextSize, (float)text);
                DevUI ui;
                uitest::prepare(ui, set.overlayScale(sc.display, (int)sc.w, (int)sc.h));
                Hints hints;
                std::string all = "person-hints 1\n";
                for (int k = 0; k < hintCount(); ++k) if (k != i) all += std::string("hint ") + hintDef(k).key + "\n";
                hints.fromText(all);
                // Whatever makes this one useful.
                PlayFeed f;
                f.dt = 0.1f;
                f.nearCar = f.nearBusStop = f.nearStation = f.nearShop = f.nearWater = f.nearHospital = f.nearGarage = f.nearTalk = f.nearLedge = f.nearTrouble = true;
                f.armed = f.emptyGun = f.phoneRings = f.carHurt = true; f.stars = 1; f.health = 20;
                float shown = 0;
                for (int k = 0; k < 90 * 7 && hints.current(shown) < 0; ++k) { f.travel = (Travel)(k / 90 % 6); f.marker = k % 90 > 70; f.speedKmh = k % 90 < 20 ? 0.0f : 30.0f; hints.update(f, true, 7); }
                for (int k = 0; k < 5; ++k) hints.update(f, true, 7);
                Journal j;
                const GoalDef& g = goalDef(i % goalCount());
                j.say((ToastKind)(i % 3), g.title, g.text);
                for (int k = 0; k < 10; ++k) j.updateToasts(0.1f, 7, false);
                DevUIInput none;
                ui.begin((int)sc.w, (int)sc.h, none);
                drawNotices(ui, sc.w, sc.h, set, j, hints);
                ui.end();
                const uitest::Look l = uitest::look(ui, sc.w, sc.h);
                const bool here = hints.current(shown) == i && l.says(hintDef(i).title) && l.says(g.title);
                if (!(here && l.fine()) && fine) std::printf("        %s: %ls\n", hintDef(i).key, l.where.c_str());
                fine = fine && here && l.fine();
                // Clear of the money above and the ammunition below.
                for (const uitest::Line& t : l.lines) apart = apart && t.y > 18.0f * ui.scale() + 2 * ui.lineHeight() && t.y < sc.h - 18.0f * ui.scale() - 2 * ui.lineHeight() && t.x > 0.6f * sc.w;
            }
    check(fine, "each hint and a notice at once, on every screen", hintCount());
    check(apart, "clear of the money and the ammunition");
}

static void pictures() {
    auto shot = [](Desk& d, const char* name) {
        d.draw();
        uitest::writeBmp(d.ui, (int)d.w, (int)d.h, (kDir + "/" + name + ".bmp").c_str());
    };
    Desk d;
    d.show(PauseItem::Resume); shot(d, "root");
    d.show(PauseItem::Settings); d.key(&PauseInput::below); d.key(&PauseInput::below); shot(d, "display");
    d.show(PauseItem::Controls); for (int i = 0; i < 6; ++i) d.key(&PauseInput::below); shot(d, "controls");
    d.key(&PauseInput::enter); d.press('E'); shot(d, "clash");
    d.show(PauseItem::Journal); shot(d, "journal0");
    for (int t = 1; t < 4; ++t) { d.key(&PauseInput::pageOn); shot(d, ("journal" + std::to_string(t)).c_str()); }
    d.show(PauseItem::Load); shot(d, "load");
    d.show(PauseItem::Save); d.key(&PauseInput::enter); shot(d, "overwrite");
    Desk big;
    big.set.set(Opt::TextSize, 3); big.set.set(Opt::HighContrast, 1); big.set.set(Opt::Palette, 1);
    big.size(1280, 720, 1);
    big.show(PauseItem::Settings); for (int i = 0; i < 5; ++i) big.key(&PauseInput::pageOn); shot(big, "largest");
    Desk wide;
    wide.size(3440, 1440, 1.5f);
    wide.show(PauseItem::Save); shot(wide, "wide");
    PlayFeed f;
    f.dt = 0.1f; f.nearBusStop = true;
    Hints h;
    for (int i = 0; i < 60; ++i) h.update(f, true, 7);
    Journal j;
    j.say(ToastKind::Place, L"Hamilton Green", L"Found 3 of 9");
    for (int i = 0; i < 10; ++i) j.updateToasts(0.1f, 7, false);
    DevUIInput none;
    d.ui.begin(1280, 720, none);
    drawNotices(d.ui, 1280, 720, d.set, j, h);
    d.ui.end();
    uitest::writeBmp(d.ui, 1280, 720, (kDir + "/notices.bmp").c_str());
}

int main(int argc, char** argv) {
    everyScreen(); hands(); slots(); owns(); notices();
    if (argc > 1 && std::strcmp(argv[1], "pictures") == 0) pictures();
    std::printf("\n%s (%d failed)\n", g_failed ? "FAILED" : "all good", g_failed);
    return g_failed ? 1 : 0;
}
