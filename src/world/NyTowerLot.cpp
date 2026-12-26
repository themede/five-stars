// See NyTowerLot.h.
#include "NyTowerLot.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {
struct Pick { TowerKind kind; const char* name; const char* street; float x, z; };
// The middle of each house, as the layout has it. Chosen from a survey of all houses over
// 45 m: two boxes, nothing of any other part inside them or before their doors.
const Pick kPicks[kTowers] = {
    { TowerKind::Offices,    "HARBINGER BUILDING", "Fifth Avenue",   -26.0f, -358.8f },
    { TowerKind::Trading,    "CORLISS TOWER",      "Madison Avenue", 234.0f, -358.8f },
    { TowerKind::GrandHotel, "THE ALDERGATE",      "Fifth Avenue",   -26.0f, -280.0f },
    { TowerKind::CheapHotel, "HOTEL TARRANT",      "the side street", 88.2f, -342.9f },
    { TowerKind::Newspaper,  "THE LEDGERMAN",      "Madison Avenue", 166.0f, -280.0f },
    { TowerKind::LawFirm,    "QUARRIER HOUSE",     "Eighth Avenue", -296.0f, -358.8f },
    { TowerKind::Studio,     "BEACON STUDIOS",     "Madison Avenue", 234.0f, -441.2f },
    { TowerKind::Hospital,   "ST BRANNOC'S",       "Third Avenue",   396.0f, -358.8f },
    { TowerKind::GrandFlats, "THE BELVOIR",        "the side street", 275.6f, -374.6f },
    { TowerKind::PlainFlats, "ORCHARD COURT",      "the side street", -230.1f, -374.6f },
    { TowerKind::Lofts,      "NEEDLE TRADES HALL", "the side street", 320.5f, -457.1f },
    { TowerKind::Site,       "ONE LARCH PLACE",    "Third Avenue",   396.0f, -441.2f },
};
std::vector<TowerAt>& table() {
    static std::vector<TowerAt> all = [] {
        std::vector<TowerAt> t((size_t)kTowers);
        for (int i = 0; i < kTowers; ++i) { t[(size_t)i].kind = kPicks[i].kind; t[(size_t)i].name = kPicks[i].name; t[(size_t)i].street = kPicks[i].street; }
        return t;
    }();
    return all;
}
nya::Plan planFacing(const NyRect& r, const Vec3& out) {
    nya::Plan p{ NyBlock(), nya::Plan::West };
    if (out.z > .5f)       { p.o = Vec3(r.x1, 0, r.z1); p.r = Vec3(-1, 0, 0); }
    else if (out.z < -.5f) { p.o = Vec3(r.x0, 0, r.z0); p.r = Vec3(1, 0, 0); }
    else if (out.x < -.5f) { p.o = Vec3(r.x0, 0, r.z1); p.r = Vec3(0, 0, -1); }
    else                   { p.o = Vec3(r.x1, 0, r.z0); p.r = Vec3(0, 0, 1); }
    p.in = out * -1.0f;
    const bool alongX = std::fabs(out.z) > .5f;
    p.w = alongX ? r.x1 - r.x0 : r.z1 - r.z0;
    p.deep = alongX ? r.z1 - r.z0 : r.x1 - r.x0;
    return p;
}
// The rows and columns of CityRender's facade() for a tower whose ground floor is not its own.
TowerBody bodyOf(const nya::Plan& p, const CityFacade& f) {
    TowerBody b{};
    const Vec3 d = f.center - p.o;
    const float u = dot(d, p.r), v = dot(d, p.in), hu = std::fabs(dot(f.half, p.r)), hv = std::fabs(dot(f.half, p.in));
    b.u0 = u - hu; b.u1 = u + hu; b.v0 = v - hv; b.v1 = v + hv;
    b.y0 = f.center.y - f.half.y; b.y1 = f.center.y + f.half.y;
    b.floors = std::max(1, (int)std::round((b.y1 - b.y0) / 3.40f));
    b.step = (b.y1 - b.y0) / (float)b.floors;
    for (int w = 0; w < 4; ++w) {
        const float across = w & 1 ? hv : hu;
        b.panes[w] = std::max(2, (int)std::round((across - .36f) * 2 / 2.25f));
        b.pitch[w] = (across - .36f) * 2 / (float)b.panes[w];
        b.half[w] = b.pitch[w] * ((std::abs(f.variant) & 1) ? .43f : .376f);
    }
    return b;
}
}

const std::vector<TowerAt>& towers() { return table(); }
const TowerAt& towerOf(TowerKind k) { return table()[(size_t)k]; }
int TowerAt::storeys() const {
    int n = 1;
    for (const TowerBody& b : bodies) n += b.floors;
    return n;
}

void towerOpen(NyBlock& b) {
    for (int i = 0; i < kTowers; ++i) {
        const Pick& k = kPicks[i];
        for (size_t f = 0; f < b.facades.size(); ++f) {
            CityFacade& ground = b.facades[f];
            if (ground.upper || std::fabs(ground.center.x - k.x) > 1.0f || std::fabs(ground.center.z - k.z) > 1.0f) continue;
            TowerAt& t = table()[(size_t)i];
            t = TowerAt{};
            t.kind = k.kind; t.name = k.name; t.street = k.street;
            t.at = { ground.center.x - ground.half.x, ground.center.z - ground.half.z, ground.center.x + ground.half.x, ground.center.z + ground.half.z };
            t.plan = planFacing(t.at, ground.out);
            t.variant = std::abs(ground.variant);
            auto boxOf = [&](const CityFacade& c) -> NyBox* {
                for (NyBox& x : b.boxes) if (lengthSq(x.center - c.center) < 1e-6f && lengthSq(x.half - c.half) < 1e-6f) return &x;
                return nullptr;
            };
            NyBox* foot = boxOf(ground);
            if (!foot) continue;
            // The first floors may stand in granite; the tower is what is over them.
            const NyBox* over = f + 1 < b.facades.size() && b.facades[f + 1].upper ? boxOf(b.facades[f + 1]) : nullptr;
            if (!over) over = foot;
            t.tint = over->tint; t.skin = over->skin; t.glass = over->skin == NySkin::Metal;
            // The walls start over the ground floor; what was there stays a solid nobody sees,
            // so whoever does not go in finds the street as it was.
            const float top = ground.center.y + ground.half.y;
            NyBox low = *foot;
            low.center.y = low.half.y = .5f * kTowerGround;
            low.drawn = false;
            ground.half.y = .5f * (top - kTowerGround);
            ground.center.y = .5f * (top + kTowerGround);
            ground.upper = true;
            foot->half.y = ground.half.y; foot->center.y = ground.center.y;
            foot->drawn = false;
            t.bodies.push_back(bodyOf(t.plan, ground));
            float at = top;
            for (size_t n = f + 1; n < b.facades.size(); ++n) {
                const CityFacade& c = b.facades[n];
                if (!c.upper || std::fabs(c.center.y - c.half.y - at) > .02f || std::fabs(c.center.x - ground.center.x) > 8 || std::fabs(c.center.z - ground.center.z) > 8) break;
                if (NyBox* x = boxOf(c)) x->drawn = false;
                t.bodies.push_back(bodyOf(t.plan, c));
                at = c.center.y + c.half.y;
            }
            t.found = true;
            // The building site has no walls yet at the top: the boxes end lower, and an unseen one
            // stands for the frame, so that whoever looks for solids still finds a tower there.
            NyBox open; open.half = Vec3(0, 0, 0);
            if (t.kind == TowerKind::Site && t.bodies.back().floors > kSiteOpen + 1) {
                TowerBody& closed = t.bodies.back();
                const float cut = closed.step * (float)kSiteOpen;
                TowerBody frame = closed;
                closed.floors -= kSiteOpen; closed.y1 -= cut;
                frame.y0 = closed.y1; frame.floors = kSiteOpen; frame.open = true;
                const CityFacade was = b.facades[f + t.bodies.size() - 1];
                CityFacade& c = b.facades[f + t.bodies.size() - 1];
                NyBox* x = boxOf(c);
                c.half.y -= .5f * cut; c.center.y -= .5f * cut;
                if (x) { x->half.y = c.half.y; x->center.y = c.center.y; }
                open.center = Vec3(was.center.x, at - .5f * cut, was.center.z);
                open.half = Vec3(was.half.x, .5f * cut, was.half.z);
                open.tint = t.tint; open.skin = t.skin; open.drawn = false;
                t.bodies.push_back(frame);
            }
            // On the roof the stair comes up in the middle. The hut the layout put somewhere
            // else goes, and with it a tank that would stand on the stair.
            const TowerBody& last = t.bodies.back();
            const Vec3 mid = t.plan.at(.5f * (last.u0 + last.u1), 0, .5f * (last.v0 + last.v1)), core = t.plan.half(10.6f, 0, 4.8f);
            b.boxes.erase(std::remove_if(b.boxes.begin(), b.boxes.end(), [&](const NyBox& x) {
                if (x.center.y - x.half.y < at - .3f || !t.inside(x.center)) return false;
                const bool hut = x.skin == NySkin::Plaster && std::fabs(x.half.y - 1.3f) < .01f;
                const bool over = std::fabs(x.center.x - mid.x) < core.x + x.half.x && std::fabs(x.center.z - mid.z) < core.z + x.half.z;
                const bool wall = std::max(x.half.x, x.half.z) > 5.0f && t.kind != TowerKind::Site;          // the parapet
                return hut || (over && !wall);
            }), b.boxes.end());
            b.boxes.push_back(low);
            if (open.half.y > 0) b.boxes.push_back(open);
            NyBox head;                                              // the stair's and the lifts' house on the roof
            head.center = Vec3(mid.x, at + 1.7f, mid.z);
            head.half = Vec3(core.x - 1.2f, 1.7f, core.z - 1.2f);
            head.tint = t.tint; head.skin = t.skin; head.drawn = false;
            b.boxes.push_back(head);
            b.top = std::max(b.top, at + 3.4f);
            for (const NyBox& x : b.boxes)
                if (!x.drawn && t.inside(x.center, .5f)) t.own.push_back({ x.center, x.half });
            break;
        }
    }
}

std::vector<TowerFront> towerFront(const TowerAt& t) {
    std::vector<TowerFront> all;
    const float w = t.plan.w;
    const bool wide = w > 50.0f;
    const int bays = std::max(5, (int)std::lround(w / 5.4f)) | 1;           // odd: one is in the middle
    const float step = (w - .8f) / (float)bays;
    const float pier = wide ? 1.05f : .70f, half = .85f;
    for (int i = 0; i < bays; ++i) {
        const float a = .4f + step * (float)i + .5f * pier, b = a + step - pier, m = .5f * (a + b);
        const bool middle = i == bays / 2, beside = wide && std::abs(i - bays / 2) == 1 && t.kind != TowerKind::Hospital && t.kind != TowerKind::Site;
        if (middle || beside) {
            // A door in the middle of the bay, a light on each side of it.
            all.push_back({ a, m - half - .12f, .45f, 3.0f, false });
            all.push_back({ m - half, m + half, 0.0f, 2.45f, true });
            all.push_back({ m + half + .12f, b, .45f, 3.0f, false });
        } else
            all.push_back({ a, b, .62f, 3.0f, false });
    }
    return all;
}
bool towerSideDoor(const TowerAt& t, float& v0, float& v1) {
    if (t.plan.w < 50.0f || t.bodies.empty()) return false;
    v1 = t.plan.deep - 3.2f; v0 = v1 - 2.4f;
    return true;
}

} // namespace pm
