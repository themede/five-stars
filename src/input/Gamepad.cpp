#include "Gamepad.h"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace pm {

#ifdef _WIN32
// Enough of XInput to poll one pad without linking xinput.lib. The game's
// CMake line is already a pile of D3D libs; a missing xinput on a build box
// must not be the reason the exe does not link.
struct XiVibration { unsigned short lo, hi; };
struct XiGamepad {
    unsigned short buttons;
    unsigned char  lt, rt;
    short lx, ly, rx, ry;
};
struct XiState { unsigned packet; XiGamepad pad; };

using XiGetState = unsigned long (__stdcall*)(unsigned long, XiState*);
using XiSetState = unsigned long (__stdcall*)(unsigned long, XiVibration*);

static XiGetState g_get = nullptr;
static XiSetState g_set = nullptr;
static bool       g_tried = false;

static void bindXInput() {
    if (g_tried) return;
    g_tried = true;
    const wchar_t* names[] = { L"xinput1_4.dll", L"xinput1_3.dll", L"xinput9_1_0.dll" };
    for (const wchar_t* n : names) {
        HMODULE m = LoadLibraryW(n);
        if (!m) continue;
        g_get = (XiGetState)GetProcAddress(m, "XInputGetState");
        g_set = (XiSetState)GetProcAddress(m, "XInputSetState");
        if (g_get) return;
        g_get = nullptr;
        g_set = nullptr;
    }
}

static constexpr unsigned kXiNotConnected = 1167u;   // ERROR_DEVICE_NOT_CONNECTED
#endif

void Gamepad::reset() {
    m_raw = GamepadRaw{};
    m_injected = GamepadRaw{};
    m_move = Stick{};
    m_look = Stick{};
    m_lt = m_rt = 0.0f;
    m_buttons = m_buttonsPrev = 0;
    m_inject = false;
    m_lo = m_hi = m_loT = m_hiT = 0.0f;
    m_retry = 0.0f;
}

void Gamepad::inject(const GamepadRaw& raw) {
    m_inject = true;
    m_injected = raw;
}

void Gamepad::clearInject() {
    m_inject = false;
    m_retry = 0.0f;
}

void Gamepad::poll() {
    m_buttonsPrev = m_buttons;
    if (m_inject) {
        applyRaw(m_injected);
        return;
    }

#ifdef _WIN32
    if (m_retry > 0.0f) {
        // Unplugged: do not hammer XInput every frame. A disconnected slot is
        // cheap-ish, but four of them every frame on a laptop without a pad
        // is a measured stall, and we only ever talk to one slot.
        applyRaw(GamepadRaw{});
        return;
    }
    GamepadRaw raw;
    if (!readDevice(raw)) {
        raw = GamepadRaw{};
        m_retry = 0.40f;
    }
    applyRaw(raw);
#else
    applyRaw(GamepadRaw{});
#endif
}

void Gamepad::update(float dt) {
    dt = clampf(dt, 0.0f, 0.10f);
    if (m_retry > 0.0f) m_retry = std::max(0.0f, m_retry - dt);

    auto decay = [&](float& v, float& t) {
        if (t <= 0.0f) { v = 0.0f; t = 0.0f; return; }
        t -= dt;
        if (t <= 0.0f) { v = 0.0f; t = 0.0f; return; }
        // Motors fade instead of clicking off: a crash that lasts 0.4 s is
        // still a rumble at 0.3 s, just a quieter one.
        v *= std::exp(-4.0f * dt);
        if (v < 0.01f) { v = 0.0f; t = 0.0f; }
    };
    decay(m_lo, m_loT);
    decay(m_hi, m_hiT);
    writeMotors();
}

void Gamepad::pulse(float lo, float hi, float seconds) {
    lo = saturate(lo);
    hi = saturate(hi);
    seconds = std::max(0.0f, seconds);
    if (lo >= m_lo) { m_lo = lo; m_loT = std::max(m_loT, seconds); }
    if (hi >= m_hi) { m_hi = hi; m_hiT = std::max(m_hiT, seconds); }
    writeMotors();
}

bool Gamepad::down(PadButton b) const {
    const unsigned m = (unsigned)b;
    return (m_buttons & m) != 0;
}

bool Gamepad::pressed(PadButton b) const {
    const unsigned m = (unsigned)b;
    return (m_buttons & m) != 0 && (m_buttonsPrev & m) == 0;
}

bool Gamepad::released(PadButton b) const {
    const unsigned m = (unsigned)b;
    return (m_buttons & m) == 0 && (m_buttonsPrev & m) != 0;
}

Vec3 Gamepad::moveWorld(const Vec3& camF, const Vec3& camR) const {
    const Vec3 f = normalizeSafe(Vec3(camF.x, 0.0f, camF.z), Vec3(0, 0, 1));
    const Vec3 r = normalizeSafe(Vec3(camR.x, 0.0f, camR.z), Vec3(1, 0, 0));
    return r * m_move.x + f * m_move.y;
}

Vec3 Gamepad::moveWorld(const Vec3& camF, const Vec3& camR,
                        bool keyW, bool keyA, bool keyS, bool keyD) const {
    Vec3 key;
    const Vec3 f = normalizeSafe(Vec3(camF.x, 0.0f, camF.z), Vec3(0, 0, 1));
    const Vec3 r = normalizeSafe(Vec3(camR.x, 0.0f, camR.z), Vec3(1, 0, 0));
    if (keyW) key += f;
    if (keyS) key -= f;
    if (keyD) key += r;
    if (keyA) key -= r;
    if (lengthXZ(key) > 1e-6f) key = normalize(Vec3(key.x, 0, key.z));
    Vec3 m = moveWorld(camF, camR) + key;
    const float l = lengthXZ(m);
    if (l > 1.0f) m *= (1.0f / l);
    m.y = 0.0f;
    return m;
}

void Gamepad::lookRates(float& yawRate, float& pitchRate, bool ads) const {
    const float s = ads ? settings.adsLook : 1.0f;
    yawRate   = m_look.x * settings.lookYaw   * s;
    pitchRate = -m_look.y * settings.lookPitch * s;
}

int Gamepad::gait() const {
    if (down(PadButton::LShoulder)) return 0;
    if (down(PadButton::RShoulder)) return 2;
    if (m_move.mag < 1e-4f) return 1;
    if (m_move.mag < settings.walkMag) return 0;
    if (m_move.mag >= settings.sprintMag) return 2;
    return 1;
}

PadDrive Gamepad::asDrive() const {
    PadDrive d;
    d.throttle  = m_rt;
    d.brake     = m_lt;
    d.steer     = m_move.x;
    d.handbrake = down(PadButton::A) ? 1.0f : 0.0f;
    return d;
}

Stick Gamepad::applyStick(float x, float y, float inner, bool expo) const {
    Stick s;
    const float mag = std::sqrt(x * x + y * y);
    const float outer = std::max(settings.outer, inner + 0.02f);
    if (mag <= inner) return s;

    const float t = saturate((mag - inner) / (outer - inner));
    float out = t;
    if (expo && settings.lookExpo > 1.0f)
        out = std::pow(t, settings.lookExpo);
    // Direction from the raw vector so a diagonal stays a diagonal; magnitude
    // from the remapped ring so the rest position cannot leak a crawl.
    const float inv = 1.0f / mag;
    s.x = x * inv * out;
    s.y = y * inv * out;
    s.mag = out;
    return s;
}

float Gamepad::applyTrigger(float t) const {
    const float d = settings.trigDead;
    if (t <= d) return 0.0f;
    return saturate((t - d) / (1.0f - d));
}

void Gamepad::applyRaw(const GamepadRaw& raw) {
    m_raw = raw;
    if (!raw.connected) {
        m_move = Stick{};
        m_look = Stick{};
        m_lt = m_rt = 0.0f;
        m_buttons = 0;
        return;
    }
    m_move = applyStick(raw.lx, raw.ly, settings.moveDead, false);
    m_look = applyStick(raw.rx, raw.ry, settings.lookDead, true);
    m_lt = applyTrigger(raw.lt);
    m_rt = applyTrigger(raw.rt);
    m_buttons = raw.buttons;
    m_retry = 0.0f;
}

bool Gamepad::readDevice(GamepadRaw& out) const {
    out = GamepadRaw{};
#ifdef _WIN32
    bindXInput();
    if (!g_get) return false;
    XiState st{};
    const unsigned long err = g_get((unsigned long)settings.userIndex, &st);
    if (err == kXiNotConnected) return false;
    if (err != 0) return false;
    auto axis = [](short v) -> float {
        // The negative side has one extra count. Keep the disc circular
        // instead of letting a full left-tilt read as 1.00003.
        const float n = (v < 0) ? 32768.0f : 32767.0f;
        return clampf((float)v / n, -1.0f, 1.0f);
    };
    out.lx = axis(st.pad.lx);
    out.ly = axis(st.pad.ly);
    out.rx = axis(st.pad.rx);
    out.ry = axis(st.pad.ry);
    out.lt = (float)st.pad.lt / 255.0f;
    out.rt = (float)st.pad.rt / 255.0f;
    out.buttons = st.pad.buttons;
    out.connected = true;
    return true;
#else
    (void)out;
    return false;
#endif
}

void Gamepad::writeMotors() const {
#ifdef _WIN32
    if (m_inject || !m_raw.connected) return;
    bindXInput();
    if (!g_set) return;
    XiVibration v{};
    v.lo = (unsigned short)(saturate(m_lo) * 65535.0f + 0.5f);
    v.hi = (unsigned short)(saturate(m_hi) * 65535.0f + 0.5f);
    g_set((unsigned long)settings.userIndex, &v);
#else
    (void)0;
#endif
}

} // namespace pm
