// skull.h - skull, jaw, neck bones, face and neck muscles. Owner: the session "anat-skull" (docs/anatomy/PLAN.md, docs/anatomy/skull.md).
#pragma once
#include <mutex>
#include "anatomy.h"
namespace anat { namespace skull {
#include "skull_shapes.inl"
#include "skull_bones.inl"
// the drawing of one person's head; the last few are kept, bones and muscles ask for the same one
inline std::shared_ptr<const Head> head(const Who& w) {
    static std::mutex lock; static std::vector<std::pair<std::vector<float>, std::shared_ptr<const Head>>> kept; std::lock_guard<std::mutex> g(lock);
    std::vector<float> key(sizeof(Variation)/sizeof(float)); std::memcpy(key.data(), &w.v, sizeof(Variation)); key.push_back(w.age); key.push_back(w.female);
    for (auto& k : kept) if (k.first == key) return k.second;
    if (kept.size() > 7) kept.erase(kept.begin()); kept.push_back({key, std::make_shared<const Head>(w)}); return kept.back().second;
}
// a part drawn on the head ruler, its box too
template<class F> inline void put(Body& b, const std::string& n, Layer l, const int* pair, int bone, F f, Vec3 lo, Vec3 hi) {
    const HeadFrame h(b.who); const Field g = [h,f](const Vec3& p) { return h.dist(f(h.toHead(p))); }; Vec3 a(1e9f,1e9f,1e9f), c = a*-1.f;
    for (int i = 0; i < 216; ++i) { const Vec3 q = h.toWorld(lo + mulv(hi-lo, Vec3((float)(i%6), (float)(i/6%6), (float)(i/36))*.2f)); a = minV(a,q); c = maxV(c,q); }      // the bent box
    if (!h.typical) { const Vec3 pad(.0012f,.0012f,.0012f); a = a - pad; c = c + pad; }
    if (pair) b.pair(n, l, pair, g, a, c); else b.add(n, l, bone, g, a, c);
}
#include "skull_neck.inl"
#include "skull_move.inl"
#include "skull_descent.inl"
#include "skull_muscles.inl"
inline void bones(Body& b) {
    const auto s = head(b.who); const int H = b.rig.head, two[2] = { H, H };
    put(b, "cranium", Layer::Bone, nullptr, H, [s](const Vec3& p) { return s->cranium(p); }, Vec3(-76,-41,-92), Vec3(76,130,108));
    put(b, "maxilla", Layer::Bone, nullptr, H, [s](const Vec3& p) { return s->maxilla(p); }, Vec3(-48,-49,32), Vec3(48,34,104));
    put(b, "zygomatic", Layer::Bone, two, 0, [s](const Vec3& p) { return s->zygomatic(p); }, Vec3(22,-27,12), Vec3(71,28,94));
    put(b, "nasal_bone", Layer::Bone, two, 0, [s](const Vec3& p) { return s->nasal(p); }, Vec3(-1.5f,-1,84), Vec3(13,30,111));
    put(b, "mandible", Layer::Bone, nullptr, H, [s](const Vec3& p) { return s->mandible(p); }, Vec3(-66,-102,-7), Vec3(66,4,100));
    neck(b);
}
// Moves a finished person (bones, muscles, face or only the head): jaw, throat, pulls. Muscles of this region are laid once more on
// the closed bones and then taken along strand by strand; bones and teeth go as they are.
inline void pose(Body& b, const Motion& mo) {
    if (mo.still()) return; const Mover M(b, mo); Body t; t.who = b.who; t.rig = b.rig; t.marks = b.marks;
    for (const Part& p : b.parts) if (p.layer == Layer::Bone || p.layer == Layer::Cartilage) t.parts.push_back(p);
    const size_t own = t.parts.size(); muscles(t, &M); for (auto& k : t.marks) if (k.first.compare(0,5,"pull_") == 0) b.marks[k.first] = k.second;
    for (size_t i = own; i < t.parts.size(); ++i) for (Part& p : b.parts) if (p.name == t.parts[i].name && p.side == t.parts[i].side) p = t.parts[i];
    auto low = [](const std::string& n) { return n == "mandible" || n == "teeth_lower" || n == "gum_lower" || n == "tongue"; };
    for (Part& p : b.parts) {
        const float share = low(p.name) ? 1.f : p.name == "submandibular_gland" ? .7f : p.name == "parotid_gland" ? .25f : 0.f; const bool throat = p.name == "hyoid_bone" || p.name == "thyroid_cartilage" || p.name == "cricoid" || p.name == "windpipe";
        if (share > 0 && mo.jaw > 0) { const Field f = p.f; const float a = -M.angle*share; const Vec3 c = M.pivot, s = M.slide*share, lo = p.lo, hi = p.hi; p.f = [f,a,c,s](const Vec3& q) { return f(c + Mover::turn(q - s - c, a)); };
            p.lo = Vec3(1e9f,1e9f,1e9f); p.hi = p.lo*-1.f; for (int i = 0; i < 8; ++i) { const Vec3 q = M.jaw(Vec3(i&1?hi.x:lo.x, i&2?hi.y:lo.y, i&4?hi.z:lo.z), share); p.lo = minV(p.lo,q); p.hi = maxV(p.hi,q); } }
        if (throat && mo.swallow > 0) { const Field f = p.f; const bool soft = p.name == "windpipe"; const Vec3 mid = p.name == "hyoid_bone" ? M.hyoid : p.name == "cricoid" ? M.larynx - Vec3(0,.022f,0) : M.larynx, d = M.swallow(mid);
            p.f = [f,M,d,soft](const Vec3& q) { if (!soft) return f(q - d); Vec3 o = q; for (int i = 0; i < 4; ++i) o = q - M.swallow(Vec3(0,o.y,.04f)); return f(o)*.8f; }; p.hi += Vec3(0,.022f,.013f); }
    }
    for (const char* n : { "chin", "chin_front", "jaw_angle", "jaw_condyle", "jaw_coronoid", "jaw_canal", "infradentale" }) if (b.marks.count(n)) b.marks[n] = M.jaw(b.marks[n]);
    b.marks["hyoid"] += M.swallow(M.hyoid); b.marks["larynx"] += M.swallow(M.larynx);
}
}} // namespace anat::skull
