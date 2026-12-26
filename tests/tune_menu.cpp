// =============================================================================
//  tune_menu.cpp - buying parts: the rules, the page under the keys, the save.
//
//  Build: as tests/vehicle_entry.cpp, against the objects of the game but main's.
// =============================================================================
#include <cstdio>
#include <string>
#include "../src/game/Save.h"
#include "../src/game/Settings.h"
#include "../src/game/TuneMenu.h"

using namespace pm;

static int g_fail = 0;
static void check(bool ok, const char* what) {
    std::printf("  %s  %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok) ++g_fail;
}

int main() {
    const CarSetup stock = carSetup(CarKind::Hatchback);
    TuneSet p;
    int cash = 750;
    const int first = tunePrice(stock, TunePart::Engine, 1);

    std::printf("[the rules]\n");
    TuneMenu::Act a = TuneMenu::step(stock, p, TunePart::Engine, 1, cash);
    check(a.changed && a.cash == -first && p.on.at(TunePart::Engine) == 1 && p.owned.at(TunePart::Engine) == 1, "a step is bought and fitted");
    check(first <= cash, "somebody new can pay for a first step");
    a = TuneMenu::step(stock, p, TunePart::Engine, 1, 5);
    check(!a.changed && a.cash == 0 && p.on.at(TunePart::Engine) == 1, "no money, no part");
    a = TuneMenu::step(stock, p, TunePart::Engine, -1, 0);
    check(a.changed && a.cash == 0 && p.on.stock() && p.owned.at(TunePart::Engine) == 1, "taken out, and still one's own");
    a = TuneMenu::step(stock, p, TunePart::Engine, 1, 0);
    check(a.changed && a.cash == 0 && p.on.at(TunePart::Engine) == 1, "put back for nothing");
    a = TuneMenu::step(stock, p, TunePart::Tyres, -1, cash);
    check(!a.changed, "nothing below the factory's");
    for (int i = 0; i < 5; ++i) TuneMenu::step(stock, p, TunePart::Engine, 1, 100000);
    check(p.on.at(TunePart::Engine) == kTuneSteps, "nothing above the third step");

    std::printf("[the page]\n");
    DevUI ui;                                    // without a renderer: sizes only
    TuneMenu m;
    TuneSet q;
    m.open("Hatchback", stock);
    DevUIInput none, down, enter, left;
    down.navDown = true; enter.navActivate = true; left.navLeft = true;
    m.update(down, 0.016f, q, cash, 1920, 1080, ui);
    check(m.selected() == 1, "down goes to the next part");
    const TuneMenu::Act buy = m.update(enter, 0.016f, q, cash, 1920, 1080, ui);
    check(buy.changed && buy.cash < 0 && q.on.at(TunePart::Gearbox) == 1, "enter buys the step of the chosen part");
    const TuneMenu::Act out = m.update(left, 0.016f, q, cash, 1920, 1080, ui);
    check(out.changed && out.cash == 0 && q.on.stock() && q.owned.at(TunePart::Gearbox) == 1, "left takes it out");
    for (int i = 0; i < kTuneParts - 1; ++i) m.update(down, 0.016f, q, cash, 1920, 1080, ui);
    check(m.selected() == 0, "round to the first again");
    m.settle(q);
    m.close();
    check(!m.isOpen() && !m.update(enter, 0.016f, q, cash, 1920, 1080, ui).changed, "a closed page takes nothing");

    std::printf("[the save]\n");
    WorldSave s, r;
    s.parts.push_back("0  " + p.text());
    std::string error;
    const char* path = "build/tobj/tune_menu.sav";
    check(saveWorld(path, s, error) && loadWorld(path, r, error) && r.parts.size() == 1, "written and read");
    TuneSet back;
    check(!r.parts.empty() && back.read(r.parts[0].c_str() + 1) && back.on == p.on && back.owned == p.owned, "the same parts");
    check(!back.read(" 3 3 3 3 3 3  0 0 0 0 0 0") && back.on.stock(), "what was never bought is not fitted");
    std::remove(path);

    check(keyByName("parts") >= 0 && keyDef(keyByName("parts")).vk == '7', "the key can be changed in the settings");
    std::printf(g_fail ? "%d FAILED\n" : "all passed\n", g_fail);
    return g_fail != 0;
}
