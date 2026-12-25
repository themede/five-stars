#include "CarAsset.h"
#include "../render/Gltf.h"
#include <cctype>
#include <cmath>
#include <algorithm>
#include <fstream>

namespace pm {
namespace {

std::string lowerCopy(const std::string& s) {
    std::string o = s;
    for (char& c : o) c = (char)std::tolower((unsigned char)c);
    return o;
}

// Collision / LOD leftovers from a GTA export. They are not the car.
bool skipPart(const std::string& name) {
    const std::string n = lowerCopy(name);
    if (n.find("wheel") != std::string::npos) return false;
    if (n.find("collision") != std::string::npos) return true;
    if (n.find("dummy") != std::string::npos) return true;
    if (n.find("_col") != std::string::npos) return true;
    if (n.find("bound") != std::string::npos) return true;
    if (n.find("lod2") != std::string::npos || n.find("lod3") != std::string::npos) return true;
    if (n.find("shadow") != std::string::npos) return true;
    return false;
}

// -1 = body, 0..3 = a corner, -2 = a wheel we cannot place (spare, etc.)
int classifyPart(const std::string& name) {
    const std::string n = lowerCopy(name);
    const bool wheel = n.find("wheel") != std::string::npos ||
                       n.find("tyre") != std::string::npos ||
                       n.find("tire") != std::string::npos;
    if (!wheel) return -1;

    // GTA add-on bones: wheel_lf, wheel_rf, wheel_lr, wheel_rr.
    if (n.find("wheel_lf") != std::string::npos || n.find("wheellf") != std::string::npos ||
        n.find("wheel_fl") != std::string::npos) return WheelFL;
    if (n.find("wheel_rf") != std::string::npos || n.find("wheelrf") != std::string::npos ||
        n.find("wheel_fr") != std::string::npos) return WheelFR;
    if (n.find("wheel_lr") != std::string::npos || n.find("wheellr") != std::string::npos ||
        n.find("wheel_rl") != std::string::npos) return WheelRL;
    if (n.find("wheel_rr") != std::string::npos || n.find("wheelrr") != std::string::npos)
        return WheelRR;

    const bool front = n.find("front") != std::string::npos;
    const bool back  = n.find("back") != std::string::npos || n.find("rear") != std::string::npos;
    const bool left  = n.find("left") != std::string::npos;
    const bool right = n.find("right") != std::string::npos;
    if (front && left)  return WheelFL;
    if (front && right) return WheelFR;
    if (back && left)   return WheelRL;
    if (back && right)  return WheelRR;
    return -2;
}

bool fileReadable(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    return f.good();
}

Vec3 centroidOf(const std::vector<SimpleVertex>& v) {
    if (v.empty()) return Vec3();
    Vec3 s;
    for (const SimpleVertex& x : v) s += x.pos;
    return s * (1.0f / (float)v.size());
}

void appendPart(SimpleMeshData& dst, const GltfPart& src) {
    const uint32_t base = (uint32_t)dst.verts.size();
    dst.verts.insert(dst.verts.end(), src.verts.begin(), src.verts.end());
    dst.idx.reserve(dst.idx.size() + src.idx.size());
    for (uint32_t i : src.idx) dst.idx.push_back(base + i);
}

void xformMesh(SimpleMeshData& d, const Quat& rot, bool mirrorX, float s, const Vec3& t) {
    for (SimpleVertex& v : d.verts) {
        Vec3 p = rotate(rot, v.pos);
        Vec3 n = rotate(rot, v.nrm);
        if (mirrorX) { p.x = -p.x; n.x = -n.x; }
        v.pos = p * s + t;
        v.nrm = normalizeSafe(n, v.nrm);
    }
    if (mirrorX) {
        for (size_t i = 0; i + 2 < d.idx.size(); i += 3)
            std::swap(d.idx[i + 1], d.idx[i + 2]);
    }
}

} // namespace

const char* carAssetFileName(CarKind k) {
    switch (k) {
    case CarKind::Hatchback: return "hatchback-sports.glb";
    case CarKind::HotHatch:  return "hatchback-sports.glb";
    case CarKind::Sports:    return "sedan-sports.glb";
    case CarKind::Muscle:    return "sedan.glb";
    case CarKind::Rally:     return "suv.glb";
    case CarKind::Van:       return "van.glb";
    case CarKind::EV:        return "race-future.glb";
    case CarKind::Sedan:     return "sedan.glb";
    case CarKind::Wagon:     return "wagon.glb";
    case CarKind::SUV:       return "suv.glb";
    default:                 return "sedan.glb";
    }
}

std::string carAssetPath(CarKind k, const std::string& assetRoot) {
    if (assetRoot.empty() || commercialCab(k) || fleetVariant(k)) return std::string();
    const std::string dir = assetRoot + "\\cars\\";
    // Sports: a dropped VX220 / custom roadster wins over the Kenney fallback.
    if (k == CarKind::Sports) {
        const char* prefer[] = { "vx220.glb", "vx220.gltf", "sports.glb", "sports.gltf" };
        for (const char* n : prefer) {
            const std::string p = dir + n;
            if (fileReadable(p)) return p;
        }
    }
    const std::string fallback = dir + carAssetFileName(k);
    return fileReadable(fallback) ? fallback : std::string();
}

bool loadCarAsset(const std::string& path, const ChassisSpec& spec,
                  CarAsset& out, std::string& error) {
    out = CarAsset();
    error.clear();

    GltfModel gm;
    if (!loadGltf(path, gm, error)) return false;
    if (gm.parts.empty()) {
        error = "no mesh in " + path;
        return false;
    }

    GltfPart wheelPart[WheelCount];
    bool have[WheelCount] = {};
    SimpleMeshData body;

    for (const GltfPart& p : gm.parts) {
        if (skipPart(p.name)) continue;
        const int w = classifyPart(p.name);
        if (w >= 0 && w < WheelCount && !have[w]) {
            wheelPart[w] = p;
            have[w] = true;
        } else if (w == -2) {
            continue;
        } else {
            appendPart(body, p);
        }
    }
    if (body.verts.empty()) {
        error = "no body mesh in " + path;
        return false;
    }

    const bool allWheels = have[0] && have[1] && have[2] && have[3];
    Quat rot = Quat::identity();
    bool mirrorX = false;
    if (allWheels) {
        const Vec3 front = (centroidOf(wheelPart[WheelFL].verts) +
                            centroidOf(wheelPart[WheelFR].verts)) * 0.5f;
        const Vec3 rear  = (centroidOf(wheelPart[WheelRL].verts) +
                            centroidOf(wheelPart[WheelRR].verts)) * 0.5f;
        if (front.z < rear.z) rot = Quat::rotY(PI);
        const Vec3 left = rotate(rot, (centroidOf(wheelPart[WheelFL].verts) +
                                       centroidOf(wheelPart[WheelRL].verts)) * 0.5f);
        // Kenney authors +X as left. After the Z flip the names are still on
        // the wrong side of the engine's +X-is-right convention.
        if (left.x > 0.0f) mirrorX = true;
    }

    auto placed = [&](const Vec3& p) {
        Vec3 q = rotate(rot, p);
        if (mirrorX) q.x = -q.x;
        return q;
    };

    float s = 1.0f;
    Vec3 t;
    if (allWheels) {
        const Vec3 fl = placed(centroidOf(wheelPart[WheelFL].verts));
        const Vec3 fr = placed(centroidOf(wheelPart[WheelFR].verts));
        const Vec3 rl = placed(centroidOf(wheelPart[WheelRL].verts));
        const Vec3 rr = placed(centroidOf(wheelPart[WheelRR].verts));
        const Vec3 front = (fl + fr) * 0.5f;
        const Vec3 rear  = (rl + rr) * 0.5f;
        const float modelWb = std::fabs(front.z - rear.z);
        s = spec.wheelbase / std::max(modelWb, 0.05f);

        float ground = 1.0e9f;
        for (int i = 0; i < WheelCount; ++i)
            for (const SimpleVertex& v : wheelPart[i].verts)
                ground = std::min(ground, placed(v.pos).y);

        t.y = -spec.cgHeight - ground * s;
        t.z = (1.0f - spec.frontWeight) * spec.wheelbase - front.z * s;
        t.x = -0.5f * (fl.x + fr.x + rl.x + rr.x) * s;
    } else {
        Vec3 mn(1.0e9f, 1.0e9f, 1.0e9f), mx(-1.0e9f, -1.0e9f, -1.0e9f);
        for (const SimpleVertex& v : body.verts) {
            const Vec3 p = placed(v.pos);
            mn = Vec3(std::min(mn.x, p.x), std::min(mn.y, p.y), std::min(mn.z, p.z));
            mx = Vec3(std::max(mx.x, p.x), std::max(mx.y, p.y), std::max(mx.z, p.z));
        }
        const Vec3 size = mx - mn;
        s = spec.bodyLength / std::max(size.z, 0.05f);
        t.x = -(mn.x + mx.x) * 0.5f * s;
        t.y = -spec.cgHeight - mn.y * s;
        t.z = -(mn.z + mx.z) * 0.5f * s;
    }

    xformMesh(body, rot, mirrorX, s, t);
    // The original fleet shares identical low-poly wheel geometry and an
    // opaque cabin. Keep GLB overrides, including replacement body files.
    out.starterMesh = allWheels && body.idx.size() <= 900*3;
    for (int i = 0; i < WheelCount; ++i)
        out.starterMesh = out.starterMesh && wheelPart[i].idx.size() == 332*3;
    out.body = std::move(body);

    if (allWheels) {
        out.hasWheels = true;
        for (int i = 0; i < WheelCount; ++i) {
            SimpleMeshData w;
            w.verts = std::move(wheelPart[i].verts);
            w.idx = std::move(wheelPart[i].idx);
            xformMesh(w, rot, mirrorX, s, t);
            const Vec3 c = centroidOf(w.verts);
            out.wheelFit[i] = c;
            for (SimpleVertex& v : w.verts) v.pos -= c;
            out.wheel[i] = std::move(w);
        }
    }
    return out.valid();
}

} // namespace pm
