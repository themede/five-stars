// PhoneAppsPen.h - private to PhoneApps*.cpp: a page of the handset as a list of rows, and
// the lines people write.
//
// A page says what is on it from top to bottom, every frame. The page then scrolls by
// whole rows (DevUI cannot clip), moves the choice between the rows that have a number
// and says which one was pressed.
#pragma once
#include "PagePen.h"
#include "PhoneApps.h"

namespace pm {
namespace phoneink {
const UiColor kInk = look::kInk, kDim(0.970f, 0.958f, 0.930f, 0.68f), kFaint(0.970f, 0.958f, 0.930f, 0.42f);
// The screen lights itself, so its grounds are whole colours and not glass.
const UiColor kPage(0.040f, 0.047f, 0.062f, 1), kCard(0.082f, 0.094f, 0.118f, 1), kPick(0.200f, 0.165f, 0.100f, 1), kLine(0.150f, 0.165f, 0.195f, 1);
const UiColor kGold = look::kLamp, kGood = look::kGood, kBad = look::kBad, kBlue = look::kWay;
}

struct PhoneRow {
    enum Kind : int { Text = 0, Pair, Two, Button, Draw } kind = Text;
    std::wstring a, b, c;                     // left, right, and a second line, in the player's language
    UiColor ink = phoneink::kInk, side = phoneink::kDim;
    int   id = -1;                            // -1: cannot be chosen
    float lines = 1.0f;                       // its height
    int   bubble = 0;                         // of a letter: -1 theirs, 1 the player's own
    float bubbleWide = 0;
    bool  first = false, last = false;        // of its bubble
    UiFont font = UiFont::Text;
    float share = -1.0f;                      // a thin bar under it
    bool  adjust = false;                     // left and right change it
    std::function<void(PagePen&, float x, float y, float w, float h, bool on)> draw;
};

class PhonePage {
public:
    PhonePage(PhoneApps& a, PagePen& pen, const PhoneInput& in) : app(a), p(pen), in(in) {}
    PhoneApps& app;
    PagePen& p;
    const PhoneInput& in;
    float x = 0, y = 0, w = 0, h = 0;         // where the rows go
    bool  moved = false;                      // the mouse, since the last frame
    std::vector<PhoneRow> rows;

    float room() const { return w - 2.0f * margin(); }
    float margin() const { return p.u(16.0f); }
    void head(const std::string& t);          // a small heading
    void text(const std::string& t, const UiColor& c = phoneink::kInk, UiFont f = UiFont::Text);       // broken over as many rows as it needs
    void pair(int id, const std::string& a, const std::string& b, const UiColor& side = phoneink::kDim);
    void two(int id, const std::string& a, const std::string& under, const std::string& b = "", const UiColor& side = phoneink::kDim);
    void button(int id, const std::string& t, const UiColor& c = phoneink::kGold);
    void change(int id, const std::string& a, const std::string& b);
    void bubble(const std::string& t, bool mine);
    void gap(float lines = 0.4f);
    void draw(float lines, std::function<void(PagePen&, float, float, float, float, bool)> f, int id = -1);

    // Draws it all. Returns the number of the row that was pressed, or -1; `turned` is
    // -1 or 1 when a row that can be changed was pushed to a side.
    int  show(int* turned = nullptr);
};

// The app's icon; large ones carry the large mark.
void  phoneIcon(PagePen& p, PhoneApp a, float x, float y, float size);
wchar_t phoneMark(PhoneApp a);
UiColor phoneTone(PhoneApp a);
void  phoneSky(PagePen& p, int sky, bool night, float cx, float cy, float r);
// Nobody has a picture: a round in their own colour with their letters in it.
void  phoneFace(PagePen& p, int who, float x, float y, float size);

// ---- people and what they write ----------------------------------------------------------
// The city from across the water, by the light of the hour, behind the first page.
void  phoneCity(PagePen& p, int paper, float hour, float x, float y, float w, float h);

struct PhonePerson { const char* name; const char* trade; UiColor colour; const char* need; };
const std::vector<PhonePerson>& phonePeople();
struct PhoneAnswer { std::string say, reply; };           // what the player may write, and what comes back
struct PhoneLine {
    int who = 0;
    const char* key = "";
    std::string need, text;
    float after = 60.0f;                                  // seconds
    std::vector<PhoneAnswer> answers;
};
const std::vector<PhoneLine>& phoneScript();
int phoneLineOf(const std::string& key);                  // -1

struct PhoneReport { const char* fact; const char* head; const char* body; };       // %d in the body: how many there have been
const std::vector<PhoneReport>& phoneReports();
struct PhoneFiller { const char* head; const char* body; };
const std::vector<PhoneFiller>& phoneFiller();
const char* phoneReason(const std::string& fact, bool income);      // for the bank; null: says nothing about money
std::string phoneCallLine(const std::string& who, const PhoneFacts& f, int turn);     // what is said when the line is open

} // namespace pm
