// anatomy.h - a person built from the inside: bones, then muscles from bone to
// bone, then fat, then skin over all of it. Nothing here is taken from a ready
// made body. Plan and who owns which file: docs/anatomy/PLAN.md.
//
// Units: metres, model space, the bind pose of HumanRig::build(): Y up, the face
// looks along +Z, arms hang straight down, soles at y = 0, stature 1.79 m.
// Everything paired is authored on the +X side (rig index 1) and mirrored.
//
// A region file (skull.h, trunk.h, arm.h, leg.h) has two functions: bones(Body&)
// and muscles(Body&); face.h has soft(Body&), which comes after them, and carve(). Bones of ALL regions are added before the first muscle, so
// a muscle may ask for any landmark. skin.h reads the finished Body.
#pragma once
#include <map>
#include <string>
#include <stdexcept>
#include "../../core/forge.h"
#include "../../core/field.h"
#include "../../core/charts.h"
#include "../../../src/anim/Skeleton.h"
#include "../../../src/anim/BodyShape.h"

namespace anat {

enum class Layer { Bone, Cartilage, Tendon, Muscle, Fat, Skin, Tooth, Eye };
// Skin: a form of the skin itself (lip, lid, ear). Tooth and Eye are never united with the skin.
// How one person departs from the typical one of their sex, in standard
// deviations: 0 typical, sane range -2.5 .. 2.5. Real people differ in all of
// these at once, so no part may assume 0. A region turns a number into
// millimetres with vary(mean, sd, z) and says in its document where the sd is from.
struct Variation {
    // skull (owner of the meaning: anat-skull); landmarks have to follow
    float headLength = 0, headWidth = 0, headHeight = 0;  // a long narrow or a short round vault
    float forehead = 0;                                  // - sloping back, + upright and high
    float brow = 0;                                      // how far the brow ridge stands out
    float faceLength = 0, cheekWidth = 0;                // nose root to chin; across the cheekbones
    float jawWidth = 0, jawAngle = 0, chin = 0;          // across the angles; + squarer; + chin forward
    float eyeSpacing = 0, socketHeight = 0;
    float bite = 0;                                      // how far the tooth line stands forward
    // face (anat-face)
    float noseLength = 0, noseWidth = 0, noseBridge = 0, noseTip = 0;   // bridge: + high; tip: + turned up
    float eyeSize = 0, eyeTilt = 0, lidFold = 0;         // tilt: + outer corner higher; fold: + covers more of the lid
    float lips = 0, mouthWidth = 0, earSize = 0;
    // body: height, limb lengths and joint places (shoulder and hip width) are NOT here: they come from BodyPlan
    float ribDepth = 0, ribWidth = 0, waist = 0, pelvis = 0;   // pelvis: flare of the wings
    float boneThick = 0;                                 // slender .. heavy bones, everywhere
    float hands = 0, feet = 0;                           // breadth and thickness, not length
    // no face is even; mm to the left (+) or right, applied by uneven() in person.h, not by the regions
    float noseBend = 0, jawShift = 0, eyeLevel = 0, cheekUneven = 0;
    float calf = 0, buttocks = 0, breast = 0, belly = 0; // where this person carries muscle and fat
};
inline float vary(float mean, float sd, float z) { return mean + sd*clampf(z, -2.5f, 2.5f); }

struct Who {
    bool  female = false;
    FigureShape shape;                                     // muscle by group 0 .. 2 and fat 0 .. 2: src/anim/BodyShape.h
    float age    = 30;                                   // years; grown people 18 .. 90 first, children after the join
    Variation v;
    // How hard each group pulls, 0 slack .. 1 full. A tense belly is shorter and thicker
    // with the same volume, its tendon stands out. Bones do not move: the pose is the rig's.
    float tense[kMuscleGroups] = {};
};
struct Part {
    std::string name; Layer layer; int bone;             // bone: rig index it is rigid to (a muscle: the one it moves)
    Field f; Vec3 lo, hi;                                // negative inside; box that holds the whole part
    int side = -1;                                       // -1 on the midline, 0 left (-X), 1 right (+X)
    float thin = 0;                                      // full thickness of a sheet, metres: the mesh gets a grid of at most half of it (0: grid by the box alone)
};
struct Body {
    Who who; HumanRig rig; std::vector<Part> parts; std::map<std::string, Vec3> marks;
    // A landmark by name, +X side. Unknown names throw: a typo must not become the origin.
    Vec3 at(const std::string& n) const { auto i = marks.find(n); if (i == marks.end()) throw std::runtime_error("anatomy: no landmark " + n); return i->second; }
    void mark(const std::string& n, const Vec3& p) { marks[n] = p; }
    void add(const std::string& n, Layer l, int bone, Field f, Vec3 lo, Vec3 hi) { parts.push_back({n, l, bone, std::move(f), lo, hi, -1}); }
    // bone[2]: left, right, as HumanRig keeps them. The field is given for +X.
    void pair(const std::string& n, Layer l, const int bone[2], Field f, Vec3 lo, Vec3 hi) {
        parts.push_back({n, l, bone[1], f, lo, hi, 1});
        parts.push_back({n, l, bone[0], [f](const Vec3& p) { return f(Vec3(-p.x, p.y, p.z)); }, Vec3(-hi.x, lo.y, lo.z), Vec3(-lo.x, hi.y, hi.z), 0});
    }
};

// ------------------------------------------------------------ primitives ---
// Distance is a lower bound outside and near enough on the surface: what
// surfaceNets and smin need.
struct Knot { Vec3 p; float rx, rz; };                   // half thickness across (along `wide`) and through
struct Strand {                                          // a smooth tube of flat or round section along a curve
    std::vector<Knot> k; Vec3 wide;
    Strand(const std::vector<Knot>& c, Vec3 wideDir = Vec3(1,0,0), int per = 8) : wide(wideDir) {
        const int n = (int)c.size(); if (n < 2) throw std::runtime_error("anatomy: a strand needs two knots");
        auto g = [&](int i) { return c[std::clamp(i, 0, n-1)]; };
        for (int i = 0; i + 1 < n; ++i) for (int s = 0; s < per; ++s) k.push_back(mid(g(i-1), g(i), g(i+1), g(i+2), (float)s/per));
        k.push_back(c.back());
    }
    static Knot mid(const Knot& a, const Knot& b, const Knot& c, const Knot& d, float t) {
        auto q = [t](float x, float y, float z, float w) { return Loft::cr(x,y,z,w,t); };
        return { Vec3(q(a.p.x,b.p.x,c.p.x,d.p.x), q(a.p.y,b.p.y,c.p.y,d.p.y), q(a.p.z,b.p.z,c.p.z,d.p.z)), std::max(2e-4f, q(a.rx,b.rx,c.rx,d.rx)), std::max(2e-4f, q(a.rz,b.rz,c.rz,d.rz)) };
    }
    float operator()(const Vec3& p) const {
        float best = 1e9f;
        for (size_t i = 0; i + 1 < k.size(); ++i) {
            const Vec3 a = k[i].p, d = k[i+1].p - a; const float l2 = std::max(1e-12f, dot(d,d)), t = saturate(dot(p-a,d)/l2);
            const Vec3 q = p - a - d*t, along = d*(1/std::sqrt(l2)); const Vec3 w = normalizeSafe(wide - along*dot(wide,along), Vec3(0,0,1));
            const float x = dot(q,w), rest = length(q - w*x), rx = lerpf(k[i].rx,k[i+1].rx,t), rz = lerpf(k[i].rz,k[i+1].rz,t);
            const float k0 = std::sqrt(sq(x/rx) + sq(rest/rz)), k1 = std::sqrt(sq(x/(rx*rx)) + sq(rest/(rz*rz)));
            best = std::min(best, k1 > 1e-6f ? k0*(k0-1)/k1 : -std::min(rx,rz));
        }
        return best;
    }
    void box(Vec3& lo, Vec3& hi, float pad = .004f) const { lo = Vec3(1e9f,1e9f,1e9f); hi = lo*-1.f; for (const Knot& q : k) { const float r = std::max(q.rx,q.rz)+pad; lo = minV(lo, q.p-Vec3(r,r,r)); hi = maxV(hi, q.p+Vec3(r,r,r)); } }
};
// A muscle with a belly: thin tendon at both ends, thickest at `peak` (0..1 along the way).
inline Strand belly(const std::vector<Vec3>& way, float rx, float rz, float peak = .45f, float tendon = .004f, Vec3 wide = Vec3(1,0,0)) {
    std::vector<float> s(1, 0.f); for (size_t i = 1; i < way.size(); ++i) s.push_back(s.back() + length(way[i]-way[i-1]));
    std::vector<Knot> fine; std::vector<Knot> path; for (const Vec3& p : way) path.push_back({p,1,1}); const Strand line(path, wide, 10); const int n = (int)line.k.size();
    for (int i = 0; i < n; i += 2) { const float t = (float)i/(n-1), x = t < peak ? t/std::max(.05f,peak) : (1-t)/std::max(.05f,1-peak), b = std::pow(std::sin(.5f*kPi*saturate(x)), 1.4f); fine.push_back({line.k[i].p, lerpf(tendon*1.6f,rx,b), lerpf(tendon,rz,b)}); }
    return Strand(fine, wide, 3);
}
// A sheet of fibres: from a line of origins to a line of insertions (or one
// point given twice), each fibre bulging outwards by `bow` along `out`.
inline Field sheet(const std::vector<Vec3>& from, const std::vector<Vec3>& to, float thick, const Vec3& out, float bow, int fibres, float blend, Vec3& lo, Vec3& hi) {
    auto f = std::make_shared<std::vector<Strand>>(); auto b = std::make_shared<std::vector<std::pair<Vec3,Vec3>>>(); lo = Vec3(1e9f,1e9f,1e9f); hi = lo*-1.f;
    auto on = [](const std::vector<Vec3>& l, float t) { const float x = t*(l.size()-1); const int i = std::min((int)x, (int)l.size()-2); return lerp(l[i], l[i+1], x-i); };
    for (int i = 0; i < fibres; ++i) { const float t = fibres > 1 ? (float)i/(fibres-1) : .5f; const Vec3 a = on(from,t), c = on(to,t); f->push_back(belly({a, lerp(a,c,.33f)+out*bow*.9f, lerp(a,c,.67f)+out*bow*.9f, c}, thick*1.7f, thick, .5f, thick*.45f, cross(out, c-a))); Vec3 l,h; f->back().box(l,h); b->push_back({l,h}); lo = minV(lo,l); hi = maxV(hi,h); }
    return [f,b,blend](const Vec3& p) { float d = 1e3f; for (size_t i = 0; i < f->size(); ++i) { const Vec3 q = maxV(maxV((*b)[i].first-p, p-(*b)[i].second), Vec3(0,0,0)); const float far_ = length(q); if (far_ > d + blend) continue; d = smin(d, (*f)[i](p), blend); } return d; };
}
inline void addStrand(Body& b, const std::string& n, Layer l, const int bone[2], const Strand& s) { Vec3 lo, hi; s.box(lo, hi); b.pair(n, l, bone, s, lo, hi); }
inline void addStrand(Body& b, const std::string& n, Layer l, int bone, const Strand& s) { Vec3 lo, hi; s.box(lo, hi); b.add(n, l, bone, s, lo, hi); }

// The union of every part of some layers, for skin.h and for checks. Boxes keep it quick.
inline Field unite(const Body& b, std::function<bool(const Part&)> take, float blend) {
    auto l = std::make_shared<std::vector<Part>>(); for (const Part& p : b.parts) if (take(p)) l->push_back(p);
    return [l,blend](const Vec3& p) { float d = 1e3f; for (const Part& q : *l) { const float far_ = length(maxV(maxV(q.lo-p, p-q.hi), Vec3(0,0,0))); if (far_ > d + blend) continue; d = smin(d, q.f(p), blend); } return d; };
}
#include "landmarks.inl"
} // namespace anat
