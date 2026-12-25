// arm_bend.inl - bends that hold: five helper bones an arm, so that a shoulder raised to 170 degrees, a closed
// elbow, a turned forearm and a bent wrist keep their thickness. Included inside `namespace anat`, by whoever
// needs it, after anatomy.h. Owner: anat-arm; what the skin and the game do with it: docs/anatomy/arm.md, "Bends".
//
// Two bones that share a point put it on the straight line between their two places: at 125 degrees less than
// half of the section is left. A bone that turns half the way halves every step: .47 becomes .85; the shoulder, which turns
// furthest, takes two.
// The helpers follow from the pose alone and are the same for every person: nothing is stored.
namespace armbend {
enum Helper { kShoulder, kDeltoid, kElbow, kTurn, kWrist, kHelpers };          // of one side
// The turn of `q` about the axis `a`, the rest of it is a swing.
inline Quat turnAbout(const Quat& q, const Vec3& a) { const float d = q.x*a.x + q.y*a.y + q.z*a.z; Quat t; t.x = a.x*d; t.y = a.y*d; t.z = a.z*d; t.w = q.w; const float l = std::sqrt(t.x*t.x + t.y*t.y + t.z*t.z + t.w*t.w); if (l < 1e-6f) return Quat(); t.x /= l; t.y /= l; t.z /= l; t.w /= l; return t; }
// Part `t` of the way of the arm against the chest, always round the OUTSIDE: past 180 degrees (arm and collarbone together)
// the short way would lead through the ribs. The sign is taken against an arm half raised to the side, which no pose is 180 from.
inline Quat raised(const Quat& rel, int side, float t) {
    const Quat mid = Quat::rotZ(side ? 1.2f : -1.2f);
    Quat r = rel; if (r.x*mid.x + r.y*mid.y + r.z*mid.z + r.w*mid.w < 0) { r.x = -r.x; r.y = -r.y; r.z = -r.z; r.w = -r.w; }
    const float s = std::sqrt(r.x*r.x + r.y*r.y + r.z*r.z); if (s < 1e-5f) return Quat();
    const float half = std::atan2(s, r.w)*t, k = std::sin(half)/s; Quat o; o.x = r.x*k; o.y = r.y*k; o.z = r.z*k; o.w = std::cos(half); return o;
}
// World places of the helpers: rotation, and the joint they turn about.
struct Place { Quat rot; Vec3 joint; };
inline void places(const HumanRig& g, const Pose& p, int side, Place out[kHelpers]) {
    const Quat c = p.worldRot[g.chest], u = p.worldRot[g.upperarm[side]], l = p.worldRot[g.lowerarm[side]], h = p.worldRot[g.hand[side]];
    const Quat arm = conjugate(c)*u, rel = conjugate(l)*h, turn = turnAbout(rel, Vec3(0,1,0)), swing = rel*conjugate(turn);      // limbs point along -Y in the bind pose
    out[kShoulder] = { c*raised(arm, side, 1/3.f), p.worldPos[g.upperarm[side]] };      // from the CHEST, not the collarbone: the armpit hangs on the ribs
    out[kDeltoid]  = { c*raised(arm, side, 2/3.f), p.worldPos[g.upperarm[side]] };
    out[kElbow]    = { slerp(u, l, .5f), p.worldPos[g.lowerarm[side]] };
    out[kTurn]     = { l*slerp(Quat(), turn, .55f), p.worldPos[g.hand[side]] };
    out[kWrist]    = { l*slerp(Quat(), swing, .5f)*turn, p.worldPos[g.hand[side]] };
}
inline float ease(float a, float b, float x) { const float t = saturate((x - a)/(b - a)); return t*t*(3 - 2*t); }
// The shares of a point below the shoulder: t metres below the joint of the shoulder on the drawn person, back:
// metres behind the bone. The point of the elbow goes with the forearm, the crease lies in front.
struct Shares { float upper, elbow, lower, turn, wrist, hand; };
inline Shares shares(float t, float back) {
    const float e = ease(.226f,.328f, t + .45f*back), h = ease(.472f,.578f, t), r = ease(.315f,.500f, t); Shares s;
    s.upper = (1-e)*(1-e); s.elbow = 2*e*(1-e); const float low = e*e; s.hand = low*h*h; s.wrist = low*2*h*(1-h); const float fore = low*(1-h)*(1-h); s.turn = fore*r; s.lower = fore*(1-r); return s;
}
// The share of the arm in a point of the shoulder, `u` as the skin has it: out on the shoulder the skin goes with the
// arm at once, only the armpit lags behind. `in`: metres from the joint towards the midline.
inline float shoulder(float u, float in) { return lerpf(lerpf(u, ease(0, .85f, u), .40f), u, ease(-.005f, .045f, in)); }
} // namespace armbend
