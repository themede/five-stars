// =============================================================================
//  TuneMenu.h - the page of a car's parts: what it is, what each part would make
//  of it, and what that costs.
//
//  Six parts down the left, each with its own indicator; the chosen one on the
//  right with the next step, its price and the whole sheet of the car before and
//  after. A step that was bought stays bought: it can be taken out and put back
//  for nothing. The page knows no cars and no money of its own - it is handed
//  the car as it left the factory and says what was fitted and what it cost.
//
//  The sheet is driven, not guessed (vehicle/CarTuning.h), off the frame: a
//  number that is not known yet shows as a dash for a moment.
// =============================================================================
#pragma once
#include <future>
#include <map>
#include <string>
#include "../render/DevUI.h"
#include "../vehicle/CarTuning.h"

namespace pm {

class TuneMenu {
public:
    struct Box { float x = 0, y = 0, w = 0, h = 0; bool has(float px, float py) const { return px >= x && px < x + w && py >= y && py < y + h; } };
    struct Act { bool changed = false; int cash = 0; };

    void open(const std::string& car, const CarSetup& stock, bool own = true);
    void close() { m_open = false; }
    bool isOpen() const { return m_open; }

    // One frame of input. `changed`: `parts` is another set now, put it into the car.
    Act  update(const DevUIInput& in, float dt, TuneSet& parts, int cash, float w, float h, const DevUI& ui);
    void draw(DevUI& ui, const TuneSet& parts, int cash, float w, float h) const;

    // One step further with a part, or one back. The rules without the page.
    static Act step(const CarSetup& stock, TuneSet& parts, TunePart p, int by, int cash);

    int selected() const { return m_row; }
    Box rowBox(int row, float w, float h, const DevUI& ui) const;
    Box moreBox(float w, float h, const DevUI& ui) const { return page(w, h, ui).more; }
    Box lessBox(float w, float h, const DevUI& ui) const { return page(w, h, ui).less; }
    // Waits for the sheets of the page as it stands: for a picture and a test.
    void settle(const TuneSet& parts);

private:
    struct Page { Box all, list, side, more, less, leave; float s, line, rowH; };
    Page page(float w, float h, const DevUI& ui) const;
    const CarSheet* sheet(const CarTune& t) const;
    CarTune next(const TuneSet& parts) const;
    void work(const TuneSet& parts, bool wait);

    std::string m_car;
    CarSetup m_stock;
    bool  m_open = false, m_own = true;
    int   m_row = 0;
    float m_mouseX = -1, m_mouseY = -1;
    std::string m_said;
    bool  m_good = false;
    float m_age = 99.0f;
    int   m_change = 0;
    std::map<std::string, CarSheet> m_sheets;      // by CarTune::text
    std::future<CarSheet> m_run;
    std::string m_runFor;
};

} // namespace pm
