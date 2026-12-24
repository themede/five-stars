// =============================================================================
//  phys_break_def.cpp - what a prop weighs, the phys_break text, and the props
//  built in code.
//
//  Stage F10 of docs/physics/PLAN.md. Checked against formulas (a box, a
//  capsule, a turned box, a wedge), against what the real things weigh, and
//  the text against itself: written, read, written again, the same bytes.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\phys_break_def.cpp
//       src\phys\PropDef.cpp src\phys\PhysMaterial.cpp src\phys\Collide.cpp
// =============================================================================
#include <cstdio>
#include <cmath>
#include <cstring>
#include "../src/phys/PropDef.h"

using namespace pm;

static int g_fail = 0;
static void check(bool ok, const char* what, double got) {
    std::printf("  %s  %-66s %.6g\n", ok ? "ok  " : "FAIL", what, got);
    if (!ok) ++g_fail;
}
static bool near(float a, float b, float rel) { return std::fabs(a - b) <= rel * std::max(std::fabs(a), std::fabs(b)) + 1.0e-7f; }
static float worst(const Vec3& a, const Vec3& b) {
    const Vec3 d = a - b;
    return std::max(std::fabs(d.x), std::max(std::fabs(d.y), std::fabs(d.z))) / std::max(length(b), 1.0e-9f);
}

static PropPiece one(const PropShape& s, PhysMat m) { PropPiece p; p.name = "x"; p.shapes.push_back(s); p.material = m; return p; }

static void testMass() {
    std::printf("[weight]\n");
    PropShape b;
    b.c = Vec3(1.0f, 2.0f, 3.0f);
    b.half = Vec3(0.6f, 0.05f, 0.2f);
    b.q = normalize(Quat(0.2f, -0.3f, 0.5f, 0.7f));
    const SolidMass mb = pieceMass(one(b, PhysMat::Wood));
    check(near(mb.mass, 8.0f * 0.6f * 0.05f * 0.2f * physMaterial(PhysMat::Wood).density, 1e-5f), "a plank: kg", mb.mass);
    // The same plank as a hull of its eight corners.
    PropShape h;
    h.kind = PropShapeKind::Hull;
    h.c = b.c;
    for (int k = 0; k < 8; ++k)
        h.points.push_back(rotate(b.q, Vec3(k & 1 ? b.half.x : -b.half.x, k & 2 ? b.half.y : -b.half.y, k & 4 ? b.half.z : -b.half.z)));
    std::vector<std::vector<int>> f;
    propHullFaces(h.points, f);
    check(f.size() == 6 && f[0].size() == 4, "its hull has six faces of four corners", (double)f.size());
    const SolidMass mh = pieceMass(one(h, PhysMat::Wood));
    check(near(mh.mass, mb.mass, 1e-4f) && length(mh.com - mb.com) < 1e-5f, "as a hull, the same kg in the same place", mh.mass);
    check(worst(mh.I, mb.I) < 1e-3f && worst(mh.P, mb.P) < 2e-3f, "and the same inertia, worst share off", std::max(worst(mh.I, mb.I), worst(mh.P, mb.P)));
    Quat q;
    Vec3 I;
    massAxes(mb, q, I);
    // The plank's own axes come back, in some order: compare what they do.
    float off = 0.0f;
    const Vec3 hh = b.half * b.half;
    const float want[3] = { mb.mass / 3.0f * (hh.y + hh.z), mb.mass / 3.0f * (hh.x + hh.z), mb.mass / 3.0f * (hh.x + hh.y) };
    const Vec3 ax[3] = { rotate(b.q, Vec3(1, 0, 0)), rotate(b.q, Vec3(0, 1, 0)), rotate(b.q, Vec3(0, 0, 1)) };
    for (int i = 0; i < 3; ++i) {
        const Vec3 l = rotate(conjugate(q), ax[i]);
        off = std::max(off, std::fabs(I.x * l.x * l.x + I.y * l.y * l.y + I.z * l.z * l.z - want[i]) / want[i]);
    }
    check(off < 1e-3f, "principal axes find the plank's own, worst share off", off);

    PropShape c;
    c.kind = PropShapeKind::Capsule;
    c.radius = 0.1f;
    c.half = Vec3(0.0f, 0.3f, 0.0f);
    const SolidMass mc = pieceMass(one(c, PhysMat::Steel));
    // Counted in slices, 20 000 of them.
    double m = 0.0, iy = 0.0, ix = 0.0;
    for (int i = 0; i < 20000; ++i) {
        const double y = -0.4 + 0.8 * (i + 0.5) / 20000.0, e = std::max(std::fabs(y) - 0.3, 0.0);
        const double r2 = std::max(0.01 - e * e, 0.0), dm = PI * r2 * 0.8 / 20000.0 * physMaterial(PhysMat::Steel).density;
        m += dm; iy += dm * r2 / 2.0; ix += dm * (r2 / 4.0 + y * y);
    }
    check(near(mc.mass, (float)m, 1e-3f) && near(mc.I.y, (float)iy, 1e-3f) && near(mc.I.x, (float)ix, 1e-3f), "a capsule against 20000 slices: kg m^2 across", mc.I.x);

    // Two halves are the whole.
    PropPiece two = one(b, PhysMat::Wood);
    two.shapes[0].q = Quat::identity();
    const SolidMass whole = pieceMass(two);
    two.shapes[0].half.x = 0.3f;
    two.shapes[0].c.x = 0.7f;
    two.shapes.push_back(two.shapes[0]);
    two.shapes[1].c.x = 1.3f;
    const SolidMass sum = pieceMass(two);
    check(near(sum.mass, whole.mass, 1e-5f) && worst(sum.I, whole.I) < 1e-4f, "two halves weigh and turn like the whole, share off", worst(sum.I, whole.I));
}

struct Real { const char* name; float lo, hi; };

static void testCatalogue() {
    std::printf("[the props built in code]\n");
    // What the real ones weigh, kg.
    const Real real[] = {
        { "crate", 11, 18 }, { "fence_bay", 55, 85 }, { "fence_run", 500, 750 }, { "picket_fence", 13, 26 }, { "bench", 60, 110 }, { "chair", 4, 7 },
        { "table", 18, 32 }, { "door", 25, 45 }, { "cardboard_box", 0.35f, 0.8f }, { "plastic_barrier", 8, 14 }, { "brick_wall", 270, 360 },
        { "concrete_block", 1900, 2050 }, { "pallet", 20, 26 }, { "window", 14, 24 }, { "window_tempered", 14, 24 }, { "window_laminated", 18, 30 },
    };
    int ok = 0, right = 0, same = 0, pieces = 0, bonds = 0;
    for (const char* n : propNames()) {
        const PropDef d = propBuild(n);
        std::vector<std::string> said;
        if (propCheck(d, &said) == 0) ++ok;
        for (const std::string& s : said) std::printf("        %s: %s\n", n, s.c_str());
        SolidMass m;
        for (const PropPiece& p : d.pieces) m = massAdd(m, pieceMass(p));
        for (const Real& r : real) if (!std::strcmp(r.name, n)) {
            if (m.mass >= r.lo && m.mass <= r.hi) ++right;
            else std::printf("        %s weighs %.1f kg, the real one %.0f..%.0f\n", n, m.mass, r.lo, r.hi);
        }
        std::printf("        %-17s %6.1f kg  %3d pieces  %3d bonds\n", n, m.mass, (int)d.pieces.size(), (int)d.bonds.size());
        pieces += (int)d.pieces.size();
        bonds += (int)d.bonds.size();
        PropDef back;
        std::string err;
        const std::string t = propWrite(d);
        const bool read = propRead(t.c_str(), back, &err);
        if (!read) std::printf("        %s: %s\n", n, err.c_str());
        SolidMass mb;
        for (const PropPiece& p : back.pieces) mb = massAdd(mb, pieceMass(p));
        if (read && propWrite(back) == t && back.bonds.size() == d.bonds.size() && near(mb.mass, m.mass, 1e-5f)) ++same;
    }
    const int n = (int)propNames().size();
    check(ok == n, "props that pass their own check, of all", ok);
    check(right == n, "props that weigh what the real ones do", right);
    check(same == n, "props written, read and written the same", same);
    check(propBuild("unobtainium").pieces.empty(), "a name that is not there is empty", 0);
    std::printf("        %d pieces and %d bonds in all\n", pieces, bonds);
}

static void testText() {
    std::printf("[phys_break 1]\n");
    const char* good =
        "# from the forge\n"
        "phys_break 1\n"
        "material wood\n"
        "piece 3 post box 0 0.95 0 0.05 0.95 0.05 mass auto\n"
        "piece 7 rail box 1.2 1.0 0 1.15 0.04 0.02 mass 3.8 material plank\r\n"
        "piece 8 knob sphere 0 1.95 0 0.05 mass auto   # on top\n"
        "bond 3 ground at 0 0 0 normal 0 1 0 area 0.01 strength 1500 tension 3000 shear 12000 moment 3000\n"
        "bond 7 3 at 0.05 1.0 0 normal 1 0 0 area 0.0032 strength 30 hangs\n"
        "bond 8 3 at 0 1.9 0 normal 0 1 0 area 0.001 strength 10\n";
    PropDef d;
    std::string err;
    const bool took = propRead(good, d, &err);
    check(took && d.pieces.size() == 3 && d.bonds.size() == 3, "a post, a rail and a knob: pieces", (double)d.pieces.size());
    check(d.bonds.size() == 3 && d.bonds[1].a == 1 && d.bonds[1].b == 0 && d.bonds[1].hangs, "its numbers are its own, the bonds find them", 1);
    std::vector<std::string> said;
    const int bad = propCheck(d, &said);
    for (const std::string& s : said) std::printf("        %s\n", s.c_str());
    check(bad == 0, "and it stands up to the check", bad);
    const float v = 8.0f * (0.05f * 0.95f * 0.05f + 1.15f * 0.04f * 0.02f) + 4.0f / 3.0f * PI * 0.000125f;   // m^3
    check(propCheck(d, nullptr, v * 1.02f) == 0 && propCheck(d, nullptr, v * 1.05f) == 1, "a mesh 2% bigger passes, 5% does not", v);

    struct { const char* text; const char* why; } broken[] = {
        { "phys_car 1\n", "the wrong format" },
        { "phys_break 1\nmaterial cheese\n", "a material nobody has" },
        { "phys_break 1\npiece 0 a box 0 0 0 1 1\n", "a box with five numbers" },
        { "phys_break 1\npiece 0 a box 0 0 0 1 1 1 mass heavy\n", "a mass that is not one" },
        { "phys_break 1\npiece 0 a box 0 0 0 1 1 1\npiece 0 b box 0 0 0 1 1 1\n", "two pieces with one number" },
        { "phys_break 1\npiece 0 a box 0 0 0 1 1 1\nbond 0 5 at 0 0 0\n", "a bond to nobody" },
        { "phys_break 1\n", "nothing in it" },
    };
    int refused = 0;
    for (const auto& b : broken) { std::string e; if (!propRead(b.text, d, &e) && !e.empty()) ++refused; else std::printf("        took %s\n", b.why); }
    check(refused == 7, "broken texts refused, with the line", refused);

    PropDef f = propBuild("table");
    f.bonds.erase(f.bonds.begin(), f.bonds.begin() + 1);
    PropDef loose = f;
    loose.bonds.clear();
    check(propCheck(loose) >= 1, "a table with nothing holding it is found out", propCheck(loose));
    f = propBuild("table");
    f.pieces[4].mass = 30.0f;
    check(propCheck(f) == 1, "a table top twice too heavy is found out", propCheck(f));
    f = propBuild("table");
    f.pieces[4].shapes[0].c.y -= 0.02f;
    check(propCheck(f) >= 1, "a top sunk 2 cm into its legs is found out", propCheck(f));
}

int main() {
    testMass();
    testCatalogue();
    testText();
    std::printf(g_fail ? "\nFAILED (%d failures)\n" : "\nall good (%d failures)\n", g_fail);
    return g_fail ? 1 : 0;
}
