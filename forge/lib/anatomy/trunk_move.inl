// trunk_move.inl - the trunk in motion: the shoulder blade that goes with a raised arm, the belly that folds when
// the body bends or sits, ribs and belly that breathe. Included inside `namespace anat`, by whoever needs it, after
// anatomy.h. Owner: anat-trunk; what the skin and the game do with it: docs/anatomy/trunk.md, "Movement".
//
// Everything follows from the place in the bind pose, the pose and three numbers of the person. Nothing is stored
// in the mesh, so the same lines can stand in a vertex shader (as the zones of shaders/living.hlsli do).
namespace trunkmove {
inline float ease(float a, float b, float x) { const float t = saturate((x - a)/(b - a)); return t*t*(3 - 2*t); }
inline float hump(float d) { const float q = 1 - d*d; return q > 0 ? q*q : 0; }                     // 1 in the middle, 0 from 1 on, smooth

// ------------------------------------------------------- the shoulder blade ---
// How far the arm is raised against the chest, radians: 0 hanging, pi straight up.
inline float raised(const HumanRig& g, const Pose& p, int side) {
    const Vec3 d = rotate(conjugate(p.worldRot[g.chest])*p.worldRot[g.upperarm[side]], Vec3(0,-1,0)); return std::acos(clampf(-d.y, -1.f, 1.f));
}
// What the girdle gives to a raised arm. The first 30 degrees are the arm's alone, after that the blade turns one
// degree for two of the arm. From memory (Inman's rule and later bone-pin studies), not looked up.
constexpr float kFree = .52f;
inline float bladeUp(float a) { const float t = std::max(0.f, a - kFree); return .36f*t*t/(t + .12f); }      // to 52 degrees at 180
inline float bladeTilt(float a) { return .33f*ease(.9f, 2.9f, a); }                                          // its lower end goes to the ribs
inline float collarUp(float a) { return .42f*ease(.45f, 2.9f, a); }                                          // turn of the rig's clavicle that carries the joint of the shoulder up: for whoever poses a raised arm
struct Blade { Quat rot; Vec3 joint, bind; };                                                               // a point p of the bind pose goes to joint + rotate(rot, p - bind)
inline Blade blade(const HumanRig& g, const Pose& p, int side) {
    const float s = side ? 1.f : -1.f, a = raised(g, p, side); Blade b; b.bind = Vec3(s*.165f, 1.470f, -.020f);
    const Vec3 c = g.skel.bindWorldPos[g.clav[side]]; b.joint = p.worldPos[g.clav[side]] + rotate(p.worldRot[g.clav[side]], b.bind - c);
    b.joint = b.joint + rotate(p.worldRot[g.chest], Vec3(-s*.060f*bladeUp(a), 0, 0));                         // it turns about its own middle more than about the shoulder: the upper corner slides to the spine
    b.rot = p.worldRot[g.chest]*Quat::rotZ(s*bladeUp(a))*Quat::rotX(-bladeTilt(a)); return b;
}
// How much of the skin at a point of the bind pose goes with the blade; the rest keeps its shares. The skin slides
// on the bone, so it is never all.
inline float bladeShare(const Vec3& p) { const float x = std::fabs(p.x); return .52f*ease(-.015f,-.060f,p.z)*ease(.030f,.085f,x)*ease(1.200f,1.350f,p.y)*ease(1.500f,1.440f,p.y)*ease(.190f,.150f,x); }

// -------------------------------------------------------------- the person ---
struct Of { float fat = .3f, navel = 1.075f, ribs = 1.215f; bool female = false; float age = 30; };
constexpr float kRibLow = 1.140f;                                                                            // height of the mark on the ordinary person
inline Of of(const Body& b) { Of o; o.fat = b.who.shape.fat; o.female = b.who.female; o.age = b.who.age; o.ribs += .6f*(b.at("rib_low").y - kRibLow); return o; }

// --------------------------------------------------------------- the breath ---
// a: 0 breathed out and at rest, 1 the deepest breath; the little below 0 that Alive gives is fine. For the game: a = Alive::breath()*lerp(.14, 1, Alive::breathEffort()).
// Ribs in front swing forward and up like the handle of a pump, those at the side outwards like the handle of a
// bucket, the belly is pushed forward by the midriff. The old breathe less with the ribs and more with the belly.
// Chest at the nipple +5.7 cm in a man, +4.8 in a woman (measured by others: 5.0 to 6.6 and 4.2 to 4.9).
inline Vec3 breath(const Of& o, const Vec3& p, float a) {
    const float up = (o.female ? .78f : 1.f)*lerpf(1.f, .72f, ease(45, 80, o.age)), bel = (o.female ? .80f : 1.f)*lerpf(1.f, 1.25f, ease(45, 80, o.age)), x = std::fabs(p.x), s = p.x < 0 ? -1.f : 1.f;
    const float front = ease(-.045f, .075f, p.z), flank = ease(.045f, .135f, x), y = p.y;
    const float pump = ease(1.150f, 1.300f, y)*ease(1.500f, 1.400f, y), bucket = ease(1.080f, 1.200f, y)*ease(1.420f, 1.290f, y), belly = ease(.940f, 1.040f, y)*ease(1.225f, 1.120f, y);
    Vec3 d(0,0,0);
    d.z += a*(.0130f*up*pump*front + .0140f*bel*belly*front*ease(.150f, .060f, x));
    d.y += a*.0085f*up*ease(1.150f, 1.330f, y)*ease(1.530f, 1.440f, y)*lerpf(.45f, 1.f, front);
    d.x += a*s*(.0085f*up*bucket + .0030f*bel*belly)*flank;
    return d;
}

// ----------------------------------------------------- the bent and seated body ---
// k: 0 upright, 1 sitting bent forward. For the game: foldOf(). The front of the trunk gets shorter by a third; what
// was skin and fat there has to go somewhere: out between the creases. A lean body has thin creases at the navel
// and under the ribs, a stout one a deep one above the lap with a roll on each side.
inline float foldOf(const HumanRig& g, const Pose& p) {
    const Quat l = conjugate(p.worldRot[g.pelvis]); const Vec3 up = rotate(l*p.worldRot[g.chest], Vec3(0,1,0)); const float bend = std::atan2(up.z, up.y);
    float hip = 0; for (int i = 0; i < 2; ++i) { const Vec3 d = rotate(l*p.worldRot[g.thigh[i]], Vec3(0,-1,0)); const float z = std::max(0.f, d.z); hip += .5f*saturate(z + std::max(0.f, d.y)*ease(0, 1.f, z)); }      // forwards only, a right angle and all above it alike; a leg that goes past level sideways or back gives no jump
    return saturate(ease(.05f, .75f, bend) + .45f*ease(.60f, 1.f, hip));
}
inline Vec3 fold(const Of& o, const Vec3& p, float k) {
    const float F = saturate(o.fat), x = std::fabs(p.x), y = p.y - lerpf(.55f, .90f, F)*x*x;             // a crease rises a little towards the flank
    const float low = o.navel - lerpf(-.012f, .022f, F), high = o.ribs - .040f, front = ease(-.050f, .060f, p.z);
    const float end = ease(.158f, .050f, x), roll = lerpf(.0030f, .0150f, F)*ease(.170f, .080f, x), cut = lerpf(.0022f, .0085f, F)*end, w = lerpf(.016f, .026f, F);
    auto crease = [&](float at) { const float d = std::fabs(y - at)/w; return d < 3 ? std::exp(-1.6f*d) : 0.f; };           // a crease is sharp at its bottom and round beside it
    const float d = roll*(hump((y - (low - .055f))/.075f) + .8f*hump((y - .5f*(low + high))/.085f)) - cut*(crease(low) + lerpf(.55f, .30f, F)*crease(high));
    return Vec3(0, -.25f*d, d)*(k*front);
}
} // namespace trunkmove
