// =============================================================================
//  Look.h - the one look of the game's screens: its colours, its measures and the
//  parts they are put together from. docs/ui.md says why it is like this.
//
//  One light. The city at night is lit by street lamps, and so is this: a single
//  amber, kept for where you are and what you may do next. Way is the blue of the
//  line on the map, Good and Bad speak for themselves, everything else is warm white
//  in three strengths. During play words stand on the street itself with a soft dark
//  edge; a plate of blurred glass comes only under something that has to be read.
//
//  A screen makes a Pen for the frame and draws with it. All measures are in units of
//  the overlay's scale: 720 of them are the height of a small window. Text given to a
//  Pen is drawn as it is: say() puts it into the player's language first, so that it
//  is broken into lines by the words that are really drawn.
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include "../core/Lang.h"
#include "../render/DevUI.h"
#include "../render/UiMarks.h"

namespace pm {
struct JobMark;                              // JobBoard.h: what was drawn, for the tests
namespace look {
// Where every new pen writes down what it draws. Null in the game; the tests set it.
inline std::vector<JobMark>*& watched() { static std::vector<JobMark>* to = nullptr; return to; }

// ---- colours ----
inline const UiColor kInk (0.970f, 0.958f, 0.930f), kSoft(0.970f, 0.958f, 0.930f, 0.74f), kFaint(0.970f, 0.958f, 0.930f, 0.46f);
inline const UiColor kPlain(0.880f, 0.870f, 0.845f, 0.96f);                                        // kSoft on the street itself: a wall behind it may be white
inline const UiColor kLamp(1.000f, 0.770f, 0.330f), kOnLamp(0.120f, 0.085f, 0.020f);
inline const UiColor kWay (0.420f, 0.780f, 1.000f), kGood(0.480f, 0.860f, 0.600f), kBad(1.000f, 0.450f, 0.360f);
inline const UiColor kPlate(0.040f, 0.050f, 0.068f, 0.64f);      // of glass; the last is how much it hides
inline const UiColor kVeil (0.030f, 0.038f, 0.054f, 0.60f);      // over the whole picture, behind a menu
inline const UiColor kSheet(1.0f, 1.0f, 1.0f, 0.050f), kLine(1.0f, 1.0f, 1.0f, 0.11f), kGroove(1.0f, 1.0f, 1.0f, 0.17f);

// ---- measures ----
constexpr float kEdge = 18.0f;               // from the edge of the screen to anything
constexpr float kRound = 9.0f, kRoundSmall = 5.0f;
constexpr float kOnStreet = 0.85f;           // the dark edge of words that stand on the street

inline UiColor faded(UiColor c, float by) { c.a *= by; return c; }
UiColor mixed(const UiColor& a, const UiColor& b, float t);
// 0..1 in, 0..1 out: quick to start, soft to stop. Everything that moves moves so.
inline float ease(float t) { t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t; const float u = 1.0f - t; return 1.0f - u * u * u; }

// ---- words ----
inline std::wstring say(const std::wstring& s) { return tr(s); }
inline std::wstring say(const wchar_t* s) { std::wstring room; return s ? std::wstring(tr(s, room)) : room; }
std::wstring widen(const char* s);
inline std::wstring widen(const std::string& s) { return widen(s.c_str()); }
std::wstring capital(std::wstring s);        // the first letter

struct Box {
    float x = 0, y = 0, w = 0, h = 0;
    bool has(float px, float py) const { return px >= x && px < x + w && py >= y && py < y + h; }
};

// "F  take the boat" as the systems of the game write it: parts divided by two or
// more spaces, a part that is nothing but a key names what the next one is done with.
// The keys come out as the player has them, the words in the player's language.
struct PromptPart { std::vector<std::wstring> keys; std::wstring text; };
std::vector<PromptPart> promptOf(const wchar_t* raw);
bool hasKey(const std::vector<PromptPart>& p);

// A text broken into lines by measured widths. Keys marked by \x01 and \x02, as
// Settings::withKeys(.., true) does, become caps.
struct FlowRun  { std::wstring text; bool key = false; float x = 0; };
struct Flow     { std::vector<std::vector<FlowRun>> lines; float pitch = 0; UiFont font = UiFont::Text; float high() const { return pitch * (float)lines.size(); } };

enum class Cap { Street, Menu, Lit };        // white on the street, an outline in a menu, amber when it waits

// What he is at: at the right, under the money. Empty and negative parts are left out.
struct TaskCard {
    std::wstring title, clock, head, body, note, count, sum, meterOf;
    UiColor accent = kLamp, headInk = kInk, sumInk = kGood, meterInk = kGood;
    bool  hurry = false;
    int   headMost = 5, bodyMost = 7;
    float meter = -1.0f, hold = 0.0f, progress = -1.0f;
    int   steps = 0, step = 0;
    struct Key { std::wstring key, text; };
    std::vector<Key> keys;
};

// For what is only read: the mouse belongs to the view.
inline DevUIInput noMouse() { DevUIInput in; in.mouseX = in.mouseY = -1.0f; return in; }

// Somebody speaks, over the middle of the lower edge.
struct Speech {
    std::wstring who, line;
    UiColor colour = kLamp;
    float share = 1.0f;                      // how much of the line is out
    bool  passing = false;                   // said on the way: the words alone, no plate and nothing to press
    float temper = -1.0f, temperOf = 0.0f;   // how loud it has got, and the mark it should come under
    std::wstring temperName;
    std::vector<std::wstring> keys, answers;
    std::vector<PromptPart>   foot;
};

class Pen {
public:
    explicit Pen(DevUI& u, float show = 1.0f);
    DevUI& ui;
    float s;                                 // one unit in pixels
    float show = 1.0f, dx = 0.0f, dy = 0.0f; // fades and shifts everything drawn: a thing on its way in is drawn as if it were there
    std::vector<JobMark>* trace = watched();

    float u(float v) const { return v * s; }
    float line(UiFont f = UiFont::Text) const { return ui.lineHeight(f); }
    float width(UiFont f, const std::wstring& t) const { return ui.wide(f, t.c_str()); }
    // Cut to `room` with three dots when it has to be.
    std::wstring fit(UiFont f, const std::wstring& t, float room) const;

    void text(UiFont f, float x, float y, const std::wstring& t, const UiColor& c, float edge = 0.0f) const;
    void right(UiFont f, float x, float y, const std::wstring& t, const UiColor& c, float edge = 0.0f) const;
    void middle(UiFont f, float x, float y, const std::wstring& t, const UiColor& c, float edge = 0.0f) const;
    void inBox(UiFont f, const Box& b, const std::wstring& t, const UiColor& c, float edge = 0.0f) const;      // in the middle both ways
    void mark(wchar_t m, float x, float y, const UiColor& c, bool large = false, float edge = 0.0f) const;
    void markIn(wchar_t m, const Box& b, const UiColor& c, bool large = false, float edge = 0.0f) const;
    float markSize(bool large = false) const { return ui.lineHeight(large ? UiFont::MarkLarge : UiFont::Mark); }

    Flow flow(UiFont f, const std::wstring& t, float room, int most = 99) const;
    void draw(const Flow& f, float x, float y, const UiColor& c, float edge = 0.0f, Cap cap = Cap::Menu) const;

    void fill(const Box& b, const UiColor& c, float radius = 0.0f) const;
    void outline(const Box& b, const UiColor& c, float radius, float t = 1.0f) const;
    void fade(const Box& b, const UiColor& from, const UiColor& to, bool down = false, float radius = 0.0f) const;
    void soft(const Box& b, float radius, float blur, const UiColor& c) const;
    void glass(const Box& b, const UiColor& tint = kPlate, float radius = kRound) const;     // radius in units
    void rule(float x, float y, float w) const { fill({ x, y, w, hair() }, kLine); }
    float hair() const { return s < 1.5f ? 1.0f : std::floor(s); }

    // ---- parts ----
    // The mark of the whole look: a short upright light, and its glow on what it stands at.
    void lamp(float x, float y, float h, const UiColor& c = kLamp) const;
    void lampRow(const Box& b, float on, const UiColor& c = kLamp) const;      // `on` 0..1

    float capHeight() const { return line(UiFont::Caption) + u(6.0f); }
    float capWidth(const std::wstring& key) const;
    float cap(float x, float y, const std::wstring& key, Cap how = Cap::Menu) const;         // returns its width
    // One line of a prompt; the width without drawing when `dry`.
    float prompt(float x, float y, const std::vector<PromptPart>& p, const UiColor& ink, bool dry = false, Cap how = Cap::Street, float edge = kOnStreet) const;

    void meter(const Box& b, float share, const UiColor& c, float edge = 0.0f) const;
    void toggle(const Box& b, float on, bool lit) const;           // `on` 0..1
    void slider(const Box& track, float share, float usual, bool lit) const;       // `usual` < 0: no notch
    void scroll(const Box& track, float first, float seen) const;                  // shares of the whole

    // ---- during play ----
    // Things at one edge stand one after another: the room for the next one of this
    // height is taken, and its top returned.
    float stack(DevUI::Dock at, float high, float gap = 8.0f) const;
    // A soft dark place on the street for more than one line of words.
    void  shade(const Box& b) const;
    // A prompt at its place, the lower middle.
    void  offer(const std::vector<PromptPart>& p) const;
    float cardWidth() const;
    float card(const TaskCard& c, float top) const;                     // returns where it ends
    // Something new: comes in from the right, says its line, goes. Returns where it ends.
    float notice(wchar_t mark, const std::wstring& over, const std::wstring& title, const std::wstring& text, float top, float shown, const UiColor& c = kLamp, int most = 3) const;
    // The number of the answer that was clicked, or -1.
    int   speech(const Speech& t, const DevUIInput& in) const;
};

} // namespace look
} // namespace pm
