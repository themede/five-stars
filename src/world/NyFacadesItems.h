// The things NyFacades.cpp hangs on walls. A Frame here stands at the foot of a
// wall, in its middle, looking out; x runs along the wall, z away from it.
#pragma once
#include "NyRoofsItems.h"

namespace pm {
namespace nyfront {
using namespace nyhouse;
using nyroof::Pen;
using nyroof::kIron; using nyroof::kZinc; using nyroof::kPale; using nyroof::kGlass;
using nyroof::kLouvre; using nyroof::kTimber; using nyroof::kWarm;

// ---- the wall itself --------------------------------------------------------
void console(SimpleMeshData& m, const Frame& f, float x, float top, float drop, float out, float half, const Vec3& col);
void dentils(SimpleMeshData& m, const Frame& f, float x0, float x1, float y, float pitch, const Vec3& col);
// A full cornice standing over the wall head `y`: shelf far, blocks under it near.
void cornice(Pen& bulk, Pen& fine, const Frame& f, float half, float extra0, float extra1, float y,
             const Bays& b, int each, const Vec3& col, NySkin skin);
void decoCrest(Pen& p, const Frame& f, float half, float y, const Vec3& col, NySkin skin, Dice& g);
void quoins(SimpleMeshData& m, const Frame& f, float half, float y0, float y1, const Vec3& col);
void belt(SimpleMeshData& m, const Frame& f, float half, float y, const Vec3& col);
void downpipe(SimpleMeshData& m, const Frame& f, float x, float y0, float y1, const Vec3& col);
// ---- on it ------------------------------------------------------------------
void cooler(SimpleMeshData& m, const Frame& f, float x, float sill, float half, const Vec3& col);
void escape(SimpleMeshData& m, const Frame& f, const Bays& b, int lift);
void flagpole(Pen& p, const Frame& f, float x, float y, int look);
void standpipe(Pen& p, const Frame& f, float x);
void canopy(Pen& p, const Frame& f, int number, Dice& g);            // canvas on posts, 2.85 out
void hangingSign(Pen& p, const Frame& f, float x, float y, const char* word, Dice& g);
void bladeSign(Pen& p, const Frame& f, float x, float y, float room, const char* word, Dice& g);
void loadingFront(Pen& p, const Frame& f, float half, float high, int firm, Dice& g);
void star(SimpleMeshData& m, const Frame& f, float x, float y, float z, float r, const Vec3& col);
void hoist(Pen& p, const Frame& f, float x, float y);
// ---- on a blind wall --------------------------------------------------------
void breast(Pen& p, const Frame& f, float x, float y0, float y1, float half, const Vec3& brick, Dice& g);
void patch(SimpleMeshData& m, const Frame& f, float x, float y, float w, float h, float lift, const Vec3& col);
void grille(SimpleMeshData& m, const Frame& f, float x, float y, float w, float h);
void flue(SimpleMeshData& m, const Frame& f, float x, float y0, float y1);
void ghostSign(Pen& p, const Frame& f, float x, float y, float w, float h, const Vec3& wall, int ad, Dice& g);

} // namespace nyfront
} // namespace pm
