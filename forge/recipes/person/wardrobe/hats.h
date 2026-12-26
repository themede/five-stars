// hats.h - headwear and glasses. All of it turns with the head bone and is built
// straight in the bind pose. The game presses the hair inside the hat, so a hat
// is fitted to the skull plus a finger of hair.
// Hat slots: 0 crown, 1 second cloth or band, 2 brim or rib, 3 inside, 4 metal, 5 extra.
#pragma once
#include "shoes.h"

namespace wear {

static const Vec3 kSkull(0, 1.700f, -.006f);
// The skull is a rounded box more than an egg: flat on top, full at the temples.
inline float skull(const Vec3& p, float ry = .108f) {
    Vec3 d = p - kSkull; const float rx = FEMALE ? .0800f : .0785f, rz = d.z > 0 ? (FEMALE ? .0945f : .0990f) : .0985f;
    float a = std::pow(std::pow(std::fabs(d.x)/rx, 2.25f) + std::pow(std::fabs(d.z)/rz, 2.25f), 1/2.25f), y = d.y > 0 ? d.y/ry : d.y/.30f;
    float k = std::pow(std::pow(a, 3.4f) + std::pow(std::fabs(y), 3.4f), 1/3.4f); return (k - 1)*.086f;
}
struct HatCut {
    float ease = .009f, tall = 0;                           // hair; how much higher than the skull
    float rimF = 1.728f, rimB = 1.690f;                      // height of the rim in front and behind
    int gores = 6; float th = .0022f; int stitch = 2;
    std::function<float(const Vec3&)> shape;                 // instead of the skull
    std::function<float(const Vec3&, const Vec3&)> relief;   // metres along the normal, after the cut
    std::function<int(const Vec3&)> panel; std::vector<Line> lines; std::function<int(int)> slot; std::function<float(const Vec3&)> extraSeam; float grid = .0062f; float wrinkle = .15f; bool rim = true;
};
struct Hat { HatCut q; Cloth c; Out out; };
inline float rimY(const HatCut& q, const Vec3& p) { return lerpf(q.rimB, q.rimF, sst(-.10f, .10f, p.z)); }
inline void makeCrown(Hat& h) {
    HatCut& q = h.q; useStand(0); h.out.headBone = RIG.head; Cloth& c = h.c;
    Field f = q.shape ? Field(q.shape) : Field([&q](const Vec3& p) { return skull(p, .108f + q.tall) - q.ease; });
    c.fromField(f, Vec3(-.17f, 1.60f, -.20f), Vec3(.17f, 1.97f, .19f), q.grid); c.cutAway([&](const Vec3& p) { return rimY(q, p) - p.y; });
    if (q.gores) for (int i = 0; i < q.gores/2; ++i) { float a = kPi*i/(q.gores/2); c.split([=](const Vec3& p) { return (p.x - kSkull.x)*std::cos(a) - (p.z - kSkull.z)*std::sin(a); }); }
    for (auto& l : q.lines) c.split(l);
    c.setPanels([&](const Vec3& p) { if (q.panel) { int k = q.panel(p); if (k >= 0) return k; } if (!q.gores) return p.z < kSkull.z ? 1 : 0; float a = std::atan2(p.x - kSkull.x, p.z - kSkull.z); return (int)std::floor((a + kPi)/(2*kPi)*q.gores + 1e-4f) % q.gores; }); c.ready();
    if (q.relief) { for (size_t i = 0; i < c.s.size(); ++i) c.x[i] = c.s[i] + c.n[i]*q.relief(c.s[i], c.n[i]); c.normals(); }
    Cloth::Finish e; e.flat = [&](const Vec3& p, int) { float a = std::atan2(p.x - kSkull.x, p.z - kSkull.z); Vec3 d = p - kSkull; float r = std::sqrt(d.x*d.x + d.z*d.z); return V2{ kZOther + a*std::max(.03f, r)*.98f, p.y + .06f - std::min(r, .06f) }; }; e.slot = [&](int pn) { return q.slot ? q.slot(pn) : 0; }; e.stitch = [&](int) { return q.stitch; }; e.hiddenSeam = [&](const Vec3&) { return !q.gores && q.lines.empty(); }; e.wrinkle = [&](const Vec3&) { return q.wrinkle; }; e.thick = [&](const Vec3&, int) { return q.th; }; e.tuck = .030f; e.relax = 80; e.rim = q.rim; if (q.extraSeam) e.extraSeam = q.extraSeam; c.emit(h.out, e);
}
// a point of the rim, w = 0 in front
inline SP rimAt(const Hat& h, float w, float up = 0) { Vec3 d(std::sin(w), 0, std::cos(w)); Vec3 o(0, 0, kSkull.z); o.y = rimY(h.q, Vec3(d.x*.08f, 0, d.z*.10f)) + up; return onRay(h.c, o, d); }
inline void bandRound(Hat& h, float up0, float up1, float th, int slot, int stitch, float lift = .0004f) { SheetOpt o; o.th = th; o.slot = slot; o.stitch = stitch; o.W = .58f; o.H = up1 - up0; o.loop = true; o.lift = lift; sheet(h.out, 64, 4, [&](float a, float v) { return rimAt(h, a*2*kPi, lerpf(up0, up1, v)); }, o); }
// The peak of a cap: `flat` 0 bent, 1 flat.
inline void visor(Hat& h, float len, float half, float flat, float th, int slot, int stitch = 4) {
    SheetOpt o; o.th = th; o.slot = slot; o.stitch = stitch; o.W = .19f; o.H = len; o.both = true; o.edgeV0 = false;
    sheet(h.out, 30, 12, [&](float a, float v) { float t = (a - .5f)*2, w = t*half; SP s = rimAt(h, w, .004f); float l = len*std::sqrt(std::max(0.f, 1 - std::pow(std::fabs(t), 2.6f))); Vec3 dir = normalizeSafe(Vec3(t*.16f, -.17f - (1-flat)*.10f, 1), Vec3(0,0,1)); Vec3 p = s.p + s.n*.0004f + dir*(v*l); p.y -= (1 - flat)*(3.6f*p.x*p.x)*sst(0, .5f, v) + flat*.5f*p.x*p.x; return SP{ p, Vec3(0,1,0), s.s }; }, o);
}
// A brim right round: width by angle, height by angle and by how far out.
inline void brim(Hat& h, const std::function<float(float)>& width, const std::function<float(float,float)>& rise, float th, int slot, int stitch, float up = .002f) {
    SheetOpt o; o.th = th; o.slot = slot; o.stitch = stitch; o.W = .62f; o.H = .07f; o.both = true; o.loop = true; o.edgeV0 = false; sheet(h.out, 72, 12, [&](float a, float v) { float w = a*2*kPi; SP s = rimAt(h, w, up); Vec3 d = normalizeSafe(Vec3(s.n.x, 0, s.n.z), Vec3(0,0,1)); Vec3 p = s.p - d*.001f + d*(v*width(w)); p.y += rise(w, v); return SP{ p, Vec3(0,1,0), s.s }; }, o);
}
inline void topButton(Hat& h, float r, int slot) { Hit t = h.c.ray(Vec3(0, 2.1f, kSkull.z), Vec3(0,-1,0)); if (t.ok) turned(h.out, t.p, t.s, Vec3(0,1,0), {{0,.0042f},{r*.5f,.0038f},{r*.9f,.0020f},{r,.0f}}, 16, slot, false); }
inline void eyelets(Hat& h, int slot) { for (int i = 0; i < 6; ++i) { float w = (i + .5f)*kPi/3; Hit t = h.c.ray(kSkull + Vec3(0, .03f, 0), normalizeSafe(Vec3(std::sin(w), .95f, std::cos(w)), Vec3(0,1,0))); if (t.ok) turned(h.out, t.p, t.s, t.n, {{.0012f,.0004f},{.0022f,.0011f},{.0034f,.0010f},{.0040f,0}}, 12, slot); } }
// knitted: columns that converge on the crown, a roll of a cuff
inline void cuffRoll(Hat& h, float y0, float height, float th, int slot, int stitch, float puff) { SheetOpt o; o.th = th; o.slot = slot; o.stitch = stitch; o.W = .60f; o.H = height; o.loop = true; o.both = true; sheet(h.out, 72, 10, [&](float a, float v) { SP s = rimAt(h, a*2*kPi, y0 + v*height); s.p = s.p + s.n*(th*.6f + puff*std::sin(kPi*lerpf(.12f, .95f, v))); return s; }, o); }

inline void toHead(Out& o) { o.headBone = RIG.head; }
// The head of the anatomical body against the one these were shaped on: crown 11 mm lower, the whole of it 12.5 mm
// further forward, eyes 13 mm higher (measured in stand.bin). A hat keeps its height over the eyes, glasses their eyes.
inline void toNewHead(Out& o, bool hat) {
    const Vec3 k(FEMALE ? .95f : 1.f, hat ? .90f : 1.f, .985f), at(0, hat ? 1.797f - 1.808f*.90f : .0128f, .0125f);
    for (OV& v : o.v) { v.s = Vec3(v.s.x*k.x, v.s.y*k.y, v.s.z*k.z) + at; v.p = Vec3(v.p.x*k.x, v.p.y*k.y, v.p.z*k.z) + at; v.n = normalizeSafe(Vec3(v.n.x/k.x, v.n.y/k.y, v.n.z/k.z), v.n); }
}

// ----------------------------------------------------------------- glasses ---
struct GlassCut { int shape = 0; float w = .052f, h = .042f, gap = .017f, y = 1.6765f, z = .1035f, curve = 3.0f, rim = .0013f; bool lens = true, doubleBar = false, half = false; float flat = 1; float temple = .0012f; };
inline V2 lensOutline(const GlassCut& g, float t) {        // t round the lens, x outward from the nose
    float c = std::cos(t), s = std::sin(t); float x, y; if (g.shape == 0) { float r = 1 + .10f*std::cos(t*1) *0; x = c*.5f*g.w*(1 - .16f*sst(.2f,-1.f,s))*r; y = s*.5f*g.h + (s < 0 ? -.10f*g.h*(1 + s)*0 : 0); y -= .06f*g.h*c*(s > 0 ? 0 : 1); }            // drop
    else if (g.shape == 1) { auto p = [](float v) { return (v < 0 ? -1.f : 1.f)*std::pow(std::fabs(v), .62f); }; x = p(c)*.5f*g.w*(1 + .06f*s); y = p(s)*.5f*g.h + .05f*g.h*c; }                    // squared, wider on top
    else { x = c*.5f*g.w; y = s*.5f*g.w; } return { x, y };
}
inline void glasses(Out& out, const GlassCut& g) {
    toHead(out); auto at = [&](float x, float y) { return Vec3(x, y, g.z - g.curve*x*x - .10f*(g.y - y)*0); }; auto sp = [&](Vec3 p) { return SP{ p, normalizeSafe(Vec3(p.x*2*g.curve, 0, 1), Vec3(0,0,1)), p }; }; const float cx = g.gap*.5f + g.w*.5f;
    for (int s = -1; s <= 1; s += 2) {
        if (g.lens) { SheetOpt o; o.th = .0014f; o.slot = 3; o.W = .1f; o.H = .02f; o.both = true; o.loop = true; o.edgeV0 = false; o.edgeV1 = false; sheet(out, 32, 5, [&](float a, float v) { V2 q = lensOutline(g, a*2*kPi); return sp(at(s*(cx + q.x*v), g.y + q.y*v)); }, o); }
        std::vector<SP> p; const int n = 24; for (int i = 0; i <= n; ++i) { V2 q = lensOutline(g, kPi*.5f + 2*kPi*i/n); p.push_back(sp(at(s*(cx + q.x), g.y + q.y))); } cord(out, p, g.rim, 0, 8, g.flat);
        V2 q = lensOutline(g, .45f); Vec3 h0 = at(s*(cx + q.x + g.rim*.4f), g.y + q.y); std::vector<SP> t; auto side = [&](Vec3 v) { t.push_back(SP{ v, Vec3((float)s, 0, .1f), v }); }; side(h0); side(Vec3(s*.0745f, h0.y + .001f, h0.z - .008f)); side(Vec3(s*.0785f, g.y + .013f, .050f)); side(Vec3(s*.0815f, g.y + .015f, .015f)); side(Vec3(s*.0835f, g.y + .0155f, -.008f)); side(Vec3(s*.0835f, g.y + .006f, -.024f)); side(Vec3(s*.0815f, g.y - .010f, -.033f)); cord(out, t, g.temple, g.shape == 1 ? 0 : 1, 6, g.flat > 1 ? 2.2f : 1); block(out, SP{ h0, Vec3((float)s*.5f,0,1), h0 }, Vec3(0,1,0), .0020f, .0030f, .0014f, 4, -.0012f);
    }
    V2 q = lensOutline(g, kPi - .5f); std::vector<SP> b; for (int i = 0; i <= 4; ++i) { float t = i/4.f, x = lerpf(-(cx + q.x), cx + q.x, t); Vec3 p = at(x, g.y + q.y + .003f*std::sin(t*kPi)); p.z += .0010f; b.push_back(sp(p)); } cord(out, b, g.rim*1.05f, 0, 7, g.flat);
    if (g.doubleBar) { std::vector<SP> d; V2 r = lensOutline(g, kPi - 1.15f); for (int i = 0; i <= 4; ++i) { float t = i/4.f; d.push_back(sp(at(lerpf(-(cx + r.x), cx + r.x, t), g.y + r.y))); } cord(out, d, g.rim, 0, 7); }
}
// One curved shield round the face.
inline void shield(Out& out, float w, float y0, float y1, float z, int lensSlot, int frameSlot, float depth, bool strap, float th) {
    toHead(out); auto at = [&](float a, float v) { float t = (a - .5f)*2, x = t*w; float zz = z - 7.4f*x*x*(1 + 30*x*x); float lo = y0 + .012f*std::exp(-sq(x/.016f)) + .010f*t*t*t*t, hi = y1 - .006f*t*t; Vec3 p(x, lerpf(lo, hi, v), zz - .004f*sq(2*v - 1)); Vec3 n = normalizeSafe(Vec3(14.8f*x, 0, 1), Vec3(0,0,1)); return SP{ p, n, p }; };
    SheetOpt o; o.th = th; o.slot = lensSlot; o.W = .17f; o.H = y1 - y0; o.both = true; sheet(out, 36, 8, at, o);
    auto edge = [&](float r, float back) { std::vector<SP> p; const int n = 22; for (int i = 0; i <= n; ++i) p.push_back(at((float)i/n, 1)); for (int i = 1; i <= 3; ++i) p.push_back(at(1, 1 - i/3.f)); for (int i = 1; i <= n; ++i) p.push_back(at(1 - (float)i/n, 0)); for (int i = 1; i <= 3; ++i) p.push_back(at(0, i/3.f)); for (SP& s : p) s.p = s.p - s.n*back; cord(out, p, r, frameSlot, 8, strap ? 1.7f : 1); };
    if (strap) { edge(.0065f, depth*.35f); edge(.0070f, depth*.75f); SheetOpt k; k.th = .0022f; k.slot = 1; k.stitch = 4; k.W = .50f; k.H = .038f; k.both = true; sheet(out, 40, 3, [&](float a, float v) { float t = lerpf(.60f, 2*kPi - .60f, a); Vec3 d(std::sin(t), 0, std::cos(t)); float r = .16f; Vec3 c(0, 1.700f + (v - .5f)*.038f, kSkull.z); for (int i = 0; i < 50; ++i) { float g = skull(c + d*r) - .0125f; if (g < .0002f) break; r -= std::max(.0005f, g*.8f); } if (std::cos(t) > .2f) r = std::min(r, .115f); Vec3 p = c + d*r; return SP{ p, d, p }; }, k); }
    else { for (int s = -1; s <= 1; s += 2) { SP h = at(s > 0 ? 1.f : 0.f, .72f); std::vector<SP> t; auto side = [&](Vec3 v) { t.push_back(SP{ v, Vec3((float)s, 0, .1f), v }); }; side(h.p); side(Vec3(s*.0790f, 1.690f, .040f)); side(Vec3(s*.0825f, 1.692f, .005f)); side(Vec3(s*.0835f, 1.684f, -.022f)); side(Vec3(s*.0815f, 1.668f, -.034f)); cord(out, t, .0022f, frameSlot, 7, 1.8f); }
        std::vector<SP> p; for (int i = 0; i <= 20; ++i) { SP s = at(i/20.f, 1); p.push_back(s); } cord(out, p, .0020f, frameSlot, 7, 1.3f); }
}

} // namespace wear
