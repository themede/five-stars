// =============================================================================
//  pause_menu.cpp - can the player move the keys, and are they still moved
//                   after a restart?
//
//  The key map is driven directly and through the menu's own rows, clicked
//  where the layout says they are. No window and no GPU.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /I%VULKAN_SDK%\Include tests\pause_menu.cpp
//        src\game\PauseMenu.cpp src\render\DevUI.cpp src\render\ShaderUtil.cpp
//        src\gpu\Gfx.cpp src\gpu\Vk.cpp /Fobuild\tobj\ /Fe:build\pause_menu.exe
//        user32.lib gdi32.lib
// =============================================================================
#include <cstdio>
#include "../src/game/PauseMenu.h"

using namespace pm;

static int g_fail = 0;
static void check(bool ok, const char* what) {
    std::printf("  %s  %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok) ++g_fail;
}
static int action(const char* id) {
    for (int i = 0; i < kKeyActionCount; ++i) if (!std::strcmp(kKeyActions[i].id, id)) return i;
    return -1;
}
static bool distinct(const KeyMap& m) {
    for (int i = 0; i < kKeyActionCount; ++i)
        for (int j = 0; j < i; ++j) if (m.keyOf(i) == m.keyOf(j)) return false;
    return true;
}
static const char* kFile = "pause_menu_test.txt";
static void write(const char* text) { FILE* f = nullptr; if (!fopen_s(&f, kFile, "wb") && f) { std::fputs(text, f); std::fclose(f); } }

int main() {
    std::printf("the key map\n");
    KeyMap m;
    bool same = true;
    for (int i = 1; i < 256; ++i) same = same && m.physical(i) == i;
    check(same && distinct(m), "untouched, every key is itself");
    check(m.assign(action("run"), 'N') == action("run"), "a key no action uses is simply taken");
    check(m.physical(VK_SHIFT) == 'N', "running is on N");
    check(m.physical('N') == 0, "and N no longer turns the clock on");
    check(m.assign(action("forward"), 'R') == action("reload"), "a key in use is swapped");
    check(m.physical('W') == 'R' && m.physical('R') == 'W', "each has the other's");
    check(distinct(m), "no two actions share a key");
    check(m.assign(action("run"), VK_SHIFT) == action("run") && m.physical('N') == 'N', "taken off N, the shortcut is back");
    check(m.assign(0, VK_ESCAPE) < 0 && m.assign(0, VK_F5) < 0 && m.assign(0, VK_OEM_3) < 0 && m.physical('W') == 'R',
          "Escape, F5 and ` are refused and nothing moves");
    check(m.assign(action("jump"), VK_XBUTTON1) >= 0, "a side button of the mouse will do");

    std::printf("the language\n");
    {
        const Lang was = language();
        language() = Lang::English;
        check(tr(L"Продолжить") == L"Continue" && tr(L"get in") == L"get in", "menus turn English, play text is English already");
        check(tr(L"72%, 3.5 мм") == L"72%, 3.5 mm" && tr(L"сутки за 1440 с") == L"a day in 1440 s", "numbers come through");
        check(tr(L"Сохранено  ·  Бежать  →  Пробел") == L"Saved  ·  Run  →  Space", "a line in parts, word by word");
        check(tr(L"нет такой строки 7") == L"нет такой строки 7" && tr(L"").empty(), "what is in no table stays");
        check(tr(KeyMap::keyName(200)) != KeyMap::keyName(200) || KeyMap::keyName(200).find(L"Клавиша") != 0, "a key without a name");
        language() = Lang::Russian;
        check(tr(L"F  get in") == L"F  сесть в машину" && tr(L"Продолжить") == L"Продолжить", "and Russian");
        check(tr(L"M9  single  12 | 90") == L"M9  одиночный  12 | 90", "the ammunition line");
        language() = was;
    }

    std::printf("the file\n");
    m.mouseSpeed = 1.5f; m.invertY = true; m.language = 0;
    check(m.save(kFile), "written");
    KeyMap r;
    check(r.load(kFile), "read");
    bool equal = r.mouseSpeed == 1.5f && r.invertY && r.language == 0;
    for (int i = 0; i < kKeyActionCount; ++i) equal = equal && r.keyOf(i) == m.keyOf(i);
    check(equal, "and it is the same map");
    write("person-controls 1\nforward 27\nback 82\nleft 82\nmouse 900\nmouse nan\nnonsense 5\nrun\nright -4\n");
    check(r.load(kFile) && distinct(r) && r.keyOf(action("forward")) == 'W' && r.mouseSpeed <= KeyMap::kFastest,
          "a damaged file never leaves two actions on a key, or one on Escape");
    write("something else\nforward 82\n");
    check(!r.load(kFile) && r.isDefault(), "a file that is not ours changes nothing");
    std::remove(kFile);
    check(!r.load(kFile) && r.isDefault(), "no file: the usual keys");

    std::printf("what the screen says\n");
    r.assign(action("car"), 'K'); r.assign(action("use"), VK_SPACE);
    check(r.prompt(L"F  get in") == L"K  get in", "F  get in");
    check(r.prompt(L"E / Q  reply") == L"Пробел / Q  reply", "E / Q  reply");
    r.assign(action("taxiskip"), 'Y');
    check(r.prompt(L"$4.00  Pier  H  skip $9.00") == L"$4.00  Pier  Y  skip $9.00", "the skip in a cab");
    check(r.prompt(L"Fast food") == L"Fast food" && r.prompt(L"").empty(), "words are left alone");

    std::printf("the menu\n");
    DevUI ui;
    ui.initHeadless();
    PauseMenu menu;
    PauseRequest ask;
    KeyMap k;
    menu.open(1);
    DevUIInput in;
    auto frame = [&](float x, float y, bool click) {
        in = DevUIInput(); in.mouseX = x; in.mouseY = y; in.mouseDown = in.mouseClicked = click;
        ui.begin(1280, 720, in);
        menu.build(ui, 1280, 720, k, kFile, false, ask);
        ui.end();
    };
    frame(-1, -1, false); frame(-1, -1, false);
    check(ui.scrollRange() > 0.0f, "the list is longer than the screen and scrolls");
    // Click down the page until a row of it asks for a key.
    float hitY = 0.0f;
    const DevUI::Rect v = ui.viewport();
    for (float y = v.y + 4.0f; y < v.y + v.h && !menu.waiting(); y += 6.0f) {
        frame(v.x + v.w * 0.9f, y, true); hitY = y; frame(-1, -1, false);
    }
    check(menu.waitingFor() == action("forward"), "clicking the first row asks for the key of 'forward'");
    menu.takeKey(VK_F3, k, kFile);
    check(menu.waiting(), "a key that cannot be used: still asking");
    menu.takeKey(VK_ESCAPE, k, kFile);
    check(!menu.waiting() && k.physical('W') == 'W', "Escape: left as it was");     // the sweep did touch the mouse rows
    frame(v.x + v.w * 0.9f, hitY, true); frame(-1, -1, false);
    menu.takeKey('S', k, kFile);
    check(k.physical('W') == 'S' && k.physical('S') == 'W', "S goes forward, and back takes W");
    KeyMap after;
    check(after.load(kFile) && after.physical('W') == 'S', "already on the disk, nothing to press");
    std::remove(kFile);
    check(!ask.quit && !ask.resume && !ask.save, "and nothing else was asked for");

    menu.open(0);
    frame(-1, -1, false); frame(-1, -1, false);
    const DevUI::Rect p = ui.viewport();
    for (float y = p.y + 4.0f; y < p.y + p.h && !ask.resume; y += 6.0f) { frame(p.x + p.w * 0.5f, y, true); frame(-1, -1, false); }
    check(ask.resume && !ask.quit, "the first button is 'go on'");

    // The language: the right half is Russian, the left English.
    language() = Lang::English;
    k.reset(); k.language = -1;
    auto pick = [&](float across, Lang want) {
        menu.open(2);
        frame(-1, -1, false); frame(-1, -1, false);
        const DevUI::Rect q = ui.viewport();
        for (float y = q.y + 4.0f; y < q.y + 80.0f && language() != want; y += 6.0f) { frame(q.x + q.w * across, y, true); frame(-1, -1, false); }
        KeyMap disk;
        return language() == want && disk.load(kFile) && disk.language == (int)want;
    };
    check(pick(0.75f, Lang::Russian), "Russian at a click, and on the disk");
    k.reset();
    check(k.language == 1, "the default keys do not take the language away");
    check(pick(0.25f, Lang::English), "and English again");
    std::remove(kFile);

    std::printf(g_fail ? "FAILED (%d)\n" : "all good\n", g_fail);
    return g_fail ? 1 : 0;
}
