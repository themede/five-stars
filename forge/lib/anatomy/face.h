// face.h - what the skull alone does not make: eyeballs, lids, nose cartilage,
// lips, ears, teeth, tongue, fat pads, and the openings in the skin.
// Owner: the session "anat-face" (docs/anatomy/PLAN.md). What is where, the named
// edge curves and the sources of the numbers: docs/anatomy/face.md.
//
// Form   everything about one face, built once from the landmarks and a Look.
// soft   adds its parts to the Body.
// dress  joins the thin skinned forms (nose, lips, lids, ears) to a head and cuts the openings.
// moveOf what a vertex needs to blink, speak and smile (face_move.inl).
// Mover  the face in motion: jaw, lids, gaze, expressions (face_pose.inl).
// carve  only the openings, for a skin that has united the parts by itself.
#pragma once
#include <deque>
#include <mutex>
#include "anatomy.h"
#include "../../../src/anim/FaceMotion.h"
namespace anat { namespace face {
const float mm = .001f;
inline float step01(float a, float b, float x) { const float t = saturate((x-a)/(b-a)); return t*t*(3-2*t); }
typedef std::vector<Vec3> Line;

// One person's face in factors and millimetres, worked out from Who: Variation in standard deviations,
// age and fat. Where each spread comes from: docs/anatomy/face.md, section Spread.
struct Look {
    float noseLength, noseWidth, bridge, tipUp, tipOut, noseHump;        // factors; then mm: root forward, tip up, tip forward, bridge over the straight line
    float lipFull, mouthWidth, cornerDrop;                               // factors; mm the corners of the mouth hang
    float eyeWidth, eyeHeight, eyeTilt, crease, foldFull, bag;           // factors, degrees; how much lid shows, how full the fold is, bag under the eye in mm
    float earSize, earOut, flesh;                                        // flesh: thickness of the fat pads
    float fold, malar;                                                   // depth of the fold from nose to mouth, fullness over the cheekbone, mm
    float hood, trough, crisp;                                           // years: outer lid sagging over the crease 0 .. 1, mm of the groove under the bag, sharpness of the lip border 1 .. 0
    float fold2 = 0;                                                     // skin of the upper lid drawn over the inner corner, 0 .. 1
    float eyeOpen = 1;                                                   // 1 awake, 0 shut: a pose, not a person
    static Look of(const Who& w) {
        const Variation& v = w.v; const bool f = w.female; const float old = clampf(w.age - 30, -12, 60), aged = std::max(0.f, old), fat = clampf(w.shape.fat, 0, kMaxFat), over = std::max(0.f, fat - .3f); Look l;
        // Bone under the nose already moves with noseLength and noseWidth (skull_frame.inl), here only what the soft part adds.
        l.noseLength = vary(1, .022f, v.noseLength); l.noseWidth = vary(1, .025f, v.noseWidth) + .035f*over + .0008f*aged;
        l.bridge = vary(0, 1.3f, v.noseBridge); l.tipUp = vary(0, 1.5f, v.noseTip) - .045f*aged; l.tipOut = vary(0, .9f, v.noseLength) + vary(0, 1.0f, v.noseBridge) - vary(0, .3f, v.noseTip);
        l.noseHump = std::max(-1.8f, (f ? -.3f : .4f) + .7f*v.noseBridge - .5f*v.noseTip);
        l.lipFull = clampf(vary(1, f ? .20f : .24f, v.lips) - .011f*aged, .32f, 1.65f); l.mouthWidth = vary(1, .075f, v.mouthWidth); l.cornerDrop = .050f*aged;
        l.eyeWidth = vary(1, .040f, v.eyeSize); l.eyeHeight = clampf(vary(1, .075f, v.eyeSize) - .0052f*aged - .10f*over, .52f, 1.25f); l.eyeTilt = vary(f ? 6.f : 4.f, 2.2f, v.eyeTilt) - .02f*aged;
        l.crease = clampf((f ? 1.25f : 1.f) - .30f*v.lidFold - .0155f*aged - .16f*over + .5f*std::max(0.f, .2f - fat), .30f, 2.f); l.foldFull = clampf(.62f + 1.25f*fat, .62f, 1.6f) + .15f*v.lidFold; l.foldFull = clampf(l.foldFull, .45f, 1.8f); l.bag = .5f*over + 1.5f*step01(5, 55, aged);
        l.hood = .85f*step01(5, 55, aged); l.trough = 1.5f*step01(5, 55, aged)*lerpf(1.15f, .75f, saturate(fat)); l.crisp = 1 - .75f*step01(0, 60, aged);
        l.earSize = std::min(1.27f, (f ? .93f : 1.f)*vary(1, .065f, v.earSize) + .0030f*aged); l.earOut = f ? .9f : 1.f; l.flesh = .50f + 1.25f*std::pow(fat, .75f)*.72f;
        l.fold = .35f + 1.5f*step01(5, 55, aged)*lerpf(1.15f, .85f, saturate(fat)) + .5f*std::min(over, 1.f); // some have bags at any age: a mixture of numbers that mean something else, so nobody needs a new one
        l.bag += .55f*step01(.7f, 1.8f, .75f*v.earSize - .65f*v.cheekUneven); l.trough += .5f*step01(.7f, 1.8f, .75f*v.earSize - .65f*v.cheekUneven);
        l.fold2 = step01(.5f, 1.8f, v.lidFold)*step01(.6f, -1.0f, v.noseBridge);
        l.malar = (f ? 3.2f : .6f)*(1 - .5f*step01(10, 60, aged));
        return l;
    }
};

// ------------------------------------------------------------- helpers ---
inline float bump(float x, float w) { return std::exp(-sq(x/w)); }
inline Vec3 mir(const Vec3& p) { return Vec3(std::fabs(p.x), p.y, p.z); }
// A smooth curve through the points, `per` pieces between two of them.
inline Line curve(const Line& c, int per = 8, bool closed = false) {
    const int n = (int)c.size(); Line o; auto g = [&](int i) { return closed ? c[(i+n)%n] : c[std::clamp(i, 0, n-1)]; };
    for (int i = 0; i + (closed ? 0 : 1) < n; ++i) for (int s = 0; s < per; ++s) { const float t = (float)s/per; const Vec3 a = g(i-1), b = g(i), d = g(i+1), e = g(i+2); o.push_back(Vec3(Loft::cr(a.x,b.x,d.x,e.x,t), Loft::cr(a.y,b.y,d.y,e.y,t), Loft::cr(a.z,b.z,d.z,e.z,t))); }
    if (!closed) o.push_back(c.back()); return o;
}
// Distance in the xy plane to an open line, and signed (negative inside) to a closed one.
inline float lineDist(const Line& l, float x, float y, bool closed) {
    float best = 1e9f; bool in = false; const size_t n = l.size();
    for (size_t i = 0; i + (closed ? 0 : 1) < n; ++i) { const Vec3 &a = l[i], &b = l[(i+1)%n]; const float dx = b.x-a.x, dy = b.y-a.y, t = saturate(((x-a.x)*dx + (y-a.y)*dy)/std::max(1e-12f, dx*dx+dy*dy)); best = std::min(best, sq(x-a.x-dx*t) + sq(y-a.y-dy*t));
        if (closed && (a.y > y) != (b.y > y) && x < a.x + (y-a.y)*dx/dy) in = !in; }
    best = std::sqrt(best); return in ? -best : best;
}
// A strand with its box, so that far points cost nothing. Unlike Strand it measures the way along the
// curve with the larger radius, so a flat section has no ribs where the curve bends.
struct Tube { std::shared_ptr<Strand> s; Vec3 lo, hi;
    float near_(const Vec3& p) const {
        float best = 1e9f; const auto& k = s->k;
        for (size_t i = 0; i + 1 < k.size(); ++i) {
            const Vec3 a = k[i].p, d = k[i+1].p - a; const float l2 = std::max(1e-12f, dot(d,d)), t = saturate(dot(p-a,d)/l2); const float rx = lerpf(k[i].rx,k[i+1].rx,t), rz = lerpf(k[i].rz,k[i+1].rz,t), rm = std::max(rx,rz);
            const Vec3 q = p - a - d*t; if (dot(q,q) > sq(std::max(best,0.f) + rm)) continue;
            const Vec3 along = d*(1/std::sqrt(l2)), w = normalizeSafe(s->wide - along*dot(s->wide,along), Vec3(0,0,1)); const float x = dot(q,w), g = dot(q,along), y2 = std::max(0.f, dot(q,q) - x*x - g*g);
            const float k0 = std::sqrt(sq(x/rx) + y2/sq(rz) + sq(g/rm)), k1 = std::sqrt(sq(x/(rx*rx)) + y2/sq(rz*rz) + sq(g/(rm*rm))); best = std::min(best, k1 > 1e-6f ? std::max(k0*(k0-1)/k1, std::sqrt(dot(q,q)) - rm) : -std::min(rx,rz));
        }
        return best;
    }
    Tube() {} Tube(const std::vector<Knot>& k, Vec3 wide, int per = 12) : s(std::make_shared<Strand>(k, wide, per)) { s->box(lo, hi, 0); }
    float operator()(const Vec3& p) const { const float f = length(maxV(maxV(lo-p, p-hi), Vec3(0,0,0))); if (f > 13*mm) return f; const float v = near_(p); return lerpf(v, std::max(v, f), step01(6*mm, 13*mm, f)); } };
inline float ellipsoid(const Vec3& q, const Vec3& r) { const float a = length(Vec3(q.x/r.x, q.y/r.y, q.z/r.z)), b = length(Vec3(q.x/(r.x*r.x), q.y/(r.y*r.y), q.z/(r.z*r.z))); return b > 1e-6f ? a*(a-1)/b : -std::min(r.x, std::min(r.y, r.z)); }

#include "face_people.inl"
#include "face_eye.inl"
#include "face_nose.inl"
#include "face_mouth.inl"
#include "face_ear.inl"
#include "face_skin.inl"

struct Form {
    Look look; Who who; Eye eye; Nose nose; Mouth mouth; Ear ear; Soft layer; std::map<std::string, Line> edges;
    Form(const Body& b, const Look& l) : look(l), who(b.who), eye(b, l), nose(b, l), mouth(b, l, nose.sn), ear(b, l), layer(b, l, nose.n, nose.sn, nose.al, mouth.ch) {
        edges["lid_upper"] = eye.upper; edges["lid_lower"] = eye.lower; edges["lid_shut"] = eye.shut; edges["lid_crease"] = eye.crease;
        edges["lip_slit"] = mouth.slit; edges["lip_border_upper"] = mouth.bow; edges["lip_border_lower"] = mouth.under;
    }
    // The head's own skin `d` with nose, lips, lids and ears on it, openings cut.
    float dress(const Vec3& w, float d) const {
        const Vec3 p = mir(w); d = layer.roomMouth(mouth, p, layer.room(eye, p, d)) - layer.pad(p); d = ear.join(p, d); d = nose.join(p, d); d = mouth.join(p, d); d = eye.join(p, d); return cut(p, d);
    }
    float cut(const Vec3& w, float d) const { const Vec3 p = mir(w); return ear.cut(p, mouth.cut(p, nose.cut(p, eye.cut(p, d)))); }
};
// Forms live as long as the program; a Body remembers its own by the mark "face_id".
inline std::deque<Form>& forms() { static std::deque<Form> f; return f; }
inline const Form* formOf(const Body& b) { auto i = b.marks.find("face_id"); return i == b.marks.end() ? nullptr : &forms()[(size_t)(i->second.x + .5f)]; }

#include "face_move.inl"
#include "face_pose.inl"

// Added after every bone and muscle.
inline void soft(Body& b, float eyeOpen = 1) {
    Look look = Look::of(b.who); look.eyeOpen = eyeOpen;
    // The ball sits deeper than the first mark says: its front 16 to 17 mm before the outer rim of the socket (exophthalmometry).
    { Vec3 e = b.at("eye"); e.z -= (b.who.female ? 2.9f : 2.4f)*mm; b.mark("eye", e); }
    // The upper lip grows longer with the years while the teeth stay; in a stout face the lips stand as far out as the cheeks beside them.
    { const float aged = std::max(0.f, b.who.age - 30), s = std::max(0.f, std::min(b.who.shape.fat, kMaxFat) - .5f); Vec3 a = b.at("stomion"), c = b.at("cheilion"); a.y -= .035f*mm*aged; c.y -= .035f*mm*aged; a.z += .8f*s*mm; c.z += 3.0f*s*mm; b.mark("stomion", a); b.mark("cheilion", c); }
    static std::mutex busy; const Form* f; { std::lock_guard<std::mutex> l(busy); forms().emplace_back(b, look); b.mark("face_id", Vec3((float)(forms().size()-1), 0, 0)); f = &forms().back(); }
    f->eye.add(b); f->nose.add(b); f->mouth.add(b); f->ear.add(b);
    // Cheek fat: the malar pad on the cheekbone and, lower and deeper, the buccal pad.
    const int h[2] = { b.rig.head, b.rig.head }; const float k = look.flesh*(b.who.female ? 1.08f : 1.f), sink = .08f*mm*std::max(0.f, b.who.age - 35);     // the pads slide down with the years
     const Vec3 z = b.at("zygoma"), al = b.at("alare"), ch = b.at("cheilion");
    const Vec3 a = lerp(z, al, .46f) + Vec3(0, -.004f - sink, .001f), c = lerp(b.at("jaw_angle"), ch, .55f) + Vec3(.004f, .012f, -.004f); const Vec3 ra(.0165f, .0125f*(.6f+.4f*k), .0060f*k), rc(.0085f*k, .0150f, .0140f); const Vec3 m = lerp(a, ch, .38f) + Vec3(.002f, .001f, -.004f), rm(.0095f, .0110f, .0062f*k); const Vec3 pad(.026f + .010f*k, .026f + .010f*k, .026f + .010f*k); const float yaw = .72f;
    b.pair("cheek_fat", Layer::Fat, h, [=](const Vec3& p) { Vec3 q = p - a; q = Vec3(q.x*std::cos(yaw) - q.z*std::sin(yaw), q.y, q.x*std::sin(yaw) + q.z*std::cos(yaw)); return smin(smin(ellipsoid(q, ra), ellipsoid(p - m, rm), .010f), ellipsoid(p - c, rc), .008f); }, minV(a, c) - Vec3(.026f,.026f,.026f), maxV(a, c) + Vec3(.026f,.026f,.026f));
}
// Openings cut into the finished skin (d: its distance at p): lids, nostrils, mouth, ear canal.
inline float carve(const Body& b, const Vec3& p, float d) { const Form* f = formOf(b); return f ? f->cut(p, d) : d; }
// The whole face laid on a head that has no nose, lips, lids or ears yet. `b` may die afterwards.
inline Field dress(const Body& b, Field head) { const Form* f = formOf(b); if (!f) return head; return [f, head](const Vec3& p) { return f->dress(p, head(p)); }; }
}} // namespace anat::face
