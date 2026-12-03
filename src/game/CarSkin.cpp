// =============================================================================
//  CarSkin.cpp - see CarSkin.h.
// =============================================================================
#include "CarSkin.h"
#include "CarBody.h"
#include "../damage/VehicleDamage.h"
#include "../phys/CarHybrid.h"
#include "../render/MeshOrient.h"
#include <algorithm>
#include <chrono>
#include <cmath>

namespace pm {

namespace {

const SkinPart* findPart(const std::vector<SkinPart>& parts, SkinPartKind k, int index) {
    for (const SkinPart& p : parts)
        if (p.kind == k && p.index == index) return &p;
    return nullptr;
}

// The highest point of a mesh straight above (x, z), or -1e9 if none of its
// triangles is there.
float topAt(const SimpleMeshData& m, float x, float z) {
    float best = -1.0e9f;
    for (size_t i = 0; i + 2 < m.idx.size(); i += 3) {
        const Vec3& a = m.verts[m.idx[i]].pos;
        const Vec3& b = m.verts[m.idx[i + 1]].pos;
        const Vec3& c = m.verts[m.idx[i + 2]].pos;
        // Barycentric in the XZ plane.
        const float d = (b.z - c.z) * (a.x - c.x) + (c.x - b.x) * (a.z - c.z);
        if (std::fabs(d) < 1.0e-12f) continue;
        const float l0 = ((b.z - c.z) * (x - c.x) + (c.x - b.x) * (z - c.z)) / d;
        const float l1 = ((c.z - a.z) * (x - c.x) + (a.x - c.x) * (z - c.z)) / d;
        const float l2 = 1.0f - l0 - l1;
        const float e = -1.0e-5f;
        if (l0 < e || l1 < e || l2 < e) continue;
        best = std::max(best, l0 * a.y + l1 * b.y + l2 * c.y);
    }
    return best;
}

void boxOf(const SimpleMeshData& m, Vec3& lo, Vec3& hi) {
    lo = Vec3(1e9f, 1e9f, 1e9f);
    hi = Vec3(-1e9f, -1e9f, -1e9f);
    for (const SimpleVertex& v : m.verts) {
        lo = Vec3(std::min(lo.x, v.pos.x), std::min(lo.y, v.pos.y), std::min(lo.z, v.pos.z));
        hi = Vec3(std::max(hi.x, v.pos.x), std::max(hi.y, v.pos.y), std::max(hi.z, v.pos.z));
    }
}

} // namespace

void drawnCarParts(CarKind kind, std::vector<SkinPart>& out) {
    out.clear();
    Vehicle car;
    car.init(kind);
    const ChassisSpec& spec = car.spec;
    Vec3 wheelLocal[WheelCount];
    for (int i = 0; i < WheelCount; ++i) wheelLocal[i] = car.wheelRestLocal(i);
    VehicleDamage dmg;
    dmg.init(spec, wheelLocal);
    const Vec3 paint = carPaint(kind);

    auto add = [&](SkinPartKind k, int index, const std::string& name, std::vector<std::string> groups,
                   SimpleMeshData& m) {
        if (m.verts.empty()) return;
        SkinPart p;
        p.kind = k;
        p.index = index;
        p.name = name;
        p.groupKinds = std::move(groups);
        p.mesh = m;
        // The renderer turns a mesh to its normals as it uploads it, from the
        // normals in the mesh's own space. A lattice mesh carries its normals
        // in each triangle's frame instead, so the turning is done here.
        orientToNormals(p.mesh.verts.data(), p.mesh.verts.size(), p.mesh.idx.data(), p.mesh.idx.size());
        out.push_back(std::move(p));
    };

    SimpleMeshData d;
    Vec3 pivot;
    CarBody::buildShell(spec, wheelLocal, paint, d);
    // The greenhouse frame is under the glass: its pillars and sills go
    // with the panes' triangles (body nodes all, so they stay when a pane
    // breaks).
    add(SkinPartKind::Shell, 0, "shell", { "body", "glass_front", "glass_rear", "glass_side_l", "glass_side_r" }, d);
    CarBody::buildChrome(spec, d);
    add(SkinPartKind::Chrome, 0, "chrome", { "body", "bumper_f", "bumper_r", "glass_front", "glass_rear" }, d);

    const char* panelName[PanelCount] = { "bumper_f", "bumper_r", "hood", "trunk", "door_l", "door_r",
                                          "mirror_l", "mirror_r" };
    // VehicleDamage has one door a side; the lattice's front doors carry it.
    const char* panelGroup[PanelCount] = { "bumper_f", "bumper_r", "hood", "body",
                                           "door_fl", "door_fr", "door_fl", "door_fr" };
    for (int i = 0; i < PanelCount; ++i) {
        CarBody::buildPanel(spec, i, dmg.panelGeom(i), paint, d, pivot);
        add(SkinPartKind::Panel, i, panelName[i], { panelGroup[i] }, d);
    }
    const char* paneName[GlassCount] = { "windscreen", "rear_window", "window_l", "window_r" };
    const char* paneGroup[GlassCount] = { "glass_front", "glass_rear", "glass_side_l", "glass_side_r" };
    for (int i = 0; i < GlassCount; ++i) {
        CarBody::buildPane(spec, i, d);
        add(SkinPartKind::Pane, i, paneName[i], { paneGroup[i] }, d);
    }
    const char* lampName[LampCount] = { "head_l", "head_r", "tail_l", "tail_r" };
    for (int i = 0; i < LampCount; ++i) {
        const LampGeom& lg = dmg.lampGeom(i);
        CarBody::buildLamp(spec, lg, d);
        add(SkinPartKind::Lamp, i, lampName[i], { "body", lg.head ? "bumper_f" : "bumper_r" }, d);
        if (!out.empty() && out.back().kind == SkinPartKind::Lamp && out.back().index == i) {
            out.back().lampDir = lg.dir;
            out.back().lampHead = lg.head;
        }
    }
}

CarProfile measureCarProfile(CarKind kind, const std::vector<SkinPart>& parts) {
    CarProfile P;
    Vehicle car;
    car.init(kind);
    const ChassisSpec& spec = car.spec;
    const float up = spec.cgHeight;   // car y -> height above the ground
    const SkinPart* shell = findPart(parts, SkinPartKind::Shell, 0);
    const SkinPart* hood = findPart(parts, SkinPartKind::Panel, PanelHood);
    const SkinPart* trunk = findPart(parts, SkinPartKind::Panel, PanelTrunk);
    const SkinPart* door = findPart(parts, SkinPartKind::Panel, PanelDoorL);
    const SkinPart* screen = findPart(parts, SkinPartKind::Pane, GlassWindscreen);
    const SkinPart* rear = findPart(parts, SkinPartKind::Pane, GlassRear);
    const SkinPart* side = findPart(parts, SkinPartKind::Pane, GlassSideL);
    if (!shell || !hood || !door || !screen || !rear || !side) return P;

    Vec3 lo, hi;
    boxOf(door->mesh, lo, hi);
    // The door is a panel lifted clear of the side: the side is under it.
    P.sideX = -lo.x - 0.02f;
    P.doorFoot = lo.y + up;
    P.zDoorF = hi.z;
    P.zDoorR = lo.z;
    P.doors = 2;
    boxOf(screen->mesh, lo, hi);
    P.zScreenTop = lo.z;
    boxOf(rear->mesh, lo, hi);
    P.zRearTop = hi.z;
    P.zRearFoot = lo.z;
    // A side window: its foot is the belt; across, the lattice's belt node
    // goes halfway between the glass and the body's side below it.
    boxOf(side->mesh, lo, hi);
    P.yBelt = lo.y + up;
    float footX = 0.0f, topX = 0.0f;
    int nFoot = 0, nTop = 0;
    for (const SimpleVertex& v : side->mesh.verts) {
        if (v.pos.y < lo.y + 0.02f) { footX += -v.pos.x; ++nFoot; }
        if (v.pos.y > hi.y - 0.02f) { topX += -v.pos.x; ++nTop; }
    }
    footX /= (float)std::max(nFoot, 1);
    topX /= (float)std::max(nTop, 1);
    P.beltX = 0.5f * (footX + P.sideX);
    P.railX = topX;

    // The roof line down the middle: shell, glass and boot lid, nose to tail.
    const float half = 0.5f * spec.bodyLength;
    const int n = 88;
    P.yRoof = 0.0f;
    for (int i = 0; i <= n; ++i) {
        const float z = half - 2.0f * half * (float)i / (float)n;
        float y = topAt(shell->mesh, 0.0f, z);
        y = std::max(y, topAt(screen->mesh, 0.0f, z));
        y = std::max(y, topAt(rear->mesh, 0.0f, z));
        if (trunk) y = std::max(y, topAt(trunk->mesh, 0.0f, z));
        if (y < -1.0e8f) continue;
        P.top.push_back({ z, y + up });
        P.yRoof = std::max(P.yRoof, y + up);
    }
    // The bonnet's middle, and the nose ahead of it.
    boxOf(hood->mesh, lo, hi);
    for (int i = 0; i <= n; ++i) {
        const float z = half - 2.0f * half * (float)i / (float)n;
        if (z < lo.z) break;
        float y = topAt(hood->mesh, 0.0f, z);
        if (y < -1.0e8f) y = topAt(shell->mesh, 0.0f, z);
        if (y < -1.0e8f) continue;
        P.hood.push_back({ z, y + up });
    }
    // The right-hand lamps' lenses: the lattice puts the triangles that break
    // them there.
    for (const SkinPart& p : parts) {
        if (p.kind != SkinPartKind::Lamp || (p.index != LampHeadR && p.index != LampTailR)) continue;
        boxOf(p.mesh, lo, hi);
        (p.index == LampHeadR ? P.headLamp : P.tailLamp) = (lo + hi) * 0.5f;
    }
    P.set = P.top.size() >= 2 && P.hood.size() >= 2;
    return P;
}

CarDims skinnedCarDims(CarKind kind) {
    Vehicle car;
    car.init(kind);
    CarDims d = carDims(car.spec, kind);
    std::vector<SkinPart> parts;
    drawnCarParts(kind, parts);
    d.profile = measureCarProfile(kind, parts);
    return d;
}

void bindSkinParts(const SoftBody& b, const CarLattice& lat, const SkinRig& rig, std::vector<SkinPart>& parts) {
    const std::vector<int> bodyNodes = skinNodes(b, { lat.groupOf("body") });
    for (SkinPart& p : parts) {
        p.groups.clear();
        for (const std::string& k : p.groupKinds) p.groups.push_back(lat.groupOf(k.c_str()));
        std::vector<int> nodes = skinNodes(b, p.groups);
        if (nodes.size() < 4) nodes = bodyNodes;
        p.binds.assign(p.mesh.verts.size(), SkinBind());
        p.worstReach = 0.0f;
        double sum = 0.0;
        for (size_t i = 0; i < p.mesh.verts.size(); ++i) {
            p.binds[i] = bindVertex(rig, nodes, p.mesh.verts[i].pos);
            p.worstReach = std::max(p.worstReach, p.binds[i].reach);
            sum += p.binds[i].reach;
        }
        p.meanReach = p.mesh.verts.empty() ? 0.0f : (float)(sum / (double)p.mesh.verts.size());
    }
}

void buildSkinParts(CarKind kind, const SoftBody& b, const CarLattice& lat, const SkinRig& rig,
                    std::vector<SkinPart>& out) {
    drawnCarParts(kind, out);
    bindSkinParts(b, lat, rig, out);
}

namespace {

// Normals off the triangles, summed per vertex (the mesh faces its normals,
// so a triangle's cross product points out), area weighted, not normalized.
void faceNormals(const std::vector<SimpleVertex>& v, const std::vector<uint32_t>& idx, std::vector<Vec3>& out) {
    out.assign(v.size(), Vec3());
    for (size_t t = 0; t + 2 < idx.size(); t += 3) {
        const uint32_t a = idx[t], b = idx[t + 1], c = idx[t + 2];
        const Vec3 g = cross(v[b].pos - v[a].pos, v[c].pos - v[a].pos);
        out[a] += g; out[b] += g; out[c] += g;
    }
}

} // namespace

void skinPart(const SkinPart& p, const SkinRig& rig, const std::vector<Vec3>& x, std::vector<SimpleVertex>& out) {
    const size_t n = p.mesh.verts.size();
    out.resize(n);
    // Where each vertex goes and how its surroundings turned it.
    std::vector<Quat> turn(n);
    for (size_t i = 0; i < n; ++i) {
        const SimpleVertex& v0 = p.mesh.verts[i];
        const SkinBind& s = p.binds[i];
        Vec3 pos;
        Quat q(0, 0, 0, 0);
        for (int k = 0; k < 4; ++k) {
            const float w = s.w[k];
            if (w <= 0.0f) continue;
            const int j = s.n[k];
            Quat qj = rig.q[(size_t)j];
            if (dot(qj, q) < 0.0f) qj = Quat(-qj.x, -qj.y, -qj.z, -qj.w);
            pos += (x[(size_t)j] + rotate(rig.q[(size_t)j], v0.pos - rig.rest[(size_t)j])) * w;
            q = Quat(q.x + qj.x * w, q.y + qj.y * w, q.z + qj.z * w, q.w + qj.w * w);
        }
        turn[i] = normalize(q);
        out[i] = v0;
        out[i].pos = pos;
    }
    // The normal it was drawn with, turned, plus whatever the bending did to
    // the surface since: a car carried whole keeps its own normals exactly,
    // a crease shades as a crease.
    static thread_local std::vector<Vec3> g0, g1;
    faceNormals(p.mesh.verts, p.mesh.idx, g0);
    faceNormals(out, p.mesh.idx, g1);
    for (size_t i = 0; i < n; ++i) {
        const Vec3 n0 = rotate(turn[i], normalizeSafe(p.mesh.verts[i].nrm, Vec3(0, 1, 0)));
        // A vertex whose triangles have next to no area between them (a
        // slab's rim, a fan's centre) has no surface normal to go by.
        const float a0 = lengthSq(g0[i]), a1 = lengthSq(g1[i]);
        if (a0 < 1.0e-12f || a1 < 1.0e-12f) { out[i].nrm = n0; continue; }
        const Vec3 bentBy = g1[i] * (1.0f / std::sqrt(a1)) - rotate(turn[i], g0[i] * (1.0f / std::sqrt(a0)));
        out[i].nrm = normalizeSafe(n0 + bentBy, n0);
    }
}

// ================================ CarSkin ===================================
bool CarSkin::create(Renderer& gfx, CarKind kind, const SoftBody& lattice, const CarLattice& lat,
                     const std::vector<Vec3>& rest) {
    release();
    buildSkinRig(lattice, rest, m_rig);
    buildSkinParts(kind, lattice, lat, m_rig, m_parts);
    m_gpu.resize(m_parts.size());
    for (size_t i = 0; i < m_parts.size(); ++i)
        gfx.updateDynamicMesh(m_gpu[i], m_parts[i].mesh.verts, m_parts[i].mesh.idx);
    return !m_parts.empty();
}

void CarSkin::release() {
    for (GpuMesh& g : m_gpu) g.release();
    m_gpu.clear();
    m_parts.clear();
}

void CarSkin::update(Renderer& gfx, const std::vector<Vec3>& x) {
    if (m_parts.empty() || x.size() != m_rig.rest.size()) return;
    const auto t0 = std::chrono::high_resolution_clock::now();
    updateSkinRig(m_rig, x);
    for (size_t i = 0; i < m_parts.size(); ++i) {
        skinPart(m_parts[i], m_rig, x, m_work);
        gfx.updateDynamicMesh(m_gpu[i], m_work, m_parts[i].mesh.idx);
    }
    m_lastMs = std::chrono::duration<float, std::milli>(std::chrono::high_resolution_clock::now() - t0).count();
}

} // namespace pm
