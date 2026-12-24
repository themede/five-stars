// =============================================================================
//  veh_shell.cpp - what is seen of a vehicle (src/game/VehicleShell.h), on the CPU.
//
//  Every vehicle of the catalogue, built from its def alone:
//    * something stands in every slot, faces the way its normals say, stays by
//      its part's box and inside the vehicle's own size;
//    * with no lattice it stands as the def has it; a door opened by hand takes
//      its glass and its mirror along and nothing else;
//    * on a lattice, the vehicle turned and moved takes every vertex exactly
//      along; a hinged part swung swings alone; a part torn off and thrown
//      away goes in one piece and pulls at nothing that stayed;
//    * a model in a slot goes where the plain panel in that slot goes, to a
//      tenth of a millimetre, whatever the lattice does; taking it out brings
//      the panel back; a slot nobody has is refused.
//  Then a hatchback into a wall at 60 km/h, drawn by its shell.
//
//  The cars stand on their own lattices (VehicleLattice.h). What has none yet
//  gets one made here: eight nodes in the corners of each solid part's box,
//  bolted to the part it is on. It is there to move the shell, not to crash.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /DUNICODE /D_UNICODE tests\veh_shell.cpp
//       src\game\VehicleShell.cpp src\game\VehiclePanels.cpp src\game\PanelKit.cpp
//       src\game\CarSkin.cpp src\game\CarBody.cpp src\damage\VehicleDamage.cpp src\damage\Deform.cpp
//       src\vehicle\VehicleDef.cpp src\phys\VehicleLattice.cpp
//       src\render\Renderer.cpp src\render\ShaderUtil.cpp src\render\PostFX.cpp src\render\IBL.cpp
//       src\render\Textures.cpp src\render\SSAO.cpp src\render\Shadows.cpp src\render\Png.cpp
//       src\render\Jpeg.cpp src\gpu\Gfx.cpp src\gpu\Vk.cpp /I "%VULKAN_SDK%\Include"
//       src\phys\SkinBind.cpp src\phys\CarLattice.cpp src\phys\CarHybrid.cpp src\phys\Static.cpp
//       src\phys\Soft.cpp src\phys\Rigid.cpp src\phys\Collide.cpp src\phys\World.cpp src\phys\Jobs.cpp
//       src\vehicle\Chassis.cpp src\vehicle\Drivetrain.cpp src\vehicle\Engine.cpp
//       /Fobuild\tobj\ /Fe:build\veh_shell.exe /link user32.lib gdi32.lib
// =============================================================================
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>
#include "../src/game/CarSkin.h"          // carSpaceNodes
#include "../src/game/VehicleShell.h"
#include "../src/phys/VehicleLattice.h"
#include "phys_car.h"

using namespace pm;

static int g_fail = 0;
static void check(bool ok, const std::string& what, double got, const char* want) {
    std::printf("  %s  %-72s %-9.5g (%s)\n", ok ? "ok  " : "FAIL", what.c_str(), got, want);
    if (!ok) ++g_fail;
}

static float angleDeg(const Vec3& a, const Vec3& b) {
    // atan2: acos cannot tell a hundredth of a degree from none.
    return std::atan2(length(cross(a, b)), dot(a, b)) * 180.0f / PI;
}

// --------------------------------------------------------------- lattices ---
struct Rig {
    SoftBody b;
    CarLattice lat;
    std::vector<Vec3> rest;
    bool own = false;           // the vehicle's own, not one made here
};

// Glass hangs on its frame's nodes; the rest is solid enough to have some.
static bool hasNodes(PartKind k) {
    return k != PartKind::Windscreen && k != PartKind::RearWindow && k != PartKind::SideWindow && k != PartKind::HeadLamp &&
           k != PartKind::TailLamp && k != PartKind::Mirror && k != PartKind::Indicator;
}

static void boxLattice(const VehicleDef& d, Rig& r) {
    r.b.clear();
    r.lat = CarLattice();
    r.lat.groupOfPart.assign(d.parts.size(), -1);
    std::vector<std::vector<int>> nodes(d.parts.size());
    auto beam = [&](int a, int b, BeamKind kind, int group) {
        BeamSpec s;
        s.a = a; s.b = b; s.kind = kind; s.group = group;
        r.b.addBeam(s);
    };
    for (size_t i = 0; i < d.parts.size(); ++i) {
        const PartDef& p = d.parts[i];
        r.lat.groups.push_back({ p.name, p.name });
        r.lat.groupOfPart[i] = (int)i;
        if (!hasNodes(p.kind)) continue;
        for (int c = 0; c < 8; ++c) {
            const Vec3 k(c & 1 ? 1.0f : -1.0f, c & 2 ? 1.0f : -1.0f, c & 4 ? 1.0f : -1.0f);
            const Vec3 h(std::max(p.half.x, 0.02f), std::max(p.half.y, 0.02f), std::max(p.half.z, 0.02f));
            nodes[i].push_back(r.b.addNode(d.toBody(p.center + rotate(p.rot, h * k)), p.mass / 8, 0.0f, (int)i));
        }
        for (int a = 0; a < 8; ++a) for (int b = a + 1; b < 8; ++b) beam(nodes[i][(size_t)a], nodes[i][(size_t)b], BeamKind::Frame, (int)i);
        int on = p.parent;
        while (on >= 0 && nodes[(size_t)on].empty()) on = d.parts[(size_t)on].parent;
        if (on >= 0) for (int c = 0; c < 8; ++c) beam(nodes[i][(size_t)c], nodes[(size_t)on][(size_t)c], BeamKind::Mount, (int)i);
    }
    const std::vector<VehicleSlot> slots = vehicleSlots(d);
    for (const VehicleSlot& s : slots) {
        if (s.wheel < 0) continue;
        const int g = (int)r.lat.groups.size();
        r.lat.groups.push_back({ s.name, "wheel" });
        const Vec3 out = rotate(s.rot, Vec3(0.12f, 0, 0));
        r.lat.wheelGroup[s.wheel] = g;
        r.lat.hubIn[s.wheel] = r.b.addNode(d.toBody(s.origin - out), 20.0f, 0.0f, g);
        r.lat.hubOut[s.wheel] = r.b.addNode(d.toBody(s.origin + out), 20.0f, 0.0f, g);
        beam(r.lat.hubIn[s.wheel], r.lat.hubOut[s.wheel], BeamKind::Frame, g);
        for (int c = 0; c < 8; ++c) beam(c & 1 ? r.lat.hubIn[s.wheel] : r.lat.hubOut[s.wheel], nodes[0][(size_t)c], BeamKind::Mount, g);
    }
    r.b.setGroupCount((int)r.lat.groups.size());
    r.b.finalize();
}

static void makeRig(const VehicleDef& d, Rig& r) {
    r.own = buildVehicleLattice(d, r.b, r.lat);
    if (!r.own) boxLattice(d, r);
    r.rest = r.b.x;
}

// ---------------------------------------------------------------- helpers ---
// Every vertex of what is in a slot, where it is seen, car space.
static std::vector<Vec3> seen(const VehicleShell& s, int slot) {
    std::vector<Vec3> out;
    for (int i = 0; i < s.pieceCount(); ++i) {
        if (s.piece(i).slot != slot) continue;
        const Mat4 m = s.matrix(i);
        for (const SimpleVertex& v : s.verts(i)) out.push_back(transformPoint(m, v.pos));
    }
    return out;
}
static std::vector<std::vector<Vec3>> seenAll(const VehicleShell& s) {
    std::vector<std::vector<Vec3>> all;
    for (size_t i = 0; i < s.slots().size(); ++i) all.push_back(seen(s, (int)i));
    return all;
}
static std::vector<std::vector<Vec3>> normalsAll(const VehicleShell& s) {
    std::vector<std::vector<Vec3>> all(s.slots().size());
    for (int i = 0; i < s.pieceCount(); ++i) {
        const Mat4 m = s.matrix(i);
        for (const SimpleVertex& v : s.verts(i)) all[(size_t)s.piece(i).slot].push_back(normalizeSafe(transformPoint(m, v.nrm) - transformPoint(m, Vec3()), Vec3(0, 1, 0)));
    }
    return all;
}
// The furthest any vertex is from where `at` says; 1e9 if there are not as many.
static float furthest(const std::vector<Vec3>& got, const std::vector<Vec3>& from, const std::function<Vec3(const Vec3&)>& at) {
    if (got.size() != from.size()) return 1.0e9f;
    float w = 0.0f;
    for (size_t i = 0; i < got.size(); ++i) w = std::max(w, length(got[i] - at(from[i])));
    return w;
}
static Vec3 still(const Vec3& p) { return p; }

// Whether `slot` is `root`, or stands on it.
static bool on(const VehicleDef& d, int slot, int root) {
    for (int k = slot; k >= 0 && k < (int)d.parts.size(); k = d.parts[(size_t)k].parent) if (k == root) return true;
    return false;
}

// ------------------------------------------------------------------ panels --
// How far outside a part's box a point is.
static float outOf(const PartDef& q, const Vec3& at) {
    const Vec3 l = rotate(conjugate(q.rot), at - q.center);
    return length(Vec3(std::max(std::fabs(l.x) - q.half.x, 0.0f), std::max(std::fabs(l.y) - q.half.y, 0.0f), std::max(std::fabs(l.z) - q.half.z, 0.0f)));
}

static void testPanels() {
    std::printf("[a plain panel in every slot]\n");
    int empty = 0, sick = 0, turned = 0, tris = 0, most = 0, wheelsOff = 0;
    float out = 0.0f, wide = 0.0f, high = 0.0f, lng = 0.0f, low = 1.0e9f;
    std::string who, whoWide, whoHigh, whoLong, whoLow;
    for (const std::string& name : vehicleNames()) {
        const VehicleDef d = vehicleDef(name);
        VehicleShell s;
        s.build(d, usualPaint(d));
        std::vector<int> count(s.slots().size(), 0);
        int all = 0;
        for (int i = 0; i < s.pieceCount(); ++i) {
            const ShellPiece& p = s.piece(i);
            const VehicleSlot& sl = s.slots()[(size_t)p.slot];
            const Mat4 m = s.matrix(i);
            const Vec3 back = d.toBody(Vec3()) * -1.0f;
            count[(size_t)p.slot] += (int)p.mesh.idx.size() / 3;
            for (uint32_t k : p.mesh.idx) if (k >= p.mesh.verts.size()) ++sick;
            for (const SimpleVertex& v : p.mesh.verts) {
                const Vec3 at = transformPoint(m, v.pos) + back;      // def axes
                if (!std::isfinite(at.x + at.y + at.z) || std::fabs(length(v.nrm) - 1.0f) > 0.01f) { ++sick; continue; }
                if (sl.wheel >= 0) continue;
                const PartDef& q = d.parts[(size_t)sl.part];
                // Its own box, or one it is bolted to or beside (a door's frame
                // goes round its window, an arch reaches back to the cabin);
                // a bumper's corners lie along whatever the body's side is there.
                const bool bumper = q.kind == PartKind::BumperFront || q.kind == PartKind::BumperRear;
                float o = 1.0e9f;
                for (size_t k = 0; k < d.parts.size(); ++k)
                    if (bumper || (int)k == sl.part || (int)k == q.parent || d.parts[k].parent == sl.part || d.parts[k].parent == q.parent) o = std::min(o, outOf(d.parts[k], at));
                if (o > out) { out = o; who = name + " " + q.name; }
                if (q.kind != PartKind::Mirror && std::fabs(at.x) - 0.5f * d.width > wide) { wide = std::fabs(at.x) - 0.5f * d.width; whoWide = name + " " + q.name; }
                if (at.y - d.height > high) { high = at.y - d.height; whoHigh = name + " " + q.name; }
                if (at.y < low) { low = at.y; whoLow = name + " " + q.name; }
                const float past = std::max(at.z - d.zFront, (d.zFront - d.length) - at.z);
                if (past > lng) { lng = past; whoLong = name + " " + q.name; }
            }
            for (size_t t = 0; t + 2 < p.mesh.idx.size(); t += 3) {
                const SimpleVertex &a = p.mesh.verts[p.mesh.idx[t]], &b = p.mesh.verts[p.mesh.idx[t + 1]], &c = p.mesh.verts[p.mesh.idx[t + 2]];
                if (dot(cross(b.pos - a.pos, c.pos - a.pos), a.nrm + b.nrm + c.nrm) < -1.0e-9f) ++turned;
            }
        }
        for (size_t i = 0; i < count.size(); ++i) { if (count[i] == 0) { ++empty; std::printf("        nothing in %s %s\n", name.c_str(), s.slots()[i].name.c_str()); } all += count[i]; }
        // Wheels: as big as the tyre says, as wide as one or two of them, on the road.
        for (size_t i = d.parts.size(); i < s.slots().size(); ++i) {
            const VehicleSlot& sl = s.slots()[i];
            const AxleDef* a = &d.axles[0];
            for (const AxleDef& x : d.axles) if (std::fabs(x.z - sl.origin.z) < 0.01f) a = &x;
            float r = 0.0f, x0 = 1e9f, x1 = -1e9f;
            for (const Vec3& p : seen(s, (int)i)) {
                const Vec3 l = p - d.toBody(sl.origin);
                r = std::max(r, std::sqrt(l.y * l.y + l.z * l.z));
                x0 = std::min(x0, l.x); x1 = std::max(x1, l.x);
            }
            const float w = x1 - x0;
            const bool ok = std::fabs(r / a->tyreRadius - 1.0f) < 0.02f && (a->dual ? w > 2.0f * a->tyreWidth && w < 2.6f * a->tyreWidth : w > 0.9f * a->tyreWidth && w < 1.25f * a->tyreWidth);
            if (!ok) { ++wheelsOff; std::printf("        %s %s: radius %.3f for %.3f, %.3f wide for %.3f%s\n", name.c_str(), sl.name.c_str(), r, a->tyreRadius, w, a->tyreWidth, a->dual ? " x2" : ""); }
        }
        std::printf("        %-13s %3d slots, %3d pieces, %5d triangles\n", name.c_str(), (int)s.slots().size(), s.pieceCount(), all);
        tris += all; most = std::max(most, all);
    }
    check(empty == 0, "slots with nothing in them", empty, "0");
    check(sick == 0, "vertices that are no numbers, or have no normal", sick, "0");
    check(turned == 0, "triangles facing away from their normals", turned, "0");
    check(wheelsOff == 0, "wheels that are not the size of their tyres", wheelsOff, "0");
    // What is hit is the boxes: metal a hand outside them would be hit through.
    check(out < 0.10f, "furthest a panel is from its box and its neighbours', m: " + who, out, "< 0.10");
    check(wide < 0.05f, "past the vehicle's width, mirrors aside, m: " + whoWide, wide, "< 0.05");
    check(high < 0.05f, "over its height, m: " + whoHigh, high, "< 0.05");
    check(lng < 0.05f, "past its ends, m: " + whoLong, lng, "< 0.05");
    check(low > 0.0f, "lowest thing but the wheels, over the road, m: " + whoLow, low, "> 0");
    // A plain vehicle is a stand-in: it must not cost what a model does.
    check(most < 20000, "triangles in the heaviest of them", most, "< 20000");
}

// ---------------------------------------------------------------- pictures --
// A square metre of any picture is a square metre on every panel, and a
// normal map leans the way the metal does.
static void testUnwrap() {
    std::printf("[the panels unwrapped]\n");
    double all = 0.0, squeezed = 0.0, turned = 0.0, mirrored = 0.0;
    double byKind[(int)PartKind::Count + 1] = {};
    for (const std::string& name : vehicleNames()) {
        const VehicleDef d = vehicleDef(name);
        VehicleShell s;
        s.build(d, usualPaint(d));
        for (int i = 0; i < s.pieceCount(); ++i) {
            const SimpleMeshData& m = s.piece(i).mesh;
            const VehicleSlot& sl = s.slots()[(size_t)s.piece(i).slot];
            const int kind = sl.part >= 0 ? (int)d.parts[(size_t)sl.part].kind : (int)PartKind::Count;
            for (size_t t = 0; t + 2 < m.idx.size(); t += 3) {
                const SimpleVertex* v[3] = { &m.verts[m.idx[t]], &m.verts[m.idx[t + 1]], &m.verts[m.idx[t + 2]] };
                const Vec3 e = v[1]->pos - v[0]->pos, f = v[2]->pos - v[0]->pos;
                const float ue = v[1]->uv[0] - v[0]->uv[0], ve = v[1]->uv[1] - v[0]->uv[1], uf = v[2]->uv[0] - v[0]->uv[0], vf = v[2]->uv[1] - v[0]->uv[1];
                const float det = ue * vf - uf * ve, area = 0.5f * length(cross(e, f));
                all += area;
                if (std::fabs(det) < 1.0e-9f) { squeezed += area; byKind[kind] += area; continue; }
                const Vec3 U = (e * vf - f * ve) / det, V = (f * ue - e * uf) / det;     // a metre of u, of v
                const float lu = length(U), lv = length(V);
                if (std::max(lu, lv) > 1.25f || std::min(lu, lv) < 0.80f) { squeezed += area; byKind[kind] += area; }
                for (const SimpleVertex* x : v) {
                    const Vec3 T((float)x->tan[0], (float)x->tan[1], (float)x->tan[2]);
                    if (dot(normalizeSafe(T, Vec3()), U / lu) < 0.94f) turned += area / 3;
                    if (dot(cross(x->nrm, T) * (float)x->tan[3], V) <= 0.0f) mirrored += area / 3;
                }
            }
        }
    }
    int worst = 0;
    for (int k = 0; k <= (int)PartKind::Count; ++k) if (byKind[k] > byKind[worst]) worst = k;
    std::printf("        %.0f m2 of panels; most of what is squeezed is on %s: %.1f m2\n", all, worst == (int)PartKind::Count ? "wheels" : partKindName((PartKind)worst), byKind[worst]);
    check(squeezed / all < 0.03, "unwrapped a quarter too big or small, share of the area", squeezed / all, "< 0.03");
    check(turned / all < 0.03, "tangents 20 degrees off the way u grows, share", turned / all, "< 0.03");
    check(mirrored / all < 0.001, "a dent would light as a bump, share", mirrored / all, "< 0.001");
}

// ----------------------------------------------------------- with no nodes --
static void testByHand() {
    std::printf("[no lattice: as the def has it, and opened by hand]\n");
    int opened = 0, moved = 0;
    float worst = 0.0f, stray = 0.0f;
    for (const std::string& name : vehicleNames()) {
        const VehicleDef d = vehicleDef(name);
        VehicleShell s;
        s.build(d, usualPaint(d));
        // A lattice that never heard of the def's parts binds nothing.
        Rig other;
        makeRig(vehicleDef("hatch"), other);
        other.lat.groupOfPart.clear();
        s.bind(other.b, other.lat, other.rest);
        if (s.bound()) ++g_fail;
        const auto was = seenAll(s);
        for (size_t i = 0; i < d.parts.size(); ++i) {
            const PartJoint& j = d.parts[i].joint;
            if (j.kind != HoldKind::Hinged || j.open <= 0.0f) continue;
            ++opened;
            const Quat q = Quat::axisAngle(normalize(j.axis), j.open);
            const Vec3 pin = d.toBody(s.slots()[i].origin);
            s.hold((int)i, q, Vec3());
            for (size_t k = 0; k < s.slots().size(); ++k) {
                const bool with = on(d, (int)k, (int)i);
                const float e = furthest(seen(s, (int)k), was[k], [&](const Vec3& p) { return with ? pin + rotate(q, p - pin) : p; });
                if (with) { ++moved; worst = std::max(worst, e); }
                else stray = std::max(stray, e);
            }
            s.hold((int)i, Quat::identity(), Vec3());
        }
    }
    std::printf("        %d hinged parts opened, %d slots went with them\n", opened, moved);
    check(opened > 40 && moved > opened, "doors that took something along (glass, mirrors)", moved - opened, "> 0");
    check(worst < 1.0e-4f, "what an opened part carries, off its place, m", worst, "< 0.0001");
    check(stray < 1.0e-5f, "what it does not carry, moved, m", stray, "0");
}

// ----------------------------------------------------------------- lattice --
struct Moved { float pos = 0.0f, nrm = 0.0f, stray = 0.0f; std::string who, whoStray; int n = 0; };

// How far a part's nodes are from standing in one row, m: with little of it,
// nothing says which way up the part is.
static float offRow(const std::vector<Vec3>& rest, const std::vector<int>& nodes) {
    if (nodes.empty()) return 0.0f;
    int a = nodes[0], b = nodes[0];
    for (int i : nodes) for (int j : nodes)
        if (lengthSq(rest[(size_t)i] - rest[(size_t)j]) > lengthSq(rest[(size_t)a] - rest[(size_t)b])) { a = i; b = j; }
    const Vec3 dir = normalizeSafe(rest[(size_t)b] - rest[(size_t)a], Vec3());
    float w = 0.0f;
    for (int i : nodes) w = std::max(w, length(cross(rest[(size_t)i] - rest[(size_t)a], dir)));
    return w;
}

// How much the distances within a cloud of points have changed.
static float outOfShape(const std::vector<Vec3>& now, const std::vector<Vec3>& was) {
    float w = 0.0f;
    const size_t n = was.size();
    for (size_t step : { (size_t)1, n / 7 + 1, n / 2 + 1 })
        for (size_t i = 0; i < n; ++i) {
            const size_t j = (i + step) % n;
            w = std::max(w, std::fabs(length(now[i] - now[j]) - length(was[i] - was[j])));
        }
    return w;
}

static void testOnNodes() {
    std::printf("[on its nodes: moved whole, a part swung, a part torn off]\n");
    Moved whole, swung, torn;
    int bound = 0, lone = 0, unsure = 0;
    float bent = 0.0f, creased = 0.0f, slack = 0.0f;
    std::string whoBent, whoCreased, whoUnsure;
    for (const std::string& name : vehicleNames()) {
        const VehicleDef d = vehicleDef(name);
        Rig r;
        makeRig(d, r);
        VehicleShell s;
        s.build(d, usualPaint(d));
        s.bind(r.b, r.lat, r.rest);
        bound += s.bound() ? 1 : 0;
        for (size_t i = 0; i < d.parts.size(); ++i) lone += s.carrier((int)i) < 0 ? 1 : 0;
        s.pose(r.rest);
        const auto was = seenAll(s), nrm = normalsAll(s);

        // The whole thing turned over and moved, two turns a second drawn at
        // 60 frames: the turns are found from the last frame's.
        Quat q;
        Vec3 t;
        for (int f = 1; f <= 12; ++f) {
            q = Quat::axisAngle(normalize(Vec3(0.3f, 1.0f, -0.5f)), 0.21f * f);
            t = Vec3(0.06f, 0.02f, -0.08f) * (float)f;
            std::vector<Vec3> x = r.rest;
            for (Vec3& p : x) p = rotate(q, p) + t;
            s.pose(x);
        }
        const auto now = normalsAll(s);
        for (size_t k = 0; k < was.size(); ++k) {
            const float e = furthest(seen(s, (int)k), was[k], [&](const Vec3& p) { return rotate(q, p) + t; });
            if (e > whole.pos) { whole.pos = e; whole.who = name + " " + s.slots()[k].name; }
            for (size_t v = 0; v < nrm[k].size(); ++v) whole.nrm = std::max(whole.nrm, angleDeg(now[k][v], rotate(q, nrm[k][v])));
        }

        // Each part that hinges, swung by its nodes alone.
        for (size_t i = 0; i < d.parts.size(); ++i) {
            const PartJoint& j = d.parts[i].joint;
            if (j.kind != HoldKind::Hinged || s.carrier((int)i) != (int)i) continue;
            s.bind(r.b, r.lat, r.rest);
            const Vec3 pin = d.toBody(s.slots()[i].origin);
            // The nodes of what the part carries go too.
            std::vector<uint8_t> with((size_t)r.b.nodeCount(), 0);
            for (size_t k = 0; k < d.parts.size(); ++k) if (on(d, (int)k, (int)i) && s.carrier((int)k) == (int)k)
                for (int n : skinNodes(r.b, { r.lat.groupOfPart[k] })) with[(size_t)n] = 1;
            Quat w;
            for (int f = 1; f <= 4; ++f) {
                w = Quat::axisAngle(normalize(j.axis), 0.25f * f);
                std::vector<Vec3> x = r.rest;
                for (size_t n = 0; n < x.size(); ++n) if (with[n]) x[n] = pin + rotate(w, x[n] - pin);
                s.pose(x);
            }
            ++swung.n;
            for (size_t k = 0; k < d.parts.size(); ++k) {
                const bool goes = on(d, (int)k, (int)i);
                const float e = furthest(seen(s, (int)k), was[k], [&](const Vec3& p) { return goes ? pin + rotate(w, p - pin) : p; });
                if (goes && e > swung.pos) { swung.pos = e; swung.who = name + " " + d.parts[k].name; }
                if (!goes && e > swung.stray) { swung.stray = e; swung.whoStray = name + " " + d.parts[k].name + " by " + d.parts[i].name; }
            }
        }

        // Each part with nodes of its own torn off whole and thrown over the shoulder.
        for (size_t i = 1; i < d.parts.size(); ++i) {
            if (s.carrier((int)i) != (int)i) continue;
            SoftBody b = r.b;
            std::vector<uint8_t> with((size_t)b.nodeCount(), 0);
            for (size_t k = 0; k < d.parts.size(); ++k) if (on(d, (int)k, (int)i) && s.carrier((int)k) == (int)k)
                for (int n : skinNodes(b, { r.lat.groupOfPart[k] })) with[(size_t)n] = 1;
            for (Beam& e : b.beams) if (with[e.a] != with[e.b]) e.broken = 1;
            s.bind(r.b, r.lat, r.rest);
            s.torn(b);
            Quat w;
            Vec3 to;
            // The same tumble.
            for (int f = 1; f <= 12; ++f) {
                w = Quat::axisAngle(normalize(Vec3(1.0f, 0.2f, 0.4f)), 0.21f * f);
                to = Vec3(0.4f, 0.1f, 0.8f) * (float)f;
                std::vector<Vec3> x = r.rest;
                for (size_t n = 0; n < x.size(); ++n) if (with[n]) x[n] = rotate(w, x[n]) + to;
                s.pose(x);
            }
            ++torn.n;
            float mine = 0.0f;
            const float off = offRow(r.rest, skinNodes(b, { r.lat.groupOfPart[i] }));
            std::vector<Vec3> piece, piece0;
            for (size_t k = 0; k < d.parts.size(); ++k) {
                const bool goes = on(d, (int)k, (int)i);
                const float e = furthest(seen(s, (int)k), was[k], [&](const Vec3& p) { return goes ? rotate(w, p) + to : p; });
                if (goes) {
                    mine = std::max(mine, e);
                    for (const Vec3& p : seen(s, (int)k)) piece.push_back(p);
                    piece0.insert(piece0.end(), was[k].begin(), was[k].end());
                }
                if (!goes && e > torn.stray) { torn.stray = e; torn.whoStray = name + " " + d.parts[k].name + " by " + d.parts[i].name; }
            }
            const float shape = outOfShape(piece, piece0);
            // One node, or three almost in a row, fly without saying which way
            // they have rolled: nothing drawn on them can know, and where they
            // are off the row they may be off by as much, on either side.
            if (off < 0.06f) {
                ++unsure;
                if (whoUnsure.find(d.parts[i].name) == std::string::npos) whoUnsure += " " + d.parts[i].name;
                if (shape > creased) { creased = shape; whoCreased = name + " " + d.parts[i].name; }
                slack = std::max(slack, shape - 2.0f * off);
                continue;
            }
            if (shape > bent) { bent = shape; whoBent = name + " " + d.parts[i].name; }
            if (mine > torn.pos) { torn.pos = mine; torn.who = name + " " + d.parts[i].name; }
        }
    }
    check(bound == (int)vehicleNames().size(), "vehicles bound to a lattice", bound, "all");
    check(lone == 0, "parts nothing carries", lone, "0");
    check(whole.pos < 0.001f, "moved whole: off its place, m: " + whole.who, whole.pos, "< 0.001");
    check(whole.nrm < 0.1f, "moved whole: normals off, degrees", whole.nrm, "< 0.1");
    check(swung.n > 30 && swung.pos < 0.002f, "a part swung: off its place, m: " + swung.who, swung.pos, "< 0.002");
    check(swung.stray < 0.0005f, "a part swung: what stayed moved, m: " + swung.whoStray, swung.stray, "< 0.0005");
    check(torn.n > 100 && bent < 0.002f, "a part torn off: out of its shape, m: " + whoBent, bent, "< 0.002");
    check(torn.pos < 0.002f, "a part torn off: off its place, m: " + torn.who, torn.pos, "< 0.002");
    check(torn.stray < 0.0005f, "a part torn off: what stayed moved, m: " + torn.whoStray, torn.stray, "< 0.0005");
    std::printf("        %d of %d parts torn off have too few nodes to say how they lie:%s\n", unsure, torn.n, whoUnsure.c_str());
    std::printf("        of those %s is worst out of shape, by %.3f m\n", whoCreased.c_str(), creased);
    check(slack < 0.002f, "those: out of shape past what their nodes leave open, m", slack, "< 0.002");
}

// A bumper knocked off with its middle pushed in lies as it fell: it does not
// roll over because its three nodes now bow the other way.
static void testDentedBumper() {
    std::printf("[a torn-off bumper, its middle pushed in]\n");
    float crept = 0.0f;
    std::string who;
    for (const std::string& name : vehicleNames()) {
        const VehicleDef d = vehicleDef(name);
        Rig r;
        makeRig(d, r);
        const int id = d.firstOf(PartKind::BumperFront);
        if (!r.own || id < 0) continue;
        VehicleShell s;
        s.build(d, usualPaint(d));
        s.bind(r.b, r.lat, r.rest);
        const std::vector<int> mine = skinNodes(r.b, { r.lat.groupOfPart[(size_t)id] });
        std::vector<uint8_t> with((size_t)r.b.nodeCount(), 0);
        for (int n : mine) with[(size_t)n] = 1;
        SoftBody b = r.b;
        for (Beam& e : b.beams) if (with[e.a] != with[e.b]) e.broken = 1;
        std::vector<Vec3> x = r.rest;
        // In and a little up: straight in is a balance nothing real stands on.
        for (int n : mine) x[(size_t)n] += std::fabs(r.rest[(size_t)n].x) < 0.1f ? Vec3(0, 0.03f, 0.85f) : Vec3(0, 0, 1.0f);
        s.torn(b);
        s.pose(x);
        const std::vector<Vec3> fell = seen(s, id);
        for (int f = 0; f < 600; ++f) s.pose(x);
        const float e = furthest(seen(s, id), fell, still);
        if (e > crept) { crept = e; who = name; }
    }
    check(crept < 0.001f, "crept in ten seconds of lying there, m: " + who, crept, "< 0.001");
}

// ------------------------------------------------------------------ models --
// Bent, twisted and dented, everywhere differently.
static Vec3 mangled(const Vec3& p) {
    return p + Vec3(0.10f * std::sin(1.7f * p.z + p.y), 0.08f * std::sin(2.3f * p.z) + 0.05f * p.x * p.z, -0.12f * std::max(p.z, 0.0f) + 0.06f * std::sin(3.0f * p.x));
}

static void testModels() {
    std::printf("[a model in place of the panel]\n");
    float atRest = 0.0f, bent = 0.0f, went = 0.0f, back = 0.0f;
    std::string who;
    int slots = 0, wrong = 0;
    for (const std::string& name : vehicleNames()) {
        const VehicleDef d = vehicleDef(name);
        Rig r;
        makeRig(d, r);
        VehicleShell panels, models;
        panels.build(d, usualPaint(d));
        models.build(d, usualPaint(d));
        panels.bind(r.b, r.lat, r.rest);
        models.bind(r.b, r.lat, r.rest);
        // The very meshes the panels are, but as somebody would hand them in:
        // about their slot's origin, in its axes.
        for (size_t i = 0; i < panels.slots().size(); ++i) {
            const VehicleSlot& sl = panels.slots()[i];
            std::vector<ShellModel> m;
            for (int k = 0; k < panels.pieceCount(); ++k) {
                if (panels.piece(k).slot != (int)i) continue;
                ShellModel x;
                x.mesh = panels.piece(k).mesh;
                x.material = panels.piece(k).material;
                x.material.roughness = 0.123f;
                if (sl.part >= 0) for (SimpleVertex& v : x.mesh.verts) {
                    v.pos = rotate(conjugate(sl.rot), v.pos - d.toBody(sl.origin));
                    v.nrm = rotate(conjugate(sl.rot), v.nrm);
                }
                m.push_back(std::move(x));
            }
            if (!models.put(sl.name, m)) ++wrong;
            ++slots;
        }
        for (int k = 0; k < models.pieceCount(); ++k) if (!models.piece(k).model || models.piece(k).material.roughness != 0.123f) ++wrong;
        std::vector<Vec3> x = r.rest;
        for (Vec3& p : x) p = mangled(p);
        const auto was = seenAll(panels);
        for (size_t i = 0; i < was.size(); ++i) atRest = std::max(atRest, furthest(seen(models, (int)i), was[i], still));
        // Until the nodes' turns have settled, so both are asked at the same place.
        for (int f = 0; f < 12; ++f) { panels.pose(x); models.pose(x); }
        const auto now = seenAll(panels);
        for (size_t i = 0; i < now.size(); ++i) {
            const float e = furthest(seen(models, (int)i), now[i], still);
            if (e > bent) { bent = e; who = name + " " + panels.slots()[i].name; }
            went = std::max(went, furthest(now[i], was[i], still));
        }
        // Refused, and taken out again.
        const int pieces = models.pieceCount();
        if (models.put("no_such_slot", { ShellModel() }) || models.pieceCount() != pieces) ++wrong;
        for (const VehicleSlot& sl : models.slots()) if (!models.put(sl.name, {})) ++wrong;
        for (int f = 0; f < 3; ++f) models.pose(x);
        for (int k = 0; k < models.pieceCount(); ++k) if (models.piece(k).model) ++wrong;
        for (size_t i = 0; i < now.size(); ++i) back = std::max(back, furthest(seen(models, (int)i), now[i], still));
    }
    std::printf("        %d slots filled; the lattice bent the panels by up to %.0f cm\n", slots, 100.0f * went);
    check(wrong == 0, "slots, materials or refusals gone wrong", wrong, "0");
    check(atRest < 1.0e-4f, "a model as built, off the panel it copies, m", atRest, "< 0.0001");
    check(went > 0.20f && bent < 1.0e-4f, "bent: a model off the panel it copies, m: " + who, bent, "< 0.0001");
    check(back < 1.0e-4f, "taken out: the panel off where it was, m", back, "< 0.0001");

    // One wheel model does both sides: its outside is outside on each.
    const VehicleDef d = vehicleDef("box_truck");
    VehicleShell s;
    s.build(d, usualPaint(d));
    int facing = 0;
    for (const VehicleSlot& sl : s.slots()) {
        if (sl.wheel < 0) continue;
        ShellModel cap;
        cap.mesh.verts.resize(3);
        for (SimpleVertex& v : cap.mesh.verts) v.nrm = Vec3(1, 0, 0);
        cap.mesh.verts[0].pos = Vec3(0.10f, 0, 0); cap.mesh.verts[1].pos = Vec3(0.10f, 0.1f, 0); cap.mesh.verts[2].pos = Vec3(0.10f, 0, 0.1f);
        cap.mesh.idx = { 0, 1, 2 };
        s.put(sl.name, { cap });
        const std::vector<Vec3> at = seen(s, s.slot(sl.name));
        const float side = sl.origin.x > 0.0f ? 1.0f : -1.0f;
        if (!at.empty() && (at[0].x - d.toBody(sl.origin).x) * side > 0.09f) ++facing;
    }
    check(facing == 4, "one wheel model, its cap outwards on this many of four wheels", facing, "4");
}

// ------------------------------------------------------------------- crash --
static void testCrash() {
    std::printf("[a hatchback into a wall at 60 km/h, drawn by its shell]\n");
    const VehicleDef d = vehicleDef("hatch");
    CrashKeep k;
    const CrashResult c = crashCar(carDimsOf(CarKind::Hatchback), 60.0f, false, 0, 0.6f, &k);
    nameCarParts(d, k.lat);
    VehicleShell s;
    s.build(d, usualPaint(d));
    s.bind(k.car, k.lat, k.rest);
    s.torn(k.car);
    std::vector<Vec3> x;
    carSpaceNodes(k.car, k.lat.cabin, k.rest, x);
    int verts = 0, bad = 0, edges = 0, spoilt = 0;
    float nose0 = -1e9f, nose = -1e9f;
    float ms = 1e9f;
    for (int f = 0; f < 20; ++f) { s.pose(x); ms = std::min(ms, s.lastPoseMs()); }
    for (int i = 0; i < s.pieceCount(); ++i) {
        const ShellPiece& p = s.piece(i);
        if (s.slots()[(size_t)p.slot].wheel >= 0) continue;
        const std::vector<SimpleVertex>& v = s.verts(i);
        verts += (int)v.size();
        for (size_t n = 0; n < v.size(); ++n) {
            if (!std::isfinite(v[n].pos.x + v[n].pos.y + v[n].pos.z + v[n].nrm.x + v[n].nrm.y + v[n].nrm.z)) ++bad;
            nose0 = std::max(nose0, p.mesh.verts[n].pos.z);
            nose = std::max(nose, v[n].pos.z);
        }
        for (size_t t = 0; t + 2 < p.mesh.idx.size(); t += 3)
            for (int e = 0; e < 3; ++e) {
                const uint32_t a = p.mesh.idx[t + (size_t)e], b = p.mesh.idx[t + (size_t)(e + 1) % 3];
                const float l0 = length(p.mesh.verts[b].pos - p.mesh.verts[a].pos);
                if (l0 < 1.0e-4f) continue;
                const float q = length(v[b].pos - v[a].pos) / l0;
                ++edges;
                if (q > 2.5f || q < 0.25f) ++spoilt;
            }
    }
    std::printf("        the lattice's nose %.0f cm shorter, the shell's %.0f cm; %d vertices, %d edges\n", 100.0f * c.crush, 100.0f * (nose0 - nose), verts, edges);
    check(bad == 0, "vertices that are no numbers", bad, "0");
    check(std::fabs((nose0 - nose) - c.crush) < 0.15f, "the shell crushed as far as the lattice, off by, m", (nose0 - nose) - c.crush, "within 0.15");
    // phys_skin's bounds for the drawn cars.
    check((float)spoilt / std::max(edges, 1) < 0.01f, "edges past 2.5x or under 0.25x, share", (float)spoilt / std::max(edges, 1), "< 0.01");
    check(ms < 0.5f, "a frame's skinning of it, CPU, ms", ms, "< 0.5");
}

// Up its track a rolling door stays in the box, its slats as long as they were.
static void testRolling() {
    std::printf("[a rolling door]\n");
    const VehicleDef d = vehicleDef("box_truck");
    VehicleShell s;
    s.build(d, usualPaint(d));
    const int slot = s.slot("roll_door");
    const PartDef &door = d.parts[(size_t)slot], &box = d.parts[(size_t)d.part("box")];
    float out = -1e9f, low = 1e9f, stretch = 0.0f, back = 0.0f;
    const std::vector<Vec3> was = seen(s, slot);
    for (int k = 0; k <= 20; ++k) {
        s.roll(slot, 2.0f * door.half.y * (float)k / 20);
        low = 1e9f;
        for (int i = 0; i < s.pieceCount(); ++i) {
            const ShellPiece& p = s.piece(i);
            if (p.slot != slot) continue;
            for (const SimpleVertex& v : p.mesh.verts) { const Vec3 q = v.pos + d.totalCg(); out = std::max(out, q.y - (box.center.y + box.half.y - 0.03f)); low = std::min(low, q.y); }
            for (size_t t = 0; t + 2 < p.mesh.idx.size(); t += 3) {
                const uint32_t a = p.mesh.idx[t], b = p.mesh.idx[t + 1];
                stretch = std::max(stretch, std::fabs(length(p.mesh.verts[a].pos - p.mesh.verts[b].pos) - length(p.shut[a].pos - p.shut[b].pos)));
            }
        }
    }
    s.roll(slot, 0.0f);
    back = furthest(seen(s, slot), was, [](const Vec3& p) { return p; });
    check(out < 0.0f, "through the box's roof, m", out, "< 0");
    check(low > door.center.y + door.half.y - 0.10f, "open, its foot is up at, m", low, "> its top");
    check(stretch < 0.05f, "a slat stretched round the bend, m", stretch, "< 0.05");
    check(back < 1.0e-5f, "shut again, off by, m", back, "0");
    check(!s.roll(s.slot("box"), 1.0f), "what is no rolling door is refused", 0, "0");
}

int main() {
    testRolling();
    testPanels();
    testUnwrap();
    testByHand();
    testOnNodes();
    testDentedBumper();
    testModels();
    testCrash();
    std::printf(g_fail ? "\nFAILED (%d failures)\n" : "\nall good (0 failures)\n", g_fail);
    return g_fail ? 1 : 0;
}
