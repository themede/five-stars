// =============================================================================
//  TowerPage.h - a page with a list on it: the buttons in a lift, the desk downstairs, a
//  machine, a computer, somebody's answers.
//
//  Whoever opens it gives a title, some text and the lines to choose from; the choice comes
//  back as the line's own number. The same measures answer the mouse and draw.
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include "../render/DevUI.h"

namespace pm {

struct TowerLine {
    int         id = 0;
    std::string text, note;                  // the note stands at the right: a price, a name
    bool        on = true;                   // can be chosen
    bool        lit = false;                 // already pressed
};

class TowerPage {
public:
    // `who`: whose page it is, to tell the answers apart.
    void open(int who, const std::string& title, const std::string& sub, std::vector<TowerLine> lines);
    void text(const std::string& body) { m_body = body; }                       // over the lines
    void lines(std::vector<TowerLine> l) { m_lines = std::move(l); m_at = std::min(m_at, std::max(0, (int)m_lines.size() - 1)); }
    void say(const std::string& s) { m_said = s; }                             // at the foot
    void columns(int n) { m_columns = n; }
    void pick(int id);                       // the pointer onto that line
    void close() { m_who = 0; }
    bool isOpen() const { return m_who != 0; }
    int  who() const { return m_who; }
    // The number of the line chosen in this frame; -1: none.
    int  update(const DevUIInput& in, float w, float h, const DevUI& ui);
    void draw(DevUI& ui, float w, float h) const;
private:
    struct Box { float x, y, w, h; bool has(float px, float py) const { return px >= x && px < x + w && py >= y && py < y + h; } };
    struct Shape { Box all, list; float s, line, row, col; int rows, bodyLines; };
    Shape shape(float w, float h, const DevUI& ui) const;
    Box   cell(const Shape& p, int i) const;
    std::vector<std::string> wrapped(float wide, float cell) const;
    int m_who = 0, m_at = 0, m_top = 0, m_columns = 1;
    std::string m_title, m_sub, m_body, m_said;
    std::vector<TowerLine> m_lines;
    float m_mx = -1, m_my = -1;
};

} // namespace pm
