// ui_look.cpp - pictures of the game's screens without the game. See ui_picture.h and docs/ui.md.
//   build_test/ui_look/ui_look.exe [what] [street.png] [w] [h] [out folder] [en|ru]
// what: parts, foot, armed, drive, down, or a page of the menu: root, display, game, hud, sound,
// controls, comfort, journal0..3, save, load, quit, key; or before the game: start, first (no saves),
// new, host, visit, startload, startset, loading.
#include "ui_picture.h"
#include <cstdio>
#include <cstring>
#include <ctime>
#include <filesystem>
#include "../src/core/Lang.h"
#include "../src/game/Hud.h"
#include "../src/game/Look.h"
#include "../src/game/Minimap.h"
#include "../src/game/PauseMenu.h"
#include "../src/game/StartMenu.h"
#include "../src/world/NewYork.h"
#include "../src/world/Roads.h"
using namespace pm;

namespace {
void parts(DevUI& ui, int w, int h) {
    look::Pen p(ui);
    using look::Box;
    const float s = p.s;
    float y = 20 * s;
    const UiFont faces[] = { UiFont::Display, UiFont::Figure, UiFont::Head, UiFont::TextStrong, UiFont::Text, UiFont::Caption };
    for (UiFont f : faces) { p.text(f, 20 * s, y, L"Third Avenue, 13:05  $1,250  \u0422\u0440\u0435\u0442\u044C\u044F \u0430\u0432\u0435\u043D\u044E", look::kInk, look::kOnStreet); y += p.line(f) * 1.2f; }
    const float k = p.markSize() + 12 * s;
    for (int i = 0; i < uimark::kCount; ++i) p.mark((wchar_t)(uimark::kFirst + i), 20 * s + (i % 25) * k, y + (i / 25) * k, look::kInk, false, look::kOnStreet);
    y += 2 * k + 10 * s;
    for (int i = 0; i < 12; ++i) p.mark((wchar_t)(uimark::TurnLeft + i), 20 * s + i * (p.markSize(true) + 12 * s), y, look::kLamp, true, look::kOnStreet);
    y += p.markSize(true) + 16 * s;
    p.prompt(20 * s, y, look::promptOf(L"F  take the boat  E / Q  next one"), look::kInk);
    const Box g{ w - 380 * s, 60 * s, 360 * s, 300 * s };
    p.glass(g);
    p.text(UiFont::Head, g.x + 20 * s, g.y + 16 * s, L"Picture", look::kInk);
    p.lampRow({ g.x + 10 * s, g.y + 54 * s, g.w - 20 * s, 36 * s }, 1.0f);
    p.text(UiFont::Text, g.x + 24 * s, g.y + 63 * s, L"Quality of the picture", look::kInk);
    p.toggle({ g.x + 290 * s, g.y + 62 * s, 38 * s, 20 * s }, 1.0f, true);
    p.toggle({ g.x + 290 * s, g.y + 102 * s, 38 * s, 20 * s }, 0.0f, false);
    p.slider({ g.x + 160 * s, g.y + 134 * s, 160 * s, 24 * s }, 0.6f, 0.5f, true);
    p.slider({ g.x + 160 * s, g.y + 164 * s, 160 * s, 24 * s }, 0.3f, 0.5f, false);
    const std::wstring note = L"Press \x01" L"J\x02 to call a cab. With a marker on the map it goes straight there, and with none it asks you where to.";
    p.draw(p.flow(UiFont::Text, note, g.w - 40 * s), g.x + 20 * s, g.y + 196 * s, look::kSoft);
    p.meter({ 20 * s, h - 40 * s, 170 * s, 5 * s }, 0.7f, look::kInk, 1.0f);
    p.meter({ 20 * s, h - 28 * s, 170 * s, 5 * s }, 0.2f, look::kBad, 1.0f);
}

// The menu two days into a game.
void menuPage(DevUI& ui, int w, int h, const std::string& what) {
    const std::string dir = "build_test/ui_look/menu";
    std::filesystem::create_directories(dir);
    Settings set; SaveSlots slots; Journal journal; PauseMenu menu;
    slots.open(dir + "/saves", dir + "/person.sav");
    journal.setDistrict("New York", { { "Midtown", Vec3(70, 0, -200), 0 }, { "Hamilton Green", Vec3(-195, 0, 560), 1 }, { "Rock Island", Vec3(1480, 0, 400), 1 },
                                      { "Riverfront Walk", Vec3(752, 0, -120), 2 }, { "Alphabet Yards", Vec3(430, 0, -800), 0 } });
    journal.fromText("person-journal 1\nstat played 98765\nstat walked 41000\nstat driven 188000\nstat bytrain 9100\nstat bybus 3000\nstat bycab 2500\nstat swum 130\n"
                     "stat highest 64\nstat topspeed 187\nstat mostmoney 12850\nstat night 700\nstat trains 7\nstat cabs 2\nstat moststars 3\nstat starslost 2\n"
                     "place 300 New York|Midtown\nplace 4000 New York|Hamilton Green\n");
    for (int i = 0; i < noteCount(); i += 2) journal.learn(noteDef(i).key);
    std::string error;
    WorldSave v; v.newYork = true; v.clockHours = 21.5f;
    SlotExtra x; x.money = 750; x.played = 98000; x.when = (int64_t)std::time(nullptr) - 20000;
    x.place = "Hamilton Green"; slots.write(1, v, x, error);
    x.place = "Riverfront Walk"; x.when -= 90000; x.money = 12340; slots.write(3, v, x, error);
    slots.refresh();
    menu.settings = &set; menu.slots = &slots; menu.journal = &journal; menu.settingsPath = dir + "/settings.txt";
    menu.moment.place = L"Third Avenue"; menu.moment.district = L"New York"; menu.moment.hour = 13.1f; menu.moment.money = 750;
    PauseItem at = PauseItem::Resume;
    int tabs = 0, down = 0;
    const char* pages[] = { "display", "game", "hud", "sound", "controls", "comfort" };
    for (int i = 0; i < 6; ++i) if (what == pages[i]) { at = PauseItem::Settings; tabs = i; down = 2; }
    if (what.compare(0, 7, "journal") == 0) { at = PauseItem::Journal; tabs = what.size() > 7 ? what[7] - '0' : 0; }
    if (what == "save") at = PauseItem::Save;
    if (what == "load") at = PauseItem::Load;
    if (what == "quit") at = PauseItem::Quit;
    if (what == "key") { at = PauseItem::Controls; down = 3; }
    PauseInput none; none.w = (float)w; none.h = (float)h; none.mouseX = none.mouseY = -1;
    auto press = [&](bool PauseInput::*k) { PauseInput in = none; in.*k = true; menu.update(in, ui); menu.update(none, ui); };
    menu.open(at);
    for (int i = 0; i < 40; ++i) menu.update(none, ui);
    for (int i = 0; i < tabs; ++i) press(&PauseInput::pageOn);
    for (int i = 0; i < down; ++i) press(&PauseInput::below);
    if (what == "key") press(&PauseInput::enter);
    menu.draw(ui, (float)w, (float)h);
}

// Before there is a city.
bool startPage(DevUI& ui, int w, int h, const std::string& what) {
    const std::string dir = "build_test/ui_look/start";
    std::filesystem::create_directories(dir);
    Settings set; SaveSlots slots;
    if (what == "loading") { drawLoading(ui, (float)w, (float)h, set, 0, L"Raising the blocks", 0.52f, 2); return true; }
    const bool first = what == "first";
    slots.open(dir + (first ? "/none" : "/saves"), dir + "/person.sav");
    std::string error;
    WorldSave v; v.newYork = true; v.clockHours = 21.5f;
    SlotExtra x; x.money = 750; x.played = 98000; x.when = (int64_t)std::time(nullptr) - 20000;
    x.place = "Hamilton Green"; if (!first) slots.write(1, v, x, error);
    x.place = "Riverfront Walk"; x.when -= 90000; x.money = 12340; if (!first) slots.write(3, v, x, error);
    slots.refresh();
    StartMenu menu;
    menu.settings = &set; menu.slots = &slots; menu.settingsPath = dir + "/settings.txt";
    if (what == "host") menu.mode = StartMode::Host;
    else if (what == "visit") menu.mode = StartMode::Visit;
    else if (what != "start" && what != "new" && what != "startload" && what != "startset" && !first) return false;
    menu.open();
    PauseInput none; none.w = (float)w; none.h = (float)h; none.mouseX = none.mouseY = -1;
    menu.update(none, ui);
    if (what == "new") menu.show(StartItem::New);
    if (what == "startload") menu.show(StartItem::Load);
    if (what == "startset") menu.show(StartItem::Settings);
    for (int i = 0; i < 80; ++i) menu.update(none, ui);
    menu.draw(ui, (float)w, (float)h);
    return true;
}

// The screen during play, with the small map over the real streets.
void play(DevUI& ui, int w, int h, const std::string& what) {
    Hud hud; HudFeed f;
    f.screenW = w; f.screenH = h; f.dt = 0.05f;
    f.moneyOn = true; f.money = 1250; f.calm = false;
    f.placeName = "Third Avenue"; f.district = "New York"; f.clockHours = 13.1f;
    const float side = 190.0f * ui.scale();
    f.mapSide = side;
    const bool drive = what == "drive", armed = what == "armed";
    if (what == "foot") { f.nearDoor = true; f.doorDist = 0.6f; }
    if (armed) { f.armed = f.aiming = true; f.ads = 0.6f; f.ammo = 11; f.reserve = 48; f.weaponName = "Pistol"; f.modeName = "single"; f.health = 42; f.wantedStars = 3; f.wantedSeen = true; }
    if (drive) { f.driving = true; f.speedKmh = 64; f.gear = 3; f.rpm = 4200; f.absLit = true; f.navOn = true; f.navLeft = 1240; f.turnDistance = 120; f.turnSide = 1; f.turnOnto = "East 23rd Street"; }
    if (what == "down") { f.health = 0; f.wantedWasted = true; }
    for (int i = 0; i < 40; ++i) hud.update(f);
    hud.paint(ui);
    static NewYork* nyc = nullptr;
    static RoadNet roads;
    static CityMap map;
    if (!nyc) {
        nyc = new NewYork();
        NewYork::layRoads(roads);
        nyc->build(roads);
        for (const NyRect& r : NewYork::land()) map.addArea({ r.x0, r.z0, r.x1, r.z1, MapAreaKind::Land });
        for (const NyBlock* b : nyc->allBlocks()) map.addArea({ b->x0, b->z0, b->x1, b->z1, b->zone == NyZone::Park ? MapAreaKind::Park : MapAreaKind::Yard });
        for (const NyBlock* b : nyc->allBlocks())
            for (const CityFacade& c : b->facades)
                if (!c.upper) map.addArea({ c.center.x - c.half.x, c.center.z - c.half.z, c.center.x + c.half.x, c.center.z + c.half.z, c.half.y > 17.0f ? MapAreaKind::Tall : MapAreaKind::Block });
    }
    Minimap mini;
    mini.setRoads(&roads); mini.setGround(&map.areas());
    mini.settings.fog = false; mini.settings.classes = true;
    mini.settings.range = drive ? 220.0f : 105.0f;
    mini.setView(Vec3(0, 0, 0), drive ? 0.5f : -0.35f);
    const std::vector<Vec3> way = { Vec3(0, 0, 0), Vec3(0, 0, 80), Vec3(150, 0, 80), Vec3(150, 0, 400) };
    const Vec3 end(150, 0, 400);
    if (drive) mini.setRoute(&way, &end);
    mini.addMark(MapMarkKind::You, Vec3(0, 0, 0), drive ? 0.0f : 0.5f);
    mini.addMark(MapMarkKind::Car, Vec3(22, 0, 18), 0.0f);
    for (int i = 0; i < 9; ++i) mini.addMark(MapMarkKind::Traffic, Vec3((float)(i % 3) * 6 - 6, 0, (float)i * 17 - 70), 0.0f);
    if (armed) { mini.addMark(MapMarkKind::Cop, Vec3(-30, 0, 40), 0.0f); mini.addMark(MapMarkKind::Cop, Vec3(12, 0, -50), 0.0f); }
    mini.draw(ui, 18.0f * ui.scale(), (float)h - 33.0f * ui.scale() - side, side);
}
}

int main(int n, char** a) {
    const std::string what = n > 1 ? a[1] : "parts", street = n > 2 ? a[2] : "", to = n > 5 ? a[5] : "build_test/ui_look";
    const int w = n > 3 ? atoi(a[3]) : 1440, h = n > 4 ? atoi(a[4]) : 810;
    language() = n > 6 && !std::strcmp(a[6], "ru") ? Lang::Russian : Lang::English;
    DevUI ui;
    if (!ui.initMeasured((float)h / 800.0f)) { printf("no fonts\n"); return 1; }
    const uipic::Picture back = uipic::fitted(uipic::load(street), w, h);
    ui.begin(w, h, DevUIInput());
    if (what == "parts") parts(ui, w, h);
    else if (what == "foot" || what == "armed" || what == "drive" || what == "down") play(ui, w, h, what);
    else if (!startPage(ui, w, h, what)) menuPage(ui, w, h, what);
    ui.end();
    const std::string out = to + "/" + what + (n > 6 ? std::string("_") + a[6] : std::string()) + ".png";
    const bool ok = uipic::save(uipic::draw(ui, back), out);
    printf("%s %s, atlas %d x %d\n", ok ? "wrote" : "FAILED to write", out.c_str(), ui.m_coverW, ui.m_coverH);
    return ok ? 0 : 1;
}
