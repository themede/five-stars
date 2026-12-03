// park_bench.cpp - a city park bench: oiled hardwood slats on two cast-iron
// sides, galvanised carriage bolts. The first thing made the forge's general
// way: the sides are one signed distance field (bars of the side view, joined
// with fillets, a scroll at the arm's end and a ring under the arm), meshed by
// surface nets and unwrapped by projection charts; the slats are rounded boxes.
//
// Thing frame: origin on the ground under the middle of the seat, +Z is the way
// a sitter looks, +X along the bench. Data: a seat per 62 cm of length, a box
// per slat group and per side, mass from the meshed volumes.
// Knobs: length, seat_slats, weather (grey, split wood), chips (worn paint).
#include "../../core/forge.h"
#include "../../core/field.h"
#include "../../core/charts.h"

static float sideX = .80f;                        // where the cast sides stand: 13 cm in from the slat ends
static float halfLen = .93f;                      // slats run to +-halfLen
static int seatSlats = 5;
static float weather = .55f, chips = .9f;
// enamel: black-green park paint, about 0.035 in linear luminance (real black paint is 0.03 to 0.05)
static const Vec3 kTeak(.46f,.29f,.16f), kEnamel(.17f,.22f,.19f);

// ---- the cast side, drawn in its own (z, y) plane --------------------------
static std::vector<Curve2> curves;
struct Ring { float z, y, R, w; };
static std::vector<Ring> rings;
static Sampled2 profile;
// seat rail: the line the seat slats rest on (top of the rail)
// (front edge high and rolled, seat tilted back about 5 degrees)
static float railY(float z) { float t = z/.225f; return .408f + .020f*t + .010f*t*t; }
static void sideLayout() {
    curves.clear(); rings.clear();
    curves.push_back(curve2({{.288f,.0f},{.262f,.12f},{.238f,.26f},{.226f,.40f},{.232f,.50f},{.248f,.572f}}, .027f, .017f));                 // front leg up into the arm scroll
    curves.push_back(curve2({{-.318f,.0f},{-.282f,.13f},{-.236f,.27f},{-.205f,.40f},{-.228f,.55f},{-.262f,.70f},{-.300f,.858f}}, .029f, .018f));   // back leg and back upright
    { std::vector<std::pair<float,float>> r; for (int i = 0; i <= 10; ++i) { float z = lerp(.238f, -.218f, i/10.f); r.push_back({z, railY(z) - .016f}); } curves.push_back(curve2(r, .016f, .016f)); }   // seat rail
    curves.push_back(curve2({{-.262f,.665f},{-.12f,.676f},{.04f,.672f},{.18f,.660f},{.252f,.646f}}, .017f, .0155f));                            // arm
    { std::vector<std::pair<float,float>> s; const float cz = .253f, cy = .607f;                                                             // scroll at the arm's end
      for (int i = 0; i <= 30; ++i) { float t = i/30.f, a = kPi*.5f - t*kPi*1.6f, rr = .039f - .021f*t; s.push_back({cz + rr*std::cos(a), cy + rr*std::sin(a)}); }
      curves.push_back(curve2(s, .0145f, .0085f, .003f)); }
    curves.push_back(curve2({{.258f,.125f},{.10f,.150f},{-.05f,.152f},{-.275f,.130f}}, .0115f, .0115f));                                        // stretcher
    rings.push_back({.02f, .535f, .052f, .0095f});                                                                                           // ring under the arm
    curves.push_back(curve2({{.02f,.587f},{.02f,.662f}}, .010f, .010f)); curves.push_back(curve2({{.02f,.483f},{.02f,.405f}}, .010f, .010f));  // its stems
}
static float side2(float z, float y) {
    const float k = .012f; float d = 1e9f;
    for (const Curve2& c : curves) { if (boundCurve2(c, z, y) > d + k) continue; d = smin(d, sdCurve2(c, z, y), k); }
    for (const Ring& r : rings) { float e = std::fabs(std::sqrt(sq(z-r.z)+sq(y-r.y)) - r.R) - r.w; d = smin(d, e, .008f); }
    // feet: a flat shoe under each leg
    for (float fz : {.288f, -.318f}) { float qx = std::fabs(z-fz) - .040f, qy = std::fabs(y-.010f) - .010f; float e = std::sqrt(sq(std::max(qx,0.f)) + sq(std::max(qy,0.f))) + std::min(std::max(qx,qy),0.f) - .003f; d = smin(d, e, .010f); }
    return d;
}
static float sideField(const Vec3& p) { return std::max(sdExtrude(profile(p.z, p.y), p.x, .017f, .0065f), -p.y); }   // stands flat on the ground
static TriMesh sideMesh;
static double sideVolume = 0;

// ---- slats ---------------------------------------------------------------
struct Slat { Vec3 o, n, t; Vec3 h; };            // centre, out normal, across direction, half size (len, thick, width)
static std::vector<Slat> slats;
static void slatLayout() {
    slats.clear();
    // the seat keeps its depth: fewer slats are wider boards
    float pitch = .360f/(seatSlats - 1), hw = std::min(.075f, pitch*.5f - .011f);
    for (int i = 0; i < seatSlats; ++i) { float z = .212f - i*pitch, dz = .01f, sl = (railY(z+dz) - railY(z-dz))/(2*dz);
        Vec3 t = normalize(Vec3(0, sl, 1)), n = normalize(Vec3(0, 1, -sl)); slats.push_back({Vec3(0, railY(z) + .015f, z), n, t, Vec3(halfLen, .015f, hw)}); }
    // back slats on the front face of the upright, which leans back about 14 degrees
    Vec3 up = normalize(Vec3(0, .855f-.55f, -.300f+.228f)), n = normalize(cross(up, Vec3(1,0,0)));
    if (n.z < 0) n = n*-1.f;
    for (int i = 0; i < 3; ++i) { float s = .045f + i*.098f; Vec3 base = Vec3(0, .55f, -.228f) + up*s; slats.push_back({base + n*(.019f + .014f), n, up, Vec3(halfLen, .014f, .040f)}); }
}
static Warp slatFrame(const Slat& s) { Vec3 X(1,0,0), Y = s.n, Z = cross(X, Y); return frame(s.o, X, Y, Z); }

static void build() {
    // slats: grain along the bench, each board from its own log
    for (size_t i = 0; i < slats.size(); ++i) { With k; G.paint = wood(kTeak, Vec3(1,0,0), weather, (int)i + 3); G.warp = slatFrame(slats[i]); G.gstep = .02f; addBox(slats[i].h, .006f); }
    // cast sides
    for (int sd = 0; sd < 2; ++sd) {
        With k; G.paint = castIron(kEnamel, chips); G.group = 2;
        TriMesh m = sideMesh; float x = sd ? sideX : -sideX; for (FV& q : m.v) q.p.x += x;
        addTriMesh(m);
    }
    // carriage bolt heads on top of every slat over each side
    for (const Slat& s : slats) for (float x : {-sideX, sideX}) {
        With k; G.paint = galvanized(); Vec3 Z = s.n, X(1,0,0), Y = cross(Z, X);
        G.warp = frame(s.o + s.n*s.h.y + Vec3(x,0,0), X, Y, Z);
        addLathe({{-.0005f,.0092f},{.0015f,.0088f},{.0030f,.0068f},{.0040f,.0036f},{.0044f,0.f}}, lodDiv(18, 8));
    }
}

static void data() {
    // mass from the volumes: hardwood 690 kg/m^3, grey cast iron 7150, a bolt head 20 g
    double wood = 0; for (const Slat& s : slats) wood += 8.0*s.h.x*s.h.y*s.h.z;
    float kg = (float)(wood*690 + 2*sideVolume*7150 + slats.size()*2*.02);
    mass(kg); sound("wood");
    // one box per slat group, one per side
    Vec3 seatLo(1e9f,1e9f,1e9f), seatHi = seatLo*-1.f;
    for (int i = 0; i < seatSlats; ++i) { Vec3 e(0, .02f, slats[i].h.z + .006f); seatLo = minV(seatLo, slats[i].o - e); seatHi = maxV(seatHi, slats[i].o + e); }
    collideBox("wood", (seatLo+seatHi)*.5f, Vec3(halfLen, (seatHi.y-seatLo.y)*.5f, (seatHi.z-seatLo.z)*.5f));
    { const Slat &a = slats[seatSlats], &b = slats[seatSlats + 2]; Vec3 c = (a.o+b.o)*.5f; float half = length(b.o-a.o)*.5f + a.h.z;
      collideBox("wood", c, Vec3(halfLen, a.h.y, half), quatFromBasis(Vec3(1,0,0), a.n, cross(Vec3(1,0,0), a.n))); }
    Vec3 lo, hi; sideMesh.bounds(lo, hi);
    for (float x : {-sideX, sideX}) collideBox("metal", Vec3(x, (lo.y+hi.y)*.5f, (lo.z+hi.z)*.5f), Vec3(hi.x, (hi.y-lo.y)*.5f, (hi.z-lo.z)*.5f));
    // a place to sit per 62 cm: stand in front, back to the bench, sit down onto the seat socket
    int seats = std::max(1, std::min(5, (int)std::floor(2*halfLen/.62f + .5f))); float step = 2*halfLen/seats;
    for (int i = 0; i < seats; ++i) { float x = -halfLen + step*(i + .5f); std::string nm = "seat_" + std::to_string(i); socket(nm, "seat", Vec3(x, railY(.03f) + .030f, .03f)); action("sit", Vec3(x, 0, .56f), Vec3(0,0,1), .30f, nm); }
}

static void setup() {
    halfLen = param("length", 1.86f, 1.2f, 2.4f, "длина") * .5f; sideX = halfLen - .13f;
    seatSlats = iparam("seat_slats", 5, 3, 7, "реек в сиденье");
    weather = param("weather", .55f, 0, 1, "выветривание дерева"); chips = param("chips", .9f, 0, 1, "сколы краски");
    sideLayout(); slatLayout();
    double t0 = forge::now();
    profile.build(side2, -.385f, -.012f, .355f, .90f, .001f);
    double tp = forge::now()-t0;
    TriMesh m; surfaceNets(sideField, Vec3(-.03f,-.004f,-.37f), Vec3(.03f,.89f,.34f), .0035f, m);
    DecOpt d; d.err = .00025f; d.maxEdge = .03f; Field f = sideField; decimate(&f, m, d);
    sideMesh = m; sideVolume = m.volume();
    MeshStats st = meshStats(m);
    printf("[park_bench] cast side: profile %.2fs, %zu tris, open %zu, euler %d, volume %.2f l, %.2fs\n", tp, st.tris, st.openEdges, st.euler, sideVolume*1000, forge::now()-t0);
}

static Recipe parkBench() {
    Recipe r; r.name = "park_bench"; r.setup = setup; r.build = build; r.data = data;
    r.ao.radius = [](const Piece&) { return .22f; };
    r.atlases = {{2048, 1024, "tex_park_bench", "park_bench"}};
    r.meshFile = "park_bench.mesh"; r.partNames = {"bench"};
    r.view.title = "forge: park bench";
    return r;
}
FORGE_MAIN(parkBench)
