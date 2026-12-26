// The build of a body and the shape of a face. Both only move points of what is
// there: the body and its clothes together, so that nothing comes through anything,
// and the face round eyes that stay where the shader looks for them.
#include "StreetPeople.h"
#include <map>
#include <cstring>
#include "../anim/Hands.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace pm {
namespace street {
using namespace tfolk;

namespace {
enum Kind { Trunk, Arm, Hand, Leg, Foot, Neck, Head };
float bell(float x, float w) { x /= w; return std::exp(-x * x); }
float rise(float a, float b, float x) { const float t = saturate((x - a) / (b - a)); return t * t * (3 - 2 * t); }
float lot(uint32_t a, uint32_t b) { uint32_t h = a * 2654435761u ^ (b + 0x9E3779B9u) * 2246822519u; h ^= h >> 15; h *= 3266489917u; h ^= h >> 13; return (h & 0xFFFF) / 32767.5f - 1.f; }
} // namespace

Build::Build(const HumanRig& rig, const Who& w) {
    const TfFigure& f = w.person.fig; const float own = lot(w.salt, 31);
    m_fat = clampf(f.fat + (f.child ? .10f : .16f) * own, -1.f, 1.5f);
    m_muscle = f.muscle; m_child = f.child ? 1.f : 0.f; m_woman = w.woman() ? 1.f : 0.f;
    m_stoop = saturate((f.age - 62.f) / 20.f);
    m_head = f.child ? clampf(.95f / std::max(f.height, .5f), 1.f, 1.42f) : 1.f;
    for (int b = 0; b < 32; ++b) { m_joint[b] = Vec3(0, 0, 0); m_kind[b] = Trunk; }
    for (int b = 0; b < kHumanSkinBoneCount; ++b) m_joint[b] = rig.skel.bindWorldPos[(size_t)b];
    for (int s = 0; s < 2; ++s) {
        m_kind[rig.upperarm[s]] = m_kind[rig.lowerarm[s]] = Arm; m_kind[rig.hand[s]] = m_kind[rig.handEnd[s]] = Hand;
        m_kind[rig.thigh[s]] = m_kind[rig.calf[s]] = Leg; m_kind[rig.foot[s]] = m_kind[rig.toe[s]] = Foot;
    }
    m_kind[rig.neck] = Neck; m_kind[rig.head] = m_kind[rig.headEnd] = Head;
}

Vec3 Build::round(int bone, const Vec3& p) const {
    const float g = m_fat, up = std::max(g, 0.f), kid = m_child, m = m_muscle; const Vec3& j = m_joint[bone]; const float side = j.x < 0 ? -1.f : 1.f;
    // An old back is bent from the ribs up; whatever hangs on the shoulders goes with it.
    auto bent = [&](float y) { const float t = saturate((y - 1.18f) / .42f); return Vec3(0, -.022f * t * t, .050f * t * t - .012f * bell(y - 1.36f, .08f)) * m_stoop; };
    switch (m_kind[bone]) {
    case Trunk: {
        static const TfCurve wide{ { .60f, .05f }, { .80f, .07f }, { .92f, .11f }, { 1.00f, .15f }, { 1.10f, .21f }, { 1.20f, .16f }, { 1.32f, .09f }, { 1.40f, .06f }, { 1.46f, .03f }, { 1.52f, .02f } };
        static const TfCurve deep{ { .60f, .06f }, { .80f, .10f }, { .92f, .13f }, { 1.02f, .19f }, { 1.12f, .23f }, { 1.22f, .18f }, { 1.33f, .10f }, { 1.41f, .06f }, { 1.48f, .02f } };
        const float y = p.y, top = bell(y - 1.41f, .10f), front = rise(-.02f, .10f, p.z);
        float sx = 1 + g * wide(y) + (.055f * m - .085f * kid) * top - .04f * kid, sz = 1 + g * deep(y) + (.05f * m - .05f * kid) * top;
        const float belly = up * (.072f - .028f * m_woman) + (m_stoop > 0 || kid > 0 ? .010f : 0.f);
        Vec3 d(p.x * (sx - 1), 0, p.z * (sz - 1) + belly * front * bell(y - 1.075f, .125f));
        d.z -= up * .020f * (1 - front) * bell(y - .93f, .10f);
        return d + bent(y);
    }
    case Arm: {
        const float y = p.y, k = .13f * g + .11f * m * (1 - .4f * m_woman) - .13f * kid, end = rise(.90f, 1.02f, y), root = rise(1.50f, 1.40f, y);
        return Vec3((p.x - j.x) * k * end * root + side * (.030f * up + .007f * m - .012f * kid) * root, 0, (p.z - j.z) * k * end * root) + bent(1.46f);
    }
    case Hand: return Vec3(side * (.030f * up + .007f * m - .012f * kid), 0, 0) + bent(1.46f);
    case Leg: {
        const float y = p.y, k = (.135f * g + .05f * m - .09f * kid) * rise(.06f, .30f, y);
        return Vec3((p.x - j.x) * k + side * .008f * up, 0, (p.z - j.z) * k);
    }
    case Foot: return Vec3(side * .008f * up, 0, 0);
    // Neck and head meet in two meshes with weights of their own: what makes a neck thick goes by the place, not by the bone.
    case Neck: case Head: {
        const float k = (.14f * up + .12f * m * (1 - m_woman) - .16f * kid - .05f * std::max(-g, 0.f)) * (1 - rise(1.525f, 1.585f, p.y));
        return Vec3(p.x * k, 0, (p.z + .008f) * k) + (m_kind[bone] == Neck ? bent(p.y) : Vec3(0, 0, 0));      // the stoop of the head is its bone's: StreetPeople::show
    }
    default: return Vec3(0, 0, 0);
    }
}

Vec3 Build::operator()(const Vec3& p, const uint8_t bone[4], const uint8_t weight[4]) const {
    Vec3 d(0, 0, 0);
    for (int k = 0; k < 4; ++k) if (weight[k]) { const int b = rigBone(bone[k]); if (b >= 0 && b < 32) d = d + round(b, p) * (weight[k] / 255.f); }
    return p + d;
}

namespace {
struct Marks { Vec3 at, k, to; };
const Marks kMarks[2] = { { Vec3(0, 1690, 83.1f), Vec3(.952f, .899f, .92f), Vec3(0, .6f, 72.6f) }, { Vec3(0, 1690, 82.1f), Vec3(.970f, .942f, .94f), Vec3(0, 1, 70.2f) } };
}
Vec3 headIn(bool w, const Vec3& p) { const Marks& m = kMarks[w]; const Vec3 d = p * 1000.f - m.at; return Vec3(d.x * m.k.x, d.y * m.k.y, d.z * m.k.z) + m.to; }
Vec3 headOut(bool w, const Vec3& q) { const Marks& m = kMarks[w]; const Vec3 d = q - m.to; return (Vec3(d.x / m.k.x, d.y / m.k.y, d.z / m.k.z) + m.at) * .001f; }

void shapeFace(const Who& w, std::vector<SkinVertex>& head) {
    TfFace f = w.person.face; const TfFigure& g = w.person.fig; const uint32_t s = (uint32_t)w.look * 31u + w.salt;
    // The cast gives a face its character; nobody has the very same one for all that.
    float* n[9] = { &f.jaw, &f.chin, &f.cheeks, &f.nose, &f.noseWide, &f.lips, &f.brow, &f.eyes, &f.longFace };
    for (int k = 0; k < 9; ++k) *n[k] = clampf(*n[k] + .55f * lot(s, 60 + k), -1.6f, 1.6f);
    const float up = std::max(g.fat, 0.f), thin = std::max(-g.fat, 0.f), old = saturate((g.age - 55.f) / 25.f), kid = g.child ? 1.f : 0.f;
    if (kid > 0) { f.nose = -.9f; f.jaw -= .9f; f.chin -= .7f; f.cheeks += .8f; f.longFace -= 1.1f; f.brow = -.8f; }
    const float eyeX = w.woman() ? 29.f : 30.f;
    for (SkinVertex& v : head) {
        const int tag = v.mat[3]; if (tag == 113 || tag == 114) continue;
        Vec3 q = headIn(w.woman(), v.pos); if (q.y < -150) continue;
        const float ax = std::fabs(q.x), side = q.x < 0 ? -1.f : 1.f, y = q.y, ahead = rise(10, 60, q.z), root = rise(0, .024f, v.pos.y - (1.541f - .44f * v.pos.z));      // nothing at the seam: the body does not know of this
        const float open_ = 1 - std::exp(-((ax - eyeX) * (ax - eyeX) / 400.f + y * y / 130.f)) * ahead;         // 0 round an eye
        // How long and how broad.
        float dy = y < -10 ? (y + 10) * .075f * f.longFace : 0, dx = 0, dz = 0;
        dx += side * rise(28, 60, ax) * (2.4f * up - 2.0f * thin - 1.6f * f.longFace) * rise(-105, -40, y) * (1 - rise(30, 70, y));
        // The corner of the jaw, and flesh under it.
        dx += side * bell(y + 72, 26) * rise(18, 46, ax) * (3.6f * f.jaw + 3.4f * up - 1.5f * thin);
        dy -= bell(y + 105, 18) * bell(ax, 40) * ahead * (3.2f * up + 1.6f * old); dz += bell(y + 112, 16) * bell(ax, 40) * 4.5f * up;
        // The cheeks: full, or hollow under the bone.
        const float cheek = bell(ax - 42, 17) * bell(y + 36, 19) * ahead;
        dz += cheek * (2.2f * f.cheeks + 2.4f * up - 2.2f * thin - 1.8f * old); dx += side * cheek * (1.6f * f.cheeks + 2.0f * up - 1.2f * thin);
        const float bone = bell(ax - 50, 13) * bell(y + 14, 10) * ahead; dx += side * bone * (1.6f * f.cheeks + 1.0f * thin);
        // The chin.
        const float chin = rise(-76, -94, y) * bell(ax, 24) * ahead; dz += chin * 3.6f * f.chin; dy -= chin * 2.6f * f.chin; dx += side * chin * .9f * f.jaw;
        // The nose: bridge, tip, wings.
        const float nose = rise(66, 88, q.z) * bell(ax, 15) * rise(-52, -42, y) * (1 - rise(6, 18, y));
        dz += nose * (3.4f * f.nose * bell(y + 28, 17) + 2.0f * f.nose * bell(y + 6, 13)); dy -= nose * bell(y + 32, 12) * (1.4f * f.nose + 1.6f * old);
        dx += side * bell(ax - 13, 8) * bell(y + 34, 11) * rise(60, 78, q.z) * 2.8f * f.noseWide;
        // The lips.
        const float lip = bell(y + 62, 9) * bell(ax, 22) * rise(60, 76, q.z); dz += lip * 1.8f * (f.lips - .5f * old); dy += lip * (y + 62) * .20f * f.lips; dx += side * lip * rise(8, 22, ax) * .9f * f.lips;
        // The ridge of the brows, the forehead behind it.
        dz += bell(y - 17, 9) * bell(ax - 22, 24) * rise(50, 72, q.z) * 2.6f * f.brow;
        q = q + Vec3(dx, dy, dz) * (open_ * root);
        v.pos = headOut(w.woman(), q);
    }
}

// ------------------------------------------------------------------ the joint of the neck ---
static std::vector<std::pair<uint32_t, uint32_t>> openAtNeck(const std::vector<SkinVertex>& v, const std::vector<uint32_t>& ix) {
    auto near_ = [&](uint32_t a) { const Vec3& q = v[a].pos; return std::fabs(q.y - (1.541f - .44f * q.z)) < .035f && std::fabs(q.x) < .12f; };
    auto key = [&](uint32_t a) { const Vec3& q = v[a].pos; return (uint64_t)(uint32_t)std::lround((q.x + 1) * 20000) << 42 ^ (uint64_t)(uint32_t)std::lround(q.y * 20000) << 21 ^ (uint64_t)(uint32_t)std::lround((q.z + 1) * 20000); };
    std::map<std::pair<uint64_t, uint64_t>, std::pair<int, std::pair<uint32_t, uint32_t>>> e;
    for (size_t t = 0; t + 2 < ix.size(); t += 3) for (int k = 0; k < 3; ++k) {
        const uint32_t a = ix[t + k], b = ix[t + (k + 1) % 3]; if (!near_(a) || !near_(b)) continue;
        const uint64_t p = key(a), q = key(b); if (p == q) continue; auto& at = e[{ std::min(p, q), std::max(p, q) }]; ++at.first; at.second = { a, b };
    }
    std::vector<std::pair<uint32_t, uint32_t>> out; for (auto& q : e) if (q.second.first == 1) out.push_back(q.second.second); return out;
}
void NeckSeam::find(const std::vector<SkinVertex>& head, const std::vector<uint32_t>& headIdx, const std::vector<SkinVertex>& skin, const std::vector<uint32_t>& skinIdx) {
    m_on.clear(); m_edge = openAtNeck(head, headIdx); const auto rim = openAtNeck(skin, skinIdx); if (rim.empty()) { m_edge.clear(); return; }
    std::vector<Vec3> lip; for (auto& q : m_edge) { lip.push_back(head[q.first].pos); lip.push_back(head[q.second].pos); }
    for (uint32_t k = 0; k < head.size(); ++k) {
        const Vec3 p = head[k].pos; if (std::fabs(p.y - (1.541f - .44f * p.z)) > .035f) continue;
        bool edge = false; for (const Vec3& q : lip) if (lengthSq(q - p) < 1e-9f) { edge = true; break; } if (!edge) continue;      // also the other points in the same place
        On on{ k, 0, 0, 0 }; float best = .008f * .008f; bool any = false;
        for (auto& r : rim) { const Vec3 a = skin[r.first].pos, d = skin[r.second].pos - a; const float t = saturate(dot(p - a, d) / std::max(lengthSq(d), 1e-12f)), l = lengthSq(a + d * t - p); if (l < best) { best = l; on.a = r.first; on.b = r.second; on.t = t; any = true; } }
        if (any) m_on.push_back(on);
    }
}
void NeckSeam::close(std::vector<SkinVertex>& head, std::vector<uint32_t>& headIdx, const std::vector<SkinVertex>& skin) const {
    for (const On& o : m_on) {
        const SkinVertex &a = skin[o.a], &b = skin[o.b]; SkinVertex& v = head[o.v]; v.pos = lerp(a.pos, b.pos, o.t); v.nrm = normalizeSafe(lerp(a.nrm, b.nrm, o.t), v.nrm);
        const SkinVertex& n = o.t < .5f ? a : b; memcpy(v.bone, n.bone, 4); memcpy(v.weight, n.weight, 4);
    }
    for (auto& e : m_edge) {
        const uint32_t base = (uint32_t)head.size();
        for (uint32_t k : { e.first, e.second }) { SkinVertex v = head[k]; head.push_back(v); v.pos = v.pos - v.nrm * .0035f + Vec3(0, -.012f, 0); head.push_back(v); }
        for (uint32_t k : { base + 1, base, base + 2, base + 1, base + 2, base + 3 }) headIdx.push_back(k);
    }
}

} // namespace street
} // namespace pm
