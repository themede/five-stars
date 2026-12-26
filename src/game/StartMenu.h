// =============================================================================
//  StartMenu.h - what the player sees before there is a world.
//
//  A district is minutes of geometry, so it is chosen before any of it is built:
//  the menu needs a window, the device and the overlay, and nothing else. The
//  same page then stays up as the loading screen, with a bar that says how far
//  along it really is.
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include "../render/DevUI.h"

namespace pm {

struct MenuItem {
    std::wstring title, line, hint;    // hint: drawn at the right, dim
    bool enabled = true;
};

// A line under the items: one thing out of a few, changed in place.
struct MenuOption {
    std::wstring title;
    std::vector<std::wstring> values;
    int picked = 0;
};

struct StartMenu {
    std::wstring heading = L"Choose where to start";
    std::vector<MenuItem> items;
    std::vector<MenuOption> options;
    int fromSave = -1;                 // the item that brings its own answers to the options
    int selected = 0;                  // the items, then the options

    // One step of input. Returns the item chosen this frame, -1 for none.
    int  update(const DevUIInput& in, float w, float h, const DevUI& ui);
    void draw(DevUI& ui, float w, float h, float time) const;

    struct Box { float x, y, w, h; };
    float m_mouseX = -1.0f, m_mouseY = -1.0f;      // where it was a frame ago
    Box itemBox(int i, float w, float h, const DevUI& ui) const;
    Box optionBox(int i, float w, float h, const DevUI& ui) const;
};

// `done` 0..1 and what is being built right now.
void drawLoading(DevUI& ui, float w, float h, const wchar_t* place, const wchar_t* what, float done);

} // namespace pm
