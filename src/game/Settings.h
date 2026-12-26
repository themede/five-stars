// =============================================================================
//  Settings.h - everything the player may change, as one table.
//
//  An option is a row: which page it is on, what it is called, what it may be,
//  what each quality preset makes of it, and the word it is saved under. The menu
//  draws the row, the file is the rows written out, and a new option is a new row.
//
//  Nothing here reaches into the engine. The apply...() templates below say which
//  field of which engine struct an option sets; they are templates so that this
//  header needs none of those structs, and the compiler still checks every name at
//  the place they are called. An option with nowhere to go is not in the table.
//
//  Keys are asked for by the code the game was written with (VK 'F' to get in). The
//  key map is a rearrangement of the keyboard - always a permutation, so no key
//  ever does two things and every key can still be read through it.
// =============================================================================
#pragma once
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace pm {

struct UiColor;

enum class SettingsPage : int { Display = 0, Game, Hud, Sound, Controls, Access, Count };
const wchar_t* settingsPageName(SettingsPage p);

enum class Opt : int {
    // display
    WindowSize = 0, VSync, Exposure, Fov, AntiAliasing, Msaa, ShadowDistance, LampShadows, AmbientOcclusion,
    Reflections, Rays, LampHaze, DepthOfField, MotionBlur, Bloom, Grain,
    // game
    Difficulty, Traffic, People, Units, ClockRuns, DayLength, Autosave, Hints, Notices, StreetTalk,
    // on the screen
    HudCalm, HudPlace, HudClock, HudDirections, HudReticle, Minimap, MinimapSize, MinimapRotate, MinimapReach,
    // sound
    Volume, VolumeSteps, VolumeGuns, VolumeWeather, SoundBehind,
    // controls
    MouseSpeed, AimSpeed, InvertY, SteerHelp, Rumble,
    // accessibility
    Language, TextSize, Palette, HighContrast, CameraSway, ReadTime, StillMenus,
    Count
};
constexpr int kOpts = (int)Opt::Count;

enum class OptKind : int { Toggle = 0, Choice, Slider };
enum class Quality : int { Low = 0, Medium, High, Ultra, Custom };
const wchar_t* qualityName(Quality q);

struct OptDef {
    Opt          id;
    SettingsPage page;
    OptKind      kind;
    const char*  key;                    // in the file
    const wchar_t* title;
    const wchar_t* help;
    float lo = 0, hi = 1, step = 1, def = 0;
    const wchar_t* const* names = nullptr;   // of a Choice, hi + 1 of them
    const wchar_t* unit = L"%.0f";           // of a Slider
    bool  graded = false;                    // the presets have a say
    float grade[4] = {};
    bool  restart = false;                   // read once, when the game starts

    OptDef& presets(float low, float medium, float high, float ultra) {
        graded = true; grade[0] = low; grade[1] = medium; grade[2] = high; grade[3] = ultra;
        return *this;
    }
    OptDef& later() { restart = true; return *this; }
};
const OptDef& optDef(Opt o);

// ---- keys -------------------------------------------------------------------
enum class KeyGroup : int { Move = 0, Act, Drive, City, Tools };     // Tools: the makers' own, not offered
const wchar_t* keyGroupName(KeyGroup g);
struct KeyDef {
    const char*    key;                  // in the file, and {key} in a text
    const wchar_t* title;
    int            vk;                   // what the game asks for
    KeyGroup       group;
};
int           keyCount();
const KeyDef& keyDef(int i);
int           keyByName(const char* key);          // -1: no such thing
const wchar_t* keyName(int vk);                    // "Space"; null: not a key we offer

enum class KeyTake : int { Free = 0, Clash, Reserved };

class Settings {
public:
    static constexpr int kVersion = 2;       // 2: the map is on V, the view on M
    Settings() { reset(); }

    // ---- options ----
    float get(Opt o) const { return m_v[(int)o]; }
    bool  on(Opt o) const { return m_v[(int)o] > 0.5f; }
    int   pick(Opt o) const { return (int)(m_v[(int)o] + 0.5f); }
    void  set(Opt o, float v);                     // held to the range and the steps
    void  nudge(Opt o, int by);                    // a step; choices and switches go round
    std::wstring shown(Opt o) const;               // the value in words
    uint32_t revision() const { return m_rev; }    // moves whenever anything changed

    Quality quality() const;
    void    setQuality(Quality q);
    void    reset();
    void    resetPage(SettingsPage p);             // Controls: the keys too

    // ---- keys ----
    int  key(int i) const { return m_key[(size_t)i]; }
    // Whether vk may stand for i. Clash: `other` has it now.
    KeyTake canBind(int i, int vk, int* other = nullptr) const;
    // Gives it, and hands the old one to whoever had it. False when reserved.
    bool bind(int i, int vk);
    void resetKeys();
    // map[what the game asks for] = the key to look at.
    const uint8_t* keyMap() const { return m_map; }
    int  physical(int vk) const { return m_map[vk & 0xFF]; }
    // The other way: what to ask a mapped window for, to learn about that very key.
    int  askFor(int physicalVk) const;
    // "Press {use} to get in" with the keys as they are now. `marked`: each key
    // between a \x01 and a \x02, for whoever draws them in another colour.
    std::wstring withKeys(const wchar_t* text, bool marked = false) const;

    // ---- text ----
    std::string toText() const;
    // Takes what makes sense and leaves the rest at its default. False when it is
    // no settings file at all; `skipped` counts the lines that meant nothing.
    bool fromText(const std::string& text, int* skipped = nullptr);
    bool save(const char* path, std::string& error) const;
    bool load(const char* path, std::string& error);

    // ---- in the engine's words ----------------------------------------------
    // The pixels the window should have.
    void windowSize(int& w, int& h) const;
    int  msaaSamples() const { return 1 << pick(Opt::Msaa); }           // Renderer::init
    float shadowFar(float wanted) const { return std::fmin(wanted, get(Opt::ShadowDistance)); }
    // Scale for DevUI::init: the display's own times the text size, held to what
    // leaves the menus enough letters across and down.
    float overlayScale(float display, int screenW, int screenH) const;
    float textScale() const;

    float speedShown(float kmh) const { return pick(Opt::Units) == 1 ? kmh * 0.621371f : kmh; }
    std::wstring speedText(float kmh) const;
    std::wstring distanceText(double metres) const;
    std::wstring heightText(float metres) const;

    int   share(Opt o, int full) const { return (int)std::lround((double)full * get(o) * 0.01); }   // Traffic, People
    float clockSpeed() const { return 24.0f / (get(Opt::DayLength) * 60.0f); }                        // hours a second
    float autosaveMinutes() const;                                                                     // 0: never
    float harm() const;                   // what a blow to the player counts for
    float outputGain(bool inFront) const; // AudioOut::setGain
    float volume(Opt o) const { return get(o) * 0.01f; }
    float mouseX(float dx, bool aiming) const { return dx * mouseScale(aiming); }
    float mouseY(float dy, bool aiming) const { return dy * mouseScale(aiming) * (on(Opt::InvertY) ? -1.0f : 1.0f); }
    float sway(bool onFoot) const { return onFoot ? get(Opt::CameraSway) * 0.01f : 0.0f; }             // camera bobScale
    // Camera fovOverride: 0 keeps the lens as it was made; otherwise the wider or
    // narrower one, opening with speed by as much as the camera's own does.
    float fovOverride(float speedNorm) const;

    template <class Post, class Ao> void applyImage(Post& p, Ao& ao) const {
        p.exposureComp   = get(Opt::Exposure);
        p.taa            = pick(Opt::AntiAliasing) > 0;
        p.ssr            = on(Opt::Reflections);
        p.dof            = on(Opt::DepthOfField);
        p.motionStrength = get(Opt::MotionBlur) * 0.01f;
        p.motionBlur     = p.motionStrength > 0.0f;
        p.bloom          = on(Opt::Bloom);
        p.grain          = on(Opt::Grain) ? Post().grain : 0.0f;
        ao.enabled       = pick(Opt::AmbientOcclusion) > 0;
        ao.contact       = pick(Opt::AmbientOcclusion) > 1;
    }
    // Wanted::cfg and Wasted::cfg, from what they are when nobody touches them.
    template <class Law, class Bill> void applyDifficulty(Law& law, Bill& bill) const {
        const Law l; const Bill b;
        const int d = pick(Opt::Difficulty);
        const float slower[3] = { 0.60f, 1.0f, 1.45f }, quicker[3] = { 1.60f, 1.0f, 0.70f };
        law.hold       = l.hold * slower[d];
        law.cool       = l.cool * quicker[d];
        law.hearRange  = l.hearRange * (d == 0 ? 0.8f : d == 2 ? 1.25f : 1.0f);
        law.searchBase = l.searchBase * slower[d];
        bill.billFrac  = b.billFrac * (d == 0 ? 0.5f : d == 2 ? 2.0f : 1.0f);
    }
    // MinimapSettings; `range` is what the game was going to look out to.
    template <class Map> void applyMinimap(Map& m) const { m.rotate = on(Opt::MinimapRotate); }
    float minimapRange(float range) const { return range * get(Opt::MinimapReach) * 0.01f; }
    float minimapSide(float uiScale) const { return on(Opt::Minimap) ? get(Opt::MinimapSize) * uiScale : 0.0f; }
    // The HudFeed, once it is filled in.
    template <class Feed> void applyHud(Feed& f) const {
        if (!on(Opt::HudPlace)) f.placeName = "";
        if (!on(Opt::HudClock)) f.clockHours = -1.0f;
        if (!on(Opt::HudDirections)) f.navOn = false;
        if (!on(Opt::HudReticle)) f.hideReticle = true;
        f.speedKmh = speedShown(f.speedKmh);
        f.miles = pick(Opt::Units) == 1;
        f.calm = on(Opt::HudCalm);
    }

private:
    float mouseScale(bool aiming) const { return get(Opt::MouseSpeed) * (aiming ? get(Opt::AimSpeed) * 0.01f : 1.0f) * 0.01f; }
    void  remap();

    float    m_v[kOpts] = {};
    std::vector<int> m_key;
    uint8_t  m_map[256] = {};
    uint32_t m_rev = 0;
};

// Any colour of the overlay as the palette and the contrast want it. Doing it twice
// changes nothing more, so it can sit in DevUI itself and in a menu on top of it.
UiColor settingsColor(const UiColor& c, int palette, bool contrast);

// A small text file, whole. Written beside itself first and put in place after, so
// a crash or a full disk leaves the old one. False with the reason in `error`.
bool readTextFile(const char* path, std::string& out, std::string& error, size_t most = 1u << 20);
bool writeTextFile(const char* path, const std::string& text, std::string& error);
// The lines of a text, without their ends, control characters dropped.
std::vector<std::string> textLines(const std::string& text);
// The first word of a line; `rest` is what follows it.
std::string firstWord(const std::string& line, std::string& rest);
bool readNumber(const std::string& s, double& v);   // the whole string, and finite

// ASCII and what the overlay's font has; everything else becomes the nearest thing
// it can print.
std::wstring printable(const std::string& s);
std::wstring printable(const std::wstring& s);
std::wstring playedText(double seconds);            // "2 h 14 min"

} // namespace pm
