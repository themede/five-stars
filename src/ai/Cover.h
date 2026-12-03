// =============================================================================
//  Cover.h - is this body hidden from that one, and where should it go.
//
//  Hearing already knows whether a wall sits between a bang and an ear.
//  Nothing asked the same question of a pair of eyes. The crowd, the animals
//  and anyone under fire still treated a shed as furniture: they stood in
//  front of it the same way they stood behind it. This is the missing query.
//
//  Two answers, both numbers:
//
//    * PROBE. From here, with this stance, against these threats, how much of
//      a body is behind a box. A 0.9 m wall is not "low cover" as a label -
//      a standing chest looks over it, a crouched chest a metre behind it
//      does not, and a crouched chest eight metres behind it does again,
//      because the ray clears the top. Geometry, not a flag.
//
//    * SLOTS. The faces and corners of those same boxes, offset by a shoulder
//      so a body can stand there. Scored against the current threats, so the
//      face toward the gun is thrown away and the face behind the crate is
//      kept. Two seekers will not pick the same corner.
//
//  The boxes are the same centre + half the rest of the engine already uses
//  for props, crowd obstacles and hearing walls. Nothing here draws, and
//  nothing here owns the world.
//
//  Units: metres. Same left-handed coords as the rest.
// =============================================================================
#pragma once
#include "../core/Math.h"

namespace pm {

struct CoverBox {
    Vec3 center, half;
};

struct CoverThreat {
    Vec3  pos;                 // feet
    float eye    = 1.55f;      // metres above pos.y
    float radius = 0.0f;       // > 0 also tests left/right, so a wide window flanks
};

enum class CoverGrade : int {
    Exposed = 0,               // the chest is in the open
    Partial,                   // chest hidden, head still up (lean / low wall)
    Full                       // head and chest both stop on a box
};

struct CoverProbe {
    CoverGrade grade = CoverGrade::Exposed;
    float quality    = 0.0f;   // 0 = seen by someone, 1 = hidden from everyone
    float height     = 0.0f;   // top of the box that did the hiding, or 0
    int   box        = -1;     // which one, or -1
    bool  inside     = false;  // the sample sat in a solid - not a place to stand
};

struct CoverSlot {
    Vec3  pos;                 // feet
    Vec3  normal;              // out of the box, into the open
    int   box      = -1;
    float quality  = 0.0f;     // last score against the current threats
    float peek     = 0.0f;     // 1 = a corner, 0 = mid-face
    bool  low      = false;    // the box is too short to hide a standing body
    int   reserved = -1;       // occupant id, -1 = free
};

// 1 = the segment is open, 0 = a box ate it. Same-room (both ends inside the
// same box) is open, otherwise we would mute every indoor look. A kerb is
// skipped: it is not cover.
float coverOpen(const Vec3& a, const Vec3& b,
                const CoverBox* boxes, int count,
                int* hitBox = nullptr, float* hitTop = nullptr);

// Stance 0 = prone, 0.5 = crouched, 1 = standing. Heights are interpolated
// from those three poses; the rays go to the chest and the head.
CoverProbe coverProbe(const Vec3& pos, float stance,
                      const CoverThreat* threats, int nThreat,
                      const CoverBox* boxes, int nBox);

// ---------------------------------------------------------------------------
class CoverField {
public:
    void setBoxes(const CoverBox* boxes, int count);
    void clearThreats();
    void addThreat(const CoverThreat& t);
    void setThreat(const Vec3& pos, float eye = 1.55f);

    CoverProbe probe(const Vec3& pos, float stance = 1.0f) const;

    // Faces and corners of every box that can hide a body. Quality is filled
    // in against the current threats (0 if nobody is looking). Old reservations
    // are dropped - call pick() again after a rebuild.
    int  buildSlots(float clearance = 0.48f);
    void scoreSlots(float stance = 1.0f);

    const CoverSlot* slots() const { return m_slots; }
    int slotCount() const { return m_nSlot; }
    CoverSlot& slotAt(int i) { return m_slots[i]; }
    const CoverSlot& slotAt(int i) const { return m_slots[i]; }

    // Best free slot within maxDist, reserved to occupant. -1 if nothing
    // hides this stance from the current threats. A second call with the
    // same occupant returns the same slot if it is still good.
    int  pick(const Vec3& from, int occupant, float maxDist = 18.0f,
              float stance = 1.0f);
    void release(int occupant);

    int  boxCount() const { return m_nBox; }
    int  threatCount() const { return m_nThreat; }

    static constexpr int kMaxBoxes   = 96;
    static constexpr int kMaxThreats = 8;
    static constexpr int kMaxSlots   = 512;

private:
    bool slotBlocked(const Vec3& p, float radius) const;
    float slotScore(const CoverSlot& s, const Vec3& from, float stance) const;

    CoverBox    m_boxes[kMaxBoxes];
    int         m_nBox = 0;
    CoverThreat m_threats[kMaxThreats];
    int         m_nThreat = 0;
    CoverSlot   m_slots[kMaxSlots];
    int         m_nSlot = 0;
};

} // namespace pm
