#include "Window.h"
#include <windowsx.h>
#include <cstring>

namespace pm {

static const wchar_t* kClassName = L"PersonEngineWindow";

LRESULT CALLBACK Window::wndProcStatic(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    Window* self = nullptr;
    if (msg == WM_NCCREATE) {
        CREATESTRUCTW* cs = reinterpret_cast<CREATESTRUCTW*>(lp);
        self = static_cast<Window*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        self->m_hwnd = hwnd;
    } else {
        self = reinterpret_cast<Window*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    }
    if (self) return self->wndProc(hwnd, msg, wp, lp);
    return DefWindowProcW(hwnd, msg, wp, lp);
}

LRESULT Window::wndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CLOSE:
    case WM_DESTROY:
        m_shouldQuit = true;
        return 0;

    // Windows keeps a window inside the desktop. A measurement asks for the size
    // it means, and 1440p has to be measurable on a 1080p monitor.
    case WM_GETMINMAXINFO:
        if (wcsstr(GetCommandLineW(), L"-bench")) {
            reinterpret_cast<MINMAXINFO*>(lp)->ptMaxTrackSize = { 16384, 16384 };
            return 0;
        }
        break;
    case WM_SIZE:
        if (wp != SIZE_MINIMIZED) {
            int w = LOWORD(lp), h = HIWORD(lp);
            if (w > 0 && h > 0 && (w != m_width || h != m_height)) {
                m_width = w; m_height = h; m_resized = true;
            }
        }
        return 0;

    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
        if (wp < 256) m_keys[wp] = true;
        if (wp == VK_F4 && (GetKeyState(VK_MENU) & 0x8000)) m_shouldQuit = true;
        return 0;

    case WM_KEYUP:
    case WM_SYSKEYUP:
        if (wp < 256) m_keys[wp] = false;
        return 0;

    case WM_MOUSEMOVE:
        m_mouseX = (float)GET_X_LPARAM(lp);
        m_mouseY = (float)GET_Y_LPARAM(lp);
        return 0;

    case WM_LBUTTONDOWN:
        m_keys[VK_LBUTTON] = true;
        if (!m_captured && m_clickToCapture) setMouseCaptured(true);
        return 0;
    case WM_LBUTTONUP:   m_keys[VK_LBUTTON] = false; return 0;
    case WM_RBUTTONDOWN: m_keys[VK_RBUTTON] = true;  return 0;
    case WM_RBUTTONUP:   m_keys[VK_RBUTTON] = false; return 0;

    case WM_MBUTTONDOWN: m_keys[VK_MBUTTON] = true;  return 0;
    case WM_MBUTTONUP:   m_keys[VK_MBUTTON] = false; return 0;
    case WM_XBUTTONDOWN: m_keys[GET_XBUTTON_WPARAM(wp) == XBUTTON1 ? VK_XBUTTON1 : VK_XBUTTON2] = true;  return TRUE;
    case WM_XBUTTONUP:   m_keys[GET_XBUTTON_WPARAM(wp) == XBUTTON1 ? VK_XBUTTON1 : VK_XBUTTON2] = false; return TRUE;

    case WM_MOUSEWHEEL:
        m_wheel += (float)GET_WHEEL_DELTA_WPARAM(wp) / (float)WHEEL_DELTA;
        return 0;

    case WM_INPUT: {
        if (!m_captured) break;
        UINT size = 0;
        GetRawInputData((HRAWINPUT)lp, RID_INPUT, nullptr, &size, sizeof(RAWINPUTHEADER));
        if (size == 0 || size > 1024) break;
        BYTE buf[1024];
        if (GetRawInputData((HRAWINPUT)lp, RID_INPUT, buf, &size, sizeof(RAWINPUTHEADER)) != size) break;
        RAWINPUT* ri = reinterpret_cast<RAWINPUT*>(buf);
        if (ri->header.dwType == RIM_TYPEMOUSE &&
            (ri->data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE) == 0) {
            m_mouseDX += (float)ri->data.mouse.lLastX;
            m_mouseDY += (float)ri->data.mouse.lLastY;
        }
        break;
    }

    case WM_KILLFOCUS:
        std::memset(m_keys, 0, sizeof(m_keys));
        setMouseCaptured(false);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

bool Window::create(const wchar_t* title, int width, int height, bool borderless) {
    int left = CW_USEDEFAULT, top = CW_USEDEFAULT;
    if (borderless) {
        MONITORINFO mi = {};
        mi.cbSize = sizeof(mi);
        const POINT origin = { 0, 0 };
        if (GetMonitorInfoW(MonitorFromPoint(origin, MONITOR_DEFAULTTOPRIMARY), &mi)) {
            left = mi.rcMonitor.left;  width  = mi.rcMonitor.right - mi.rcMonitor.left;
            top  = mi.rcMonitor.top;   height = mi.rcMonitor.bottom - mi.rcMonitor.top;
        } else borderless = false;
    }
    m_width = width; m_height = height;

    WNDCLASSEXW wc = {};
    wc.cbSize        = sizeof(wc);
    wc.style         = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
    wc.lpfnWndProc   = &Window::wndProcStatic;
    wc.hInstance     = GetModuleHandleW(nullptr);
    wc.hCursor       = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = kClassName;
    if (!RegisterClassExW(&wc)) return false;

    RECT r = { 0, 0, width, height };
    const DWORD style = borderless ? WS_POPUP : WS_OVERLAPPEDWINDOW;
    AdjustWindowRect(&r, style, FALSE);

    m_hwnd = CreateWindowExW(0, kClassName, title, style,
                             left, top,
                             r.right - r.left, r.bottom - r.top,
                             nullptr, nullptr, wc.hInstance, this);
    if (!m_hwnd) return false;

    // Raw mouse input for smooth, unaccelerated camera look.
    RAWINPUTDEVICE rid = {};
    rid.usUsagePage = 0x01;
    rid.usUsage     = 0x02;       // mouse
    rid.dwFlags     = 0;
    rid.hwndTarget  = m_hwnd;
    RegisterRawInputDevices(&rid, 1, sizeof(rid));

    // A scripted photograph draws into its own image and never needs to be
    // seen. Showing it would take the screen from whoever is playing.
    const wchar_t* cmd = GetCommandLineW();
    if (!wcsstr(cmd, L"-shot") || wcsstr(cmd, L"-show")) ShowWindow(m_hwnd, SW_SHOW);
    UpdateWindow(m_hwnd);
    return true;
}

void Window::destroy() {
    setMouseCaptured(false);
    if (m_hwnd) { DestroyWindow(m_hwnd); m_hwnd = nullptr; }
    UnregisterClassW(kClassName, GetModuleHandleW(nullptr));
}

void Window::beginFrame() {
    std::memcpy(m_keysPrev, m_keys, sizeof(m_keys));
    m_mouseDX = m_mouseDY = 0.0f;
    m_wheel = 0.0f;
}

bool Window::pumpMessages() {
    MSG msg;
    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
        if (msg.message == WM_QUIT) m_shouldQuit = true;
    }
    // Keep the cursor pinned to the window centre while captured.
    if (m_captured && GetForegroundWindow() == m_hwnd) {
        RECT rc;
        GetClientRect(m_hwnd, &rc);
        POINT c = { (rc.right - rc.left) / 2, (rc.bottom - rc.top) / 2 };
        ClientToScreen(m_hwnd, &c);
        SetCursorPos(c.x, c.y);
    }
    return !m_shouldQuit;
}

bool Window::resized() {
    bool r = m_resized;
    m_resized = false;
    return r;
}

void Window::setTitle(const std::wstring& s) {
    if (m_hwnd) SetWindowTextW(m_hwnd, s.c_str());
}

void Window::setMouseCaptured(bool capture) {
    if (capture == m_captured) return;
    m_captured = capture;
    if (capture) {
        while (ShowCursor(FALSE) >= 0) {}
    } else {
        while (ShowCursor(TRUE) < 0) {}
        // Whoever takes the free cursor next wants to know where it is on the
        // frame it is handed over, not after the first mouse move.
        POINT p;
        if (m_hwnd && GetCursorPos(&p) && ScreenToClient(m_hwnd, &p)) {
            m_mouseX = (float)p.x; m_mouseY = (float)p.y;
        }
    }
}

} // namespace pm
