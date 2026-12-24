// =============================================================================
//  PauseMenu.h - the menu over the game: stop, look things up, change things, save.
//
//  A column on the left that is always there, a page on the right that is a list of
//  rows, and now and then a question in the page's place. Everything that can be
//  pressed is worked out by layout(), and both the mouse and the picture use that
//  one answer, so what is drawn is what is hit.
//
//  The menu changes the settings, the slots and the journal itself. What only the
//  game can do comes back as events. While owns() is true no input belongs to the
//  game: that lasts until the button that closed the menu has been let go.
//
//  PauseMenuDraw.cpp paints it, and the notices and hints over the game as well.
// =============================================================================
#pragma once
#include <functional>
#include <string>
#include <vector>
#include "../core/Math.h"
#include "../render/DevUI.h"
#include "Hints.h"
#include "Journal.h"
#include "SaveSlots.h"
#include "Settings.h"

namespace pm {

struct PauseInput {
    float w = 1280, h = 720, dt = 1.0f / 60.0f;
    float mouseX = -1, mouseY = -1, wheel = 0;
    bool  down = false, clicked = false;                 // the left button
    bool  held = false;                                  // any button or key a menu answers to is down
    bool  up = false, below = false, left = false, right = false;
    bool  enter = false, back = false, remove = false;
    bool  pageBack = false, pageOn = false;
    int   key = 0;                                       // the key that went down, whatever it is
};
// From the window, seen through the settings' own key map.
template <class Win> PauseInput pauseInput(const Win& win, const Settings& set, float dt) {
    auto hit = [&](int vk) { return win.keyPressed(set.askFor(vk)); };
    auto down = [&](int vk) { return win.keyDown(set.askFor(vk)); };
    PauseInput in;
    in.w = (float)win.width(); in.h = (float)win.height(); in.dt = dt;
    in.mouseX = win.mouseX(); in.mouseY = win.mouseY(); in.wheel = win.wheel();
    in.down = win.keyDown(VK_LBUTTON); in.clicked = win.keyPressed(VK_LBUTTON);
    in.held = in.down || win.keyDown(VK_RBUTTON) || down(VK_RETURN) || down(VK_ESCAPE) || down(VK_SPACE);
    in.up = hit(VK_UP) || hit('W');           in.below = hit(VK_DOWN) || hit('S');
    in.left = hit(VK_LEFT) || hit('A');       in.right = hit(VK_RIGHT) || hit('D');
    in.enter = hit(VK_RETURN) || hit(VK_SPACE);
    in.back = hit(VK_ESCAPE);                 in.remove = hit(VK_DELETE);
    in.pageBack = hit('Q') || hit(VK_PRIOR);  in.pageOn = hit('E') || hit(VK_NEXT);
    for (int vk = VK_BACK; vk < 255 && !in.key; ++vk) if (hit(vk)) in.key = vk;
    return in;
}

// What the menu says about the moment.
struct PauseMoment {
    std::wstring place, district;
    Vec3  pos;                                           // the player, for the way to places
    float hour = 12.0f;
    int   money = 0;
    bool  online = false;                                // others are playing on
    const wchar_t* noSave = nullptr;                     // why saving is not possible now
};

enum class PauseDo : int {
    Resume = 0,          // the menu is closing: the mouse goes back to the camera
    Map,                 // ... and the big map should open
    Load,                // slot
    StartScreen, Quit,
    Marker,              // at
    Settings,            // something changed: apply them
};
struct PauseEvent { PauseDo what; int slot = -1; Vec3 at; };

enum class PausePage : int { Root = 0, Settings, Journal, Save, Load };
enum class PauseItem : int { Resume = 0, Map, Journal, Settings, Controls, Save, Load, Start, Quit, Count };
const wchar_t* pauseItemName(PauseItem i);
enum class PauseAsk : int { None = 0, Overwrite, Load, Erase, Start, Quit, ResetPage, KeyWait, KeyClash };

struct PauseBox {
    float x = 0, y = 0, w = 0, h = 0;
    bool has(float px, float py) const { return px >= x && px < x + w && py >= y && py < y + h; }
};

enum class RowKind : int { Heading = 0, Words, Fact, Quality, Option, Key, Reset, Slot, Place, Goal, Note };
struct PauseRow {
    RowKind kind = RowKind::Words;
    int     ref = 0;                                     // an Opt, a key, a slot, a place...
    std::wstring title, value, line;
    bool    able = true;                                 // false: it can be looked at, not used
    float   h = 0;
    bool live() const { return kind != RowKind::Heading && kind != RowKind::Words; }
};

enum class HitKind : int { Item = 0, Tab, Row, Less, More, Slide, Erase, Answer };
struct PauseHit { HitKind kind; int ref; PauseBox box; };

struct PauseLayout {
    float s = 1, line = 18;
    PauseBox column, panel, list, foot;
    PauseBox items[(int)PauseItem::Count];               // the column, also while a question is open
    std::vector<PauseRow> rows;
    std::vector<int>      shown;                         // rows on the screen, and where
    std::vector<PauseBox> boxes;
    std::vector<PauseHit> hits;                          // later ones lie on top
    PauseBox card;                                       // of the question, when there is one
    int  last = 0;                                       // the greatest first row there may be
};

class PauseMenu {
public:
    // All of them outlive the menu. `snapshot` fills in the day as it is now.
    Settings*  settings = nullptr;
    SaveSlots* slots = nullptr;
    Journal*   journal = nullptr;
    std::function<void(WorldSave&, SlotExtra&)> snapshot;
    std::string settingsPath = "settings.txt";
    PauseMoment moment;                                  // refresh while it is open

    void open(PauseItem at = PauseItem::Resume);         // any other: with that page open
    void close();
    bool isOpen() const { return m_open; }
    bool visible() const { return m_open || m_show > 0.0f; }
    bool owns() const { return visible() || m_wait; }    // the input is not the game's

    void update(const PauseInput& in, const DevUI& ui);
    void draw(DevUI& ui, float w, float h) const;
    bool next(PauseEvent& e);

    void tell(const std::wstring& text, bool bad = false);     // a line at the foot, for a while

    // ---- for the picture and for tests ----
    PauseLayout layout(const DevUI& ui, float w, float h) const;
    PausePage page() const { return m_page; }
    int       tab() const { return m_tab; }
    int       tabCount() const;
    PauseItem item() const { return m_item; }
    int       row() const { return m_row; }
    bool      onErase() const { return m_erase; }
    PauseAsk  asking() const { return m_ask; }
    int       answer() const { return m_answer; }

private:
    friend struct PausePainter;
    void rowsOf(PauseLayout& L, const DevUI& ui) const;
    void go(PausePage p, int tab);
    void turn(int by);
    void press(PauseItem i);
    void use(const PauseRow& r);
    void ask(PauseAsk a, int about, int first);
    void settle(int answer);
    void updateAsk(const PauseInput& in, const PauseLayout& L);
    void moveRow(const PauseLayout& L, int by);
    void showRow(const DevUI& ui, float w, float h);
    void say(PauseDo what, int slot = -1, const Vec3& at = Vec3()) { m_events.push_back({ what, slot, at }); }
    void saveTo(int slot);
    void keepSettings();
    const wchar_t* tabName(int t) const;
    struct Question { std::wstring title, text, answers[2]; };
    Question question() const;

    bool  m_open = false, m_fresh = false, m_wait = false, m_erase = false, m_dirty = false, m_toldBad = false;
    float m_show = 0.0f, m_told = 0.0f;
    std::wstring m_text;
    PausePage m_page = PausePage::Root;
    PauseItem m_item = PauseItem::Resume;
    int   m_tab = 0, m_row = 0, m_top = 0, m_drag = -1;
    PauseAsk m_ask = PauseAsk::None;
    int   m_about = 0, m_answer = 0, m_key = 0;
    const wchar_t* m_refused = nullptr;
    float m_mx = -1e9f, m_my = -1e9f;
    uint32_t m_rev = 0;
    std::vector<PauseEvent> m_events;
};

// The colours of the start screen, the map and the HUD, as the settings want them.
struct UiTheme {
    explicit UiTheme(const Settings* s = nullptr);
    UiColor ink, dim, gold, plate, plateOn, panel, shade, slot, good, bad, blue;
};

// The notice and the hint of the moment, over the game: right under the money, and
// right above the weapon. The rest of the edge belongs to the HUD.
// `lower`: something else has the top right corner, the task in hand.
void drawNotices(DevUI& ui, float w, float h, const Settings& set, const Journal& journal, const Hints& hints, bool lower = false);

// Words broken into lines no wider than `w`: how many there are. With `ui` they are
// drawn as well, at most `most` of them; keys marked by withKeys() in `key`.
int flowText(const DevUI& metrics, const std::wstring& text, float w, int most, DevUI* ui = nullptr,
             float x = 0, float y = 0, const UiColor& ink = UiColor(), const UiColor& key = UiColor());
std::wstring fitText(const DevUI& metrics, const std::wstring& text, float w);

} // namespace pm
