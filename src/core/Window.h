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
    // By the default name of the key: the player may have moved it (KeyMap.h).
    bool keyDown(int vk)     const { return !m_muted && rawDown(keyMap().physical(vk)); }
    bool keyPressed(int vk)  const { return !m_muted && rawPressed(keyMap().physical(vk)); }
    // The key itself, for menus: arrows, Enter, Escape and the click on a
    // button stay where they are whatever the game's keys are set to.
    bool rawDown(int vk)     const { return m_keys[vk & 0xFF]; }
    bool rawPressed(int vk)  const { return m_keys[vk & 0xFF] && !m_keysPrev[vk & 0xFF]; }
    int  anyPressed()        const { for (int i = 1; i < 256; ++i) if (rawPressed(i)) return i; return 0; }
    // While a menu is up the game hears no keys at all.
    void setKeysMuted(bool on) { m_muted = on; }
    float mouseDX() const { return m_mouseDX; }
    float mouseDY() const { return m_mouseDY; }
    float wheel()   const { return m_wheel; }
    // Cursor in client pixels. Only meaningful while the mouse is free: once it
    // is captured it is pinned to the centre of the window every frame.
    float mouseX()  const { return m_mouseX; }
    float mouseY()  const { return m_mouseY; }

    void beginFrame();                     // latch previous key state, clear deltas
    void setMouseCaptured(bool capture);
    bool mouseCaptured() const { return m_captured; }
    // A click normally takes the mouse back for the camera. Anything that owns
    // the free cursor - the dev panel - turns that off while it is up, or the
    // first click on a checkbox would be spent grabbing the mouse instead.
    void setClickToCapture(bool on) { m_clickToCapture = on; }
    bool clickToCapture() const { return m_clickToCapture; }

private:
    static LRESULT CALLBACK wndProcStatic(HWND, UINT, WPARAM, LPARAM);
    LRESULT wndProc(HWND, UINT, WPARAM, LPARAM);

    HWND m_hwnd = nullptr;
    int  m_width = 1280, m_height = 720;
    bool m_shouldQuit = false;
    bool m_resized = false;
    bool m_captured = false;

    bool  m_clickToCapture = true;
    bool  m_muted = false;

    bool  m_keys[256]     = {};
    bool  m_keysPrev[256] = {};
    float m_mouseDX = 0, m_mouseDY = 0, m_wheel = 0;
    float m_mouseX = -1, m_mouseY = -1;
};

} // namespace pm
