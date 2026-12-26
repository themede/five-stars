// upper.h - everything worn on the trunk: one cut, many garments.
//
// Slots of the material: 0 main, 1 second cloth, 2 rib or trim, 3 lining,
// 4 hardware, 5 extra (teeth of a zip, a patch, piping).
#pragma once
#include "wfile.h"

namespace wear {

// A tube round a vertical line, r(height, angle), read from the body and then
// changed the way cloth changes it: hollows are bridged, below the widest place
// it hangs instead of following the body in.
struct Polar {
    int NY = 0, NT = 72; float y0 = 0, y1 = 1, cx = 0, cz = 0; std::vector<float> r;
    float& R(int j, int i) { return r[(size_t)j*NT + (i%NT+NT)%NT]; }
    float at(float y, float th) const { float a = th/(2*kPi); a = (a - std::floor(a))*NT; int i = (int)a % NT; float u = a - std::floor(a), t = clampf((y - y0)/(y1 - y0)*(NY-1), 0, NY-1.001f); int j = (int)t; float v = t - j; auto g = [&](int J, int I) { return r[(size_t)J*NT + I%NT]; }; return lerpf(lerpf(g(j,i), g(j,i+1), u), lerpf(g(j+1,i), g(j+1,i+1), u), v); }
    // angle 0 is the front, +90 the left hand side of the picture (x > 0)
    static float ang(float x, float z) { return std::atan2(x, z); }
    void read(const Field& f, float lo, float hi, float x, float z, float rMax) { y0 = lo; y1 = hi; cx = x; cz = z; NY = (int)((hi-lo)/.012f) + 2; r.assign((size_t)NY*NT, .01f);
        forge::parallelFor(NY, [&](int j) { float y = lerpf(y0, y1, (float)j/(NY-1)); for (int i = 0; i < NT; ++i) { float a = 2*kPi*i/NT, s = std::sin(a), c = std::cos(a), q = rMax; for (int k = 0; k < 60; ++k) { float d = f(Vec3(cx + s*q, y, cz + c*q)); if (d < .0004f) break; q -= std::max(.0008f, d*.7f); if (q < .01f) { q = .01f; break; } } r[(size_t)j*NT+i] = q; } }); }
    void span(float k) {                                    // towards the convex hull of each section
        for (int j = 0; j < NY; ++j) { std::vector<float> h(NT); for (int i = 0; i < NT; ++i) { float a = 2*kPi*i/NT, best = R(j,i); for (int p = 1; p < NT/2; ++p) for (int q = 1; p+q < NT/2; ++q) { float ra = R(j,i-p), rb = R(j,i+q), A = 2*kPi*p/NT, B = 2*kPi*q/NT; float x = ra*rb*std::sin(A+B)/std::max(1e-6f, ra*std::sin(A) + rb*std::sin(B)); best = std::max(best, x); } h[i] = best; (void)a; } for (int i = 0; i < NT; ++i) R(j,i) = lerpf(R(j,i), h[i], k); } }
    void ease(const std::function<float(float,float)>& e) { for (int j = 0; j < NY; ++j) for (int i = 0; i < NT; ++i) R(j,i) += e(lerpf(y0, y1, (float)j/(NY-1)), 2*kPi*i/NT); }
    // how fast cloth may come in below a wide place: slope in metres per metre
    void hang(const std::function<float(float,float)>& slope) { const float dy = (y1-y0)/(NY-1); for (int j = NY-2; j >= 0; --j) for (int i = 0; i < NT; ++i) R(j,i) = std::max(R(j,i), R(j+1,i) - dy*slope(lerpf(y0, y1, (float)j/(NY-1)), 2*kPi*i/NT)); }
    void blur(int n) { for (int k = 0; k < n; ++k) { std::vector<float> q = r; auto g = [&](int j, int i) { j = std::max(0, std::min(NY-1, j)); return q[(size_t)j*NT + (i+NT)%NT]; }; for (int j = 0; j < NY; ++j) for (int i = 0; i < NT; ++i) R(j,i) = g(j,i)*.4f + (g(j-1,i) + g(j+1,i) + g(j,i-1) + g(j,i+1))*.15f; } }
    float field(const Vec3& p) const { float x = p.x - cx, z = p.z - cz; return (std::sqrt(x*x + z*z) - at(p.y, ang(x, z)))*.92f; }
};

enum Neck { CREW, VNECK, SCOOP, BOAT };
enum Collar { C_NONE, C_RIB, C_SHIRT, C_POLO, C_STAND, C_HOOD, C_LAPEL, C_ROLL, C_SHAWL, C_COWL };
enum Front { F_CLOSED, F_BUTTONS, F_ZIP, F_OPEN, F_HENLEY, F_HALFZIP, F_DOUBLE };

struct UpperCut {
    float hem = .880f, tail = 0;                            // height of the hem; how much the sides rise (a shirt)
    float chest = .022f, waist = .026f, seat = .022f, spanK = .85f, drop = .10f;      // ease; how much hollows are bridged; how fast it comes in below the chest
    float flare = 0;                                        // a coat's skirt, metres at the hem
    float cuff = 1.255f, arm = .020f, wrist = .020f;        // where the sleeve ends on the hanging arm (0: no sleeve), ease at the top and at the end
    float shoulder = 0; bool raglan = false;                // seam moved out along the arm (dropped shoulder)
    int neck = CREW; float nw = .074f, nf = 1.462f, nb = 1.514f, ns = 1.521f;
    int collar = C_RIB; float collarH = .020f, fall = .042f, point = .030f, spread = .30f;
    int front = F_CLOSED; float gap = .035f, gapHem = .10f; int buttons = 7; float buttonR = .0056f; float frontTop = 0;
    float ribHem = 0, ribCuff = 0, tight = .010f;           // height of the rib at hem and cuffs, its ease
    float th = .0016f; Drape d; int hemStitch = 3, seamStitch = 1;
    bool yoke = false, colourBlock = false; int chestPocket = 0, handPocket = 0; int flapChest = 0; bool cuffBand = false; bool epaulettes = false; int belt = 0; bool vents = false; float quilt = 0; int quiltKind = 0; bool stripeSleeve = false; bool elbow = false; bool cords = false; float armhole = 0; bool lining = false; float stripeAt = 0; int sleeveSlot = 0, yokeSlot = 0; bool tabs = false; bool princess = false; float grid = .0082f; bool stormFlap = false; float turnUp = 0;
    std::function<void(struct Upper&)> more;
};

struct Upper { UpperCut q; Cloth c; Out out; Polar pol; };
static std::function<float(const Vec3&)> gArmSplit;           // where the sleeve tube takes over from the body tube, > 0 on the sleeve

static TriMesh gStandBody; static float gStandBodyLeg = -9;
inline const TriMesh* standBody() { if (gStandBodyLeg != LEGUP) { gStandBody = TriMesh(); surfaceNets([](const Vec3& p) { return bodyField(p); }, Vec3(-.72f,-.02f,-.2f), Vec3(.72f,1.56f,.24f), .016f, gStandBody); gStandBodyLeg = LEGUP; } return &gStandBody; }

// The arm's own line in the hanging pose, and its radius there.
inline Vec3 armAxis(float y) { return y > 1.17f ? lerp(Vec3(.181f,1.172f,-.001f), Vec3(.174f,1.435f,.001f), (y - 1.172f)/.263f) : lerp(Vec3(.187f,.925f,.003f), Vec3(.181f,1.172f,-.001f), (y - .925f)/.247f); }
inline float armR(float y) { float r = FEMALE ? .89f : 1; return r*(y > 1.17f ? lerpf(.040f, .056f, sst(1.17f, 1.40f, y)) : lerpf(.026f, .041f, sst(.94f, 1.12f, y))); }

inline float neckY(const UpperCut& q, float x, float z) {
    float a = std::fabs(x)/q.nw; if (a >= 1) return q.ns; const float front = q.neck == VNECK ? lerpf(q.nf, q.ns, std::pow(a, .92f)) : q.neck == SCOOP ? q.ns - (q.ns - q.nf)*std::pow(1 - std::pow(a, 2.6f), .55f) : q.ns - (q.ns - q.nf)*std::sqrt(std::max(0.f, 1 - a*a)), back = q.ns - (q.ns - q.nb)*std::sqrt(std::max(0.f, 1 - a*a));
    return lerpf(back, front, sst(-.030f, .004f, z));
}

inline void shell(Upper& u) {
    UpperCut& q = u.q; Cloth& c = u.c; useStand(0); const float hemLow = q.hem - .06f;
    u.pol.read([](const Vec3& p) { return p.y < 1.05f ? hipField(p, .70f) : torsoField(Vec3(std::fabs(p.x), p.y, p.z)); }, std::min(.60f, hemLow - .02f), 1.46f, 0, -.004f, .30f);
    if (hemLow < .80f) for (int j = 0; j < u.pol.NY; ++j) { float y = lerpf(u.pol.y0, u.pol.y1, (float)j/(u.pol.NY-1)); if (y < .86f) for (int i = 0; i < u.pol.NT; ++i) u.pol.R(j,i) = std::max(u.pol.R(j,i), 0.f); }
    u.pol.span(q.spanK);
    u.pol.ease([&](float y, float th) { float e = lerpf(q.waist, q.chest, sst(1.08f, 1.28f, y)); e = lerpf(q.seat, e, sst(.93f, 1.05f, y)); (void)th; return e; });
    u.pol.hang([&](float y, float) { return q.drop + (y > 1.15f ? .0f : .06f); });
    if (q.flare > 0) u.pol.ease([&](float y, float th) { return q.flare*sst(1.06f, q.hem, y)*(.75f + .25f*std::cos(2*th)); });
    Polar skin; if (q.ribHem > 0 && STAND.on) { skin = u.pol; skin.read([](const Vec3& p) { return p.y < 1.05f ? hipField(p, .70f) : torsoField(Vec3(std::fabs(p.x), p.y, p.z)); }, u.pol.y0, u.pol.y1, 0, -.004f, .30f); skin.span(.95f); }     // a rib is stretched across the seat like the rest
    if (q.ribHem > 0) for (int j = 0; j < u.pol.NY; ++j) { float y = lerpf(u.pol.y0, u.pol.y1, (float)j/(u.pol.NY-1)), k = sst(q.hem + q.ribHem + .035f, q.hem + q.ribHem*.8f, y); for (int i = 0; i < u.pol.NT; ++i) { float a = 2*kPi*i/u.pol.NT; float b = u.pol.R(j,i); // back to the body under the rib
                float lo = .01f; { float s = std::sin(a), cs = std::cos(a), r = .3f; for (int k2 = 0; k2 < 60; ++k2) { Vec3 p(std::fabs(s*r), std::max(.86f, y), -.004f + cs*r); float d = torsoField(p); if (d < .0005f) break; r -= std::max(.0008f, d*.7f); if (r < .01f) break; } lo = r; } if (STAND.on) lo = skin.at(std::max(.86f, y), a) + .004f; u.pol.R(j,i) = lerpf(b, lo + q.tight, k); } }
    u.pol.blur(3);
    const float hemY = q.hem; const bool sleeves = q.cuff > 0; const float cuffLow = sleeves ? q.cuff - .05f : 1.345f;
    Field f = [&u, sleeves, cuffLow](const Vec3& p0) {
        const UpperCut& q = u.q; Vec3 p(std::fabs(p0.x), p0.y, p0.z); Vec3 pp(p0.x, p0.y, p0.z);
        float d = u.pol.field(pp); if (p.y > 1.30f) d = lerpf(d, torsoField(p) - lerpf(q.chest*.75f, .0085f, sst(1.36f, 1.47f, p.y)), sst(1.30f, 1.42f, p.y));
        Vec3 b = armDown(p); float y = std::min(b.y, 1.435f); Vec3 ax = armAxis(y);
        float R = armR(y) + (sleeves ? lerpf(q.wrist, q.arm, sst(q.cuff, 1.36f, y))*lerpf(1.f, .30f, sst(1.33f, 1.43f, y)) : q.arm*.4f); if (q.ribCuff > 0) R = lerpf(R, armR(y) + q.tight*.6f, sst(q.cuff + q.ribCuff + .03f, q.cuff + q.ribCuff*.85f, y));
        if (!sleeves) R = armR(y) + q.arm*.4f; float top = b.y > 1.435f ? b.y - 1.435f : 0; float a = std::sqrt(sq(b.x - ax.x) + sq((b.z - ax.z)*.94f) + top*top) - R; a = std::max(a, cuffLow - b.y);
        const float round_ = lerpf(.05f, .034f, sst(0.f, .02f, q.arm - .02f))*sst(.06f, .11f, p.x) + 1e-4f; if (!STAND.on) return smin(d, a, round_);
        // A thick sleeve grows into the side of the coat; without a wall on either the first swing of the arm opened a hole. Under
        // the armpit the two are parted halfway between them.
        const float low = sst(1.385f, 1.350f, p.y); return smax(smin(d, a, lerpf(round_, .012f, low)), lerpf(-.05f, .009f, low) - std::fabs(d - a)*.5f, .005f);
    };
    gArmSplit = [&u, sleeves](const Vec3& p0) { const UpperCut& q = u.q; Vec3 p(std::fabs(p0.x), p0.y, p0.z), b = armDown(p); float y = std::min(b.y, 1.435f); Vec3 ax = armAxis(y); float a = std::sqrt(sq(b.x - ax.x) + sq(b.z - ax.z)) - armR(y) - (sleeves ? lerpf(q.wrist, q.arm, sst(q.cuff, 1.36f, y)) : 0.f); return (u.pol.field(p0) - a)*.7f; };
    if (STAND.on && sleeves) { auto pol = std::make_shared<decltype(u.pol)>(u.pol); const UpperCut cut = q;
        STAND.split = [pol, cut](const Vec3& p) { const Vec3 b = armDown(p); const float y = std::min(b.y, 1.435f); const Vec3 ax = armAxis(y); return pol->field(p) - (std::sqrt(sq(b.x - ax.x) + sq((b.z - ax.z)*.94f)) - armR(y) - lerpf(cut.wrist, cut.arm, sst(cut.cuff, 1.36f, y))*lerpf(1.f, .30f, sst(1.33f, 1.43f, y))); }; }
    const float xMax = .62f; c.fromField(f, Vec3(-xMax, hemLow, -.32f), Vec3(xMax, 1.60f, .36f), q.grid);
    (void)hemY;
}

// The line of the armhole: a plane from the point of the shoulder to under the arm.
inline float armLine(const UpperCut& q, const Vec3& p) { float x = std::fabs(p.x); Vec3 n = q.raglan ? Vec3(.90f,.436f,0) : Vec3(.975f,-.222f,0); Vec3 a = q.raglan ? Vec3(.158f,1.325f,0) : Vec3(.170f + q.shoulder,1.36f,0); float bow = q.raglan ? 0 : .012f*sst(.02f,.08f,p.z); float l = (x - a.x)*n.x + (p.y - a.y)*n.y + bow; if (q.cuff > 0 && gArmSplit && p.y < 1.36f) l = lerpf(l, std::min(l, gArmSplit(p)), sst(1.36f, 1.30f, p.y)); return l; }

// The armhole of a thing without sleeves: straight down from the shoulder, round under the arm. > 0 is cut out.
inline float armholeCut(const UpperCut& q, const Vec3& p) {
    const float x = std::fabs(p.x), top = .160f - q.armhole, out = .30f, low = 1.272f - q.armhole*.6f, ry = .095f, rx = out - top; float l;
    if (p.y > low + ry) l = x - top; else { const float dx = std::max(0.f, out - x), dy = (low + ry - p.y)*rx/ry; l = rx - std::sqrt(dx*dx + dy*dy); }
    if (x > .20f && p.y > 1.12f && gArmSplit) l = std::max(l, gArmSplit(p) - .002f); return l;
}

inline void cutUpper(Upper& u) {
    UpperCut& q = u.q; Cloth& c = u.c; const bool sleeves = q.cuff > 0;
    c.cutAway([&](const Vec3& p) { return p.y - neckY(q, p.x, p.z); }, [](const Vec3& p) { return std::fabs(p.x) < .16f && p.y > 1.12f; });
    c.cutAway([&](const Vec3& p) { float x = std::fabs(p.x)/.17f; return q.hem + q.tail*(x*x) - (q.vents && p.z < 0 ? .0f : 0) - p.y; }, [](const Vec3& p) { return p.y < 1.12f && std::fabs(p.x) < .34f; });
    if (sleeves) c.cutAway([&](const Vec3& p) { Vec3 b = armDown(Vec3(std::fabs(p.x),p.y,p.z)); return q.cuff - b.y; }, [&](const Vec3& p) { return std::fabs(p.x) > .20f && armLine(q, p) > .01f && p.y > .85f; });
    else c.cutAway([&](const Vec3& p) { return armholeCut(q, p); }, [](const Vec3& p) { return std::fabs(p.x) > .06f && p.y > 1.12f; });
    if (q.front == F_OPEN) { c.cutAway([&](const Vec3& p) { return lerpf(q.gapHem, q.gap, sst(q.hem, 1.38f, p.y)) - std::fabs(p.x); }, [](const Vec3& p) { return p.z > .0f && std::fabs(p.x) < .16f; }); }
    // panels: front 0, back 1, sleeves 2..5 (halved along the top for the unwrap), ribs and yokes after
    const bool seamF = q.front == F_BUTTONS || q.front == F_ZIP || q.front == F_DOUBLE; auto trunk = [&](const Vec3& p) { return !sleeves || armLine(q, p) < .02f; };
    if (sleeves) c.split([&](const Vec3& p) { return armLine(q, p); }, [&](const Vec3& p) { return p.y > 1.16f && std::fabs(p.x) > .06f; });
    c.split([](const Vec3& p) { return p.z + .006f; }, trunk);
    if (sleeves) c.split([](const Vec3& p) { Vec3 b = armDown(Vec3(std::fabs(p.x),p.y,p.z)); return b.z - armAxis(std::min(b.y,1.435f)).z; }, [&](const Vec3& p) { return armLine(q, p) > -.02f; });
    if (seamF) c.split([](const Vec3& p) { return p.x; }, [&](const Vec3& p) { return p.z > 0 && p.y > (q.frontTop > 0 ? q.frontTop : 0); });
    if (q.ribHem > 0) c.split([&](const Vec3& p) { return p.y - q.hem - q.ribHem; }, [&](const Vec3& p) { return std::fabs(p.x) < .30f && p.y < 1.12f; });
    const float band = q.ribCuff > 0 ? q.ribCuff : q.cuffBand ? .055f : 0;
    if (band > 0 && sleeves) c.split([&](const Vec3& p) { return armDown(Vec3(std::fabs(p.x),p.y,p.z)).y - q.cuff - band; }, [&](const Vec3& p) { return armLine(q, p) > .03f; });
    if (q.yoke) { c.split([](const Vec3& p) { return p.y - 1.405f - .018f*sst(.10f,.0f,std::fabs(p.x)); }, [&](const Vec3& p) { return p.z < 0 && armLine(q,p) < .01f; }); if (q.yokeSlot) c.split([](const Vec3& p) { return p.y - 1.385f; }, [&](const Vec3& p) { return p.z >= -.02f && armLine(q,p) < .01f; }); }
    if (q.princess) c.split([&](const Vec3& p) { return std::fabs(p.x) - lerpf(.070f, .092f, sst(1.05f, 1.33f, p.y)) - .02f*sst(1.05f,.9f,p.y); }, [&](const Vec3& p) { return p.y < 1.33f && std::fabs(p.x) < .13f && std::fabs(p.x) > .03f; });
    if (q.stripeAt > 0) { c.split([&](const Vec3& p) { return p.y - q.stripeAt; }, trunk); }
    c.setPanels([&](const Vec3& p) {
        const float al = armLine(q, p); const int side = p.x > 0; Vec3 b = armDown(Vec3(std::fabs(p.x),p.y,p.z));
        if (sleeves && al > 0 && p.y > 1.0f) { int k = b.z > armAxis(std::min(b.y,1.435f)).z ? 0 : 1; if (band > 0 && b.y < q.cuff + band) return 20 + side*2 + k; return 2 + side*2 + k; }
        const int back = p.z < -.006f; if (q.ribHem > 0 && p.y < q.hem + q.ribHem) return 10 + back; if (q.yoke && back && p.y > 1.405f + .018f*sst(.10f,.0f,std::fabs(p.x))) return 12; if (q.yoke && q.yokeSlot && !back && p.y > 1.385f) return seamF && side ? 14 : 13;
        int k = back ? 1 : seamF && side && p.y > q.frontTop ? 6 : 0; if (q.stripeAt > 0 && p.y > q.stripeAt) k += 30; if (q.princess && p.y < 1.33f && std::fabs(p.x) > lerpf(.070f, .092f, sst(1.05f, 1.33f, p.y)) + .02f*sst(1.05f,.9f,p.y)) k += side ? 50 : 60; return k; });
    c.ready();
}

inline float quiltLine(const UpperCut& q, const Vec3& p) {
    if (q.quilt <= 0) return .16f; Vec3 b(std::fabs(p.x), p.y, p.z); float along = p.y; if (q.cuff > 0 && armLine(q, p) > 0) along = armDown(b).y; if (q.quiltKind == 1) { float a = std::atan2(p.x, p.z)*.15f, d1 = fr((along + a)/q.quilt), d2 = fr((along - a)/q.quilt); return std::min(std::min(d1, 1-d1), std::min(d2, 1-d2))*q.quilt*.707f; } float t = fr(along/q.quilt + .25f); return std::min(t, 1-t)*q.quilt;
}

inline void drapeUpper(Upper& u) {
    UpperCut& q = u.q; Cloth& c = u.c; Drape o = q.d; const float gapAll = o.gap;
    // the neck seam, the shoulders and the tight rib hold; everything else is free
    auto user = o.pin; o.pin = [&q, user](const Vec3& p) { float k = sst(.030f, .006f, neckY(q, p.x, p.z) - p.y)*(std::fabs(p.x) < q.nw + .03f ? 1.f : 0.f); if (q.cuff > 0 && q.ribCuff > 0) { float y = armDown(Vec3(std::fabs(p.x),p.y,p.z)).y; if (std::fabs(p.x) > .25f) k = std::max(k, sst(q.cuff + q.ribCuff + .004f, q.cuff + q.ribCuff - .012f, y)); } if (q.ribHem > 0 && std::fabs(p.x) < .25f) k = std::max(k, sst(q.hem + q.ribHem + .004f, q.hem + q.ribHem - .012f, p.y)); return user ? std::max(k, user(p)) : k; };
    // a quilt is filled between its lines before it is hung
    if (q.quilt > 0) { for (size_t i = 0; i < c.s.size(); ++i) { float k = sst(0, q.quilt*.42f, quiltLine(q, c.s[i])); c.x[i] = c.s[i] + c.n[i]*((k - .35f)*std::min(.013f, q.quilt*.22f)); } }
    if (o.steps > 0) c.drape(o); (void)gapAll;
    if (q.quilt > 0) { for (size_t i = 0; i < c.x.size(); ++i) { float k = sst(0, q.quilt*.40f, quiltLine(q, c.s[i])); c.x[i] = c.x[i] + c.n[i]*((k - .3f)*std::min(.010f, q.quilt*.18f)); } c.normals(); }
}

inline V2 flatUpper(const UpperCut& q, const Vec3& p, int pn) {
    if ((pn >= 2 && pn <= 5) || (pn >= 20 && pn <= 23)) { Vec3 b = armDown(Vec3(std::fabs(p.x),p.y,p.z)); Vec3 ax = armAxis(std::min(b.y,1.435f)); float a = std::atan2(b.x - ax.x, b.z - ax.z); const bool front = !(pn & 1); if (!front && a < 0) a += 2*kPi; int side = p.x > 0; return { kZSleeve + (side ? .5f : -.5f) + (a - kPi*.5f)*.062f, b.y }; }
    const bool back = pn == 1 || pn == 11 || pn == 12 || pn == 31 || pn == 51 || pn == 61; float r = .145f; float a = back ? std::atan2(-p.x, -p.z - .0f) : std::atan2(p.x, p.z + .0f); a = clampf(a, -2, 2); float u = p.y > 1.38f ? lerpf(a*r, (back ? -p.x : p.x), sst(1.38f, 1.44f, p.y)) : a*r; (void)q;
    return { (back ? kZBack : kZFront) + u, p.y };
}

// ------------------------------------------------------------- collars ---
// A collar is swept along the neck seam. `at(k)`: the seam from the front
// opening round the back to the front again, 0..1.
struct NeckLoop { std::vector<SP> q; float len = 0; SP at(float t) const { float f = clampf(t, 0, 1)*(q.size()-1); int i = std::min((int)f, (int)q.size()-2); float u = f - i; return { lerp(q[i].p, q[i+1].p, u), normalizeSafe(lerp(q[i].n, q[i+1].n, u), q[i].n), lerp(q[i].s, q[i+1].s, u) }; } };
inline NeckLoop neckLoop(const Upper& u, bool fromFrontGap) {
    // the open edge nearest the neck, in order of angle; angle 0 front, +-pi back
    const Cloth& c = u.c; std::vector<std::pair<float,SP>> v; std::vector<char> seen(c.s.size(), 0);
    for (const auto& e : c.e) if (e.t1 < 0) for (uint32_t i : {e.a, e.b}) { if (seen[i]) continue; seen[i] = 1; const Vec3& s = c.s[i]; if (std::fabs(s.x) > u.q.nw + .012f || std::fabs(s.y - neckY(u.q, s.x, s.z)) > .008f) continue; v.push_back({ std::atan2(s.x, s.z + .017f), SP{c.x[i], c.n[i], s} }); }
    std::sort(v.begin(), v.end(), [](auto& a, auto& b) { return a.first < b.first; }); NeckLoop l; if (v.size() < 8) return l;
    const int N = 96; const float a0 = v.front().first, a1 = v.back().first; float gap0 = 0; if (fromFrontGap) for (auto& q : v) if (q.first < 0) gap0 = std::max(gap0, 0.f);
    auto sample = [&](float a) { while (a > kPi) a -= 2*kPi; while (a < -kPi) a += 2*kPi; size_t i = std::lower_bound(v.begin(), v.end(), a, [](auto& p, float x) { return p.first < x; }) - v.begin(); const auto &B = v[i % v.size()], &A = v[(i + v.size() - 1) % v.size()]; float fa = A.first, fb = B.first; if (fb < fa) { if (a < fa) fa -= 2*kPi; else fb += 2*kPi; } float t = fb - fa < 1e-6f ? 0 : saturate((a - fa)/(fb - fa)); return SP{ lerp(A.second.p, B.second.p, t), normalizeSafe(lerp(A.second.n, B.second.n, t), A.second.n), lerp(A.second.s, B.second.s, t) }; }; (void)a0; (void)a1;
    float open = 0; if (fromFrontGap) { float lo = -9, hi = 9; for (auto& q : v) { if (q.first < 0) lo = std::max(lo, q.first); else hi = std::min(hi, q.first); } open = std::max(0.f, std::min(-lo, hi)); if (open < .06f) open = .0f; }
    // from the front, along the left (x > 0), round the back, to the front again
    for (int i = 0; i <= N; ++i) l.q.push_back(sample(open + (2*kPi - 2*open)*i/N));
    for (int k = 0; k < 2; ++k) { std::vector<SP> w = l.q; for (int i = 1; i < N; ++i) { l.q[i].p = (w[i-1].p + w[i].p*2.f + w[i+1].p)*.25f; l.q[i].n = normalizeSafe(w[i-1].n + w[i].n*2.f + w[i+1].n, w[i].n); } }
    for (int i = 0; i < N; ++i) l.len += length(l.q[i+1].p - l.q[i].p); return l;
}
inline Vec3 outOf(const SP& s) { return normalizeSafe(Vec3(s.s.x, 0, s.s.z + .017f), Vec3(0,0,1)); }           // away from the neck, level

// The rib of a T-shirt or a jumper: a doubled band rolled along the seam.
inline void ribBand(Upper& u, float h, float th, int slot, float lean = .45f) {
    NeckLoop l = neckLoop(u, u.q.front == F_OPEN); if (l.q.empty()) return; const bool loop = u.q.front != F_OPEN; SheetOpt o; o.th = th; o.slot = slot; o.stitch = 5; o.W = l.len; o.H = h; o.both = true; o.loop = loop; o.edgeV0 = true;
    sheet(u.out, 96, 6, [&](float a, float v) { SP s = l.at(a); Vec3 out = outOf(s), up = normalizeSafe(Vec3(0,1,0) - s.n*s.n.y, Vec3(0,1,0)); Vec3 along = normalizeSafe(l.at(a+.01f).p - l.at(a-.01f).p, Vec3(1,0,0)); Vec3 in = normalizeSafe(cross(along, s.n), up); if (dot(in, out) > 0) in = in*-1.f; in = normalizeSafe(lerp(in, Vec3(0,1,0), lean*.55f), in); SP r; r.p = s.p + in*((v - .12f)*h) + s.n*(th*.55f*(1 - v*.4f) + .0010f); float g = BODY.at(r.p) - .0030f; if (g < 0) r.p = r.p - normalizeSafe(BODY.grad(r.p), s.n)*g; r.n = normalizeSafe(s.n + out*.25f, s.n); r.s = s.s; return r; }, o);
}
// A stand and a fall: shirt, polo, denim jacket. The points run forward and down.
inline void foldCollar(Upper& u, float stand, float fall, float point, float spread, float th, int slot, bool closed, float roll = .010f) {
    NeckLoop l = neckLoop(u, true); if (l.q.empty()) return; const float open = closed ? 0.f : .010f; SheetOpt o; o.th = th; o.slot = slot; o.stitch = 6; o.W = l.len; o.H = stand + fall; o.both = true; const int nv = 14;
    sheet(u.out, 96, nv, [&](float a, float v) {
        SP s = l.at(lerpf(open, 1-open, a)); Vec3 out = outOf(s); const float t = std::fabs(2*a - 1), f = sst(.62f, 1.f, t);       // f: 1 at the front ends
        const float st = stand*(1 - .28f*f), fl = fall + point*f*f; const float k = v*(stand + fall); Vec3 base = s.p + Vec3(0,1,0)*-.004f + out*.001f; Vec3 up = normalizeSafe(Vec3(0,1,0) - out*.10f, Vec3(0,1,0)); Vec3 q;
        Vec3 side = Vec3(a > .5f ? -1.f : 1.f, 0, 0);
        if (k < stand) q = base + up*(st*k/stand); else { float w = (k - stand)/fall; Vec3 topP = base + up*st; float bulge = roll*std::sin(kPi*std::min(1.f, w*2.2f)*.5f); Vec3 dn = normalizeSafe(Vec3(0,-1,0) + out*(.42f + .10f*f) + side*(spread*f), Vec3(0,-1,0)); q = topP + dn*(fl*w) + out*bulge + Vec3(0, .0030f*std::sin(kPi*std::min(1.f,w*3.f)), 0); }
        // it lies on the shoulder, not in it
        if (k >= stand) for (int i = 0; i < 3; ++i) { float g = u.c.field(q) - .0050f - .003f*(1-f); if (g < 0) { Vec3 n = normalOf(u.c.field, q); q = q - n*g; } }
        float g = BODY.at(q) - (k < stand ? .0035f : .0070f); if (g < 0) q = q - normalizeSafe(BODY.grad(q), out)*g;
        SP r; r.p = q; r.n = k < stand*.6f ? out : normalizeSafe(out + Vec3(0,.8f,0), out); r.s = s.s; return r; }, o);
}
// Stand collar, funnel, polo neck: straight up the neck, `turn` folds it over once.
inline void standCollar(Upper& u, float h, float th, int slot, bool open, float lean, float turn = 0, int stitch = 4, float wob = 0) {
    NeckLoop l = neckLoop(u, open || u.q.front == F_OPEN); if (l.q.empty()) return; const bool loop = !open && u.q.front != F_OPEN; SheetOpt o; o.th = th; o.slot = slot; o.stitch = stitch; o.W = l.len; o.H = h + turn; o.both = true; o.loop = loop; const float e = open ? .004f : 0;
    sheet(u.out, 96, turn > 0 ? 16 : 8, [&](float a, float v) { SP s = l.at(loop ? a : lerpf(e, 1-e, a)); Vec3 out = outOf(s); float k = v*(h + turn), up = std::min(k, h), dn = std::max(0.f, k - h); float w = wob*noise(Vec3(std::cos(a*2*kPi)*2.2f, std::sin(a*2*kPi)*2.2f, v*2.4f)); Vec3 q = s.p + Vec3(0,1,0)*(up - dn - .004f) + out*(-lean*up + (dn > 0 ? .0065f + .004f*std::sin(std::min(1.f, dn/.012f)*kPi*.5f) : 0) + w);
        float g = BODY.at(q) - (.0040f + (dn > 0 ? .008f : 0)); if (g < 0) q = q - normalizeSafe(BODY.grad(q), out)*g; SP r; r.p = q; r.n = normalizeSafe(out + Vec3(0,.1f,0), out); r.s = s.s; return r; }, o);
}
// A hood lying on the back: up behind the neck, over, down the back, and round
// to the throat as a thick edge.
inline void hoodDown(Upper& u, float size, float th, int slot, int liningSlot) {
    NeckLoop l = neckLoop(u, true); if (l.q.empty()) return; SheetOpt o; o.th = th; o.slot = slot; o.stitch = 7; o.W = l.len*1.15f; o.H = .30f*size; o.both = true; (void)liningSlot;
    sheet(u.out, 84, 26, [&](float a, float v) {
        SP s = l.at(lerpf(.012f, .988f, a)); Vec3 out = outOf(s); const float b = sst(1.f, .25f, std::fabs(2*a - 1)), bb = sst(.60f, .0f, std::fabs(2*a - 1)); // b: towards the back
        const float H = lerpf(.030f, .062f, b)*size, W = lerpf(.026f, .052f, b)*size, D = lerpf(.026f, .165f, bb)*size;
        Vec3 q = s.p + Vec3(0,-.004f,0); const float n1 = noise(Vec3(a*7, v*3.1f, 1.7f)), n2 = noise(Vec3(a*13, v*6, 5.2f));
        if (v < .30f) { float t = v/.30f; q = q + Vec3(0, H*std::sin(t*kPi*.5f), 0) + out*(W*.25f*t*t); }                                    // up the neck
        else if (v < .55f) { float t = (v - .30f)/.25f, w = t*kPi; q = q + Vec3(0, H - W*.38f*(1 - std::cos(w))*.5f + W*.20f*std::sin(w), 0) + out*(W*.25f + W*.62f*t); }          // over the roll
        else { float t = (v - .55f)/.45f; q = q + Vec3(0, H - W*.38f - D*std::pow(t, .9f), 0) + out*(W*.87f + (.020f + .030f*bb)*size*std::sin(t*kPi)*.9f - .018f*t*b) + Vec3(-s.s.x*.35f*t*bb, 0, 0); }
        q = q + out*(.0055f*n1 + .003f*n2)*(v > .12f ? 1.f : v/.12f);
        for (int i = 0; i < 3; ++i) { float want = v > .5f ? lerpf(.010f, .005f, v) : .003f, g = (q.y < s.p.y + .02f && v > .4f ? u.c.field(q) : BODY.at(q)) - want; if (g < 0) q = q - (q.y < s.p.y + .02f && v > .4f ? normalOf(u.c.field, q) : normalizeSafe(BODY.grad(q), out))*g; }
        SP r; r.p = q; r.n = v < .3f ? out*-1.f : normalizeSafe(out + Vec3(0, v < .6f ? 1.f : .2f, 0), out); if (v < .2f) r.n = out; r.s = lerp(s.s, Vec3(s.s.x*.8f, 1.44f, s.s.z), v*bb); return r; }, o);
}
// Lapels: the front edge turned back on the chest, joined to a collar behind the neck.
inline void lapels(Upper& u, float breakY, float width, float notch, float th, int slot, bool shawl, bool peak = false) {
    // each side: from the break point up along the edge, laid over the chest
    for (int sd = 0; sd < 2; ++sd) { const float sg = sd ? 1.f : -1.f; SheetOpt o; o.th = th; o.slot = slot; o.stitch = 6; const float top = 1.478f; o.W = width; o.H = (top - breakY)*1.05f; o.both = false; o.lift = .0016f;
        sheet(u.out, 10, 30, [&](float a, float v) { const float y = lerpf(breakY, top, v); // the crease line runs from the break to the side of the neck
            const float xc = lerpf(u.q.front == F_OPEN ? lerpf(u.q.gapHem, u.q.gap, sst(u.q.hem, 1.38f, breakY)) : .004f, u.q.nw*.86f, std::pow(v, 1.05f)); float w = width*std::pow(sst(0, .62f, v), .8f); if (!shawl) { if (v > .80f) w *= lerpf(1, .62f, sst(.80f,.84f,v)); if (peak && v > .70f && v <= .82f) w *= 1 + .22f*sst(.70f,.80f,v); } else w *= 1 - .18f*sst(.75f,1.f,v); (void)notch;
            SP s = onFace(u.c, sg*(xc + a*w), y + (peak ? a*w*.28f : a*w*.10f) - .004f, false); s.p = s.p + s.n*(.0065f*std::sin(kPi*std::min(1.f, a*1.9f)*.5f)*(1 - a*.55f)*sst(0,.12f,v)); return s; }, o); }
    foldCollar(u, .030f, shawl ? .052f : .044f, shawl ? .010f : .006f, .10f, th, slot, false, .008f);
}

// -------------------------------------------------------------- pockets ---
inline void chestPocket(Upper& u, float x, float y, float w, float h, float point, int slot, bool flap, bool button_, float th = .0014f, float round = 0) {
    SheetOpt o; o.th = th; o.slot = slot; o.stitch = 6; Patch p{ x - w/2, x + w/2, y - h, y }; p.point = point; p.round = round; p.puff = .002f; patch(u.out, u.c, p, o);
    if (flap) { SheetOpt f = o; f.lift = th*1.6f; f.th = th*1.1f; Patch q{ x - w/2 - .004f, x + w/2 + .004f, y - h*.32f, y + .012f }; q.point = point > 0 ? .016f : 0; q.round = point > 0 ? 0 : .010f; q.nv = 5; patch(u.out, u.c, q, f); }
    if (button_) { SP s = onFace(u.c, x, y - (flap ? h*.26f + (point > 0 ? .010f : 0) : .012f), false); button(u.out, s, u.q.buttonR, 4, th*(flap ? 3.4f : 1.4f)); }
}
inline void weltPocket(Upper& u, float x, float y, float w, float slope, int slot, float h = .011f, bool back = false) { SheetOpt o; o.th = .0022f; o.slot = slot; o.stitch = 4; Patch p{ x - w/2, x + w/2, y - h/2, y + h/2 }; p.nv = 3; p.nu = 12; p.back = back; SheetOpt k = o; k.W = w; k.H = h; k.u0 = kZOther; sheet(u.out, 12, 3, [&](float a, float v) { return onFace(u.c, lerpf(p.x0, p.x1, a), lerpf(p.y0, p.y1, v) + slope*(a - .5f)*w, back); }, k); }
inline void obliquePocket(Upper& u, float y0, float y1, float x0, float x1, int slot, float hw = .010f, bool zipped = false) {       // hand pockets of a jacket, both sides
    for (int s = 0; s < 2; ++s) { float sg = s ? 1.f : -1.f; SheetOpt o; o.th = .0020f; o.slot = zipped ? 5 : slot; o.stitch = 4; o.W = hw*2; o.H = std::fabs(y1 - y0); sheet(u.out, 3, 12, [&](float a, float v) { return onFace(u.c, sg*(lerpf(x0, x1, v) + (a - .5f)*2*hw), lerpf(y0, y1, v), false); }, o); if (zipped) { SP p = onFace(u.c, sg*lerpf(x0, x1, .93f), lerpf(y0, y1, .93f), false); block(u.out, p, Vec3(sg*(x0-x1), y0-y1, 0), .0032f, .011f, .0012f, 4, .002f); } } }
inline float openX(const UpperCut& q, float y);
inline void flapPockets(Upper& u, float y, float x, float w, float h, int slot, bool body, float th = .0016f, bool snaps = false) {
    // clear of an open front: a pocket reaching into the gap would land on the inside of the back
    if (u.q.front == F_OPEN) { const float in = openX(u.q, y - h) + .014f; if (x - w/2 < in) { w = std::min(w, std::max(.095f, .205f - in)); x = in + w/2; } }
    for (int s = 0; s < 2; ++s) { float sg = s ? 1.f : -1.f; if (body) { SheetOpt o; o.th = th; o.slot = slot; o.stitch = 6; Patch p{ sg*x - w/2, sg*x + w/2, y - h, y }; p.round = .014f; p.puff = .005f; patch(u.out, u.c, p, o); } SheetOpt f; f.th = th*1.2f; f.slot = slot; f.stitch = 6; f.lift = body ? th*1.8f : 0; Patch q{ sg*x - w/2 - .003f, sg*x + w/2 + .003f, y - .046f, y + .010f }; q.nv = 5; q.round = .008f; patch(u.out, u.c, q, f); if (snaps) for (int k = 0; k < 2; ++k) snap(u.out, onFace(u.c, sg*x + (k ? .32f : -.32f)*w, y - .034f, false), .0062f, 4, th*3.4f); } }
inline void kangaroo(Upper& u, float y0, float y1, int slot) { SheetOpt o; o.th = .0026f; o.slot = slot; o.stitch = 6; o.W = .27f; o.H = y1 - y0; sheet(u.out, 26, 14, [&](float a, float v) { float hw = lerpf(.140f, .082f, sst(.35f, 1.f, v)); SP s = onFace(u.c, (2*a - 1)*hw, lerpf(y0, y1, v), false); s.p = s.p + s.n*(.007f*sst(0,.25f,a)*sst(1,.75f,a)*sst(1.f,.7f,v)*sst(0,.2f,v)); return s; }, o); }

// Straps round the garment: a belt of the same cloth, a stripe, a cuff strap.
inline void beltRound(Upper& u, float y, float h, float th, int slot, float lift, int stitch = 6, float dip = 0) { SheetOpt o; o.th = th; o.slot = slot; o.stitch = stitch; o.W = .95f; o.H = h; o.loop = true; o.lift = lift; sheet(u.out, 90, 4, [&](float a, float v) { float w = a*2*kPi; SP s = onRay(u.c, Vec3(0, y + (v - .5f)*h - dip*std::cos(w), -.004f), Vec3(std::sin(w), 0, std::cos(w))); return s; }, o); }
inline SP onSleeve(const Upper& u, int side, float y, float w) { Vec3 a = armUp(armAxis(y)), d = turnOut(Vec3(std::cos(w), 0, std::sin(w)), 0, 0, kArmUp); if (!side) { a.x = -a.x; d.x = -d.x; } SP s = onRay(u.c, a, d); if (length(s.s - a) > .105f) { s.s = a + d*.070f; s.p = s.s; s.n = d; } return s; }      // through the armpit the ray would run into the trunk
inline void sleeveRing(Upper& u, float y, float h, float th, int slot, int stitch, float lift = 0) { for (int s = 0; s < 2; ++s) { SheetOpt o; o.th = th; o.slot = slot; o.stitch = stitch; o.W = .26f; o.H = h; o.loop = true; o.lift = lift; sheet(u.out, 36, 4, [&](float a, float v) { return onSleeve(u, s, y + (v - .5f)*h, a*2*kPi); }, o); } }

// ------------------------------------------------- details of single garments ---
inline float openX(const UpperCut& q, float y) { return lerpf(q.gapHem, q.gap, sst(q.hem, 1.38f, y)); }
// Buttons down one edge of an open front, holes are only stitched on the other.
inline void openEdgeButtons(Upper& u, int n, float r, float y0 = 0, float y1 = 0) { const UpperCut& q = u.q; if (y1 <= 0) { y0 = q.hem + .020f; y1 = neckY(q, q.gap, .1f) - .020f; } for (int k = 0; k < n; ++k) { float y = lerpf(y1, y0, n > 1 ? (float)k/(n-1) : 0); SP s = onFace(u.c, openX(q, y) + .016f, y, false); button(u.out, s, r, 4, q.th*.7f); SheetOpt o; o.th = .0010f; o.slot = 0; o.stitch = 6; Patch p{ -openX(q, y) - .024f, -openX(q, y) - .008f, y - .0018f, y + .0018f }; p.nu = 5; p.nv = 2; patch(u.out, u.c, p, o); } }
// The teeth along both edges of an open zip.
inline void zipEdge(Upper& u) { const UpperCut& q = u.q; const float y1 = neckY(q, q.gap, .1f) - .004f, y0 = q.hem + .004f; for (int s = -1; s <= 1; s += 2) { SheetOpt o; o.th = .0018f; o.slot = 5; o.W = .0065f; o.H = y1 - y0; sheet(u.out, 2, 40, [&](float a, float v) { float y = lerpf(y0, y1, v); return onFace(u.c, s*(openX(q, y) + .0015f + a*.0065f), y, false); }, o); } SP p = onFace(u.c, openX(q, y0) + .004f, y0 + .016f, false); block(u.out, p, Vec3(0,1,0), .0036f, .0110f, .0016f, 4, .002f); }
inline void obliqueZip(Upper& u) { SheetOpt o; o.th = .0018f; o.slot = 5; o.W = .012f; o.H = .15f; sheet(u.out, 3, 16, [&](float a, float v) { return onFace(u.c, -lerpf(.070f, .125f, v) + (a - .5f)*.012f, lerpf(1.180f, 1.315f, v), false); }, o); SP p = onFace(u.c, -.120f, 1.300f, false); block(u.out, p, Vec3(.4f,1,0), .0034f, .0120f, .0014f, 4, .002f); }
inline void sleevePocket(Upper& u) { SheetOpt o; o.th = .0018f; o.slot = 0; o.stitch = 6; o.W = .075f; o.H = .095f; auto at = [&](float a, float v) { return onSleeve(u, 1, lerpf(1.215f, 1.310f, v), (a - .5f)*1.05f); }; sheet(u.out, 8, 8, at, o); SheetOpt z; z.th = .0014f; z.lift = .0018f; z.slot = 5; z.W = .010f; z.H = .08f; sheet(u.out, 2, 10, [&](float a, float v) { return at(.24f + (a - .5f)*.13f + .5f*v, lerpf(.18f, .84f, v)); }, z); SP p = at(.72f, .80f); block(u.out, p, Vec3(0,1,0), .0030f, .0110f, .0012f, 4, .003f); }
inline void chestLetter(Upper& u) { SheetOpt o; o.th = .0030f; o.slot = 5; o.stitch = 6; o.W = .03f; o.H = .08f; auto bar = [&](float x0, float y0, float x1, float y1, float w, int n) { sheet(u.out, 3, n, [&](float a, float v) { float dx = x1 - x0, dy = y1 - y0, l = std::sqrt(dx*dx + dy*dy); return onFace(u.c, lerpf(x0, x1, v) - dy/l*(a - .5f)*w, lerpf(y0, y1, v) + dx/l*(a - .5f)*w, false); }, o); }; const float x = .098f, y = 1.305f; bar(x - .024f, y - .036f, x - .024f, y + .036f, .015f, 8); bar(x + .024f, y - .036f, x + .024f, y + .036f, .015f, 8); bar(x - .018f, y + .028f, x + .018f, y - .028f, .014f, 8); }
inline void cuffButtons(Upper& u, int n) { for (int s = 0; s < 2; ++s) for (int k = 0; k < n; ++k) button(u.out, onSleeve(u, s, u.q.cuff + .022f + k*.0155f, -kPi*.62f), .0066f, 4, .0012f); }
inline void stormFlap(Upper& u) { const float y1 = neckY(u.q, 0, .1f) - .006f; SheetOpt o; o.th = .0030f; o.slot = 0; o.stitch = 6; o.lift = .0020f; placket(u.out, u.c, .004f, .030f, u.q.hem + .010f, y1, o); for (int k = 0; k < 6; ++k) snap(u.out, onFace(u.c, .020f, lerpf(y1 - .03f, u.q.hem + .06f, k/5.f), false), .0072f, 4, .0052f); }
// Fur along the edge of a hood that lies on the back.
inline void furTrim(Upper& u) { NeckLoop l = neckLoop(u, true); if (l.q.empty()) return; SheetOpt o; o.th = .001f; o.slot = 2; o.W = .16f; o.H = .75f; o.edgeU = false; o.edgeV0 = o.edgeV1 = false; const int n = 84; sheet(u.out, 14, n, [&](float a, float v) { SP s = l.at(lerpf(.02f, .98f, v)); Vec3 out = outOf(s); float b = sst(1.f, .25f, std::fabs(2*v - 1)); Vec3 c = s.p + Vec3(0, lerpf(.026f, .060f, b), 0) + out*lerpf(.022f, .040f, b); float w = 2*kPi*a; float r = lerpf(.013f, .022f, b)*(1 + .5f*(noise(Vec3(v*60, a*9, 2)) - .5f) + .5f*(noise(Vec3(v*160, a*20, 7)) - .5f)); Vec3 d = Vec3(0,1,0)*std::cos(w) + out*std::sin(w); return SP{ c + d*r, d, s.s }; }, o); }
inline void toggles(Upper& u) { SheetOpt o; o.th = .0026f; o.slot = 0; o.stitch = 6; placket(u.out, u.c, .010f, .026f, u.q.hem + .004f, 1.455f, o); for (int k = 0; k < 4; ++k) { const float y = 1.395f - .118f*k; std::vector<SP> p; for (int i = 0; i <= 8; ++i) { float t = i/8.f; SP s = onFace(u.c, lerpf(-.062f, .040f, t), y, false); s.p = s.p + s.n*(.0056f + .003f*std::sin(t*kPi)); p.push_back(s); } cord(u.out, p, .0024f, 5, 6); for (int e = -1; e <= 1; e += 2) { SheetOpt q; q.th = .0024f; q.slot = 5; q.stitch = 6; q.lift = .002f; Patch b{ e*.062f - .014f, e*.062f + .014f, y - .015f, y + .015f }; b.nu = b.nv = 5; b.round = .010f; patch(u.out, u.c, b, q); } SP g = onFace(u.c, .036f, y, false); g.p = g.p + g.n*.0060f; block(u.out, g, Vec3(.12f,1,0), .0052f, .0230f, .0052f, 4, 0, .8f); } }
// Reflecting tape: two rings and two braces.
inline void tapes(Upper& u) { for (float y : { .945f, 1.095f }) beltRound(u, y, .050f, .0010f, 1, .0014f, 4); for (int s = -1; s <= 1; s += 2) for (int b = 0; b < 2; ++b) { SheetOpt o; o.th = .0010f; o.slot = 1; o.stitch = 4; o.W = .05f; o.H = .30f; sheet(u.out, 4, 22, [&](float a, float v) { SP p = onFace(u.c, s*(.108f + (a - .5f)*.050f), lerpf(1.118f, 1.425f, v), b != 0); p.p = p.p + p.n*.0012f; return p; }, o); } }

// ------------------------------------------------------------ the whole ---
inline void makeUpper(Upper& u) {
    UpperCut& q = u.q; u.out.skirt = q.hem < .80f ? .10f : .060f; shell(u); cutUpper(u); drapeUpper(u); Cloth& c = u.c; const bool sleeves = q.cuff > 0;
    Cloth::Finish f; f.flat = [&](const Vec3& p, int pn) { return flatUpper(q, p, pn); };
    f.slot = [&](int pn) { if (pn >= 10 && pn < 12) return q.ribHem > 0 ? 2 : 0; if (pn >= 20 && pn < 24) return q.ribCuff > 0 ? 2 : 0; if (pn >= 2 && pn <= 5) return q.sleeveSlot; if (pn >= 12 && pn <= 14) return q.yokeSlot; if (pn >= 30 && pn < 40) return 1; return 0; };
    f.stitch = [&](int pn) { return (pn >= 10 && pn < 12) || (pn >= 20 && pn < 24) ? (q.cuffBand ? 6 : 0) : q.hemStitch; };
    f.hiddenSeam = [&](const Vec3& p) { if (!sleeves || armLine(q, p) < .004f) return false; Vec3 b = armDown(Vec3(std::fabs(p.x),p.y,p.z)); return b.x > armAxis(std::min(b.y,1.435f)).x + .010f; };
    f.wrinkle = [&](const Vec3& p) { float k = .45f; if (sleeves) { float y = armDown(Vec3(std::fabs(p.x),p.y,p.z)).y; if (armLine(q,p) > -.03f) k = .55f + .45f*std::exp(-sq((y - 1.17f)/.07f)); } else k = .45f; k += .4f*std::exp(-sq((p.y - 1.30f)/.07f))*sst(.09f,.15f,std::fabs(p.x)); k += .25f*std::exp(-sq((p.y - 1.05f)/.08f)); return clampf(k,0,1); };
    f.thick = [&](const Vec3&, int) { return q.th; }; if (q.quilt > 0) f.extraSeam = [&](const Vec3& p) { return quiltLine(q, p); }; f.tuck = q.front == F_OPEN || q.hem < .8f ? .022f : .009f;
    if (q.collar != C_NONE) f.covered = [&](const Vec3& p) { return std::fabs(p.x) < q.nw + .012f && std::fabs(p.y - neckY(q, p.x, p.z)) < .008f; };
    c.emit(u.out, f);
    const float yTop = neckY(q, 0, .1f);
    switch (q.collar) {
        case C_RIB: ribBand(u, q.collarH, std::max(.0024f, q.th*1.5f), 2); break;
        case C_SHIRT: foldCollar(u, .032f, q.fall, q.point, q.spread, q.th*1.7f, q.sleeveSlot && q.colourBlock ? 0 : 1, q.front != F_OPEN); break;
        case C_POLO: foldCollar(u, .022f, q.fall, q.point, q.spread, q.th*1.6f, 2, false, .007f); break;
        case C_STAND: standCollar(u, q.collarH, std::max(.003f, q.th*1.8f), q.ribHem > 0 && q.collarH < .06f ? 2 : 0, q.front != F_CLOSED, .10f, 0, q.ribHem > 0 && q.collarH < .06f ? 0 : 6); break;
        case C_HOOD: hoodDown(u, 1, std::max(.004f, q.th*2), 0, 3); break;
        case C_LAPEL: lapels(u, q.nf - .001f, q.fall, 0, q.th*1.5f, q.lining ? 1 : 0, false, q.front == F_DOUBLE); break;
        case C_SHAWL: lapels(u, q.nf - .001f, q.fall, 0, q.th*1.5f, 1, true); break;
        case C_ROLL: standCollar(u, q.collarH, .0036f, 2, false, .06f, q.collarH*.85f, 0, .002f); break;
        case C_COWL: standCollar(u, q.collarH, .0050f, 0, false, -.25f, q.collarH*.9f, 0, .010f); break;
        default: break; }
    if (q.front == F_BUTTONS || q.front == F_HENLEY || q.front == F_DOUBLE) {
        const float y1 = yTop - .004f, y0 = q.front == F_HENLEY ? yTop - .135f : q.hem + .004f; SheetOpt o; o.th = q.th*1.3f; o.slot = 0; o.stitch = 6; const float hw = q.front == F_DOUBLE ? .0f : .0155f; if (hw > 0) placket(u.out, c, 0, hw, y0, y1, o);
        for (int k = 0; k < q.buttons; ++k) { float t = q.buttons > 1 ? (float)k/(q.buttons-1) : .5f; float y = lerpf(y1 - .018f, y0 + (q.front == F_HENLEY ? .020f : q.collar == C_LAPEL ? .16f : .085f), t); if (q.front == F_DOUBLE) { for (int s = -1; s <= 1; s += 2) button(u.out, onFace(c, s*.052f, y, false), q.buttonR, 4, .0010f); } else button(u.out, onFace(c, 0, y, false), q.buttonR, 4, q.th*1.4f); } }
    if (q.front == F_ZIP) zip(u.out, c, 0, q.hem + .004f, yTop - .002f, 5, 4);
    if (q.front == F_HALFZIP) zip(u.out, c, 0, yTop - .22f, yTop - .002f, 5, 4);
    if (q.chestPocket & 1) chestPocket(u, .078f, 1.335f, .105f, .120f, .014f, 0, (q.flapChest & 1) != 0, (q.flapChest & 2) != 0, q.th);
    if (q.chestPocket & 2) chestPocket(u, -.078f, 1.335f, .105f, .120f, .014f, 0, (q.flapChest & 1) != 0, (q.flapChest & 2) != 0, q.th);
    if (q.handPocket == 1) kangaroo(u, q.hem + q.ribHem + .008f, q.hem + q.ribHem + .185f, 0); if (q.handPocket == 2) obliquePocket(u, .985f, 1.105f, .125f, .085f, 0); if (q.handPocket == 3) obliquePocket(u, .985f, 1.110f, .125f, .092f, 0, .0065f, true); if (q.handPocket == 4) flapPockets(u, .985f, .098f, .135f, .165f, 0, true, q.th, true); if (q.handPocket == 5) flapPockets(u, .985f, .095f, .135f, .15f, 0, false, q.th);
    if (q.cuffBand && sleeves) for (int s = 0; s < 2; ++s) button(u.out, onSleeve(u, s, q.cuff + .028f, kPi*.62f*-1.f), q.buttonR*.9f, 4, .0008f);
    if (q.epaulettes) for (int s = 0; s < 2; ++s) { float sg = s ? 1.f : -1.f; SheetOpt o; o.th = q.th*1.8f; o.slot = 0; o.stitch = 6; o.W = .040f; o.H = .105f; o.lift = .001f; sheet(u.out, 4, 12, [&](float a, float v) { float x = lerpf(.178f, .083f, v); Hit h; for (int go = 0; go < 12; ++go, x += .004f) { h = c.ray(Vec3(sg*x, 1.70f, -.004f + (a - .5f)*.040f*(1 - .2f*v)), Vec3(0,-1,0)); if (h.ok && h.p.y > 1.38f) break; }      // not down the neck hole
        return toSP(h); }, o); Hit h = c.ray(Vec3(sg*.092f, 1.7f, -.004f), Vec3(0,-1,0)); if (h.ok) button(u.out, toSP(h), .0062f, 4, q.th*2.6f); }
    if (q.belt == 1) { beltRound(u, 1.055f, .042f, .0034f, 0, .001f); SP p = onFace(c, .010f, 1.055f, false); for (int k = 0; k < 4; ++k) { float w = k*kPi/2; SP b = p; Vec3 r(std::cos(w)*.021f, std::sin(w)*.026f, 0); b.p = p.p + r + p.n*.005f; block(u.out, b, k & 1 ? Vec3(1,0,0) : Vec3(0,1,0), .0032f, k & 1 ? .0225f : .0275f, .0028f, 4); } SheetOpt o; o.th = .0034f; o.slot = 0; o.stitch = 6; o.lift = .0044f; Patch t{ .028f, .150f, 1.036f, 1.072f }; t.slope = -.02f; patch(u.out, c, t, o); }
    if (q.belt == 2) for (int s = -1; s <= 1; s += 2) { SheetOpt o; o.th = .0030f; o.slot = 0; o.stitch = 6; Patch t{ s > 0 ? .075f : -.150f, s > 0 ? .150f : -.075f, q.hem + .008f, q.hem + .040f }; t.nv = 4; patch(u.out, c, t, o); SP b = onFace(c, s*.092f, q.hem + .024f, false); b.p = b.p + b.n*.0030f; block(u.out, b, Vec3(0,1,0), .010f, .013f, .0016f, 4, 0, .3f); }
    if (q.elbow && sleeves) for (int s = 0; s < 2; ++s) { SheetOpt o; o.th = .0016f; o.slot = 5; o.stitch = 6; o.W = .085f; o.H = .14f; sheet(u.out, 10, 12, [&](float a, float v) { float w = 2*v - 1, half = std::sqrt(std::max(.02f, 1 - w*w*.96f)); return onSleeve(u, s, 1.165f + w*.070f, -kPi*.5f + (a - .5f)*1.55f*half); }, o); }
    if (q.cords) for (int s = -1; s <= 1; s += 2) { std::vector<SP> p; for (int k = 0; k <= 9; ++k) { float y = yTop - .004f - k*.0195f; SP a = onFace(c, s*(.030f + .004f*std::sin(k*.9f + s)), y, false); a.p = a.p + a.n*.0034f; p.push_back(a); } cord(u.out, p, .0027f, 2, 7); SP e = p.back(); block(u.out, SP{e.p - e.n*.003f, e.n, e.s}, Vec3(0,1,0), .0032f, .0090f, .0030f, 4); }
    if (q.tabs) sleeveRing(u, q.cuff + .055f, .028f, .0028f, 0, 6, .0008f);
    if (q.lining && q.front == F_OPEN) {}
    if (q.more) q.more(u);
}

} // namespace wear
