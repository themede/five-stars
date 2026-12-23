#include "CarLattice.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <sstream>

namespace pm {

// Beam damping in a car stops at 0.5 m/s of closing speed (Soft.h): enough
// to settle the body on its wheels, nothing to speak of in a crash.
static const float kCarDampCap = 0.5f;
// Sub steps a car asks for (Soft.h): its crash loads need them.
static const int kCarSubsteps = 12;
// What is left of a bay crushed solid: a folded box column bottoms out at a
// fifth to a quarter of its length.
static const float kFolded = 0.22f;

Vec3 CarDims::chassisInertia() const {
    const float W = width, H = height, L = length;
    return Vec3(mass * (H * H + L * L) / 12.0f, mass * (W * W + L * L) / 12.0f,
                mass * (W * W + H * H) / 12.0f * rollInertiaScale);
}

int CarLattice::groupOf(const char* kind) const {
    for (size_t i = 0; i < groups.size(); ++i)
        if (groups[i].kind == kind) return (int)i;
    return -1;
}

void latticeMass(const SoftBody& b, float& mass, Vec3& cg, Vec3& inertia) {
    double m = 0.0, sx = 0.0, sy = 0.0, sz = 0.0;
    for (size_t i = 0; i < b.x.size(); ++i) {
        m += b.nmass[i];
        sx += b.nmass[i] * b.x[i].x; sy += b.nmass[i] * b.x[i].y; sz += b.nmass[i] * b.x[i].z;
    }
    mass = (float)m;
    cg = m > 0.0 ? Vec3((float)(sx / m), (float)(sy / m), (float)(sz / m)) : Vec3();
    double ix = 0.0, iy = 0.0, iz = 0.0;
    for (size_t i = 0; i < b.x.size(); ++i) {
        const Vec3 r = b.x[i] - cg;
        ix += b.nmass[i] * (r.y * r.y + r.z * r.z);
        iy += b.nmass[i] * (r.x * r.x + r.z * r.z);
        iz += b.nmass[i] * (r.x * r.x + r.y * r.y);
    }
    inertia = Vec3((float)ix, (float)iy, (float)iz);
}

// =============================================================== building ==
namespace {

// Ring slots. Front rings: lower rails, upper rails (aprons), and on the
// first ring the bumper's middle, on the second the radiator top. Cabin and
// rear rings: sills, inner floor, tunnel, belt line, roof rails, roof middle,
// the inside of the car (seats, dash, tank, driveline: mass, not structure)
// and on the firewall ring the middle of the bulkhead.
enum Slot {
    sLR, sRR, sLU, sRU, sMid,
    sLS, sRS, sLF, sRF, sFC, sLB, sRB, sLT, sRT, sRC, sBH, sIn, sIL, sIR,
    sCount
};

struct Ring {
    float z = 0.0f;
    bool  cabin = false;
    int   n[sCount];
    Ring() { for (int& k : n) k = -1; }
};

struct NodeDef {
    Vec3 p;
    float w;          // fitted node: share weight; fixed node: kg
    bool fit;
    int g;
    uint32_t f;
    float r;
    float span = 2.5f;   // a fitted node stays within [share/span, share*span]
};

struct TriDef { int a, b, c, g; uint8_t mat; };
struct FoldDef { int p, a, b, c; float gap, yield; int g; };

struct ZY { float z, y; };   // a point of a profile along the car

struct Build {
    const CarDims& d;
    CarLattice& lat;
    std::vector<NodeDef> nodes;
    std::vector<BeamSpec> beams;
    std::vector<TriDef> tris;
    std::vector<FoldDef> folds;
    float fs = 1.0f;          // structure strength scale: the car's mass over the hatch's

    Build(const CarDims& dd, CarLattice& l) : d(dd), lat(l) {}

    int group(const char* name, const char* kind) {
        lat.groups.push_back({ name, kind });
        return (int)lat.groups.size() - 1;
    }
    int node(const Vec3& p, float w, bool fit, int g, uint32_t f = NodeSurface, float r = 0.03f, float span = 2.5f) {
        nodes.push_back({ p, w, fit, g, f, r, span });
        return (int)nodes.size() - 1;
    }
    float len(int a, int b) const { return length(nodes[(size_t)b].p - nodes[(size_t)a].p); }
    int beam(int a, int b, BeamKind k, float stiff, float yc, int g, float brk = 0.0f,
             float harden = 0.3f, float damp = 400.0f) {
        if (a < 0 || b < 0 || a == b) return -1;
        BeamSpec s;
        s.a = a; s.b = b; s.kind = k; s.k = stiff; s.c = damp;
        s.yieldC = yc; s.yieldT = yc * 1.5f; s.harden = harden; s.breakStrain = brk; s.group = g;
        beams.push_back(s);
        return (int)beams.size() - 1;
    }
    // Pushes back only once a has closed on b along the car to `gap`: what
    // keeps a crushed front end from passing through the engine, and the
    // engine through the bulkhead, without holding them together. The pair
    // may sit apart across the car (an engine corner and the middle of the
    // bulkhead), so the limit is the distance they would have with only the
    // gap left along Z, not the gap itself, which they would never reach.
    int stop(int a, int b, float gap, int g) {
        if (a < 0 || b < 0) return -1;
        const float L = len(a, b);
        const float dz = std::fabs(nodes[(size_t)b].p.z - nodes[(size_t)a].p.z);
        const float touch = std::sqrt(std::max(L * L - dz * dz + gap * gap, gap * gap));
        BeamSpec s;
        s.a = a; s.b = b; s.kind = BeamKind::Limit; s.k = 3.0e7f; s.c = 30.0f;
        s.lmin = clampf(touch / std::max(L, 1.0e-3f), 0.02f, 0.98f);
        s.lmax = 1000.0f;
        s.group = g;
        beams.push_back(s);
        return (int)beams.size() - 1;
    }
    int support(int a, int b, int g) {
        if (a < 0 || b < 0) return -1;
        BeamSpec s;
        s.a = a; s.b = b; s.kind = BeamKind::Support; s.k = 1.0e7f; s.c = 30.0f; s.group = g;
        beams.push_back(s);
        return (int)beams.size() - 1;
    }
    void tri(int a, int b, int c, int g, uint8_t mat) {
        if (a < 0 || b < 0 || c < 0 || a == b || b == c || a == c) return;
        tris.push_back({ a, b, c, g, mat });
    }
    void quad(int a, int b, int c, int e, int g, uint8_t mat) { tri(a, b, c, g, mat); tri(a, c, e, g, mat); }

    // Yield forces for the beams of one bay, so that together they give way
    // at `force` along the car: each takes its share, divided by how far it
    // leans from the car's axis (a diagonal at 45 degrees must yield at 1.4x
    // its share to push back its share along Z).
    void bay(const std::vector<int>& ids, const std::vector<float>& share, float force) {
        float total = 0.0f;
        for (float s : share) total += s;
        for (size_t k = 0; k < ids.size(); ++k) {
            if (ids[k] < 0) continue;
            BeamSpec& s = beams[(size_t)ids[k]];
            const Vec3 dd = nodes[(size_t)s.b].p - nodes[(size_t)s.a].p;
            const float c = std::max(std::fabs(dd.z) / std::max(length(dd), 1.0e-4f), 0.25f);
            s.yieldC = force * share[k] / total / c;
            s.yieldT = s.yieldC * 1.5f;
        }
    }
};

float lerpProfile(const std::vector<ZY>& pts, float z) {
    // pts sorted by decreasing z (front to back)
    if (z >= pts.front().z) return pts.front().y;
    for (size_t i = 1; i < pts.size(); ++i)
        if (z >= pts[i].z) {
            const float t = (pts[i - 1].z - z) / std::max(pts[i - 1].z - pts[i].z, 1.0e-4f);
            return lerpf(pts[i - 1].y, pts[i].y, t);
        }
    return pts.back().y;
}

// The masses of the fitted nodes, such that the whole car weighs `total`,
// has its centre of mass on the origin and the chassis's three inertias about
// it. All six conditions are linear in the masses. Each fitted node's mass is
// its share of the body's budget times a smooth positive field over the car,
//
//     m_i = share_i * exp(c . (1, z, y, y^2 + z^2, x^2 + z^2, x^2 + y^2)),
//
// which is the spread closest to the shares (in the sense of relative
// entropy) that meets the conditions. Close nodes get close factors, so no
// node ends up many times its neighbour, as clipped per-node fits do. The six
// numbers c minimise a convex function whose slope is the conditions' miss:
// Newton's method with a backtracking line search. The shares must already
// be near (the field is there to correct, not to invent): `span` is a guard,
// a fitted node never goes beyond [share/span, share*span]. `miss` gets each
// condition's miss (mass and inertias as a share of their target, the centre
// of mass in metres).
float fitMasses(std::vector<NodeDef>& nodes, float total, const Vec3& target, float* miss) {
    double fixed = 0.0, weights = 0.0;
    for (const NodeDef& n : nodes) {
        if (n.fit) weights += n.w;
        else fixed += n.w;
    }
    const double budget = std::max((double)total - fixed, (double)total * 0.2);
    const size_t N = nodes.size();
    std::vector<double> base(N), cap(N), m(N);
    std::vector<std::array<double, 6>> a(N);
    const double c[6] = { total, 0.0, 0.0, target.x, target.y, target.z };
    const double scale[6] = { total, 0.05 * total, 0.05 * total, target.x, target.y, target.z };
    for (size_t i = 0; i < N; ++i) {
        const NodeDef& n = nodes[i];
        base[i] = n.fit ? n.w * budget / weights : n.w;
        cap[i] = std::log((double)std::max(n.span, 1.0f));
        const double x = n.p.x, y = n.p.y, z = n.p.z;
        const double row[6] = { 1.0, z, y, y * y + z * z, x * x + z * z, x * x + y * y };
        for (int k = 0; k < 6; ++k) a[i][(size_t)k] = row[k] / scale[k];
    }
    // The function Newton minimises: sum of the fitted masses minus the
    // multipliers against what the conditions want of them.
    auto evaluate = [&](const double* lam, double* F, double H[6][6]) {
        for (int k = 0; k < 6; ++k) F[k] = -c[k] / scale[k];
        if (H) for (int r = 0; r < 6; ++r) for (int k = 0; k < 6; ++k) H[r][k] = 0.0;
        double g = 0.0;
        for (size_t i = 0; i < N; ++i) {
            double mi = base[i];
            bool free = false;
            if (nodes[i].fit) {
                double s = 0.0;
                for (int k = 0; k < 6; ++k) s += a[i][(size_t)k] * lam[k];
                free = s > -cap[i] && s < cap[i];
                const double sc = std::max(-cap[i], std::min(cap[i], s));
                mi = base[i] * std::exp(sc);
                // past the guard the mass is held and the function goes on
                // as a straight line, so it stays convex
                g += mi * (1.0 + (s - sc));
            }
            m[i] = mi;
            for (int k = 0; k < 6; ++k) F[k] += a[i][(size_t)k] * mi;
            if (H && free)
                for (int r = 0; r < 6; ++r)
                    for (int k = 0; k < 6; ++k) H[r][k] += a[i][(size_t)r] * a[i][(size_t)k] * mi;
        }
        // fixed nodes add constants to the conditions, nothing to minimise
        for (int k = 0; k < 6; ++k) {
            double fixedPart = 0.0;
            for (size_t i = 0; i < N; ++i)
                if (!nodes[i].fit) fixedPart += a[i][(size_t)k] * m[i];
            g -= lam[k] * (c[k] / scale[k] - fixedPart);
        }
        return g;
    };
    auto missOf = [](const double* F) { double s = 0; for (int k = 0; k < 6; ++k) s += F[k] * F[k]; return s; };
    double lam[6] = { 0, 0, 0, 0, 0, 0 }, F[6], H[6][6];
    double g = evaluate(lam, F, H);
    for (int it = 0; it < 100 && missOf(F) > 1.0e-14; ++it) {
        double A[6][7];
        for (int r = 0; r < 6; ++r) {
            for (int k = 0; k < 6; ++k) A[r][k] = H[r][k] + (r == k ? 1.0e-9 : 0.0);
            A[r][6] = -F[r];
        }
        for (int col = 0; col < 6; ++col) {
            int piv = col;
            for (int r = col + 1; r < 6; ++r) if (std::fabs(A[r][col]) > std::fabs(A[piv][col])) piv = r;
            for (int k = 0; k < 7; ++k) std::swap(A[col][k], A[piv][k]);
            for (int r = 0; r < 6; ++r) {
                if (r == col || std::fabs(A[col][col]) < 1.0e-30) continue;
                const double f = A[r][col] / A[col][col];
                for (int k = col; k < 7; ++k) A[r][k] -= f * A[col][k];
            }
        }
        double step[6];
        for (int r = 0; r < 6; ++r) step[r] = std::fabs(A[r][r]) > 1.0e-30 ? A[r][6] / A[r][r] : 0.0;
        double t = 1.0;
        bool better = false;
        for (int ls = 0; ls < 40; ++ls, t *= 0.5) {
            double l2[6], F2[6];
            for (int k = 0; k < 6; ++k) l2[k] = lam[k] + t * step[k];
            const double g2 = evaluate(l2, F2, nullptr);
            if (g2 < g) {
                std::memcpy(lam, l2, sizeof(lam));
                better = true;
                break;
            }
        }
        if (!better) break;
        g = evaluate(lam, F, H);
    }
    evaluate(lam, F, nullptr);
    double worst = 0.0;
    for (int k = 0; k < 6; ++k) {
        const double mk = std::fabs(F[k]) * (k == 1 || k == 2 ? 0.05 : 1.0);
        if (miss) miss[k] = (float)mk;
        worst = std::max(worst, mk);
    }
    for (size_t i = 0; i < N; ++i) nodes[i].w = (float)m[i];
    return (float)worst;
}

} // namespace

void buildCarLattice(const CarDims& d, SoftBody& out, CarLattice& lat) {
    lat = CarLattice();
    Build B(d, lat);
    B.fs = d.mass / 1350.0f;
    const float fs = B.fs;
    const CarProfile& P = d.profile;
    const bool prof = P.set;
    const bool rearSeats = prof ? P.doors >= 4 : d.rearSeats;
    const float W = d.width, H = prof ? P.yRoof : d.height, cl = d.clearance;
    const float y0 = -d.cgHeight;                    // the ground
    auto Y = [&](float h) { return y0 + h; };        // height above the ground -> car y
    const float zF = 0.5f * d.length, zR = -0.5f * d.length;
    const float toRear = d.frontWeight * d.wheelbase, toFront = d.wheelbase - toRear;
    const float zAxF = toFront, zAxR = -toRear;
    const bool frontEngine = d.engine != CarEngine::Mid;

    // ---- groups -------------------------------------------------------------
    const int gBody = B.group("body", "body");
    const int gBumperF = B.group("bumper_f", "bumper_f");
    const int gBumperR = B.group("bumper_r", "bumper_r");
    const int gHood = B.group("hood", "hood");
    const int gRadiator = B.group("radiator", "radiator");
    const int gEngine = B.group("engine", "engine");
    const char* doorNames[4] = { "door_fl", "door_fr", "door_rl", "door_rr" };
    int gDoor[4] = { -1, -1, -1, -1 };
    for (int k = 0; k < (rearSeats ? 4 : 2); ++k) gDoor[k] = B.group(doorNames[k], doorNames[k]);
    const char* wheelNames[4] = { "wheel_fl", "wheel_fr", "wheel_rl", "wheel_rr" };
    int gWheel[4];
    for (int k = 0; k < 4; ++k) lat.wheelGroup[k] = gWheel[k] = B.group(wheelNames[k], wheelNames[k]);
    const int gGlassF = B.group("glass_front", "glass_front");
    const int gGlassR = B.group("glass_rear", "glass_rear");
    const int gGlassL = B.group("glass_side_l", "glass_side_l");
    const int gGlassRt = B.group("glass_side_r", "glass_side_r");

    // ---- heights, profiles --------------------------------------------------
    const bool van = d.shape == CarShape::Van;
    const float yRail = cl + 0.26f;
    const float hoodF = van ? cl + 0.62f : std::max(cl + 0.40f, 0.47f * H);
    const float hoodR = van ? cl + 0.86f : std::max(hoodF + 0.10f, 0.62f * H);
    const float ySill = cl + 0.05f, yFloor = cl + 0.07f, yTunnel = cl + 0.13f;
    const float yBelt = prof ? P.yBelt : (van ? hoodR + 0.10f : std::max(0.66f * H, hoodR + 0.05f));
    // Across: the body's side, a side window's foot and top. A drawn body
    // gives its own; otherwise they follow the width.
    const float sideX = prof ? P.sideX : 0.5f * W - 0.04f;
    const float beltX = prof ? P.beltX : 0.5f * W - 0.04f;

    // Stations: the firewall, the B and C pillars.
    const float zFW = frontEngine ? zAxF - 0.28f : zAxF - 0.12f;
    const float zB = prof ? std::min(P.zDoorR - 0.03f, zFW - 0.60f) : zFW - std::min(1.00f, 0.30f * d.length);
    const float zC = rearSeats ? zB - 0.85f : zB - 0.32f;
    // The top of the cabin along Z: windscreen, roof, rear window or tailgate.
    const float run = van ? (H - yBelt) * 0.55f : (H - yBelt) * 1.75f;
    float zRF = zFW - run, zRR, zDeck, yDeck;
    if (d.shape == CarShape::Hatch) { zRR = zR + 0.38f; zDeck = zR + 0.07f; yDeck = yBelt + 0.06f; }
    else if (van) { zRR = zR + 0.06f; zDeck = zR + 0.02f; yDeck = H - 0.12f; }
    else { zRR = zC - 0.05f; zDeck = zRR - 0.55f; yDeck = yBelt + 0.07f; }
    zRR = std::min(zRR, zRF - 0.30f);
    zDeck = std::min(zDeck, zRR - 0.05f);
    std::vector<ZY> top = { { zFW, yBelt + 0.03f }, { zRF, H }, { zRR, H }, { zDeck, yDeck }, { zR, yDeck - 0.04f } };
    std::vector<ZY> hoodLine;   // a drawn bonnet's middle, nose to cowl
    if (prof) {
        zRF = P.zScreenTop;
        zRR = P.zRearTop;
        zDeck = P.zRearFoot;
        top.clear();
        for (const CarZH& p : P.top) top.push_back({ p.z, p.h });
        for (const CarZH& p : P.hood) hoodLine.push_back({ p.z, p.h });
    }
    // The roof's crown above its rails, by how far up the cabin the top is.
    auto crown = [&](float s) { return 0.03f + 0.02f * s; };

    // ---- rings --------------------------------------------------------------
    std::vector<Ring> rings;
    const int n0 = std::max(4, (int)std::lround((zF - zFW) / 0.13f));
    for (int k = 0; k < n0; ++k) {
        Ring r;
        r.z = zF - (zF - zFW) * (float)k / (float)n0;
        rings.push_back(r);
    }
    const int firstCabin = (int)rings.size();
    auto stations = [&](float a, float b, float step) {
        const int n = std::max(1, (int)std::lround((a - b) / step));
        for (int k = 0; k < n; ++k) {
            Ring r;
            r.cabin = true;
            r.z = a - (a - b) * (float)k / (float)n;
            rings.push_back(r);
        }
    };
    stations(zFW, zB, 0.26f);
    const int ringB = (int)rings.size();
    stations(zB, zC, 0.28f);
    const int ringC = (int)rings.size();
    const float zLast = zR + 0.12f;
    stations(zC, zLast, 0.30f);
    { Ring r; r.cabin = true; r.z = zLast; rings.push_back(r); }
    const int nr = (int)rings.size();

    // Front rings.
    const float xr = 0.30f * W, xu = sideX - 0.03f;
    // The front's upper edge, under the bonnet's side.
    auto hoodEdge = [&](float z) {
        if (prof) return lerpProfile(hoodLine, z) - 0.07f;
        return lerpf(hoodF, hoodR, (zF - z) / (zF - zFW)) - 0.04f;
    };
    for (int k = 0; k < firstCabin; ++k) {
        Ring& r = rings[(size_t)k];
        const float he = hoodEdge(r.z);
        const bool bumper = k == 0;
        const int g = bumper ? gBumperF : gBody;
        // An engine bay is dense: rails and subframe with the suspension on
        // them, aprons with the strut towers, lamps, battery and radiator.
        // Its nodes take a good share, which is also what gives the car its
        // pitch inertia.
        r.n[sLR] = B.node(Vec3(-xr, Y(yRail), r.z), bumper ? 3.5f : 3.0f, true, g, NodeSurface, 0.03f, 4.0f);
        r.n[sRR] = B.node(Vec3(xr, Y(yRail), r.z), bumper ? 3.5f : 3.0f, true, g, NodeSurface, 0.03f, 4.0f);
        r.n[sLU] = B.node(Vec3(-xu, Y(he), r.z), 1.1f, true, gBody);
        r.n[sRU] = B.node(Vec3(xu, Y(he), r.z), 1.1f, true, gBody);
        if (bumper) r.n[sMid] = B.node(Vec3(0.0f, Y(yRail), r.z + 0.04f), 3.5f, true, gBumperF, NodeSurface, 0.03f, 4.0f);
        if (k == 1) r.n[sMid] = B.node(Vec3(0.0f, Y(he), r.z), 2.0f, true, gRadiator, NodeSurface, 0.03f, 4.0f);
    }
    // Cabin and rear rings.
    for (int k = firstCabin; k < nr; ++k) {
        Ring& r = rings[(size_t)k];
        // A drawn roof line is the middle of the roof, the crown; the rails
        // are below it.
        float yt = lerpProfile(top, r.z);
        const float s = clampf((yt - yBelt) / std::max(H - yBelt, 0.05f), 0.0f, 1.0f);
        if (prof) yt -= crown(s);
        const float xt = prof ? lerpf(beltX - 0.04f, P.railX, s) : lerpf(0.5f * W - 0.24f, 0.5f * W - 0.15f, s);
        // Shares: light at the sides (the doors and the wheels are already
        // out there), heavier down the middle. An electric car's battery is
        // the floor between its axles; a van's tall sides and roof carry
        // more of it than a car's.
        const bool pack = d.engine == CarEngine::Electric && r.z < zAxF - 0.15f && r.z > zAxR + 0.15f;
        // ... and its rear drive unit sits low over the rear axle.
        const bool rearMotor = d.engine == CarEngine::Electric && r.z < zAxR + 0.30f;
        const float floorW = pack ? 1.2f : 1.0f, tunnelW = pack ? 3.0f : 1.0f;
        const float lowW = rearMotor ? 3.0f : (pack ? 2.0f : 1.0f);
        const float upW = van ? 1.8f : 1.0f;
        r.n[sLS] = B.node(Vec3(-(sideX - 0.01f), Y(ySill), r.z), 0.8f, true, gBody);
        r.n[sRS] = B.node(Vec3(sideX - 0.01f, Y(ySill), r.z), 0.8f, true, gBody);
        r.n[sLF] = B.node(Vec3(-0.20f * W, Y(yFloor), r.z), 1.3f * floorW, true, gBody, NodeSurface, 0.03f, 4.0f);
        r.n[sRF] = B.node(Vec3(0.20f * W, Y(yFloor), r.z), 1.3f * floorW, true, gBody, NodeSurface, 0.03f, 4.0f);
        r.n[sFC] = B.node(Vec3(0.0f, Y(yTunnel), r.z), 2.0f * tunnelW, true, gBody, NodeSurface, 0.03f, 4.0f);
        r.n[sLB] = B.node(Vec3(-beltX, Y(yBelt), r.z), 0.5f * upW, true, gBody);
        r.n[sRB] = B.node(Vec3(beltX, Y(yBelt), r.z), 0.5f * upW, true, gBody);
        r.n[sLT] = B.node(Vec3(-xt, Y(yt), r.z), 0.5f * upW, true, gBody);
        r.n[sRT] = B.node(Vec3(xt, Y(yt), r.z), 0.5f * upW, true, gBody);
        // Crowned everywhere, windscreen and deck included: a roof middle on
        // the straight line between the roof rails could fold either way.
        r.n[sRC] = B.node(Vec3(0.0f, Y(yt + crown(s)), r.z), 1.4f * upW, true, gBody);
        if (k == firstCabin)
            r.n[sBH] = B.node(Vec3(0.0f, Y(0.5f * (ySill + yBelt) + 0.05f), r.z), 1.5f, true, gBody);
        else {
            // The insides: seats, dash, tank, driveline. Mass, not structure,
            // so the fit may put a lot here - which is where a real car keeps
            // it, and what brings the roll inertia down to the chassis's.
            // High in the middle (dash, console, seat backs), low either side
            // (seat bases, tank, exhaust): the fit can move mass up or down.
            r.n[sIn] = B.node(Vec3(0.0f, Y(yBelt - 0.05f), r.z), 7.0f * (pack ? 0.7f : 1.0f), true, gBody, 0u, 0.03f, 4.0f);
            r.n[sIL] = B.node(Vec3(-0.12f * W, Y(ySill + 0.10f), r.z), 5.0f * lowW, true, gBody, 0u, 0.03f, 4.0f);
            r.n[sIR] = B.node(Vec3(0.12f * W, Y(ySill + 0.10f), r.z), 5.0f * lowW, true, gBody, 0u, 0.03f, 4.0f);
        }
    }

    // ---- crush curve --------------------------------------------------------
    // Front bays give way at a force that grows going back: bumper and crash
    // boxes, rails, rails beside the engine. With a hatch's 1350 kg these put
    // 30 km/h in the bumper, boxes and the first of the rails (16 cm), 60 km/h
    // up to the engine (64 cm), 100 km/h through it into the bulkhead (1.07 m,
    // footwell in 18 cm) (PLAN F4). Heavier cars are stronger in proportion,
    // so they crush about as far. The rails beside the engine get little more
    // than those before it: the folds stacking up (kFolded) stiffen the nose
    // there by themselves.
    // A front engine sits about half a metre behind the bumper (radiator and
    // fans in between), over or ahead of the axle: at 60 km/h the crushed
    // front reaches it and the car stacks up against it.
    const float zEng1 = frontEngine ? std::min(zAxF + 0.55f, zF - 0.45f) : zFW;   // engine front
    const float sEngine = zF - zEng1;
    // The lattice gives about three quarters of these (its bays never all
    // yield together, and with one solver pass a bay is springier than its
    // beams), measured on the hatch at 30 and 60 km/h.
    // A mid-engined car stops in a nose half as long, so that nose is made
    // stiffer for its mass; an electric one has no block filling its nose and
    // can take its time.
    const float nose = d.engine == CarEngine::Mid ? 1.2f : (d.engine == CarEngine::Electric ? 0.85f : 1.0f);
    auto frontForce = [&](float s) {
        if (s < 0.12f) return 240.0e3f * fs;
        if (s < 0.32f) return 470.0e3f * fs * nose;
        if (s < sEngine) return 560.0e3f * fs * nose;
        return 560.0e3f * fs;
    };
    // The cabin holds some 75 g of its own car: an occupant cell stands about
    // twice what the nose does, no more. Three times stronger, a nose
    // crushed solid stopped the floor at 150 g.
    // An electric car's footwell has the battery's frame under it.
    const float footwellForce = (d.engine == CarEngine::Electric ? 660.0e3f : 605.0e3f) * fs;
    const float cabinForce = 1.0e6f * fs;
    const float rearForce = 320.0e3f * fs;

    // ---- front end ----------------------------------------------------------
    const float kFrame = 4.0e7f, kBrace = 2.0e7f, kSkin = 1.0e7f;
    for (int k = 0; k < firstCabin; ++k) {
        const Ring& r = rings[(size_t)k];
        const int gR = k <= 1 ? gRadiator : gBody;
        // Stronger than the bay behind it: a ring that squashes lets the
        // rails tilt instead of crush, and the nose folds at a fraction of
        // its crush force (seen: 90 kN where the bays were set for 150-280).
        const float ringYield = 1.5f * frontForce(zF - r.z);
        B.beam(r.n[sLR], r.n[sLU], BeamKind::Frame, kFrame, ringYield, gBody);
        B.beam(r.n[sRR], r.n[sRU], BeamKind::Frame, kFrame, ringYield, gBody);
        B.beam(r.n[sLR], r.n[sRR], BeamKind::Frame, kFrame, ringYield, k == 0 ? gBumperF : gR);
        B.beam(r.n[sLU], r.n[sRR], BeamKind::Brace, kBrace, ringYield, gR);
        B.beam(r.n[sRU], r.n[sLR], BeamKind::Brace, kBrace, ringYield, gR);
        if (k <= 1) {
            B.beam(r.n[sLU], r.n[sRU], BeamKind::Frame, kFrame, ringYield, gR);
            if (r.n[sMid] >= 0) {
                B.beam(r.n[sMid], k == 0 ? r.n[sLR] : r.n[sLU], BeamKind::Frame, kFrame, ringYield, k == 0 ? gBumperF : gR);
                B.beam(r.n[sMid], k == 0 ? r.n[sRR] : r.n[sRU], BeamKind::Frame, kFrame, ringYield, k == 0 ? gBumperF : gR);
                // On four legs, not a hinge on two: the radiator top down to
                // the rails, the bumper's middle up to the aprons (all its
                // other beams lie in one plane, and it would sag out of it).
                if (k == 1) {
                    B.beam(r.n[sMid], r.n[sLR], BeamKind::Brace, kBrace, ringYield, gR);
                    B.beam(r.n[sMid], r.n[sRR], BeamKind::Brace, kBrace, ringYield, gR);
                } else {   // part of the bumper, and torn off with it
                    B.beam(r.n[sMid], r.n[sLU], BeamKind::Mount, kBrace, ringYield, gBumperF, 0.30f);
                    B.beam(r.n[sMid], r.n[sRU], BeamKind::Mount, kBrace, ringYield, gBumperF, 0.30f);
                }
            }
        }
        if (k + 1 < firstCabin) {
            const Ring& q = rings[(size_t)k + 1];
            const float force = frontForce(zF - 0.5f * (r.z + q.z));
            // The first bay is the crash boxes: Mounts, so a bumper pulled
            // off comes off.
            const BeamKind rail = k == 0 ? BeamKind::Mount : BeamKind::Frame;
            const int gRail = k == 0 ? gBumperF : gBody;
            const float brk = k == 0 ? 0.30f : 0.0f;
            std::vector<int> ids = {
                B.beam(r.n[sLR], q.n[sLR], rail, kFrame, 0, gRail, brk),
                B.beam(r.n[sRR], q.n[sRR], rail, kFrame, 0, gRail, brk),
                B.beam(r.n[sLU], q.n[sLU], BeamKind::Frame, kFrame, 0, gBody),
                B.beam(r.n[sRU], q.n[sRU], BeamKind::Frame, kFrame, 0, gBody),
                B.beam(r.n[sLR], q.n[sLU], BeamKind::Brace, kBrace, 0, gBody),
                B.beam(r.n[sLU], q.n[sLR], BeamKind::Brace, kBrace, 0, gBody),
                B.beam(r.n[sRR], q.n[sRU], BeamKind::Brace, kBrace, 0, gBody),
                B.beam(r.n[sRU], q.n[sRR], BeamKind::Brace, kBrace, 0, gBody),
                B.beam(r.n[sLR], q.n[sRR], BeamKind::Brace, kBrace, 0, gBody),
                B.beam(r.n[sRR], q.n[sLR], BeamKind::Brace, kBrace, 0, gBody),
            };
            if (k == 0 && r.n[sMid] >= 0) {
                ids.push_back(B.beam(r.n[sMid], q.n[sLR], BeamKind::Mount, kFrame, 0, gBumperF, 0.30f));
                ids.push_back(B.beam(r.n[sMid], q.n[sRR], BeamKind::Mount, kFrame, 0, gBumperF, 0.30f));
                // The radiator top's own beams all lie in its ring: this one
                // holds it fore and aft, or it swings there for seconds.
                if (q.n[sMid] >= 0) ids.push_back(B.beam(r.n[sMid], q.n[sMid], BeamKind::Mount, kBrace, 0, gBumperF, 0.30f));
            }
            // The diagonals are what keeps a bay from shearing (the wall's
            // friction and the car pitching over its nose push across it):
            // given a good share, so the bay crushes along the car before
            // it folds.
            // The aprons hold their own: weaker than this, they and the
            // bulkhead behind them give way before the rails do, and a nose
            // that hits a corner is left leaning back over its rails.
            std::vector<float> share = { 2.7f, 2.7f, 1.35f, 1.35f, 0.8f, 0.8f, 0.8f, 0.8f, 0.8f, 0.8f };
            while (ids.size() > share.size()) share.push_back(share.size() < 12 ? 0.5f : 0.3f);
            B.bay(ids, share, force);
            B.quad(r.n[sLR], q.n[sLR], q.n[sLU], r.n[sLU], gBody, 0);
            B.quad(r.n[sRR], r.n[sRU], q.n[sRU], q.n[sRR], gBody, 0);
        }
    }
    B.quad(rings[0].n[sLR], rings[0].n[sLU], rings[0].n[sRU], rings[0].n[sRR], gBumperF, 2);
    // The four rails are box sections, not rods on ball joints: they fold
    // along themselves, whatever hits them from which side (SoftFold). The
    // sideways strength is a rail's plastic moment, some 7 kN m, over half a
    // bay of 13 cm.
    for (int k = 0; k + 1 < firstCabin; ++k) {
        const Ring& r = rings[(size_t)k];
        const Ring& q = rings[(size_t)k + 1];
        const float ry = 100.0e3f * fs, uy = 80.0e3f * fs, gap = kFolded * (r.z - q.z);
        B.folds.push_back({ r.n[sLR], q.n[sLR], q.n[sLU], q.n[sRR], gap, ry, gBody });
        B.folds.push_back({ r.n[sRR], q.n[sRR], q.n[sRU], q.n[sLR], gap, ry, gBody });
        B.folds.push_back({ r.n[sLU], q.n[sLU], q.n[sLR], q.n[sRU], gap, uy, gBody });
        B.folds.push_back({ r.n[sRU], q.n[sRU], q.n[sRR], q.n[sLU], gap, uy, gBody });
    }
    // The last front ring into the firewall ring: rails into the floor,
    // aprons into the A pillars.
    {
        const Ring& r = rings[(size_t)firstCabin - 1];
        const Ring& q = rings[(size_t)firstCabin];
        const float force = frontForce(zF - 0.5f * (r.z + q.z));
        std::vector<int> ids = {
            B.beam(r.n[sLR], q.n[sLF], BeamKind::Frame, kFrame, 0, gBody),
            B.beam(r.n[sRR], q.n[sRF], BeamKind::Frame, kFrame, 0, gBody),
            B.beam(r.n[sLR], q.n[sLS], BeamKind::Frame, kFrame, 0, gBody),
            B.beam(r.n[sRR], q.n[sRS], BeamKind::Frame, kFrame, 0, gBody),
            B.beam(r.n[sLU], q.n[sLB], BeamKind::Frame, kFrame, 0, gBody),
            B.beam(r.n[sRU], q.n[sRB], BeamKind::Frame, kFrame, 0, gBody),
            B.beam(r.n[sLU], q.n[sLT], BeamKind::Frame, kFrame, 0, gBody),
            B.beam(r.n[sRU], q.n[sRT], BeamKind::Frame, kFrame, 0, gBody),
            B.beam(r.n[sLR], q.n[sLB], BeamKind::Brace, kBrace, 0, gBody),
            B.beam(r.n[sRR], q.n[sRB], BeamKind::Brace, kBrace, 0, gBody),
            B.beam(r.n[sLU], q.n[sLS], BeamKind::Brace, kBrace, 0, gBody),
            B.beam(r.n[sRU], q.n[sRS], BeamKind::Brace, kBrace, 0, gBody),
            B.beam(r.n[sLR], q.n[sBH], BeamKind::Brace, kBrace, 0, gBody),
            B.beam(r.n[sRR], q.n[sBH], BeamKind::Brace, kBrace, 0, gBody),
        };
        B.bay(ids, { 2.0f, 2.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.4f, 0.4f, 0.35f, 0.35f, 0.35f, 0.35f, 0.4f, 0.4f }, force);
        B.quad(r.n[sLR], q.n[sLS], q.n[sLB], r.n[sLU], gBody, 0);
        B.quad(r.n[sRR], r.n[sRU], q.n[sRB], q.n[sRS], gBody, 0);
    }

    // ---- cabin and rear -----------------------------------------------------
    auto doorBay = [&](int k) {   // a side bay that is a door opening
        return (k >= firstCabin && k < ringB) || (rearSeats && k >= ringB && k < ringC);
    };
    for (int k = firstCabin; k < nr; ++k) {
        const Ring& r = rings[(size_t)k];
        const bool end = k == firstCabin || k == nr - 1;
        const bool pillar = end || k == ringB || k == ringC;
        const float bayF = k < ringC ? (k == firstCabin ? footwellForce : cabinForce) : rearForce;
        const float ringYield = std::max(0.5f * bayF, 80.0e3f * fs);
        const int ring[10] = { sLS, sLF, sFC, sRF, sRS, sRB, sRT, sRC, sLT, sLB };
        for (int s = 0; s < 10; ++s) {
            const int a = r.n[ring[s]], b = r.n[ring[(s + 1) % 10]];
            B.beam(a, b, BeamKind::Frame, kFrame, ringYield, gBody);
        }
        B.beam(r.n[sLT], r.n[sRT], BeamKind::Frame, kFrame, ringYield, gBody);    // roof bow
        // ... and its knees, down to the sills. A roof middle held only by
        // the rails beside it is a crowned membrane, a few centimetres of
        // arch over a metre and more of a van's roof, and it bounces on that
        // for seconds. Behind the cabin the deck sits at the belt line and
        // every beam of the top nodes lies flat: with nothing below them
        // they buzz up and down (seen: 3 cm at 60 Hz, for good).
        const bool flatTop = B.nodes[(size_t)r.n[sLT]].p.y - B.nodes[(size_t)r.n[sLB]].p.y < 0.15f;
        {
            B.beam(r.n[sRC], r.n[sLS], BeamKind::Brace, kBrace, ringYield, gBody);
            B.beam(r.n[sRC], r.n[sRS], BeamKind::Brace, kBrace, ringYield, gBody);
        }
        if (flatTop) {
            B.beam(r.n[sLT], r.n[sLS], BeamKind::Brace, kBrace, ringYield, gBody);
            B.beam(r.n[sRT], r.n[sRS], BeamKind::Brace, kBrace, ringYield, gBody);
        }
        B.beam(r.n[sLS], r.n[sFC], BeamKind::Brace, kBrace, ringYield, gBody);
        B.beam(r.n[sRS], r.n[sFC], BeamKind::Brace, kBrace, ringYield, gBody);
        // Belt line down to the floor beside the tunnel, on every ring: all
        // the other beams of a belt node lie in the side, and a van's tall
        // flat side with a wheel hung on it swung in and out at 6 Hz.
        B.beam(r.n[sLB], r.n[sLF], BeamKind::Brace, kBrace, ringYield, gBody);
        B.beam(r.n[sRB], r.n[sRF], BeamKind::Brace, kBrace, ringYield, gBody);
        if (pillar) {
            B.beam(r.n[sLB], r.n[sRB], BeamKind::Frame, kFrame, ringYield, gBody);
            B.beam(r.n[sLT], r.n[sLB], BeamKind::Frame, kFrame, ringYield, gBody);
        }
        if (end) {
            B.beam(r.n[sLS], r.n[sRB], BeamKind::Brace, kBrace, ringYield, gBody);
            B.beam(r.n[sRS], r.n[sLB], BeamKind::Brace, kBrace, ringYield, gBody);
            B.beam(r.n[sLB], r.n[sRT], BeamKind::Brace, kBrace, ringYield, gBody);
            B.beam(r.n[sRB], r.n[sLT], BeamKind::Brace, kBrace, ringYield, gBody);
        }
        if (r.n[sBH] >= 0) {
            const int around[6] = { sLS, sRS, sLB, sRB, sFC, sRC };
            for (int s : around) B.beam(r.n[sBH], r.n[s], BeamKind::Frame, kFrame, ringYield, gBody);
        }
        if (r.n[sIn] >= 0) {
            B.beam(r.n[sIn], r.n[sLF], BeamKind::Brace, kBrace, ringYield, gBody);
            B.beam(r.n[sIn], r.n[sRF], BeamKind::Brace, kBrace, ringYield, gBody);
            B.beam(r.n[sIn], r.n[sFC], BeamKind::Brace, kBrace, ringYield, gBody);
            B.beam(r.n[sIL], r.n[sLF], BeamKind::Brace, kBrace, ringYield, gBody);
            B.beam(r.n[sIL], r.n[sFC], BeamKind::Brace, kBrace, ringYield, gBody);
            B.beam(r.n[sIL], r.n[sIn], BeamKind::Brace, kBrace, ringYield, gBody);
            B.beam(r.n[sIR], r.n[sRF], BeamKind::Brace, kBrace, ringYield, gBody);
            B.beam(r.n[sIR], r.n[sFC], BeamKind::Brace, kBrace, ringYield, gBody);
            B.beam(r.n[sIR], r.n[sIn], BeamKind::Brace, kBrace, ringYield, gBody);
        }
        if (k + 1 >= nr) continue;
        const Ring& q = rings[(size_t)k + 1];
        const float force = k == firstCabin ? footwellForce : (k < ringC ? cabinForce : rearForce);
        const BeamKind F = BeamKind::Frame, Br = BeamKind::Brace;
        std::vector<int> ids;
        std::vector<float> share;
        auto add = [&](int a, int b, BeamKind kind, float st, float sh) {
            ids.push_back(B.beam(a, b, kind, st, 0, gBody));
            share.push_back(sh);
        };
        add(r.n[sLS], q.n[sLS], F, kFrame, 2.0f);  add(r.n[sRS], q.n[sRS], F, kFrame, 2.0f);
        add(r.n[sLF], q.n[sLF], F, kFrame, 1.0f);  add(r.n[sRF], q.n[sRF], F, kFrame, 1.0f);
        add(r.n[sFC], q.n[sFC], F, kFrame, 1.5f);
        add(r.n[sLB], q.n[sLB], F, kFrame, 1.5f);  add(r.n[sRB], q.n[sRB], F, kFrame, 1.5f);
        add(r.n[sLT], q.n[sLT], F, kFrame, 1.2f);  add(r.n[sRT], q.n[sRT], F, kFrame, 1.2f);
        add(r.n[sRC], q.n[sRC], BeamKind::Skin, kSkin, 0.5f);
        // shear panels: sides (sill to belt, belt to roof), roof, floor
        add(r.n[sLS], q.n[sLB], Br, kBrace, 0.4f);  add(r.n[sLB], q.n[sLS], Br, kBrace, 0.4f);
        add(r.n[sRS], q.n[sRB], Br, kBrace, 0.4f);  add(r.n[sRB], q.n[sRS], Br, kBrace, 0.4f);
        add(r.n[sLB], q.n[sLT], Br, kBrace, 0.3f);  add(r.n[sLT], q.n[sLB], Br, kBrace, 0.3f);
        add(r.n[sRB], q.n[sRT], Br, kBrace, 0.3f);  add(r.n[sRT], q.n[sRB], Br, kBrace, 0.3f);
        add(r.n[sLT], q.n[sRC], Br, kBrace, 0.3f);  add(r.n[sRC], q.n[sLT], Br, kBrace, 0.3f);
        add(r.n[sRT], q.n[sRC], Br, kBrace, 0.3f);  add(r.n[sRC], q.n[sRT], Br, kBrace, 0.3f);
        add(r.n[sLS], q.n[sLF], Br, kBrace, 0.3f);  add(r.n[sLF], q.n[sLS], Br, kBrace, 0.3f);
        add(r.n[sRS], q.n[sRF], Br, kBrace, 0.3f);  add(r.n[sRF], q.n[sRS], Br, kBrace, 0.3f);
        add(r.n[sLF], q.n[sFC], Br, kBrace, 0.3f);  add(r.n[sFC], q.n[sRF], Br, kBrace, 0.3f);
        add(r.n[sIn] >= 0 ? r.n[sIn] : r.n[sBH], q.n[sIn], BeamKind::Skin, kSkin, 0.15f);
        if (r.n[sBH] >= 0) {
            // The bulkhead's middle: its own ring beams all lie in the
            // firewall's plane, so on those alone it is a drum skin that the
            // rails' braces push in (seen: 10 cm at 30 km/h). Footwell
            // braces back to the next ring make it a wall.
            add(r.n[sBH], q.n[sLF], Br, kBrace, 0.5f);  add(r.n[sBH], q.n[sRF], Br, kBrace, 0.5f);
            add(r.n[sBH], q.n[sLB], Br, kBrace, 0.5f);  add(r.n[sBH], q.n[sRB], Br, kBrace, 0.5f);
        }
        add(r.n[sIL] >= 0 ? r.n[sIL] : r.n[sLF], q.n[sIL], BeamKind::Skin, kSkin, 0.15f);
        add(r.n[sIR] >= 0 ? r.n[sIR] : r.n[sRF], q.n[sIR], BeamKind::Skin, kSkin, 0.15f);
        add(r.n[sFC], q.n[sIn], BeamKind::Skin, kSkin, 0.1f);
        add(r.n[sIn] >= 0 ? r.n[sIn] : r.n[sBH], q.n[sFC], BeamKind::Skin, kSkin, 0.1f);
        // The insides hang on the floor: each also to the next ring's floor
        // and the next to this one's, or the row of them swings fore and aft
        // about the floor line under it.
        if (q.n[sIn] >= 0) {
            add(r.n[sLF], q.n[sIn], BeamKind::Skin, kSkin, 0.1f);
            add(r.n[sRF], q.n[sIn], BeamKind::Skin, kSkin, 0.1f);
            add(r.n[sLF], q.n[sIL], BeamKind::Skin, kSkin, 0.1f);
            add(r.n[sRF], q.n[sIR], BeamKind::Skin, kSkin, 0.1f);
        }
        if (r.n[sIn] >= 0) {
            add(r.n[sIn], q.n[sLF], BeamKind::Skin, kSkin, 0.1f);
            add(r.n[sIn], q.n[sRF], BeamKind::Skin, kSkin, 0.1f);
            add(r.n[sIL], q.n[sLF], BeamKind::Skin, kSkin, 0.1f);
            add(r.n[sIR], q.n[sRF], BeamKind::Skin, kSkin, 0.1f);
        }
        B.bay(ids, share, force);
        // skin: floor, roof (glass where the top slopes), sides where there is no door
        B.quad(r.n[sLS], r.n[sLF], q.n[sLF], q.n[sLS], gBody, 0);
        B.quad(r.n[sLF], r.n[sFC], q.n[sFC], q.n[sLF], gBody, 0);
        B.quad(r.n[sFC], r.n[sRF], q.n[sRF], q.n[sFC], gBody, 0);
        B.quad(r.n[sRF], r.n[sRS], q.n[sRS], q.n[sRF], gBody, 0);
        const float zm = 0.5f * (r.z + q.z);
        const int gTop = zm > zRF ? gGlassF : (zm > zRR ? gBody : (zm > zDeck ? gGlassR : gBody));
        const uint8_t mTop = (gTop == gBody) ? 0 : 1;
        B.quad(r.n[sLT], r.n[sRC], q.n[sRC], q.n[sLT], gTop, mTop);
        B.quad(r.n[sRC], r.n[sRT], q.n[sRT], q.n[sRC], gTop, mTop);
        B.quad(r.n[sLB], r.n[sLT], q.n[sLT], q.n[sLB], gGlassL, 1);
        B.quad(r.n[sRB], q.n[sRB], q.n[sRT], r.n[sRT], gGlassRt, 1);
        if (!doorBay(k)) {
            B.quad(r.n[sLS], q.n[sLS], q.n[sLB], r.n[sLB], gBody, 0);
            B.quad(r.n[sRS], r.n[sRB], q.n[sRB], q.n[sRS], gBody, 0);
        }
    }
    // Rear end: the last ring and the rear bumper.
    {
        const Ring& r = rings[(size_t)nr - 1];
        B.quad(r.n[sLS], r.n[sLB], r.n[sRB], r.n[sRS], gBody, 0);
        const int bl = B.node(Vec3(-xr, Y(yRail), zR), 3.5f, true, gBumperR, NodeSurface, 0.03f, 4.0f);
        const int bc = B.node(Vec3(0.0f, Y(yRail), zR - 0.03f), 2.5f, true, gBumperR, NodeSurface, 0.03f, 4.0f);
        const int br = B.node(Vec3(xr, Y(yRail), zR), 3.5f, true, gBumperR, NodeSurface, 0.03f, 4.0f);
        const float ry = 120.0e3f * fs;
        B.beam(bl, bc, BeamKind::Frame, kFrame, ry, gBumperR);
        B.beam(bc, br, BeamKind::Frame, kFrame, ry, gBumperR);
        std::vector<int> ids = {
            B.beam(bl, r.n[sLS], BeamKind::Mount, kFrame, 0, gBumperR, 0.3f),
            B.beam(bl, r.n[sLF], BeamKind::Mount, kFrame, 0, gBumperR, 0.3f),
            B.beam(br, r.n[sRS], BeamKind::Mount, kFrame, 0, gBumperR, 0.3f),
            B.beam(br, r.n[sRF], BeamKind::Mount, kFrame, 0, gBumperR, 0.3f),
            B.beam(bc, r.n[sFC], BeamKind::Mount, kFrame, 0, gBumperR, 0.3f),
            B.beam(bc, r.n[sLB], BeamKind::Mount, kBrace, 0, gBumperR, 0.3f),   // out of its plane
            B.beam(bc, r.n[sRB], BeamKind::Mount, kBrace, 0, gBumperR, 0.3f),
            B.beam(bl, r.n[sLB], BeamKind::Mount, kBrace, 0, gBumperR, 0.3f),
            B.beam(br, r.n[sRB], BeamKind::Mount, kBrace, 0, gBumperR, 0.3f),
        };
        B.bay(ids, { 2, 2, 2, 2, 1, 0.3f, 0.3f, 0.5f, 0.5f }, ry);
        B.quad(bl, r.n[sLB], r.n[sRB], br, gBumperR, 2);
    }

    // ---- engine -------------------------------------------------------------
    const Ring& fw = rings[(size_t)firstCabin];
    {
        float zE0, zE1, mass;
        const float xe = 0.27f * W / 1.8f;
        if (d.engine == CarEngine::Mid) { zE1 = zC - 0.10f; zE0 = std::max(zAxR - 0.20f, zLast + 0.25f); mass = 150.0f; }
        else if (d.engine == CarEngine::Electric) { zE1 = std::min(zAxF + 0.18f, zF - 0.45f); zE0 = zE1 - 0.36f; mass = 210.0f; }
        else { zE1 = zEng1; zE0 = std::max(zE1 - 0.55f, zFW + 0.10f); mass = 190.0f * std::sqrt(fs); }
        const float eLo = yRail - 0.17f, eHi = yRail + (d.engine == CarEngine::Electric ? 0.12f : 0.30f);
        for (int c = 0; c < 8; ++c) {
            const Vec3 p((c & 1) ? xe : -xe, Y((c & 2) ? eHi : eLo), (c & 4) ? zE1 : zE0);
            lat.engine.push_back(B.node(p, mass / 8.0f, false, gEngine, NodeSurface | NodeEngine, 0.05f));
        }
        for (int a = 0; a < 8; ++a)
            for (int b = a + 1; b < 8; ++b)
                B.beam(lat.engine[(size_t)a], lat.engine[(size_t)b], BeamKind::Frame, 5.0e7f, 0.0f, gEngine);
        // Mounts to the two nearest rail (or floor) nodes on its side.
        for (int c = 0; c < 8; ++c) {
            const int e = lat.engine[(size_t)c];
            const bool left = !(c & 1);
            std::vector<std::pair<float, int>> near;
            for (int k = 0; k < nr; ++k) {
                const Ring& r = rings[(size_t)k];
                const int cand = r.cabin ? r.n[left ? sLF : sRF] : r.n[left ? sLR : sRR];
                if (cand >= 0 && (k > 0)) near.push_back({ B.len(e, cand), cand });
            }
            std::sort(near.begin(), near.end());
            for (int j = 0; j < 2 && j < (int)near.size(); ++j)
                B.beam(e, near[(size_t)j].second, BeamKind::Mount, 1.0e7f, 30.0e3f * fs, gEngine, 0.30f);
        }
        // Slack stops: what is in front of the block, and what is behind it.
        if (frontEngine) {
            const int frontNodes[3] = { rings[0].n[sLR], rings[0].n[sMid], rings[0].n[sRR] };
            for (int fnode : frontNodes)
                for (int c = 4; c < 8; ++c) B.stop(fnode, lat.engine[(size_t)c], 0.10f, gRadiator);
            const int backNodes[3] = { fw.n[sBH], fw.n[sLF], fw.n[sRF] };
            for (int bnode : backNodes)
                for (int c = 0; c < 4; ++c) B.stop(lat.engine[(size_t)c], bnode, 0.03f, gEngine);
        } else {
            const Ring& rc = rings[(size_t)ringC];
            const int wall[3] = { rc.n[sFC], rc.n[sLF], rc.n[sRF] };
            for (int wnode : wall)
                for (int c = 4; c < 8; ++c) B.stop(wnode, lat.engine[(size_t)c], 0.03f, gEngine);
        }
    }

    // ---- hood (on a mid-engine car, the lid of the front boot) --------------
    {
        const float xh = xu - 0.05f;
        std::vector<int> rows[3];
        // On every other front ring from the radiator to the cowl: few
        // enough nodes that each is not too light beside the body's. Fitted
        // like the body, so it weighs what the front end around it does.
        std::vector<int> at;
        for (int k = 1; k < firstCabin - 1; k += 2) at.push_back(k);
        at.push_back(firstCabin - 1);   // the radiator top (latch) and the cowl (hinges) always
        const int nrow = (int)at.size();
        const float each = 2.4f / (float)nrow;   // shares: about 15 kg on a hatch
        for (int i = 0; i < nrow; ++i) {
            const int k = at[(size_t)i];
            const Ring& r = rings[(size_t)k];
            const float th = (float)i / (float)std::max(nrow - 1, 1);
            // A drawn bonnet is measured down its middle; its sides fall away
            // a few centimetres, and the panel sits a centimetre proud.
            const float he = prof ? lerpProfile(hoodLine, r.z) - 0.04f : hoodEdge(r.z) + 0.025f;
            for (int c = 0; c < 3; ++c) {
                const float x = (float)(c - 1) * xh;
                const float y = he + (c == 1 ? (prof ? 0.03f : 0.03f + 0.025f * std::sin(PI * th)) : 0.0f);
                rows[c].push_back(B.node(Vec3(x, Y(y), r.z), each, true, gHood));
            }
        }
        for (int c = 0; c < 3; ++c) lat.hood.insert(lat.hood.end(), rows[c].begin(), rows[c].end());
        std::sort(lat.hood.begin(), lat.hood.end());
        for (int i = 0; i < nrow; ++i) {
            B.beam(rows[0][(size_t)i], rows[1][(size_t)i], BeamKind::Skin, kSkin, 6.0e3f, gHood);
            B.beam(rows[1][(size_t)i], rows[2][(size_t)i], BeamKind::Skin, kSkin, 6.0e3f, gHood);
            // the inner frame across: holds the crown's thrust
            B.beam(rows[0][(size_t)i], rows[2][(size_t)i], BeamKind::Skin, kSkin, 6.0e3f, gHood);
            if (i + 1 < nrow) {
                for (int c = 0; c < 3; ++c)
                    B.beam(rows[c][(size_t)i], rows[c][(size_t)i + 1], BeamKind::Skin, kSkin, 12.0e3f, gHood);
                B.beam(rows[0][(size_t)i], rows[1][(size_t)i + 1], BeamKind::Skin, kSkin, 5.0e3f, gHood);
                B.beam(rows[2][(size_t)i], rows[1][(size_t)i + 1], BeamKind::Skin, kSkin, 5.0e3f, gHood);
                B.quad(rows[0][(size_t)i], rows[1][(size_t)i], rows[1][(size_t)i + 1], rows[0][(size_t)i + 1], gHood, 0);
                B.quad(rows[1][(size_t)i], rows[2][(size_t)i], rows[2][(size_t)i + 1], rows[1][(size_t)i + 1], gHood, 0);
            }
            const Ring& r = rings[(size_t)at[(size_t)i]];
            B.support(rows[0][(size_t)i], r.n[sLU], gHood);
            B.support(rows[2][(size_t)i], r.n[sRU], gHood);
            // ... and held down on them, lightly: a closed bonnet does not lift
            // off its stops in a corner (driven through a slalom it flapped at
            // 3 m/s), and a crash still folds it up - these give at 2 kN and
            // tear at 30%.
            B.beam(rows[0][(size_t)i], r.n[sLU], BeamKind::Skin, kSkin, 2.0e3f, gHood, 0.3f);
            B.beam(rows[2][(size_t)i], r.n[sRU], BeamKind::Skin, kSkin, 2.0e3f, gHood, 0.3f);
        }
        // Hinges at the cowl, latch at the radiator top.
        CarLattice::Hinge h;
        h.group = gHood;
        h.a = fw.n[sLT];
        h.b = fw.n[sRT];
        B.beam(rows[0].back(), fw.n[sLT], BeamKind::Hinge, kFrame, 15.0e3f * fs, gHood, 0.4f);
        B.beam(rows[0].back(), fw.n[sLB], BeamKind::Hinge, kFrame, 15.0e3f * fs, gHood, 0.4f);
        B.beam(rows[2].back(), fw.n[sRT], BeamKind::Hinge, kFrame, 15.0e3f * fs, gHood, 0.4f);
        B.beam(rows[2].back(), fw.n[sRB], BeamKind::Hinge, kFrame, 15.0e3f * fs, gHood, 0.4f);
        B.beam(rows[1].back(), fw.n[sRC], BeamKind::Support, 1.0e7f, 0.0f, gHood);
        const Ring& r1 = rings[(size_t)at.front()];
        h.latch.push_back(B.beam(rows[1].front(), r1.n[sMid], BeamKind::Latch, kFrame, 8.0e3f * fs, gHood, 0.3f));
        h.latch.push_back(B.beam(rows[0].front(), r1.n[sLU], BeamKind::Latch, kFrame, 8.0e3f * fs, gHood, 0.3f));
        h.latch.push_back(B.beam(rows[2].front(), r1.n[sRU], BeamKind::Latch, kFrame, 8.0e3f * fs, gHood, 0.3f));
        lat.hinges.push_back(h);
    }

    // ---- doors --------------------------------------------------------------
    for (int dk = 0; dk < 4; ++dk) {
        if (gDoor[dk] < 0) continue;
        const bool left = (dk & 1) == 0, rear = dk >= 2;
        const float side = left ? -1.0f : 1.0f;
        const Ring& ra = rings[(size_t)(rear ? ringB : firstCabin)];
        const Ring& rb = rings[(size_t)(rear ? ringC : ringB)];
        const int sl = left ? sLS : sRS, bl = left ? sLB : sRB;
        lat.aperture[dk][0] = ra.n[sl]; lat.aperture[dk][1] = ra.n[bl];
        lat.aperture[dk][2] = rb.n[sl]; lat.aperture[dk][3] = rb.n[bl];
        // Outside the body's side, where the skin is drawn: a drawn door is
        // a panel a centimetre or two proud of the side.
        const float x = side * (sideX + (prof ? 0.02f : 0.05f));
        const float each = (rear ? 10.0f : 12.0f) * std::sqrt(fs) / 4.0f;
        const float yl = Y(prof ? P.doorFoot + 0.03f : ySill + 0.12f), yh = Y(yBelt - 0.03f);
        const float za = (prof && !rear) ? std::min(P.zDoorF, ra.z + 0.10f) : ra.z - 0.03f;
        const float zb = rb.z + 0.03f;
        const int fl = B.node(Vec3(x, yl, za), each, false, gDoor[dk]);
        const int fh = B.node(Vec3(x, yh, za), each, false, gDoor[dk]);
        const int rl = B.node(Vec3(x, yl, zb), each, false, gDoor[dk]);
        const int rh = B.node(Vec3(x, yh, zb), each, false, gDoor[dk]);
        const float dy = 25.0e3f * fs;
        B.beam(fl, fh, BeamKind::Skin, kSkin, dy, gDoor[dk]);
        B.beam(rl, rh, BeamKind::Skin, kSkin, dy, gDoor[dk]);
        B.beam(fl, rl, BeamKind::Frame, kFrame, dy, gDoor[dk]);      // side impact beam
        B.beam(fh, rh, BeamKind::Skin, kSkin, dy, gDoor[dk]);
        B.beam(fl, rh, BeamKind::Skin, kSkin, dy, gDoor[dk]);
        B.beam(fh, rl, BeamKind::Skin, kSkin, dy, gDoor[dk]);
        if (left) B.quad(fl, rl, rh, fh, gDoor[dk], 0);
        else B.quad(fl, fh, rh, rl, gDoor[dk], 0);
        CarLattice::Hinge h;
        h.group = gDoor[dk];
        h.a = ra.n[sl]; h.b = ra.n[bl];
        const float hy = 20.0e3f * fs;
        B.beam(fl, ra.n[sl], BeamKind::Hinge, kFrame, hy, gDoor[dk], 0.4f);
        B.beam(fl, ra.n[bl], BeamKind::Hinge, kFrame, hy, gDoor[dk], 0.4f);
        B.beam(fh, ra.n[sl], BeamKind::Hinge, kFrame, hy, gDoor[dk], 0.4f);
        B.beam(fh, ra.n[bl], BeamKind::Hinge, kFrame, hy, gDoor[dk], 0.4f);
        h.latch.push_back(B.beam(rl, rb.n[sl], BeamKind::Latch, kFrame, 10.0e3f * fs, gDoor[dk], 0.25f));
        h.latch.push_back(B.beam(rh, rb.n[bl], BeamKind::Latch, kFrame, 10.0e3f * fs, gDoor[dk], 0.25f));
        lat.hinges.push_back(h);
        // Resting on the body all along: it cannot be pushed into the car.
        for (int k = rear ? ringB : firstCabin; k <= (rear ? ringC : ringB); ++k) {
            const Ring& r = rings[(size_t)k];
            const int nearL = std::fabs(r.z - za) < std::fabs(r.z - zb) ? fl : rl;
            const int nearH = std::fabs(r.z - za) < std::fabs(r.z - zb) ? fh : rh;
            B.support(nearL, r.n[sl], gDoor[dk]);
            B.support(nearH, r.n[bl], gDoor[dk]);
        }
    }

    // ---- wheels -------------------------------------------------------------
    auto nearestRing = [&](float z, bool cabinOnly, bool frontOnly) {
        int best = -1;
        float bd = 1e9f;
        for (int k = 1; k < nr; ++k) {
            if (cabinOnly && !rings[(size_t)k].cabin) continue;
            if (frontOnly && rings[(size_t)k].cabin) continue;
            const float dz = std::fabs(rings[(size_t)k].z - z);
            if (dz < bd) { bd = dz; best = k; }
        }
        return best;
    };
    const float unsprung = std::sqrt(fs);
    for (int wk = 0; wk < 4; ++wk) {
        const bool front = wk < 2, left = (wk & 1) == 0;
        const float side = left ? -1.0f : 1.0f;
        const float zAx = front ? zAxF : zAxR;
        const float track = front ? d.trackFront : d.trackRear;
        const int rTop = front && zAx > zFW ? nearestRing(zAx, false, true) : nearestRing(zAx, true, false);
        const Ring& rt = rings[(size_t)rTop];
        const int strut = rt.cabin ? rt.n[left ? sLB : sRB] : rt.n[left ? sLU : sRU];
        const Ring& ra = rings[(size_t)nearestRing(zAx + 0.28f, false, false)];
        const Ring& rb = rings[(size_t)nearestRing(zAx - 0.28f, false, false)];
        auto low = [&](const Ring& r) { return r.cabin ? r.n[left ? sLS : sRS] : r.n[left ? sLR : sRR]; };
        const int la = low(ra), lb = low(rb);
        for (int pick : { la, lb })   // the arm's pickups
            if (B.nodes[(size_t)pick].fit && !(B.nodes[(size_t)pick].f & NodeStrut)) B.nodes[(size_t)pick].w *= 2.0f;
        const uint32_t fin = NodeHub | (front ? NodeSteer : 0u);
        const int hin = B.node(Vec3(side * (0.5f * track - 0.11f), Y(d.tyreRadius), zAx), 15.0f * unsprung, false,
                               gWheel[wk], fin, 0.05f);
        const int hout = B.node(Vec3(side * 0.5f * track, Y(d.tyreRadius), zAx), 22.0f * unsprung, false,
                                gWheel[wk], NodeHub | NodeSurface | NodeAxle, d.tyreRadius);
        lat.hubIn[wk] = hin;
        lat.hubOut[wk] = hout;
        lat.strut[wk] = strut;
        B.nodes[(size_t)strut].f |= NodeStrut;
        // Across the car from rear strut top to rear strut top: the shelf
        // behind the rear seats. Without it, a hard stop has the heavy hubs
        // pull a tall side wall in: 100 km/h into a wall left both rear wheels
        // leaning in by 8 degrees. Not at the front, which is the crumple
        // zone: a brace there stood up in the crash and stretched the 60 km/h
        // pulse from 108 to 138 ms.
        if (!left && wk >= 2) {
            const int other = lat.strut[wk - 1];
            bool joined = false;
            for (const BeamSpec& bs : B.beams) joined |= (bs.a == other && bs.b == strut) || (bs.a == strut && bs.b == other);
            if (!joined) B.beam(other, strut, BeamKind::Brace, kBrace, 160.0e3f * fs, gBody);
        }
        if (B.nodes[(size_t)strut].fit) B.nodes[(size_t)strut].w *= 5.0f;   // the strut tower
        const float my = 60.0e3f * fs;
        B.beam(hin, hout, BeamKind::Mount, kFrame, 200.0e3f * fs, gWheel[wk]);
        for (int hub : { hin, hout }) {
            B.beam(hub, strut, BeamKind::Mount, 2.0e7f, my, gWheel[wk], 0.2f);
            B.beam(hub, la, BeamKind::Mount, 2.0e7f, my, gWheel[wk], 0.2f);
            B.beam(hub, lb, BeamKind::Mount, 2.0e7f, my, gWheel[wk], 0.2f);
        }
    }

    // ---- named places -------------------------------------------------------
    lat.bulkhead = fw.n[sBH];
    lat.pillarB[0] = rings[(size_t)ringB].n[sLS];
    lat.pillarB[1] = rings[(size_t)ringB].n[sRS];
    lat.front = { rings[0].n[sLR], rings[0].n[sMid], rings[0].n[sRR] };
    for (int k = firstCabin; k <= ringC; ++k) {
        const Ring& r = rings[(size_t)k];
        lat.cabin.push_back(r.n[sLF]);
        lat.cabin.push_back(r.n[sFC]);
        lat.cabin.push_back(r.n[sRF]);
    }

    // ---- glass and lamps (PLAN 3.5) -----------------------------------------
    // A pane's frame is the nodes its triangles stand on; the windscreen is
    // laminated, the rest tempered.
    for (int g : { gGlassF, gGlassR, gGlassL, gGlassRt }) {
        CarLattice::Glass gl;
        gl.group = g;
        gl.laminated = g == gGlassF;
        for (const TriDef& t : B.tris)
            if (t.g == g)
                for (int n : { t.a, t.b, t.c })
                    if (std::find(gl.frame.begin(), gl.frame.end(), n) == gl.frame.end()) gl.frame.push_back(n);
        std::sort(gl.frame.begin(), gl.frame.end());
        if (!gl.frame.empty()) lat.glass.push_back(gl);
    }
    {
        // Each lamp in the skin triangle nearest its lens: head lamps in the
        // nose, tail lamps in the tail.
        const bool drawnLamps = prof && lengthSq(P.headLamp) > 0.0f && lengthSq(P.tailLamp) > 0.0f;
        const Vec3 head = drawnLamps ? P.headLamp : Vec3(0.5f * W - 0.20f, Y(hoodF - 0.10f), zF - 0.05f);
        const Vec3 tail = drawnLamps ? P.tailLamp : Vec3(0.5f * W - 0.15f, Y(yBelt - 0.12f), zR + 0.05f);
        auto nearestTri = [&](const Vec3& p, bool front) {
            int best = -1;
            float bd = 1e30f;
            for (size_t t = 0; t < B.tris.size(); ++t) {
                const TriDef& T = B.tris[t];
                if (T.mat == 1) continue;   // glass
                const std::string& k = lat.groups[(size_t)T.g].kind;
                if (k != "body" && k != (front ? "bumper_f" : "bumper_r")) continue;
                const Vec3 c = (B.nodes[(size_t)T.a].p + B.nodes[(size_t)T.b].p + B.nodes[(size_t)T.c].p) * (1.0f / 3.0f);
                const float dd = lengthSq(c - p);
                if (dd < bd) { bd = dd; best = (int)t; }
            }
            return best;
        };
        const char* ids[4] = { "head_l", "head_r", "tail_l", "tail_r" };
        for (int k = 0; k < 4; ++k) {
            Vec3 p = k < 2 ? head : tail;
            if ((k & 1) == 0) p.x = -p.x;
            CarLattice::Lamp L;
            L.id = ids[k];
            L.tri = nearestTri(p, k < 2);
            if (L.tri >= 0) lat.lamps.push_back(L);
        }
    }

    // ---- masses, then the body ----------------------------------------------
    lat.fitMiss = fitMasses(B.nodes, d.mass, d.chassisInertia(), lat.fitMissEach);
    out.clear();
    for (const NodeDef& n : B.nodes) out.addNode(n.p, n.w, n.r, n.g, n.f);
    out.setGroupCount((int)lat.groups.size());
    for (const BeamSpec& s : B.beams) out.addBeam(s);
    for (const TriDef& t : B.tris) out.addTri(t.a, t.b, t.c, t.g, t.mat);
    for (const FoldDef& f : B.folds) out.addFold(f.p, f.a, f.b, f.c, f.gap, 2.0e7f, f.yield, f.g);
    out.dampCapSpeed = kCarDampCap;
    out.substeps = kCarSubsteps;
    out.finalize();
}

// ================================================================ the file ==
namespace {

const char* flagWords[] = { "surface", "hub", "strut", "steer", "engine", "seat", "axle", "pinned" };

} // namespace

std::string writePhysCar(const SoftBody& b, const CarLattice& lat, const CarDims& d) {
    std::ostringstream o;
    char line[512];
    o << "phys_car 1\n";
    double printed = 0.0;   // the sum of the node masses as they are written
    for (int i = 0; i < b.nodeCount(); ++i) printed += std::round((double)b.nmass[(size_t)i] * 1.0e4) / 1.0e4;
    std::snprintf(line, sizeof(line), "mass %.3f\ncg 0 0 0\nground %.4f\n", printed, (double)-d.cgHeight);
    o << line;
    for (const CarGroup& g : lat.groups) o << "group " << g.name << " " << g.kind << "\n";
    for (int i = 0; i < b.nodeCount(); ++i) {
        std::snprintf(line, sizeof(line), "node %d %.5f %.5f %.5f %.4f %.4f %s", i, (double)b.x[(size_t)i].x,
                      (double)b.x[(size_t)i].y, (double)b.x[(size_t)i].z, (double)b.nmass[(size_t)i],
                      (double)b.radius[(size_t)i], lat.groups[(size_t)b.ngroup[(size_t)i]].name.c_str());
        o << line;
        for (int f = 0; f < 8; ++f)
            if (b.flags[(size_t)i] & (1u << f)) o << " " << flagWords[f];
        o << "\n";
    }
    for (const Beam& bm : b.beams) {
        o << "beam " << bm.a << " " << bm.b << " " << beamKindName(bm.kind);
        if (bm.kind == BeamKind::Limit) {
            std::snprintf(line, sizeof(line), " %.5f %.5f", (double)bm.lmin, (double)bm.lmax);
            o << line;
        }
        std::snprintf(line, sizeof(line), " %.6g %.6g %.6g %.6g %.6g %.6g %s\n",
                      bm.compliance > 0.0f ? 1.0 / (double)bm.compliance : 0.0, (double)bm.damp, (double)bm.yc,
                      (double)bm.yt, (double)bm.harden, (double)bm.brk, lat.groups[(size_t)bm.group].name.c_str());
        o << line;
    }
    for (const SoftFold& f : b.folds) {
        std::snprintf(line, sizeof(line), "fold %d %d %d %d %.5f %.6g %.6g %s\n", f.p, f.a, f.b, f.c, (double)f.gap,
                      f.compliance > 0.0f ? 1.0 / (double)f.compliance : 0.0, (double)f.yield, lat.groups[(size_t)f.group].name.c_str());
        o << line;
    }
    for (const SoftTri& t : b.tris)
        o << "tri " << t.a << " " << t.b << " " << t.c << " " << (int)t.material << " "
          << lat.groups[(size_t)t.group].name << "\n";
    const char* wn[4] = { "fl", "fr", "rl", "rr" };
    for (int k = 0; k < 4; ++k) {
        if (lat.hubOut[k] < 0) continue;
        std::snprintf(line, sizeof(line), "wheel %s hub %d %d strut %d steer %s radius %.4f width %.4f\n", wn[k],
                      lat.hubIn[k], lat.hubOut[k], lat.strut[k], k < 2 ? std::to_string(lat.hubIn[k]).c_str() : "-",
                      (double)d.tyreRadius, (double)d.tyreWidth);
        o << line;
    }
    for (const CarLattice::Hinge& h : lat.hinges) {
        o << "hinge " << lat.groups[(size_t)h.group].name << " " << h.a << " " << h.b << " latch";
        for (int l : h.latch) o << " " << l;
        o << "\n";
    }
    for (const CarLattice::Glass& g : lat.glass) {
        o << "glass " << lat.groups[(size_t)g.group].name << (g.laminated ? " laminated" : " tempered") << " frame";
        for (int n : g.frame) o << " " << n;
        if (!g.part.empty()) o << " part " << g.part;
        o << "\n";
    }
    for (const CarLattice::Lamp& l : lat.lamps) {
        o << "lamp " << l.id << " tri " << l.tri;
        if (!l.part.empty()) o << " part " << l.part;
        o << "\n";
    }
    auto mark = [&](const char* name, const std::vector<int>& ids) {
        o << "mark " << name;
        for (int i : ids) o << " " << i;
        o << "\n";
    };
    mark("bulkhead", { lat.bulkhead });
    mark("pillar_b", { lat.pillarB[0], lat.pillarB[1] });
    mark("front", lat.front);
    mark("cabin", lat.cabin);
    const char* an[4] = { "aperture_fl", "aperture_fr", "aperture_rl", "aperture_rr" };
    for (int k = 0; k < 4; ++k)
        if (lat.aperture[k][0] >= 0)
            mark(an[k], { lat.aperture[k][0], lat.aperture[k][1], lat.aperture[k][2], lat.aperture[k][3] });
    return o.str();
}

bool readPhysCar(const std::string& text, SoftBody& b, CarLattice& lat, std::string& err) {
    lat = CarLattice();
    b.clear();
    std::map<std::string, int> groupIndex;
    std::istringstream in(text);
    std::string line;
    int lineNo = 0;
    std::vector<BeamSpec> beams;
    auto fail = [&](const char* what) {
        err = "line " + std::to_string(lineNo) + ": " + what;
        return false;
    };
    auto groupId = [&](const std::string& name, int& out) {
        auto it = groupIndex.find(name);
        if (it == groupIndex.end()) return false;
        out = it->second;
        return true;
    };
    bool header = false;
    std::vector<std::pair<int, std::vector<std::string>>> tris;
    while (std::getline(in, line)) {
        ++lineNo;
        std::istringstream ls(line);
        std::string w;
        if (!(ls >> w) || w[0] == '#') continue;
        if (w == "phys_car") {
            int v = 0;
            ls >> v;
            if (v != 1) return fail("unknown phys_car version");
            header = true;
        } else if (!header) {
            return fail("no phys_car header");
        } else if (w == "mass" || w == "cg" || w == "ground") {
            // checks for the forge; the nodes carry the mass
        } else if (w == "group") {
            CarGroup g;
            if (!(ls >> g.name >> g.kind)) return fail("group needs a name and a kind");
            groupIndex[g.name] = (int)lat.groups.size();
            lat.groups.push_back(g);
        } else if (w == "node") {
            int id;
            Vec3 p;
            float m, r;
            std::string gname;
            if (!(ls >> id >> p.x >> p.y >> p.z >> m >> r >> gname)) return fail("node needs id x y z kg radius group");
            if (id != b.nodeCount()) return fail("node ids must run 0, 1, 2 ...");
            int g;
            if (!groupId(gname, g)) return fail("node in an unknown group");
            uint32_t f = 0;
            std::string fw;
            while (ls >> fw) {
                bool known = false;
                for (int k = 0; k < 8; ++k)
                    if (fw == flagWords[k]) { f |= 1u << k; known = true; }
                if (!known) return fail("unknown node flag");
            }
            b.addNode(p, m, r, g, f);
        } else if (w == "beam") {
            BeamSpec s;
            std::string kind;
            if (!(ls >> s.a >> s.b >> kind)) return fail("beam needs a b type");
            if (!beamKindFromName(kind.c_str(), s.kind)) return fail("unknown beam type");
            if (s.kind == BeamKind::Limit && !(ls >> s.lmin >> s.lmax)) return fail("limit needs min max");
            std::string gname;
            if (!(ls >> s.k >> s.c >> s.yieldC >> s.yieldT >> s.harden >> s.breakStrain)) return fail("beam numbers");
            if (ls >> gname) { if (!groupId(gname, s.group)) return fail("beam in an unknown group"); }
            if (s.a < 0 || s.b < 0 || s.a >= b.nodeCount() || s.b >= b.nodeCount()) return fail("beam node out of range");
            b.addBeam(s);
        } else if (w == "fold") {
            int p, a, c, e, g;
            float gap, k, yield;
            std::string gname;
            if (!(ls >> p >> a >> c >> e >> gap >> k >> yield >> gname)) return fail("fold needs p a b c gap k yield group");
            if (!groupId(gname, g)) return fail("fold in an unknown group");
            for (int i : { p, a, c, e }) if (i < 0 || i >= b.nodeCount()) return fail("fold node out of range");
            b.addFold(p, a, c, e, gap, k, yield, g);
        } else if (w == "tri") {
            int a, c, e, mat;
            std::string gname;
            if (!(ls >> a >> c >> e >> mat >> gname)) return fail("tri needs a b c material group");
            int g;
            if (!groupId(gname, g)) return fail("tri in an unknown group");
            if (a < 0 || c < 0 || e < 0 || a >= b.nodeCount() || c >= b.nodeCount() || e >= b.nodeCount())
                return fail("tri node out of range");
            b.addTri(a, c, e, g, (uint8_t)mat);
        } else if (w == "wheel") {
            std::string pos, k1, k2, k3, steer, k4, k5;
            int hin, hout, strut;
            float rad, wid;
            if (!(ls >> pos >> k1 >> hin >> hout >> k2 >> strut >> k3 >> steer >> k4 >> rad >> k5 >> wid))
                return fail("wheel <fl|fr|rl|rr> hub <in> <out> strut <n> steer <n|-> radius r width w");
            const char* wn[4] = { "fl", "fr", "rl", "rr" };
            int k = -1;
            for (int j = 0; j < 4; ++j) if (pos == wn[j]) k = j;
            if (k < 0) return fail("unknown wheel");
            lat.hubIn[k] = hin; lat.hubOut[k] = hout; lat.strut[k] = strut;
            lat.wheelGroup[k] = b.ngroup[(size_t)hout];
        } else if (w == "hinge") {
            CarLattice::Hinge h;
            std::string gname, word;
            if (!(ls >> gname >> h.a >> h.b >> word) || word != "latch") return fail("hinge <group> <a> <b> latch <beams>");
            if (!groupId(gname, h.group)) return fail("hinge of an unknown group");
            int l;
            while (ls >> l) h.latch.push_back(l);
            lat.hinges.push_back(h);
        } else if (w == "glass") {
            CarLattice::Glass g;
            std::string gname, type, word;
            if (!(ls >> gname >> type >> word) || word != "frame")
                return fail("glass <group> <laminated|tempered> frame <nodes> [part <name>]");
            if (!groupId(gname, g.group)) return fail("glass of an unknown group");
            if (type == "laminated") g.laminated = true;
            else if (type != "tempered") return fail("glass is laminated or tempered");
            std::string tok;
            while (ls >> tok) {
                if (tok == "part") {
                    if (!(ls >> g.part)) return fail("part needs a name");
                    break;
                }
                char* end = nullptr;
                const long n = std::strtol(tok.c_str(), &end, 10);
                if (!end || *end || n < 0 || n >= b.nodeCount()) return fail("glass frame node out of range");
                g.frame.push_back((int)n);
            }
            lat.glass.push_back(g);
        } else if (w == "lamp") {
            CarLattice::Lamp l;
            std::string word, tok;
            if (!(ls >> l.id >> word >> l.tri) || word != "tri") return fail("lamp <id> tri <triangle> [part <name>]");
            if (l.tri < 0 || l.tri >= (int)b.tris.size()) return fail("lamp triangle out of range");
            if (ls >> tok && (tok != "part" || !(ls >> l.part))) return fail("lamp <id> tri <triangle> [part <name>]");
            lat.lamps.push_back(l);
        } else if (w == "mark") {
            std::string name;
            ls >> name;
            std::vector<int> ids;
            int i;
            while (ls >> i) ids.push_back(i);
            if (name == "bulkhead" && ids.size() == 1) lat.bulkhead = ids[0];
            else if (name == "pillar_b" && ids.size() == 2) { lat.pillarB[0] = ids[0]; lat.pillarB[1] = ids[1]; }
            else if (name == "front") lat.front = ids;
            else if (name == "cabin") lat.cabin = ids;
            else if (name.rfind("aperture_", 0) == 0 && ids.size() == 4) {
                const char* an[4] = { "aperture_fl", "aperture_fr", "aperture_rl", "aperture_rr" };
                for (int k = 0; k < 4; ++k)
                    if (name == an[k]) for (int j = 0; j < 4; ++j) lat.aperture[k][j] = ids[(size_t)j];
            }
        } else {
            return fail("unknown line");
        }
    }
    if (!header) return fail("empty");
    b.setGroupCount(std::max((int)lat.groups.size(), 1));
    for (int i = 0; i < b.nodeCount(); ++i) {
        if (b.flags[(size_t)i] & NodeEngine) lat.engine.push_back(i);
        if (lat.groups[(size_t)b.ngroup[(size_t)i]].kind == "hood") lat.hood.push_back(i);
    }
    b.dampCapSpeed = kCarDampCap;
    b.substeps = kCarSubsteps;
    b.finalize();
    return true;
}

} // namespace pm
