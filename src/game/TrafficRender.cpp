// =============================================================================
//  TrafficRender.cpp - what the traffic looks like.
//
//  Split off from Traffic.cpp so the driving can be tested against nothing but
//  the road network (see tests/traffic_flow.cpp), exactly like Water and Roads.
//
//  The bodies are not new art. Every traffic car is lofted from the same
//  ChassisSpec the player's car uses, through the same CarBody functions - so a
//  van in the traffic is the size of the van the player can drive, and a change
//  to a car's proportions shows up in both at once.
//
//  What is different is the granularity. CarPlay draws thirteen meshes per car,
//  because the player's car can lose a door and burst a window. A traffic car
//  cannot, so its shell, its eight panels and its four panes are merged into ONE
//  mesh per kind at startup: five draws a car instead of seventeen, which is what
//  makes twenty five of them affordable through six passes a frame.
// =============================================================================
#include "Traffic.h"
#include "../world/LandHeight.h"
#include "CarBody.h"
#include "CarAsset.h"
#include "../damage/VehicleDamage.h"
#include "../render/MeshBuilder.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {

const Vec3 kHeadlight(1.00f, 0.96f, 0.88f);
const Vec3 kTailLight(1.00f, 0.13f, 0.07f);
const Vec3 kHazard(1.00f, 0.55f, 0.06f);

void append(SimpleMeshData& dst, const SimpleMeshData& src, const Vec3& colour) {
    const uint32_t base = (uint32_t)dst.verts.size();
    dst.verts.reserve(dst.verts.size() + src.verts.size());
    for (const SimpleVertex& v : src.verts) {
        SimpleVertex w = v;
        w.col = Vec3(v.col.x * colour.x, v.col.y * colour.y, v.col.z * colour.z);
        dst.verts.push_back(w);
    }
    for (uint32_t i : src.idx) dst.idx.push_back(base + i);
}

} // namespace

// ================================ meshes =====================================
bool Traffic::createMeshes(Renderer& r) {
    releaseMeshes();

    for (int k = 0; k < (int)CarKind::Count; ++k) {
        const ChassisSpec sp = carChassis((CarKind)k);
        KindMesh& km = m_mesh[k];
        km.cgHeight = sp.cgHeight;

        // Where the wheels sit at rest, derived the way the chassis derives it:
        // the centre of mass is not halfway between the axles, it is wherever the
        // static weight distribution puts it.
        const float wb = std::max(sp.wheelbase, 0.5f);
        const float fw = clampf(sp.frontWeight, 0.2f, 0.8f);
        const float toRear = fw * wb, toFront = wb - toRear;
        for (int i = 0; i < WheelCount; ++i) {
            const bool front = wheelIsFront(i);
            const float track = front ? sp.trackFront : sp.trackRear;
            km.wheelLocal[i] = Vec3((wheelIsLeft(i) ? -0.5f : 0.5f) * track,
                                    sp.tyre.radius - sp.cgHeight,
                                    front ? toFront : -toRear);
        }

        // Lamps, same millimetres as VehicleDamage so the lenses sit in the bezels.
        const float gnd = -sp.cgHeight;
        km.lampLocal[0] = Vec3(-0.34f * sp.bodyWidth, gnd + 0.46f * sp.bodyHeight,  0.505f * sp.bodyLength);
        km.lampLocal[1] = Vec3( 0.34f * sp.bodyWidth, gnd + 0.46f * sp.bodyHeight,  0.505f * sp.bodyLength);
        km.lampLocal[2] = Vec3(-0.35f * sp.bodyWidth, gnd + 0.47f * sp.bodyHeight, -0.455f * sp.bodyLength);
        km.lampLocal[3] = Vec3( 0.35f * sp.bodyWidth, gnd + 0.47f * sp.bodyHeight, -0.455f * sp.bodyLength);

        km.useAsset = false;
        km.useAssetWheels = false;
        CarAsset asset;
        std::string aerr;
        const std::string path = carAssetPath((CarKind)k, m_assetRoot);
        if (!path.empty() && loadCarAsset(path, sp, asset, aerr) && asset.valid() && !asset.starterMesh) {
            km.body = r.createSimpleMesh(asset.body.verts, asset.body.idx);
            km.useAsset = km.body.indexCount > 0;
            if (km.useAsset && asset.hasWheels) {
                km.useAssetWheels = true;
                for (int i = 0; i < WheelCount; ++i) {
                    km.assetWheel[i] = r.createSimpleMesh(asset.wheel[i].verts, asset.wheel[i].idx);
                    km.wheelLocal[i] = asset.wheelFit[i];
                }
                km.wheel = r.createSimpleMesh(asset.wheel[0].verts, asset.wheel[0].idx);
            }
        }

        if (!km.useAsset) {
            CarBody::CityModel model;
            const Vec3 white(1, 1, 1);
            CarBody::buildCityModel((CarKind)k,sp,white,false,model);
            if (k == (int)CarKind::Hatchback) {
                SimpleMeshData shell = model.shell, metal = model.metal, pane, door, trim, doorPane;
                for (int i = 0; i < PanelCount; ++i)
                    append(i == PanelDoorR || i == PanelMirrorR ? door : shell, model.panel[i], white);
                for (int i = 0; i < GlassCount; ++i) {
                    append(i == GlassSideR ? trim : metal, model.glass[i], white);
                    append(i == GlassSideR ? doorPane : pane, model.clear[i], white);
                }
                for (const auto& part : model.lamp) append(metal,part,white);
                auto mesh = [&](const SimpleMeshData& d) { return d.idx.empty() ? GpuMesh() : r.createSimpleMesh(d.verts, d.idx); };
                km.openBody = mesh(shell);
                km.openChrome = mesh(metal);
                km.openClear = mesh(pane);
                km.door = mesh(door);
                km.doorTrim = mesh(trim);
                km.doorClear = mesh(doorPane);
                km.doorPin = Vec3(0.44f * sp.bodyWidth, 0, CarBody::cityDoor((CarKind)k, sp, false).hingeZ);
            }
            for (const auto& part : model.panel) append(model.shell,part,white);
            for (const auto& part : model.glass) append(model.metal,part,white);
            for (const auto& part : model.lamp) append(model.metal,part,white);
            km.body = r.createSimpleMesh(model.shell.verts,model.shell.idx);
            km.screen.fit(model.clear[GlassWindscreen].verts, model.clear[GlassWindscreen].idx);
            SimpleMeshData clear;
            for (const auto& part : model.clear) append(clear,part,white);
            if (!clear.idx.empty()) km.clear = r.createSimpleMesh(clear.verts,clear.idx);
            km.chrome = r.createSimpleMesh(model.metal.verts,model.metal.idx);
            km.cabin = r.createSimpleMesh(model.cabin.verts,model.cabin.idx);
        }
        if (!km.useAssetWheels) {
            SimpleMeshData part;
            CarBody::buildCityWheel(sp.tyre.radius, sp.tyre.width, false, part);
            km.wheel = r.createSimpleMesh(part.verts, part.idx);
        }
    }

    SimpleMeshData lens;
    MeshBuilder::buildBox(Vec3(0.105f, 0.065f, 0.045f), Vec3(1, 1, 1), lens);
    m_lampMesh = r.createSimpleMesh(lens.verts, lens.idx);

    return m_mesh[0].body.indexCount > 0;
}

void Traffic::releaseMeshes() {
    for (int k = 0; k < (int)CarKind::Count; ++k) {
        m_mesh[k].body.release();
        m_mesh[k].wheel.release();
        m_mesh[k].chrome.release();
        m_mesh[k].cabin.release();
        m_mesh[k].clear.release();
        for (GpuMesh* m : { &m_mesh[k].openBody, &m_mesh[k].openChrome, &m_mesh[k].openClear,
                            &m_mesh[k].door, &m_mesh[k].doorTrim, &m_mesh[k].doorClear }) m->release();
        for (int i = 0; i < WheelCount; ++i) m_mesh[k].assetWheel[i].release();
        m_mesh[k].useAsset = false;
        m_mesh[k].useAssetWheels = false;
    }
    m_lampMesh.release();
}

// ================================ drawing ====================================
void Traffic::drawCar(Renderer& r, bool shadowPass, const Vec3& viewPos,
                      CarKind kind, const Vec3& pos, float yaw, float steer,
                      float wheelSpin, const Vec3& paint,
                      float brakeLight, float damage,
                      float clock, float blinker, float pitch, float rightDoor) const {
    const int ki = (int)kind;
    if (ki < 0 || ki >= (int)CarKind::Count) return;
    const KindMesh& km = m_mesh[ki];
    if (km.body.indexCount == 0) return;

    const float dist = lengthXZ(pos - viewPos);
    if (dist > drawFar) return;
    if (shadowPass && dist > 55.0f) return;

    const float lean = damage * 0.12f;
    const bool wrecked = damage > 0.55f;
    const Quat rot = Quat::rotY(yaw) *
                     (wrecked ? Quat::rotZ(lean) * Quat::rotX(-lean * 0.5f - pitch)
                              : Quat::rotX(-pitch));
    const Mat4 body = matFromQuatPos(rot, pos);

    if (!shadowPass) {
        Material mat;
        mat.roughness = lerpf(0.38f, 0.72f, damage);
        mat.clearCoat = damage < 0.45f;
        mat.reflectance = 0.52f;
        r.setMaterial(mat);
        r.setSurface(!km.useAsset && wrecked ? m_paintSurf : nullptr);
    }
    const Vec3 tint = km.useAsset
        ? Vec3(1, 1, 1) * (1.0f - 0.30f * damage)
        : paint * (1.0f - 0.30f * damage);
    const bool open = rightDoor > 1.0e-3f && km.door.indexCount > 0;
    const Mat4 leaf = matTranslate(km.doorPin * -1.0f) *
                      matFromQuatPos(Quat::axisAngle(Vec3(0, -1, 0), rightDoor), km.doorPin) * body;
    r.drawStatic(open ? km.openBody : km.body, body, tint, shadowPass);
    if (open) r.drawStatic(km.door, leaf, tint, shadowPass);

    if (km.chrome.indexCount > 0) {
        if (!shadowPass) {
            Material chrome;
            chrome.roughness = 0.16f;
            chrome.metallic = 1.0f;
            chrome.reflectance = 0.90f;
            r.setMaterial(chrome);
            r.setSurface(nullptr);
        }
        r.drawStatic(open ? km.openChrome : km.chrome, body, Vec3(1, 1, 1) * (1.0f - 0.20f * damage), shadowPass);
        if (open && km.doorTrim.indexCount) r.drawStatic(km.doorTrim, leaf, Vec3(1, 1, 1), shadowPass);
        if (!shadowPass) {
            Material mat;
            mat.roughness = lerpf(0.38f, 0.72f, damage);
            mat.clearCoat = damage < 0.45f;
            mat.reflectance = 0.52f;
            r.setMaterial(mat);
            r.setSurface(nullptr);
        }
    }

    if (km.cabin.indexCount && dist<75.f) {
        if (!shadowPass) {
            r.setMaterial(Materials::polymer());
            r.setSurface(nullptr);
        }
        r.drawStatic(km.cabin,body,Vec3(1,1,1),shadowPass);
    }
    if (dist < 75.0f) {
        if (!shadowPass) {
            Material rubber;
            rubber.roughness = 0.88f;
            rubber.reflectance = 0.35f;
            r.setMaterial(rubber);
            r.setSurface(km.useAssetWheels ? nullptr : m_rubberSurf);
        }
        for (int i = 0; i < WheelCount; ++i) {
            const Quat wq = rot * Quat::rotY(wheelIsFront(i) ? steer : 0.0f) *
                            Quat::rotX(wheelSpin);
            const Vec3 wp = pos + rotate(rot, km.wheelLocal[i]);
            const GpuMesh& wm = (km.useAssetWheels && km.assetWheel[i].indexCount > 0)
                ? km.assetWheel[i] : km.wheel;
            r.drawStatic(wm, matFromQuatPos(wq, wp), Vec3(1, 1, 1), shadowPass);
        }
    }

    if (!shadowPass && !wrecked) r.queueGlass(open ? km.openClear : km.clear, body);
    if (!shadowPass && open) r.queueGlass(km.doorClear, leaf);
    if (!shadowPass) r.setSurface(nullptr);
    if (shadowPass || dist > 95.0f || m_lampMesh.indexCount == 0 || km.useAsset) return;
    const bool flash = std::fmod(clock, 0.72f) < 0.38f;
    const bool hazard = blinker >= 1.5f && flash;
    const bool leftInd  = blinker < -0.5f && blinker > -1.5f && flash;
    const bool rightInd = blinker >  0.5f && blinker <  1.5f && flash;
    const float front = m_night * 34.0f;
    const float rear  = m_night * 4.5f + brakeLight * 20.0f;
    for (int i = 0; i < 4; ++i) {
        const bool isFront = (i < 2);
        const bool isLeft  = (i == 0 || i == 2);
        float emissive = isFront ? front : rear;
        Vec3 lampTint = isFront ? kHeadlight : kTailLight;
        if (hazard || (leftInd && isLeft) || (rightInd && !isLeft)) {
            emissive = 26.0f;
            lampTint = kHazard;
        }
        if (emissive < 0.05f) continue;
        Material m;
        m.roughness = 0.16f;
        m.reflectance = 0.6f;
        m.emissive = emissive;
        r.setMaterial(m);
        r.drawStatic(m_lampMesh, matFromQuatPos(rot, pos + rotate(rot, km.lampLocal[i])),
                     lampTint, false);
    }
}

void Traffic::draw(Renderer& r, bool shadowPass, const Vec3& viewPos) const {
    for (const TrafficCar& c : m_cars) {
        if (c.model >= 0 && drawOwn) {
            const float away = lengthXZ(c.pos - viewPos);
            if (away <= (shadowPass && !r.inDepthPrepass() ? 55.0f : drawFar)) drawOwn(r, c, away, shadowPass);
            continue;
        }
        drawCar(r, shadowPass, viewPos, c.kind, c.pos, c.yaw, c.steer,
                c.wheelSpin, c.paint, c.brakeLight, c.damage, c.clock, c.blinker, c.pitch);
    }
}

void Traffic::queueRain(CarRain& layer, const Vec3& eye, const Renderer& r) const {
    for (size_t i = 0; i < m_cars.size(); ++i) {
        const TrafficCar& c = m_cars[i];
        const KindMesh& km = m_mesh[(int)c.kind];
        const bool wrecked = c.damage > 0.55f;
        if (!km.body.indexCount || wrecked) continue;       // a wreck leans by its own matrix, and has no glass
        CarRain::Car w;
        w.toWorld = matFromQuatPos(Quat::rotY(c.yaw), c.pos);
        w.ground = -km.cgHeight;
        w.seed = std::floor(c.mass * 0.13f + c.aggression * 97.0f);
        w.water = c.wet;
        if (km.screen.ok && !km.useAsset) w.screen = &km.screen;
        if (!layer.begin(w, eye, r)) continue;
        layer.add(km.body, false);
        layer.add(km.clear, true);
    }
}

void Traffic::addLights(Renderer& r, float dim, const Vec3& viewPos) const {
    if (dim < 0.02f) return;

    // The light budget is shared with the street lamps, so only the traffic close
    // enough to light anything the player can see gets a real light. The rest keep
    // their emissive lenses, which at two hundred metres is all a headlight is.
    const int kMaxCars = 5;
    int given = 0;
    for (const TrafficCar& c : m_cars) {
        if (given >= kMaxCars) break;
        if (c.wrecked() && c.wreckAge > 4.0f) continue;      // dead car, dead lamps
        if (lengthXZ(c.pos - viewPos) > 48.0f) continue;

        const Vec3 fwd = c.forward();
        PunctualLight p;
        const float g = Land::gradeAt(c.pos.x, c.pos.z, fwd);
        p.position = Vec3(c.pos.x, 0.66f + Land::streetAt(c.pos.x, c.pos.z) + g * (c.halfLength + 0.15f), c.pos.z) + fwd * (c.halfLength + 0.15f);
        // Aimed at the road ten metres off, and falling away softly from the middle: a wide even
        // cone burnt the asphalt under the bumper white.
        p.direction = normalizeSafe(fwd + Vec3(0.0f, -0.07f + g, 0.0f), fwd);
        p.color = kHeadlight;
        p.intensity = 160.0f * dim;
        p.range = 32.0f;
        p.innerDeg = 5.0f;
        p.outerDeg = 36.0f;
        p.castsShadow = false;              // the atlas belongs to the street lamps
        r.addLight(p);
        ++given;
    }
}

void Traffic::debugDraw(Renderer& r) const {
    for (int i = 0; i < (int)m_cars.size(); ++i) {
        const TrafficCar& c = m_cars[i];
        const Vec3 f = c.forward() * c.halfLength;
        const Vec3 s = c.right() * c.halfWidth;
        const Vec3 up(0.0f, 0.05f, 0.0f);

        // The footprint the collision test actually uses, not a circle round it.
        const Vec3 col = c.wrecked() ? Vec3(1.0f, 0.15f, 0.10f)
                       : (c.state == DriveState::Changing) ? Vec3(1.0f, 0.80f, 0.15f)
                       : (c.speed < 0.5f) ? Vec3(0.9f, 0.4f, 0.9f)
                                          : Vec3(0.25f, 0.95f, 0.45f);
        const Vec3 a = c.pos + f + s + up, b = c.pos + f - s + up;
        const Vec3 d = c.pos - f - s + up, e = c.pos - f + s + up;
        r.line(a, b, col, 0.9f);
        r.line(b, d, col, 0.9f);
        r.line(d, e, col, 0.9f);
        r.line(e, a, col, 0.9f);

        // Where it is going: the rest of the junction curve, or the lane ahead.
        if (c.inJunction) {
            Vec3 prev = c.conn.at(c.s);
            for (int k = 1; k <= 6; ++k) {
                const Vec3 p = c.conn.at(c.s + (c.conn.length - c.s) * (float)k / 6.0f);
                r.line(prev + up, p + up, Vec3(1.0f, 0.5f, 0.1f), 0.7f);
                prev = p;
            }
        } else if (m_net) {
            const float len = m_net->laneLength(c.lane);
            r.line(c.pos + up, m_net->lanePoint(c.lane, len) + up,
                   Vec3(0.2f, 0.6f, 1.0f), 0.35f);
        }
    }
}

} // namespace pm
