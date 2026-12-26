// =============================================================================
//  StartMenu.h - what the player sees before there is a world.
//
//  A district is minutes of geometry, so it is chosen before any of it is built:
//  the menu needs a window, the device and the overlay, and nothing else. Behind it
//  hangs a photograph of the district in question, taken in the game itself
//  (assets/ui, tools/ui/backdrops.sh); the same one stays up while the streets are
//  laid, with a bar that says how far along it really is.
//
//  The settings and the list of saves are the pause menu's own pages: one place
//  for each thing, whether there is a city around it or not.
//
//  layout() works out everything that can be pressed, and both the mouse and the
//  picture use that one answer.
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include "PauseMenu.h"

namespace pm {

enum class StartItem : int { Continue = 0, New, Load, Settings, Quit };
// The page of a new game. Host: the district is chosen already. Visit: the hour and
// the weather are the host's as well.
enum class StartMode : int { Alone = 0, Host, Visit };
enum class StartRow : int { District = 0, Who, Hour, Weather, Go };
enum class StartDo : int { None = 0, New, Load, Settings, Quit };

struct StartLayout {
    float s = 1;
    PauseBox column, panel;
    std::vector<StartItem> items;
    std::vector<PauseBox>  itemBox;
    std::vector<StartRow>  rows;         // of the page, when it is open
    std::vector<PauseBox>  rowBox;
    PauseBox card[3];                    // the districts, inside their row
};

class StartMenu {
public:
    static constexpr int kDistricts = 3;                 // New York, Times Square, Washington Square
    static constexpr int kHours = 4, kSkies = 9;

    Settings*  settings = nullptr;
    SaveSlots* slots = nullptr;
    std::string settingsPath = "settings.txt";
    StartMode  mode = StartMode::Alone;
    // The answers, and what they are at first.
    int  district = 0, who = 0, hour = 0, sky = 0;       // sky 0: as it comes
    int  slot = -1;                                      // of StartDo::Load

    void open();                                         // once the above is filled in
    void show(StartItem i) { m_fresh = false; press(i); }        // as if it had been pressed
    StartDo update(const PauseInput& in, const DevUI& ui);
    void draw(DevUI& ui, float w, float h) const;
    static float hourOf(int i);                          // of the day

    // ---- for the picture and for tests ----
    StartLayout layout(const DevUI& ui, float w, float h) const;
    const PauseMenu& pages() const { return m_pages; }
    PauseMenu&       pages() { return m_pages; }
    StartItem item() const { return m_item; }
    bool      choosing() const { return m_new; }         // the page of a new game is open
    StartRow  row() const { return m_row; }
    int       behind() const;                            // the district in the photograph

private:
    std::vector<StartItem> items() const;
    std::vector<StartRow>  rows() const;
    StartDo press(StartItem i);
    void turn(StartRow r, int by);
    std::wstring value(StartRow r) const;

    PauseMenu m_pages;
    StartItem m_item = StartItem::New;
    StartRow  m_row = StartRow::District;
    bool  m_new = false, m_fresh = false;
    float m_page = 0.0f;                                 // how far the page of a new game has come in
    float m_mx = -1e9f, m_my = -1e9f;
    int   m_shown = -1, m_before = -1;                   // photographs: this one over that one
    float m_mix = 1.0f, m_time = 0.0f;
};

const wchar_t* startDistrict(int i);                     // "New York"

// `done` 0..1 and what is being built right now; `tip`: which of the journal's notes to
// read meanwhile, -1 for none.
void drawLoading(DevUI& ui, float w, float h, const Settings& set, int district, const wchar_t* what, float done, int tip);

} // namespace pm
