// lower.h - trousers, shorts, leggings and skirts.
// Slots: 0 main, 1 second cloth or stripe, 2 rib or waistband, 3 lining, 4 hardware, 5 extra.
#pragma once
#include "upper.h"

namespace wear {

enum LegWaist { W_BAND, W_ELASTIC, W_NONE };
struct LowerCut {
    float waist = 1.020f, hem = .050f, band = .036f;        // heights on the hanging body
    float seat = .010f, thigh = .012f;                      // ease round the hips and the top of the leg
    float knee = .066f, ankle = .062f;                      // the tube's own radius there; the body wins where it is wider
    float legEase = .004f;                                  // never closer to the leg than this
    int waistKind = W_BAND; float ribHem = 0, ribR = .003f; // elastic cuff: height, ease
    float crease = 0, turnUp = 0, pleat = 0;                // pressed crease, turned-up cuff, front pleats
    int pockets = 1, back = 2, cargo = 0;                   // 1 jeans scoop, 2 slanted; back pockets: 1 patch, 2 jeans, 3 welt, 4 flap
    bool fly = true, loops = true, drawcord = false, stripe = false, bib = false, kneePanel = false;
    float th = .0018f; int stitch = 2, hemStitch = 9; bool tight = false; float grid = .0088f;
    Drape d; std::function<void(struct Lower&)> more;
};
struct Lower { LowerCut q; Cloth c; Out out; Polar hip, leg; };
static const float kLegUp = 9.f*kPi/180.f;
inline Vec3 legAxis(float y) { return Vec3(.0935f, y, lerpf(-.012f, .004f, sst(.15f, .55f, y))); }
inline Vec3 legBind(const Vec3& p) { return legIn(Vec3(std::fabs(p.x), p.y, p.z)); }
// Which part of the cloth is a leg of its own.
inline float legPart(const Vec3& p) { return sst(.905f, .815f, p.y); }

// Where a ray from the middle of the leg leaves the cloth: w = 0 front, 90 outside.
inline SP onLeg(const Lower& u, int side, float y, float w) { Vec3 a = legOut(legAxis(y)), d = turnOut(Vec3(std::sin(w), 0, std::cos(w)), 0, 0, LEGUP); if (!side) { a.x = -a.x; d.x = -d.x; } return onRay(u.c, a, d); }
// Where a ray from inside the body leaves the skin; `lift` metres above it.
inline SP onSkin(const Vec3& o, Vec3 d, float lift) { d = normalizeSafe(d, Vec3(0,0,1)); float t = .34f; const bool trunk = std::fabs(o.x) < .15f && o.y > .86f && o.y < 1.36f;      // the arms hang in the way of a ray from outside
    auto at = [&](const Vec3& p) { return trunk ? torsoField(Vec3(std::fabs(p.x), p.y, p.z)) : BODY.at(p); }; for (int k = 0; k < 90; ++k) { float g = at(o + d*t) - lift; if (g < .0002f) break; t -= std::max(.0006f, g*.8f); if (t < .01f) break; } Vec3 p = o + d*t; return { p, normalizeSafe(trunk ? normalOf(at, p) : BODY.grad(p), d), p }; }

inline void shellLower(Lower& u) {
    LowerCut& q = u.q; useStand(kLegUp);
    u.hip.read([](const Vec3& p) { Vec3 a(std::fabs(p.x), p.y, p.z); return smin(torsoField(a), legField(a), .061f*sst(.804f,.904f,p.y)); }, .78f, 1.12f, 0, -.006f, .28f);
    u.hip.span(q.tight ? .35f : .9f);
    u.hip.ease([&](float y, float) { return lerpf(q.seat, q.waistKind == W_BAND ? .0045f : .004f, sst(q.waist - .085f, q.waist - .03f, y)); }); if (!q.tight) u.hip.hang([](float, float) { return .16f; }); u.hip.blur(2);
    u.leg.read([](const Vec3& p) { return legField(p); }, -.02f, .97f, .0935f, 0, .16f);
    for (int j = 0; j < u.leg.NY; ++j) { const float y = lerpf(u.leg.y0, u.leg.y1, (float)j/(u.leg.NY-1));
        float want = y > .50f ? lerpf(q.knee, .098f + q.thigh, sst(.50f, .84f, y)) : lerpf(q.ankle, q.knee, saturate((y - .06f)/.44f));
        for (int i = 0; i < u.leg.NT; ++i) { float a = 2*kPi*i/u.leg.NT; float b = u.leg.R(j,i); if (y < .10f) b = std::min(b, .052f);       // the foot is not in the trouser leg
            float e = b + lerpf(q.legEase, std::max(q.legEase, q.thigh), sst(.55f, .82f, y)); float r = q.tight ? e : smax(e, want*(1 + .05f*std::cos(2*a)), .012f);
            if (q.crease > 0) r += q.crease*(std::exp(-sq(std::sin(a*.5f)/.09f)) + std::exp(-sq(std::cos(a*.5f)/.09f)))*sst(.93f, .78f, y);
            if (q.ribHem > 0) r = lerpf(r, b + q.ribR, sst(q.hem + q.ribHem + .035f, q.hem + q.ribHem*.8f, y));
            u.leg.R(j,i) = r; } }
    u.leg.blur(q.crease > 0 || q.tight ? 1 : 3);
    Field f = [&u](const Vec3& p0) { Vec3 p(std::fabs(p0.x), p0.y, p0.z), b = legIn(p); float l = u.leg.field(b); if (p.y < .79f) return l; float h = u.hip.field(p0); float k = .050f*sst(.80f, .90f, p.y) + 1e-4f;
        h = smax(h, .800f - p.y, .012f); l = p.y > .90f ? l + 4*sq(p.y - .90f) : l; return smin(h, l, k + .012f); };
    u.c.fromField(f, Vec3(-.38f, q.hem - .05f, -.30f), Vec3(.38f, q.waist + .03f, .30f), q.tight ? .0085f : q.grid);
}

inline void cutLower(Lower& u) {
    LowerCut& q = u.q; Cloth& c = u.c; const bool band = q.waistKind != W_NONE;
    c.cutAway([&](const Vec3& p) { return p.y - q.waist - .006f*sst(.02f, -.09f, p.z); }, [](const Vec3& p) { return p.y > .90f; });
    c.cutAway([&](const Vec3& p) { return q.hem - legBind(p).y; }, [](const Vec3& p) { return p.y < .82f; });
    if (band) c.split([&](const Vec3& p) { return p.y - q.waist - .006f*sst(.02f, -.09f, p.z) + q.band; }, [](const Vec3& p) { return p.y > .90f; });
    c.split([](const Vec3& p) { Vec3 b = legBind(p); return lerpf(p.z + .004f, b.z - legAxis(b.y).z, legPart(p)); });
    c.split([](const Vec3& p) { return p.x; }, [](const Vec3& p) { return p.y > .74f && std::fabs(p.x) < .07f; });
    if (q.ribHem > 0) c.split([&](const Vec3& p) { return legBind(p).y - q.hem - q.ribHem; }, [](const Vec3& p) { return p.y < .82f; });
    if (q.kneePanel) for (float y : {.44f, .59f}) c.split([=](const Vec3& p) { return legBind(p).y - y; }, [](const Vec3& p) { return p.y < .82f && p.z > -.02f; });
    c.setPanels([&](const Vec3& p) { Vec3 b = legBind(p); const int side = p.x > 0; const bool back = lerpf(p.z + .004f, b.z - legAxis(b.y).z, legPart(p)) < 0;
        if (band && p.y > q.waist + .006f*sst(.02f, -.09f, p.z) - q.band) return 10 + back; if (q.ribHem > 0 && p.y < .8f && b.y < q.hem + q.ribHem) return 20 + (back ? 2 : 0) + side; if (q.kneePanel && !back && b.y > .44f && b.y < .59f) return 30 + side; return (back ? 2 : 0) + side; });
    c.ready();
}

inline V2 flatLower(const LowerCut& q, const Vec3& p, int pn) {
    (void)q; const bool back = pn < 10 ? pn >= 2 : pn < 20 ? pn == 11 : pn < 30 ? pn >= 22 : false; const float sg = p.x > 0 ? 1.f : -1.f; float a = back ? std::atan2(-p.x, -p.z) : std::atan2(p.x, p.z); a = clampf(a, -1.8f, 1.8f); float u = a*.155f, v = p.y;
    if (pn < 10 || pn >= 20) { Vec3 b = legBind(p), ax = legAxis(b.y); float w = back ? std::atan2(b.x - ax.x, -(b.z - ax.z)) : std::atan2(b.x - ax.x, b.z - ax.z); const float s2 = back ? -sg : sg; u = lerpf(u, s2*(.115f + w*.080f), sst(.93f, .80f, p.y)); v = lerpf(v, b.y, sst(.93f, .80f, p.y)); }
    return { (back ? kZBack : kZFront) + u, v };
}

inline void waistParts(Out& out, const Cloth& c, const LowerCut& q) {
    const float top = q.waist, mid = q.waist - q.band*.5f;
    if (q.loops) for (float a : {.42f, -.42f, 1.62f, -1.62f, kPi}) { SheetOpt o; o.th = .0024f; o.slot = 0; o.stitch = 6; o.W = .011f; o.H = q.band + .012f; o.lift = .0016f; Vec3 d(std::sin(a), 0, std::cos(a)), t(std::cos(a), 0, -std::sin(a)); sheet(out, 2, 6, [&](float x, float v) { SP s = onRay(c, Vec3(0, lerpf(top - q.band - .010f, top - .003f, v), -.004f) + t*((x - .5f)*.011f), d); s.p = s.p + s.n*(.0016f*std::sin(kPi*v)); return s; }, o); }
    if (q.fly) { SheetOpt o; o.th = .0010f; o.slot = 0; o.stitch = 6; Patch p{ -.002f, .034f, top - q.band - .125f, top - q.band - .001f }; p.round = .028f; p.nu = 8; p.nv = 14; patch(out, c, p, o); }
    if (q.fly || q.waistKind == W_BAND) { SP s = onFace(c, .012f, mid, false); snap(out, s, .0085f, 4, .0010f); }
    if (q.drawcord) for (int k = -1; k <= 1; k += 2) { std::vector<SP> p; for (int i = 0; i <= 8; ++i) { SP a = onFace(c, k*(.010f + .0028f*i + .003f*std::sin(i*1.1f)), mid - .0165f*i, false); a.p = a.p + a.n*(.0032f + (i == 0 ? -.002f : 0)); p.push_back(a); } cord(out, p, .0025f, 2, 7); SP e = p.back(); block(out, SP{e.p - e.n*.002f, e.n, e.s}, Vec3(0,1,0), .0028f, .0080f, .0028f, 4); }
}
// Pocket openings seen from outside: a curved or a slanted edge with a doubled lip.
inline void sidePockets(Out& out, const Cloth& c, const LowerCut& q, float y1) {
    for (int s = 0; s < 2; ++s) { const float sg = s ? 1.f : -1.f; SheetOpt o; o.th = .0016f; o.slot = 0; o.stitch = 10; o.W = .014f; o.H = .13f; const bool jeans = q.pockets == 1;
        sheet(out, 3, 16, [&](float a, float v) { float x, y; if (jeans) { float w = v*kPi*.5f; x = .143f - .062f*std::sin(kPi*.5f - w)*1.f; y = y1 - .072f*std::sin(w); x -= (a - .5f)*.014f*std::cos(w)*0 + (a - .5f)*.013f*.7f; y -= (a - .5f)*.013f*.7f; } else { x = lerpf(.098f, .140f, v) + (a - .5f)*.013f; y = lerpf(y1, y1 - .155f, v); } return onFace(c, sg*x, y, false); }, o); }
}
// The bib of dungarees: a panel over the chest and two straps crossing the back, all lying on the skin's
// own shape a shirt's thickness out, so that the shirt under them is pressed and not cut.
inline void bib(Lower& u) {
    const float up = .012f, w0 = u.q.waist - .012f, w1 = 1.335f; SheetOpt o; o.th = .0022f; o.stitch = 6; o.W = .28f; o.H = w1 - w0; o.u0 = kZFront - .14f; o.v0 = w0; o.both = true;
    sheet(u.out, 22, 22, [&](float a, float v) { float hw = lerpf(.150f, .098f, sst(.0f, .75f, v)); float x = (2*a - 1)*hw; SP s = onSkin(Vec3(x*.55f, lerpf(w0, w1, v), -.02f), Vec3(x*.45f, 0, .13f), up); return s; }, o);
    SheetOpt k = o; k.both = false; k.W = .13f; k.H = .125f; k.u0 = kZOther; k.lift = .0014f; sheet(u.out, 10, 10, [&](float a, float v) { float x = (a - .5f)*.13f; return onSkin(Vec3(x*.55f, lerpf(1.165f, 1.285f, v) - .012f*(1 - std::fabs(2*a - 1))*(1 - v), -.02f), Vec3(x*.45f, 0, .13f), up); }, k);
    for (int s = -1; s <= 1; s += 2) { const int n = 40; SheetOpt q = o; q.W = .034f; q.H = .75f; q.u0 = kZOther;
        std::vector<SP> path; for (int i = 0; i <= n; ++i) { float t = (float)i/n; Vec3 or_, d; float x;
            if (t < .42f) { float k2 = t/.42f; x = s*lerpf(.084f, .098f, k2); float y = lerpf(1.310f, 1.400f, k2); or_ = Vec3(x, y, -.02f); d = Vec3(0, .10f*k2, 1); }
            else if (t < .60f) { float k2 = (t - .42f)/.18f, w = k2*kPi; x = s*lerpf(.098f, .090f, k2); or_ = Vec3(x, 1.400f, -.012f); d = Vec3(0, std::sin(w) + .05f, std::cos(w)); }
            else { float k2 = (t - .60f)/.40f; x = s*lerpf(.090f, -.070f, k2); or_ = Vec3(x, lerpf(1.400f, w0 + .010f, k2), -.01f); d = Vec3(0, 0, -1); }
            path.push_back(onSkin(or_, d, up + .001f)); }
        sheet(u.out, 3, n, [&](float a, float v) { int i = std::min((int)(v*n + .5f), n); SP p = path[i]; Vec3 al = normalizeSafe(path[std::min(i+1,n)].p - path[std::max(i-1,0)].p, Vec3(0,1,0)), side = normalizeSafe(cross(al, p.n), Vec3(1,0,0)); p.p = p.p + side*((a - .5f)*.034f); float g = BODY.at(p.p) - up*.8f; if (g < 0) p.p = p.p - p.n*g; p.s = p.p; return p; }, q);
        SP b = path[1]; b.p = b.p + b.n*.0025f; for (int e = -1; e <= 1; e += 2) block(u.out, SP{ b.p + Vec3(e*.019f, 0, 0), b.n, b.s }, Vec3(0,1,0), .0022f, .013f, .0018f, 4); block(u.out, SP{ b.p + Vec3(0, .013f, 0), b.n, b.s }, Vec3(1,0,0), .0022f, .019f, .0018f, 4); snap(u.out, SP{ b.p - Vec3(0, .012f, 0), b.n, b.s }, .0085f, 4, .0006f); }
}
inline void makeLower(Lower& u) {
    LowerCut& q = u.q; u.out.skirt = .012f; shellLower(u); cutLower(u); Cloth& c = u.c; Drape o = q.d;
    auto user = o.pin; o.pin = [&q, user](const Vec3& p) { float k = sst(q.waist - q.band - .030f, q.waist - q.band + .002f, p.y); if (q.ribHem > 0) k = std::max(k, sst(q.hem + q.ribHem + .004f, q.hem + q.ribHem - .012f, legBind(p).y)); return user ? std::max(k, user(p)) : k; };
    if (o.steps > 0 && !q.tight) c.drape(o);
    const bool jeans = q.stitch == 2;
    Cloth::Finish f; f.flat = [&](const Vec3& p, int pn) { return flatLower(q, p, pn); };
    f.slot = [&](int pn) { return pn >= 10 && pn < 12 ? (q.waistKind == W_ELASTIC ? 2 : 0) : pn >= 20 && pn < 24 ? 2 : pn >= 30 ? 1 : 0; };
    f.stitch = [&](int pn) { return pn >= 10 && pn < 12 ? (q.waistKind == W_ELASTIC ? 5 : 6) : pn >= 20 && pn < 24 ? 5 : jeans ? 9 : q.hemStitch; };
    f.wrinkle = [](const Vec3& p) { float y = legBind(p).y; return clampf(.35f + .55f*std::exp(-sq((y - .49f)/.07f)) + .55f*std::exp(-sq((p.y - .87f)/.05f)) + .5f*sst(.20f, .06f, y), 0, 1); };
    f.thick = [&](const Vec3&, int) { return q.th; }; f.tuck = q.hem > .3f ? .012f : .014f; c.emit(u.out, f);
    if (q.waistKind == W_BAND || q.drawcord) waistParts(u.out, c, q);
    const float y1 = q.waist - q.band - .002f; if (q.pockets) sidePockets(u.out, c, q, y1);
    if (q.back) for (int s = -1; s <= 1; s += 2) { if (q.back == 3) { SheetOpt k; k.th = .0018f; k.slot = 0; k.stitch = 4; k.W = .115f; k.H = .011f; sheet(u.out, 12, 3, [&](float a, float v) { return onFace(c, s*.080f + (a - .5f)*.115f, .925f + (v - .5f)*.011f, true); }, k); SP b = onFace(c, s*.080f, .908f, true); button(u.out, b, .0055f, 4, .0008f); continue; }
        SheetOpt k; k.th = q.th; k.slot = 0; k.stitch = q.back == 2 ? 8 : 6; Patch p{ s*.080f - .064f, s*.080f + .064f, .838f, .955f }; p.back = true; p.point = q.back == 2 ? .020f : 0; p.puff = .003f; patch(u.out, c, p, k);
        if (q.back == 2) for (int w = -1; w <= 1; w += 2) snap(u.out, onFace(c, s*.080f + w*.058f, .950f, true), .0036f, 4, q.th + .0004f);
        if (q.back == 4) { SheetOpt g = k; g.lift = q.th*1.7f; g.stitch = 6; Patch l{ p.x0 - .003f, p.x1 + .003f, .918f, .966f }; l.back = true; l.nv = 5; patch(u.out, c, l, g); } }
    if (q.cargo) for (int s = 0; s < 2; ++s) { SheetOpt k; k.th = q.th*1.4f; k.slot = 0; k.stitch = 6; k.W = .165f; k.H = .19f; const float y0 = q.hem > .4f ? .555f : .560f, y2 = y0 + .185f; sheet(u.out, 12, 12, [&](float a, float v) { SP p = onLeg(u, s, lerpf(y0, y2, v), kPi*.5f + (a - .5f)*1.55f); p.p = p.p + p.n*(.017f*std::min(1.f, 7*std::min(a, 1-a))*std::min(1.f, 7*v)*(1 - .55f*v)); return p; }, k);
        SheetOpt g = k; g.H = .062f; g.lift = q.th*1.6f; sheet(u.out, 12, 5, [&](float a, float v) { SP p = onLeg(u, s, lerpf(y2 - .046f, y2 + .014f, v), kPi*.5f + (a - .5f)*1.60f); p.p = p.p + p.n*(.012f*std::min(1.f, 7*std::min(a, 1-a))*(1 - v)); return p; }, g);
        for (int w = -1; w <= 1; w += 2) { SP p = onLeg(u, s, y2 - .030f, kPi*.5f + w*.46f); p.p = p.p + p.n*.0125f; snap(u.out, p, .0066f, 4, q.th*3); } }
    if (q.stripe) for (int s = 0; s < 2; ++s) for (int k = -1; k <= 1; k += 2) { SheetOpt g; g.th = .0008f; g.slot = 1; g.stitch = 4; g.W = .011f; g.H = .9f; sheet(u.out, 2, 70, [&](float a, float v) { float y = lerpf(q.hem + q.ribHem + .004f, q.waist - q.band - .004f, v); return onLeg(u, s, std::min(y, .93f) + (y > .93f ? (y - .93f) : 0), kPi*.5f + (k*.0105f + (a - .5f)*.011f)/lerpf(.075f, .10f, sst(.4f,.9f,y))); }, g); }
    if (q.turnUp > 0) for (int s = 0; s < 2; ++s) { SheetOpt g; g.th = q.th*2.2f; g.slot = 1; g.stitch = 4; g.W = .40f; g.H = q.turnUp; g.loop = true; g.lift = .0012f; sheet(u.out, 44, 4, [&](float a, float v) { return onLeg(u, s, q.hem + .001f + v*q.turnUp, a*2*kPi); }, g); }
    if (q.more) q.more(u);
}

// ------------------------------------------------------------------ skirts ---
struct SkirtCut { float waist = 1.045f, hem = .62f, band = .034f, seat = .008f, flare = .02f, slope = .02f; int pleats = 0; float pleatDepth = .02f; bool slit = false, buttons = false, panels = false; int tiers = 0; float th = .0016f; Drape d; int stitch = 3; bool fly = false; };
struct Skirt { SkirtCut q; Cloth c; Out out; Polar pol; };
inline float pleatWave(float t) { t = fr(t); return t < .72f ? t/.72f : (1 - t)/.28f; }          // a knife pleat: long face, short return
inline void makeSkirt(Skirt& u) {
    SkirtCut& q = u.q; useStand(0); u.out.skirt = q.flare > .03f ? .16f : .06f; const float top = q.waist - q.band;
    u.pol.read([](const Vec3& p) { Vec3 a(std::fabs(p.x), p.y, p.z); return p.y < 1.05f ? smin(torsoField(a), legField(a), .061f*sst(.70f,.904f,p.y)) : torsoField(a); }, q.hem - .05f, 1.12f, 0, -.004f, .28f);
    for (int j = 0; j < u.pol.NY; ++j) if (lerpf(u.pol.y0, u.pol.y1, (float)j/(u.pol.NY-1)) < .86f) for (int i = 0; i < u.pol.NT; ++i) u.pol.R(j,i) = std::max(u.pol.R(j,i), .085f);      // between the legs there is no body
    u.pol.span(1); u.pol.ease([&](float y, float) { return lerpf(q.seat, .004f, sst(q.waist - .09f, q.waist - .03f, y)); }); u.pol.hang([&](float, float) { return q.slope; }); u.pol.blur(3);
    if (q.flare > 0) u.pol.ease([&](float y, float) { return q.flare*std::pow(saturate((top - y)/(top - q.hem)), 1.1f); });
    Field f = [&u, &q, top](const Vec3& p) { float d = u.pol.field(p); if (q.pleats > 0) { float k = sst(top + .001f, top - .06f, p.y); d -= q.pleatDepth*(.18f + .82f*k)*(pleatWave(std::atan2(p.x, p.z + .004f)/(2*kPi)*q.pleats) - .4f)*(p.y < top ? 1.f : 0.f); } if (q.tiers) for (int i = 1; i < q.tiers; ++i) { float y = lerpf(top, q.hem, (float)i/q.tiers); d -= .008f*sst(y, y - .010f, p.y); } return d; };
    Cloth& c = u.c; c.fromField(f, Vec3(-.40f, q.hem - .04f, -.38f), Vec3(.40f, q.waist + .03f, .40f), q.pleats ? .0078f : .0088f);
    c.cutAway([&](const Vec3& p) { return p.y - q.waist; }); c.cutAway([&](const Vec3& p) { return q.hem - p.y; }); c.split([&](const Vec3& p) { return p.y - top; }); c.split([](const Vec3& p) { return p.z + .004f; });
    if (q.slit) c.cutAway([&](const Vec3& p) { return .0045f*sst(q.hem + .20f, q.hem + .16f, p.y) - std::fabs(p.x) - 1e-4f; }, [&](const Vec3& p) { return p.z < 0 && p.y < q.hem + .19f && std::fabs(p.x) < .03f; });
    for (int i = 1; i < q.tiers; ++i) { float y = lerpf(top, q.hem, (float)i/q.tiers); c.split([=](const Vec3& p) { return p.y - y; }); }
    c.setPanels([&](const Vec3& p) { const int b = p.z < -.004f; if (p.y > top) return 10 + b; int t = 0; for (int i = 1; i < q.tiers; ++i) t += p.y < lerpf(top, q.hem, (float)i/q.tiers); return b + 20*(t > 0) + 2*std::max(0, t-1); }); c.ready();
    Drape o = q.d; o.pin = [&](const Vec3& p) { return sst(top - .025f, top + .002f, p.y); }; if (o.steps > 0) c.drape(o);
    Cloth::Finish e; e.flat = [&](const Vec3& p, int pn) { const bool b = pn & 1; float a = b ? std::atan2(-p.x, -p.z) : std::atan2(p.x, p.z); const float R = length(Vec3(p.x, 0, p.z)); return V2{ (b ? kZBack : kZFront) + clampf(a, -1.8f, 1.8f)*R, p.y }; }; e.slot = [&](int pn) { return pn >= 10 && pn < 12 ? 2 : 0; }; e.stitch = [&](int pn) { return pn >= 10 && pn < 12 ? 6 : q.stitch; }; e.wrinkle = [](const Vec3&) { return .4f; }; e.thick = [&](const Vec3&, int) { return q.th; }; e.relax = q.pleats ? 60 : 160; c.emit(u.out, e);
    if (q.buttons) { SheetOpt k; k.th = q.th*1.5f; k.stitch = 6; placket(u.out, c, 0, .017f, q.hem + .003f, q.waist - .002f, k); const int n = std::max(3, (int)((q.waist - q.hem)/.075f)); for (int i = 0; i < n; ++i) snap(u.out, onFace(c, 0, lerpf(q.waist - .018f, q.hem + .05f, (float)i/(n-1)), false), .0080f, 4, q.th*1.8f); }
    LowerCut l; l.waist = q.waist; l.band = q.band; l.fly = q.fly; l.loops = q.fly; l.waistKind = q.fly ? W_BAND : W_NONE; if (q.fly) { waistParts(u.out, c, l); l.pockets = 1; sidePockets(u.out, c, l, top - .002f); for (int s = -1; s <= 1; s += 2) { SheetOpt k; k.th = q.th; k.stitch = 8; Patch p{ s*.080f - .060f, s*.080f + .060f, .865f, .965f }; p.back = true; p.point = .018f; patch(u.out, c, p, k); } }
}

} // namespace wear
