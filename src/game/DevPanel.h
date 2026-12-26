// =============================================================================
//  DevPanel.h - the developer panel: weather, the clock, the world, the
//  renderer and the debug overlays, on screen and clickable.
//
//  Everything here was already reachable from a key - K cycled the weather, the
//  comma scrubbed the clock, eight function keys toggled eight renderer bits.
//  What a panel adds is not new power but SIGHT: which preset is up, how far
//  the transition has got, whether auto exposure is on, what the wind is doing.
//  A hotkey tells you none of that, and a title bar cannot be aimed at. The
//  keys are still the faster way once you know them, so every row that has one
//  shows it: the panel teaches its own shortcuts instead of replacing them.
//
//  It owns no state of its own beyond which tab is up, where it was dragged to
//  and a ring of recent frame times. Every row points straight at the variable
//  the engine already runs on - the app's own `timeOfDay`, the renderer's own
//  PostSettings, the weather's own setters - so there is no shadow copy to fall
//  out of sync, and a value changed with the old hotkey shows up here on the
//  same frame.
// =============================================================================
#pragma once
#include "../render/DevUI.h"
#include "../render/PostFX.h"
#include "../render/RtEffects.h"

namespace pm {

class Weather;
class Water;
class Renderer;
struct FitLife;

// What the panel is allowed to touch. Pointers, not copies: see the header.
struct DevBindings {
    Weather*  weather = nullptr;
    Water*    water   = nullptr;
    Renderer* gfx     = nullptr;

    float* timeOfDay    = nullptr;   // hours, 0..24
    bool*  runClock     = nullptr;
    float* clockSpeed   = nullptr;   // hours per real second
    float* dirt         = nullptr;   // how much of the city's dirt is shown, 0..2
    bool*  showSkeleton = nullptr;
    bool*  showIK       = nullptr;
    bool*  demo         = nullptr;
    FitLife* fit        = nullptr;   // the player's body: fat, muscle, hunger

    // Read only, filled by the app each frame. Numbers rather than pointers to
    // the engines they came from: the panel has no business including the
    // traffic module to print how many cars are on the road.
    float dt = 0.0f;
    float fps = 0.0f;
    float bodyCoreC = 37.0f;
    float bodySkinC = 33.0f;
    int   fireBurning = 0;
    float fireHeat = 0.0f;
    int   npcCount = 0;
    int   trafficCars = 0;
    int   trafficStopped = 0;
    int   trafficWrecks = 0;
    float trafficSpeed = 0.0f;       // m/s, average
    int   debris = 0;

    bool        onlineOn = false;
    bool        onlineHost = false;
    int         onlinePeers = 0;
    const char* onlineStatus = "";
    char        onlineNames[8][16] = {};
    int         onlineNameCount = 0;
    bool        onlineCanStart = true;
    bool        onlineCanLeave = false;
    bool        onlineWantHost  = false;
    bool        onlineWantLan   = false;
    bool        onlineWantLeave = false;

    // Player car, the same numbers the HUD cluster is drawn from.
    bool  carDriving = false;
    float carSpeedKmh = 0.0f;
    int   carGear = 0;
    float carRpm = 0.0f;
    float carRpmMax = 7000.0f;
    bool  carAbs = false, carTcs = false, carEsc = false;
    int   carContacts = 0;
    int   carImpacts = 0;
    int   carScrapes = 0;

    // Requests back to the app, which does the work and clears them. A panel
    // that reset the character itself would be reaching across the whole app
    // from inside a draw call - and every one of these already has a key whose
    // behaviour must not be duplicated here, only asked for.
    bool resetCharacter = false;     // F9
    bool screenshot     = false;     // F12
    bool reloadShaders  = false;     // F5
    bool repairWorld    = false;     // G
    bool nextCar        = false;     // V
    bool closePanel     = false;     // the cross in the header, the same as `
};

class DevPanel {
public:
    static constexpr int kPageCount = 5;
    void toggle() { m_visible = !m_visible; }
    void setVisible(bool v) { m_visible = v; }
    bool visible() const { return m_visible; }
    // Which page is up. Only so `-dev <n>` can put a screenshot run on one.
    void setTab(int t) { m_tab = (t < 0 || t >= kPageCount) ? 0 : t; }

    // Lays the whole panel out and applies everything the user did to it.
    // Called every frame, open or not: the frame time graph has to have been
    // watching before the panel is opened to have anything to show.
    void build(DevUI& ui, DevBindings& b);

private:
    struct Look { PostSettings post; bool ao = true; bool pointShadows = true; RtSettings rays; };
    static Look readLook(Renderer& g);

    void pageWeather(DevUI& ui, DevBindings& b);
    void pageTime(DevUI& ui, DevBindings& b);
    void pageWorld(DevUI& ui, DevBindings& b);
    void pageRender(DevUI& ui, DevBindings& b);
    void pageDebug(DevUI& ui, DevBindings& b);

    bool  m_visible = false;
    int   m_tab = 0;
    // Where it was dragged to. Negative means "not placed yet": the first
    // frame puts it in the corner, in units of the font, whatever the DPI.
    float m_x = -1.0f, m_y = -1.0f;
    float m_scroll[kPageCount] = {};     // each page keeps its own place
    Look  m_look;                        // the picture this run started with
    bool  m_haveLook = false;

    // A couple of seconds of frame times, so a hitch is still on screen by the
    // time anyone looks up at it.
    static const int kHistory = 96;
    float m_frameMs[kHistory] = {};
    int   m_frameHead = 0;
};

} // namespace pm
