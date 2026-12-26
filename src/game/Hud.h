// =============================================================================
//  Hud.h - the play overlay, derived from numbers the rest of the game
//          already has.
//
//  The window title is a debug readout. This is what a player looks at: a
//  crosshair that IS the weapon's spread in pixels, a hitmarker that IS the
//  ShotResult, a prompt that IS nearDoor, a speedo that IS the chassis. None
//  of those numbers are invented here, and a test can check them without a
//  GPU - the draw list is just those values laid out on a rectangle.
//
//  Drawing, when somebody asks, goes through DevUI's overlay primitives so
//  the HUD and the dev panel share one vertex buffer and land on the tone
//  mapped back buffer together.
// =============================================================================
#pragma once
#include <cstdint>
#include "../core/Math.h"

namespace pm {

class DevUI;

struct HudFeed {
    int   screenW = 1280, screenH = 720;
    float fovY    = 1.047f;        // vertical FOV, radians
    float dt      = 1.0f / 60.0f;

    bool  armed     = false;
    bool  aiming    = false;
    bool  reloading = false;
    bool  empty     = false;
    float spreadRad = 0.004f;
    float ads       = 0.0f;
    int   ammo      = 0;
    int   reserve   = 0;
    const char* weaponName = "";
    const char* modeName   = "";

    float health = 100.0f;

    bool  driving  = false;
    bool  boarding = false;
    bool  nearDoor = false;
    float doorDist = 99.0f;
    float speedKmh = 0.0f;        // or miles, once the settings have been over it
    bool  miles = false;
    int   gear     = 0;
    float rpm      = 0.0f;
    float rpmMax   = 7000.0f;
    float wreck    = 0.0f;
    bool  absLit   = false;
    bool  tcsLit   = false;
    bool  escLit   = false;

    // One ShotResult this frame. count = bodies hit, value = damage, head
    // from the zone. Zero count means "no pull finished this frame".
    int   shotHits   = 0;
    float shotDamage = 0.0f;
    bool  shotHead   = false;

    // Wanted is a number the rest of the game already has. The stars are
    // that number, not a decoration - same contract as the crosshair.
    int   wantedStars     = 0;
    float wantedLose      = 0.0f;   // 0..1 toward dropping a star
    bool  wantedSeen      = false;
    bool  wantedSearching = false;
    bool  wantedBusted    = false;
    bool  wantedWasted    = false;

    // What he has. Shown by the HUD, so that it is gone with the rest of it under a menu.
    bool  moneyOn = false;
    int   money   = 0;

    // Quiet screen: what has not changed for a while steps back.
    bool  calm = false;

    const char* placeName = "";
    const char* district  = "";      // the line under it
    float clockHours = -1.0f;        // negative: no clock

    // The way to the marker on the map. turnSide: -1 left, +1 right, 0 none ahead.
    bool  navOn = false;
    float navLeft = 0.0f, turnDistance = 0.0f;
    int   turnSide = 0;
    const char* turnOnto = "";

    // Things other systems have to say this frame, one line each, newest last.
    static const int kNotes = 5;
    const char* notes[kNotes] = {};
    int   noteCount = 0;
    void  note(const char* s) { if (s && *s && noteCount < kNotes) notes[noteCount++] = s; }

    // The minimap's side in pixels, 0 when it is off: the health bar goes under it.
    float mapSide = 0.0f;

    // Session readout. Peers includes you. The string is the session's own
    // status line - joining, host address, timed out - not invented here.
    bool        onlineLive  = false;
    bool        onlineHost  = false;
    int         onlinePeers = 0;
    const char* onlineStatus = "";

    // Portrait framing puts the face on the reticle. The ticks stay off
    // until the chase camera is back.
    bool  hideReticle = false;
};

struct HudLayout {
    float cx = 0.0f, cy = 0.0f;
    float crosshairPx = 0.0f;     // gap from centre to a tick
    float tickLen     = 8.0f;
    float hitmark     = 0.0f;     // 0..1
    bool  hitHead     = false;
    float prompt      = 0.0f;     // 0..1
    float flash       = 0.0f;     // 0..1, damage vignette
    float health01    = 1.0f;
    float speedo01    = 0.0f;
    float rpm01       = 0.0f;
    bool  absOn = false, tcsOn = false, escOn = false;
    bool  showCrosshair = false;
    bool  showAmmo      = false;
    bool  showSpeedo    = false;
    bool  showHealth    = true;
    bool  showWanted    = false;
    int   stars         = 0;
    float lose01        = 0.0f;
    bool  wantedSeen    = false;
    bool  wantedBusted  = false;
    bool  wantedWasted  = false;
    float starFlash     = 0.0f;
    wchar_t ammo[48]       = {};
    wchar_t promptText[48] = {};
    wchar_t speedo[48]     = {};
    wchar_t gear[8]        = {};
    wchar_t wanted[40]     = {};
    wchar_t place[48]      = {};
    wchar_t online[56]     = {};
    float placeShow  = 1.0f;     // 0..1 each: how much of it is there, see HudFeed::calm
    float healthShow = 1.0f;
    float moneyShow  = 1.0f;
    float deltaShow  = 0.0f;
    int   money = 0, moneyDelta = 0;     // on its way to what he has; the last change
};

class Hud {
public:
    void reset();
    void update(const HudFeed& in);

    const HudLayout& layout() const { return m_lay; }
    const HudFeed&   last()   const { return m_in; }

    // Writes into the current DevUI frame. No-op if there is no overlay.
    void paint(DevUI& ui) const;

    // How far a cone of `spreadRad` opens on a screen of this height and FOV.
    // This is the whole of the crosshair: the ticks sit on that circle.
    static float spreadPixels(float spreadRad, float fovY, float screenH);

    static constexpr float kSpeedoMaxKmh = 240.0f;

private:
    void format();

    HudFeed   m_in;
    HudLayout m_lay;
    float m_hit = 0.0f;
    bool  m_hitHead = false;
    float m_prompt = 0.0f;
    float m_flash = 0.0f;
    float m_healthPrev = 100.0f;
    int   m_starsPrev = 0;
    float m_starFlash = 0.0f;
    float m_placeAge = 0.0f, m_healthAge = 0.0f, m_moneyAge = 0.0f, m_moneyNow = 0.0f, m_time = 0.0f;
    int   m_moneyHad = 0, m_moneyDelta = 0;
    bool  m_moneyKnown = false;
    wchar_t m_placeWas[48] = {};
};

} // namespace pm
