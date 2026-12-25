// =============================================================================
//  devui_panel.cpp - does the dev panel's widget layer actually do what a
//                    click on it looks like it did?
//
//  The panel has no simulation in it, so nothing here is about physics. What
//  it IS about is a class of bug you cannot see in a screenshot: a row that
//  draws in the right place and reads the mouse in the wrong one. An immediate
//  mode widget lays itself out and hit tests itself in the same call, which is
//  what makes that mistake so easy and so invisible - the panel looks perfect
//  and the checkbox one row up is the one that toggles.
//
//  So every check here aims a synthetic click at the rectangle the layout
//  itself reported, one frame later, exactly as a user would: see the frame,
//  click what you saw. No device is created - DevUI::initHeadless gives it
//  metrics and nothing else, and nothing in this file reaches the GPU.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /I%VULKAN_SDK%\Include tests\devui_panel.cpp
//        src\render\DevUI.cpp src\render\ShaderUtil.cpp src\gpu\Gfx.cpp src\gpu\Vk.cpp
//        /Fobuild\tobj\ /Fe:build\devui_panel.exe
//        user32.lib gdi32.lib
// =============================================================================
#include <cstdio>
#include <cmath>
#include "../src/render/DevUI.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-52s got %.4f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-52s %.4f\n", what, got);
}
static void checkNear(double v, double want, double tol, const char* what) {
    check(std::fabs(v - want) <= tol, what, v);
}

// Everything the test panel can change, in one place, so a check can look at
// the variable the widget was pointed at rather than at the widget.
struct Model {
    bool  flag = false;
    float value = 5.0f;
    int   choice = 0;
    int   pressed = -1;
    bool  sectionOpen = true;
    int   tab = 0;
    float px = 10.0f, py = 10.0f;      // the panel's own corner: it is draggable
    float history[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };
};

// The rectangle each row landed in, as the layout itself reported it.
struct Layout {
    DevUI::Rect section, check1, slider, track, option, buttons;
};

static const wchar_t* const kChoices[] = { L"one", L"two", L"three" };
static const wchar_t* const kButtons[] = { L"left", L"right" };

// One frame of the same panel. The panel never changes shape between frames,
// which is what makes "click where the last frame drew it" a fair test.
static Layout frame(DevUI& ui, Model& m, const DevUIInput& in) {
    Layout L;
    m.pressed = -1;
    ui.begin(1280, 720, in);
    ui.beginPanel(L"dev", &m.px, &m.py, 320.0f);
    if (ui.section(L"group", &m.sectionOpen)) {
        L.section = ui.lastRow();
        ui.checkbox(L"flag", &m.flag);                        L.check1  = ui.lastRow();
        ui.slider(L"value", &m.value, 0.0f, 10.0f, L"%.2f");  L.slider  = ui.lastRow();
                                                              L.track   = ui.lastTrack();
        ui.option(L"choice", &m.choice, kChoices, 3);         L.option  = ui.lastRow();
        m.pressed = ui.buttons(kButtons, 2);                  L.buttons = ui.lastRow();
    } else {
        L.section = ui.lastRow();
    }
    ui.endPanel();
    ui.end();
    return L;
}

// The other shape the panel comes in: a tab strip over one page at a time.
// Kept separate from frame() so the widget numbering the keyboard test relies
// on is not at the mercy of how many tabs there happen to be.
struct TabLayout { DevUI::Rect title, tabs, row; };

static const wchar_t* const kTabNames[] = { L"one", L"two" };

static TabLayout frameTabs(DevUI& ui, Model& m, const DevUIInput& in) {
    TabLayout L;
    ui.begin(1280, 720, in);
    ui.beginPanel(L"dev", &m.px, &m.py, 320.0f);
    L.title = DevUI::Rect{ m.px, m.py, 320.0f, ui.rowHeight() };
    ui.tabs(kTabNames, 2, &m.tab);
    L.tabs = ui.lastRow();
    if (m.tab == 0) {
        ui.checkbox(L"flag", &m.flag);
        L.row = ui.lastRow();
    } else {
        // A graph is not a widget: it must not take a place in the focus order.
        ui.plot(L"frame", L"8.0", m.history, 8, 0, 0.0f, 10.0f, 5.0f);
        L.row = ui.lastRow();
        ui.slider(L"value", &m.value, 0.0f, 10.0f);
    }
    ui.endPanel();
    ui.end();
    return L;
}

static DevUIInput at(const DevUI::Rect& r, float fx = 0.5f, float fy = 0.5f) {
    DevUIInput in;
    in.mouseX = r.x + r.w * fx;
    in.mouseY = r.y + r.h * fy;
    return in;
}
static DevUIInput click(const DevUI::Rect& r, float fx = 0.5f, float fy = 0.5f) {
    DevUIInput in = at(r, fx, fy);
    in.mouseDown = in.mouseClicked = true;
    return in;
}

// ---------------------------------------------------------------------------
static void testNothingHappensOnItsOwn() {
    std::printf("\n-- an untouched panel changes nothing --\n");
    DevUI ui; ui.initHeadless();
    Model m;
    DevUIInput idle;
    for (int i = 0; i < 5; ++i) frame(ui, m, idle);
    check(!m.flag, "checkbox left alone", m.flag ? 1 : 0);
    checkNear(m.value, 5.0, 1e-6, "slider left alone");
    check(m.choice == 0, "option left alone", m.choice);
    check(m.pressed < 0, "no button reports a press", m.pressed);
}

static void testClickHitsTheRowItDrew() {
    std::printf("\n-- a click lands on the row it was aimed at --\n");
    DevUI ui; ui.initHeadless();
    Model m;
    Layout L = frame(ui, m, DevUIInput());

    frame(ui, m, click(L.check1));
    check(m.flag, "click on the checkbox row turns it on", m.flag ? 1 : 0);
    frame(ui, m, click(L.check1));
    check(!m.flag, "and the next one turns it off", m.flag ? 1 : 0);

    // The row above and the row below must be unreachable from here: an
    // off-by-one row is the whole reason this test exists.
    const bool before = m.flag;
    frame(ui, m, click(L.slider, 0.1f));     // the label half, not the slot
    check(m.flag == before, "the neighbouring row is not the checkbox",
          m.flag == before ? 1 : 0);
}

static void testSliderTracksWhereItWasGrabbed() {
    std::printf("\n-- the slider reads the point it was grabbed at --\n");
    DevUI ui; ui.initHeadless();
    Model m;
    Layout L = frame(ui, m, DevUIInput());

    // A quarter of the way along the groove is a quarter of the range. The
    // number to the right of it has a column of its own.
    const float slotX = L.track.x, slotW = L.track.w;
    check(slotX > L.slider.x && slotX + slotW < L.slider.x + L.slider.w,
          "the groove lies inside its row", slotW);

    DevUIInput in;
    in.mouseX = slotX + slotW * 0.25f;
    in.mouseY = L.slider.y + L.slider.h * 0.5f;
    in.mouseDown = in.mouseClicked = true;
    frame(ui, m, in);
    checkNear(m.value, 2.5, 0.05, "grabbing at a quarter gives a quarter");

    // Still held, moved right, and no new click: this is a drag, and it only
    // works if the widget remembered that it owns the mouse.
    in.mouseClicked = false;
    in.mouseX = slotX + slotW * 0.75f;
    frame(ui, m, in);
    checkNear(m.value, 7.5, 0.05, "the drag keeps tracking");

    // Off the row entirely, still held: a real drag wanders, and the value
    // must follow the pointer rather than stop at the edge of the row.
    in.mouseX = slotX - 200.0f;
    frame(ui, m, in);
    checkNear(m.value, 0.0, 0.05, "dragging past the left end clamps, not sticks");

    // The number is not part of the groove: a click on it must not throw the
    // value to the end of the range.
    in.mouseDown = false;
    frame(ui, m, in);
    frame(ui, m, click(L.slider, 0.99f));
    checkNear(m.value, 0.0, 0.05, "a click on the number changes nothing");
    in.mouseX = slotX; in.mouseDown = in.mouseClicked = true;
    frame(ui, m, in);
    in.mouseClicked = false;

    // Released and moved: nothing more may happen.
    in.mouseDown = false;
    frame(ui, m, in);
    in.mouseX = slotX + slotW * 0.9f;
    frame(ui, m, in);
    checkNear(m.value, 0.0, 0.05, "letting go ends the drag");
}

static void testOptionArrows() {
    std::printf("\n-- the option row steps, and wraps both ways --\n");
    DevUI ui; ui.initHeadless();
    Model m;
    Layout L = frame(ui, m, DevUIInput());

    frame(ui, m, click(L.option, 0.98f));      // the right arrow
    check(m.choice == 1, "right arrow steps forward", m.choice);
    frame(ui, m, click(L.option, 0.98f));
    check(m.choice == 2, "... and again", m.choice);
    frame(ui, m, click(L.option, 0.98f));
    check(m.choice == 0, "... and wraps", m.choice);

    // The left arrow sits at the split, where the value area begins.
    const float lx = ui.style().valueSplit + 0.01f;
    frame(ui, m, click(L.option, lx));
    check(m.choice == 2, "left arrow wraps backwards", m.choice);
}

static void testButtonsAreIndependent() {
    std::printf("\n-- a row of buttons reports which one was hit --\n");
    DevUI ui; ui.initHeadless();
    Model m;
    Layout L = frame(ui, m, DevUIInput());

    frame(ui, m, click(L.buttons, 0.2f));
    check(m.pressed == 0, "the left button is the left button", m.pressed);
    frame(ui, m, click(L.buttons, 0.8f));
    check(m.pressed == 1, "the right button is the right button", m.pressed);
    // A button reports the press once, on the frame of the click, and never
    // again while the mouse stays down - otherwise "take a screenshot" would
    // take one per frame for as long as the finger is on the button.
    DevUIInput held = click(L.buttons, 0.8f);
    held.mouseClicked = false;
    frame(ui, m, held);
    check(m.pressed < 0, "holding it down is not a second press", m.pressed);
}

static void testKeyboardNavigation() {
    std::printf("\n-- the panel is usable without the mouse --\n");
    DevUI ui; ui.initHeadless();
    Model m;
    frame(ui, m, DevUIInput());
    const int widgets = ui.widgetCount();
    check(widgets == 6, "section + checkbox + slider + option + 2 buttons", widgets);

    // Focus starts on the section header; one step down is the checkbox.
    ui.setFocus(0);
    DevUIInput nav;
    nav.navDown = true;
    frame(ui, m, nav);
    check(ui.focusIndex() == 1, "down moves the focus", ui.focusIndex());

    DevUIInput act;
    act.navActivate = true;
    frame(ui, m, act);
    check(m.flag, "enter toggles the focused checkbox", m.flag ? 1 : 0);

    // Two more steps down is the slider; right is a fortieth of its range.
    frame(ui, m, nav);
    check(ui.focusIndex() == 2, "down again reaches the slider", ui.focusIndex());
    DevUIInput right;
    right.navRight = true;
    frame(ui, m, right);
    checkNear(m.value, 5.25, 1e-4, "right nudges the slider by one step");
    DevUIInput fast;
    fast.navRight = true; fast.navFast = true;
    frame(ui, m, fast);
    checkNear(m.value, 6.50, 1e-4, "shift makes the step five times coarser");

    // Wrapping: from the last widget, down returns to the first.
    ui.setFocus(widgets - 1);
    frame(ui, m, nav);
    check(ui.focusIndex() == 0, "the focus wraps round", ui.focusIndex());
}

static void testSectionFolds() {
    std::printf("\n-- a closed section takes its rows with it --\n");
    DevUI ui; ui.initHeadless();
    Model m;
    Layout L = frame(ui, m, DevUIInput());
    const float openBottom = ui.panelBottom();

    frame(ui, m, click(L.section));
    check(!m.sectionOpen, "clicking the header closes it", m.sectionOpen ? 1 : 0);
    check(ui.widgetCount() == 1, "the rows inside stop existing", ui.widgetCount());
    check(ui.panelBottom() < openBottom, "and the panel gets shorter",
          openBottom - ui.panelBottom());

    frame(ui, m, click(L.section));
    check(m.sectionOpen, "clicking it again opens it", m.sectionOpen ? 1 : 0);
    checkNear(ui.panelBottom(), openBottom, 1e-3, "back to the height it was");
}

static void testTheAppKnowsWhenThePanelOwnsTheMouse() {
    std::printf("\n-- the panel says when a click is its own --\n");
    DevUI ui; ui.initHeadless();
    Model m;
    Layout L = frame(ui, m, DevUIInput());

    frame(ui, m, at(L.check1));
    check(ui.wantsMouse(), "a cursor on a row belongs to the panel",
          ui.wantsMouse() ? 1 : 0);

    DevUIInput out;
    out.mouseX = 900.0f; out.mouseY = 400.0f;
    frame(ui, m, out);
    check(!ui.wantsMouse(), "a cursor in the world does not", ui.wantsMouse() ? 1 : 0);

    // Directly under the last row is still the world: the panel ends where it
    // stopped drawing, not at the bottom of the screen.
    DevUIInput below;
    below.mouseX = L.check1.x + 4.0f;
    below.mouseY = ui.panelBottom() + 40.0f;
    frame(ui, m, below);
    check(!ui.wantsMouse(), "below the panel is the world too", ui.wantsMouse() ? 1 : 0);
}

static void testTabsShowOnePageAtATime() {
    std::printf("\n-- the tabs swap the page, and only one page exists --\n");
    DevUI ui; ui.initHeadless();
    Model m;
    TabLayout L = frameTabs(ui, m, DevUIInput());
    const int onFirst = ui.widgetCount();
    check(onFirst == 3, "two tabs plus the one row on page one", onFirst);

    frameTabs(ui, m, click(L.tabs, 0.75f));
    check(m.tab == 1, "clicking the second tab selects it", m.tab);
    const int onSecond = ui.widgetCount();
    // A graph draws but takes no input, so the second page is tabs + slider.
    check(onSecond == 3, "the graph is not a widget", onSecond);

    // Page one's checkbox is gone, so a click where it used to be must do
    // nothing at all - the whole point of a tab is that the rest is not there.
    const bool was = m.flag;
    frameTabs(ui, m, click(L.row));
    check(m.flag == was, "the hidden page cannot be clicked", m.flag == was ? 1 : 0);

    frameTabs(ui, m, click(L.tabs, 0.25f));
    check(m.tab == 0, "and the first tab comes back", m.tab);
}

static void testThePanelCanBeDragged() {
    std::printf("\n-- the panel moves by its title bar --\n");
    DevUI ui; ui.initHeadless();
    Model m;
    TabLayout L = frameTabs(ui, m, DevUIInput());
    const float x0 = m.px, y0 = m.py;

    DevUIInput in = click(L.title, 0.5f, 0.5f);
    frameTabs(ui, m, in);                       // grabbed, not yet moved
    checkNear(m.px, x0, 0.001, "grabbing it does not move it");

    in.mouseClicked = false;
    in.mouseX += 120.0f;
    in.mouseY += 60.0f;
    frameTabs(ui, m, in);
    checkNear(m.px, x0 + 120.0, 0.001, "it follows the pointer, x");
    checkNear(m.py, y0 + 60.0, 0.001, "it follows the pointer, y");

    // Let go, then move the mouse across the screen: it must stay put.
    in.mouseDown = false;
    frameTabs(ui, m, in);
    in.mouseX = 900.0f; in.mouseY = 500.0f;
    frameTabs(ui, m, in);
    checkNear(m.px, x0 + 120.0, 0.001, "letting go ends the drag");

    // Dragged hard into the top left corner: a strip has to stay on screen,
    // or the handle goes with it and the panel is gone for good.
    in.mouseX = m.px + 10.0f; in.mouseY = m.py + 5.0f;
    in.mouseDown = in.mouseClicked = true;
    frameTabs(ui, m, in);
    in.mouseClicked = false;
    in.mouseX = -600.0f; in.mouseY = -600.0f;
    frameTabs(ui, m, in);
    check(m.px + 320.0f > 0.0f, "clamped: part of it is still on screen", m.px + 320.0f);
    check(m.py >= 0.0f, "clamped: the title bar never leaves the top", m.py);
}

// ---- the studio window: a rail of pages and a body that scrolls -------------
struct Studio {
    float x = 10.0f, y = 10.0f, scroll = 0.0f;
    int   page = 0, choice = -1;
    bool  open = true;
    bool  flags[40] = {};
    DevUI::Rect rows[40], choice0;
};
static const DevUI::NavItem kNav[] = { { L"long", uiicon::Globe }, { L"short", uiicon::Clock } };

static void frameStudio(DevUI& ui, Studio& w, const DevUIInput& in) {
    ui.begin(1280, 720, in);
    w.open = ui.beginWindow(L"", L"status", kNav, 2, &w.page, &w.x, &w.y, 500.0f, &w.scroll);
    if (w.page == 0) {
        ui.beginCard(L"rows");
        for (int i = 0; i < 40; ++i) {
            wchar_t name[16];
            swprintf_s(name, L"row %d", i);
            ui.checkbox(name, &w.flags[i]);
            w.rows[i] = ui.lastRow();
        }
        ui.endCard();
    } else {
        ui.choice(&w.choice, kChoices, 3, 3);
        w.choice0 = ui.lastRow();
    }
    ui.endWindow();
    ui.end();
}
static int countOn(const Studio& w) { int n = 0; for (bool b : w.flags) n += b ? 1 : 0; return n; }

static void testALongPageScrolls() {
    std::printf("\n-- a page taller than the screen scrolls --\n");
    DevUI ui; ui.initHeadless();
    Studio w;
    frameStudio(ui, w, DevUIInput());
    const DevUI::Rect view = ui.viewport();
    check(ui.scrollRange() > 0.0f, "forty rows do not fit", ui.scrollRange());
    check(view.y + view.h <= 720.0f, "the window ends on the screen", view.y + view.h);

    // Scrolled out of reach means out of reach: the last row is laid out far
    // below the window, and a click there is a click on the game.
    frameStudio(ui, w, click(w.rows[39]));
    check(countOn(w) == 0, "a row past the edge cannot be clicked", countOn(w));

    DevUIInput wheel = at(w.rows[3]);
    wheel.wheel = -1.0f;
    frameStudio(ui, w, wheel);
    check(w.scroll > 0.0f, "the wheel moves the page", w.scroll);
    check(countOn(w) == 0, "and changes nothing on it", countOn(w));

    wheel.wheel = -1000.0f;
    frameStudio(ui, w, wheel);
    checkNear(w.scroll, ui.scrollRange(), 1e-3, "it stops at the end");
    frameStudio(ui, w, DevUIInput());
    check(w.rows[39].y + w.rows[39].h <= view.y + view.h, "where the last row is in sight", w.rows[39].y);
    frameStudio(ui, w, click(w.rows[39]));
    check(w.flags[39] && countOn(w) == 1, "and takes the click aimed at it", countOn(w));

    // The first row has gone up behind the header, and must not answer there.
    frameStudio(ui, w, click(w.rows[0]));
    check(!w.flags[0], "a row under the header does not answer", w.flags[0] ? 1 : 0);

    wheel.wheel = 1000.0f;
    frameStudio(ui, w, wheel);
    checkNear(w.scroll, 0.0, 1e-6, "and back to the top");
}

static void testTheKeyboardBringsItsRowIntoView() {
    std::printf("\n-- the arrows never leave the focus out of sight --\n");
    DevUI ui; ui.initHeadless();
    Studio w;
    frameStudio(ui, w, DevUIInput());
    const DevUI::Rect view = ui.viewport();
    ui.setFocus(1);                                   // the rail's last page
    DevUIInput down; down.navDown = true;
    int lost = 0;
    for (int i = 0; i < 40; ++i) {
        frameStudio(ui, w, down);
        frameStudio(ui, w, DevUIInput());             // the scroll lands one frame later
        const DevUI::Rect r = w.rows[i];
        if (ui.focusIndex() != i + 2 || r.y < view.y || r.y + r.h > view.y + view.h) ++lost;
    }
    check(lost == 0, "every row is in sight on the way down", lost);
    DevUIInput up; up.navUp = true;
    for (int i = 38; i >= 0; --i) {
        frameStudio(ui, w, up);
        frameStudio(ui, w, DevUIInput());
        const DevUI::Rect r = w.rows[i];
        if (r.y < view.y || r.y + r.h > view.y + view.h) ++lost;
    }
    check(lost == 0, "and on the way back up", lost);
}

static void testTheRailTheCrossAndTheChoice() {
    std::printf("\n-- the rail, the cross and the choice grid --\n");
    DevUI ui; ui.initHeadless();
    Studio w;
    frameStudio(ui, w, DevUIInput());
    DevUIInput in;
    in.mouseX = w.x + 38.0f; in.mouseY = w.y + 6.0f + 58.0f * 1.5f;
    in.mouseDown = in.mouseClicked = true;
    frameStudio(ui, w, in);
    check(w.page == 1, "the second icon opens the second page", w.page);

    frameStudio(ui, w, DevUIInput());
    checkNear(ui.scrollRange(), 0.0, 1e-6, "a short page does not scroll");
    frameStudio(ui, w, click(w.choice0, 0.5f));
    check(w.choice == 1, "the middle cell is the second choice", w.choice);

    check(w.open, "the window stays open on its own", w.open ? 1 : 0);
    DevUIInput cross;
    cross.mouseX = w.x + 500.0f - 12.0f - 16.0f; cross.mouseY = w.y + 29.0f;
    cross.mouseDown = cross.mouseClicked = true;
    const float x0 = w.x;
    frameStudio(ui, w, cross);
    check(!w.open, "the cross asks to close it", w.open ? 1 : 0);
    cross.mouseClicked = false; cross.mouseX += 90.0f;
    frameStudio(ui, w, cross);
    checkNear(w.x, x0, 1e-3, "and is not a drag handle");
}

int main() {
    testNothingHappensOnItsOwn();
    testClickHitsTheRowItDrew();
    testSliderTracksWhereItWasGrabbed();
    testOptionArrows();
    testButtonsAreIndependent();
    testKeyboardNavigation();
    testSectionFolds();
    testTabsShowOnePageAtATime();
    testThePanelCanBeDragged();
    testTheAppKnowsWhenThePanelOwnsTheMouse();
    testALongPageScrolls();
    testTheKeyboardBringsItsRowIntoView();
    testTheRailTheCrossAndTheChoice();

    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
