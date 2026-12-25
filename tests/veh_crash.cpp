// =============================================================================
//  veh_crash.cpp - a crashing car as it is seen (src/game/CrashShell.h), on the CPU.
//
//    * at rest the shell stands exactly where the plain one does, and costs a
//      look at the nodes;
//    * a door torn off is drawn where its nodes are, in its own shape, however
//      it lies; the car it left is not pulled about by it;
//    * a wheel torn off is where the world has the disc, its middle and its turn;
//    * laminated glass cracks: thin strips over the pane, within its edges, that
//      go with it; tempered glass is gone, and its crumbs end up lying on the
//      road, as many every time;
//    * a lamp a crash has broken stops glowing, the others do not;
//    * repaired, the car is as new; saved and loaded, it is drawn as it was left.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /DUNICODE /D_UNICODE tests\veh_crash.cpp
//       src\game\CrashShell.cpp src\game\VehicleShell.cpp src\game\VehiclePanels.cpp src\game\PanelKit.cpp
//       src\phys\CarParts.cpp src\phys\CarHybrid.cpp src\phys\CarLattice.cpp src\phys\SkinBind.cpp
//       src\phys\Static.cpp src\phys\Soft.cpp src\phys\Rigid.cpp src\phys\Collide.cpp
//       src\phys\World.cpp src\phys\Jobs.cpp src\phys\VehicleLattice.cpp src\vehicle\VehicleDef.cpp
//       src\vehicle\Chassis.cpp src\vehicle\Drivetrain.cpp src\vehicle\Engine.cpp
//       src\render\Renderer.cpp src\render\RtEffects.cpp src\gpu\RayScene.cpp src\render\ShaderUtil.cpp src\render\PostFX.cpp src\render\IBL.cpp
//       src\render\Textures.cpp src\render\SSAO.cpp src\render\Shadows.cpp src\render\Png.cpp
//       src\render\Jpeg.cpp src\gpu\Gfx.cpp src\gpu\Vk.cpp /I "%VULKAN_SDK%\Include"
//       /Fe:build\veh_crash.exe
// =============================================================================
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>
#include "../src/game/CrashShell.h"

using namespace pm;

static int g_fail = 0;
static void check(bool ok, const std::string& what, double got, const char* want) {
    std::printf("  %s  %-72s %-9.5g (%s)\n", ok ? "ok  " : "FAIL", what.c_str(), got, want);
    if (!ok) ++g_fail;
}

struct Stage {
    StaticWorld world;
    PhysWorld pw;
    CarHybrid car;
    CarParts parts;
    CrashShell view;
    Stage(const char* name, const std::function<void(StaticWorld&)>& build = nullptr) {
        world.setGround(0.0f);
        if (build) build(world);
        world.build();
        pw.init(&world, 0);
        check(car.init(vehicleDef(name), pw), std::string("a hybrid of the ") + name, 1, "1");
        car.addSystem(&parts);
        car.place(Vec3(), 0.0f);
        view.build(car, parts, Vec3(0.4f, 0.05f, 0.05f));
    }
    ~Stage() { car.shutdown(); pw.shutdown(); }
    // As a game does it: 60 pictures a second.
    void run(float seconds) {
        for (int f = 0; f < (int)std::lround(seconds * 60.0f); ++f) {
            for (int k = 0; k < 4; ++k) pw.stepOnce();
            view.follow(1.0f / 60.0f);
        }
    }
    int part(const char* n) const { return car.def.part(n); }
    // Everything seen of a slot, world.
    std::vector<Vec3> seen(int slot, bool cracks = false) const {
        std::vector<Vec3> out;
        for (int i = 0; i < view.shell.pieceCount(); ++i) {
            if (view.shell.piece(i).slot != slot || view.shell.piece(i).crack != cracks) continue;
            const Mat4 m = view.shell.matrix(i) * view.carToWorld();
            for (size_t k = 0; k < view.shell.piece(i).built; ++k) out.push_back(transformPoint(m, view.shell.verts(i)[k].pos));
        }
        return out;
    }
    // ... in car space, all slots in order. Without what is squeezed in under
    // the bonnet, if asked: a millimetre of the bonnet may move that by more.
    std::vector<Vec3> all(bool wheels = true, bool insides = true) const {
        std::vector<Vec3> out;
        for (int i = 0; i < view.shell.pieceCount(); ++i) {
            if (view.shell.piece(i).crack || (!wheels && view.shell.slots()[(size_t)view.shell.piece(i).slot].wheel >= 0)) continue;
            const Mat4 m = view.shell.matrix(i);
            const int p = view.shell.slots()[(size_t)view.shell.piece(i).slot].part;
            const PartKind kind = p < 0 ? PartKind::Count : car.def.parts[(size_t)p].kind;
            if (!insides && kind >= PartKind::Engine && kind <= PartKind::Battery) continue;
            const std::vector<uint8_t>& under = view.shell.piece(i).under;
            for (size_t k = 0; k < view.shell.piece(i).built; ++k) if (insides || under.empty() || !under[k]) out.push_back(transformPoint(m, view.shell.verts(i)[k].pos));
        }
        return out;
    }
};

static float furthest(const std::vector<Vec3>& a, const std::vector<Vec3>& b) {
    if (a.size() != b.size() || a.empty()) return 1.0e9f;
    float d = 0.0f;
    for (size_t i = 0; i < a.size(); ++i) d = std::max(d, length(a[i] - b[i]));
    return d;
}
// How much the distances within it have changed: 0 for a thing moved whole.
static float bentBy(const std::vector<Vec3>& a, const std::vector<Vec3>& b) {
    if (a.size() != b.size() || a.empty()) return 1.0e9f;
    float d = 0.0f;
    for (size_t i = 0; i < a.size(); i += 3) for (size_t j = 0; j < a.size(); j += 17) d = std::max(d, std::fabs(length(a[i] - a[j]) - length(b[i] - b[j])));
    return d;
}

static void testRest() {
    std::printf("[a car standing]\n");
    Stage s("hatch");
    VehicleShell plain;
    plain.build(s.car.def, Vec3(1, 1, 1));
    s.run(1.0f);
    std::vector<Vec3> a, b;
    for (int i = 0; i < plain.pieceCount(); ++i) {
        if (plain.slots()[(size_t)plain.piece(i).slot].wheel >= 0) continue;
        for (const SimpleVertex& v : plain.verts(i)) a.push_back(v.pos);
        for (const SimpleVertex& v : s.view.shell.verts(i)) b.push_back(v.pos);
    }
    check(furthest(a, b) < 0.001f, "the shell off the plain one, m", furthest(a, b), "< 0.001");
    float wheel = 0.0f;
    for (int k = 0; k < 4; ++k) {
        const int slot = (int)s.car.def.parts.size() + k;
        Vec3 mid;
        const std::vector<Vec3> w = s.seen(slot);
        for (const Vec3& p : w) mid += p / (float)w.size();
        wheel = std::max(wheel, std::fabs(mid.y - s.car.car.wheel(k).pos.y));
    }
    check(wheel < 0.02f, "a wheel off where the chassis has it, m", wheel, "< 0.02");
    const int poses = s.view.poses();
    float ms = 1e9f;
    for (int f = 0; f < 60; ++f) { s.run(1.0f / 60.0f); ms = std::min(ms, s.view.lastMs()); }
    check(s.view.poses() == poses, "poses in a second of standing", s.view.poses() - poses, "0");
    check(ms < 0.05f, "a frame of it asleep, ms", ms, "< 0.05");
}

static void testDoor() {
    std::printf("[a door and a wheel torn off at 50 km/h]\n");
    Stage s("hatch");
    s.car.car.setBodyState(s.car.car.position(), s.car.car.rotation(), Vec3(0, 0, 50.0f / 3.6f), Vec3());
    s.run(0.1f);
    const int door = s.part("door_fl"), pane = s.part("glass_fl");
    const std::vector<Vec3> was = s.seen(door);
    std::vector<int> own;
    std::vector<Vec3> ownWas;
    for (int i = 0; i < s.car.body.nodeCount(); ++i) if (s.car.body.ngroup[(size_t)i] == s.car.lat.groupOfPart[(size_t)door]) { own.push_back(i); ownWas.push_back(s.parts.nodePos(i)); }
    s.parts.tearOff(door);
    s.parts.tearWheel(3);
    float lift = 0.0f, bent = 0.0f, off = 0.0f, turned = 0.0f, apart = 0.0f;
    for (int f = 0; f < 60 * 8; ++f) {
        s.run(1.0f / 60.0f);
        const std::vector<Vec3> now = s.seen(door);
        bent = std::max(bent, bentBy(was, now));
        // Its metal is where its nodes are.
        const Vec3 up(0, lift, 0);        // as this picture was drawn: the one just worked out is the next one's
        lift = s.view.lift(door);
        for (size_t v = 0; v < now.size(); v += 5) for (size_t k = 0; k < own.size(); ++k)
            off = std::max(off, std::fabs(length(now[v] - s.parts.nodePos(own[k]) - up) - length(was[v] - ownWas[k])));
        const RigidBody& r = s.pw.rigids().body(s.parts.wheelBody(3));
        const int slot = (int)s.car.def.parts.size() + 3;
        const std::vector<Vec3> w = s.seen(slot);
        Vec3 mid;
        for (const Vec3& p : w) mid += p / (float)w.size();
        apart = std::max(apart, length(mid - r.x));
        // The wheel's own axle, off its flattest direction: the shell's matrix.
        for (int i = 0; i < s.view.shell.pieceCount(); ++i) if (s.view.shell.piece(i).slot == slot) {
            const Mat4 m = s.view.shell.matrix(i) * s.view.carToWorld();
            const Vec3 ax = normalize(transformPoint(m, Vec3(1, 0, 0)) - transformPoint(m, Vec3()));
            turned = std::max(turned, 1.0f - std::fabs(dot(ax, rotate(r.q, Vec3(1, 0, 0)))));
        }
    }
    const std::vector<Vec3> end = s.seen(door);
    float lo = 1e9f, hi = -1e9f;
    for (const Vec3& p : end) { lo = std::min(lo, p.y); hi = std::max(hi, p.y); }
    std::printf("        it lies %.1f m from the car, its lowest at %.0f mm and its highest at %.2f m\n", length(end[0] - s.car.car.position()), 1000.0f * lo, hi);
    check(s.parts.state(door) == PartState::Off && length(end[0] - s.car.car.position()) > 1.0f, "off and away, m", length(end[0] - s.car.car.position()), "> 1");
    check(hi < 0.60f && lo > -0.01f && lo < 0.03f, "lying on the road, its lowest, m", lo, "-0.01 .. 0.03");
    // A door is a pressed sheet: thrown at the road at 50 it dents by a few
    // centimetres. A shell that has lost which way its nodes are turned is out
    // by the size of the door.
    check(bent < 0.12f, "its shape changed by, m", bent, "< 0.12");
    check(own.size() >= 3 && off < 0.12f, "... and its place among its nodes, m", off, "< 0.12");
    check(apart < 0.12f && turned < 0.001f, "the wheel off its disc, m", apart, "< 0.12");
    check(pane >= 0 && s.parts.piece(pane) && s.parts.piece(pane) == s.parts.piece(door), "its window went with it", 1, "1");
    const std::vector<Vec3> mirror = s.seen(s.part("mirror_l"));
    float by = 1e9f;
    for (const Vec3& p : end) for (const Vec3& m : mirror) by = std::min(by, length(p - m));
    check(by < 0.05f, "and its mirror, from it, m", by, "< 0.05");
    // What stayed: nothing of the car stretched after them.
    int spoilt = 0, edges = 0;
    for (int i = 0; i < s.view.shell.pieceCount(); ++i) {
        const ShellPiece& p = s.view.shell.piece(i);
        if (s.view.shell.slots()[(size_t)p.slot].wheel >= 0 || p.crack) continue;
        const std::vector<SimpleVertex>& v = s.view.shell.verts(i);
        for (size_t t = 0; t + 2 < p.mesh.idx.size(); t += 3) for (int e = 0; e < 3; ++e) {
            const uint32_t a = p.mesh.idx[t + (size_t)e], b = p.mesh.idx[t + (size_t)(e + 1) % 3];
            const float l0 = length(p.mesh.verts[b].pos - p.mesh.verts[a].pos), l = length(v[b].pos - v[a].pos);
            ++edges;
            if (l0 > 0.01f && (l > 1.5f * l0 || l < 0.5f * l0)) ++spoilt;
        }
    }
    check((float)spoilt / (float)edges < 0.002f, "edges stretched or squeezed by half, share", (float)spoilt / (float)edges, "< 0.002");
}

static void testGlass() {
    std::printf("[a windscreen cracks, a side window bursts]\n");
    Stage s("hatch");
    s.run(0.1f);
    const int screen = s.part("windscreen"), side = s.part("glass_fr");
    check(screen >= 0 && side >= 0, "panes to break", side, "there");
    s.parts.breakGlass(screen);
    s.parts.breakGlass(side);
    s.run(2.0f / 60.0f);
    int cracks = 0, tris = 0;
    float off = 0.0f, area = 0.0f, glass = 0.0f;
    std::vector<SimpleVertex> pane;
    std::vector<uint32_t> idx;
    for (int i = 0; i < s.view.shell.pieceCount(); ++i) {
        const ShellPiece& p = s.view.shell.piece(i);
        if (p.slot != screen || p.look != ShellLook::Glass || p.crack) continue;
        pane = s.view.shell.verts(i);
        idx = p.mesh.idx;
    }
    auto toPane = [&](const Vec3& p) {
        float best = 1e9f;
        for (size_t t = 0; t + 2 < idx.size(); t += 3) {
            const Vec3 &a = pane[idx[t]].pos, &b = pane[idx[t + 1]].pos, &c = pane[idx[t + 2]].pos, e = b - a, f = c - a, n = cross(e, f), d = p - a;
            const float nn = lengthSq(n);
            if (nn < 1e-12f) continue;
            const float u = dot(cross(d, f), n) / nn, v = dot(cross(e, d), n) / nn;
            if (u > -0.01f && v > -0.01f && u + v < 1.01f) best = std::min(best, std::fabs(dot(d, n)) / std::sqrt(nn));
        }
        return best;
    };
    for (size_t t = 0; t + 2 < idx.size(); t += 3) glass += 0.25f * length(cross(pane[idx[t + 1]].pos - pane[idx[t]].pos, pane[idx[t + 2]].pos - pane[idx[t]].pos));
    for (int i = 0; i < s.view.shell.pieceCount(); ++i) {
        const ShellPiece& p = s.view.shell.piece(i);
        if (p.slot != screen || !p.crack) continue;
        ++cracks;
        const std::vector<SimpleVertex>& v = s.view.shell.verts(i);
        tris += (int)p.mesh.idx.size() / 3;
        for (const SimpleVertex& q : v) off = std::max(off, toPane(q.pos));
        for (size_t t = 0; t + 2 < p.mesh.idx.size(); t += 3) area += 0.5f * length(cross(v[p.mesh.idx[t + 1]].pos - v[p.mesh.idx[t]].pos, v[p.mesh.idx[t + 2]].pos - v[p.mesh.idx[t]].pos));
    }
    std::printf("        %d triangles of cracks\n", tris);
    check(cracks == 1 && s.view.shell.visible(0), "the windscreen stays, with cracks in it", cracks, "1");
    check(off < 0.005f, "a crack off the pane, m", off, "< 0.005");
    // Lines, not a white pane.
    check(area > 0.004f * glass && area < 0.10f * glass, "of it cracks, share", area / glass, "0.004 .. 0.1");
    bool shown = false;
    for (int i = 0; i < s.view.shell.pieceCount(); ++i) if (s.view.shell.piece(i).slot == side) shown |= s.view.shell.visible(i);
    check(!shown, "the side window is gone", shown, "0");
    const int crumbs = (int)s.view.crumbs().size();
    s.run(4.0f);
    int still = 0, low = 0;
    float out = 0.0f;
    for (const CrashShell::Crumb& k : s.view.crumbs()) {
        still += k.still;
        low += k.x.y > -0.001f && k.x.y < 0.02f;
        out = std::max(out, length(Vec3(k.x.x, 0, k.x.z) - Vec3(s.car.car.position().x, 0, s.car.car.position().z)));
    }
    check(crumbs > 30 && crumbs <= 200, "crumbs of it", crumbs, "31 .. 200");
    check(still == crumbs && low == crumbs, "... lying on the road after 4 s", low, "all");
    check(out < 4.0f, "... the furthest from the car, m", out, "< 4");
    const int before = s.view.poses();
    s.run(0.5f);
    check(s.view.poses() == before && s.view.lastMs() < 0.05f, "and then it costs nothing, ms", s.view.lastMs(), "< 0.05");

    // Asked to be as new.
    const std::vector<Vec3> broken = s.all();
    s.car.repair();
    s.run(2.0f / 60.0f);
    int left = 0, hidden = 0;
    for (int i = 0; i < s.view.shell.pieceCount(); ++i) { left += s.view.shell.piece(i).crack; hidden += !s.view.shell.visible(i); }
    check(left == 0 && hidden == 0 && s.view.crumbs().empty(), "repaired: cracks, holes and crumbs left", left + hidden + (int)s.view.crumbs().size(), "0");
}

// How much of what is inside is seen through a cover: vertices of the engine,
// its radiator, the battery and the front end's insides that stand out of the
// bonnet, metres above it no more than an engine goes.
static int through(const Stage& s) {
    const VehicleShell& v = s.view.shell;
    int out = 0;
    const int hood = s.part("hood");
    for (int i = 0; i < v.pieceCount(); ++i) {
        const std::string& n = v.slots()[(size_t)v.piece(i).slot].name;
        const bool frame = n == "front_end";
        if (v.piece(i).over >= 0) continue;
        if (n != "engine" && n != "radiator" && n != "battery" && n != "gearbox" && !frame) continue;
        // Corners, and the middles of its triangles: a flat may stand out with
        // all its corners in.
        const std::vector<uint32_t>& own = v.piece(i).mesh.idx;
        for (size_t k = 0; k < v.verts(i).size() + own.size() / 3; ++k) {
            Vec3 p;
            bool in = true;
            if (k < v.verts(i).size()) { p = v.verts(i)[k].pos; in = !frame || (v.piece(i).under[k] & 1); }
            else for (int c = 0; c < 3; ++c) {
                const uint32_t x = own[3 * (k - v.verts(i).size()) + (size_t)c];
                p += v.verts(i)[x].pos / 3.0f;
                in = in && (!frame || (v.piece(i).under[x] & 1));
            }
            if (!in) continue;
            for (int h = 0; h < v.pieceCount(); ++h) {
                if (v.piece(h).slot != hood) continue;
                const std::vector<uint32_t>& t = v.piece(h).mesh.idx;
                bool above = false;
                for (size_t q = 0; q + 2 < t.size() && !above; q += 3) {
                    const Vec3 a = v.verts(h)[t[q]].pos, b = v.verts(h)[t[q + 1]].pos - a, c = v.verts(h)[t[q + 2]].pos - a, d = p - a;
                    const float area = b.x * c.z - b.z * c.x;
                    if (std::fabs(area) < 1.0e-6f) continue;
                    const float e = (d.x * c.z - d.z * c.x) / area, g = (b.x * d.z - b.z * d.x) / area;
                    above = e >= 0.0f && g >= 0.0f && e + g <= 1.0f && d.y > b.y * e + c.y * g + 0.005f && d.y < b.y * e + c.y * g + 0.5f;
                }
                if (above && out++ < 6) std::printf("        %s sticks out, now %.2f %.2f %.2f\n", n.c_str(), p.x, p.y, p.z);
            }
        }
    }
    return out;
}

static void testWall() {
    std::printf("[into a wall at 56 km/h, half its width, lights on]\n");
    auto wall = [](StaticWorld& w) { w.addBox(Vec3(-1.5f, 1.0f, 9.0f), Vec3(1.45f, 1.0f, 0.5f)); };
    Stage s("hatch", wall);
    VehicleShell plain;
    plain.build(s.car.def, Vec3(0.4f, 0.05f, 0.05f));
    s.view.lights(true, false);
    s.car.car.setBodyState(s.car.car.position(), s.car.car.rotation(), Vec3(0, 0, 56.0f / 3.6f), Vec3());
    float ms = 0.0f;
    std::vector<float> all;
    for (int f = 0; f < 60 * 3; ++f) { s.run(1.0f / 60.0f); if (s.car.latticeAwake()) all.push_back(s.view.lastMs()); }
    std::sort(all.begin(), all.end());
    if (!all.empty()) ms = all[all.size() / 2];
    int broken = 0, whole = 0, wrong = 0, glowing = 0;
    const std::vector<PartDef>& parts = s.car.def.parts;
    for (size_t p = 0; p < parts.size(); ++p) {
        if (parts[p].kind != PartKind::HeadLamp && parts[p].kind != PartKind::TailLamp) continue;
        const bool b = s.parts.lampBroken((int)p);
        broken += b;
        whole += !b;
        const float g = s.view.shell.glow((int)p);
        glowing += g > 0.0f;
        if ((g > 0.0f) == b && s.parts.state((int)p) != PartState::Off) ++wrong;
        std::printf("        %s %s, glows %.1f\n", parts[p].name.c_str(), b ? "broken" : "whole", g);
    }
    check(broken >= 1 && whole >= 2 && wrong == 0, "lamps that glow broken or are dark whole", wrong, "0");
    check(glowing >= 1, "still glowing", glowing, ">= 1");
    // phys_skin's budget for the drawn cars is 0.5 ms of skinning alone.
    check(ms < 0.8f, "a frame of it while it crumples, ms", ms, "< 0.8");

    // Saved, and loaded into another of the same.
    std::vector<float> keep;
    s.car.save(keep);
    s.run(2.0f / 60.0f);
    const std::vector<Vec3> a = s.all(false, false);
    Stage t("hatch", wall);
    t.run(0.05f);
    check(t.car.load(keep.data(), (int)keep.size()), "loaded", 1, "1");
    t.view.restored();
    t.view.lights(true, false);
    t.run(4.0f / 60.0f);
    const std::vector<Vec3> b = t.all(false, false);     // how far a wheel has rolled is not saved
    check(furthest(a, b) < 0.03f, "drawn off how it was left, m", furthest(a, b), "< 0.03");
    const int out = through(t);
    check(out == 0, "and of what is inside, standing out through the bonnet", out, "0");
    int differ = 0;
    for (size_t p = 0; p < parts.size(); ++p) if (s.view.shell.glow((int)p) != t.view.shell.glow((int)p)) ++differ;
    check(differ == 0 && t.view.crumbs().empty(), "lamps that differ, crumbs that fell again", differ + (int)t.view.crumbs().size(), "0");

    s.car.repair();
    s.run(2.0f / 60.0f);
    float d = 0.0f;
    for (int i = 0; i < plain.pieceCount(); ++i) {
        if (plain.slots()[(size_t)plain.piece(i).slot].wheel >= 0) continue;
        for (size_t v = 0; v < plain.verts(i).size(); ++v) d = std::max(d, length(plain.verts(i)[v].pos - s.view.shell.verts(i)[v].pos));
    }
    check(d < 0.001f, "repaired: off as built, m", d, "< 0.001");
}

// Holes and torn triangles.
static void torn(const Stage& s, const std::string& who) {
    const VehicleShell& v = s.view.shell;
    float edges = 0.0f, spoilt = 0.0f;
    int bad = 0;
    for (int i = 0; i < v.pieceCount(); ++i) {
        const ShellPiece& p = v.piece(i);
        if (p.over >= 0 || p.crack || v.slots()[(size_t)p.slot].wheel >= 0) continue;
        for (const SimpleVertex& x : v.verts(i)) bad += !std::isfinite(x.pos.x + x.pos.y + x.pos.z + x.nrm.x + x.nrm.y + x.nrm.z);
        for (size_t t = 0; t < p.mesh.idx.size(); ++t) {
            const uint32_t a = p.mesh.idx[t], b = p.mesh.idx[t % 3 == 2 ? t - 2 : t + 1];
            const float l0 = length(p.mesh.verts[b].pos - p.mesh.verts[a].pos), l = length(v.verts(i)[b].pos - v.verts(i)[a].pos);
            if (l0 < 1.0e-4f) continue;
            edges += l0;
            if (l > 2.5f * l0 && l > 0.05f) spoilt += l0;
        }
    }
    check(bad == 0, who + ": vertices that are no numbers", bad, "0");
    check(spoilt < 0.01f * edges, who + ": edges drawn out past 2.5x, share", spoilt / edges, "< 0.01");
}

static void testCorner() {
    std::printf("[a quarter of its nose into a wall at 50 km/h]\n");
    for (const char* name : { "hatch", "rally" }) {
        Stage s(name, [](StaticWorld& w) { w.addBox(Vec3(-1.55f, 1.0f, 9.0f), Vec3(1.1f, 1.0f, 0.5f)); });
        s.car.car.setBodyState(s.car.car.position(), s.car.car.rotation(), Vec3(0, 0, 50.0f / 3.6f), Vec3());
        s.run(2.0f);
        const int out = through(s);
        check(out == 0, std::string(name) + ": of what is inside, standing out through the bonnet", out, "0");
        torn(s, name);
    }
    Stage t("box_truck", [](StaticWorld& w) { w.addBox(Vec3(0, 2.0f, 12.0f), Vec3(4.0f, 2.0f, 0.5f)); });
    t.car.car.setBodyState(t.car.car.position(), t.car.car.rotation(), Vec3(0, 0, 80.0f / 3.6f), Vec3());
    t.run(2.0f);
    torn(t, "box_truck at 80");
}

// ... the area drawn as rubbed on a slot, m2, and the middle of it, world.
static float rubbed(const Stage& s, int slot, Vec3& mid, bool bare = false) {
    const VehicleShell& v = s.view.shell;
    float all = 0.0f;
    mid = Vec3();
    for (int i = 0; i < v.pieceCount(); ++i) {
        if (v.piece(i).over < 0 || (slot >= 0 && v.piece(i).slot != slot) || !v.visible(i)) continue;
        const std::vector<uint32_t>& t = v.piece(i).mesh.idx;
        for (size_t q = 0; q + 2 < t.size(); q += 3) {
            const SimpleVertex &a = v.verts(i)[t[q]], &b = v.verts(i)[t[q + 1]], &c = v.verts(i)[t[q + 2]];
            if (bare && a.col.x < 0.45f) continue;
            const float area = 0.5f * length(cross(b.pos - a.pos, c.pos - a.pos));
            all += area;
            mid += (a.pos + b.pos + c.pos) * (area / 3.0f);
        }
    }
    if (all > 0.0f) mid = transformPoint(v.matrix(0) * s.view.carToWorld(), mid / all);
    return all;
}

// Drawn along a wall, told by the physics itself: a stripe on the side that
// was struck and none on the other.
static void testSwipe() {
    std::printf("[15 degrees into a wall at 70 km/h]\n");
    Stage s("hatch", [](StaticWorld& w) { w.addBox(Vec3(1.8f, 0.6f, 8.0f), Vec3(0.3f, 0.6f, 22.0f)); });
    const float a = 15.0f * DEG2RAD;
    s.car.car.setBodyState(s.car.car.position(), Quat::axisAngle(Vec3(0, 1, 0), a), Vec3(std::sin(a), 0, std::cos(a)) * (70.0f / 3.6f), Vec3());
    s.run(2.5f);
    float struck = 0.0f, off = 0.0f, z0 = 1.0e9f, z1 = -1.0e9f;
    const VehicleShell& v = s.view.shell;
    for (int i = 0; i < v.pieceCount(); ++i) {
        if (v.piece(i).over < 0) continue;
        for (const SimpleVertex& x : v.verts(i)) {
            (x.pos.x > 0.0f ? struck : off) += 1.0f;
            z0 = std::min(z0, x.pos.z);
            z1 = std::max(z1, x.pos.z);
        }
    }
    check(struck > 0.0f && off < 0.02f * struck, "of its scratches, on the far side", off / std::max(struck, 1.0f), "< 0.02");
    check(z1 - z0 > 2.0f, "they run along, m", z1 - z0, "> 2");
    torn(s, "scraped");
}

static void testScratch() {
    std::printf("[rubbed along its door, plain and as a model]\n");
    float area[2] = {}, bare[2] = {}, light = 0.0f;
    for (int model = 0; model < 2; ++model) {
        Stage s("hatch");
        const int door = s.part("door_fr");
        if (model) {
            std::vector<ShellModel> m;
            const VehicleSlot& sl = s.view.shell.slots()[(size_t)door];
            for (int i = 0; i < s.view.shell.pieceCount(); ++i) {
                if (s.view.shell.piece(i).slot != door) continue;
                ShellModel x;
                x.mesh = s.view.shell.piece(i).mesh;
                for (SimpleVertex& v : x.mesh.verts) v.pos = v.pos - s.car.def.toBody(sl.origin);
                m.push_back(std::move(x));
            }
            check(s.view.shell.put(sl.name, m), "a model for the door", 1, "1");
        }
        s.run(0.1f);
        CrashEvent e;
        e.type = CrashEventType::Scrape;
        e.point = s.car.car.position() + Vec3(0.5f * s.car.def.width, 0.0f, 0.25f);
        e.dir = Vec3(0, 0, -0.5f);
        e.value = 300.0f * 0.5f;
        e.part = door;
        Vec3 mid;
        s.view.tell(e);
        s.run(2.0f / 60.0f);
        if (!model) light = rubbed(s, door, mid);
        e.value = 3000.0f * 0.5f;
        s.view.tell(e);
        s.run(2.0f / 60.0f);
        area[model] = rubbed(s, door, mid);
        bare[model] = rubbed(s, door, mid, true);
        Vec3 no;
        check(area[model] > 0.01f && std::fabs(rubbed(s, -1, no) - area[model]) < 1.0e-6f, "rubbed on the door and nowhere else, m2", area[model], "> 0.01");
        check(length(mid - e.point) < 0.15f, "its middle from where it was rubbed, m", length(mid - e.point), "< 0.15");
        if (model) continue;
        s.parts.tearOff(door);
        s.car.car.setBodyState(s.car.car.position(), s.car.car.rotation(), Vec3(0, 0, 8.0f), Vec3());
        s.run(1.5f);
        const std::vector<Vec3> d = s.seen(door);
        Vec3 at;
        for (const Vec3& p : d) at += p / (float)d.size();
        const float left = rubbed(s, door, mid);
        check(left > 0.8f * area[0] && length(mid - at) < 0.5f, "gone with the door: of it from the door, m", length(mid - at), "< 0.5");
        s.car.repair();
        s.run(2.0f / 60.0f);
        check(rubbed(s, -1, no) == 0.0f, "repaired: rubbed still, m2", rubbed(s, -1, no), "0");
    }
    check(area[0] > 1.5f * light, "ten times as hard: so many times as much rubbed", area[0] / std::max(light, 1.0e-6f), "> 1.5");
    check(std::fabs(area[1] / area[0] - 1.0f) < 0.05f && bare[1] > 0.0f, "on the model against on the plain door", area[1] / area[0], "within 5%");
}

int main() {
    testRest();
    testDoor();
    testGlass();
    testWall();
    testCorner();
    testScratch();
    testSwipe();
    std::printf(g_fail ? "\nFAILED (%d failures)\n" : "\nall good (0 failures)\n", g_fail);
    return g_fail ? 1 : 0;
}
