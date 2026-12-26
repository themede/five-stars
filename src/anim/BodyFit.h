// =============================================================================
//  BodyFit.h - one body mesh, one unwrap, put on anybody.
//
//  Every body mesh is made around the reference rig, HumanRig::build(1.79).
//  Pose::skinningMatrices(meshBind, scale) can only blow that mesh up or down
//  by one number, which is right for a rig that is the reference times one
//  number and wrong for every other person: a two year old's head is 0.8 of
//  the mesh's and the thigh under it is 0.4.
//
//  So each of the 26 bones gets a small affine map of its own, "from the mesh's
//  bone to this person's bone": a stretch along three axes (BodyPlan::flesh,
//  with the length taken from the joints themselves) and, where the parent's
//  stretch does not land exactly on the joint, a shear that starts on the
//  parent's flesh and is gone by the far end of the bone. A hip hangs beside
//  the pelvis and a shoulder beside the clavicle, not on the end of them, so
//  "length along the bone" alone leaves a step there.
//
//  Two ways to use it, and they agree in the bind pose to a rounding error:
//
//      BodyFit::palette     matrices for the video card. The mesh on the card
//                           stays the shared one. This is the everyday path.
//      refitMesh            the mesh itself moved onto the person, once, on the
//                           processor; then the person's own rig skins it.
//
//  The head is not stretched, it is reshaped: a child's eyes sit lower, the
//  nose and jaw are short, the skull is nearly grown. HeadShape is a function
//  of the place on the reference head, so it moves skin, lids, teeth and hair
//  together and never touches the unwrap. The card evaluates the same function
//  (docs/skeleton/textures.md has the HLSL), with its numbers carried in three
//  spare matrices after the 26 bones.
//
//  Nothing here knows about the renderer: a vertex is anything that has
//  pos, nrm, tan[4], bone[4], weight[4].
//
//  Units: metres. Row vectors, as everywhere: v * M.
// =============================================================================
#pragma once
#include <cstddef>
#include <vector>
#include "Skeleton.h"

namespace pm {

// ---------------------------------------------------------------------------
//  Where the face of one particular mesh is, in the mesh's own bind pose.
// ---------------------------------------------------------------------------
struct HeadMarks {
    float chinY = 1.584f, mouthY = 1.648f, noseY = 1.664f;     // noseY = under the nose
    float eyeY = 1.7005f, crownY = 1.816f;
    float eyeX = 0.0300f, eyeZ = 0.0890f;
};
HeadMarks loftedMarks();                 // MeshBuilder::buildCharacter
HeadMarks portraitMarks(bool woman);     // forge's people: assets/character/{man,woman,ped_*}
HeadMarks anatomicalMarks(bool woman);   // forge/lib/anatomy: assets/character/{new_man,new_woman}
// By the material tag forge writes on a face (SkinVertex::mat[3]): 104 a man,
// 105 a woman, anything else the lofted head.
HeadMarks marksForTag(int tag);

// ---------------------------------------------------------------------------
//  The mesh's head reshaped to an age, with its chin, eyes and crown at the
//  heights the plan gives them. Off for a person who is the mesh's own rig
//  times one number.
// ---------------------------------------------------------------------------
struct HeadShape {
    bool  on = false;
    // Five heights up the face: chin, mouth, under the nose, eyes, crown.
    float y[5]     = { 0, 0, 0, 0, 0 };
    float lift[5]  = { 0, 0, 0, 0, 0 };      // how far that height moves, metres
    float slope[5] = { 0, 0, 0, 0, 0 };      // d lift / d y there
    float side[5]  = { 1, 1, 1, 1, 1 };      // width of the skull and jaw at that height
    float front[5] = { 1, 1, 1, 1, 1 };      // spacing of the features on the face
    float deep[5]  = { 1, 1, 1, 1, 1 };      // how far forward it stands; the crown's is the back's too
    float eyeX = 0.03f, eyeZ = 0.09f;
    float eyeGrow = 0.0f, eyeTall = 0.0f;    // eyes against the head they sit in; and their height alone, to stay round
    float nose = 0.0f, cheek = 0.0f, brow = 0.0f;   // metres: bridge back, cheek out, forehead out
    float ridge = 0.0f, corner = 0.0f;       // brow ridge back, metres; angle of the jaw in, a share
    // Under the line of the jaw a head-weighted point goes where the neck takes
    // it, so a thin neck runs into a big head without a step.
    float neck[3] = { 1, 1, 1 };             // the neck's stretch over the head's
    float joint = 1.62f;                     // height of the head joint

    static constexpr int kMatrices = 3;

    // Where a point of the reference head goes. Still in reference-head space:
    // the head bone's own scale comes after.
    Vec3 at(const Vec3& p) const;
    // The same with the linear part, so a normal can follow.
    Vec3 at(const Vec3& p, Vec3& dx, Vec3& dy, Vec3& dz) const;
    void pack(Mat4 out[kMatrices]) const;
};

// How grown a measurement of the head is at an age, as a share of the adult's.
// Sources: docs/skeleton/textures.md.
struct HeadGrowth {
    float height, vault, length, zygoma, jaw, eyes, noseHeight, noseWidth, noseDepth,
          upperLip, lowerFace, mouth, jawDepth, midDepth;
};
HeadGrowth headGrowth(float age, float female);

// `neck` = how BodyFit stretched the neck under it.
HeadShape headShapeFor(const BodyPlan& mesh, const BodyPlan& person, const HeadMarks& marks, const Vec3& neck);

// ---------------------------------------------------------------------------
struct FitVertex {
    Vec3 pos, nrm, tan;
};

class BodyFit {
public:
    // `mesh` is the rig the mesh was made around, `person` the one who wears it.
    void build(const HumanRig& mesh, const HumanRig& person,
               const HeadMarks& marks = HeadMarks());
    bool valid() const { return !m_local.empty(); }
    // build(), but only when the person's rig is not the one seen last time.
    // Cheap enough to say every frame, so a body can grow while it walks.
    void follow(const HumanRig& mesh, const HumanRig& person, const HeadMarks& marks = HeadMarks()) {
        if (valid() && m_seen == person.version && m_crown == marks.crownY) return;
        build(mesh, person, marks);
        m_seen = person.version;
        m_crown = marks.crownY;
    }
    // The person is the mesh's rig times one number: everything below then
    // gives exactly what Pose::skinningMatrices(mesh, scale) gives.
    bool uniform() const { return m_uniform; }

    // Matrices for Renderer::setBones: 26 of them, or 29 when the head has to
    // be reshaped (HeadShape::pack in the last three).
    void palette(const Pose& pose, std::vector<Mat4>& out) const;

    // The mesh's bone space to the person's bone space, both as in bind pose.
    const Mat4& local(int bone) const { return m_local[(size_t)bone]; }
    Vec3        stretch(int bone) const { return m_stretch[(size_t)bone]; }
    const HeadShape& head() const { return m_head; }

    // One vertex of the mesh on this person in the bind pose. The normal takes
    // the blended map exactly (inverse transpose), the tangent runs with the
    // surface. What it cannot know is how fast the weights change from vertex
    // to vertex: refitMesh does.
    FitVertex vertex(const Vec3& pos, const Vec3& nrm, const Vec3& tan,
                     const uint8_t bone[4], const uint8_t weight[4]) const;
    // The place alone, cheaper.
    Vec3 point(const Vec3& pos, const uint8_t bone[4], const uint8_t weight[4]) const;

    // How that place moves for a step along `dir`, weights held: the stretch.
    Vec3 along(const Vec3& pos, const Vec3& dir, const uint8_t bone[4], const uint8_t weight[4]) const;

    // Share of a vertex the head reshaping applies to.
    static float headWeight(const uint8_t bone[4], const uint8_t weight[4]);

private:
    std::vector<Mat4> m_meshInv;      // the mesh's bind, inverted
    std::vector<Mat4> m_local;
    std::vector<Mat4> m_bind;         // mesh bind -> person bind, whole
    std::vector<Vec3> m_stretch;
    HeadShape m_head;
    bool m_uniform = true;
    float m_scale = 1.0f, m_crown = 0.0f;
    uint64_t m_seen = 0;
};

// The normal under a linear map given by its rows: n * inverse-transpose, up
// to length. Three cross products and right for any map, which is what makes it
// usable for skin() in common.hlsli (see docs/skeleton/textures.md).
inline Vec3 normalByRows(const Vec3& r0, const Vec3& r1, const Vec3& r2, const Vec3& n) {
    return normalizeSafe(cross(r1, r2) * n.x + cross(r2, r0) * n.y + cross(r0, r1) * n.z, n);
}

// ---------------------------------------------------------------------------
//  The second path. Works on a raw view so this file needs no renderer.
// ---------------------------------------------------------------------------
struct FitMeshView {
    size_t   count = 0, stride = 0;
    uint8_t* pos = nullptr;           // Vec3
    uint8_t* nrm = nullptr;           // Vec3
    uint8_t* tan = nullptr;           // int8 x4, w = handedness
    uint8_t* bone = nullptr;          // uint8 x4
    uint8_t* weight = nullptr;        // uint8 x4, sum 255
    const uint32_t* idx = nullptr;
    size_t   idxCount = 0;
};
void refitMesh(const BodyFit& fit, const FitMeshView& mesh);

template <class V>
inline FitMeshView fitView(std::vector<V>& verts, const std::vector<uint32_t>& idx) {
    FitMeshView m;
    if (verts.empty()) return m;
    V& v = verts[0];
    m.count = verts.size(); m.stride = sizeof(V);
    m.pos = (uint8_t*)&v.pos; m.nrm = (uint8_t*)&v.nrm; m.tan = (uint8_t*)v.tan;
    m.bone = (uint8_t*)v.bone; m.weight = (uint8_t*)v.weight;
    m.idx = idx.data(); m.idxCount = idx.size();
    return m;
}
template <class V>
inline void refitMesh(const BodyFit& fit, std::vector<V>& verts, const std::vector<uint32_t>& idx) {
    if (!verts.empty()) refitMesh(fit, fitView(verts, idx));
}

} // namespace pm
