// shoes.h - footwear. One shoe is made for the left hand side of the picture
// (x > 0) and mirrored. A shoe is not cut round the bare foot but round a last:
// the game hides what is inside.
// Slots: 0 upper, 1 second upper, 2 laces, 3 sock or lining, 4 metal, 5 sole.
#pragma once
#include "lower.h"

namespace wear {

struct ShoeCut {
    float toeL = .198f, toeW = .047f, toeH = .034f, toeBox = 0;          // where the toe ends, half width of the ball, height of the toe; 1: squared off
    float point = 0;                                                    // pulled to a point (cowboy, oxford)
    float vamp = .036f, top = .085f, shaftR = .044f, dip = .012f;        // instep; height of the opening, its radius, how much lower it is at the sides
    float shaftLean = 0;                                                 // extra radius at the top of a boot's shaft
    float sole = .024f, heel = 0, welt = .004f, soleRound = .3f; int tread = 0; float flareHeel = 0; float rocker = .010f;
    bool foxing = false;                                                // rubber tape round the side, toe cap of rubber (canvas shoes)
    int laces = 6; float laceTop = .076f, laceLow = .118f; bool hooks = false; int closure = 1;    // 1 laces, 0 none, 2 elastic sides
    int panels = 1;                                                     // 0 whole, 1 sports shoe, 2 toe cap and heel, 3 toe cap, 4 cowboy, 5 moccasin
    float sock = .19f, collar = .0055f, th = .0022f; bool pullTab = false, quilted = false;
    std::function<void(struct Shoe&)> more;
};
struct Shoe { ShoeCut q; Cloth c; Out out; };

// The outline of the sole, seen from above: < 0 inside.
inline float lastPlan(const ShoeCut& q, float x, float z, float grow = 0) {
    Vec3 p(x, 0, z); const float zb = q.toeL - q.toeW*1.12f; float ball = q.toeW + grow, heel = .034f + (q.toeW - .047f)*.7f + grow;
    Vec3 A(.0955f, 0, zb - .012f), H(.0945f, 0, -.036f);
    float w = taper(p, H, Vec3(.0965f, 0, .035f), heel, .0375f + (q.toeW - .047f)*.8f + grow); float b = length(p - A) - ball*.97f; float t = oval(p, Vec3(.0905f + q.point*.004f, 0, zb), ball*(1 - .20f*q.point), 1.f, q.toeL - zb + grow);
    if (q.toeBox > 0) { Vec3 d(x - .092f, 0, z - zb); float e = std::pow(std::pow(std::fabs(d.x)/ball, 3.f) + std::pow(std::fabs(d.z)/(q.toeL - zb + grow), 3.f), 1/3.f); t = lerpf(t, (e - 1)*ball*.8f, q.toeBox); }
    if (q.point > 0) t = smin(t, taper(p, A, Vec3(.0885f, 0, q.toeL - .012f + grow), ball*.80f, .013f + grow), .02f*q.point);
    return smin(smin(w, b, .075f), t, .020f);
}
inline float soleTop(const ShoeCut& q, float z) { return q.sole + q.heel*sst(.035f, -.005f, z) + q.rocker*sq(saturate((z - .10f)/.10f)); }
inline float shoeUpper(const ShoeCut& q, const Vec3& p) {
    const float zb = q.toeL - q.toeW*1.12f, y0 = q.sole; Vec3 v = p; v.y -= soleTop(q, p.z) - y0;
    float toe = oval(v, Vec3(.092f, y0 + q.toeH*.25f, zb + .006f), q.toeW*.95f*(1 - .12f*q.point), q.toeH, q.toeL - zb - .008f);
    float ball = oval(v, Vec3(.0945f, y0 + q.vamp*.3f, zb - .030f), q.toeW*.97f, q.vamp*.95f, .062f);
    float inst = taper(v, Vec3(.0935f, y0 + q.vamp*.55f, zb - .040f), Vec3(.0945f, y0 + .058f, .012f), q.vamp*.62f, .034f);
    float body = oval(v, Vec3(.0945f, y0 + .012f, .010f), .0395f, .052f, .075f);
    float heel = oval(v, Vec3(.0945f, y0 + .022f, -.030f), .0365f, .060f, .042f);
    float d = smin(smin(toe, ball, .022f), smin(inst, smin(body, heel, .03f), .03f), .030f);
    const float yt = q.top + .03f; const float r = q.shaftR + q.shaftLean*sst(.14f, q.top, p.y) + .004f*sst(.12f, .20f, p.y); Vec3 a(.0945f, p.y, -.012f - .010f*sst(.14f, .28f, p.y)); float sh = std::max(length(Vec3((p.x - a.x)*1.06f, 0, p.z - a.z)) - r, y0 + .035f - p.y); if (p.y > yt) sh = std::max(sh, p.y - yt - .01f);
    d = smin(d, sh, .034f); return smax(smax(d, y0 + (v.y - y0 > 0 ? -9.f : 0) - 9.f, .001f), lastPlan(q, p.x, p.z) - .002f - .3f*std::max(0.f, p.y - q.top + .03f)*0 - (p.y > .06f ? .02f : 0), .006f);
}
inline float shoeRim(const ShoeCut& q, const Vec3& p) { float side = std::fabs(p.x - .0945f)/.04f; float z = p.z + .012f; return p.y - (q.top - q.dip*std::exp(-sq(z/.026f))*sst(.3f, .9f, side) + .30f*std::max(0.f, z)*sst(.13f, .09f, q.top) + .10f*std::max(0.f, -z - .02f)*sst(.13f, .09f, q.top)); }

inline float lastX(const ShoeCut& q, float z) { return lerpf(.0945f, .0925f, saturate(z/q.toeL)); }
inline SP onShoe(const Cloth& c, float x, float z, float y = .30f) { Hit h = c.ray(Vec3(x, y, z), Vec3(0,-1,0)); if (!h.ok) { h.s = h.p = project(c.field, Vec3(x, .07f, z), 8); h.n = normalOf(c.field, h.p); } return toSP(h); }
// round the shoe at height y: w = 0 the toe, +90 the outside
inline SP roundShoe(const Cloth& c, float y, float w, float z0 = -.012f) { return onRay(c, Vec3(.0945f, y, z0), Vec3(std::sin(w), 0, std::cos(w))); }

inline void soleOf(Shoe& u) {
    const ShoeCut& q = u.q; Cloth s; const float up = q.foxing ? .010f : .004f;
    Field f = [&q, up](const Vec3& p) {
        const float top = soleTop(q, p.z) + up*(1 - .0f), low = q.rocker*1.1f*sq(saturate((p.z - .135f)/.065f)) + .35f*q.rocker*sq(saturate((-.045f - p.z)/.03f));
        float g = q.welt; if (q.flareHeel > 0) g += q.flareHeel*sst(.02f, -.04f, p.z)*sst(q.sole, 0, p.y); float d = lastPlan(q, p.x, p.z, g);
        if (q.heel > .012f) { float arch = sst(.045f, .038f, p.z)*sst(-.012f, -.004f, p.z); d = std::max(d, (arch > 0 ? (q.heel*.95f)*arch - p.y : -1.f)); float back = sst(.000f, -.02f, p.z); d += .004f*back*sst(q.sole + q.heel, 0, p.y)*(1 - q.flareHeel*100); }
        if (q.tread) { float w = std::atan2(p.x - .094f, p.z - .06f); float k = q.tread == 2 ? std::fabs(fr(w*7 + p.z*30) - .5f)*2 : std::fabs(fr((p.z + p.x*.0f)*(q.tread == 3 ? 58.f : 85.f)) - .5f)*2; float at = q.tread == 1 ? sst(.012f, .006f, p.y) : sst(.017f, .011f, p.y); d += (q.tread == 3 ? .0030f : .0022f)*sst(.35f, .15f, k)*at; if (q.tread == 3) d -= .0022f*sst(.3f, .7f, std::sin(p.z*46 + 1))*sst(.004f, .012f, p.y - .010f)*sst(top, top - .010f, p.y); }
        if (q.foxing) d -= .0008f*sst(.0020f, .0008f, std::fabs(p.y - top + .0075f));
        float y = smax(p.y - top, low - p.y, .001f); float e = smax(d, y, q.sole*q.soleRound); return e; };
    s.fromField(f, Vec3(.02f,-.012f,-.105f), Vec3(.175f,.085f,.25f), .0042f); s.ready(); s.split([](const Vec3& p) { return p.y - .0045f; }); s.setPanels([](const Vec3& p) { return p.y < .0045f ? 1 : 0; }); s.compact(); s.edges(); s.normals();
    Cloth::Finish e; e.flat = [](const Vec3& p, int pn) { return pn ? V2{ kZOther + p.x, p.z } : V2{ kZOther + std::atan2(p.x - .094f, p.z - .06f)*.08f, p.y }; }; e.slot = [](int) { return 5; }; e.stitch = [](int) { return 0; }; e.wrinkle = [](const Vec3&) { return 0.f; }; e.relax = 0; e.rim = false; e.hiddenSeam = [](const Vec3&) { return true; }; s.emit(u.out, e);
}
inline void sockOf(Out& out, float top, float low, int slot, float ease = .0022f, float ribH = 0) {
    SheetOpt o; o.th = .0014f; o.slot = slot; o.stitch = 5; o.W = .24f; o.H = top - low; o.both = true; o.loop = true; o.edgeV0 = false; o.wr = .25f; (void)ribH;
    sheet(out, 28, std::max(6, (int)((top - low)/.010f)), [&](float a, float v) { float w = a*2*kPi, y = lerpf(low, top, v); Vec3 c(.0948f, y, -.012f), d(std::sin(w), 0, std::cos(w)); float r = .09f; for (int k = 0; k < 60; ++k) { float g = legField(c + d*r) - ease; if (g < .0002f) break; r -= std::max(.0005f, g*.8f); if (r < .01f) break; } r = std::min(r, .056f); r += .0012f*noise(Vec3(w*2, y*60, 3)); return SP{ c + d*r, d, c + d*r }; }, o);
}
// Laces: bars across the throat and the crossing pairs under them, and a bow.
inline void laceUp(Shoe& u) {
    const ShoeCut& q = u.q; const Cloth& c = u.c; const int n = q.laces; if (n < 2) return; const bool boot = q.laceTop > .13f;
    auto at = [&](float t, float side, float lift) { SP s; if (!boot) { float z = lerpf(q.laceLow, .030f, t); s = onShoe(c, lastX(q, z) + side, z); } else { float zz = t < .42f ? lerpf(q.laceLow, .050f, t/.42f) : .05f; if (t < .42f) s = onShoe(c, lastX(q, zz) + side, zz); else { float y = lerpf(.098f, q.laceTop, (t - .42f)/.58f); Hit h = c.ray(Vec3(.0945f + side, y, .25f), Vec3(0,0,-1)); s = toSP(h); if (!h.ok) s = onShoe(c, .0945f + side, .045f); } } s.p = s.p + s.n*lift; return s; };
    const float hw = .0150f;
    // the tongue shows as a strip between the two rows
    { SheetOpt o; o.th = .0016f; o.slot = 1; o.stitch = 4; o.W = .020f; o.H = .10f; sheet(u.out, 4, 20, [&](float a, float v) { SP s = at(v*1.02f, (a - .5f)*.0165f, -.0006f); return s; }, o); }
    for (int i = 0; i < n; ++i) { const float t = (i + .35f)/n; for (int s = -1; s <= 1; s += 2) { SP e = at(t, s*hw, .0002f); if (q.hooks && i >= n/2) block(u.out, e, Vec3(1,0,0), .0026f, .0040f, .0024f, 4); else turned(u.out, e.p, e.s, e.n, {{.0010f,.0003f},{.0020f,.0011f},{.0032f,.0011f},{.0038f,.0001f}}, 10, 4); }
        std::vector<SP> p; for (int k = 0; k <= 4; ++k) { float x = lerpf(-1, 1, k/4.f); p.push_back(at(t, x*hw, .0028f + .0014f*(1 - x*x))); } cord(u.out, p, .0024f, 2, 6, .55f);
        if (i + 1 < n) for (int s = -1; s <= 1; s += 2) { std::vector<SP> r; for (int k = 0; k <= 4; ++k) { float x = k/4.f; r.push_back(at(t + x/n, s*lerpf(-hw, hw, x), .0016f + .0012f*std::sin(x*kPi))); } cord(u.out, r, .0022f, 2, 6, .5f); } }
    const float tb = (n - .55f)/n; SP k = at(tb, 0, .0050f); block(u.out, SP{ k.p - k.n*.003f, k.n, k.s }, Vec3(1,0,0), .0032f, .0055f, .0026f, 2, 0, .8f);
    for (int s = -1; s <= 1; s += 2) { std::vector<SP> loop; for (int i = 0; i <= 8; ++i) { float w = i/8.f*2*kPi; float x = s*(.017f*(1 - std::cos(w))), z = .008f*std::sin(w); SP e = at(saturate(tb - (z + .012f*std::fabs(x)/.034f)/.10f), clampf(x, -.034f, .034f), .0056f - .0018f*std::fabs(x)/.034f); e.s = k.s; loop.push_back(e); } cord(u.out, loop, .0021f, 2, 6, .6f);
        std::vector<SP> end; for (int i = 0; i <= 6; ++i) { float t = i/6.f; SP e = at(saturate(tb - t*.26f), s*(.004f + .026f*std::sin(t*1.7f)), .0050f - .001f*t); e.s = k.s; end.push_back(e); } cord(u.out, end, .0020f, 2, 6, .6f); SP e = end.back(); block(u.out, SP{ e.p - e.n*.001f, e.n, e.s }, normalizeSafe(end[6].p - end[5].p, Vec3(1,0,0)), .0016f, .0060f, .0016f, 4); }
}
inline void makeShoe(Shoe& u) {
    ShoeCut& q = u.q; useStand(0); u.out.boot = true; Cloth& c = u.c; const bool boot = q.top > .13f;
    c.fromField([&q](const Vec3& p) { return shoeUpper(q, p); }, Vec3(.02f, q.sole - .02f, -.115f), Vec3(.175f, q.top + .06f, .25f), boot && q.top > .24f ? .0060f : .0050f);
    c.cutAway([&](const Vec3& p) { return shoeRim(q, p); }); c.cutAway([&](const Vec3& p) { return soleTop(q, p.z) - .003f - p.y; });
    const float cap = q.toeL - .040f; auto capLine = [&q, cap](const Vec3& p) { float x = (p.x - .0925f)/.045f; return p.z - cap + (q.foxing ? .010f : .012f)*x*x*(q.panels == 3 && !q.foxing ? 0.f : 1.f); };
    auto heelLine = [](const Vec3& p) { return -(p.z + .030f) - .25f*(p.y - .05f); };
    auto swoop = [&q](const Vec3& p) { float x = std::fabs(p.x - .094f); return p.y - (q.sole + .020f + .030f*sst(.12f, .02f, p.z)) + (.036f - x)*.4f; };
    auto mocc = [&q](const Vec3& p) { Vec3 d(p.x - .0925f, 0, p.z - (q.toeL - .070f)); return std::sqrt(sq(d.x/.029f) + sq(d.z/.047f)) - 1.f; };
    auto wing = [](const Vec3& p) { return p.y - .125f + .055f*std::fabs(std::sin(std::atan2(p.x - .0945f, p.z + .012f))); };
    c.split([](const Vec3& p) { return p.x - .0945f; }, [&](const Vec3& p) { return p.z < -.02f; });
    if (q.panels == 1) { c.split(capLine, [&](const Vec3& p) { return p.z > .06f; }); c.split(swoop, [&](const Vec3& p) { return p.z < cap - .01f; }); c.split(heelLine, [&](const Vec3& p) { return p.y < .12f && p.z < 0; }); }
    if (q.panels == 2 || q.panels == 3) c.split(capLine, [&](const Vec3& p) { return p.z > .06f; }); if (q.panels == 2) c.split(heelLine, [](const Vec3& p) { return p.y < .12f && p.z < 0; });
    if (q.panels == 2 || q.panels == 3) c.split([](const Vec3& p) { return p.z - .072f + .30f*std::fabs(p.x - .0935f); }, [&](const Vec3& p) { return p.y < .13f && p.z > .02f; });
    if (q.panels == 4) c.split(wing, [](const Vec3& p) { return p.y > .05f; }); if (q.panels == 5) c.split(mocc, [](const Vec3& p) { return p.z > .05f && p.y > .036f; });
    if (q.closure == 2) c.split([](const Vec3& p) { return std::fabs(p.z + .012f) - .020f - .10f*(p.y - .07f)*sst(.05f,.15f,p.y); }, [](const Vec3& p) { return p.y > .072f; });
    c.setPanels([&](const Vec3& p) { const int s = p.x > .0945f ? 1 : 0; if (q.closure == 2 && p.y > .072f && std::fabs(p.z + .012f) < .020f + .10f*(p.y - .07f)*sst(.05f,.15f,p.y)) return 30 + s;
        if (q.panels == 1) { if (p.z > .06f && capLine(p) > 0) return 10; if (p.z < 0 && p.y < .12f && heelLine(p) > 0) return 12 + s; if (p.z < cap - .01f && swoop(p) > 0) return 20; return 0; }
        if (q.panels == 2 || q.panels == 3) { if (p.z > .06f && capLine(p) > 0) return 10; if (q.panels == 2 && p.z < 0 && p.y < .12f && heelLine(p) > 0) return 12 + s; if (p.y < .13f && p.z > .072f - .30f*std::fabs(p.x - .0935f)) return 21; return p.z < -.02f ? s : 2; }
        if (q.panels == 4) return p.y > .05f && wing(p) > 0 ? 22 + (p.z < -.02f ? s : 2) : 0; if (q.panels == 5) return p.z > .05f && p.y > .036f && mocc(p) < 0 ? 23 : 0; return p.z < -.02f ? s : 2; });
    c.ready();
    // creases where a shoe bends, and a little slack in a soft shaft
    for (size_t i = 0; i < c.s.size(); ++i) { const Vec3 p = c.s[i]; float k = .0011f*std::exp(-sq((p.z - q.toeL + .078f)/.016f))*std::sin((p.z + .12f*std::fabs(p.x - .094f))*900)*sst(.05f, .07f, p.y); if (boot) k += .0050f*(noise(Vec3(p.x*22, p.y*46, p.z*22)) - .45f)*sst(.09f, .14f, p.y)*sst(q.top, q.top - .05f, p.y); if (q.collar > 0 && !boot) k += q.collar*sst(-.022f, -.008f, shoeRim(q, p))*sst(.05f, .02f, p.z)*(1 - .7f*sst(-.006f, .0f, shoeRim(q, p))); c.x[i] = p + c.n[i]*k; } c.normals();
    Cloth::Finish f; f.flat = [](const Vec3& p, int) { return V2{ kZOther + (p.x - .094f) + (p.x > .094f ? 1 : -1)*std::max(0.f, .08f - p.y)*.8f, p.z - std::max(0.f, p.y - .08f) }; };
    f.slot = [&](int pn) { if (pn == 10) return q.foxing ? 5 : q.panels == 1 ? 1 : 0; if (pn == 12 || pn == 13) return q.panels == 1 ? 0 : 1; if (pn == 20) return 1; if (pn == 21) return q.panels == 3 ? 0 : q.panels == 2 ? 1 : 0; if (pn >= 22 && pn <= 25) return 1; if (pn >= 30) return 1; return 0; };
    f.stitch = [&](int) { return q.panels == 1 || q.panels == 2 ? 6 : 10; }; f.wrinkle = [&](const Vec3& p) { return clampf(1.2f*std::exp(-sq((p.z - q.toeL + .078f)/.022f)) + (boot ? .5f : .15f), 0, 1); }; f.thick = [&](const Vec3& p, int) { return p.y < q.sole + .03f ? .0005f : q.th + (boot ? 0 : q.collar*.5f); }; f.tuck = .014f; f.covered = [&](const Vec3& p) { return p.y < soleTop(q, p.z) + .004f; }; f.relax = 60; c.emit(u.out, f);
    soleOf(u); if (q.closure == 1) laceUp(u); if (q.sock > q.top - .01f) sockOf(u.out, q.sock, q.top - .045f, 3);
    if (q.pullTab) { SheetOpt o; o.th = .0020f; o.slot = 2; o.stitch = 6; o.W = .016f; o.H = .045f; o.both = true; sheet(u.out, 3, 10, [&](float a, float v) { float w = v*kPi; SP s = onRay(c, Vec3(.0945f + (a - .5f)*.016f, q.top - .020f, -.012f), Vec3(0,0,-1)); s.p.y = q.top - .022f + .034f*std::sin(w); s.p.z += -.003f + .010f*v; s.n = Vec3(0,.2f,-1); return s; }, o); }
    if (q.more) q.more(u);
    // the other foot
    const size_t n = u.out.v.size(), m = u.out.i.size(); const int ch = u.out.nextChart; for (size_t i = 0; i < n; ++i) { OV v = u.out.v[i]; v.s.x = -v.s.x; v.p.x = -v.p.x; v.n.x = -v.n.x; v.t.x = -v.t.x; v.chart += ch; if (v.base >= 0) v.base += (int)n; u.out.v.push_back(v); } for (size_t i = 0; i < m; i += 3) { uint32_t a = u.out.i[i], b = u.out.i[i+1], d = u.out.i[i+2]; for (uint32_t k : {a, d, b}) u.out.i.push_back(k + (uint32_t)n); } u.out.nextChart = ch*2;
}

// A strap over the foot from one side of the sole to the other, z0..z1, following the bare foot.
inline void footStrap(Out& out, float z, float w, float slope, int slot, float lift, float low, int stitch, float th = .0026f, float back = 0) {
    SheetOpt o; o.th = th; o.slot = slot; o.stitch = stitch; o.W = .16f; o.H = w; o.both = true; sheet(out, 26, 6, [&](float a, float v) { float t = (a - .5f)*2, ang = t*kPi*.5f*1.12f; const Vec3 c(.0945f, low + .010f, z + (v - .5f)*w + slope*t - back*std::fabs(t)); Vec3 d(std::sin(ang), std::cos(ang), 0); float r = .12f; for (int k = 0; k < 70; ++k) { float g = legField(c + d*r - Vec3(0, low - .002f, 0)) - lift; if (g < .0002f) break; r -= std::max(.0005f, g*.7f); if (r < .02f) break; } Vec3 p = c + d*r; p.y = std::max(p.y, low - .002f); return SP{ p, d, p }; }, o);
}

} // namespace wear
