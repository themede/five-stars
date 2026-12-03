// =============================================================================
//  make_material_grid.cpp - writes assets/material_grid.gltf.
//
//  A reference chart, and the first real asset file this engine has: a row of
//  dielectric spheres and a row of metal ones, roughness sweeping 0.05 to 0.95
//  across each, standing on a slab.
//
//  It is worth having for two separate reasons.
//
//  As a RENDERER reference: every one of those spheres is the same shape under
//  the same light, so anything that differs between them is the BRDF and only
//  the BRDF. A highlight that does not broaden smoothly left to right is a
//  roughness remap gone wrong; a metal row that looks like grey plastic is F0
//  not being taken from the base colour; a first sphere that does not mirror
//  the scene is the reflection cutoff, not the material.
//
//  As an IMPORTER test: it is the case a single blob cannot cover. Fifteen
//  primitives with fifteen different materials say immediately whether the
//  material of primitive 3 arrives on primitive 3, and the file is small enough
//  and plain enough to read by hand when it does not.
//
//  Build (see docs/README.md - module tests are not part of the CMake build):
//    cl /nologo /std:c++17 /EHsc /O2 tests\make_material_grid.cpp
//       src\render\Gltf.cpp src\render\Json.cpp /Fobuild\tobj\
//       /Fe:build\make_material_grid.exe
// =============================================================================
#include "../src/render/Gltf.h"
#include <cstdio>
#include <cmath>
#include <string>
#include <vector>

using namespace pm;

namespace {

// A UV sphere. Rings and segments are generous on purpose: this is a mirror at
// roughness 0.05, and a silhouette made of visible flats would be read as a
// fault in the reflection rather than in the mesh.
void makeSphere(const Vec3& centre, float radius, const Vec3& colour,
                int rings, int segments, GltfPart& out) {
    out.verts.clear();
    out.idx.clear();
    const float kPi = 3.14159265358979f;

    for (int r = 0; r <= rings; ++r) {
        const float v = (float)r / (float)rings;
        const float phi = v * kPi;                 // 0 at the north pole
        const float y = std::cos(phi), sr = std::sin(phi);
        for (int s = 0; s <= segments; ++s) {
            const float u = (float)s / (float)segments;
            const float theta = u * 2.0f * kPi;
            const Vec3 n(sr * std::cos(theta), y, sr * std::sin(theta));
            SimpleVertex vert;
            vert.pos = centre + n * radius;
            vert.nrm = n;
            vert.col = colour;
            vert.uv[0] = u; vert.uv[1] = v;
            out.verts.push_back(vert);
        }
    }
    const int stride = segments + 1;
    for (int r = 0; r < rings; ++r) {
        for (int s = 0; s < segments; ++s) {
            const uint32_t a = (uint32_t)(r * stride + s);
            const uint32_t b = a + 1;
            const uint32_t c = a + (uint32_t)stride;
            const uint32_t d = c + 1;
            // Wound so the face points away from the centre in THIS engine's
            // left handed space. The exporter reverses it again on the way out,
            // because glTF is right handed - do one of the two and not the
            // other and the sphere arrives inside out, lit from within. It is
            // worth saying that the first version of this line was wrong and
            // looked almost right: the silhouette of a sphere is a circle
            // whichever way round it is, so what showed was only that the
            // lighting seemed upside down. The check at the bottom of this file
            // is what actually settled it.
            out.idx.push_back(a); out.idx.push_back(b); out.idx.push_back(c);
            out.idx.push_back(b); out.idx.push_back(d); out.idx.push_back(c);
        }
    }
}

void makeBox(const Vec3& centre, const Vec3& half, const Vec3& colour, GltfPart& out) {
    out.verts.clear();
    out.idx.clear();
    const Vec3 n[6] = { Vec3(0,1,0), Vec3(0,-1,0), Vec3(1,0,0),
                        Vec3(-1,0,0), Vec3(0,0,1), Vec3(0,0,-1) };
    const Vec3 u[6] = { Vec3(1,0,0), Vec3(1,0,0), Vec3(0,0,-1),
                        Vec3(0,0,1), Vec3(1,0,0), Vec3(-1,0,0) };
    for (int f = 0; f < 6; ++f) {
        const Vec3 vv = cross(n[f], u[f]);
        const uint32_t base = (uint32_t)out.verts.size();
        for (int k = 0; k < 4; ++k) {
            const float su = (k == 0 || k == 3) ? -1.0f : 1.0f;
            const float sv = (k < 2) ? -1.0f : 1.0f;
            SimpleVertex vert;
            vert.pos = centre
                     + Vec3(n[f].x * half.x, n[f].y * half.y, n[f].z * half.z)
                     + Vec3(u[f].x * half.x, u[f].y * half.y, u[f].z * half.z) * su
                     + Vec3(vv.x * half.x,   vv.y * half.y,   vv.z * half.z)   * sv;
            vert.nrm = n[f];
            vert.col = colour;
            out.verts.push_back(vert);
        }
        // Two things have to be right here and each hides the other.
        //
        // The four corners above go round the face in order, so the two halves
        // must FAN from one corner - (0,1,2) and (0,2,3). Splitting them as
        // (0,2,1) and (1,2,3) looks like the same two triangles and gives them
        // opposite orientations, so exactly half of every face faces inwards.
        //
        // And which way round the fan goes cannot be assumed either, because
        // `cross(n, u)` does not have the same chirality on every face of this
        // table - so it is decided from the corners that were actually placed.
        //
        // Neither shows in a wireframe and neither changes the silhouette. What
        // shows is lighting that makes no sense, on some faces and not others.
        const Vec3 e1 = out.verts[base + 1].pos - out.verts[base].pos;
        const Vec3 e2 = out.verts[base + 2].pos - out.verts[base].pos;
        if (dot(cross(e1, e2), n[f]) > 0.0f) {
            out.idx.push_back(base); out.idx.push_back(base + 1); out.idx.push_back(base + 2);
            out.idx.push_back(base); out.idx.push_back(base + 2); out.idx.push_back(base + 3);
        } else {
            out.idx.push_back(base); out.idx.push_back(base + 2); out.idx.push_back(base + 1);
            out.idx.push_back(base); out.idx.push_back(base + 3); out.idx.push_back(base + 2);
        }
    }
}

} // namespace

int main() {
    const int   kCount   = 7;
    const float kRadius  = 0.26f;
    const float kSpacing = 0.66f;
    const float kZ       = 3.0f;      // a few metres in front of the spawn point
    const float x0 = -0.5f * (float)(kCount - 1) * kSpacing;

    std::vector<GltfPart> parts;

    // The slab. Rough and dark so it never competes with the spheres, and it is
    // what their shadows and contact shadows land on - a sphere floating over
    // nothing tells you nothing about either.
    {
        GltfPart slab;
        makeBox(Vec3(0.0f, 0.06f, kZ),
                Vec3(0.5f * (float)kCount * kSpacing, 0.06f, 0.75f),
                Vec3(0.20f, 0.20f, 0.21f), slab);
        slab.name = "slab";
        slab.material.roughness = 0.62f;
        slab.material.metallic  = 0.0f;
        parts.push_back(slab);
    }

    struct Row { float y; float metallic; Vec3 colour; const char* tag; };
    // Aluminium rather than a pure white metal: a real conductor tints its own
    // reflection, and that tint IS its base colour once metallic is 1.
    const Row rows[2] = {
        { 0.12f + kRadius,         0.0f, Vec3(0.74f, 0.72f, 0.70f), "dielectric" },
        { 0.12f + kRadius * 3.05f, 1.0f, Vec3(0.91f, 0.92f, 0.93f), "metal" },
    };

    for (const Row& row : rows) {
        for (int i = 0; i < kCount; ++i) {
            // Linear in PERCEPTUAL roughness, which is the point of the sweep:
            // the engine squares it into the GGX alpha itself, and a sweep that
            // is linear in alpha spends five of its seven steps looking matte.
            const float rough = 0.05f + (0.95f - 0.05f) * (float)i / (float)(kCount - 1);
            GltfPart p;
            makeSphere(Vec3(x0 + kSpacing * (float)i, row.y, kZ), kRadius, row.colour, 32, 48, p);
            char name[64];
            snprintf(name, sizeof(name), "%s_r%02d", row.tag, (int)(rough * 100.0f + 0.5f));
            p.name = name;
            p.material.roughness = rough;
            p.material.metallic  = row.metallic;
            parts.push_back(p);
        }
    }

    std::string err;
    if (!saveGltf("assets/material_grid.gltf", parts, err)) {
        printf("FAILED: %s\n", err.c_str());
        return 1;
    }

    size_t tris = 0, verts = 0;
    for (const GltfPart& p : parts) { tris += p.idx.size() / 3; verts += p.verts.size(); }
    printf("wrote assets/material_grid.gltf: %zu parts, %zu triangles, %zu vertices\n",
           parts.size(), tris, verts);

    // Read it straight back. An exporter that cannot be imported is a file
    // format of one, and this is the only place that would notice.
    GltfModel back;
    if (!loadGltf("assets/material_grid.gltf", back, err)) {
        printf("FAILED to read back: %s\n", err.c_str());
        return 1;
    }
    if (back.parts.size() != parts.size()) {
        printf("FAILED: wrote %zu parts, read %zu\n", parts.size(), back.parts.size());
        return 1;
    }

    int bad = 0;
    for (size_t i = 0; i < parts.size(); ++i) {
        const float dr = std::fabs(back.parts[i].material.roughness - parts[i].material.roughness);
        const float dm = std::fabs(back.parts[i].material.metallic  - parts[i].material.metallic);
        if (dr > 1e-4f || dm > 1e-4f) {
            printf("  part %zu %s: roughness %.4f -> %.4f, metallic %.4f -> %.4f\n",
                   i, parts[i].name.c_str(),
                   parts[i].material.roughness, back.parts[i].material.roughness,
                   parts[i].material.metallic,  back.parts[i].material.metallic);
            ++bad;
        }
        if (back.parts[i].verts.size() != parts[i].verts.size() ||
            back.parts[i].idx.size() != parts[i].idx.size() / 3 * 3) {
            printf("  part %zu %s: %zu verts / %zu indices -> %zu / %zu\n",
                   i, parts[i].name.c_str(), parts[i].verts.size(), parts[i].idx.size(),
                   back.parts[i].verts.size(), back.parts[i].idx.size());
            ++bad;
        }
    }

    // The geometry has been through two handedness flips by now, so a vertex
    // that comes back where it started is evidence that both of them happened.
    // Normals get their own check. A handedness bug corrupts them while leaving
    // the positions looking perfectly reasonable, which is the whole reason a
    // model can arrive inside out and still be the right shape.
    float worst = 0.0f, worstN = 0.0f;
    for (size_t i = 0; i < parts.size(); ++i) {
        const size_t n = back.parts[i].verts.size() < parts[i].verts.size()
                       ? back.parts[i].verts.size() : parts[i].verts.size();
        for (size_t v = 0; v < n; ++v) {
            const Vec3 d = back.parts[i].verts[v].pos - parts[i].verts[v].pos;
            worst = std::max(worst,
                     std::max(std::fabs(d.x), std::max(std::fabs(d.y), std::fabs(d.z))));
            const Vec3 dn = back.parts[i].verts[v].nrm - parts[i].verts[v].nrm;
            worstN = std::max(worstN,
                      std::max(std::fabs(dn.x), std::max(std::fabs(dn.y), std::fabs(dn.z))));
        }
    }

    // And so does the winding, because nothing above would notice it. A triangle
    // is wound correctly here when its cross product agrees with the normals of
    // its own vertices, which holds for every shape in this file.
    int flipped = 0, checked = 0;
    float worstAgree = 1.0f;
    for (const GltfPart& p : back.parts) {
        for (size_t t = 0; t + 2 < p.idx.size(); t += 3) {
            const Vec3& a = p.verts[p.idx[t]].pos;
            const Vec3& b = p.verts[p.idx[t + 1]].pos;
            const Vec3& c = p.verts[p.idx[t + 2]].pos;
            const Vec3 face = cross(b - a, c - a);
            const Vec3 want = p.verts[p.idx[t]].nrm + p.verts[p.idx[t + 1]].nrm
                            + p.verts[p.idx[t + 2]].nrm;
            if (lengthSq(face) < 1e-12f || lengthSq(want) < 1e-12f) continue;
            ++checked;
            // Compared as an angle, not a sign. The slivers next to the poles
            // have an area near zero and a face normal made almost entirely of
            // rounding, so their sign is a coin toss - while a genuinely
            // reversed triangle scores close to -1 and is in no danger of being
            // missed by a threshold this loose.
            const float agree = dot(normalizeSafe(face, Vec3(0, 1, 0)),
                                    normalizeSafe(want, Vec3(0, 1, 0)));
            if (agree < worstAgree) worstAgree = agree;
            if (agree < -0.1f) {
                if (flipped < 8)
                    printf("  reversed: part %s triangle %zu, agreement %.3f\n",
                           p.name.c_str(), t / 3, agree);
                ++flipped;
            }
        }
    }

    printf("round trip: %d mismatches, position error %.7f m, normal error %.7f\n",
           bad, worst, worstN);
    printf("winding: %d of %d triangles face against their own normals (worst agreement %.3f)\n",
           flipped, checked, worstAgree);
    if (worst > 1e-5f)  { printf("FAILED: geometry moved\n"); return 1; }
    if (worstN > 1e-5f) { printf("FAILED: normals changed\n"); return 1; }
    if (flipped != 0)   { printf("FAILED: wound inside out\n"); return 1; }
    return bad == 0 ? 0 : 1;
}
