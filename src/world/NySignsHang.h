// NySignsHang.h - signs that are not a shop front: what sticks out from a wall,
// stands on a roof, hangs on a lamp post, or is painted on bricks.
#pragma once
#include "NySignsFront.h"

namespace pm {
namespace nysign {

// ---- NySignsBlades.cpp: read by somebody walking along the wall --------------
// `w` is at the wall, at the foot of the sign. Both faces are made.
enum class Blade : int { Column, Neon, Arrow, Disc, Shield, Bulbs, Count };
struct BladeSize { float high, wide, thick; };                      // up the wall, out from it
BladeSize bladeSize(Blade b, const std::string& name, float most);
void bladeSign(const Inks& k, const Wall& w, Blade b, const Trade& t, const std::string& name, const BladeSize& s, Dice& g);
// Over the doors of a theatre: a lit box with tonight's title on three sides, a name in tube above.
struct Playing { std::string house, title, with; };
Playing playing(Dice& g);
void marquee(const Inks& k, const Wall& w, const Playing& p, float half, float deep, float y0, float y1);
void blinkerCase(const Inks& k, const Wall& w);                           // the dark board; its tubes are the mover's
const int kBlinks = 11;                                             // pictures in tube, one at a time on a board
void blinkerTubes(const Inks& k, const Wall& w, int picture);
void clockCase(const Inks& k, const Wall& w, const std::string& maker);   // the hands turn in the mover
constexpr float kClockOut = 1.02f, kClockRadius = .46f, kClockThick = .13f;

// ---- NySignsSky.cpp: on roofs and posts -------------------------------------
const char* roofName(Dice& g, bool works);
// Letters on a frame at a roof's edge; `w` in the middle of the edge, on the roof.
void roofLetters(const Inks& k, const Wall& w, const std::string& text, float half, float high, float legs, Look look, const Vec3& col);
struct Hood { const char* name; const char* line; Vec3 cloth, ink; Tube mark; };
const Hood& hoodAt(float x, float z);                               // the neighbourhood, for its banners
void postBanner(const Inks& k, const Wall& w, const Hood& h);             // `w` at the post's axis, reading across the arm

// ---- NySignsWalls.cpp: on bricks --------------------------------------------
int  ghostCount();
void ghostAdvert(const Inks& k, const Wall& w, int which, float half, float high, const Vec3& brick, Dice& g);    // `w` at its middle
void posterRow(const Inks& k, const Wall& w, float half, float y0, float y1, Dice& g);         // bills on bills, stickers between
void toLet(const Inks& k, const Wall& w, Dice& g);                        // a notice, .9 by .6
void menuCase(const Inks& k, const Wall& w, const Trade& t, const std::string& name, Dice& g); // by the door, .30 by .44

// ---- NySignsMural.cpp: street art, painted wide or tall -----------------------
constexpr int kMurals = 14;
void mural(const Inks& k, const Wall& w, int which, float half, float high, Dice& g);          // `w` at its middle; half its sizes

} // namespace nysign
} // namespace pm
