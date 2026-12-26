#include "Settings.h"
#include "../core/Lang.h"
#include "../render/DevUI.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <filesystem>

namespace pm {
namespace {

const wchar_t* const kSizes[] = { L"1280 x 720", L"1440 x 810", L"1600 x 900", L"1920 x 1080", L"2560 x 1440" };
const int kPixels[5][2] = { { 1280, 720 }, { 1440, 810 }, { 1600, 900 }, { 1920, 1080 }, { 2560, 1440 } };
const wchar_t* const kAa[] = { L"Off", L"Temporal" };
const wchar_t* const kMsaa[] = { L"Off", L"2 samples", L"4 samples" };
const wchar_t* const kAo[] = { L"Off", L"Corners", L"Corners and contact" };
const wchar_t* const kRays[] = { L"Off", L"Shadows and mirrors", L"All light" };
const wchar_t* const kHard[] = { L"Easy", L"Normal", L"Hard" };
const wchar_t* const kUnits[] = { L"km/h", L"mph" };
const wchar_t* const kAuto[] = { L"Off", L"Every 5 min", L"Every 10 min", L"Every 20 min" };
const wchar_t* const kText[] = { L"Small", L"Normal", L"Large", L"Largest" };
const wchar_t* const kPalette[] = { L"As made", L"Red and green", L"Blue and yellow" };
const wchar_t* const kLanguages[] = { L"As Windows", L"English", L"\u0420\u0443\u0441\u0441\u043A\u0438\u0439" };

using P = SettingsPage;
OptDef flag(Opt o, P p, const char* key, const wchar_t* title, const wchar_t* help, bool def) {
    OptDef d{ o, p, OptKind::Toggle, key, title, help };
    d.def = def ? 1.0f : 0.0f;
    return d;
}
OptDef range(Opt o, P p, const char* key, const wchar_t* title, const wchar_t* help, const wchar_t* unit,
             float lo, float hi, float step, float def) {
    OptDef d{ o, p, OptKind::Slider, key, title, help };
    d.lo = lo; d.hi = hi; d.step = step; d.def = def; d.unit = unit;
    return d;
}
template <int N> OptDef choice(Opt o, P p, const char* key, const wchar_t* title, const wchar_t* help,
                               const wchar_t* const (&names)[N], int def) {
    OptDef d{ o, p, OptKind::Choice, key, title, help };
    d.hi = (float)(N - 1); d.names = names; d.def = (float)def;
    return d;
}

// In the order of Opt: optDef() indexes it, tests/settings.cpp checks it.
const std::vector<OptDef>& table() {
    static const std::vector<OptDef> t = {
        choice(Opt::WindowSize, P::Display, "window", L"Window size", L"How many pixels are drawn. The biggest single cost there is.", kSizes, 1),
        flag(Opt::VSync, P::Display, "vsync", L"Wait for the screen", L"No torn pictures, and no more frames than the screen can show.", true),
        range(Opt::Exposure, P::Display, "exposure", L"Brightness", L"In stops: +1 lets in twice the light. The picture still adapts by itself.", L"%+.2f", -2, 2, 0.25f, 0),
        range(Opt::Fov, P::Display, "fov", L"Field of view", L"How wide the camera sees, top to bottom. Running and driving open it a little more.", L"%.0f\u00B0", 48, 70, 1, 58),
        choice(Opt::AntiAliasing, P::Display, "aa", L"Edge smoothing", L"Temporal: each frame is joined with the ones before it. Also calms glints on wet streets.", kAa, 1).presets(1, 1, 1, 1),
        choice(Opt::Msaa, P::Display, "msaa", L"Edge samples", L"More samples along every edge, on top of the smoothing.", kMsaa, 2).presets(0, 0, 1, 2).later(),
        range(Opt::ShadowDistance, P::Display, "shadows", L"Shadow distance", L"How far the sun's shadows are drawn. Nearer is cheaper, and sharper.", L"%.0f m", 40, 140, 10, 140).presets(50, 80, 110, 140),
        flag(Opt::LampShadows, P::Display, "lampshadows", L"Shadows from lamps", L"Street lamps and headlights cast shadows too.", true).presets(0, 0, 1, 1),
        choice(Opt::AmbientOcclusion, P::Display, "ao", L"Soft shade", L"Darkening where things meet: corners, and the ground right under a foot or a tyre.", kAo, 2).presets(0, 1, 2, 2),
        flag(Opt::Reflections, P::Display, "reflections", L"Reflections", L"Wet asphalt, glass and paint show the street around them.", true).presets(0, 0, 1, 1),
        choice(Opt::Rays, P::Display, "rays", L"Ray tracing", L"Light followed ray by ray: signs cast shadows and colour the walls. Needs an RTX or newer card.", kRays, 0),
        flag(Opt::LampHaze, P::Display, "lamphaze", L"Light in the air", L"Street lamps stand in cones of light, headlights have beams, most of all in rain.", true).presets(0, 0, 1, 1),
        flag(Opt::DepthOfField, P::Display, "dof", L"Depth of field", L"What the lens is not looking at goes soft.", true).presets(0, 1, 1, 1),
        range(Opt::MotionBlur, P::Display, "motionblur", L"Motion blur", L"Zero turns it off.", L"%.0f%%", 0, 100, 10, 60).presets(0, 40, 60, 60),
        flag(Opt::Bloom, P::Display, "bloom", L"Glow", L"Bright lights spill over their edges.", true).presets(1, 1, 1, 1),
        flag(Opt::Grain, P::Display, "grain", L"Film grain", L"A fine noise over the picture.", true),

        choice(Opt::Difficulty, P::Game, "difficulty", L"Difficulty", L"How much a blow takes, how long the police look for you, what the hospital asks.", kHard, 1),
        range(Opt::Traffic, P::Game, "traffic", L"Traffic", L"Cars on the road. Fewer thins out as they drive away.", L"%.0f%%", 0, 150, 10, 100),
        range(Opt::People, P::Game, "people", L"People", L"Walkers on the pavements.", L"%.0f%%", 20, 150, 10, 100).later(),
        choice(Opt::Units, P::Game, "units", L"Units", L"For the speedometer and the journal.", kUnits, 0),
        flag(Opt::ClockRuns, P::Game, "clock", L"Time passes", L"Off: the hour stays as it is.", false),
        range(Opt::DayLength, P::Game, "day", L"Length of a day", L"Real minutes from one midnight to the next, while time passes.", L"%.0f min", 8, 96, 4, 16),
        choice(Opt::Autosave, P::Game, "autosave", L"Save by itself", L"Into a slot of its own, and only when nothing is going on.", kAuto, 2),
        flag(Opt::Hints, P::Game, "hints", L"Hints", L"A line about a thing the first time you are near it.", true),
        flag(Opt::Notices, P::Game, "notices", L"Notices", L"A note at the edge of the screen for a new place or an achievement.", true),
        flag(Opt::StreetTalk, P::Game, "streettalk", L"Talk in the streets", L"What passers-by say, over their heads. Off: only what they answer you.", true),

        flag(Opt::HudCalm, P::Hud, "hudcalm", L"Quiet screen", L"Money, health and the name of the street step back while nothing about them changes.", true),
        flag(Opt::HudPlace, P::Hud, "hudplace", L"Where you are", L"The street and the district, top left.", true),
        flag(Opt::HudClock, P::Hud, "hudclock", L"Clock", L"The hour, under the name of the street.", true),
        flag(Opt::HudDirections, P::Hud, "huddirections", L"Directions", L"The next turn on the way to your marker.", true),
        flag(Opt::HudReticle, P::Hud, "hudreticle", L"Crosshair", L"Where a shot will go, and how wide.", true),
        flag(Opt::Minimap, P::Hud, "minimap", L"Small map", L"The streets around you, bottom left.", true),
        range(Opt::MinimapSize, P::Hud, "minimapsize", L"Small map: size", L"The length of its side.", L"%.0f", 130, 290, 10, 190),
        flag(Opt::MinimapRotate, P::Hud, "minimaprotate", L"Small map: turns with you", L"Off: north is always up.", true),
        range(Opt::MinimapReach, P::Hud, "minimapreach", L"Small map: reach", L"How much of the city fits on it.", L"%.0f%%", 50, 200, 10, 100),

        range(Opt::Volume, P::Sound, "volume", L"Everything", L"The volume of the whole game.", L"%.0f%%", 0, 100, 5, 100),
        range(Opt::VolumeSteps, P::Sound, "steps", L"Footsteps", L"Yours and everybody else's.", L"%.0f%%", 0, 100, 5, 100),
        range(Opt::VolumeGuns, P::Sound, "guns", L"Gunfire", L"Shots, near and far.", L"%.0f%%", 0, 100, 5, 100),
        range(Opt::VolumeWeather, P::Sound, "weathersound", L"Weather", L"Wind, rain and thunder.", L"%.0f%%", 0, 100, 5, 100),
        flag(Opt::SoundBehind, P::Sound, "behind", L"Play in the background", L"Keep the sound on while another window is in front.", false),

        range(Opt::MouseSpeed, P::Controls, "mouse", L"Mouse speed", L"How far the view turns for a move of the hand.", L"%.0f%%", 20, 300, 10, 100),
        range(Opt::AimSpeed, P::Controls, "mouseaim", L"Mouse speed, aiming", L"On top of the mouse speed, while you aim.", L"%.0f%%", 20, 200, 10, 100),
        flag(Opt::InvertY, P::Controls, "inverty", L"Turn up and down over", L"Pull the mouse back to look up.", false),
        flag(Opt::SteerHelp, P::Controls, "steerhelp", L"Counter-steer help", L"Turns the wheel into a slide for you as the tail comes round.", true),
        flag(Opt::Rumble, P::Controls, "rumble", L"Gamepad vibration", L"The pad shakes with the road, the kerbs and the tyres.", true),

        choice(Opt::Language, P::Access, "language", L"Language", L"Of the menus and of what the game tells you.", kLanguages, 0),
        choice(Opt::TextSize, P::Access, "text", L"Text size", L"Every word on the screen, and the plates around them.", kText, 1),
        choice(Opt::Palette, P::Access, "palette", L"Colours", L"Moves apart the colours that are hard to tell from one another.", kPalette, 0),
        flag(Opt::HighContrast, P::Access, "contrast", L"High contrast", L"Black plates and bright words.", false),
        range(Opt::CameraSway, P::Access, "sway", L"Camera sway", L"The camera rising and falling with your steps. Zero holds it still.", L"%.0f%%", 0, 100, 10, 100),
        range(Opt::ReadTime, P::Access, "readtime", L"Time to read", L"How long a hint or a notice stays.", L"%.0f s", 4, 20, 1, 7),
        flag(Opt::StillMenus, P::Access, "still", L"Menus without motion", L"They appear at once, and nothing slides.", false),
    };
    return t;
}

const KeyDef kKeys[] = {
    { "forward", L"Forward / throttle", 'W', KeyGroup::Move },
    { "back", L"Back / brake, reverse", 'S', KeyGroup::Move },
    { "left", L"Left", 'A', KeyGroup::Move },
    { "right", L"Right", 'D', KeyGroup::Move },
    { "sprint", L"Run", VK_SHIFT, KeyGroup::Move },
    { "walk", L"Walk / dive", VK_CONTROL, KeyGroup::Move },
    { "jump", L"Jump, climb / handbrake", VK_SPACE, KeyGroup::Move },
    { "crouch", L"Crouch / next station", 'C', KeyGroup::Move },

    { "use", L"Get in, get out, board", 'F', KeyGroup::Act },
    { "talk", L"Talk, answer, pay", 'E', KeyGroup::Act },
    { "second", L"Second answer", 'Q', KeyGroup::Act },
    { "reload", L"Reload", 'R', KeyGroup::Act },
    { "mode", L"Single shots or bursts", 'B', KeyGroup::Act },
    { "holster", L"Put the weapon away", '0', KeyGroup::Act },
    { "gun1", L"Pistol", '1', KeyGroup::Act },
    { "gun2", L"Submachine gun", '2', KeyGroup::Act },
    { "gun3", L"Rifle", '3', KeyGroup::Act },
    { "gun4", L"Shotgun", '4', KeyGroup::Act },
    { "gun5", L"Sniper rifle", '5', KeyGroup::Act },
    { "gun6", L"Grenade launcher", '6', KeyGroup::Act },

    { "view", L"View from the seat / other car", 'M', KeyGroup::Drive },
    { "radioback", L"Previous station", 'X', KeyGroup::Drive },
    { "garage", L"Garage: leave or take a car", '8', KeyGroup::Drive },
    { "tocar", L"Walk to your car", 'P', KeyGroup::Drive },
    { "parts", L"Parts for the car", '7', KeyGroup::Drive },

    { "map", L"Map", 'V', KeyGroup::City },
    { "jobs", L"Work: the board", '9', KeyGroup::City },
    { "cab", L"Call, enter, pay a cab", 'J', KeyGroup::City },
    { "cabskip", L"Cab: skip the ride", 'H', KeyGroup::City },
    { "cabto", L"Cab: other destination", 'O', KeyGroup::City },
    { "phone", L"Phone", 'Z', KeyGroup::City },
    { "dial", L"Phone: call", 'I', KeyGroup::City },
    { "who", L"Choose who you are", VK_TAB, KeyGroup::City },
    { "save", L"Quick save", 'U', KeyGroup::City },

    { "t-weather", L"weather", 'K', KeyGroup::Tools },
    { "t-weatherauto", L"weather", 'L', KeyGroup::Tools },
    { "t-clock", L"clock", 'N', KeyGroup::Tools },
    { "t-earlier", L"clock", VK_OEM_COMMA, KeyGroup::Tools },
    { "t-later", L"clock", VK_OEM_PERIOD, KeyGroup::Tools },
    { "t-darker", L"exposure", VK_OEM_4, KeyGroup::Tools },
    { "t-brighter", L"exposure", VK_OEM_6, KeyGroup::Tools },
    { "t-demo", L"demo", 'T', KeyGroup::Tools },
    { "t-repair", L"repair", 'G', KeyGroup::Tools },
    { "t-smooth", L"smoothing", 'Y', KeyGroup::Tools },
};
constexpr int kKeyCount = (int)(sizeof(kKeys) / sizeof(kKeys[0]));

struct VkName { int vk; const wchar_t* name; };
// What can stand on a keycap besides letters and digits.
const VkName kNames[] = {
    { VK_SPACE, L"Space" }, { VK_SHIFT, L"Shift" }, { VK_CONTROL, L"Ctrl" }, { VK_TAB, L"Tab" }, { VK_CAPITAL, L"Caps" },
    { VK_BACK, L"Backspace" }, { VK_INSERT, L"Insert" }, { VK_DELETE, L"Del" }, { VK_HOME, L"Home" }, { VK_END, L"End" },
    { VK_PRIOR, L"Page Up" }, { VK_NEXT, L"Page Down" },
    { VK_OEM_1, L";" }, { VK_OEM_2, L"/" }, { VK_OEM_5, L"\\" }, { VK_OEM_7, L"'" }, { VK_OEM_MINUS, L"-" }, { VK_OEM_PLUS, L"=" },
    { VK_OEM_COMMA, L"," }, { VK_OEM_PERIOD, L"." }, { VK_OEM_4, L"[" }, { VK_OEM_6, L"]" },
    { VK_NUMPAD0, L"Num 0" }, { VK_NUMPAD1, L"Num 1" }, { VK_NUMPAD2, L"Num 2" }, { VK_NUMPAD3, L"Num 3" }, { VK_NUMPAD4, L"Num 4" },
    { VK_NUMPAD5, L"Num 5" }, { VK_NUMPAD6, L"Num 6" }, { VK_NUMPAD7, L"Num 7" }, { VK_NUMPAD8, L"Num 8" }, { VK_NUMPAD9, L"Num 9" },
    { VK_MULTIPLY, L"Num *" }, { VK_ADD, L"Num +" }, { VK_SUBTRACT, L"Num -" }, { VK_DECIMAL, L"Num ." }, { VK_DIVIDE, L"Num /" },
};

std::wstring formatted(const wchar_t* fmt, double v) {
    wchar_t b[48];
#pragma warning(suppress : 4774)         // the formats are the table's own
    std::swprintf(b, 48, fmt, v);
    return b;
}
} // namespace

const wchar_t* settingsPageName(SettingsPage p) {
    const wchar_t* n[] = { L"Display", L"Game", L"HUD", L"Sound", L"Controls", L"Accessibility" };
    return p >= P::Display && p < P::Count ? n[(int)p] : L"";
}
const wchar_t* qualityName(Quality q) {
    const wchar_t* n[] = { L"Low", L"Medium", L"High", L"Ultra", L"Your own" };
    return n[std::min(std::max((int)q, 0), 4)];
}
const wchar_t* keyGroupName(KeyGroup g) {
    const wchar_t* n[] = { L"Moving", L"Doing", L"Driving", L"In the city", L"" };
    return n[(int)g];
}
const OptDef& optDef(Opt o) { return table()[(size_t)o]; }

int keyCount() { return kKeyCount; }
const KeyDef& keyDef(int i) { return kKeys[i]; }
int keyByName(const char* key) {
    for (int i = 0; i < kKeyCount; ++i) if (std::strcmp(kKeys[i].key, key) == 0) return i;
    return -1;
}
const wchar_t* keyName(int vk) {
    static wchar_t one[128][2];
    if ((vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9')) {
        one[vk][0] = (wchar_t)vk;
        return one[vk];
    }
    for (const VkName& n : kNames) if (n.vk == vk) return n.name;
    return nullptr;
}

// ---- options ------------------------------------------------------------------
void Settings::set(Opt o, float v) {
    const OptDef& d = optDef(o);
    if (!std::isfinite(v)) return;
    v = std::min(std::max(v, d.lo), d.hi);
    v = std::min(d.lo + d.step * std::floor((v - d.lo) / d.step + 0.5f), d.hi);
    if (v == m_v[(int)o]) return;
    m_v[(int)o] = v;
    ++m_rev;
}

void Settings::nudge(Opt o, int by) {
    const OptDef& d = optDef(o);
    if (d.kind == OptKind::Slider) { set(o, get(o) + d.step * (float)by); return; }
    const int n = (int)d.hi + 1;
    set(o, (float)(((pick(o) + by) % n + n) % n));
}

std::wstring Settings::shown(Opt o) const {
    const OptDef& d = optDef(o);
    if (d.kind == OptKind::Toggle) return on(o) ? L"On" : L"Off";
    if (d.kind == OptKind::Choice) return d.names[pick(o)];
    return formatted(d.unit, (double)get(o) + 0.0);
}

Quality Settings::quality() const {
    for (int q = 0; q < 4; ++q) {
        bool same = true;
        for (const OptDef& d : table()) same = same && (!d.graded || get(d.id) == d.grade[q]);
        if (same) return (Quality)q;
    }
    return Quality::Custom;
}
void Settings::setQuality(Quality q) {
    if (q == Quality::Custom) return;
    for (const OptDef& d : table()) if (d.graded) set(d.id, d.grade[(int)q]);
}
void Settings::reset() {
    for (const OptDef& d : table()) m_v[(int)d.id] = d.def;
    resetKeys();
}
void Settings::resetPage(SettingsPage p) {
    for (const OptDef& d : table()) if (d.page == p) m_v[(int)d.id] = d.def;
    if (p == P::Controls) resetKeys();
    ++m_rev;
}

// ---- keys ---------------------------------------------------------------------
KeyTake Settings::canBind(int i, int vk, int* other) const {
    if (other) *other = -1;
    if (i < 0 || i >= kKeyCount || kKeys[i].group == KeyGroup::Tools || !keyName(vk)) return KeyTake::Reserved;
    for (int k = 0; k < kKeyCount; ++k) {
        if (k == i || m_key[(size_t)k] != vk) continue;
        if (other) *other = k;
        return kKeys[k].group == KeyGroup::Tools ? KeyTake::Reserved : KeyTake::Clash;
    }
    return KeyTake::Free;
}

bool Settings::bind(int i, int vk) {
    int other = -1;
    const KeyTake t = canBind(i, vk, &other);
    if (t == KeyTake::Reserved) return false;
    if (t == KeyTake::Clash) m_key[(size_t)other] = m_key[(size_t)i];
    m_key[(size_t)i] = vk;
    remap();
    return true;
}

void Settings::resetKeys() {
    m_key.resize((size_t)kKeyCount);
    for (int i = 0; i < kKeyCount; ++i) m_key[(size_t)i] = kKeys[i].vk;
    remap();
}

// From nothing moved, one exchange per action. No two actions want the same key, so
// an exchange never takes one away from an action already seen to.
void Settings::remap() {
    for (int i = 0; i < 256; ++i) m_map[i] = (uint8_t)i;
    for (int i = 0; i < kKeyCount; ++i) {
        int had = 0;
        while (m_map[had] != m_key[(size_t)i]) ++had;
        std::swap(m_map[had], m_map[kKeys[i].vk]);
    }
    ++m_rev;
}

int Settings::askFor(int physicalVk) const {
    for (int i = 0; i < 256; ++i) if (m_map[i] == (physicalVk & 0xFF)) return i;
    return physicalVk;
}

std::wstring Settings::withKeys(const wchar_t* text, bool marked) const {
    std::wstring out;
    for (const wchar_t* p = text; *p; ++p) {
        const wchar_t* end = *p == L'{' ? std::wcschr(p, L'}') : nullptr;
        if (!end) { out += *p; continue; }
        std::string name;
        for (const wchar_t* q = p + 1; q < end; ++q) name += (char)*q;
        const int i = keyByName(name.c_str());
        const wchar_t* k = i >= 0 ? keyName(m_key[(size_t)i]) : nullptr;
        if (marked) out += L'\x01';
        out += k ? tr(std::wstring(k)) : L"?";
        if (marked) out += L'\x02';
        p = end;
    }
    return out;
}

// ---- text ---------------------------------------------------------------------
std::string Settings::toText() const {
    std::string s = "person-settings " + std::to_string(kVersion) + "\n";
    char b[96];
    for (const OptDef& d : table()) {
        std::snprintf(b, sizeof(b), "%s %g\n", d.key, get(d.id));
        s += b;
    }
    for (int i = 0; i < kKeyCount; ++i) {
        if (kKeys[i].group == KeyGroup::Tools) continue;
        std::snprintf(b, sizeof(b), "key %s %d\n", kKeys[i].key, m_key[(size_t)i]);
        s += b;
    }
    return s;
}

bool Settings::fromText(const std::string& text, int* skipped) {
    int lost = 0;
    bool known = false, before2 = false;
    Settings got;
    for (const std::string& line : textLines(text)) {
        std::string rest, what = firstWord(line, rest);
        double v = 0;
        if (what.empty() || what[0] == '#') continue;
        // A newer version is read as far as it can be: every line stands alone.
        if (what == "person-settings") { known = readNumber(rest, v) && v >= 1; before2 = v < 2; continue; }
        if (!known) break;
        if (what == "key") {
            std::string code;
            const std::string name = firstWord(rest, code);
            // The two changed places. Whoever had moved either keeps what they chose.
            if (before2 && ((name == "map" && code == "77") || (name == "view" && code == "86"))) continue;
            // A key somebody else has is exchanged, so twice the same is no harm.
            if (!readNumber(code, v) || v < 1 || v > 255 || !got.bind(keyByName(name.c_str()), (int)v)) ++lost;
            continue;
        }
        const OptDef* d = nullptr;
        for (const OptDef& t : table()) if (what == t.key) d = &t;
        if (d && readNumber(rest, v)) got.set(d->id, (float)std::min(std::max(v, -1e6), 1e6));
        else ++lost;
    }
    if (skipped) *skipped = lost;
    if (!known) return false;
    const uint32_t rev = std::max(m_rev, got.m_rev) + 1;
    *this = got;
    m_rev = rev;
    return true;
}

bool Settings::save(const char* path, std::string& error) const { return writeTextFile(path, toText(), error); }
bool Settings::load(const char* path, std::string& error) {
    std::string text;
    if (!readTextFile(path, text, error)) return false;
    if (fromText(text)) return true;
    error = "not a settings file";
    return false;
}

// ---- in the engine's words ----------------------------------------------------
void Settings::windowSize(int& w, int& h) const {
    const int i = pick(Opt::WindowSize);
    w = kPixels[i][0]; h = kPixels[i][1];
}
float Settings::textScale() const {
    const float s[] = { 0.85f, 1.0f, 1.25f, 1.5f };
    return s[pick(Opt::TextSize)];
}
float Settings::overlayScale(float display, int screenW, int screenH) const {
    // A letter is 7.7 by 16.4 pixels at 1. The pages need 92 by 27 of them.
    const float most = std::min((float)screenW / (92.0f * 7.7f), (float)screenH / (27.0f * 16.4f));
    // On a large picture letters grow with it: they are as easy to read on every screen.
    return std::max(std::min(std::max(display, (float)screenH / 800.0f) * textScale(), most), 0.6f);
}
std::wstring Settings::speedText(float kmh) const {
    return formatted(pick(Opt::Units) == 1 ? L"%.0f mph" : L"%.0f km/h", speedShown(kmh));
}
std::wstring Settings::distanceText(double m) const {
    if (pick(Opt::Units) == 1) {
        const double miles = m / 1609.344;
        return miles < 0.1 ? formatted(L"%.0f ft", m / 0.3048) : formatted(miles < 100 ? L"%.1f mi" : L"%.0f mi", miles);
    }
    return m < 1000 ? formatted(L"%.0f m", m) : formatted(m < 1e5 ? L"%.1f km" : L"%.0f km", m * 0.001);
}
std::wstring Settings::heightText(float m) const {
    return pick(Opt::Units) == 1 ? formatted(L"%.0f ft", (double)m / 0.3048) : formatted(L"%.0f m", m);
}
float Settings::autosaveMinutes() const {
    const float m[] = { 0, 5, 10, 20 };
    return m[pick(Opt::Autosave)];
}
float Settings::harm() const {
    const float h[] = { 0.6f, 1.0f, 1.5f };
    return h[pick(Opt::Difficulty)];
}
float Settings::outputGain(bool inFront) const {
    return inFront || on(Opt::SoundBehind) ? 0.70f * volume(Opt::Volume) : 0.0f;
}
float Settings::fovOverride(float speedNorm) const {
    if (get(Opt::Fov) == optDef(Opt::Fov).def) return 0.0f;
    return get(Opt::Fov) * 3.14159265f / 180.0f + 0.20f * speedNorm * speedNorm;
}

// ---- colours --------------------------------------------------------------------
namespace {
// h in degrees, s and v 0..1.
void toHsv(const UiColor& c, float& h, float& s, float& v) {
    const float mx = std::max(c.r, std::max(c.g, c.b)), mn = std::min(c.r, std::min(c.g, c.b)), d = mx - mn;
    v = mx;
    s = mx > 0 ? d / mx : 0;
    h = 0;
    if (d <= 0) return;
    if (mx == c.r)      h = 60.0f * (c.g - c.b) / d;
    else if (mx == c.g) h = 60.0f * ((c.b - c.r) / d + 2.0f);
    else                h = 60.0f * ((c.r - c.g) / d + 4.0f);
    if (h < 0) h += 360.0f;
}
UiColor fromHsv(float h, float s, float v, float a) {
    auto f = [&](float n) {
        const float k = std::fmod(n + h / 60.0f, 6.0f);
        return v - v * s * std::max(0.0f, std::min(std::min(k, 4.0f - k), 1.0f));
    };
    return UiColor(f(5), f(3), f(1), a);
}
}

UiColor settingsColor(const UiColor& in, int palette, bool contrast) {
    UiColor c = in;
    float h, s, v;
    toHsv(c, h, s, v);
    h = std::floor(h * 4.0f + 0.5f) * 0.25f;      // so that a colour on an edge falls to the same side twice
    if (palette > 0 && s > 0.30f) {
        // Each move lands outside every range that moves.
        float to = -1;
        if (palette == 1) {
            if (h > 75 && h < 180) to = 212;              // green to blue
            else if (h > 335 || h < 20) to = 24;          // red to vermilion, which stays bright
        } else {
            if (h > 26 && h < 72) to = 345;               // gold to rose
            else if (h > 185 && h < 265) to = 178;        // blue to teal
        }
        if (to >= 0) {
            h = to;
            if (palette == 1 && to < 90) v = std::max(v, 0.85f * std::min(1.0f, v * 3.0f));
            c = fromHsv(h, s, v, c.a);
        }
    }
    if (contrast && c.a >= 0.5f) {
        const float light = 0.299f * c.r + 0.587f * c.g + 0.114f * c.b;
        if (light < 0.10f) { const float k = std::min(std::max(c.r, std::max(c.g, c.b)), 0.02f); c = UiColor(k, k, k, std::max(c.a, 0.94f)); }
        else if (light < 0.22f && s > 0.35f && h > 185 && h < 250) c = UiColor(0.07f, 0.17f, 0.34f, std::max(c.a, 0.94f));
        else if (light > 0.38f) {
            const float k = 1.0f / std::max(c.r, std::max(c.g, c.b));
            c = UiColor(c.r * k, c.g * k, c.b * k, 1.0f);
        }
    }
    return c;
}

// ---- files and words --------------------------------------------------------------
bool readTextFile(const char* path, std::string& out, std::string& error, size_t most) {
    out.clear();
    FILE* f = nullptr;
    if (!path || !*path || fopen_s(&f, path, "rb") != 0 || !f) { error = std::string("cannot read ") + (path ? path : ""); return false; }
    char b[4096];
    size_t n;
    while ((n = std::fread(b, 1, sizeof(b), f)) > 0 && out.size() < most) out.append(b, n);
    const bool bad = std::ferror(f) != 0;
    std::fclose(f);
    if (bad || out.size() >= most) { error = bad ? "cannot read it to the end" : "too large to be one of ours"; return false; }
    return true;
}

bool writeTextFile(const char* path, const std::string& text, std::string& error) {
    if (!path || !*path) { error = "no path"; return false; }
    const std::string beside = std::string(path) + ".new";
    FILE* f = nullptr;
    if (fopen_s(&f, beside.c_str(), "wb") != 0 || !f) { error = "cannot write " + beside; return false; }
    const bool wrote = std::fwrite(text.data(), 1, text.size(), f) == text.size() && std::fflush(f) == 0;
    const bool closed = std::fclose(f) == 0;
    std::error_code ec;
    if (wrote && closed) std::filesystem::rename(beside, path, ec);       // over the old one
    if (wrote && closed && !ec) return true;
    std::error_code ignored;
    std::filesystem::remove(beside, ignored);
    error = std::string("cannot write ") + path;
    return false;
}

std::vector<std::string> textLines(const std::string& text) {
    std::vector<std::string> out;
    std::string line;
    for (size_t i = 0; i <= text.size(); ++i) {
        const char c = i < text.size() ? text[i] : '\n';
        if (c == '\n') {
            if (!line.empty()) out.push_back(line);
            line.clear();
        } else if ((unsigned char)c >= 32 || c == '\t') line += c == '\t' ? ' ' : c;
    }
    return out;
}

std::string firstWord(const std::string& line, std::string& rest) {
    const size_t a = line.find_first_not_of(' ');
    if (a == std::string::npos) { rest.clear(); return {}; }
    const size_t b = std::min(line.find(' ', a), line.size()), c = line.find_first_not_of(' ', b);
    const std::string word = line.substr(a, b - a);     // `rest` may be `line` itself
    rest = c == std::string::npos ? std::string() : line.substr(c);
    return word;
}

bool readNumber(const std::string& s, double& v) {
    char* end = nullptr;
    const double got = std::strtod(s.c_str(), &end);
    if (end == s.c_str() || !std::isfinite(got)) return false;
    while (*end == ' ') ++end;
    if (*end) return false;
    v = got;
    return true;
}

std::wstring printable(const std::wstring& s) {
    std::wstring out;
    for (wchar_t c : s) {
        if ((c >= 0x20 && c <= 0x7E) || c == 0xB0 || c == 0x2022 || c == 0x401 || (c >= 0x410 && c <= 0x451)) out += c;
        else if (c == 0x2018 || c == 0x2019) out += L'\'';
        else if (c == 0x201C || c == 0x201D) out += L'"';
        else if (c >= 0x2010 && c <= 0x2015) out += L'-';
        else if (c == 0x2026) out += L"...";
        else if (c == 0xA0 || c == L'\t') out += L' ';
        else if (c >= 0x20) out += L'?';
    }
    return out;
}
std::wstring printable(const std::string& s) {
    std::wstring w;
    for (char c : s) w += (wchar_t)(unsigned char)c;
    return printable(w);
}

std::wstring playedText(double seconds) {
    const long long m = (long long)(std::min(std::max(seconds, 0.0), 3.6e9) / 60.0);
    wchar_t b[48];
    if (m < 60) std::swprintf(b, 48, L"%lld min", m);
    else std::swprintf(b, 48, L"%lld h %02lld min", m / 60, m % 60);
    return b;
}

} // namespace pm
