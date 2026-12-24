// =============================================================================
//  FolkBody.h - a body put together joint by joint, for the files that make poses.
//
//  Top down: hips, back, head, then the limbs, each reaching for a place by the
//  law of cosines. A joint is placed once and never moved again, so a pose costs
//  what its joints cost and no pass over the whole skeleton is needed.
//
//  Lengths are on the reference body. m(x) turns metres into them.
// =============================================================================
#pragma once
#include "FolkPose.h"

namespace pm {
namespace folk {

inline uint32_t mix(uint32_t a, uint32_t b = 0) {
    uint32_t h = a * 2654435761u ^ (b + 0x9E3779B9u) * 2246822519u;
    h ^= h >> 15; h *= 3266489917u; h ^= h >> 13;
    return h;
}
inline float unit(uint32_t a, uint32_t b = 0) { return (float)(mix(a, b) >> 8) / 16777216.0f; }
inline float both(uint32_t a, uint32_t b = 0) { return 2.0f * unit(a, b) - 1.0f; }

// Rests at one value, then goes to the next one in `move` seconds. -1..1.
float drift(float t, uint32_t seed, float period, float move);
// 1 for `share` of every period and 0 for the rest, eased over `ease` seconds.
float spell(float t, uint32_t seed, float period, float share, float ease);
// Never still, never far: a slow wander, -1..1.
float wander(float t, uint32_t seed, float hz);

// A turn that lays a model's y along `y`: for whatever is long and round.
inline Quat upAlong(const Vec3& y) {
    const Vec3 x = normalizeSafe(cross(y, std::fabs(y.z) < 0.9f ? Vec3(0, 0, 1) : Vec3(0, -1, 0)), Vec3(1, 0, 0));
    return quatFromBasis(x, y, cross(x, y));
}

class Body {
public:
    Body(FolkPose& out, float t, const FolkWho& who, const FolkFit& fit);

    const HumanRig& r;
    FolkPose& out;
    const FolkFit& fit;
    const FolkWho& who;
    float t;
    uint32_t seed;
    float inv;                                           // reference lengths to a metre
    float m(float metres) const { return metres * inv; }
    Vec3  m(const Vec3& metres) const { return metres * inv; }
    static float sign(int side) { return side ? 1.0f : -1.0f; }

    // ---- trunk ----
    void pelvis(const Vec3& at, const Quat& q);
    // From the hips to the collar bones, all of it: forward, to the right, to the left side.
    void spine(float pitch, float yaw = 0.0f, float roll = 0.0f, float shrug = 0.0f);
    // The way the face points, in body space; the neck takes its share.
    void head(float yaw, float pitch, float roll = 0.0f);
    void lookAt(const Vec3& p, float share = 1.0f, float yaw = 0.0f, float pitch = 0.0f);

    // ---- legs ----
    void leg(int side, const Vec3& ankle, float pitch, float yaw, const Vec3& knee);
    void legFree(int side, const Vec3& ankle, const Vec3& knee, float flex);      // the foot goes with the shin

    struct Stance { float wide = 0.10f, stagger = 0.0f, toe = 0.14f, weight = 0.0f, drop = 0.0f, back = 0.0f, tilt = 0.0f, turn = 0.0f; };
    // Both feet flat, the hips over them by `weight` (-1 left .. 1 right), as high as the legs let them.
    void stand(const Stance& s);
    // The usual one: the weight goes from leg to leg, now and then.
    Stance idle(float wide = 0.10f) const;
    // How high the hips can be for both ankles to be in reach.
    float hipsOver(const Vec3& at, const Quat& q, const Vec3& left, const Vec3& right, float stretch = 0.992f) const;

    struct Seat { float back = 0.12f, apart = 0.11f, ahead = 0.0f, slump = 0.10f, turn = 0.0f, side = 0.0f; bool legs = true; };
    void sit(const Seat& s);
    float hipZ = 0.0f;                                   // sitting: the hips stay over the origin

    // ---- arms ----
    // The palm at `palm`, facing `n`, fingers along `f` as far as the wrist allows.
    void reach(int side, const Vec3& palm, const Vec3& f, const Vec3& n, const Vec3& elbow);
    // The fist round a bar through `bar`, the thumb towards `axis`; the wrist finds its own way.
    void grip(int side, const Vec3& bar, const Vec3& axis, const Vec3& elbow);
    // The same place, or the nearest an arm gets to on the way there.
    Vec3 within(int side, const Vec3& p, float far_ = 0.56f) const;
    void hang(int side, float ahead = 0.06f, float out = 0.10f, float bend = 0.22f);
    void lap(int side, float along = 0.62f, float in = 0.0f);
    void pocket(int side);
    void hip(int side);                                  // akimbo
    Vec3 easy(int side) const { return Vec3(sign(side) * 0.55f, -1.0f, -0.55f); }     // where an elbow goes by itself

    Vec3 palm(int side) const;
    Quat handRot(int side) const { return out.pose.worldRot[(size_t)r.hand[side]]; }
    Vec3 at(int bone) const { return out.pose.worldPos[(size_t)bone]; }
    Quat rot(int bone) const { return out.pose.worldRot[(size_t)bone]; }
    Vec3 eyes() const { return at(r.head) + rotate(rot(r.head), Vec3(0, 0.08f, 0.10f)); }
    Vec3 mouth() const { return at(r.head) + rotate(rot(r.head), Vec3(0, 0.01f, 0.115f)); }
    Vec3 chest(const Vec3& l) const { return at(r.chest) + rotate(rot(r.chest), l); }

    // ---- things ----
    // In one hand and going where it goes. Model y lies along the thumb, z out of the palm;
    // `along` leans y towards the fingers, `off` is from the grip in those axes, metres.
    void inHand(FolkProp p, int side, float along = 0.0f, const Vec3& off = Vec3());
    // Standing or lying somewhere, held or not. `at` on the reference body, grips in the model's metres.
    FolkItem& item(FolkProp p, const Vec3& at, const Quat& q, int hands = 0, const Vec3& left = Vec3(), const Vec3& right = Vec3());
    // Where a place on such a thing is, on the reference body.
    Vec3 on(const Vec3& at, const Quat& q, const Vec3& metres) const { return at + rotate(q, metres * inv); }

private:
    void put(int bone, const Quat& q);
    Vec3 bend(int a, int b, const Vec3& end, const Vec3& pole, float l1, float l2, float way);
    void setHand(int side, const Vec3& forearm, const Vec3& f, const Vec3& n);
    void settle(int side, const Vec3& palm, Vec3 f, const Vec3& n, const Vec3& elbow);
};

// The three files of poses. Each does the acts it knows and says whether it did.
bool poseStand(Body& b, FolkAct a);
bool poseSit(Body& b, FolkAct a);
bool poseWork(Body& b, FolkAct a);

} // namespace folk
} // namespace pm
