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

struct StartMenu {
    std::vector<MenuItem> items;
    int selected = 0;

    // One step of input. Returns the item chosen this frame, -1 for none.
    int  update(const DevUIInput& in, float w, float h, const DevUI& ui);
    void draw(DevUI& ui, float w, float h, float time) const;

    struct Box { float x, y, w, h; };
    Box itemBox(int i, float w, float h, const DevUI& ui) const;
};

// `done` 0..1 and what is being built right now.
void drawLoading(DevUI& ui, float w, float h, const wchar_t* place, const wchar_t* what, float done);

} // namespace pm
