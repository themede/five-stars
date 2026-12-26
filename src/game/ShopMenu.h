// =============================================================================
//  ShopMenu.h - standing at a counter.
//
//  A list of what is there on the left, the chosen thing with its price and what
//  it does on the right, the money at the top. Shops (Shops.h) knows prices,
//  hours and stock; this page only shows them and passes the click on, so it
//  never decides whether something can be bought.
//
//  Everything is laid out from the size of the window and the height of a line:
//  the same code answers the mouse and draws, so what lights up is what is bought.
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include "../render/DevUI.h"
#include "Shops.h"

namespace pm {

class ShopMenu {
public:
    struct Box { float x = 0, y = 0, w = 0, h = 0; bool has(float px, float py) const { return px >= x && px < x + w && py >= y && py < y + h; } };
    void open(const ShopAt& at);
    void close() { m_open = false; }
    bool isOpen() const { return m_open; }
    // Who stands behind the counter besides the hand: "The owner", "Your books". Empty: nobody.
    std::string owner;
    bool takeOwner() { const bool b = m_owner; m_owner = false; return b; }
    Box ownerBox(float w, float h, const DevUI& ui) const { return page(w, h, ui).owner; }
    Box askBox(float w, float h, const DevUI& ui) const { return page(w, h, ui).ask; }
    const ShopAt& at() const { return m_at; }

    // One frame of input. When something was bought or sold, result.ok is true and
    // the game applies it at once; a refusal only shows on the page.
    // Left and right (or a click on the tab) change between buying and pawning.
    // Leaving is the game's key: call close(). The button at the bottom does it too.
    ShopResult update(const DevUIInput& in, float dt, Shops& shops, float hour, int cash, float w, float h, const DevUI& ui);
    void draw(DevUI& ui, const Shops& shops, float hour, int cash, float w, float h) const;

    // For a test, and for a hint that points at a row.
    Box rowBox(int row, float w, float h, const DevUI& ui) const;   // row counted from the first one shown
    Box actBox(float w, float h, const DevUI& ui) const;
    int  selected() const { return m_row; }
    int  firstShown() const { return m_top; }
    bool selling() const { return m_sell; }
    const std::string& said() const { return m_said; }

private:
    struct Page { Box all, list, side, tab[2], act, leave, owner, ask; float s, line, rowH; int rows; };
    Page page(float w, float h, const DevUI& ui) const;
    std::vector<ShopOffer> shown(const Shops& shops, float hour, int cash) const;
    ShopResult take(const ShopOffer& o, Shops& shops, float hour, int cash);

    ShopAt m_at;
    bool   m_open = false, m_sell = false, m_owner = false, m_asks = false;
    int    m_row = 0, m_top = 0;
    float  m_mouseX = -1, m_mouseY = -1;             // the pointer picks a row only when it moves
    std::string m_said;                              // the last word from behind the counter
    bool   m_good = false;
    float  m_age = 99.0f;                            // of that word, and of the money counting to its new sum
    int    m_change = 0;
    float  m_show = 0.0f;                            // since it was opened
};

} // namespace pm
