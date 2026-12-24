// =============================================================================
//  Window.h - Win32 window + keyboard/mouse input (raw input for mouse look).
// =============================================================================
#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <string>
#include "KeyMap.h"
#include "../input/Keys.h"

namespace pm {

class Window {
public:
    // `borderless` covers the whole monitor and ignores the size: what a player
    // means by full screen, without taking the display mode away from Windows.
    bool create(const wchar_t* title, int width, int height, bool borderless = false);
    void destroy();

    // Pumps messages. Returns false when the app should quit.
    bool pumpMessages();

    HWND hwnd()   const { return m_hwnd; }
    int  width()  const { return m_width; }
    int  height() const { return m_height; }
    bool resized();                        // consumes the resize flag
    bool resizePending() const { return m_resized; }
    void setTitle(const std::wstring& s);

    // ---- input ----
    // By the default name of the key: the player may have moved it. While muted
    // nobody touches anything: a full screen page owns the input, the game runs on.
    bool keyDown(int vk)     const { return !m_muted && rawDown(physical(vk)); }
    bool keyPressed(int vk)  const { return !m_muted && rawPressed(physical(vk)); }
    // The key itself, for menus: arrows, Enter and Escape stay where they are.
    bool rawDown(int vk)     const { return m_keys.down(vk); }
    bool rawPressed(int vk)  const { return m_keys.pressed(vk); }
    // As if the key went down this frame, for runs nobody sits at. After pumpMessages.
    void tapKey(int vk) { m_keys.press(physical(vk)); m_tapped = vk; }
    void endTap() { if (m_tapped) m_keys.release(physical(m_tapped)); m_tapped = 0; }
    // map[what is asked for] = the key to look at: 256 bytes that outlive this, or null.
    void setKeyMap(const uint8_t* map) { m_map = map; }
    float mouseDX() const { return m_muted ? 0.0f : m_mouseDX; }
    float mouseDY() const { return m_muted ? 0.0f : m_mouseDY; }
    float wheel()   const { return m_muted ? 0.0f : m_wheel; }
    void  setMuted(bool on) { m_muted = on; }
    // Cursor in client pixels. Only meaningful while the mouse is free: once it
    // is captured it is pinned to the centre of the window every frame.
    float mouseX()  const { return m_mouseX; }
    float mouseY()  const { return m_mouseY; }

    void beginFrame();                     // forget the presses already seen, clear deltas
    void setMouseCaptured(bool capture);
    bool mouseCaptured() const { return m_captured; }
    // A click normally takes the mouse back for the camera. Anything that owns
    // the free cursor - the dev panel - turns that off while it is up, or the
    // first click on a checkbox would be spent grabbing the mouse instead.
    void setClickToCapture(bool on) { m_clickToCapture = on; }
    bool clickToCapture() const { return m_clickToCapture; }

private:
    int physical(int vk) const { return m_map ? m_map[vk & 0xFF] : vk & 0xFF; }
    const uint8_t* m_map = nullptr;
    static LRESULT CALLBACK wndProcStatic(HWND, UINT, WPARAM, LPARAM);
    LRESULT wndProc(HWND, UINT, WPARAM, LPARAM);

    HWND m_hwnd = nullptr;
    int  m_width = 1280, m_height = 720;
    bool m_shouldQuit = false;
    bool m_resized = false;
    bool m_captured = false;
    bool m_muted = false;
    int  m_tapped = 0;

    bool  m_clickToCapture = true;

    Keys  m_keys;
    float m_mouseDX = 0, m_mouseDY = 0, m_wheel = 0;
    float m_mouseX = -1, m_mouseY = -1;
};

} // namespace pm
