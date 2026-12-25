// PhoneAppsPen.h - private to PhoneApps*.cpp: a page of the handset as a list of rows, and
// the lines people write.
//
// A page says what is on it from top to bottom, every frame. The page then scrolls by
// whole rows (DevUI cannot clip), moves the choice between the rows that have a number
// and says which one was pressed.
#pragma once
#include "PhoneApps.h"

namespace pm {
namespace phoneink {
const UiColor kInk(0.94f, 0.95f, 0.97f), kDim(0.63f, 0.67f, 0.73f), kFaint(0.40f, 0.44f, 0.50f);
const UiColor kPage(0.045f, 0.052f, 0.066f, 1), kCard(0.095f, 0.110f, 0.138f, 1), kPick(0.16f, 0.25f, 0.38f, 1), kLine(0.17f, 0.19f, 0.23f, 1);
const UiColor kGold(0.97f, 0.72f, 0.30f), kGood(0.42f, 0.83f, 0.52f), kBad(0.97f, 0.45f, 0.39f), kBlue(0.38f, 0.70f, 1.0f);
}

struct PhoneRow {
    enum Kind : int { Text = 0, Pair, Two, Button, Draw } kind = Text;
    std::string a, b, c;                      // left, right, and a second line
    UiColor ink = phoneink::kInk, side = phoneink::kDim;
    int   id = -1;                            // -1: cannot be chosen
    float lines = 1.0f;                       // its height
    int   bubble = 0;                         // of a letter: -1 theirs, 1 the player's own
    int   bubbleWide = 0;
    float share = -1.0f;                      // a thin bar under it
    bool  adjust = false;                     // left and right change it
    std::function<void(JobPen&, float x, float y, float w, float h, bool on)> draw;
};

class PhonePage {
public:
    PhonePage(PhoneApps& a, JobPen& pen, const PhoneInput& in) : app(a), p(pen), in(in) {}
    PhoneApps& app;
    JobPen& p;
    const PhoneInput& in;
    float x = 0, y = 0, w = 0, h = 0;         // where the rows go
    bool  moved = false;                      // the mouse, since the last frame
    std::vector<PhoneRow> rows;

    int  letters() const { return (int)((w - 2.0f * p.cell) / p.cell + 0.01f); }
    void head(const std::string& t);          // a small heading
    void text(const std::string& t, const UiColor& c = phoneink::kInk);       // broken over as many rows as it needs
    void pair(int id, const std::string& a, const std::string& b, const UiColor& side = phoneink::kDim);
    void two(int id, const std::string& a, const std::string& under, const std::string& b = "", const UiColor& side = phoneink::kDim);
    void button(int id, const std::string& t, const UiColor& c = phoneink::kGold);
    void change(int id, const std::string& a, const std::string& b);
    void bubble(const std::string& t, bool mine);
    void gap(float lines = 0.4f);
    void draw(float lines, std::function<void(JobPen&, float, float, float, float, bool)> f, int id = -1);

    // Draws it all. Returns the number of the row that was pressed, or -1; `turned` is
    // -1 or 1 when a row that can be changed was pushed to a side.
    int  show(int* turned = nullptr);
};

// Digits, a colon, a point and a minus, as large as wanted; the letters of DevUI have one size.
float phoneDigits(JobPen& p, float x, float y, float high, const std::string& t, const UiColor& c, bool dry = false);
void  phoneIcon(JobPen& p, PhoneApp a, float x, float y, float size);
void  phoneSky(JobPen& p, int sky, bool night, float cx, float cy, float r);
void  phoneFace(JobPen& p, int who, float x, float y, float size);

// ---- people and what they write ----------------------------------------------------------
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
