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
}} // namespace anat::skull
