// =============================================================================
//  CurbCarsPlan.h - which of the parked cars are drawn as what, this frame.
//
//  Five thousand cars stand in the two boroughs and some five hundred of them within
//  sight. Drawn one by one that would be two thousand draws a pass. So: the few one
//  could touch are drawn each by itself with an interior to look into; a run of up to
//  four neighbours further on is one mesh of three materials; further still one mesh
//  of one; and eighty metres square of streets, when all of it is far off, one mesh
//  for everything in it. No device: tests count the draws from this same list.
// =============================================================================
#pragma once
#include "CurbCars.h"

namespace pm {

enum class CurbShow : int {
    Single = 0,                          // one parked car, `index` a place
    Loose,                               // `index` into CurbCars::loose()
    Row,                                 // `index` a group, all of its cars at the middle level of detail
    FarRow,                              // the same at the coarsest
    Square                               // `index` a cell
};
struct CurbItem {
    CurbShow show = CurbShow::Single;
    int   index = 0, lod = 0;
    float away = 0;                      // metres from the eye to the box
    Vec3  lo, hi;
};
enum class CurbPass : int { Scene = 0, Prepass, Shadow };

class CurbCarsPlan {
public:
    void make(const CurbCars& curb, const Vec3& eye);
    const std::vector<CurbItem>& items() const { return m_items; }
    // How many draw calls one of them takes; 0: it is not in this pass.
    static int draws(const CurbCars& curb, const CurbItem& i, CurbPass pass);
    // The six planes of a view as rows of (a, b, c, d); a box outside any of them is not seen.
    static void planes(const Mat4& viewProj, float out[6][4]);
    static bool sees(const float planes[6][4], const Vec3& lo, const Vec3& hi);

    static constexpr float kTouch = 14, kRow = 46, kFarRow = 72, kSight = 172, kShadow = 42;    // metres
private:
    std::vector<CurbItem> m_items;
};

} // namespace pm
