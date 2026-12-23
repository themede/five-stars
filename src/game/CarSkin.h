// =============================================================================
//  CarSkin.h - the car drawn by its lattice (docs/physics/PLAN.md 3.6, Ф6).
//
//  The lofted body CarBody makes - shell, chrome, bumpers, bonnet, doors,
//  windows, lamps - with every vertex carried by the lattice nodes nearest it
//  (src/phys/SkinBind). Each part is carried only by the lattice groups it
//  belongs to: a door by its door's nodes, the shell by the body's, so a door
//  left on its hinges is drawn hanging and the side under it stays put.
//
//  The lattice is built to the body it wears (CarProfile, measured here off
//  the meshes): glass, doors, bonnet and roof line where they are drawn, so the
//  nodes that carry a panel are the ones under it.
//
//  Two halves: the free functions are CPU only (the test and the forge's check
//  use them without a GPU); CarSkin keeps the parts on the GPU, skins them
//  again whenever the lattice has moved, and draws them.
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include "../render/Renderer.h"
#include "../render/MeshBuilder.h"
#include "../phys/SkinBind.h"
#include "../phys/CarLattice.h"
#include "../vehicle/Chassis.h"

namespace pm {

enum class SkinPartKind : uint8_t { Shell, Chrome, Panel, Pane, Lamp };

struct SkinPart {
    SkinPartKind kind = SkinPartKind::Shell;
    int index = 0;                    // the panel, pane or lamp (VehicleDamage's ids)
    std::string name;
    std::vector<std::string> groupKinds;   // the lattice groups that carry it, by kind
    std::vector<int> groups;          // ... and by index, once bound
    SimpleMeshData mesh;              // car space, triangles facing their normals
    std::vector<SkinBind> binds;      // one per vertex
    std::vector<Vec3> surface;        // its triangles' normals as built (SkinBind.h, surfaceNormals)
    float worstReach = 0.0f;          // metres to the nearest carrying node, worst vertex
    float meanReach = 0.0f;
    Vec3  lampDir;                    // a lamp: where its beam goes, car space
    bool  lampHead = false;
};

// Every part of a CarKind's lofted body, in car space, not yet bound.
void drawnCarParts(CarKind kind, std::vector<SkinPart>& out);

// Where those parts put the glass, doors, bonnet and roof: what the lattice
// is to be built to (CarProfile).
CarProfile measureCarProfile(CarKind kind, const std::vector<SkinPart>& parts);

// The CarDims of a CarKind whose lattice wears its lofted body.
CarDims skinnedCarDims(CarKind kind);

// Binds each part to the lattice whose nodes, as built and in car space, are
// `rig.rest`.
void bindSkinParts(const SoftBody& lattice, const CarLattice& lat, const SkinRig& rig,
                   std::vector<SkinPart>& parts);

// Both: the parts of `kind`, bound.
void buildSkinParts(CarKind kind, const SoftBody& lattice, const CarLattice& lat, const SkinRig& rig,
                    std::vector<SkinPart>& out);

// A part as the lattice holds it now: `x` the nodes in car space, `rig`
// already updated to them. Normals are taken off the bent triangles, so a
// crease shades as one.
void skinPart(const SkinPart& p, const SkinRig& rig, const std::vector<Vec3>& x, std::vector<SimpleVertex>& out);

// The parts on the GPU.
class CarSkin {
public:
    // `rest`: the lattice's nodes as built, car space.
    bool create(Renderer& gfx, CarKind kind, const SoftBody& lattice, const CarLattice& lat,
                const std::vector<Vec3>& rest);
    void release();
    bool valid() const { return !m_parts.empty(); }

    // Skins every part again from the nodes now (car space). Call while the
    // lattice moves; a sleeping lattice keeps what the last call drew.
    void update(Renderer& gfx, const std::vector<Vec3>& x);

    int partCount() const { return (int)m_parts.size(); }
    const SkinPart& part(int i) const { return m_parts[(size_t)i]; }
    const GpuMesh& gpu(int i) const { return m_gpu[(size_t)i]; }
    const SkinRig& rig() const { return m_rig; }
    float lastUpdateMs() const { return m_lastMs; }

private:
    std::vector<SkinPart> m_parts;
    std::vector<GpuMesh>  m_gpu;
    SkinRig m_rig;
    std::vector<SimpleVertex> m_work;
    float m_lastMs = 0.0f;
};

} // namespace pm
