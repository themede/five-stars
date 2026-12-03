// From tools/city_cars of the city sessions (wip/city-sessions, 1 December), our own code;
// moved into the forge unchanged except for namespace cc (and the house stopped at the tail, see house).
// body.h - the car body: a design sheet, the implicit it describes, and the way
// the skin is cut into the parts a car is made of.
//
// Author space: x right, y up from the ground, z forward, z = 0 half way between
// the axles. The loader moves it onto the chassis' centre of mass.
#pragma once
#include "geo.h"
namespace cc {

// ------------------------------------------------------------ part numbers ---
// Shared with the runtime (src/game/CarBodyModel.h). Panels, panes and lamps keep
// the order the damage model has them in.
enum PartId {
    P_SHELL = 0, P_PANEL = 1,        // 1..10: bumpers, bonnet, boot, doors, mirrors, rear doors
    P_PANE = 16,                     // 16..21: windscreen, rear, side L/R, rear side L/R
    P_LAMP = 24,                     // 24..27: what is inside a lamp
    P_LENS = 28,                     // 28..31: the lens over it
    P_WHEEL = 32, P_WHEELR = 33, P_HUB = 34, P_HUBR = 35, P_STEER = 36, P_CABIN = 37, P_DRIVER = 38, P_FIXGLASS = 39,
    P_COUNT = 40
};
enum { PA_FBUMP = 0, PA_RBUMP, PA_HOOD, PA_TRUNK, PA_DOORL, PA_DOORR, PA_MIRL, PA_MIRR, PA_RDOORL, PA_RDOORR, PA_COUNT };
inline bool partIsGlass(int p) { return (p >= P_PANE && p < P_PANE+6) || (p >= P_LENS && p < P_LENS+4) || p == P_FIXGLASS; }

struct Parts {
    Mesh m[P_COUNT];
    void add(int part, const Mesh& k) { m[part].add(k); }
    void addLR(int l, int r, const Mesh& right) { m[r].add(right); m[l].add(right.mirrored()); }   // `right` is the +x one
    void both(int part, const Mesh& right) { m[part].add(right); m[part].add(right.mirrored()); }
};

// ------------------------------------------------------------ design sheet ---
struct Cutter { int view = 0; Shape s; float at = 0, taper = 0, k = .010f; bool sym = false; };  // 0 front (x,y, z > at), 1 rear (x,y, z < at), 2 side (z,y, |x| > at), 3 top (x,z, y > at)
struct Design {
    std::string name;
    // dimensions
    float wb = 2.75f, FO = .92f, RO = 1.05f, W = 1.83f, H = 1.45f, clr = .15f, R = .32f, tw = .215f, twR = .215f, tF = 1.58f, tR = 1.57f;
    float zF() const { return wb*.5f+FO; } float zT() const { return -wb*.5f-RO; }
    // lower body
    Curve plan, beltY, topY, botY, sec, kSh = Curve(.09f);
    Curve noseZ, tailZ;                         // z of the end faces over height
    float bowF = .30f, powF = 2.4f, bowR = .22f, powR = 2.6f;
    float kCornerF = .30f, kHoodF = .14f, kCornerR = .26f, kDeckR = .07f;
    float topPow = 2.f;                         // how the bonnet runs out to the shoulder
    // greenhouse
    bool glassHouse = true;
    Curve roofY, ghW; float crown = .05f, tumble = .36f, barrel = .05f;
    V2 wsBase, wsTop, rwBase, rwTop;            // (z, y)
    float bowW = .16f, bowB = .14f, sagW = .02f, sagB = .02f;
    float kRoofS = .10f, kRoofF = .16f, kRoofR = .14f, kA = .09f, kC = .12f; Curve kBelt = Curve(.025f);
    // anything that is not covered by the above
    std::vector<std::function<float(float y, float z)>> sideAdd;     // metres added to the half width
    std::vector<std::function<float(float x, float z)>> topAdd;      // ... to the bonnet / deck height
    std::vector<std::function<float(float x, float z)>> roofAdd;
    std::vector<std::function<float(float x, float y)>> frontAdd, rearAdd;
    std::vector<Cutter> cuts;
    std::function<float(const Vec3&, float)> extra;                  // last word on the field
    // wheel arches
    float archF = .062f, archR = .062f, archFlat = 0, archY = .0f;
    // glass
    float iA = .060f, iRoof = .055f, iC = .10f, belt = .020f, kDLO = .05f, kDLOr = .07f;
    float wsSide = .035f, wsTopI = .035f, wsLow = .0f, rwSide = .050f, rwTopI = .045f, rwLow = .03f;
    float zB = .0f, bPillar = .035f;            // B pillar
    float zQ = -9.f;                            // quarter light split, if any
    bool  sideRear = true;                      // glass behind the B pillar
    std::function<float(const Vec3&)> dloExtra; // further trims of the side glass
    // doors
    float zD0 = .98f, zDr = -1.02f, sillTop = .085f; bool rearDoors = true; float doorLean = .04f; bool frameless = false; float zDoorBack = -9.f;
    // bonnet and boot
    Curve hoodHalf; float hoodFront = 2.05f, hoodBow = .28f, hoodBack = .86f; float hoodMinY = .6f; bool clamshell = false;
    int   bootKind = 0;                         // 0 boot lid, 1 tailgate with the rear window, 2 none, 3 drop gate, 4 barn doors
    Curve bootHalf; float bootFront = -1.80f, bootLow = .72f, gateTop = 0;
    // bumpers
    std::function<float(const Vec3&)> fBump, rBump;
    // trim
    bool cladding = false; float claddingH = .10f; bool roofTrim = true; bool rocker = true;
    // lamps
    struct LP2 { char v; float a, b, r; };      // 'f' front (x, y), 's' side (z, y)
    std::vector<LP2> head, tail; float headDepth = .10f, tailDepth = .06f;
    std::vector<std::vector<LP2>> dark;         // gloss black inlays in the same projection, front
    std::vector<std::vector<LP2>> darkR;
    std::function<float(const Vec3&)> paint2;   // second body colour
    std::function<int(const Vec3&)> matOf;      // skin material override, -1 = paint
    Vec3 fuel = Vec3(1, .80f, -1.45f);          // x = side sign, 0 = none
    std::function<void(struct Builder&)> more;  // everything else the design wants
    // cabin reference: driver's hip, steering wheel (author space)
    Vec3 hip = Vec3(-.36f, .50f, -.15f); float hipRear = -.95f; int rows = 2; int wheelStyle = 0, wheelStyleR = -1; float rimR = 0;  // 0 = from the tyre
    float dashZ = .52f, dashY = .93f;
    int interior = 0;                           // -1 none, 0 console, 2 upright (vans)
    float cabinBack = -1.35f, backTop = 0; bool shelf = true, sportSeats = false, bay = true;
    unsigned flags = 0; Vec3 plateF = Vec3(0,.42f,2.3f), plateR = Vec3(0,.8f,-2.4f), exhaust[2];
    bool offroad = false, bigBrakes = false; float discR = .155f;
    std::function<void(struct Builder&, struct Skin&)> more2;
};

struct Builder {
    Design d; Parts out; Field F; int detail = 0;
    std::vector<Vec3> wheelAt;                  // FL FR RL RR
    std::function<float(const Vec3&)> fSide, fTop, gSide, gTop, gFront, gRear, body, house;

    float half(float y, float z) const {
        float b = d.botY(z), t = d.beltY(z), v = (y-b)/std::max(.05f,t-b); float x = d.plan(z)*d.sec(v);
        for (auto& f : d.sideAdd) x += f(y,z);
        return x;
    }
    float archRadius(bool front) const { return d.R + (front ? d.archF : d.archR); }
    float archDist(float y, float z, bool front) const {     // to the arch edge, + outside
        float zc = front ? d.wb*.5f : -d.wb*.5f, yc = d.R + d.archY, Ra = archRadius(front); float dz = z-zc, dy = y-yc;
        if (d.archFlat > 0) { float p = 2.f + d.archFlat; float k = std::pow(std::pow(std::fabs(dz),p)+std::pow(std::fabs(dy),p),1/p); float c = std::sqrt(dz*dz+dy*dy); float q = dy > 0 ? k : std::fabs(dz); (void)c; return q-Ra; }
        return (dy > 0 ? std::sqrt(dz*dz+dy*dy) : std::fabs(dz)) - Ra;
    }
    void makeField() {
        Builder* B = this;
        fSide = [B](const Vec3& p) { return std::fabs(p.x)-B->half(p.y,p.z); };
        fTop = [B](const Vec3& p) {
            const Design& d = B->d; float hw = std::max(.2f,d.plan(p.z)*.90f), q = saturate(std::fabs(p.x)/hw); float c = d.topY(p.z), e = d.beltY(p.z); float y = e+(c-e)*(1-std::pow(q,d.topPow)); for (auto& f : d.topAdd) y += f(p.x,p.z); return p.y-y; };
        float la = len2(d.wsTop-d.wsBase), lb = len2(d.rwTop-d.rwBase); V2 da = (d.wsTop-d.wsBase)*(1/std::max(.01f,la)), db = (d.rwTop-d.rwBase)*(1/std::max(.01f,lb));
        gSide = [B](const Vec3& p) { const Design& d = B->d; float b = d.beltY(p.z), dy = p.y-b; float x = d.ghW(p.z)-d.tumble*dy-d.barrel*dy*std::fabs(dy); float c = 1/std::sqrt(1+sq(d.tumble+2*d.barrel*std::fabs(dy))); return (std::fabs(p.x)-x)*c; };
        gTop = [B](const Vec3& p) { const Design& d = B->d; float y = d.roofY(p.z)-d.crown*p.x*p.x/.36f; for (auto& f : d.roofAdd) y += f(p.x,p.z); return p.y-y; };
        gFront = [B,da,la](const Vec3& p) { const Design& d = B->d; float rz = p.z-d.wsBase.x, ry = p.y-d.wsBase.y; float t = (rz*da.x+ry*da.y)/la; float s = rz*da.y-ry*da.x; return s + d.bowW*p.x*p.x - d.sagW*4*t*(1-t)*(t > -.3f && t < 1.3f ? 1.f : 0.f); };
        gRear = [B,db,lb](const Vec3& p) { const Design& d = B->d; float rz = p.z-d.rwBase.x, ry = p.y-d.rwBase.y; float t = (rz*db.x+ry*db.y)/lb; float s = -(rz*db.y-ry*db.x); return s + d.bowB*p.x*p.x - d.sagB*4*t*(1-t)*(t > -.3f && t < 1.3f ? 1.f : 0.f); };
        body = [B](const Vec3& p) {
            const Design& d = B->d; float s = B->fSide(p), t = B->fTop(p); float b = smax(s,t,d.kSh(p.z)); float ax = std::fabs(p.x)/(d.W*.5f);
            float fz = d.noseZ(p.y)-d.bowF*std::pow(ax,d.powF); for (auto& f : d.frontAdd) fz += f(p.x,p.y); float fr_ = p.z-fz;
            float rz = d.tailZ(p.y)+d.bowR*std::pow(ax,d.powR); for (auto& f : d.rearAdd) rz += f(p.x,p.y); float re = rz-p.z;
            float w = sst(-.10f,.10f,s-t); b = smax(b,fr_*.96f,lerpf(d.kHoodF,d.kCornerF,w)); b = smax(b,re*.97f,lerpf(d.kDeckR,d.kCornerR,w));
            return smax(b,d.botY(p.z)-p.y,.05f); };
        house = [B](const Vec3& p) {
            const Design& d = B->d; float s = B->gSide(p), t = B->gTop(p), a = B->gFront(p), r = B->gRear(p); float w1 = sst(-.12f,.12f,s-t);
            float g = smax(s,t,d.kRoofS); g = smax(g,a,lerpf(d.kRoofF,d.kA,w1)); g = smax(g,r,lerpf(d.kRoofR,d.kC,w1)); g = smax(g,(d.botY(p.z)+.25f)-p.y,.05f);
            // the rear window's plane, carried on down, came out behind the tail and opened a hole under the boot: stop the house at the tail
            float ax = std::fabs(p.x)/(d.W*.5f); float rz = d.tailZ(p.y)+d.bowR*std::pow(ax,d.powR); for (auto& f : d.rearAdd) rz += f(p.x,p.y);
            return std::max(g, rz-p.z); };
        F = [B](const Vec3& p) {
            const Design& d = B->d; float f = B->body(p); if (d.glassHouse && f > -.4f) { float g = B->house(p); f = smin(f,g,d.kBelt(p.z)); }
            for (const Cutter& c : d.cuts) { float dz, a, b; switch (c.view) { case 0: dz = c.at-p.z; a = c.sym ? std::fabs(p.x) : p.x; b = p.y; break; case 1: dz = p.z-c.at; a = c.sym ? std::fabs(p.x) : p.x; b = p.y; break; case 2: dz = c.at-std::fabs(p.x); a = p.z; b = p.y; break; default: dz = c.at-p.y; a = c.sym ? std::fabs(p.x) : p.x; b = p.z; break; }
                if (dz > c.k+.005f || f > c.k+.02f) continue; float s = c.s(a,b) + c.taper*std::max(0.f,-dz)*0.f; s = std::max(s, dz); f = smax(f,-s,c.k); }
            if (d.extra) f = d.extra(p,f);
            return f; };
    }
    // ---- sampling helpers ----
    float marchX(float y, float z) const { float lo = 0, hi = 1.6f; for (int k = 0; k < 40; ++k) { float m = (lo+hi)*.5f; if (F(Vec3(m,y,z)) < 0) lo = m; else hi = m; } return lo; }
    float outX(float y, float z) const { float x = 1.4f; for (int k = 0; k < 60; ++k) { float v = F(Vec3(x,y,z)); if (v < 2e-5f) break; x -= std::max(v*.8f,1e-4f); if (x < 0) return 0; } return x; }
    float frontZ(float x, float y) const { float z = d.zF()+.25f; for (int k = 0; k < 90; ++k) { float v = F(Vec3(x,y,z)); if (v < 2e-5f) break; z -= std::max(v*.8f,1e-4f); if (z < 0) return 0; } return z; }
    float rearZ(float x, float y) const { float z = d.zT()-.25f; for (int k = 0; k < 90; ++k) { float v = F(Vec3(x,y,z)); if (v < 2e-5f) break; z += std::max(v*.8f,1e-4f); if (z > 0) return 0; } return z; }
    float topYat(float x, float z) const { float y = d.H+.4f; for (int k = 0; k < 120; ++k) { float v = F(Vec3(x,y,z)); if (v < 2e-5f) break; y -= std::max(v*.8f,1e-4f); if (y < 0) return 0; } return y; }
    Vec3 nAt(const Vec3& p) const { return normalOf(F,p); }

    // the two corner projections lamps are drawn in: +u runs from the nose round to the flank
    float uFront(const Vec3& p) const { return (std::fabs(p.x) - (p.z-d.zF()))*.70711f; }
    float uRear(const Vec3& p) const { return (std::fabs(p.x) + (p.z-d.zT()))*.70711f; }
    Shape lampShape(const std::vector<Design::LP2>& k, bool front) const {
        std::vector<P3> o; for (auto& q : k) { Vec3 p; if (q.v == 'f') p = front ? Vec3(q.a,q.b,frontZ(q.a,q.b)) : Vec3(q.a,q.b,rearZ(q.a,q.b)); else { p = Vec3(outX(q.b,q.a),q.b,q.a); } o.push_back(P3(front ? uFront(p) : uRear(p),q.b,q.r)); }
        return Shape(o);
    }
};
} // namespace cc
