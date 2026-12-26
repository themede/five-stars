// =============================================================================
//  Dresser.h - the clothes page of the character screen (Tab, or -select).
//
//  Two columns: the person and the eleven kinds of clothing, then every item of
//  the kind on show with its colours under it. Arrows or the mouse; whatever is
//  picked is on the person in the same frame. This file only edits an Outfit:
//  main.cpp owns the wardrobe, puts the outfit on, and keeps or drops it.
// =============================================================================
#pragma once
#include "../render/DevUI.h"
#include "Wardrobe.h"

namespace pm {

struct DresserInput {
    bool up = false, down = false, left = false, right = false, colourBack = false, colourOn = false;
    bool mouseDown = false, mouseClicked = false; float mouseX = -1, mouseY = -1, wheel = 0;
};

class Dresser {
public:
    std::wstring hair;             // lines about the hair, for the bottom of the panel; empty: none
    int   row = 0;                 // 0: who it is, 1 + WearSlot: a kind of clothing
    float turn = 0, zoom = 1;      // the person turned by dragging beside the panel, the wheel
    float height = 0.99f, reach = 2.65f;     // where the camera looks and from how far: glides to what the row is about

    // Keys, clicks and the camera. True when the outfit or the person changed.
    bool update(const DresserInput& in, float dt, bool& woman, Outfit& outfit);
    // The two columns; the rectangles drawn are what the next update() is clicked on.
    void draw(DevUI& ui, float screenW, float screenH, bool woman, const Outfit& outfit, bool ready);
    void open() { turn = 0; zoom = 1; m_scroll = 0; m_shown = -1; }

private:
    enum Kind { HIT_ROW, HIT_PERSON, HIT_ITEM, HIT_DYE };
    struct Hit { DevUI::Rect r; int kind, value; };
    std::vector<Hit> m_hits; DevUI::Rect m_panel;
    int m_scroll = 0, m_shown = -1, m_visible = 12; bool m_drag = false; float m_lastX = 0, m_mx = -1, m_my = -1;
};

} // namespace pm
