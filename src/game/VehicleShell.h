// =============================================================================
//  VehicleShell.h - what is seen of a vehicle: something in every slot.
//
//  build() puts a plain panel in each slot of the def (VehiclePanels.h: every
//  part and every wheel). put() puts a model there instead, by the slot's
//  name. Whatever is in a slot is carried by the nodes of that part's group in
//  the lattice (CarLattice::groupOfPart, SkinBind.h), so it bends, hangs from
//  its hinge and falls off with the part; what was there before makes no
//  difference to how it moves.
//
//      VehicleShell shell;
//      shell.build(def, usualPaint(def));
//      shell.bind(body, lattice, rest);            // once, as built
//      skins.dress(shell);                         // what is in the vehicle's folder (VehicleSkin.h), or by hand:
//      shell.put("door_fl", { { mesh, paint } });  // about the slot's origin and axes
//      each frame the lattice moved:
//          shell.pose(x);                          // its nodes, car space
//          shell.upload(gfx);
//      shell.draw(gfx, carToWorld, tint, shadow);
//
//  A part with too few nodes of its own goes with whatever carries it: a
//  window with its door, a lamp with its wing. Without bind(), or in a lattice
//  that has no groups for its parts, everything stands as the def has it and
//  moves only by hold().
//
//  A torn-off part is still drawn by its own nodes: hand pose() where they are
//  now, wherever that is (phys/CarParts.h, nodePos), and call torn() when
//  beams have broken, so the nodes left on the car stop asking the ones that
//  flew away which way they are turned.
//
//  Car space is the physics': the def's axes, from the centre of mass. All of
//  it but upload(), draw() and release() is CPU only.
// =============================================================================
#pragma once
#include <array>
#include <map>
#include <string>
#include <vector>
#include "../phys/CarLattice.h"
#include "../phys/SkinBind.h"
#include "../render/MeshBuilder.h"
#include "../render/Renderer.h"
#include "../vehicle/VehicleDef.h"
#include "VehiclePanels.h"

namespace pm {

// What everything of one look is made of: paint, rubber, glass.
struct ShellCoat {
    Material material;
    const SurfaceTexture* surface = nullptr;      // the caller's, for as long as it is drawn
    float uv = 1.0f;                      // the UVs times this: the panels' are metres
};

// One mesh of a model, in the axes of the slot it is for and about its origin.
struct ShellModel {
    SimpleMeshData mesh;
    Material material;
    const SurfaceTexture* surface = nullptr;      // as above
    // Not Count: made of what the vehicle has for that look, once it has any.
    // Its UVs are metres then, like the panels'.
    ShellLook look = ShellLook::Count;
    bool painted = false;                 // in the vehicle's own colour, its vertices' white being all of it
};

struct ShellPiece {
    int  slot = -1;
    bool model = false;                   // put there, not the plain panel
    bool crack = false;                   // the cracks in what is there
    ShellLook look = ShellLook::Count;
    std::vector<SimpleVertex> shut;       // a rolling door's, once it has been opened: `mesh` when shut
    SimpleMeshData mesh;                  // as built: car space, a wheel's in its slot's axes
    Material material;
    const SurfaceTexture* surface = nullptr;
    float uv = 1.0f;                      // what its UVs have been multiplied by
    size_t built = 0;                     // of its vertices, what it came with: finer ones follow (fold)
    std::vector<uint32_t> whole;          // its triangles before that
    std::vector<SkinBind> binds;          // empty: goes as one piece
    std::vector<Vec3> flat;               // surfaceNormals as built
    std::vector<Vec3> crease;             // skinCrease of each vertex, of what is sheet metal
    std::vector<uint8_t> under;           // of the front end: 1 it was below the bonnet, 2 behind the grille
    std::vector<SimpleVertex> now;        // as the lattice has it, once posed
    // Scratches in another piece: each vertex a place in one of its triangles.
    int  over = -1;
    std::vector<uint32_t> on;             // three of its vertices for each
    std::vector<Vec3> share;              // and how much of each
};

class VehicleShell {
public:
    void build(const VehicleDef& d, const Vec3& paint);
    // `rest`: the lattice's nodes as built, car space.
    void bind(const SoftBody& b, const CarLattice& lat, const std::vector<Vec3>& rest);

    // False if there is no such slot. An empty model brings the panel back.
    bool put(const std::string& slot, const std::vector<ShellModel>& model);
    // What a look is made of from now on, on every panel and model that has
    // it: in one slot, or (-1) wherever the slot has no coat of its own.
    void coat(ShellLook look, const ShellCoat& c, int slot = -1);

    // Beams have torn since the last pose (`home`: SkinBind.h, dropTorn).
    void torn(const SoftBody& b, const std::vector<int>* home = nullptr);
    // They are whole again: every node turned as it was built.
    void mended(const SoftBody& b);
    // `live`: one of a run of them, a frame apart. What a frame cannot see it
    // may leave to the next: half of what has hardly moved, and all but the
    // worst of the panels that want more vertices.
    void pose(const std::vector<Vec3>& x, bool live = false);
    // Where a wheel is, car space, turned and rolled (WheelState::rot turns
    // both sides alike; the slot's half turn on the left is added here). Until
    // this is called the wheel follows its hub's nodes.
    void wheel(int station, const Quat& q, const Vec3& centre);
    // On top of all that, by hand: turned about its slot's origin and moved by
    // `shift`, with everything it carries. Opens a door that has no lattice.
    void hold(int slot, const Quat& q, const Vec3& shift);
    // A rolling door this far up its track, m (0: shut), slat after slat round
    // the bend. False if the slot is no such door.
    bool roll(int slot, float open);
    void show(int slot, bool on) { m_place[(size_t)slot].hidden = !on; m_place[(size_t)slot].drift = 1.0f; }
    // Cracks over the glass in a slot, running out from the point of it nearest
    // `from` (car space, as built); null takes them away again.
    void crack(int slot, const Vec3* from);
    // Something has slid along the skin near `at`, the car having gone `along`
    // past it (car space, as the car is now): streaks that far along it, `width`
    // across, down to the primer or, the harder it pressed (0..1), bare metal.
    // They are in the metal: they bend with the panel, fall off with it, and
    // are there on a model as on the plain one. Only on a slot carried by
    // `node`, if one is given. False if nothing is there to scratch.
    bool scratch(const Vec3& at, const Vec3& along, float width, float press, int node = -1);
    // The crash is over: metal sprang back, and what is fine enough for how it
    // was at its worst is made for how it is. A car loaded so looks the same.
    void rest();
    // Draws those made since, of as many slots as it is worth in one frame.
    void layScratches(int most = 1 << 30);
    void polish();                        // all of them gone
    // How brightly a slot's lenses glow of themselves, and how much of their
    // colour is left (1: all).
    void light(int slot, float glow, float left = 1.0f);

    // ---- asking ----
    const VehicleDef& def() const { return m_def; }
    const std::vector<VehicleSlot>& slots() const { return m_slots; }   // parts in the def's order, then the wheels
    int  slot(const std::string& name) const;                           // -1 if none
    int  pieceCount() const { return (int)m_pieces.size(); }
    const ShellPiece& piece(int i) const { return m_pieces[(size_t)i]; }
    float glow(int slot) const { return m_place[(size_t)slot].glow; }
    bool visible(int i) const { return !m_place[(size_t)m_pieces[(size_t)i].slot].hidden; }
    const std::vector<SimpleVertex>& verts(int i) const;                // now, or as built
    const GpuMesh& gpu(int i) const { return m_gpu[(size_t)i]; }         // as last uploaded
    Mat4 matrix(int i) const;                                           // of those vertices, to car space
    // The part whose nodes carry this slot, itself if it has some; -1: nothing does.
    int  carrier(int slot) const { return m_place[(size_t)slot].carrier; }
    bool bound() const { return m_bound; }
    float lastPoseMs() const { return m_poseMs; }

    // ---- GPU ----
    void upload(Renderer& gfx);           // what has changed since the last time
    void draw(Renderer& gfx, const Mat4& carToWorld, const Vec3& tint, bool shadow) const;
    void release();
    // Panes to be seen through: queued for Renderer::flushGlass(), which the
    // caller's frame has to have. Without it they are dark, for whoever has none.
    bool clearGlass = false;

private:
    struct Place {                        // of a slot
        bool hidden = false, placed = false;
        float glow = 0.0f, left = 1.0f;   // of its lenses
        int  parent = -1, carrier = -1;
        Vec3 origin;                      // car space
        Quat q = Quat::identity();        // by hand
        Vec3 shift;
        std::vector<int> nodes;
        float bent = 0.0f;                // how bent its nodes were, together, when last made finer (fold)
        bool  scratched = false;          // more than is drawn
        bool  waits = false;              // its turn is the next pose
        float drift = 1.0f;               // how far they may have gone since it was last skinned, m
        float step = 1.0f;                // and in the last pose alone
        Quat wq = Quat::identity();       // a wheel: where it is
        Vec3 wp;
        int  hub[2] = { -1, -1 };
    };
    void addPlain(int slot);
    void bindPiece(ShellPiece& p);
    void wear(ShellPiece& p) const;
    Mat4 byHand(int slot) const;
    bool sheet(const ShellPiece& p) const;
    void fold(int most);                          // finer where it is being crumpled
    float bentOf(int slot) const;
    void findUnder(ShellPiece& p) const;
    void keepUnder();                     // nothing inside comes out through the bonnet or the nose
    void layScratch(ShellPiece& p) const;
    void makeScratches(int slot);
    void liftScratches();

    VehicleDef m_def;
    Vec3 m_paint;
    std::vector<VehicleSlot> m_slots;
    std::vector<Place> m_place;
    std::vector<ShellPiece> m_pieces;
    struct Coat { int slot = -1; ShellLook look = ShellLook::Count; ShellCoat c; };
    std::vector<Coat> m_coats;
    SkinRig m_rig;
    bool m_bound = false;
    float m_poseMs = 0.0f;
    unsigned m_turn = 0;
    float m_worst = 0.0f;                 // SkinRig::bent, the most when last looked at
    std::vector<Vec3> m_was;              // nodes and their turns at the last pose
    std::vector<Quat> m_wasQ;
    std::vector<uint8_t> m_away;          // by slot: in a body of its own
    // Scratches by the slot: cells of a grid over the car as built, along each
    // of its six sides. `level`: how far out the skin was there.
    struct Scratch { float press = 0.0f, level = 0.0f; };
    std::vector<std::map<std::array<int, 4>, Scratch>> m_scratch;    // side, which way they run, across, along
    std::vector<GpuMesh> m_gpu;           // by piece
    std::vector<uint8_t> m_stale;         // the GPU has something else
};

Material shellMaterial(ShellLook look);

} // namespace pm
