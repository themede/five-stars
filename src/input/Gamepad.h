// =============================================================================
//  Gamepad.h - one XInput pad, turned into the same numbers the rest of the
//  game already reads from the keyboard.
//
//  Window only knows keys and a mouse. A pad is a different object: two analog
//  sticks, two analog triggers, a handful of edges. Cutting those into the
//  window class would make every headless test pull Win32; leaving them here
//  means a test can inject a sample and never open a device.
//
//  Two things this module insists on, because they are what makes a pad feel
//  like a pad rather than like eight buttons with extra range:
//
//    * DEADZONES ARE RADIAL. An axial cutoff turns a circle into a plus-sign:
//      the stick snaps to the axes and a diagonal walk weaves. The inner
//      radius kills the rest position as a disc, the outer radius remaps the
//      remaining ring onto the unit circle so a full tilt is still 1.
//    * LOOK IS NOT MOVE. The right stick is a rate, the left stick is a
//      direction. They get different deadzones, and look gets an optional
//      expo so a small deflection is a glance and a large one is a whip.
//
//  Rumble is a decaying pair of motors, not a boolean. A rifle pulse and a
//  crash can overlap: the louder of each motor wins, then both fade.
//
//  Units: sticks -1..1, triggers 0..1, look rates rad/s, rumble 0..1.
// =============================================================================
#pragma once
#include "../core/Math.h"

namespace pm {

enum class PadButton : unsigned {
    DpadUp        = 1u << 0,
    DpadDown      = 1u << 1,
    DpadLeft      = 1u << 2,
    DpadRight     = 1u << 3,
    Start         = 1u << 4,
    Back          = 1u << 5,
    LThumb        = 1u << 6,
    RThumb        = 1u << 7,
    LShoulder     = 1u << 8,
    RShoulder     = 1u << 9,
    A             = 1u << 12,
    B             = 1u << 13,
    X             = 1u << 14,
    Y             = 1u << 15,
};

// Raw hardware sample, after the XInput range has been scaled to -1..1 / 0..1
// and BEFORE the deadzone. Tests write this; the poller writes it from the pad.
struct GamepadRaw {
    float lx = 0, ly = 0;          // left stick, +ly = stick up = world +Z
    float rx = 0, ry = 0;          // right stick, same convention
    float lt = 0, rt = 0;          // triggers
    unsigned buttons = 0;
    bool  connected = false;
};

struct Stick {
    float x = 0, y = 0;            // after the deadzone, unit disc
    float mag = 0;                 // 0..1
};

// What a driver reads off the pad. Same four numbers Chassis already takes
// from WASD / Space, so the car does not grow a second input path.
struct PadDrive {
    float throttle  = 0;           // right trigger
    float brake     = 0;           // left trigger
    float steer     = 0;           // left stick X, -1 left .. +1 right
    float handbrake = 0;           // A, 0 or 1
};

struct GamepadSettings {
    float moveDead  = 0.24f;       // inner radius, left stick (XInput default)
    float lookDead  = 0.265f;      // inner radius, right stick
    float outer     = 0.98f;       // past this the stick is treated as maxed
    float trigDead  = 0.12f;       // XInput trigger threshold, as 0..1
    float lookExpo  = 1.35f;       // 1 = linear, >1 tames the centre
    float lookYaw   = 2.40f;       // rad/s at full right-stick deflection
    float lookPitch = 1.65f;
    float adsLook   = 0.38f;       // look scale while the left trigger is held
    float walkMag   = 0.42f;       // below this the left stick is a walk
    float sprintMag = 0.92f;       // and a full tilt with RB is a sprint
    int   userIndex = 0;           // XInput slot, 0..3
};

class Gamepad {
public:
    GamepadSettings settings;

    void reset();

    // Read the pad. When a sample has been injected this frame, that sample
    // wins and XInput is not touched - which is how the tests stay headless.
    void poll();

    // Software pad. Stays in force until clearInject(), so a replay or a test
    // can feed a whole sequence without the real device fighting it.
    void inject(const GamepadRaw& raw);
    void clearInject();
    bool injecting() const { return m_inject; }

    void update(float dt);         // rumble decay; call once a frame after poll

    // ---- sticks / triggers ------------------------------------------------
    bool  connected() const { return m_raw.connected; }
    const Stick& move() const { return m_move; }
    const Stick& look() const { return m_look; }
    float leftTrigger()  const { return m_lt; }
    float rightTrigger() const { return m_rt; }

    // Left stick as a world XZ walk, camera-relative. `camF` / `camR` are the
    // same vectors WASD is added to. Length is at most 1, so mixing a key and
    // a stick cannot produce a faster sprint than either one alone.
    Vec3 moveWorld(const Vec3& camF, const Vec3& camR) const;
    Vec3 moveWorld(const Vec3& camF, const Vec3& camR,
                   bool keyW, bool keyA, bool keyS, bool keyD) const;

    // Right stick as a look rate, rad/s. Pitch follows the engine's mouse
    // convention (positive pitch looks down) so a caller can add this to the
    // same accumulators the raw mouse writes.
    void lookRates(float& yawRate, float& pitchRate, bool ads) const;

    // 0 walk, 1 run, 2 sprint - the same three gaits Character already has.
    // LB forces a walk, RB a sprint, otherwise the stick magnitude decides.
    int gait() const;

    PadDrive asDrive() const;

    // ---- buttons ----------------------------------------------------------
    bool down(PadButton b)    const;
    bool pressed(PadButton b) const;   // down this frame, up last frame
    bool released(PadButton b) const;

    // ---- rumble -----------------------------------------------------------
    // `lo` is the heavy motor (crashes, engine), `hi` the light one (shots).
    // Overlapping pulses take the louder of each and the longer of the times.
    void pulse(float lo, float hi, float seconds);
    float rumbleLo() const { return m_lo; }
    float rumbleHi() const { return m_hi; }

    const GamepadRaw& raw() const { return m_raw; }

private:
    Stick applyStick(float x, float y, float inner, bool expo) const;
    float applyTrigger(float t) const;
    void  applyRaw(const GamepadRaw& raw);
    bool  readDevice(GamepadRaw& out) const;
    void  writeMotors() const;

    GamepadRaw m_raw;
    Stick  m_move, m_look;
    float  m_lt = 0, m_rt = 0;
    unsigned m_buttons = 0, m_buttonsPrev = 0;
    bool   m_inject = false;
    GamepadRaw m_injected;

    float  m_lo = 0, m_hi = 0;
    float  m_loT = 0, m_hiT = 0;
    float  m_retry = 0;            // seconds until the next probe if unplugged
};

} // namespace pm
