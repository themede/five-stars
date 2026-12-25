// =============================================================================
//  CityScreensType.h - lettering for the walls of the city, as lines.
//
//  Screens paint it into pixels (CityScreensPaint), signs bend it into tubes, cut
//  it out of tin and lay it on brick (src/world/NySignsKit). So a letter here is
//  its skeleton only: lines and arcs, one unit high from the baseline to the top
//  of a capital. How thick it is drawn, how wide, how much it leans and whether it
//  has serifs is the face's business, and one skeleton gives a dozen faces.
//
//  Text is UTF-8. Latin with its accents, Greek capitals, Cyrillic, Hangul put
//  together from its parts, and the few dozen Han characters shops here need.
// =============================================================================
#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "../core/Math.h"

namespace pm {
namespace signtype {

struct Pt { float x = 0, y = 0; };
using Line = std::vector<Pt>;                  // joined up; one point alone is a dot

struct Face {
    float weight = 0.15f;                      // of an upright stroke, against the height
    float thin = 1.0f;                         // a level stroke's share of that: 0.3 is a Didone
    float wide = 1.0f;                         // letters stretched, strokes not
    float lean = 0.0f;                         // metres to the right for a metre up
    float serif = 0.0f;                        // length of the feet on loose ends, in weights
    float gap = 0.0f;                          // more space between letters, against the height
    float waist = 0.5f;                        // where the middle bar sits: deco lettering drops or lifts it
    float strokeWide(const Pt& a, const Pt& b) const;      // along this direction, unleaned
};
enum class Look : int { Grotesk = 0, Heavy, Light, Narrow, Wide, Slab, Didone, Roman, Deco, High, Script, Brush, Count };
const Face& face(Look l);

// One written line: strokes placed and scaled for a height of `high`, starting at x = 0 on
// the baseline. `steps` is how many pieces a whole turn is cut into.
struct Set {
    std::vector<Line> lines;
    std::vector<int>   letter;                 // which letter of the text each line belongs to
    std::vector<float> heavy;                  // Han and Hangul are crowded: their strokes are thinner by this
    float width = 0;
};
Set   compose(const char* utf8, const Face& f, float high, int steps = 16);
float measure(const char* utf8, const Face& f, float high);
// The largest height, up to `most`, at which it is no wider than `width`.
float fit(const char* utf8, const Face& f, float width, float most);
int   letters(const char* utf8);               // how many, spaces included
bool  knows(const char* utf8);                 // is every letter of it drawn?
// Breaks at spaces into lines no wider than `width`.
std::vector<std::string> wrap(const char* utf8, const Face& f, float high, float width);
std::vector<std::string> split(const char* utf8);          // letter by letter, for a blade sign
std::string upper(const char* utf8);           // Latin, Greek and Cyrillic, accents kept

// The outline of a set stroke as quads: corners mitred, ends square (or footed).
struct Quad { Pt p[4]; };
void outline(const Line& l, const Face& f, float high, std::vector<Quad>& out);
void outline(const Set& s, const Face& f, float high, std::vector<Quad>& out);

} // namespace signtype
} // namespace pm
