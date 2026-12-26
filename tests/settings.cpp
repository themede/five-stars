// The settings: every option can be changed, kept and read back, the keys never
// answer to two things, a damaged file does no harm, and every value has a field in
// the engine to go to (the templates are run against the real structs here).
//   build_ny\t.bat settings.cpp src\game\SaveSlots.cpp src\game\Save.cpp src\render\DevUI.cpp src\render\ShaderUtil.cpp src\gpu\Gfx.cpp src\gpu\Vk.cpp
#include "ui_raster.h"
#include "../src/core/Lang.h"
#include "../src/game/Hud.h"
#include "../src/game/Minimap.h"
#include "../src/game/SaveSlots.h"
#include "../src/game/Settings.h"
#include "../src/game/Wanted.h"
#include "../src/game/Wasted.h"
#include "../src/render/PostFX.h"
#include "../src/render/SSAO.h"
#include <ctime>
#include <filesystem>
#include <set>
using namespace pm;

static int g_failed = 0;
static void check(bool ok, const char* what, double got = 1.0) {
    std::printf("  %s  %-66s %.3f\n", ok ? "ok  " : "FAIL", what, got);
    g_failed += !ok;
}
static bool sameSettings(const Settings& a, const Settings& b) {
    for (int i = 0; i < kOpts; ++i) if (std::fabs(a.get((Opt)i) - b.get((Opt)i)) > 1e-4f) return false;
    for (int i = 0; i < keyCount(); ++i) if (a.key(i) != b.key(i)) return false;
    return true;
}
// No two actions on one key, and the map a rearrangement.
static bool keysSound(const Settings& s) {
    std::set<int> keys, map;
    for (int i = 0; i < keyCount(); ++i) {
        keys.insert(s.key(i));
        if (!keyName(s.key(i)) || s.physical(keyDef(i).vk) != s.key(i)) return false;
    }
    for (int i = 0; i < 256; ++i) map.insert(s.keyMap()[i]);
    return (int)keys.size() == keyCount() && map.size() == 256;
}

static void table() {
    std::printf("[the table]\n");
    bool order = true, words = true, grid = true, print = true, reach = true;
    std::set<std::string> names;
    for (int i = 0; i < kOpts; ++i) {
        const OptDef& d = optDef((Opt)i);
        order = order && (int)d.id == i;
        words = words && names.insert(d.key).second && *d.title && *d.help && (d.kind != OptKind::Choice || d.names);
        print = print && printable(std::wstring(d.title)) == d.title && printable(std::wstring(d.help)) == d.help;
        Settings s;
        s.set(d.id, d.def);
        grid = grid && s.get(d.id) == d.def && d.def >= d.lo && d.def <= d.hi;
        if (d.graded) for (float g : d.grade) { s.set(d.id, g); grid = grid && s.get(d.id) == g; }
        // From one end to the other in steps, and no further.
        s.set(d.id, d.lo);
        const int steps = (int)std::lround((d.hi - d.lo) / d.step);
        for (int k = 0; k < steps; ++k) { s.nudge(d.id, 1); print = print && printable(s.shown(d.id)) == s.shown(d.id); }
        reach = reach && std::fabs(s.get(d.id) - d.hi) < 1e-3f;
        s.nudge(d.id, 1);
        reach = reach && std::fabs(s.get(d.id) - (d.kind == OptKind::Slider ? d.hi : d.lo)) < 1e-3f;
        s.set(d.id, 1e9f); reach = reach && s.get(d.id) <= d.hi;
        s.set(d.id, std::nanf("")); reach = reach && std::isfinite(s.get(d.id));
    }
    check(order, "the rows stand in the order of their numbers", kOpts);
    check(words, "each has a name of its own, a title and a help line");
    check(print, "and nothing in them the font cannot print");
    check(grid, "defaults and presets are values that can be chosen");
    check(reach, "steps go from end to end, and never past them");

    Settings s;
    check(s.quality() == Quality::Ultra, "as it is made is the best there is", (double)s.quality());
    bool all = true;
    for (int q = 0; q < 4; ++q) { s.setQuality((Quality)q); all = all && s.quality() == (Quality)q; }
    check(all, "each preset is recognised for what it is");
    s.nudge(Opt::MotionBlur, 1);
    check(s.quality() == Quality::Custom || s.get(Opt::MotionBlur) == 60, "and a change makes it your own", (double)s.quality());
}

static void keys() {
    std::printf("[keys]\n");
    Settings s;
    check(keysSound(s), "every action has its own key");
    const int use = keyByName("use"), talk = keyByName("talk"), jump = keyByName("jump");
    int other = -1;
    check(s.canBind(use, 'E', &other) == KeyTake::Clash && other == talk, "a taken key is noticed, and by whom", other);
    s.bind(use, 'E');
    check(s.key(use) == 'E' && s.key(talk) == 'F' && keysSound(s), "taking it hands the old one over");
    check(s.canBind(jump, VK_NUMPAD0) == KeyTake::Free && s.bind(jump, VK_NUMPAD0) && keysSound(s), "a free key is simply given");
    check(s.askFor(VK_NUMPAD0) == VK_SPACE && s.askFor('E') == 'F', "and can be asked for by what it stands for");
    bool kept = true;
    for (int vk : { (int)VK_ESCAPE, (int)VK_RETURN, (int)VK_F5, (int)VK_UP, (int)VK_OEM_3, (int)VK_LWIN, (int)VK_LBUTTON, (int)'K', (int)'T', 0, 255 })
        kept = kept && s.canBind(use, vk) == KeyTake::Reserved && !s.bind(use, vk);
    check(kept, "the menu's keys and the makers' own cannot be had");
    check(s.withKeys(L"{use} or {jump}, {nothing}") == L"E or Num 0, ?", "texts name the keys as they are now");
    uint32_t seed = 5;
    bool sound = true;
    for (int k = 0; k < 4000; ++k) {
        seed = seed * 1664525u + 1013904223u;
        s.bind((int)((seed >> 8) % (uint32_t)keyCount()), (int)((seed >> 16) & 255));
        sound = sound && keysSound(s);
    }
    check(sound, "four thousand changes later still one thing a key");
    Settings back;
    check(back.fromText(s.toText()) && sameSettings(back, s), "and they come back from the file");
    s.resetPage(SettingsPage::Controls);
    check(s.key(use) == 'F' && keysSound(s), "the page's button puts them all back");
}

static void text() {
    std::printf("[the file]\n");
    uint32_t seed = 11;
    auto rnd = [&]() { seed = seed * 1664525u + 1013904223u; return (float)(seed >> 8) / 16777216.0f; };
    bool same = true;
    Settings s;
    for (int k = 0; k < 200; ++k) {
        for (int i = 0; i < kOpts; ++i) { const OptDef& d = optDef((Opt)i); s.set(d.id, d.lo + (d.hi - d.lo) * rnd()); }
        Settings b;
        int lost = 0;
        same = same && b.fromText(s.toText(), &lost) && lost == 0 && sameSettings(b, s);
    }
    check(same, "two hundred random settings come back as they were");
    Settings b;
    check(!b.fromText("") && !b.fromText("hello\nvolume 0\n") && b.get(Opt::Volume) == 100, "what is no settings file is refused");
    int lost = 0;
    check(b.fromText("person-settings 9\nvolume 35\nholograms 3\nfov abc\nfov 9000\nkey use 27\nkey talk\n", &lost) &&
              b.get(Opt::Volume) == 35 && b.get(Opt::Fov) == 70 && lost == 4, "a newer one is read as far as it can be", lost);
    {
        Settings o;
        const int map = keyByName("map"), view = keyByName("view");
        check(o.fromText("person-settings 1\nkey view 86\nkey map 77\n") && o.key(map) == 'V' && o.key(view) == 'M', "a file from before the map moved to V gets the new keys");
        check(o.fromText("person-settings 1\nkey view 86\nkey map 36\n") && o.key(map) == 36 && o.key(view) == 'M', "but a map somebody had moved stays where they put it");
        check(o.fromText("person-settings 2\nkey view 86\nkey map 77\n") && o.key(map) == 'M' && o.key(view) == 'V', "and a new file may say the old keys");
    }
    int took = 0;
    bool sound = true;
    const std::string good = s.toText();
    for (int k = 0; k < 20000; ++k) {
        Settings f;
        took += f.fromText(uitest::damage(good, seed));
        for (int i = 0; i < kOpts; ++i) { const OptDef& d = optDef((Opt)i); sound = sound && f.get(d.id) >= d.lo && f.get(d.id) <= d.hi; }
        if (k % 10 == 0) sound = sound && keysSound(f);
    }
    check(sound, "twenty thousand damaged ones: every value still in range", took);

    std::error_code ec;
    std::filesystem::create_directories("build_ny/ui_test", ec);
    std::string error;
    check(s.save("build_ny/ui_test/settings.txt", error) && b.load("build_ny/ui_test/settings.txt", error) && sameSettings(b, s), "through the disk");
    check(!std::filesystem::exists("build_ny/ui_test/settings.txt.new"), "with nothing left beside it");
    check(!b.load("build_ny/ui_test/none.txt", error) && !error.empty() && !s.save("build_ny/no/such/place.txt", error), "and a missing one says so");
}

static void engine() {
    std::printf("[what the engine is told]\n");
    Settings s;
    PostSettings post;
    AOSettings ao;
    const PostSettings p0;
    const AOSettings a0;
    s.applyImage(post, ao);
    check(post.taa == p0.taa && post.ssr == p0.ssr && post.dof == p0.dof && post.motionBlur == p0.motionBlur && std::fabs(post.motionStrength - p0.motionStrength) < 1e-6f &&
              post.bloom == p0.bloom && post.grain == p0.grain && post.exposureComp == p0.exposureComp && ao.enabled == a0.enabled && ao.contact == a0.contact,
          "untouched settings leave the picture as it was made");
    WantedSettings law; const WantedSettings l0;
    WastedConfig bill; const WastedConfig b0;
    s.applyDifficulty(law, bill);
    check(law.hold == l0.hold && law.cool == l0.cool && law.hearRange == l0.hearRange && bill.billFrac == b0.billFrac && s.harm() == 1.0f, "and the police and the hospital");
    check(s.msaaSamples() == 4 && s.shadowFar(130) == 130 && s.fovOverride(1) == 0 && s.clockSpeed() == 1.0f / 40.0f && s.mouseX(3, true) == 3 && s.sway(true) == 1 &&
              std::fabs(s.outputGain(true) - 0.70f) < 1e-6f && s.outputGain(false) == 0 && s.share(Opt::Traffic, 170) == 170 && s.minimapSide(1) == 190,
          "and everything else");
    int w = 0, h = 0;
    s.windowSize(w, h);
    check(w == 1440 && h == 810, "and the window", w);

    s.setQuality(Quality::Low);
    s.set(Opt::Difficulty, 2);
    s.applyDifficulty(law, bill);
    s.applyDifficulty(law, bill);
    s.applyImage(post, ao);
    check(!post.ssr && !post.motionBlur && !ao.enabled && law.hold > l0.hold && law.hold < 2 * l0.hold && bill.billFrac > b0.billFrac, "changes arrive, and arriving twice is no more", law.hold);
    s.set(Opt::Fov, 70);
    check(std::fabs(s.fovOverride(0) - 1.2217f) < 1e-3f, "seventy degrees", s.fovOverride(0));

    HudFeed f;
    f.placeName = "Broadway"; f.navOn = true; f.clockHours = 9; f.speedKmh = 100;
    s.set(Opt::HudPlace, 0); s.set(Opt::HudClock, 0); s.set(Opt::HudDirections, 0); s.set(Opt::HudReticle, 0); s.set(Opt::Units, 1); s.set(Opt::Minimap, 0);
    s.applyHud(f);
    check(!*f.placeName && !f.navOn && f.clockHours < 0 && f.hideReticle && std::fabs(f.speedKmh - 62.1f) < 0.1f && s.minimapSide(1) == 0, "parts of the HUD go, miles come", f.speedKmh);
    MinimapSettings map;
    s.set(Opt::MinimapRotate, 0);
    s.applyMinimap(map);
    check(!map.rotate, "the small map can keep north up");
    s.set(Opt::InvertY, 1); s.set(Opt::MouseSpeed, 200); s.set(Opt::AimSpeed, 50);
    check(s.mouseY(1, false) == -2 && s.mouseY(1, true) == -1, "the mouse", s.mouseY(1, false));
    check(s.distanceText(30) == L"98 ft" && s.distanceText(16093.44) == L"10.0 mi" && s.speedText(100) == L"62 mph", "words in miles");
    s.set(Opt::Units, 0);
    check(s.distanceText(999) == L"999 m" && s.distanceText(12345) == L"12.3 km" && playedText(8100) == L"2 h 15 min", "and in kilometres");
}

static void colours() {
    std::printf("[colours]\n");
    bool twice = true, range = true;
    double worst = 0;
    for (int p = 0; p < 3; ++p)
        for (int c = 0; c < 2; ++c)
            for (int r = 0; r <= 20; ++r) for (int g = 0; g <= 20; ++g) for (int b = 0; b <= 20; ++b)
                for (float a : { 0.2f, 0.62f, 1.0f }) {
                    const UiColor in(r / 20.0f, g / 20.0f, b / 20.0f, a), one = settingsColor(in, p, c == 1), two = settingsColor(one, p, c == 1);
                    const double d = std::max({ std::fabs(one.r - two.r), std::fabs(one.g - two.g), std::fabs(one.b - two.b), std::fabs(one.a - two.a) });
                    worst = std::max(worst, d);
                            twice = twice && d < 0.004;
                    range = range && one.r >= 0 && one.r <= 1.0001f && one.g >= 0 && one.g <= 1.0001f && one.b >= 0 && one.b <= 1.0001f && one.a <= 1;
                    if (p == 0 && c == 0) range = range && one.r == in.r && one.g == in.g && one.b == in.b && one.a == in.a;
                }
    check(twice, "done twice is done once", worst);
    check(range, "always a colour, and untouched when nothing is asked");
    // Health's green and red as the red-green blind see them: by blue against yellow.
    auto apart = [](const UiColor& a, const UiColor& b) { return std::fabs((a.b - 0.5f * (a.r + a.g)) - (b.b - 0.5f * (b.r + b.g))); };
    const UiColor green(0.18f, 0.72f, 0.38f), red(0.90f, 0.22f, 0.18f);
    const float before = apart(green, red), after = apart(settingsColor(green, 1, false), settingsColor(red, 1, false));
    check(after > 0.6f && after > 2.0f * before, "red and green come apart", after);
}

static void slots() {
    std::printf("[slots]\n");
    const std::string dir = "build_ny/ui_test/saves", old = "build_ny/ui_test/person.sav";
    std::error_code ec;
    std::filesystem::remove_all(dir, ec);
    std::filesystem::remove(old, ec);
    std::string error;
    SaveSlots s;
    s.open(dir, old);
    check(!s.any() && s.firstFree() == 1 && s.newest() < 0, "nothing there at first", s.firstFree());
    WorldSave w;
    w.feet = Vec3(12.5f, 3, -400); w.yaw = 1; w.clockHours = 21.5f; w.health = 71; w.newYork = true;
    check(saveWorld(old.c_str(), w, error), "the single save of before");
    s.refresh();
    check(s.slot(SaveSlots::kOld).sound && s.newest() == SaveSlots::kOld && s.slot(SaveSlots::kOld).extra.when > 0, "is in the list, with its date from the disk");
    SlotExtra x;
    x.place = "Hamilton Green"; x.money = 1234; x.played = 7384.5; x.when = (int64_t)std::time(nullptr) + 10;
    std::string note = "person-journal 1\n  a line with blanks before it\nfeet 9 9 9\nperson-save 99\n";
    note += std::string(1000, 'x') + " feet 1 1 1 " + std::string(700, 'y') + "\nend\n";
    x.keep("journal", note);
    x.keep("jobs", "one\ntwo\n");
    check(s.write(3, w, x, error), "written with what goes with it");
    SaveSlots again;
    again.open(dir, old);
    const SlotInfo& i = again.slot(3);
    check(i.sound && i.extra.place == "Hamilton Green" && i.extra.money == 1234 && std::fabs(i.extra.played - 7384.5) < 0.01 && again.newest() == 3, "and there the next day", i.extra.money);
    WorldSave r;
    SlotExtra y;
    check(again.read(3, r, y, error) && r.feet.x == 12.5f && r.newYork && y.find("journal") && *y.find("journal") == note && *y.find("jobs") == "one\ntwo\n" && !y.find("none"),
          "the notes word for word, even those that look like a save");
    WorldSave plain;
    check(loadWorld((dir + "/slot3.sav").c_str(), plain, error) && plain.feet.z == -400, "an ordinary loadWorld() reads a slot", plain.feet.z);
    WorldSave broken = w;
    broken.feet.x = std::nanf("");
    check(!s.write(3, broken, x, error) && s.read(3, r, y, error) && r.feet.x == 12.5f, "a day that is no day does not cost the old one");
    check(!std::filesystem::exists(dir + "/slot3.sav.try") && !std::filesystem::exists(dir + "/slot3.sav.new"), "nothing is left beside it");
    check(s.erase(3, error) && !s.slot(3).used && !s.read(3, r, y, error), "deleted is gone");
    check(!s.write(77, w, x, error) && !s.read(-1, r, y, error) && !s.erase(99, error), "there is no slot 77");

    std::string good;
    s.write(4, w, x, error);
    readTextFile((dir + "/slot4.sav").c_str(), good, error);
    uint32_t seed = 3;
    int sound = 0;
    bool fine = true;
    for (int k = 0; k < 1500; ++k) {
        writeTextFile((dir + "/slot5.sav").c_str(), uitest::damage(good, seed), error);
        s.refresh();
        const SlotInfo& d = s.slot(5);
        sound += d.sound;
        fine = fine && (d.sound || !d.trouble.empty()) && d.extra.played >= 0 && std::isfinite(d.world.feet.x) && dateText(d.extra.when).size() < 40;
    }
    check(fine, "damaged files are listed, and say what is wrong", sound);

    SaveSlots a;
    a.open(dir, old);
    int fired = 0, first = -1;
    for (int k = 0; k < 1300; ++k) if (a.autosaveDue(1.0f, 10, k < 595 || k > 640)) { ++fired; if (first < 0) first = k; }
    check(fired == 2 && first == 641, "saves by itself every ten minutes, once things are calm", first);
    check(!a.autosaveDue(1e6f, 0, true), "and never when told not to");
}

int main() {
    pm::language() = pm::Lang::English;
    table(); keys(); text(); engine(); colours(); slots();
    std::printf("\n%s (%d failed)\n", g_failed ? "FAILED" : "all good", g_failed);
    return g_failed ? 1 : 0;
}

// Settings.obj and settings.obj are one file on this disk, so it is compiled in here.
#include "../src/game/Settings.cpp"
