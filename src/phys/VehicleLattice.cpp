// =============================================================================
//  VehicleLattice.cpp - see VehicleLattice.h.
// =============================================================================
#include "VehicleLattice.h"
#include <cstdio>
#include <functional>
#include "CarHybrid.h"      // carDims
#include "LatticeBuild.h"

namespace pm {

// The kind a part's group goes by: the car lattice's own words where it has
// the same thing, so whoever asks for "engine" or "door_fl" gets it on both.
static const char* groupKind(const PartDef& p) {
    switch (p.kind) {
    case PartKind::Frame: return p.parent < 0 ? "body" : p.name.c_str();
    case PartKind::Hood: return "hood";
    case PartKind::Engine: return "engine";
    case PartKind::Radiator: return "radiator";
    case PartKind::BumperFront: return "bumper_f";
    case PartKind::BumperRear: return "bumper_r";
    case PartKind::Windscreen: return "glass_front";
    case PartKind::RearWindow: return "glass_rear";
    case PartKind::SideWindow: return p.side < 0 ? "glass_side_l" : "glass_side_r";
    default: return p.name.c_str();
    }
}

void nameCarParts(const VehicleDef& d, CarLattice& lat) {
    lat.groupOfPart.assign(d.parts.size(), -1);
    for (size_t i = 0; i < d.parts.size(); ++i) lat.groupOfPart[i] = lat.groupOf(groupKind(d.parts[i]));
}

static bool isShell(PartKind k) {
    return k == PartKind::Cabin || k == PartKind::CargoBox || k == PartKind::FlatBed || k == PartKind::Tank ||
           k == PartKind::FrontEnd || k == PartKind::RearEnd;
}
static bool isPanel(PartKind k) {
    return k == PartKind::Door || k == PartKind::SlideDoor || k == PartKind::RollDoor || k == PartKind::Hood ||
           k == PartKind::Trunk || k == PartKind::Tailgate || k == PartKind::Fender || k == PartKind::SideSkirt || k == PartKind::Grille;
}
static bool isBar(PartKind k) {
    return k == PartKind::BumperFront || k == PartKind::BumperRear || k == PartKind::UnderrunBar;
}
// Held on by one side and stood out in the way: light, and the first to go.
static bool isFitting(PartKind k) {
    return k == PartKind::Mirror || k == PartKind::HeadLamp || k == PartKind::TailLamp || k == PartKind::Hitch;
}
// Hung on a car from its def; its generator makes the rest itself.
static bool ownOnCar(PartKind k) {
    return k == PartKind::Door || k == PartKind::Trunk || k == PartKind::Tailgate || k == PartKind::Fender || k == PartKind::Mirror;
}
static bool isGlass(PartKind k) {
    return k == PartKind::Windscreen || k == PartKind::RearWindow || k == PartKind::SideWindow;
}
// A lump of its own only if it is heavy enough beside the frame's nodes.
static bool isBlock(const PartDef& p) {
    if (p.kind == PartKind::Engine || p.kind == PartKind::Gearbox || p.kind == PartKind::Axle || p.kind == PartKind::LandingGear ||
        p.kind == PartKind::FifthWheel) return true;
    return (p.kind == PartKind::Radiator || p.kind == PartKind::Battery || p.kind == PartKind::FuelTank) && p.mass >= 15.0f;
}

Vec3 vehicleInertia(const VehicleDef& d) {
    double M = 0.0;
    Vec3 c;
    for (const PartDef& p : d.parts) { M += p.mass; c += p.center * p.mass; }
    for (int s = 0; s < d.wheelCount(); ++s) { M += d.axles[(size_t)s / 2].wheelMass; c += d.wheelAt(s) * d.axles[(size_t)s / 2].wheelMass; }
    const int hold = d.cargo > 0.0f ? d.cargoPart() : -1;
    if (hold >= 0) { M += d.cargo; c += d.cargoCentre() * d.cargo; }
    if (M <= 0.0) return Vec3();
    c = c / (float)M;
    Vec3 I;
    auto point = [&](const Vec3& at, float m) {
        const Vec3 r = at - c;
        I += Vec3(r.y * r.y + r.z * r.z, r.x * r.x + r.z * r.z, r.x * r.x + r.y * r.y) * m;
    };
    if (hold >= 0) {
        const Vec3 h = d.parts[(size_t)hold].half, s = Vec3(h.x * h.x, h.y * h.y, h.z * h.z) / 3.0f;
        point(d.cargoCentre(), d.cargo);
        I += Vec3(s.y + s.z, s.x + s.z, s.x + s.y) * d.cargo;
    }
    for (const PartDef& p : d.parts) {
        point(p.center, p.mass);
        const Vec3 h = p.half;
        Vec3 s;            // mean square of x, y, z over the part
        if (isShell(p.kind)) {
            // Six plates, by area: a plate's own axis is all at the far face.
            const float a[3] = { h.y * h.z, h.x * h.z, h.x * h.y };
            const float A = a[0] + a[1] + a[2];
            s = Vec3(h.x * h.x * (a[0] + (a[1] + a[2]) / 3.0f), h.y * h.y * (a[1] + (a[0] + a[2]) / 3.0f),
                     h.z * h.z * (a[2] + (a[0] + a[1]) / 3.0f)) / A;
        } else {
            s = Vec3(h.x * h.x, h.y * h.y, h.z * h.z) / 3.0f;
        }
        I += Vec3(s.y + s.z, s.x + s.z, s.x + s.y) * p.mass;
    }
    for (int s = 0; s < d.wheelCount(); ++s) point(d.wheelAt(s), d.axles[(size_t)s / 2].wheelMass);
    return I;
}

namespace {

// Yield stress, Pa.
float metal(PartMaterial m) {
    switch (m) {
    case PartMaterial::HighSteel: return 500.0e6f;
    case PartMaterial::Aluminium: return 200.0e6f;
    case PartMaterial::Iron: return 250.0e6f;
    case PartMaterial::Plastic: case PartMaterial::Fibreglass: case PartMaterial::Wood: return 60.0e6f;
    default: return 300.0e6f;
    }
}

// What a point holds when the def leaves it to the way it is held, N.
float holdOf(const PartJoint& j) {
    if (j.strength > 0.0f) return j.strength;
    switch (j.kind) {
    case HoldKind::Welded: return 120.0e3f;
    case HoldKind::Mounted: return 60.0e3f;
    case HoldKind::Bolted: return 25.0e3f;
    case HoldKind::Glued: return 3.0e3f;
    default: return 12.0e3f;
    }
}

struct FrameRing { float z = 0.0f; int n[4] = { -1, -1, -1, -1 }; };   // left and right below, left and right above

// Shell slots: floor (outer left, over the rails, middle), sides, top.
enum ShellSlot { hFL, hIL, hFC, hIR, hFR, hML, hMR, hTL, hTC, hTR, hEnd, hCount };
struct ShellRing { float z = 0.0f; int n[hCount]; ShellRing() { for (int& k : n) k = -1; } };

struct Generator {
    const VehicleDef& d;
    const Vec3 cg;                             // with what is on board
    const float mass;
    CarLattice& lat;
    Build& B;
    std::vector<std::vector<int>> nodes;       // of each part
    std::vector<std::vector<ShellRing>> shells;
    std::vector<std::vector<FrameRing>> frames;     // [0]: the vehicle's own; a trailer has deeper beams under it

    Generator(const VehicleDef& dd, CarLattice& l, Build& b) : d(dd), cg(dd.totalCg()), mass(dd.totalMass()), lat(l), B(b) {
        nodes.resize(d.parts.size());
        shells.resize(d.parts.size());
        frames.resize(d.parts.size());
    }

    const Vec3& at(int n) const { return B.nodes[(size_t)n].p; }
    int group(size_t i) {
        lat.groupOfPart[i] = B.group(d.parts[i].name.c_str(), groupKind(d.parts[i]));
        return lat.groupOfPart[i];
    }
    // The part itself, or the nearest one above it that has nodes.
    int holder(int i) const {
        while (i >= 0 && nodes[(size_t)i].empty()) i = d.parts[(size_t)i].parent;
        return i;
    }
    static int nearest(const std::vector<NodeDef>& all, const std::vector<int>& of, const Vec3& p) {
        int best = -1;
        float bd = 1e30f;
        for (int n : of) {
            const float dd = lengthSq(all[(size_t)n].p - p);
            if (dd < bd) { bd = dd; best = n; }
        }
        return best;
    }

    std::vector<int> fasten(int c, const std::vector<int>& to, float force, BeamKind kind, float slip, int g) { return B.fasten(c, to, force, kind, slip, g); }

    // p stays on its side of the plane a, b, c, no nearer than `gap`.
    void keepOff(int p, int a, int b, int c, float gap, int g) {
        if (p < 0 || a < 0 || b < 0 || c < 0) return;
        B.folds.push_back({ p, a, b, c, gap, 0.0f, g });
    }

    // Off an upright panel given by its left and right corners below and above:
    // the stop is a triangle and holds little beyond it, so the one on p's side.
    void offWall(int p, int ll, int rl, int lh, int rh, float gap, int g) {
        if (p < 0 || ll < 0 || rl < 0) return;
        if (std::fabs(at(p).x - at(ll).x) < std::fabs(at(p).x - at(rl).x)) keepOff(p, ll, rl, lh, gap, g);
        else keepOff(p, rl, ll, rh, gap, g);
    }

    // Off a shell's end wall, whichever half of it p is level with.
    void offBack(int p, const ShellRing& r, float gap, int g) {
        if (at(p).y < at(r.n[hML]).y) offWall(p, r.n[hFL], r.n[hFR], r.n[hML], r.n[hMR], gap, g);
        else offWall(p, r.n[hML], r.n[hMR], r.n[hTL], r.n[hTR], gap, g);
    }

    // A skin panel, turned to face away from `inside`.
    void face(int a, int b, int c, int e, int g, uint8_t mat, const Vec3& inside) {
        if (a < 0 || b < 0 || c < 0 || e < 0) return;
        const Vec3 mid = (at(a) + at(b) + at(c) + at(e)) * 0.25f;
        if (dot(cross(at(b) - at(a), at(c) - at(a)), mid - inside) >= 0.0f) B.quad(a, b, c, e, g, mat);
        else B.quad(a, e, c, b, g, mat);
    }

    // Places along the vehicle where there has to be a station, thinned to
    // no closer than `least`, with the gaps between filled to `most`.
    static std::vector<float> stations(float front, float back, std::vector<float> want, float least,
                                       const std::function<float(float)>& most) {
        std::sort(want.begin(), want.end(), [](float a, float b) { return a > b; });
        std::vector<float> z = { front };
        for (float w : want)
            if (w < z.back() - least && w > back + least) z.push_back(w);
        z.push_back(back);
        std::vector<float> out;
        for (size_t i = 0; i + 1 < z.size(); ++i) {
            const int n = std::max(1, (int)std::ceil((z[i] - z[i + 1]) / most(0.5f * (z[i] + z[i + 1])) - 0.05f));
            for (int k = 0; k < n; ++k) out.push_back(lerpf(z[i], z[i + 1], (float)k / (float)n));
        }
        out.push_back(back);
        return out;
    }

    // The length station k stands for: its share of the weight.
    static float reachOf(const std::vector<float>& z, size_t k) {
        return 0.5f * ((k ? z[k - 1] - z[k] : 0.0f) + (k + 1 < z.size() ? z[k] - z[k + 1] : 0.0f));
    }

    void buildFrame(size_t i);
    void buildShell(size_t i);
    void buildLoad();
    void buildBlock(size_t i);
    void buildPanel(size_t i);
    void buildBar(size_t i);
    void buildFitting(size_t i);
    void hangOnCar();
    void buildGlass(size_t i);
    void buildWheels();
    void hold(size_t i);
    void keepApart();
    void spreadLumps();
    void outOfPlane();
    void named();
    void build(SoftBody& out);
};

// ------------------------------------------------------------------ frame ----
void Generator::buildFrame(size_t i) {
    const PartDef& p = d.parts[i];
    const int g = group(i);
    std::vector<FrameRing>& frame = frames[i];
    const Vec3 c = d.toBody(p.center);
    const float zF = c.z + p.half.z, zR = c.z - p.half.z, h = 2.0f * p.half.y;
    // A channel rail: web a 36th of its depth thick, flanges a third of it
    // wide. Its plastic moment over its depth is what each chord holds
    // (0.22 m of 500 MPa steel: 84 kN m, 380 kN).
    const float chord = 0.0158f * h * h * metal(p.material) * p.strength;
    const float reach = 0.45f;                 // spring hangers either side of an axle
    std::vector<float> want;
    for (const AxleDef& a : d.axles)
        for (float o : { reach, -reach }) want.push_back(a.z - cg.z + o);
    for (const PartDef& q : d.parts)
        if (q.parent == (int)i)
            for (const Vec3& a : q.joint.at) want.push_back(a.z - cg.z);
    // Ahead of the first axle is what a head-on crash folds: short bays there.
    const float zCrush = d.axles[0].z - cg.z;
    const std::vector<float> zs = stations(zF, zR, want, 0.16f, [&](float z) { return z > zCrush ? 0.24f : 0.60f; });
    const float x = std::max(p.half.x - 0.045f, 0.1f), y0 = c.y - p.half.y + 0.01f, y1 = c.y + p.half.y - 0.01f;
    for (size_t s = 0; s < zs.size(); ++s) {
        const float z = zs[s], w = 0.25f * p.mass * reachOf(zs, s) / (zF - zR);
        FrameRing r;
        r.z = z;
        for (int k = 0; k < 4; ++k)
            r.n[k] = B.node(Vec3(c.x + (k & 1 ? x : -x), k < 2 ? y0 : y1, z), w, true, g, NodeSurface, 0.04f, 2.5f);
        nodes[i].insert(nodes[i].end(), r.n, r.n + 4);
        frame.push_back(r);
    }
    if (i == 0) lat.rails = nodes[0];
    for (size_t k = 0; k < frame.size(); ++k) {
        const FrameRing& r = frame[k];
        // The web and a crossmember.
        B.beam(r.n[0], r.n[2], BeamKind::Frame, kFrame, 0.8f * chord, g);
        B.beam(r.n[1], r.n[3], BeamKind::Frame, kFrame, 0.8f * chord, g);
        B.beam(r.n[0], r.n[1], BeamKind::Frame, kFrame, 0.5f * chord, g);
        B.beam(r.n[2], r.n[3], BeamKind::Frame, kFrame, 0.5f * chord, g);
        B.beam(r.n[0], r.n[3], BeamKind::Brace, kBrace, 0.25f * chord, g);
        B.beam(r.n[1], r.n[2], BeamKind::Brace, kBrace, 0.25f * chord, g);
        if (k + 1 == frame.size()) break;
        const FrameRing& q = frame[k + 1];
        // Rails taper off ahead of the axle, and that is where they go.
        const float zm = 0.5f * (r.z + q.z);
        const float s = (zm > zCrush + 0.3f ? 0.6f : 1.0f) * chord;
        // As stiff as the metal that holds that force: rails bend a good way
        // before they stay bent, and softer they would wag for seconds.
        const float k1 = (p.material == PartMaterial::Aluminium ? 70.0e9f : 210.0e9f) * chord / metal(p.material) / (r.z - q.z);
        for (int j = 0; j < 4; ++j) B.beam(r.n[j], q.n[j], BeamKind::Frame, k1, s, g);
        for (int side = 0; side < 2; ++side) {
            B.beam(r.n[side], q.n[side + 2], BeamKind::Brace, kBrace, 0.35f * s, g);
            B.beam(r.n[side + 2], q.n[side], BeamKind::Brace, kBrace, 0.35f * s, g);
            face(r.n[side], q.n[side], q.n[side + 2], r.n[side + 2], g, 0, Vec3(0.0f, at(r.n[0]).y, zm));
        }
        for (int up = 0; up < 4; up += 2) {
            B.beam(r.n[up], q.n[up + 1], BeamKind::Brace, kBrace, 0.2f * s, g);
            B.beam(r.n[up + 1], q.n[up], BeamKind::Brace, kBrace, 0.2f * s, g);
        }
        const float gap = kFolded * (r.z - q.z), shear = 0.6f * s;
        B.folds.push_back({ r.n[0], q.n[0], q.n[2], q.n[1], gap, shear, g });
        B.folds.push_back({ r.n[1], q.n[1], q.n[3], q.n[0], gap, shear, g });
        B.folds.push_back({ r.n[2], q.n[2], q.n[0], q.n[3], gap, shear, g });
        B.folds.push_back({ r.n[3], q.n[3], q.n[1], q.n[2], gap, shear, g });
    }
    if (i > 0)                                 // welded on, all along
        for (const FrameRing& r : frame)
            for (int k : { 2, 3 }) fasten(r.n[k], nodes[(size_t)holder(p.parent)], holdOf(p.joint), BeamKind::Mount, 0.20f, g);
}

// ----------------------------------------------------------------- shells ----
// Newtons a metre of a shell's section folds at. A cab: UN R29 swings 45 kJ
// at its face and wants room left behind the wheel, so 7 m of section must
// hold a good 200 kN. A box is sheet on posts, a bed a floor on bearers.
static float foldForce(const PartDef& p) {
    float q = 32.0e3f;
    switch (p.kind) {
    case PartKind::CargoBox: q = 20.0e3f; break;
    case PartKind::FlatBed: q = 40.0e3f; break;
    case PartKind::Tank: q = 24.0e3f; break;
    default: break;
    }
    if (p.material == PartMaterial::HighSteel) q *= 1.4f;
    return q * p.strength;
}

void Generator::buildShell(size_t i) {
    const PartDef& p = d.parts[i];
    const int g = group(i);
    const Vec3 c = d.toBody(p.center), h = p.half;
    const float zF = c.z + h.z, zR = c.z - h.z;
    std::vector<float> want;
    float belt = -1e9f;
    for (size_t j = i + 1; j < d.parts.size(); ++j) {
        const PartDef& q = d.parts[j];
        // A door in a side needs a pillar at either edge, a window its sill.
        if (q.parent == (int)i && isPanel(q.kind) && q.half.x < q.half.z && q.side != 0)
            for (float o : { 1.0f, -1.0f }) want.push_back(q.center.z - cg.z + o * q.half.z);
        if (isGlass(q.kind) && (q.parent == (int)i || d.parts[(size_t)q.parent].parent == (int)i))
            belt = std::max(belt, q.center.y - q.half.y - cg.y);
    }
    for (const Vec3& q : p.joint.at) want.push_back(q.z - cg.z);
    const float most = h.z > 1.5f ? 1.05f : 0.55f;
    const std::vector<float> zs = stations(zF, zR, want, 0.20f, [&](float) { return most; });

    const std::vector<FrameRing>& frame = frames[0];
    // A bed: a deck, or a tub with nothing over it, its back the tailgate's.
    const bool low = h.y < 0.35f, open = p.kind == PartKind::FlatBed && !low;
    bool gate = false;
    for (const PartDef& q : d.parts) gate = gate || (q.kind == PartKind::Tailgate && q.parent == (int)i);
    const float in = std::min(0.04f, 0.2f * h.x), x = h.x - in;
    const float y0 = c.y - h.y + 0.02f, y1 = c.y + h.y - 0.02f;
    const float ym = belt > y0 + 0.2f && belt < y1 - 0.2f ? belt : lerpf(y0, y1, 0.5f);
    // Over the rails, if it stands on them.
    const float xi = std::min(0.55f * x, frame.empty() ? x : std::fabs(at(frame[0].n[0]).x));
    float yi = y0;
    if (!frame.empty() && d.parts[(size_t)p.parent].kind == PartKind::Frame) yi = std::max(y0, at(frame[0].n[2]).y + 0.08f);
    std::vector<ShellRing>& R = shells[i];
    for (size_t at0 = 0; at0 < zs.size(); ++at0) {
        const float z = zs[at0], w = reachOf(zs, at0);
        // The floor goes over an engine that stands up into it.
        float yc = yi;
        for (const PartDef& e : d.parts)
            if (e.kind == PartKind::Engine && std::fabs(z + cg.z - e.center.z) < e.half.z + 0.25f && e.center.y - cg.y < c.y)
                yc = std::max(yc, e.center.y + e.half.y - cg.y + 0.08f);
        yc = std::min(yc, y1 - 0.3f * h.y);
        ShellRing r;
        r.z = z;
        auto put = [&](int slot, float nx, float ny, float weight) { r.n[slot] = B.node(Vec3(c.x + nx, ny, z), weight * w, true, g, NodeSurface, 0.03f, 2.5f); };
        // As much above the middle as below it: the part balances where the
        // def puts its box.
        put(hFL, -x, y0, 0.8f); put(hFR, x, y0, 0.8f);
        put(hIL, -xi, yi, 0.5f); put(hIR, xi, yi, 0.5f);
        put(hFC, 0.0f, yc, 0.5f);
        if (!low) { put(hML, -x, ym, 1.0f); put(hMR, x, ym, 1.0f); }
        put(hTL, -x, y1, low ? 1.5f : 1.1f); put(hTR, x, y1, low ? 1.5f : 1.1f);
        // A roof is crowned: flat, its middle could go either way.
        if (!low && !open) put(hTC, 0.0f, y1 + 0.03f, 0.9f);
        const bool end = at0 == 0 || (at0 + 1 == zs.size() && !(open && gate));
        if (end && !low) put(hEnd, 0.0f, ym, 1.0f);
        R.push_back(r);
        for (int n : r.n) if (n >= 0) nodes[i].push_back(n);
    }
    float weights = 0.0f;
    for (int n : nodes[i]) weights += B.nodes[(size_t)n].w;
    for (int n : nodes[i]) B.nodes[(size_t)n].w *= p.mass / weights;

    const float section = 4.0f * (h.x + h.y);
    float force = foldForce(p) * section;
    // A deck is bearers, not sheet: half its metal runs along it, and members
    // that thick fold at a quarter of what squashes them.
    if (p.kind == PartKind::FlatBed) force = std::max(force, 0.125f * metal(p.material) * p.strength * p.mass / (7850.0f * 2.0f * h.z));
    const Vec3 mid = c;
    for (size_t k = 0; k < R.size(); ++k) {
        const ShellRing& r = R[k];
        const bool end = r.n[hEnd] >= 0;
        const float ry = 0.35f * force;
        auto link = [&](int a, int b, BeamKind kind, float st) { B.beam(r.n[a], r.n[b], kind, st, ry, g); };
        link(hFL, hIL, BeamKind::Frame, kFrame); link(hIL, hFC, BeamKind::Frame, kFrame);
        link(hFC, hIR, BeamKind::Frame, kFrame); link(hIR, hFR, BeamKind::Frame, kFrame);
        link(hIL, hIR, BeamKind::Brace, kBrace);
        if (low) {
            link(hFL, hTL, BeamKind::Frame, kFrame); link(hFR, hTR, BeamKind::Frame, kFrame);
            link(hTL, hTR, BeamKind::Frame, kFrame);
            link(hTL, hIL, BeamKind::Brace, kBrace); link(hTR, hIR, BeamKind::Brace, kBrace);
            link(hTL, hFC, BeamKind::Brace, kBrace); link(hTR, hFC, BeamKind::Brace, kBrace);
        } else {
            link(hFL, hML, BeamKind::Frame, kFrame); link(hFR, hMR, BeamKind::Frame, kFrame);
            link(hML, hTL, BeamKind::Frame, kFrame); link(hMR, hTR, BeamKind::Frame, kFrame);
            // Knees: side and roof nodes have nothing else across their panel.
            link(hML, hIL, BeamKind::Brace, kBrace); link(hMR, hIR, BeamKind::Brace, kBrace);
            if (open) {                       // walls that stand on the floor alone, on posts
                link(hTL, hIL, BeamKind::Brace, kBrace); link(hTR, hIR, BeamKind::Brace, kBrace);
                if (end) link(hTL, hTR, BeamKind::Frame, kFrame);
            } else {
                link(hTL, hTC, BeamKind::Frame, kFrame); link(hTC, hTR, BeamKind::Frame, kFrame);
                link(hTL, hTR, BeamKind::Frame, kFrame);
                link(hML, hTC, BeamKind::Brace, kBrace); link(hMR, hTC, BeamKind::Brace, kBrace);
            }
            if (end) {
                for (int s : { hFL, hFC, hFR, hML, hMR, hTL, hTC, hTR }) if (r.n[s] >= 0) link(hEnd, s, BeamKind::Frame, kFrame);
                face(r.n[hFL], r.n[hFC], r.n[hEnd], r.n[hML], g, 0, mid);
                face(r.n[hFC], r.n[hFR], r.n[hMR], r.n[hEnd], g, 0, mid);
            }
        }
        if (k + 1 == R.size()) break;
        const ShellRing& q = R[k + 1];
        std::vector<int> ids;
        std::vector<float> share;
        auto along = [&](int a, int b, BeamKind kind, float st, float sh) {
            if (r.n[a] < 0 || q.n[b] < 0) return;
            ids.push_back(B.beam(r.n[a], q.n[b], kind, st, 0.0f, g));
            share.push_back(sh);
        };
        auto cross2 = [&](int a, int b, float sh) { along(a, b, BeamKind::Brace, kBrace, sh); along(b, a, BeamKind::Brace, kBrace, sh); };
        along(hFL, hFL, BeamKind::Frame, kFrame, 1.4f); along(hFR, hFR, BeamKind::Frame, kFrame, 1.4f);
        along(hIL, hIL, BeamKind::Frame, kFrame, 1.4f); along(hIR, hIR, BeamKind::Frame, kFrame, 1.4f);
        along(hFC, hFC, BeamKind::Frame, kFrame, 0.8f);
        along(hML, hML, BeamKind::Frame, kFrame, 1.0f); along(hMR, hMR, BeamKind::Frame, kFrame, 1.0f);
        along(hTL, hTL, BeamKind::Frame, kFrame, 1.0f); along(hTR, hTR, BeamKind::Frame, kFrame, 1.0f);
        along(hTC, hTC, BeamKind::Skin, kSkin, 0.4f);
        cross2(hFL, hIL, 0.3f); cross2(hFR, hIR, 0.3f); cross2(hIL, hFC, 0.3f); cross2(hIR, hFC, 0.3f);
        cross2(hIL, hIR, 0.3f);
        if (low) {
            cross2(hFL, hTL, 0.4f); cross2(hFR, hTR, 0.4f); cross2(hTL, hTR, 0.3f);
        } else {
            cross2(hFL, hML, 0.4f); cross2(hFR, hMR, 0.4f); cross2(hML, hTL, 0.3f); cross2(hMR, hTR, 0.3f);
            if (open) { cross2(hTL, hIL, 0.2f); cross2(hTR, hIR, 0.2f); }
            else { cross2(hTL, hTC, 0.3f); cross2(hTR, hTC, 0.3f); }
            // The end walls are drum skins on their own ring: tie their
            // middles back to the next one.
            if (k == 0) for (int s : { hFC, hML, hMR, hTC }) along(hEnd, s, BeamKind::Brace, kBrace, 0.4f);
            if (k + 2 == R.size()) for (int s : { hFC, hML, hMR, hTC }) along(s, hEnd, BeamKind::Brace, kBrace, 0.4f);
        }
        B.bay(ids, share, force);
        // The thinnest strap still carries what stands on it.
        const float least = 9.81f * (p.mass + ((int)i == d.cargoPart() ? 0.5f * d.cargo : 0.0f));
        for (int id : ids) {
            if (id < 0) continue;
            BeamSpec& s = B.beams[(size_t)id];
            s.yieldC = std::max(s.yieldC, least);
            s.yieldT = 1.5f * s.yieldC;
        }
        const float gap = kFolded * (r.z - q.z), shear = 0.25f * force;
        const int top = low ? hIL : hML, topR = low ? hIR : hMR;
        B.folds.push_back({ r.n[hFL], q.n[hFL], q.n[top], q.n[hFR], gap, shear, g });
        B.folds.push_back({ r.n[hFR], q.n[hFR], q.n[topR], q.n[hFL], gap, shear, g });
        B.folds.push_back({ r.n[hTL], q.n[hTL], q.n[top], q.n[hTR], gap, shear, g });
        B.folds.push_back({ r.n[hTR], q.n[hTR], q.n[topR], q.n[hTL], gap, shear, g });
        // Skin: floor, sides, top.
        for (int s = hFL; s < hFR; ++s) face(r.n[s], r.n[s + 1], q.n[s + 1], q.n[s], g, 0, mid);
        if (low) {
            face(r.n[hFL], q.n[hFL], q.n[hTL], r.n[hTL], g, 0, mid); face(r.n[hFR], q.n[hFR], q.n[hTR], r.n[hTR], g, 0, mid);
        } else {
            face(r.n[hFL], q.n[hFL], q.n[hML], r.n[hML], g, 0, mid); face(r.n[hFR], q.n[hFR], q.n[hMR], r.n[hMR], g, 0, mid);
            face(r.n[hTL], r.n[hTC], q.n[hTC], q.n[hTL], g, 0, mid); face(r.n[hTC], r.n[hTR], q.n[hTR], q.n[hTC], g, 0, mid);
        }
    }
    // What is left open here - the sides above the belt and the end walls
    // above it - is glass if the def has some there (buildGlass), else metal.
    auto glazed = [&](PartKind kind, int side, float z) {
        for (size_t j = i + 1; j < d.parts.size(); ++j) {
            const PartDef& q = d.parts[j];
            if (q.kind != kind || (side && q.side != side)) continue;
            if (q.parent != (int)i && d.parts[(size_t)q.parent].parent != (int)i) continue;
            if (!side || std::fabs(q.center.z - cg.z - z) < q.half.z + 0.05f) return true;
        }
        return false;
    };
    if (low) return;
    // A tub is loaded from above and drawn from inside too: no lid.
    for (size_t k = 0; k + 1 < R.size(); ++k) {
        const ShellRing &r = R[k], &q = R[k + 1];
        const float zm = 0.5f * (r.z + q.z);
        if (!glazed(PartKind::SideWindow, -1, zm)) face(r.n[hML], q.n[hML], q.n[hTL], r.n[hTL], g, 0, mid);
        if (!glazed(PartKind::SideWindow, 1, zm)) face(r.n[hMR], q.n[hMR], q.n[hTR], r.n[hTR], g, 0, mid);
    }
    for (int e = 0; e < 2; ++e) {
        const ShellRing& r = e ? R.back() : R.front();
        if (r.n[hEnd] < 0) continue;
        if (r.n[hTC] < 0) { face(r.n[hML], r.n[hMR], r.n[hTR], r.n[hTL], g, 0, mid); continue; }
        if (glazed(e ? PartKind::RearWindow : PartKind::Windscreen, 0, 0.0f)) continue;
        face(r.n[hML], r.n[hEnd], r.n[hTC], r.n[hTL], g, 0, mid);
        face(r.n[hEnd], r.n[hMR], r.n[hTR], r.n[hTC], g, 0, mid);
    }
}

// ------------------------------------------------------------------- load ----
// What is on board: goods in a row down the floor, standing on it and lashed to
// it. They belong to the part that carries them, but a box with three tonnes
// spread over its own walls and roof would crash as a box of lead.
void Generator::buildLoad() {
    const int i = d.cargo > 0.0f ? d.cargoPart() : -1;
    if (i < 0 || shells[(size_t)i].size() < 2) return;
    const PartDef& p = d.parts[(size_t)i];
    const int g = lat.groupOfPart[(size_t)i];
    const std::vector<ShellRing>& R = shells[(size_t)i];
    const Vec3 c = d.toBody(d.cargoCentre());
    const bool low = R[0].n[hML] < 0;
    // As many abreast as leaves none twenty times the floor under it.
    const float each = 14.0f * p.mass / (float)nodes[(size_t)i].size();
    const int wide = std::max(2, std::min(6, (int)std::ceil(d.cargo / (float)R.size() / each)));
    std::vector<float> zs;
    for (const ShellRing& r : R) zs.push_back(r.z);
    // A crate gives at some 0.1 MPa.
    const float crush = 0.1e6f * 4.0f * p.half.x * (low ? 0.55f : p.half.y);
    std::vector<int> row, last;
    for (size_t k = 0; k < R.size(); ++k, last = row) {
        const float in = 0.3f * (zs[0] - zs[1]);
        const float w = d.cargo * reachOf(zs, k) / (zs.front() - zs.back()) / (float)wide;
        row.clear();
        for (int s = 0; s < wide; ++s)
            row.push_back(B.node(Vec3(c.x + 0.7f * p.half.x * (2.0f * (float)s / (float)(wide - 1) - 1.0f), c.y, clampf(zs[k], zs.back() + in, zs.front() - in)),
                                 w, true, g, NodeSurface, 0.10f));
        for (int s = 0; s + 1 < wide; ++s) B.beam(row[(size_t)s], row[(size_t)s + 1], BeamKind::Brace, kBrace, 0.5f * crush, g);
        std::vector<int> floor;
        for (size_t q = k ? k - 1 : 0; q < std::min(R.size(), k + 2); ++q)
            for (int s : { hFL, hIL, hFC, hIR, hFR }) floor.push_back(R[q].n[s]);
        for (int n : row) {
            std::vector<int> under = floor;
            std::sort(under.begin(), under.end(), [&](int a, int b) { return B.len(n, a) < B.len(n, b); });
            for (size_t q = 0; q < 3; ++q) B.support(n, under[q], g);
            // EN 12195-1 lashes goods against 0.8 g. Straps give up to 7% of their
            // length before that (EN 12195-2): the floor bends under its load and
            // carries the weight, not they.
            for (int id : fasten(n, floor, 0.8f * 9.81f * w, BeamKind::Mount, 0.25f, g)) {
                BeamSpec& strap = B.beams[(size_t)id];
                strap.k = strap.yieldC / (0.07f * B.len(strap.a, strap.b));
            }
            if (!low) { offBack(n, R.front(), 0.10f, g); offBack(n, R.back(), 0.10f, g); }
        }
        if (last.empty()) continue;
        std::vector<int> ids;
        std::vector<float> part;
        for (int s = 0; s < wide; ++s)
            for (int t = std::max(0, s - 1); t < std::min(wide, s + 2); ++t) {
                ids.push_back(B.beam(last[(size_t)s], row[(size_t)t], BeamKind::Brace, kBrace, 0.0f, g));
                part.push_back(s == t ? 1.0f : 0.3f);
            }
        B.bay(ids, part, crush);
    }
}

// ----------------------------------------------------------------- blocks ----
void Generator::buildBlock(size_t i) {
    const PartDef& p = d.parts[i];
    const int g = group(i);
    const Vec3 c = d.toBody(p.center);
    const bool solid = p.kind == PartKind::Engine || p.kind == PartKind::Gearbox;
    const float r = clampf(0.5f * std::min(p.half.x, std::min(p.half.y, p.half.z)), 0.02f, 0.05f);
    for (int k = 0; k < 8; ++k) {
        const Vec3 o((k & 1 ? 1.0f : -1.0f) * p.half.x, (k & 2 ? 1.0f : -1.0f) * p.half.y, (k & 4 ? 1.0f : -1.0f) * p.half.z);
        // Its middle is near that of its box, not in it: the fit may lean on it.
        nodes[i].push_back(B.node(c + rotate(p.rot, o), p.mass / 8.0f, true, g,
                                  NodeSurface | (p.kind == PartKind::Engine ? NodeEngine : 0u), r, 1.25f));
    }
    // Cast iron does not fold; a tank and a radiator do.
    float yield = solid ? 0.0f : metal(p.material) * 1.5e-4f * p.strength;
    if (p.kind == PartKind::Axle)
        // A beam between the springs and the wheels outside them: it is made to
        // take three times what it is rated for before it stays bent.
        for (const AxleDef& a : d.axles) {
            if (std::fabs(a.z - p.center.z) > 0.3f) continue;
            const float seat = p.joint.at.empty() ? 0.0f : std::fabs(p.joint.at[0].x - p.center.x);
            const float moment = 3.0f * 9.81f * 0.5f * std::max(a.ratedLoad, a.load) * std::max(0.5f * a.track - seat, 0.1f);
            yield = std::max(yield, moment / (4.0f * p.half.y) * p.strength);
        }
    for (int a = 0; a < 8; ++a)
        for (int b = a + 1; b < 8; ++b)
            B.beam(nodes[i][(size_t)a], nodes[i][(size_t)b], solid ? BeamKind::Frame : BeamKind::Skin, solid ? 5.0e7f : kSkin, yield, g);
    const int f[6][4] = { { 0, 1, 3, 2 }, { 4, 5, 7, 6 }, { 0, 1, 5, 4 }, { 2, 3, 7, 6 }, { 0, 2, 6, 4 }, { 1, 3, 7, 5 } };
    for (const auto& q : f) face(nodes[i][(size_t)q[0]], nodes[i][(size_t)q[1]], nodes[i][(size_t)q[2]], nodes[i][(size_t)q[3]], g, 0, c);
    if (p.kind == PartKind::Engine && lat.engine.empty()) lat.engine = nodes[i];
}

// ----------------------------------------------------------------- panels ----
void Generator::buildPanel(size_t i) {
    const PartDef& p = d.parts[i];
    const int g = group(i);
    const Vec3 c = d.toBody(p.center);
    // Its thin way, its long way and the one between.
    const float he[3] = { p.half.x, p.half.y, p.half.z };
    int thin = 0, lng = 0;
    for (int a = 1; a < 3; ++a) { if (he[a] < he[thin]) thin = a; if (he[a] >= he[lng]) lng = a; }
    if (lng == thin) lng = (thin + 1) % 3;
    const int wide = 3 - thin - lng;
    auto axis = [&](int a) { Vec3 e; (&e.x)[a] = he[a]; return rotate(p.rot, e); };
    const Vec3 el = axis(lng), ew = axis(wide);
    // On the outer face, clear of what it closes.
    const std::vector<int>& on = nodes[(size_t)holder(p.parent)];
    Vec3 body;
    for (int n : on) body += at(n) / (float)on.size();
    Vec3 out = axis(thin);
    if (dot(out, c - body) < 0.0f) out = out * -1.0f;
    out = normalizeSafe(out, Vec3(0, 1, 0)) * std::max(length(out), 0.04f);
    const int rows = he[lng] > 0.45f ? 3 : 2;
    // A sheet, or a cover as deep as a lorry's bonnet or its wing.
    const bool deep = he[thin] > 0.18f;
    const float each = p.mass / (float)(2 * rows + (deep ? 4 : 1));
    std::vector<int>& N = nodes[i];
    for (int r = 0; r < rows; ++r)
        for (int s = -1; s <= 1; s += 2)
            N.push_back(B.node(c + out + el * lerpf(-1.0f, 1.0f, (float)r / (float)(rows - 1)) + ew * (float)s, each, true, g, NodeSurface, 0.025f, 2.5f));
    const size_t skin = N.size();
    const bool leaf = p.kind == PartKind::Fender || p.kind == PartKind::SideSkirt || p.kind == PartKind::Grille;
    // A stamped panel with an inner frame: folds in the hand of a crash, not
    // under a boot.
    const float yield = 25.0e3f * p.strength * clampf(p.mass / 25.0f, 0.3f, 2.0f);
    for (int r = 0; r < rows; ++r) {
        B.beam(N[(size_t)(2 * r)], N[(size_t)(2 * r + 1)], BeamKind::Skin, kSkin, yield, g);
        if (r + 1 == rows) break;
        for (int a = 0; a < 2; ++a)
            for (int b = 0; b < 2; ++b)
                B.beam(N[(size_t)(2 * r + a)], N[(size_t)(2 * r + 2 + b)], a == b ? BeamKind::Frame : BeamKind::Skin, a == b ? kFrame : kSkin, yield, g);
        face(N[(size_t)(2 * r)], N[(size_t)(2 * r + 1)], N[(size_t)(2 * r + 3)], N[(size_t)(2 * r + 2)], g, 0, body);
    }
    if (deep) {                                // its sides, down to where it is held
        const int o[4] = { 0, 1, 2 * rows - 1, 2 * rows - 2 };
        for (int k = 0; k < 4; ++k)
            N.push_back(B.node(at(N[(size_t)o[k]]) - out * 2.0f, each, true, g, NodeSurface, 0.025f, 2.5f));
        for (size_t k = 0; k < 4; ++k) {
            const size_t q = (k + 1) % 4;
            const int a = N[(size_t)o[k]], b = N[(size_t)o[q]], al = N[skin + k], bl = N[skin + q];
            B.beam(a, al, BeamKind::Frame, kFrame, yield, g);
            B.beam(al, bl, BeamKind::Frame, kFrame, yield, g);
            B.beam(a, bl, BeamKind::Skin, kSkin, yield, g);
            B.beam(b, al, BeamKind::Skin, kSkin, yield, g);
            if (rows == 3 && k % 2 == 1) for (int e : { al, bl }) B.beam(N[k == 1 ? 3 : 2], e, BeamKind::Skin, kSkin, yield, g);
            face(a, b, bl, al, g, 0, body);
        }
        B.beam(N[skin], N[skin + 2], BeamKind::Skin, kSkin, yield, g);
        B.beam(N[skin + 1], N[skin + 3], BeamKind::Skin, kSkin, yield, g);
    } else {
        // The inner frame, as deep as a door is. Without it the sheet has no
        // stiffness across itself and cannot tell which way it has turned.
        N.push_back(B.node(c + out - normalize(out) * std::max(0.15f * length(el + ew), 0.06f), each, true, g, 0, 0.0f, 2.5f));
        for (size_t s = 0; s < skin; ++s) B.beam(N.back(), N[s], BeamKind::Skin, kSkin, yield, g);
    }
    if (leaf) for (int n : N) B.nodes[(size_t)n].leaf = true;
    if (rows == 3) for (int s = 0; s < 2; ++s) B.beam(N[(size_t)s], N[(size_t)(4 + s)], BeamKind::Skin, kSkin, yield, g);
    std::vector<int> freeN = N;                // what it can be held by
    if (!deep) freeN.pop_back();
    const std::vector<int> outer = freeN;
    if (p.kind == PartKind::Hood && lat.hood.empty()) lat.hood.assign(N.begin(), N.begin() + (long)skin);

    CarLattice::Hinge H;
    H.group = g;
    const PartJoint& j = p.joint;
    const BeamKind hk = j.kind == HoldKind::Hinged || j.kind == HoldKind::Sliding ? BeamKind::Hinge : BeamKind::Mount;
    // The hinges are on an edge: the nodes nearest the line through them take
    // turns, so two hinges never hang on one node.
    if (j.at.empty() && j.latch.empty())       // bolted round its edge
        for (int n : outer) fasten(n, on, holdOf(j), BeamKind::Mount, 0.06f, g);
    // On one line of bolts and nothing else it would swing about it.
    const int per = j.latch.empty() && j.at.size() < 3 ? 2 : 1;
    auto take = [&](const Vec3& q) {
        const int n = nearest(B.nodes, freeN, q);
        if (freeN.size() > 1) freeN.erase(std::find(freeN.begin(), freeN.end(), n));
        return n;
    };
    for (const Vec3& q : j.at) {
        const Vec3 w = d.toBody(q);
        for (int k = 0; k < per; ++k) fasten(take(w), on, holdOf(j) / (float)per, hk, 0.10f, g);
        const int b = nearest(B.nodes, on, w);
        if (H.a < 0) H.a = b;
        else if (b != H.a) H.b = b;
    }
    if (p.kind == PartKind::SideSkirt) {   // hung from the floor's edge: stays to the bearers further in keep its foot out
        std::vector<int> bearers;
        for (int n : on) if (std::fabs(at(n).x) < 0.8f * std::fabs(c.x) && at(n).y < c.y + 1.0f) bearers.push_back(n);
        for (int k = 0; k < 2; ++k) {
            int foot = -1;
            for (int n : outer)
                if ((at(n).z > c.z) == (k == 0) && (foot < 0 || at(n).y < at(foot).y - 0.01f || (at(n).y < at(foot).y + 0.01f && std::fabs(at(n).z - c.z) > std::fabs(at(foot).z - c.z)))) foot = n;
            // Flat steel, that gives with the floor as it bends under a load.
            if (foot >= 0)
                for (int id : fasten(foot, bearers, holdOf(j), BeamKind::Mount, 0.10f, g)) B.beams[(size_t)id].k = B.beams[(size_t)id].yieldC / 0.03f;
        }
    }
    if (H.b < 0 && H.a >= 0) {            // both hinges nearest one pillar node: the next one along
        std::vector<int> rest = on;
        rest.erase(std::find(rest.begin(), rest.end(), H.a));
        H.b = nearest(B.nodes, rest, d.toBody(j.at.back()));
    }
    for (const Vec3& q : j.latch) {
        // Two nodes of the shut edge share a latch.
        for (int k = 0; k < 2; ++k) {
            const int n = take(d.toBody(q));
            for (int id : fasten(n, on, 0.5f * (j.latchStrength > 0.0f ? j.latchStrength : 9.0e3f), BeamKind::Latch, 0.06f, g))
                H.latch.push_back(id);
        }
    }
    if (H.a >= 0) lat.hinges.push_back(H);
    // Resting on what it closes, all round.
    for (int n : outer) {
        std::vector<std::pair<float, int>> by;
        for (int m : on) by.push_back({ length(at(m) - at(n)), m });
        std::sort(by.begin(), by.end());
        for (size_t k = 0; k < 2 && k < by.size(); ++k)
            if (by[k].first < 0.6f) B.support(n, by[k].second, g);
    }
}

// ------------------------------------------------------------------- bars ----
// Three chords, two in front and one behind, so it bends as a beam.
void Generator::buildBar(size_t i) {
    const PartDef& p = d.parts[i];
    const int g = group(i);
    const Vec3 c = d.toBody(p.center), h = p.half;
    const float dir = p.kind == PartKind::BumperFront ? 1.0f : -1.0f;
    float xj = 0.4f * h.x;
    if (!p.joint.at.empty()) xj = clampf(std::fabs(p.joint.at[0].x), 0.2f * h.x, 0.8f * h.x);
    const float xs[4] = { -h.x, -xj, xj, h.x };
    // Never deeper than it is thick behind, or it could stand inside the frame.
    std::vector<int>& N = nodes[i];
    const float w = p.mass / 12.0f;
    for (int k = 0; k < 4; ++k) {
        N.push_back(B.node(c + Vec3(xs[k], -h.y, dir * h.z), w, true, g, NodeSurface, 0.03f, 2.5f));
        N.push_back(B.node(c + Vec3(xs[k], h.y, dir * h.z), w, true, g, NodeSurface, 0.03f, 2.5f));
        N.push_back(B.node(c + Vec3(xs[k], 0.0f, -dir * h.z), w, true, g, NodeSurface, 0.03f, 2.5f));
    }
    // A pressed or welded beam: some 3 mm of metal round its section.
    const float yield = metal(p.material) * 0.003f * 4.0f * (h.y + h.z) / 3.0f * p.strength;
    for (int k = 0; k < 4; ++k) {
        const int* r = &N[(size_t)(3 * k)];
        for (int a = 0; a < 3; ++a) B.beam(r[a], r[(a + 1) % 3], BeamKind::Frame, kFrame, 0.6f * yield, g);
        if (k == 3) break;
        const int* q = r + 3;
        for (int a = 0; a < 3; ++a) {
            B.beam(r[a], q[a], BeamKind::Frame, kFrame, yield, g);
            B.beam(r[a], q[(a + 1) % 3], BeamKind::Brace, kBrace, 0.4f * yield, g);
            B.beam(r[(a + 1) % 3], q[a], BeamKind::Brace, kBrace, 0.4f * yield, g);
        }
        face(r[0], q[0], q[1], r[1], g, 0, c);
    }
    if (p.kind == PartKind::BumperFront && lat.front.empty()) lat.front = { N[0], N[1], N[3], N[4], N[6], N[7], N[9], N[10] };
}

// --------------------------------------------------------------- fittings ----
// Four corners of its box, no three edges in a plane: the fewest that hold its
// shape and tell which way it has turned once it is off.
void Generator::buildFitting(size_t i) {
    const PartDef& p = d.parts[i];
    const int g = group(i);
    const Vec3 c = d.toBody(p.center);
    const float r = clampf(std::min(p.half.x, std::min(p.half.y, p.half.z)), 0.02f, 0.05f);
    const float sign[4][3] = { { -1, -1, -1 }, { 1, 1, -1 }, { 1, -1, 1 }, { -1, 1, 1 } };
    std::vector<int>& N = nodes[i];
    for (const float* s : sign)
        N.push_back(B.node(c + rotate(p.rot, Vec3(s[0] * p.half.x, s[1] * p.half.y, s[2] * p.half.z)), 0.25f * p.mass, true, g, NodeSurface, r, 2.5f));
    for (int n : N) B.nodes[(size_t)n].leaf = true;
    if (p.parent < 0) return;
    // On three of them, and those with nearly all of its weight: the fourth is
    // the end that stands out.
    std::vector<int> on = nodes[(size_t)holder(p.parent)], close;
    for (int n : on) if (length(at(n) - c) < 0.65f) close.push_back(n);
    if (close.size() > 2) on = close;          // a mirror sits on its corner of the door
    int out = N[0];
    for (int n : N)
        if (length(at(nearest(B.nodes, on, at(n))) - at(n)) > length(at(nearest(B.nodes, on, at(out))) - at(out))) out = n;
    for (int n : N) {
        B.nodes[(size_t)n].w = (n == out ? 0.10f : 0.30f) * p.mass;
        if (n != out) fasten(n, on, holdOf(p.joint), BeamKind::Mount, 0.12f, g);
    }
    const float yield = metal(p.material) * 1.0e-4f * p.strength;
    for (int a = 0; a < 4; ++a)
        for (int b = a + 1; b < 4; ++b) B.beam(N[(size_t)a], N[(size_t)b], BeamKind::Skin, kSkin, yield, g);
    for (int k = 0; k < 4; ++k) {
        const int a = N[(size_t)((k + 1) % 4)], b = N[(size_t)((k + 2) % 4)], e = N[(size_t)((k + 3) % 4)];
        if (dot(cross(at(b) - at(a), at(e) - at(a)), at(a) - c) > 0.0f) B.tri(a, b, e, g, 0);
        else B.tri(a, e, b, g, 0);
    }
}

// ------------------------------------------------------------------ joints ---
void Generator::hold(size_t i) {
    const PartDef& p = d.parts[i];
    if (nodes[i].empty() || isPanel(p.kind) || isFitting(p.kind) || isGlass(p.kind) || p.kind == PartKind::Frame) return;
    const int on = holder(p.parent);
    if (on < 0) return;
    const std::vector<int>& to = nodes[(size_t)on];
    const int g = lat.groupOfPart[i];
    const PartJoint& j = p.joint;
    // A bolt has torn out of its hole after some centimetres, rubber and its
    // bracket after twice that; a weld drags its plate along.
    const float slip = j.kind == HoldKind::Bolted ? 0.06f : (j.kind == HoldKind::Welded ? 0.20f : 0.12f);
    if (isBlock(p) && !j.at.empty() && j.at.size() < 3) {
        // A spring takes hold of an axle ahead of it and behind it, a trailer's
        // legs are braced: on two points alone they would swing on the line
        // between them.
        for (const Vec3& q : j.at)
            for (int z = 0; z < 2; ++z) {
                // An axle's springs give: held as by a bracket, the last of a
                // bogie's three would take the lot once the frame bows.
                for (int id : fasten(nodes[i][(size_t)(2 + (q.x > p.center.x ? 1 : 0) + 4 * z)], to, 0.5f * holdOf(j), BeamKind::Mount, slip, g))
                    if (p.kind == PartKind::Axle) B.beams[(size_t)id].k = B.beams[(size_t)id].yieldC / 0.010f;
            }
        return;
    }
    if (!j.at.empty() && !j.latch.empty() && !shells[i].empty()) {
        // A bed that tips: on its hinges at one end, locked down at the other,
        // lying on the rails between.
        CarLattice::Hinge H;
        H.group = g;
        std::vector<int> freeN = nodes[i];
        auto take = [&](const Vec3& q) {
            const int n = nearest(B.nodes, freeN, d.toBody(q));
            freeN.erase(std::find(freeN.begin(), freeN.end(), n));
            return n;
        };
        for (const Vec3& q : j.at) {
            fasten(take(q), to, holdOf(j), BeamKind::Hinge, 0.10f, g);
            (H.a < 0 ? H.a : H.b) = nearest(B.nodes, to, d.toBody(q));
        }
        for (const Vec3& q : j.latch)
            for (int id : fasten(take(q), to, j.latchStrength > 0.0f ? j.latchStrength : holdOf(j), BeamKind::Latch, 0.06f, g)) H.latch.push_back(id);
        lat.hinges.push_back(H);
        for (const ShellRing& r : shells[i])
            for (int s : { hIL, hIR }) B.support(r.n[s], nearest(B.nodes, to, at(r.n[s])), g);
        return;
    }
    if (!j.at.empty()) {
        std::vector<int> freeN = nodes[i];
        for (const Vec3& q : j.at) {
            // A bar's bracket takes hold of all three chords, or the bar
            // turns on its bolts like a gate.
            if (isBar(p.kind)) {
                const size_t k = q.x < p.center.x ? 1 : 2;
                for (size_t c = 0; c < 3; ++c) fasten(nodes[i][3 * k + c], to, holdOf(j) / 3.0f, BeamKind::Mount, slip, g);
                continue;
            }
            const int n = nearest(B.nodes, freeN, d.toBody(q));
            if (freeN.size() > 1) freeN.erase(std::find(freeN.begin(), freeN.end(), n));
            fasten(n, to, holdOf(j), BeamKind::Mount, slip, g);
        }
        // Its floor lies on the rails all along: bolts hold it there, they do
        // not carry the load.
        for (const ShellRing& r : shells[i])
            for (int s : { hIL, hIR }) B.support(r.n[s], nearest(B.nodes, to, at(r.n[s])), g);
        return;
    }
    if (!shells[i].empty()) {                // over the rails, all along
        for (const ShellRing& r : shells[i])
            for (int s : { hIL, hIR }) fasten(r.n[s], to, holdOf(j), BeamKind::Mount, slip, g);
        return;
    }
    // Along the shared face: the four nodes nearest what holds it.
    std::vector<std::pair<float, int>> by;
    for (int n : nodes[i]) by.push_back({ length(at(nearest(B.nodes, to, at(n))) - at(n)), n });
    std::sort(by.begin(), by.end());
    for (size_t k = 0; k < 4 && k < by.size(); ++k) fasten(by[k].second, to, holdOf(j), BeamKind::Mount, slip, g);
}

// ------------------------------------------------------------------- glass ---
void Generator::buildGlass(size_t i) {
    const PartDef& p = d.parts[i];
    int s = p.parent;
    const PartDef& on = d.parts[(size_t)s];
    if (isPanel(on.kind) && std::fabs(p.center.y - on.center.y) < on.half.y && nodes[(size_t)s].size() == 7) {
        // Set in a panel (a tall tailgate): it opens with it. The half of the
        // panel it is in is glass.
        const std::vector<int>& N = nodes[(size_t)s];
        const Vec3 c = d.toBody(p.center);
        const bool upper = lengthSq(at(N[4]) + at(N[5]) - c * 2.0f) < lengthSq(at(N[0]) + at(N[1]) - c * 2.0f);
        const int g = group(i);
        CarLattice::Glass gl;
        gl.group = g;
        gl.laminated = p.material == PartMaterial::Laminated;
        gl.part = p.name;
        for (int k = 0; k < 4; ++k) gl.frame.push_back(N[(size_t)(k + (upper ? 2 : 0))]);
        std::sort(gl.frame.begin(), gl.frame.end());
        for (TriDef& t : B.tris) {
            bool in = true;
            for (int n : { t.a, t.b, t.c }) in = in && std::find(gl.frame.begin(), gl.frame.end(), n) != gl.frame.end();
            if (in) { t.g = g; t.mat = 1; }
        }
        lat.glass.push_back(gl);
        return;
    }
    while (s >= 0 && shells[(size_t)s].empty()) s = d.parts[(size_t)s].parent;
    if (s < 0 || shells[(size_t)s][0].n[hML] < 0) return;
    const std::vector<ShellRing>& R = shells[(size_t)s];
    const int g = group(i);
    const Vec3 mid = d.toBody(d.parts[(size_t)s].center);
    const size_t first = B.tris.size();
    if (p.kind == PartKind::SideWindow) {
        const float z = p.center.z - cg.z;
        const int m = p.side < 0 ? hML : hMR, t = p.side < 0 ? hTL : hTR;
        for (size_t k = 0; k + 1 < R.size(); ++k)
            if (std::fabs(0.5f * (R[k].z + R[k + 1].z) - z) < p.half.z + 0.05f)
                face(R[k].n[m], R[k + 1].n[m], R[k + 1].n[t], R[k].n[t], g, 1, mid);
    } else {
        const ShellRing& r = p.kind == PartKind::Windscreen ? R.front() : R.back();
        face(r.n[hML], r.n[hEnd], r.n[hTC], r.n[hTL], g, 1, mid);
        face(r.n[hEnd], r.n[hMR], r.n[hTR], r.n[hTC], g, 1, mid);
    }
    CarLattice::Glass gl;
    gl.group = g;
    gl.laminated = p.material == PartMaterial::Laminated;
    gl.part = p.name;
    for (size_t t = first; t < B.tris.size(); ++t)
        for (int n : { B.tris[t].a, B.tris[t].b, B.tris[t].c })
            if (std::find(gl.frame.begin(), gl.frame.end(), n) == gl.frame.end()) gl.frame.push_back(n);
    std::sort(gl.frame.begin(), gl.frame.end());
    if (gl.frame.empty()) lat.groupOfPart[i] = -1;
    else lat.glass.push_back(gl);
}

// ------------------------------------------------------------------ wheels ---
void Generator::buildWheels() {
    lat.wheels = d.wheelCount();
    for (int s = 0; s < lat.wheels; ++s) {
        const AxleDef& a = d.axles[(size_t)s / 2];
        char nm[24];
        std::snprintf(nm, sizeof nm, "wheel_%d", s);
        const int g = B.group(nm, nm);
        lat.wheelGroup[s] = g;
        const Vec3 hub = d.toBody(d.wheelAt(s));
        const float side = hub.x < 0.0f ? -1.0f : 1.0f;
        // The beam it stands on the end of, if the def has one, and the frame
        // that hangs from.
        size_t beam = 0;
        for (size_t i = 1; i < d.parts.size(); ++i)
            if (d.parts[i].kind == PartKind::Axle && std::fabs(d.parts[i].center.z - a.z) < 0.3f) beam = i;
        const int under = d.parts[beam].parent;
        const std::vector<FrameRing>& frame = beam && !frames[(size_t)under].empty() ? frames[(size_t)under] : frames[0];
        auto ringAt = [&](float z) {
            size_t best = 0;
            for (size_t k = 1; k < frame.size(); ++k) if (std::fabs(frame[k].z - z) < std::fabs(frame[best].z - z)) best = k;
            return best;
        };
        const int col = side < 0.0f ? 0 : 1;
        const size_t f = ringAt(hub.z + 0.45f), b = std::max(ringAt(hub.z - 0.45f), std::min(f + 1, frame.size() - 1)), t = ringAt(hub.z);
        const int la = frame[f].n[col], lb = frame[b].n[col], strut = frame[t].n[col + 2];
        const float railX = std::fabs(at(strut).x);
        const float inX = std::max(std::fabs(hub.x) - 0.5f * a.tyreWidth * (a.dual ? 2.0f : 1.0f), std::min(railX + 0.06f, std::fabs(hub.x) - 0.05f));
        const uint32_t fin = NodeHub | (a.steered ? NodeSteer : 0u);
        const int hin = B.node(Vec3(side * inX, hub.y, hub.z), 0.45f * a.wheelMass, false, g, fin, 0.05f);
        const int hout = B.node(hub, 0.55f * a.wheelMass, false, g, NodeHub | NodeSurface | NodeAxle, a.tyreRadius);
        lat.hubIn[s] = hin;
        lat.hubOut[s] = hout;
        lat.strut[s] = strut;
        B.nodes[(size_t)strut].f |= NodeStrut;
        // Springs, U bolts and hangers are made for some ten times the load
        // they carry; six beams share it.
        const float carry = 0.5f * std::max(a.ratedLoad, std::max(a.load, mass / (float)d.axles.size())) * 9.81f;
        const float my = clampf(4.0f * carry, 40.0e3f, 400.0e3f);
        B.beam(hin, hout, BeamKind::Mount, kFrame, 4.0f * my, g);
        if (beam) {
            // Three of the four corners at that end: the bearing's pull goes
            // into the beam, the springs' into the frame (hold).
            const std::vector<int>& E = nodes[beam];
            const size_t x = side > 0.0f ? 1 : 0;
            for (int h : { hin, hout })
                for (int n : { E[x], E[x + 2], E[x + (h == hin ? 4u : 6u)] }) B.beam(h, n, BeamKind::Mount, kFrame, 2.0f * my, g, 0.3f);
            continue;
        }
        for (int h : { hin, hout })
            for (int n : { strut, la, lb }) B.beam(h, n, BeamKind::Mount, kBrace, my, g, 0.2f);
        const bool solidAxle = a.suspension != SuspensionKind::Strut && a.suspension != SuspensionKind::Wishbone;
        if (solidAxle && (s & 1)) B.beam(lat.hubIn[s - 1], hin, BeamKind::Frame, kFrame, 6.0f * my, g);
    }
}

// ---------------------------------------------------- what must not mingle ---
void Generator::keepApart() {
    const std::vector<FrameRing>& frame = frames[0];
    const int root = lat.groupOfPart[0];
    // The station at least `reach` ahead of z (or behind, if negative).
    auto railAt = [&](float z, float reach) {
        size_t k = reach > 0.0f ? 0 : frame.size() - 1;
        if (reach > 0.0f) while (k + 1 < frame.size() && frame[k + 1].z >= z + reach) ++k;
        else while (k > 0 && frame[k - 1].z <= z + reach) --k;
        return k;
    };
    size_t engine = d.parts.size();
    for (size_t i = 0; i < d.parts.size(); ++i) if (d.parts[i].kind == PartKind::Engine && engine == d.parts.size()) engine = i;
    for (size_t i = 1; i < d.parts.size(); ++i) {
        const PartDef& p = d.parts[i];
        const int g = lat.groupOfPart[i];
        // A shell with its mounts gone lies on the rails, it does not fall
        // through them; nor through the engine under it.
        if (!shells[i].empty() && d.parts[(size_t)p.parent].kind == PartKind::Frame)
            for (const ShellRing& r : shells[i])
                for (int s : { 0, 1 }) {
                    const int p0 = r.n[s ? hIR : hIL];
                    const FrameRing &f = frame[railAt(r.z, 0.5f)], &q = frame[railAt(r.z, -0.5f)];
                    keepOff(p0, f.n[2 + s], q.n[2 + s], f.n[3 - s], 0.4f * (at(p0).y - at(f.n[2]).y), root);
                }
        if (p.kind == PartKind::Cabin && engine < d.parts.size() && d.parts[engine].center.y < p.center.y) {
            const std::vector<ShellRing>& R = shells[i];
            for (int e : nodes[engine]) {
                if (at(e).y < d.toBody(d.parts[engine].center).y) continue;
                // Every bay of the floor that goes over it, for it may slide along.
                // The tunnel is flat across; the plane at hand rises to the side.
                for (size_t k = 0; k + 1 < R.size(); ++k) {
                    if (std::min(at(R[k].n[hFC]).y, at(R[k + 1].n[hFC]).y) < at(e).y + 0.02f) continue;
                    const int side = R[k].n[at(e).x < 0.0f ? hML : hMR];
                    const Vec3 up = at(side) - at(R[k].n[hFC]);
                    const float slope = up.y / std::max(std::fabs(up.x), 0.1f);
                    keepOff(e, R[k].n[hFC], R[k + 1].n[hFC], side, (0.02f + slope * std::fabs(at(e).x - at(R[k].n[hFC]).x)) / std::sqrt(1.0f + slope * slope), g);
                }
            }
        }
        // A bar pushed back meets the rails' ends with its brackets, and they
        // the engine.
        if (isBar(p.kind) && d.parts[(size_t)p.parent].kind == PartKind::Frame) {
            const FrameRing& r = p.kind == PartKind::BumperFront ? frame.front() : frame.back();
            for (size_t k = 1; k < 3; ++k) offWall(nodes[i][3 * k + 2], r.n[0], r.n[1], r.n[2], r.n[3], 0.02f, g);
        }
    }
    if (engine < d.parts.size() && frame.size() > 2) {
        // Radiator and fans between, folded flat. A bus has its engine at the
        // other end, and is run into there.
        const std::vector<int>& E = nodes[engine];
        const bool rear = d.parts[engine].center.z < d.axles.back().z;
        const size_t e = rear ? 0 : 4;
        const float zE = at(E[e]).z, dir = rear ? -1.0f : 1.0f;
        const int g = lat.groupOfPart[engine];
        auto off = [&](int n, float gap) { if (n >= 0 && (at(n).z - zE) * dir > gap + 0.02f) offWall(n, E[e], E[e + 1], E[e + 2], E[e + 3], gap, g); };
        for (size_t k = 0; k < 2; ++k)
            for (int n : frame[rear ? frame.size() - 1 - k : k].n) off(n, 0.08f);
        for (size_t i = 1; i < d.parts.size(); ++i) {
            if (d.parts[i].kind == (rear ? PartKind::BumperRear : PartKind::BumperFront))
                for (size_t k = 1; k < 3; ++k) for (size_t c = 0; c < 2; ++c) off(nodes[i][3 * k + c], 0.10f);
            if (shells[i].empty() || d.parts[i].kind == PartKind::FlatBed || d.parts[i].kind == PartKind::CargoBox) continue;
            const ShellRing& r = rear ? shells[i].back() : shells[i].front();
            for (int s : { hIL, hFC, hIR }) off(r.n[s], 0.10f);
        }
    }
    // An axle comes up against its frame once its springs are through: without
    // a stop a truck's nose came down 24 cm over its front axle in a crash.
    for (size_t i = 1; i < d.parts.size(); ++i) {
        const PartDef& p = d.parts[i];
        if (p.kind != PartKind::Axle || frames[(size_t)p.parent].empty()) continue;
        const std::vector<FrameRing>& over = frames[(size_t)p.parent];
        const std::vector<int>& E = nodes[i];
        size_t k = 0;
        for (size_t q = 1; q < over.size(); ++q) if (std::fabs(over[q].z - at(E[2]).z) < std::fabs(over[k].z - at(E[2]).z)) k = q;
        const float room = at(over[k].n[0]).y - at(E[2]).y;
        if (room < 0.03f) continue;            // beside the rails, not under them
        keepOff(over[k].n[0], E[2], E[3], E[6], 0.4f * room, lat.groupOfPart[i]);
        keepOff(over[k].n[1], E[3], E[2], E[7], 0.4f * room, lat.groupOfPart[i]);
    }
    // Shells one behind the other: a box that breaks its bolts runs into the cab.
    for (size_t i = 1; i < d.parts.size(); ++i)
        for (size_t j = 1; j < d.parts.size(); ++j) {
            if (i == j || shells[i].empty() || shells[j].empty()) continue;
            const ShellRing &a = shells[i].back(), &b = shells[j].front();     // i ahead of j
            const float clear = a.z - b.z;
            if (clear < 0.0f || clear > 1.0f || a.n[hML] < 0 || a.n[hEnd] < 0) continue;
            for (int n : b.n)
                if (n >= 0) offBack(n, a, std::min(0.03f, 0.5f * clear), lat.groupOfPart[i]);
        }
}

// Seats, a steering wheel: weight on the four nearest nodes of what holds them.
void Generator::spreadLumps() {
    for (size_t i = 1; i < d.parts.size(); ++i) {
        const PartDef& p = d.parts[i];
        if (!nodes[i].empty()) continue;
        const int on = holder(p.parent);
        const Vec3 c = d.toBody(p.center);
        std::vector<std::pair<float, int>> by;
        for (int n : nodes[(size_t)on]) by.push_back({ length(at(n) - c), n });
        std::sort(by.begin(), by.end());
        const size_t n = std::min<size_t>(4, by.size());
        for (size_t k = 0; k < n; ++k) B.nodes[(size_t)by[k].second].w += p.mass / (float)n;
    }
}

// A node whose beams all lie in one plane is a drum skin: nothing holds it
// across that plane and it buzzes for good (STATUS Ф4). Where a def's shapes
// leave one, it is tied to the nearest node out of the plane.
void Generator::outOfPlane() {
    std::vector<std::vector<int>> next(B.nodes.size());
    for (const BeamSpec& b : B.beams)
        if (b.kind != BeamKind::Support && b.kind != BeamKind::Limit) { next[(size_t)b.a].push_back(b.b); next[(size_t)b.b].push_back(b.a); }
    for (size_t i = 0; i < B.nodes.size(); ++i) {
        std::vector<Vec3> dir;
        for (int n : next[i]) dir.push_back(normalize(at(n) - at((int)i)));
        Vec3 nrm;
        float most = 0.0f;
        for (size_t a = 0; a < dir.size(); ++a)
            for (size_t b = a + 1; b < dir.size(); ++b) {
                const Vec3 c = cross(dir[a], dir[b]);
                if (length(c) > most) { most = length(c); nrm = c; }
            }
        nrm = normalizeSafe(nrm, Vec3(1, 0, 0));
        float off = 0.0f;
        for (const Vec3& e : dir) off = std::max(off, std::fabs(dot(e, nrm)));
        if (off > 0.12f) continue;
        // Its own part's or one it is held by already.
        std::vector<char> known(lat.groups.size(), 0);
        known[(size_t)B.nodes[i].g] = 1;
        for (int n : next[i]) known[(size_t)B.nodes[(size_t)n].g] = 1;
        int best = -1;
        float bs = 1e30f;
        for (size_t j = 0; j < B.nodes.size(); ++j) {
            if (j == i || !known[(size_t)B.nodes[j].g] || (B.nodes[j].f & NodeHub) || std::find(next[i].begin(), next[i].end(), (int)j) != next[i].end()) continue;
            const Vec3 r = at((int)j) - at((int)i);
            const float L = length(r), up = std::fabs(dot(r, nrm)) / std::max(L, 1.0e-3f);
            if (L < 0.05f || up < 0.3f) continue;
            const float score = L / (up * up) * (B.nodes[j].g == B.nodes[i].g ? 1.0f : 1.5f);
            if (score < bs) { bs = score; best = (int)j; }
        }
        if (best < 0) continue;
        const bool own = B.nodes[(size_t)best].g == B.nodes[i].g;
        B.beam((int)i, best, own ? BeamKind::Brace : BeamKind::Mount, kBrace, 20.0e3f, B.nodes[i].g, own ? 0.0f : 0.3f);
        next[i].push_back(best);
        next[(size_t)best].push_back((int)i);
    }
}

void Generator::named() {
    int cab = -1;
    for (size_t i = 1; i < d.parts.size() && cab < 0; ++i) if (d.parts[i].kind == PartKind::Cabin) cab = (int)i;
    if (cab >= 0) {
        const std::vector<ShellRing>& R = shells[(size_t)cab];
        lat.bulkhead = R.front().n[hEnd];
        size_t rear = R.size() - 1;
        int seen[2] = { 0, 0 };
        for (size_t i = 1; i < d.parts.size(); ++i) {
            const PartDef& p = d.parts[i];
            if (p.kind != PartKind::Door || p.parent != cab || p.side == 0 || R[0].n[hML] < 0) continue;
            const int sd = p.side < 0 ? 0 : 1, dk = sd + 2 * seen[sd]++;
            auto ringAt = [&](float z) {
                size_t best = 0;
                for (size_t k = 1; k < R.size(); ++k) if (std::fabs(R[k].z - z) < std::fabs(R[best].z - z)) best = k;
                return best;
            };
            const size_t f = ringAt(p.center.z + p.half.z - cg.z), b = ringAt(p.center.z - p.half.z - cg.z);
            if (dk < 4) {
                lat.aperture[dk][0] = R[f].n[sd ? hFR : hFL]; lat.aperture[dk][1] = R[f].n[sd ? hMR : hML];
                lat.aperture[dk][2] = R[b].n[sd ? hFR : hFL]; lat.aperture[dk][3] = R[b].n[sd ? hMR : hML];
            }
            if (dk < 2) rear = b;
        }
        lat.pillarB[0] = R[rear].n[hFL];
        lat.pillarB[1] = R[rear].n[hFR];
        for (const ShellRing& r : R) for (int s : { hIL, hFC, hIR }) lat.cabin.push_back(r.n[s]);
    } else {                                  // a trailer: the frame is all there is to measure from
        const std::vector<FrameRing>& frame = frames[0];
        const FrameRing& m = frame[frame.size() / 2];
        lat.pillarB[0] = m.n[0];
        lat.pillarB[1] = m.n[1];
        for (const FrameRing& r : frame) for (int k = 0; k < 2; ++k) lat.cabin.push_back(r.n[k]);
    }
    if (lat.front.empty()) lat.front = { frames[0][0].n[0], frames[0][0].n[1] };
    int seen[2][2] = {};
    for (const PartDef& p : d.parts) {
        if (p.kind != PartKind::HeadLamp && p.kind != PartKind::TailLamp) continue;
        const int tail = p.kind == PartKind::TailLamp, right = p.side > 0;
        if (seen[tail][right]++) continue;
        const Vec3 c = d.toBody(p.center);
        CarLattice::Lamp L;
        L.id = std::string(tail ? "tail_" : "head_") + (right ? "r" : "l");
        L.part = p.name;
        float bd = 1e30f;
        for (size_t t = 0; t < B.tris.size(); ++t) {
            const TriDef& T = B.tris[t];
            if (T.mat == 1) continue;
            const float dd = lengthSq((at(T.a) + at(T.b) + at(T.c)) / 3.0f - c);
            if (dd < bd) { bd = dd; L.tri = (int)t; }
        }
        if (L.tri >= 0) lat.lamps.push_back(L);
    }
}

void Generator::build(SoftBody& out) {
    lat.groupOfPart.assign(d.parts.size(), -1);
    buildFrame(0);
    for (size_t i = 1; i < d.parts.size(); ++i) {
        const PartDef& p = d.parts[i];
        if (p.kind == PartKind::Frame) buildFrame(i);
        else if (isShell(p.kind)) buildShell(i);
        else if (isBlock(p)) buildBlock(i);
        else if (isPanel(p.kind)) buildPanel(i);
        else if (isBar(p.kind)) buildBar(i);
        else if (isFitting(p.kind)) buildFitting(i);
        else if (isGlass(p.kind)) buildGlass(i);
        hold(i);
    }
    buildLoad();
    buildWheels();
    keepApart();
    named();
    spreadLumps();
    outOfPlane();
    // Every part keeps its own weight. Whatever becomes of that, the body weighs
    // and balances as the def says: a def whose parts do not add up to it bends
    // them further.
    const Vec3 I = vehicleInertia(d);
    B.share(mass, I, true);
    for (float span = 2.5f; span < 30.0f; span *= 2.0f) {
        std::vector<NodeDef> tried = B.nodes;
        if (fitMasses(tried, mass, I, nullptr) < 1.0e-3f) break;
        for (NodeDef& n : B.nodes) if (n.span >= 2.5f) n.span = 2.0f * span;
    }
    // Nor a beam stiffer than its lighter end can stand at a car's sub step:
    // on a node of a kilogram and a half a dozen beams of 4e7 N/m shook a
    // bumper off a standing truck.
    for (BeamSpec& b : B.beams) b.k = std::min(b.k, 8.0e6f * std::min(B.nodes[(size_t)b.a].w, B.nodes[(size_t)b.b].w));
    B.finish(out, mass, I);
}

// What can come off a car besides what its own generator makes: hung on the
// finished body, or on the door that carries it.
void Generator::hangOnCar() {
    lat.groupOfPart.assign(d.parts.size(), -1);
    for (size_t n = 0; n < B.nodes.size(); ++n)
        if (B.nodes[n].f & NodeSurface && lat.groups[(size_t)B.nodes[n].g].kind == "body") nodes[0].push_back((int)n);
    for (size_t i = 1; i < d.parts.size(); ++i) {
        const PartDef& p = d.parts[i];
        const int has = lat.groupOf(groupKind(p));
        if (p.kind == PartKind::Door && has >= 0)
            for (size_t n = 0; n < B.nodes.size(); ++n) if (B.nodes[n].g == has) nodes[i].push_back((int)n);
        if (has >= 0 || !ownOnCar(p.kind)) continue;
        if (isPanel(p.kind)) buildPanel(i);
        else buildFitting(i);
    }
}

} // namespace

void carHangs(const VehicleDef& d, CarDims& c) {
    auto weight = [&](int part) {              // with everything on it
        std::vector<char> in(d.parts.size(), 0);
        float kg = 0.0f;
        for (size_t i = (size_t)part; i < d.parts.size(); ++i) {
            in[i] = (int)i == part || (d.parts[i].parent >= 0 && in[(size_t)d.parts[i].parent]);
            if (in[i] && ((int)i == part || !ownOnCar(d.parts[i].kind))) kg += d.parts[i].mass;
        }
        return kg;
    };
    const int front = d.part("door_fl"), rear = d.part("door_rl"), hood = d.firstOf(PartKind::Hood);
    const int bf = d.firstOf(PartKind::BumperFront), br = d.firstOf(PartKind::BumperRear);
    if (front >= 0) c.doorKg[0] = weight(front);
    if (rear >= 0) c.doorKg[1] = weight(rear);
    if (hood >= 0) c.hoodKg = weight(hood);
    if (bf >= 0) c.bumperKg[0] = weight(bf);
    if (br >= 0) c.bumperKg[1] = weight(br);
    const int rad = d.firstOf(PartKind::Radiator);
    if (rad >= 0) c.radiatorKg = weight(rad);
    c.wheelKg = d.axles[0].wheelMass;
    if (front >= 0 && d.parts[(size_t)front].joint.latchStrength > 0.0f) c.doorLatch = d.parts[(size_t)front].joint.latchStrength;
    for (PartKind k : { PartKind::Engine, PartKind::Gearbox }) {
        const int i = d.firstOf(k);
        if (i < 0) continue;
        const PartDef& p = d.parts[(size_t)i];
        CarDims::Lump& l = k == PartKind::Engine ? c.engineBox : c.gearbox;
        l.at = d.toBody(p.center);
        l.half = p.half;
        l.kg = p.mass;
    }
}

bool buildVehicleLattice(const VehicleDef& d, SoftBody& out, CarLattice& lat) {
    if (d.axles.empty() || d.parts.empty() || d.parts[0].kind != PartKind::Frame) return false;
    lat = CarLattice();
    // A car's body in three pieces has a generator of its own, with a crash
    // tuned to a car's. A bus is one long shell on a low floor: as a truck.
    if (d.frame == FrameKind::Unibody && d.axles.size() == 2 && d.hasPowertrain && d.firstOf(PartKind::FrontEnd) >= 0) {
        CarDims c = carDims(carChassis(d.powertrain), d.powertrain);
        carHangs(d, c);
        buildCarLattice(c, out, lat, [&](Build& B) { Generator(d, lat, B).hangOnCar(); });
        nameCarParts(d, lat);
        return true;
    }
    Build B(lat);
    Generator(d, lat, B).build(out);
    return true;
}

} // namespace pm
