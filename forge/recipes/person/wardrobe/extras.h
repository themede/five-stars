// extras.h - scarves, ties, belts, bags, gloves, watches.
#pragma once
#include "hats.h"

namespace wear {

inline SP lifted(SP s, float d) { s.p = s.p + s.n*d; return s; }
// A point over the skin of the trunk at height y, w = 0 in front, 90 on the side of x > 0.
inline SP trunkAt(float y, float w, float lift) { return onSkin(Vec3(0, y, -.008f), Vec3(std::sin(w), 0, std::cos(w)), lift); }
// All the vertices from `first` on move with one place of the body.
inline void hold(Out& o, size_t first, const Vec3& s) { for (size_t i = first; i < o.v.size(); ++i) { o.v[i].s = s; o.v[i].held = true; } }

// A band along a path that knows its own normals.
inline void ribbon(Out& out, const std::vector<SP>& p, float w, float th, int slot, int stitch, bool both, float u0 = kZOther, float wr = 0, int nu = 3, const std::function<float(float)>& width = nullptr) {
    const int n = (int)p.size() - 1; float L = 0; for (int i = 0; i < n; ++i) L += length(p[i+1].p - p[i].p); SheetOpt o; o.th = th; o.slot = slot; o.stitch = stitch; o.W = w; o.H = L; o.both = both; o.u0 = u0; o.wr = wr;
    sheet(out, nu, n, [&](float a, float v) { int i = std::min((int)(v*n + .5f), n); SP s = p[i]; Vec3 al = normalizeSafe(p[std::min(i+1,n)].p - p[std::max(i-1,0)].p, Vec3(0,1,0)), side = normalizeSafe(cross(al, s.n), Vec3(1,0,0)); const float ww = width ? width(v) : w; s.p = s.p + side*((a - .5f)*ww); return s; }, o);
}
// A closed strap over one shoulder and under the other arm: x > 0 shoulder when side is 1.
inline std::vector<SP> sash(int side, float hipY, float lift, int n = 60) {
    std::vector<SP> p; const Vec3 sh(side*.085f, 1.430f, -.012f), hp(-side*.130f, hipY, -.006f); Vec3 mid = (sh + hp)*.5f, ax = normalizeSafe(sh - hp, Vec3(0,1,0));
    for (int i = 0; i <= n; ++i) { float w = 2*kPi*i/n; Vec3 d = ax*std::cos(w) + Vec3(0,0,1)*(std::sin(w)*.62f); Vec3 o = mid + ax*(std::cos(w)*length(sh - hp)*.42f); p.push_back(onSkin(o, normalizeSafe(d, ax), lift)); }
    for (int k = 0; k < 2; ++k) { auto q = p; for (int i = 0; i <= n; ++i) { const SP &a = q[(i + n - 1) % n], &b = q[(i + 1) % n]; p[i].p = (a.p + q[i].p*2.f + b.p)*.25f; p[i].n = normalizeSafe(a.n + q[i].n*2.f + b.n, q[i].n); } } for (SP& s : p) { float g = std::min(BODY.at(s.p), torsoField(Vec3(std::fabs(s.p.x), s.p.y, s.p.z))) - lift; if (g < 0) s.p = s.p - s.n*g; } return p;
}
// A sewn bag: a rounded box with a welt round its edge. `front` is the side seen.
struct BagCut { Vec3 c, h; float round = .03f, bulge = .012f; Vec3 hold_; float yaw = 0; int slot = 0, stitch = 10; float sag = 0; float grid = .0075f; };
inline Vec3 bagPoint(const BagCut& b, Vec3 q) { float c = std::cos(b.yaw), s = std::sin(b.yaw); return b.c + Vec3(q.x*c + q.z*s, q.y, -q.x*s + q.z*c); }
inline Vec3 bagLocal(const BagCut& b, const Vec3& p) { Vec3 d = p - b.c; float c = std::cos(b.yaw), s = std::sin(b.yaw); return Vec3(d.x*c - d.z*s, d.y, d.x*s + d.z*c); }
inline Cloth bagBody(Out& out, const BagCut& b, bool piping = true) {
    const size_t v0 = out.v.size(); Cloth c; Field f = [&b](const Vec3& p) { Vec3 q = bagLocal(b, p); float k = (1 - sq(clampf(q.x/b.h.x, -1, 1)))*(1 - sq(clampf(q.y/b.h.y, -1, 1))); Vec3 h = b.h; h.x *= 1 + b.sag*sst(.6f, -1.f, q.y/b.h.y); float d = sdBox(q, h, b.round); return d - b.bulge*k; }; const float R = length(b.h) + .05f;
    c.fromField(f, b.c - Vec3(R,R,R), b.c + Vec3(R,R,R), b.grid); auto edge = [&b](const Vec3& p) { return bagLocal(b, p).z - b.h.z*.62f; }; c.split(edge); c.setPanels([&](const Vec3& p) { return edge(p) > 0 ? 0 : bagLocal(b, p).z < -b.h.z*.6f ? 2 : 1; }); c.ready();
    for (size_t i = 0; i < c.s.size(); ++i) c.x[i] = c.s[i] + c.n[i]*(.0040f*(noise(c.s[i]*34.f) - .5f)); c.normals();
    Cloth::Finish e; e.flat = [&](const Vec3& p, int pn) { Vec3 q = bagLocal(b, p); return pn == 1 ? V2{ kZOther + std::atan2(q.x, q.y)*(b.h.x + b.h.y)*.5f, q.z } : V2{ kZOther + q.x, q.y }; }; e.slot = [&](int) { return b.slot; }; e.stitch = [&](int) { return b.stitch; }; e.wrinkle = [](const Vec3&) { return .5f; }; e.relax = 30; c.emit(out, e);
    if (piping) { std::vector<SP> p; for (int i = 0; i <= 48; ++i) { float w = 2*kPi*i/48; Vec3 d(std::sin(w), std::cos(w), 0); Vec3 o = bagPoint(b, Vec3(0,0,b.h.z*.62f)), dd = bagPoint(b, d) - b.c; Hit h = c.ray(o, dd); if (h.ok) p.push_back(toSP(h)); } cord(out, p, .0022f, 1, 6); }
    hold(out, v0, b.hold_); return c;
}
inline SP bagFace(const Cloth& c, const BagCut& b, float x, float y) { Vec3 o = bagPoint(b, Vec3(x, y, .3f)), d = bagPoint(b, Vec3(0,0,-1)) - b.c; Hit h = c.ray(o, d); if (!h.ok) { h.p = h.s = bagPoint(b, Vec3(x, y, b.h.z)); h.n = d*-1.f; } return toSP(h); }
inline void bagPocket(Out& out, const Cloth& c, const BagCut& b, float x0, float x1, float y0, float y1, float puff, int slot, float round = .015f, float lift = 0, int stitch = 6) {
    const size_t v0 = out.v.size(); SheetOpt o; o.th = .0018f; o.slot = slot; o.stitch = stitch; o.W = x1 - x0; o.H = y1 - y0; o.lift = lift; sheet(out, 14, 14, [&](float a, float v) { float yb = y0; float e = std::min(a, 1-a)*(x1 - x0); if (e < round) yb += round - std::sqrt(std::max(0.f, round*round - sq(round - e))); SP s = bagFace(c, b, lerpf(x0, x1, a), lerpf(yb, y1, v)); s.p = s.p + s.n*(puff*std::min(1.f, 5*std::min(a, 1-a))*std::min(1.f, 5*std::min(v, 1-v))); return s; }, o); hold(out, v0, b.hold_);
}
inline void bagZip(Out& out, const Cloth& c, const BagCut& b, float x0, float x1, float y, float lift = 0) { const size_t v0 = out.v.size(); SheetOpt o; o.th = .0016f; o.slot = 5; o.W = .013f; o.H = x1 - x0; o.lift = lift; sheet(out, 3, 20, [&](float a, float v) { return bagFace(c, b, lerpf(x0, x1, v), y + (a - .5f)*.013f); }, o); SP s = bagFace(c, b, x1 - .012f, y - .010f); s.p = s.p + s.n*lift; block(out, s, Vec3(0,1,0), .0030f, .0130f, .0010f, 4, .002f); hold(out, v0, b.hold_); }

// ------------------------------------------------------------------- hands ---
// The middle of the wrist, the palm and the curled fingers, between their back and their palm side.
inline float handMid(float y) {
    const Vec3 w = RIG.skel.bindWorldPos[RIG.hand[1]]; const float t = (y - w.y)*1000.f; const Vec3* j = hands::J[kMiddle]; if (t >= 0) return w.x; Vec3 a(0, 0, 0);
    for (int k = 0; k < 4; ++k) { if (t >= j[k].y) return w.x + lerpf(a.x, j[k].x, (a.y - t)/std::max(a.y - j[k].y, .1f))*.001f; a = j[k]; } return w.x + a.x*.001f;
}
inline SP armAt(int side, float y, float w, float lift) {        // on the skin of a hanging arm, given in the stand; w = 0 front, 90 outside
    Vec3 a = armAxis(std::min(y, 1.43f)); a.x = lerpf(a.x, handMid(y), sst(1.030f, .990f, y)); a.y = y; Vec3 d(std::sin(w), 0, std::cos(w)); float r = .09f; for (int k = 0; k < 70; ++k) { float g = armField(a + d*r) - lift; if (g < .0002f) break; r -= std::max(.0004f, g*.8f); if (r < .004f) break; }
    Vec3 p = a + d*r; Vec3 n = normalOf([](const Vec3& q) { return armField(q); }, p); p = armUp(p); n = turnOut(n, 0, 0, kArmUp); if (!side) { p.x = -p.x; n.x = -n.x; } return SP{ p, n, p };
}
struct GloveCut { float lift = .0024f, cuff = .945f; bool fingerless = false; float ribH = 0; bool seams = true; float th = .0018f; float puff = 0; };
inline Cloth makeGlove(Out& out, const GloveCut& q) {
    useStand(0); Cloth c; auto dn = [](const Vec3& p) { return armDown(Vec3(std::fabs(p.x), p.y, p.z)); };
    c.fromField([&](const Vec3& p) { Vec3 b = dn(p); return armField(b) - q.lift - q.puff*sst(.89f, .94f, b.y); }, Vec3(-.66f, .74f, -.08f), Vec3(.66f, 1.08f, .10f), .0034f);
    c.cutAway([&](const Vec3& p) { return dn(p).y - q.cuff; }); if (q.fingerless) c.cutAway([&](const Vec3& p) { Vec3 b = dn(p); const Vec3 h = (b - RIG.skel.bindWorldPos[RIG.hand[1]])*1000.f; return (hands::fingerField(h, kThumb) < hands::fingerField(h, kIndex) ? .846f : .806f) - b.y; });
    c.split([&](const Vec3& p) { Vec3 b = dn(p); return b.x - handMid(b.y); }, nullptr); if (q.ribH > 0) c.split([&](const Vec3& p) { return dn(p).y - q.cuff + q.ribH; });
    c.setPanels([&](const Vec3& p) { Vec3 b = dn(p); int k = (b.x > handMid(b.y)) + 2*(p.x > 0); if (q.ribH > 0 && b.y > q.cuff - q.ribH) k += 10; return k; }); c.ready();
    for (size_t i = 0; i < c.s.size(); ++i) { Vec3 b = dn(c.s[i]); float k = .0011f*(noise(c.s[i]*90.f) - .5f) - .0008f*std::exp(-sq((b.y - .812f)/.004f)); c.x[i] = c.s[i] + c.n[i]*k; } c.normals();
    Cloth::Finish e; e.flat = [&](const Vec3& p, int pn) { Vec3 b = dn(p); return V2{ kZOther + (pn & 1 ? b.z : -b.z), b.y }; }; e.slot = [&](int pn) { return pn >= 10 ? 2 : (pn & 1) ? 0 : 1; }; e.stitch = [&](int pn) { return pn >= 10 ? 5 : q.seams ? 1 : 0; }; e.wrinkle = [](const Vec3&) { return .8f; }; e.thick = [&](const Vec3&, int) { return q.th; }; e.tuck = .008f; e.relax = 60; c.emit(out, e); return c;
}
inline void strapRing(Out& out, int side, float y, float h, float lift, float th, int slot, int stitch, int seg = 36) { SheetOpt o; o.th = th; o.slot = slot; o.stitch = stitch; o.W = .18f; o.H = h; o.loop = true; o.both = true; sheet(out, seg, 4, [&](float a, float v) { return armAt(side, y + (v - .5f)*h, a*2*kPi, lift); }, o); }
inline void watch(Out& out, float r, float h, int bezelSlot, bool round_, bool links, float strapH) {
    useStand(0); const int side = 1; const float y = .932f; SP at = armAt(side, y, kPi*.5f, .0012f); const Vec3 up = turnOut(Vec3(0,1,0), 0, 0, kArmUp);
    if (links) { const int n = 22; for (int i = 0; i < n; ++i) { float w = kPi*.5f + .42f + (2*kPi - .84f)*i/(n - 1); SP s = armAt(side, y, w, .0008f); for (int k = -1; k <= 1; ++k) { SP t = s; t.p = t.p + up*(k*strapH*.33f); block(out, t, cross(t.n, up), strapH*.155f, .0034f, .0011f, k ? 0 : 1, 0, .5f); } } }
    else { SheetOpt o; o.th = .0024f; o.slot = 1; o.stitch = 6; o.W = .15f; o.H = strapH; o.both = true; sheet(out, 34, 4, [&](float a, float v) { float w = kPi*.5f + .36f + (2*kPi - .72f)*a; float k = strapH*(1 - .16f*std::sin(a*kPi)); return armAt(side, y + (v - .5f)*k, w, .0020f); }, o); SP b = armAt(side, y, -kPi*.5f, .0040f); for (int e = -1; e <= 1; e += 2) { SP t = b; t.p = t.p + up*(e*strapH*.55f); block(out, t, cross(t.n, up), .0010f, .0070f, .0010f, 4); t = b; t.p = t.p + cross(b.n, up)*(e*.0065f); block(out, t, up, .0010f, strapH*.55f, .0010f, 4); } }
    const Vec3 n = at.n, c = at.p + n*.0010f; if (round_) { turned(out, c, at.s, n, {{r*.80f,h},{r*.90f,h + .0010f},{r*.985f,h + .0006f},{r,h*.75f},{r*.98f,h*.2f},{r*.90f,-.0010f}}, 32, bezelSlot, false); turned(out, c, at.s, n, {{0,h + .0002f},{r*.5f,h + .0002f},{r*.82f,h - .0001f}}, 28, 3, false); }
    else { block(out, SP{c, n, at.s}, up, r*.92f, r*1.08f, h*.5f, bezelSlot, 0, .30f); block(out, SP{c + n*(h - .0006f), n, at.s}, up, r*.78f, r*.92f, .0006f, 3, 0, .28f); }
    Vec3 q = normalizeSafe(cross(n, up), up)*-1.f; turned(out, c + n*(h*.5f) + q*r, at.s, q, {{0,.0034f},{.0018f,.0032f},{.0022f,.0024f},{.0022f,0}}, 10, bezelSlot);
    if (round_) for (int k = 0; k < 2; ++k) { float a = k ? 1.05f : 0.f; std::vector<SP> hnd; Vec3 d = up*std::cos(a) + q*std::sin(a); for (int i = 0; i <= 2; ++i) { Vec3 p = c + n*(h + .0006f) + d*(r*(k ? .62f : .45f)*i/2.f); hnd.push_back(SP{p, n, at.s}); } cord(out, hnd, .0005f, 4, 5); }
}

} // namespace wear
