// =============================================================================
//  Player mesh and maps on the shared 26-joint rig. The main game uses
//  assets/character/{man,woman} from the citizen recipe. Both use a separate
//  atlas for the animated face, with the same skinning palette as the body.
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

// Resident is the default layout. Other forge recipes can still use the
// second part for an accessory by specifying an empty headMaps.
struct ForgeLook {
    std::string mesh = "resident.mesh";
    int parts = 2;                       // 1: body only, 2: body and rifle (or head)
    std::string bodyMaps = "body", rifleMaps = "rifle";      // no bodyMaps: only the head is wanted
    std::string headMaps = "head";                // set: the second part is a head on these maps, not a rifle
    bool packed = false;                 // maps in block compression, a quarter of the memory
    bool crowd = false;                  // combine the coarsest parts for shadow and depth draws
};

class Soldier {
public:
    // False with `error` set when the files are missing or do not match this
    // build; the caller keeps drawing the lofted body.
    bool load(Renderer& gfx, const std::string& dir, std::string& error, const ForgeLook& look = ForgeLook());
    void release();
    bool valid() const { return m_lod[0].body.indexCount > 0; }
    // The hands have finger joints (anim/Hands.h), so a fist is closed with them
    // and not by folding the skin of the whole hand (fistClench).
    bool hasFingers() const { return m_fingers; }

    // Bones have to be set already. Leaves no surface bound.
    // Colour of the skin against the maps, for head and bare body alike: skinTone().
    Vec3 tone = Vec3(1, 1, 1);
    void drawBody(Renderer& gfx, float cameraDist, bool depthOnly, bool hideHead = false) const;
    // The head alone, over a body the wardrobe draws; `other` replaces its mesh (hair under a hat).
    void drawHead(Renderer& gfx, float cameraDist, bool depthOnly, const GpuMesh* const other[3]) const;
    static constexpr int kPedestrianLooks = 12;
    void drawPedestrian(Renderer& gfx, float cameraDist, bool depthOnly,
                        int outfit, int complexion) const;
    void drawRifle(Renderer& gfx, const Mat4& world, float cameraDist, bool depthOnly) const;

    // The modelled rifle, in weapon space.
    static WeaponGrip rifleGrip() { return WeaponGrip(); }
    static Vec3       rifleMuzzle() { return Vec3(0.0f, 0.044f, 0.580f); }

    const SurfaceTexture* headMaps() const { return &m_headMaps; }

    uint32_t triangles(int lod) const { return (m_lod[lod].body.indexCount + m_lod[lod].head.indexCount) / 3; }
    static const int kLods = 3;

private:
    int pick(const Renderer& gfx, float cameraDist, bool depthOnly) const;

    struct Level { GpuMesh body; GpuMesh rifle; GpuMesh head; };
    Level          m_lod[kLods];
    GpuMesh        m_crowdDepth;
    bool           m_fingers = false;
    SurfaceTexture m_bodyMaps;
    SurfaceTexture m_rifleMaps;
    SurfaceTexture m_headMaps;
};

} // namespace pm
