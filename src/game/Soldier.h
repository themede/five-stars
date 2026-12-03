// =============================================================================
//  Soldier.h - the player's look: a modelled, unwrapped and painted body, and
//  the rifle that goes with it.
//
//  The mesh is authored on the engine's own rig (26 deform bones, bind pose,
//  1.79 m), so it takes exactly the palette the lofted body takes: the gait, the
//  seat of a car, a fall and a swim all drive it without knowing it is there.
//  It is made by the forge (forge/recipes/person/soldier.cpp), which writes
//  `soldier.mesh` and the two texture sets this loads from assets/character/soldier.
//
//  Three levels of detail. The prepass and the scene must draw the same one -
//  the scene tests against the depth the prepass wrote - and it depends only on
//  how far the camera is. Shadow maps always take the coarsest: a cascade texel
//  is wider than a buckle.
// =============================================================================
#pragma once
#include "../anim/WeaponHold.h"
#include "../render/Renderer.h"
#include <string>
#include <vector>

namespace pm {

// What a forge person is called on disk. The soldier has a rifle as its second
// part; a civilian (forge/recipes/person/civilian.cpp) is the body alone.
struct ForgeLook {
    std::string mesh = "soldier.mesh";
    int parts = 2;                       // 1: body only, 2: body and rifle
    std::string bodyMaps = "body", rifleMaps = "rifle";
};

class Soldier {
public:
    // False with `error` set when the files are missing or do not match this
    // build; the caller keeps drawing the lofted body.
    bool load(Renderer& gfx, const std::string& dir, std::string& error, const ForgeLook& look = ForgeLook());
    void release();
    bool valid() const { return m_lod[0].body.indexCount > 0; }

    // Bones have to be set already. Leaves no surface bound.
    void drawBody(Renderer& gfx, float cameraDist, bool depthOnly) const;
    void drawRifle(Renderer& gfx, const Mat4& world, float cameraDist, bool depthOnly) const;

    // The modelled rifle, in weapon space.
    static WeaponGrip rifleGrip() { return WeaponGrip(); }
    static Vec3       rifleMuzzle() { return Vec3(0.0f, 0.044f, 0.580f); }

    uint32_t triangles(int lod) const { return m_lod[lod].body.indexCount / 3; }
    static const int kLods = 3;

private:
    int pick(const Renderer& gfx, float cameraDist, bool depthOnly) const;

    struct Level { GpuMesh body; GpuMesh rifle; };
    Level          m_lod[kLods];
    SurfaceTexture m_bodyMaps;
    SurfaceTexture m_rifleMaps;
};

} // namespace pm
