// From tools/city_cars of the city sessions (wip/city-sessions, 1 December), our own code;
// moved into the forge unchanged except for namespace cc.
// wheels.h - tyre, rim, disc, caliper. Axle along X, the street side at +X.
#pragma once
#include "skin.h"
namespace cc {

// ---------------------------------------------------------- atlas rectangles ---
// In 1/2048 of the atlas. atlas.h paints them, everything else maps onto them.
struct AR { float x0, y0, x1, y1; float u0() const { return x0/2048.f; } float v0() const { return y0/2048.f; } float u1() const { return x1/2048.f; } float v1() const { return y1/2048.f; } };
static const AR A_TREAD  = { 8, 8, 1016, 248 };          // a quarter of the circumference, across the tread
static const AR A_SIDE   = { 8, 264, 1016, 440 };        // half the circumference, bead (top) to shoulder
static const AR A_TREADO = { 8, 456, 1016, 696 };        // blocky off-road tread
static const AR A_PLATES = { 0, 704, 512, 960 };         // 4 x 4 plates of 128 x 64
static const AR A_GRILLE = { 528, 712, 776, 952 };       // honeycomb
static const AR A_SLATS  = { 792, 712, 1016, 952 };
static const AR A_SEAT   = { 1032, 8, 1528, 504 };       // centre panel of a seat
static const AR A_SEATB  = { 1544, 8, 2040, 504 };       // bolster
static const AR A_DASH   = { 1032, 520, 1528, 760 };     // instruments + screen
static const AR A_DOOR   = { 1544, 520, 2040, 760 };     // door card
static const AR A_CARPET = { 1032, 776, 1272, 1016 };
static const AR A_SWITCH = { 1288, 776, 1528, 1016 };    // buttons, vents
static const AR A_EMBLEM = { 1544, 776, 1784, 1016 };
static const AR A_PERSON = { 1800, 776, 2040, 1016 };    // skin, hair, cloth, shirt: 2 x 2
static const AR A_POLICE = { 8, 1032, 1016, 1272 };      // side lettering
static const AR A_TAXI   = { 8, 1288, 1016, 1528 };
static const AR A_LIVERY = { 8, 1544, 1016, 2040 };      // van and truck sides: 2 x 2
static const AR A_STRIPE = { 1032, 1032, 1272, 1272 };
static const AR A_SIGN   = { 1288, 1032, 1784, 1152 };   // roof sign
static const AR A_NAMES  = { 1288, 1168, 2040, 1400 };   // model names, one line each
static const AR A_BED    = { 1032, 1416, 1528, 1912 };   // pickup bed liner
static const AR A_WOOD   = { 1544, 1416, 2040, 1912 };   // load floor, box truck

inline void toRect(Mesh& m, const AR& r) { for (MV& q : m.v) { q.u = lerpf(r.u0(),r.u1(),saturate(q.u)); q.v = lerpf(r.v0(),r.v1(),saturate(q.v)); } }

struct WheelSpec { float R, tw, rr; int style; bool off = false; bool front = true; };

// a spoke: radial sweep in the plane at angle a, face at x(r)
inline void spoke(Mesh& out, float a, float r0, float r1, float w0, float w1, float t0, float t1, const std::function<float(float)>& face, float skew = 0, int n = 9, float pw = .55f) {
    std::vector<Vec3> p; n = std::max(3,LOD == 0 ? n : n/2); for (int k = 0; k <= n; ++k) { float t = (float)k/n, r = lerpf(r0,r1,t), an = a+skew*t; float th = lerpf(t0,t1,t); p.push_back(Vec3(face(t)-th*.5f,std::cos(an)*r,std::sin(an)*r)); }
    Mesh s = sweep(p,1,1,M_ALLOY,false,Vec3(1,0,0),10,pw,false); // unit section, scaled below
    int sides = LOD == 0 ? 10 : LOD == 1 ? 6 : 4; for (size_t i = 0; i < s.v.size(); ++i) { int row = (int)i/(sides+1); if (row > n) row = n; float t = (float)row/n; Vec3 c = p[row]; Vec3 d = s.v[i].p-c; Vec3 rad = normalize(Vec3(0,c.y,c.z)); Vec3 tan = cross(Vec3(1,0,0),rad); float w = lerpf(w0,w1,t)*.5f, th = lerpf(t0,t1,t)*.5f; float ax = d.x, at = dot(d,tan), ar = dot(d,rad); s.v[i].p = c+Vec3(1,0,0)*(ax*th)+tan*(at*w)+rad*(ar*th*.3f); Vec3 nn = s.v[i].n; s.v[i].n = normalizeSafe(Vec3(1,0,0)*(nn.x/th)+tan*(dot(nn,tan)/w)+rad*dot(nn,rad),Vec3(1,0,0)); }
    s.orient(); out.add(s);
}

inline Mesh tyre(const WheelSpec& w) {
    Mesh m; float R = w.R, h = w.tw*.5f, rr = w.rr, sh = R-rr; int segs = 72;
    std::vector<LP> side = { {h*.86f,rr-.004f},{h*.93f,rr+sh*.06f},{h*1.02f,rr+sh*.28f},{h*1.05f,rr+sh*.50f},{h*1.02f,rr+sh*.72f},{h*.95f,rr+sh*.90f},{h*.90f,R-sh*.035f-.002f} };
    for (int s = 0; s < 2; ++s) { std::vector<LP> p = side; if (s) { for (LP& q : p) q.x = -q.x; std::reverse(p.begin(),p.end()); } else {}
        for (int half = 0; half < 2; ++half) { Mesh k = lathe(p,segs/2,M_TYRE,half*kPi,(half+1)*kPi); if (s) for (MV& q : k.v) q.v = 1-q.v; toRect(k,A_SIDE); for (MV& q : k.v) { Vec3 rad = normalizeSafe(Vec3(0,q.p.y,q.p.z),Vec3(0,1,0)); Vec3 bt = cross(q.n,q.t); q.tw = dot(bt,rad) < 0 ? -1.f : 1.f; } m.add(k); } }
    std::vector<LP> tr = { {-h*.90f,R-sh*.035f-.002f},{-h*.80f,R-.0035f},{-h*.4f,R-.0008f},{0,R},{h*.4f,R-.0008f},{h*.80f,R-.0035f},{h*.90f,R-sh*.035f-.002f} };
    for (int q4 = 0; q4 < 4; ++q4) { Mesh k = lathe(tr,segs/4,M_TYRE,q4*kPi*.5f,(q4+1)*kPi*.5f); toRect(k,w.off ? A_TREADO : A_TREAD); for (MV& q : k.v) { Vec3 bt = cross(q.n,q.t); q.tw = bt.x < 0 ? -1.f : 1.f; } m.add(k); }
    return m;
}
inline Mesh lugs(int n, float r, float x, float s = .0105f) { Mesh m; if (LOD == 2) return m; for (int k = 0; k < n; ++k) { float a = 2*kPi*(k+.5f)/n; Mesh b = lathe({ {0,.0005f},{0,s*.55f,true},{-.004f,s,true},{-.018f,s} },6,M_STEEL); b.move(Vec3(x,std::cos(a)*r,std::sin(a)*r)); m.add(b); } return m; }

inline Mesh rim(const WheelSpec& w) {
    Mesh m; float h = w.tw*.5f, rr = w.rr; uint8_t lip = (w.style == 8) ? M_CHROME : M_ALLOY;
    bool steel = w.style == 4 || w.style == 9;
    // barrel and lips; the inside is seen through the spokes
    std::vector<LP> bar = { {h*.90f,rr+.007f},{h*.955f,rr+.004f},{h*.96f,rr-.004f,true},{h*.88f,rr-.012f},{h*.70f,rr-.016f},{h*.52f,rr-.034f},{h*.30f,rr-.044f},{-h*.5f,rr-.040f},{-h*.80f,rr-.020f},{-h*.92f,rr+.004f} };
    { std::vector<LP> b2 = bar; std::reverse(b2.begin(),b2.end()); Mesh k = lathe(b2,64,steel ? M_PLASTIC : lip); m.add(k); }
    if (LOD == 2) { Mesh f = lathe({ {h*.45f,.002f},{h*.50f,rr*.35f},{h*.60f,rr*.8f},{h*.80f,rr-.016f} },16,M_ALLOY); Mesh q = f; q.orient(); m.add(q); return m; }
    float rh = .062f; float xh = h*.62f; float rs = rr-.020f;
    auto dish = [&](float c, float e, float p) { return std::function<float(float)>([=](float t) { return lerpf(c,e,std::pow(t,p)); }); };
    auto hub = [&](float rad, float x, bool cap = true) { Mesh k = lathe({ {x+.004f,.0005f},{x+.004f,.022f},{x+.001f,.027f,true},{x-.004f,.028f,true},{x-.006f,rad*.75f},{x-.016f,rad},{x-.05f,rad} },40,M_ALLOY); m.add(k); if (cap) { Mesh c = lathe({ {x+.0062f,.0005f},{x+.0058f,.018f},{x+.0035f,.0235f,true},{x,.0238f} },24,M_GLOSS); m.add(c); Mesh e = lathe({ {x+.0068f,.0005f},{x+.0066f,.010f,true},{x+.0055f,.0105f} },16,M_CHROME); m.add(e); } };
    switch (w.style) {
    case 0: // five twin spokes
        for (int k = 0; k < 5; ++k) for (int s = -1; s <= 1; s += 2) { float a = 2*kPi*k/5; spoke(m,a+s*.15f,.045f,rs,.034f,.026f,.030f,.022f,dish(xh,h*.86f,1.6f),s*.085f); }
        hub(.074f,xh+.004f); m.add(lugs(5,.052f,xh+.0005f)); break;
    case 1: // ten fine spokes
        for (int k = 0; k < 10; ++k) spoke(m,2*kPi*k/10,.045f,rs,.034f,.020f,.032f,.020f,dish(xh-.004f,h*.88f,1.4f),0); hub(.075f,xh); m.add(lugs(5,.052f,xh-.003f)); break;
    case 2: // five wide, deeply concave
        for (int k = 0; k < 5; ++k) { float a = 2*kPi*k/5; spoke(m,a,.04f,rs,.070f,.058f,.040f,.026f,dish(h*.20f,h*.90f,1.25f),0,12); for (int s = -1; s <= 1; s += 2) spoke(m,a+s*.05f,.10f,rs,.012f,.020f,.045f,.030f,dish(h*.24f,h*.915f,1.25f),s*.13f,10); } hub(.080f,h*.24f); m.add(lugs(5,.052f,h*.215f)); break;
    case 3: // seven Y spokes
        for (int k = 0; k < 7; ++k) { float a = 2*kPi*k/7; spoke(m,a,.04f,rr*.56f,.040f,.032f,.034f,.028f,dish(xh-.01f,xh+.008f,1),0,5); for (int s = -1; s <= 1; s += 2) spoke(m,a,rr*.50f,rs,.026f,.018f,.028f,.020f,dish(xh+.004f,h*.88f,1.3f),s*.21f,7); } hub(.076f,xh-.004f); m.add(lugs(5,.052f,xh-.007f)); break;
    case 5: // turbine
        for (int k = 0; k < 16; ++k) spoke(m,2*kPi*k/16,.05f,rs,.022f,.030f,.030f,.020f,dish(xh,h*.86f,1.2f),.30f,8,.7f); hub(.085f,xh+.004f); m.add(lugs(5,.052f,xh+.0005f)); break;
    case 6: { // aero disc with slots
        Mesh f = lathe({ {h*.70f,.030f},{h*.80f,rr*.40f},{h*.88f,rr*.75f},{h*.91f,rs+.004f},{h*.84f,rs+.004f} },64,M_ALLOY); m.add(f); for (int k = 0; k < 5; ++k) { float a = 2*kPi*k/5; std::vector<Vec3> p; for (int j = 0; j <= 8; ++j) { float t = j/8.f, an = a+.34f*t, r = lerpf(rr*.34f,rr*.88f,t); p.push_back(Vec3(h*lerpf(.775f,.885f,t)+.002f,std::cos(an)*r,std::sin(an)*r)); } m.add(sweep(p,.016f,.004f,M_GLOSS,false,Vec3(1,0,0),8,.8f,true,[](float t) { return .35f+.65f*std::sin(kPi*std::min(1.f,t*1.1f)); })); } hub(.05f,h*.72f); } break;
    case 7: // six chunky, off-road
        for (int k = 0; k < 6; ++k) { float a = 2*kPi*k/6; spoke(m,a,.05f,rs,.075f,.066f,.040f,.030f,dish(h*.50f,h*.80f,1.1f),0,7,.35f); Mesh b = rbox(Vec3(.004f,.030f,.016f),.003f,M_PLASTIC); b.move(Vec3(h*.70f+.004f,rr*.62f,0)); b.rot(Quat::rotX(a)); m.add(b); } hub(.090f,h*.55f); m.add(lugs(6,.060f,h*.535f,.012f));
        { Mesh k = lathe({ {h*.88f,rr-.030f},{h*.93f,rr-.026f},{h*.95f,rr-.008f},{h*.90f,rr-.004f} },56,M_GLOSS); m.add(k); } break;
    case 8: // five broad spokes, bright lip
        for (int k = 0; k < 5; ++k) { float a = 2*kPi*k/5; spoke(m,a,.05f,rs-.01f,.090f,.064f,.036f,.026f,dish(h*.40f,h*.62f,1.0f),0,8,.30f); } { Mesh k = lathe({ {h*.40f,.05f},{h*.42f,.085f},{h*.36f,.10f} },32,M_GLOSS); m.add(k); } hub(.080f,h*.44f); m.add(lugs(5,.058f,h*.425f)); break;
    case 4: case 9: default: { // pressed steel: a dished disc with windows, black, with a cap or a cover
        Mesh f = lathe({ {h*.42f,.032f},{h*.42f,.085f},{h*.52f,.105f},{h*.60f,rr*.62f},{h*.52f,rr*.80f},{h*.40f,rr-.030f} },56,w.style == 9 ? M_ALLOY : M_PLASTIC); m.add(f);
        int n = w.style == 9 ? 8 : 12; for (int k = 0; k < n; ++k) { float a = 2*kPi*k/n; Mesh o = lathe({ {.002f,.0005f},{.002f,.015f},{-.004f,.017f} },12,M_BLACKHOLE); o.scale(Vec3(1,1.15f,.85f)); o.move(Vec3(h*.585f,rr*.68f,0)); o.rot(Quat::rotX(a)); m.add(o); }
        if (w.style == 4) { // wheel trim: a plastic cover with ten flat spokes
            for (int k = 0; k < 9; ++k) spoke(m,2*kPi*k/9,.04f,rs+.006f,.046f,.036f,.010f,.010f,dish(h*.78f,h*.90f,1.3f),0,7,.4f); Mesh c = lathe({ {h*.80f,.0005f},{h*.80f,.040f},{h*.77f,.070f},{h*.72f,.078f} },40,M_ALLOY); m.add(c); Mesh e = lathe({ {h*.815f,.0005f},{h*.81f,.020f},{h*.80f,.022f} },20,M_CHROME); m.add(e); Mesh r2 = lathe({ {h*.86f,rr-.030f},{h*.93f,rr-.018f},{h*.95f,rr+.000f},{h*.90f,rr+.006f} },56,M_ALLOY); m.add(r2); }
        else { hub(.052f,h*.46f,false); Mesh c = lathe({ {h*.60f,.0005f},{h*.60f,.030f},{h*.56f,.040f,true},{h*.42f,.042f} },24,M_STEEL); m.add(c); m.add(lugs(w.style == 9 ? 6 : 5,.066f,h*.44f,.012f)); } } break;
    }
    return m;
}
inline Mesh disc(const WheelSpec& w, float rd) {
    Mesh m; if (LOD == 2) return m; float x = -w.tw*.06f; Mesh d = lathe({ {x+.012f,rd*.58f},{x+.012f,rd,true},{x+.004f,rd,true},{x+.004f,rd-.012f,true},{x-.004f,rd-.012f,true},{x-.004f,rd,true},{x-.012f,rd,true},{x-.012f,rd*.58f} },48,M_DISC); m.add(d);
    Mesh hat = lathe({ {x+.050f,.030f},{x+.050f,rd*.50f,true},{x+.012f,rd*.56f,true},{x+.012f,rd*.60f} },36,M_STEEL); m.add(hat); return m;
}
inline Mesh caliper(const WheelSpec& w, float rd, bool front, bool big) {
    Mesh m; if (LOD == 2) return m; float x = -w.tw*.06f; float a0 = front ? -.62f : 2.5f, sw = big ? .62f : .46f; // the caliper sits behind the axle in front, ahead of it at the rear
    std::vector<Vec3> p; int n = 9; for (int k = 0; k <= n; ++k) { float a = kPi*.5f*(front ? -1.f : 1.f)+lerpf(-sw,sw,(float)k/n); p.push_back(Vec3(x,std::cos(a)*rd*.86f,std::sin(a)*rd*.86f)); } (void)a0;
    m.add(sweep(p,rd*.20f,.036f,M_CALIPER,false,Vec3(1,0,0),12,.35f,true,nullptr));
    for (int s = -1; s <= 1; s += 2) for (int k = 0; k < (big ? 2 : 1); ++k) { float a = kPi*.5f*(front ? -1.f : 1.f)+(big ? (k ? .25f : -.25f) : 0); Mesh q = lathe({ {.014f,.0005f},{.014f,.020f,true},{0,.024f} },16,M_CALIPER); if (s < 0) q.rot(Quat::rotY(kPi)); q.move(Vec3(x+s*.036f,std::cos(a)*rd*.80f,std::sin(a)*rd*.80f)); m.add(q); }
    // upright and the end of the arm
    Mesh k = rbox(Vec3(.028f,.075f,.030f),.012f,M_UNDER); k.move(Vec3(-w.tw*.42f,0,0)); m.add(k); Mesh a = rbox(Vec3(.16f,.016f,.026f),.010f,M_UNDER); a.move(Vec3(-w.tw*.42f-.15f,-.06f,0)); m.add(a);
    Mesh sp = lathe({ {0,.022f},{.34f,.022f} },14,M_STEEL); sp.rot(Quat::axisAngle(Vec3(0,0,1),kPi*.5f+.12f)); sp.move(Vec3(-w.tw*.42f-.05f,.02f,0)); m.add(sp);
    if (LOD == 0) { std::vector<Vec3> c; for (int q = 0; q <= 96; ++q) { float t = q/96.f, an = t*2*kPi*6; c.push_back(Vec3(-w.tw*.42f-.05f-.03f*t+std::cos(an)*.058f,.07f+t*.26f,std::sin(an)*.058f)); } m.add(sweep(c,.0065f,.0065f,M_UNDER,false,Vec3(0,1,0),6)); }
    return m;
}
inline void addWheels(Builder& b) {
    Design& d = b.d; for (int rear = 0; rear < 2; ++rear) {
        WheelSpec w; w.R = d.R; w.tw = rear ? d.twR : d.tw; w.rr = d.rimR > 0 ? d.rimR : d.R-.115f; w.style = rear && d.wheelStyleR >= 0 ? d.wheelStyleR : d.wheelStyle; w.off = d.offroad; w.front = !rear; float rd = std::min(w.rr-.048f,d.discR);
        if (rear) rd *= .94f; Mesh k = tyre(w); k.add(rim(w)); k.add(disc(w,rd)); b.out.add(rear ? P_WHEELR : P_WHEEL,k); b.out.add(rear ? P_HUBR : P_HUB,caliper(w,rd,!rear,d.bigBrakes));
    }
}
} // namespace cc
