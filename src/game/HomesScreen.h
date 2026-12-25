// =============================================================================
//  HomesScreen.h - the pages a home is lived in on.
//
//  The look is ShopMenu's: a dark page, a gold bar, a list on the left, the chosen
//  thing on the right with the buttons for it. Homes decides everything; a page
//  asks it, shows the answer and passes on what was pressed.
//
//  Every page is first written down as a Sheet - rows, lines, buttons - and one
//  piece of code lays a Sheet out, draws it and finds what the mouse is on. So a
//  page is only its words, and all of them answer to the same keys.
//
//  Furnishing is the one that keeps to the side: the room stays in view, seen from
//  eye(), with the chosen piece standing in it before it is paid for.
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include "../render/DevUI.h"
#include "Homes.h"

namespace pm {

class HomesScreen {
public:
    void open(const HomeReach& at, const Homes& homes, const HomesFeed& f);
    void close() { m_page = HomePage::None; }
    bool isOpen() const { return m_page != HomePage::None; }
    HomePage page() const { return m_page; }

    // One frame of input; what comes back is to be applied at once. Up and Down choose
    // a row, Left and Right a button (furnishing: the next place), Enter presses it.
    // With Shift, furnishing: Left and Right the colour, Up and Down the button.
    // Escape is the game's: call back(). False: there was nothing to go back to, close() it.
    HomesOut update(const DevUIInput& in, float dt, Homes& homes, const HomesFeed& f, float w, float h, const DevUI& ui);
    bool back(const HomesFeed& f, const Homes& homes);
    void draw(DevUI& ui, const Homes& homes, const HomesFeed& f, float w, float h) const;

    // While one furnishes: what the furniture mover should show, and from where to look.
    bool furniture(const Homes& homes, const HomesFeed& f, std::vector<HomePlaced>& out) const;
    bool eye(Vec3& from, Vec3& to) const;

    // For a test.
    struct Box { float x = 0, y = 0, w = 0, h = 0; bool has(float px, float py) const { return px >= x && px < x + w && py >= y && py < y + h; } };
    Box  buttonBox(int button, const Homes& homes, const HomesFeed& f, float w, float h, const DevUI& ui) const;
    Box  rowBox(int row, const Homes& homes, const HomesFeed& f, float w, float h, const DevUI& ui) const;    // from the first shown
    int  rows(const Homes& homes, const HomesFeed& f) const;
    int  slot() const { return m_slot; }
    const std::string& said() const { return m_said; }

private:
    enum class Press : int { Rent, Buy, Leave, Pay, Standing, Furnish, Place, BuyThing, Move, Paint, Box, Sell, MoveHere, Back, Sleep, Cook, Wear, Stash, Yes, No };
    enum class Art : int { None, Plan, Clock, Cloth, Swatches };
    struct Row  { int id = 0; std::string name, note, right; bool can = true; bool tint = false; Vec3 color; };
    struct Line { std::string text; UiColor col; bool dot = false; };
    struct Button { Press what; std::string label; bool can = true; };
    struct Sheet {
        std::string title, under, purse;
        std::vector<Row> rows;
        std::string bare;                    // instead of rows
        std::vector<Line> lines;             // about the chosen row
        std::string head, sum;               // its name and its price
        std::vector<Button> buttons;
        Art art = Art::None;
        std::string keys;
    };
    struct Page { Box all, list, side, art, prev, next, place, leave; std::vector<Box> buttons, swatch; float s, line, rowH; int rows; };

    Sheet sheet(const Homes& homes, const HomesFeed& f) const;
    void  offerSheet(Sheet& s, const Homes& homes, const HomesFeed& f) const;
    void  deskSheet(Sheet& s, const Homes& homes, const HomesFeed& f) const;
    void  furnishSheet(Sheet& s, const Homes& homes, const HomesFeed& f) const;
    void  sleepSheet(Sheet& s, const Homes& homes, const HomesFeed& f) const;
    void  kitchenSheet(Sheet& s, const Homes& homes, const HomesFeed& f) const;
    void  wardrobeSheet(Sheet& s, const Homes& homes, const HomesFeed& f) const;
    void  stashSheet(Sheet& s, const Homes& homes, const HomesFeed& f) const;
    Page  layout(const Sheet& s, float w, float h, const DevUI& ui) const;
    HomesOut press(const Button& b, const Sheet& s, Homes& homes, const HomesFeed& f);
    void  turn(HomePage to);                 // to another page, from its beginning
    int   chosenThing(const Sheet& s, const Homes& homes, int& item, int& look) const;       // -1: none
    void  drawPlan(DevUI& ui, const Box& b, const Homes& homes, HomeKind k) const;
    void  drawClock(DevUI& ui, const Box& b, float from, float hours) const;

    HomePage m_page = HomePage::None, m_from = HomePage::None;
    HomeKind m_home = HomeKind::Walkup;
    int   m_row = 0, m_top = 0, m_button = 0;
    int   m_slot = 0, m_look = -1;           // the place being furnished; the colour, -1: as it comes
    int   m_moving = -1;                     // an item looking for another place
    bool  m_sure = false;                    // asked once already
    float m_mouseX = -1, m_mouseY = -1;
    std::string m_said;
    bool  m_good = false;
    float m_age = 99.0f;
    int   m_change = 0;
};

} // namespace pm
