// =============================================================================
//  CarBody.h - the car, as the separate pieces a car is actually made of.
//
//  This was one lofted hull inside CarPlay.cpp. It had to come apart the day
//  the bodywork could: a bumper that falls off has to be its own mesh with its
//  own pivot, and a window that bursts has to be a pane rather than a band of
//  triangles in the middle of the roof.
//
//  Everything here is built in the car's OWN space - the same space the damage
//  model dents - so a deformed panel is the pristine panel with every vertex
//  pushed through `DentField::displace`, and nothing has to be transformed
//  twice or kept in sync.
//
//  Two shapes do all the work:
//
//    * the loft - cross sections swept along the length, which is the shell.
//    * a PATCH of that same loft - a window of it in (z, angle), lifted a
//      centimetre clear and given a thickness. A bonnet, a door skin and a
//      windscreen are all the same patch of the same surface, which is why
//      they sit ON the car instead of near it, at every CarKind, for free.
// =============================================================================
#pragma once
#include <vector>
#include <cstdint>
#include "../render/Renderer.h"
#include "../render/MeshBuilder.h"
#include "../vehicle/Chassis.h"
#include "../damage/VehicleDamage.h"

namespace pm {

Vec3 carPaint(CarKind k);

// ---------------------------------------------------------------------------
// A mesh that is re-lofted whenever the car has been dented. The pristine
// vertices are kept on the CPU and the GPU copy is a dynamic buffer: a car that
// has not been hit costs nothing at all, and one that has costs one pass over a
// few hundred vertices at the moment of the crash, not per frame.
class DeformMesh {
public:
    bool create(Renderer& gfx, const SimpleMeshData& d, const Vec3& pivot);
    void release();

    // Rebuilds from `field` if it has moved since the last time. Normals are
    // recomputed from the deformed triangles - a dent with the old normals
    // still on it reads as a decal, not as damage.
    void refresh(Renderer& gfx, const DentField& field);

    // A part that has come off stops taking the body's dents with it.
    void freeze() { m_frozen = true; }
    void thaw()   { m_frozen = false; }

    const GpuMesh& gpu() const { return m_mesh; }
    const Vec3& pivot() const { return m_pivot; }
    bool valid() const { return m_mesh.indexCount > 0; }

private:
    SimpleMeshData m_base;                 // the shape it left the factory with
    std::vector<SimpleVertex> m_work;
    GpuMesh  m_mesh;
    Vec3     m_pivot;
    uint32_t m_version = 0xFFFFFFFFu;
    bool     m_frozen = false;
};

namespace CarBody {

// Local coordinates follow the chassis. A traffic instance uses the same
// panels but merges stationary pieces and skips the close-up instruments.
struct CityModel {
    SimpleMeshData shell, metal, cabin, glow, needle;
    SimpleMeshData panel[PanelCount], glass[GlassCount], lamp[LampCount];
    // The panes themselves, drawn see-through after everything opaque. `glass`
    // above is what holds them: seals, edges and wipers.
    SimpleMeshData clear[GlassCount];
    Vec3 dial[2];
};
void buildCityModel(CarKind kind, const ChassisSpec& spec, const Vec3& paint,
                    bool detailed, CityModel& out);
// A front door of that model, body space, shut: what a hand and a foot need of it.
struct CityDoor {
    Vec3  grip, pull, sill;         // the handle outside, the one inside, the top of the sill
    float hingeZ = 0.0f, rearZ = 0.0f;
    float floorY = 0.0f;            // the carpet
    float roofY = 1.0e6f;           // under the roof; far up on the open car
    float roofX = 0.0f;             // its edge, from the middle of the car
};
CityDoor cityDoor(CarKind kind, const ChassisSpec& spec, bool left);
void buildCityWheel(float radius, float width, bool detailed, SimpleMeshData& out);

// The shell: the hull, the fender arches and the greenhouse frame. Everything
// that is welded on and stays.
void buildShell(const ChassisSpec& s, const Vec3* wheelLocal, const Vec3& paint,
                SimpleMeshData& out);

// Chrome that is not paint: bumpers' extra bars, the grille, the spear, the
// headlight bezels. Drawn with the metal material so it actually mirrors.
void buildChrome(const ChassisSpec& s, SimpleMeshData& out);

// One bolted-on panel, in body space, around the geometry the damage model
// gave it. `pivot` comes back as the point it swings or falls from.
void buildPanel(const ChassisSpec& s, int panelId, const PanelGeom& g, const Vec3& paint,
                SimpleMeshData& out, Vec3& pivot);

// One window, as a patch of the greenhouse lifted clear of it.
void buildPane(const ChassisSpec& s, int glassId, SimpleMeshData& out);

// One lamp: a lens set into a dark housing. Its own mesh rather than part of
// the shell, because a lamp is emissive until the moment somebody breaks it.
void buildLamp(const ChassisSpec& s, const LampGeom& g, SimpleMeshData& out);

void buildWheel(float radius, float width, SimpleMeshData& out);
void buildSteeringWheel(float radius, SimpleMeshData& out);

} // namespace CarBody
} // namespace pm
