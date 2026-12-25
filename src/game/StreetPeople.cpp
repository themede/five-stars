#include "StreetPeople.h"
#include "Soldier.h"
#include "../anim/FaceMotion.h"
#include "../anim/Hands.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace pm {
using namespace street;
using namespace tfolk;

namespace {

constexpr int kKeep = 220;                    // so many people are up at most, the unseen ones go first
constexpr int kNearMost = 40;                 // and so many of them with their finest level
constexpr int kUpPerFrame = 3;
constexpr size_t kQueue = 48;

const gpu::VertexElement kClothLayout[] = {
    { "POSITION", 0, VK_FORMAT_R32G32B32_SFLOAT, 0 },      { "NORMAL", 0, VK_FORMAT_R16G16B16A16_SNORM, 12 },
    { "TANGENT", 0, VK_FORMAT_R8G8B8A8_SNORM, 20 },        { "TEXCOORD", 0, VK_FORMAT_R32G32_SFLOAT, 24 },
    { "BLENDINDICES", 0, VK_FORMAT_R8G8B8A8_UINT, 32 },    { "BLENDWEIGHT", 0, VK_FORMAT_R8G8B8A8_UNORM, 36 },
    { "TEXCOORD", 1, VK_FORMAT_R8G8B8A8_UNORM, 40 },       { "TEXCOORD", 2, VK_FORMAT_R8G8B8A8_UINT, 44 },
};
const gpu::VertexElement kSkinLayout[] = {
    { "POSITION", 0, VK_FORMAT_R32G32B32_SFLOAT, 0 },      { "NORMAL", 0, VK_FORMAT_R32G32B32_SFLOAT, 12 },
    { "COLOR", 0, VK_FORMAT_R32G32B32_SFLOAT, 24 },        { "BLENDINDICES", 0, VK_FORMAT_R8G8B8A8_UINT, 36 },
    { "BLENDWEIGHT", 0, VK_FORMAT_R8G8B8A8_UNORM, 40 },    { "TEXCOORD", 0, VK_FORMAT_R8G8B8A8_UNORM, 44 },
    { "TEXCOORD", 1, VK_FORMAT_R32G32_SFLOAT, 48 },        { "TANGENT", 0, VK_FORMAT_R8G8B8A8_SNORM, 56 },
};

float lot(uint32_t a, uint32_t b) { uint32_t h = a * 2654435761u ^ (b + 0x9E3779B9u) * 2246822519u; h ^= h >> 15; h *= 3266489917u; h ^= h >> 13; return (h & 0xFFFF) / 65535.f; }
float bell(float x, float w) { x /= w; return std::exp(-x * x); }

// The linear means of the painted skins, measured on the maps (docs/forge/STREET_PEOPLE.md): cheek and
// forehead of the four heads, their necks, the two bodies.
const Vec3 kFaceMean[4] = { Vec3(.54f, .245f, .170f), Vec3(.695f, .335f, .235f), Vec3(.74f, .370f, .232f), Vec3(.72f, .377f, .262f) };
const Vec3 kNeckMean[4] = { Vec3(.553f, .262f, .140f), Vec3(.633f, .302f, .183f), Vec3(.550f, .261f, .140f), Vec3(.633f, .301f, .183f) };
const Vec3 kBodyMean[2] = { Vec3(.553f, .230f, .098f), Vec3(.618f, .264f, .139f) };

// Used vertices only, in the order the triangles ask for them.
template <class V> void compact(const std::vector<V>& v, const std::vector<uint32_t>& i, std::vector<V>& ov, std::vector<uint32_t>& oi, std::vector<uint32_t>& map) {
    map.assign(v.size(), 0xffffffffu); oi.reserve(oi.size() + i.size());
    for (uint32_t k : i) { if (map[k] == 0xffffffffu) { map[k] = (uint32_t)ov.size(); ov.push_back(v[k]); } oi.push_back(map[k]); }
}

} // namespace

// ------------------------------------------------------------------- loading ---
bool StreetPeople::load(Renderer& gfx, const HumanRig& rig, const Lent& lent, std::string& error) {
    release(); m_rig = rig; m_lent = lent;
    for (int w = 0; w < 2; ++w) if (!lent.wardrobe[w] || !lent.wardrobe[w]->valid()) { error = "street: no wardrobe to dress from"; return false; }
    for (int h = 0; h < 4; ++h) if (!lent.head[h] || !lent.head[h]->valid()) { error = "street: a head is missing"; return false; }
    static const char* kHead[4] = { "man", "woman", "ped_man", "ped_woman" };
    for (int h = 0; h < 4; ++h) {
        const std::string path = lent.peopleDir + "\\" + kHead[h] + "\\resident.mesh"; FILE* f = nullptr;
        if (fopen_s(&f, path.c_str(), "rb") != 0 || !f) { error = "street: " + path + " is missing"; return false; }
        uint32_t top[4] = {}; bool ok = fread(top, 4, 4, f) == 4 && top[0] == 0x4B534D50u && top[2] == (uint32_t)sizeof(SkinVertex);
        for (int l = 0; ok && l < 3; ++l) for (int part = 0; ok && part < 2; ++part) {
            uint32_t n[2] = {}; ok = fread(n, 4, 2, f) == 2 && n[0] < 2000000u && n[1] < 12000000u; if (!ok) break;
            if (part == 0 || l == 0) { fseek(f, (long)(n[0] * sizeof(SkinVertex) + n[1] * 4), SEEK_CUR); continue; }
            m_headV[h][l].resize(n[0]); m_headI[h][l].resize(n[1]);
            ok = fread(m_headV[h][l].data(), sizeof(SkinVertex), n[0], f) == n[0] && fread(m_headI[h][l].data(), 4, n[1], f) == n[1];
        }
        fclose(f); if (!ok) { error = "street: " + path + " is damaged"; return false; }
    }
    if (m_cloth < 0) {
        ShaderProgramDesc d; d.file = L"street_cloth.hlsl"; d.layout = kClothLayout; d.layoutCount = 8; d.twoSided = true; d.vsShadow = nullptr;
        m_cloth = gfx.registerProgram(d);
        ShaderProgramDesc s; s.file = L"street_skin.hlsl"; s.layout = kSkinLayout; s.layoutCount = 8; s.twoSided = true; s.vsPrepass = s.psPrepass = s.vsShadow = nullptr;
        m_skin = gfx.registerProgram(s);
        if (m_cloth < 0 || m_skin < 0) { error = gfx.lastError(); return false; }
    }
    m_stop = false; for (int k = 0; k < 3; ++k) m_threads.emplace_back([this] { work(); });
    m_ready = true;
    return true;
}

void StreetPeople::dropLevel(Slot& s, int l) {
    Up& u = s.level[l];
    if (u.cloth.vb) u.cloth.vb->release(); if (u.cloth.ib) u.cloth.ib->release();
    u.skin.release(); u.head.release(); m_bytes -= u.bytes; if (l == 0 && u.ready) --m_near; u = Up();
}
void StreetPeople::drop(Slot& s) {
    dropLevel(s, 0); dropLevel(s, 1); for (GpuMesh& m : s.coarse) m.release();
    if (s.clothCB) s.clothCB->release(); if (s.skinCB) s.skinCB->release(); s.clothCB = s.skinCB = nullptr; m_bytes -= s.bytes; s.bytes = 0;
}
void StreetPeople::release() {
    { std::lock_guard<std::mutex> g(m_lock); m_stop = true; m_jobs.clear(); }
    m_wake.notify_all(); for (std::thread& t : m_threads) t.join(); m_threads.clear();
    for (auto& s : m_slots) drop(*s.second);
    m_slots.clear(); m_asked.clear(); m_done.clear(); m_garments.clear(); m_ready = false; m_near = 0; m_busy = 0;
}

// ------------------------------------------------------------------- cooking ---
void StreetPeople::ask(const Who& w, bool near_) {
    if (!near_) { auto it = m_asked.find(w.look); if (it != m_asked.end() && m_frame - it->second < 600) return; m_asked[w.look] = m_frame; }
    std::lock_guard<std::mutex> g(m_lock);
    if (m_jobs.size() >= kQueue && !near_) { m_asked.erase(w.look); return; }
    if (near_) m_jobs.push_front({ w, true }); else m_jobs.push_back({ w, false });
    m_wake.notify_one();
}

void StreetPeople::work() {
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
    for (;;) {
        Job j;
        { std::unique_lock<std::mutex> g(m_lock); m_wake.wait(g, [this] { return m_stop || !m_jobs.empty(); }); if (m_stop) return; j = m_jobs.front(); m_jobs.pop_front(); ++m_busy; }
        std::unique_ptr<Cooked> c = cook(j);
        std::lock_guard<std::mutex> g(m_lock); --m_busy; if (c) m_done.push_back(std::move(c));
    }
}
bool StreetPeople::settled() { std::lock_guard<std::mutex> g(m_lock); return m_jobs.empty() && m_done.empty() && !m_busy; }

const ClothData* StreetPeople::garment(bool woman, int item) {
    const int key = item * 2 + (woman ? 1 : 0);
    { std::lock_guard<std::mutex> g(m_shelf); auto it = m_garments.find(key); if (it != m_garments.end()) return it->second.get(); }
    auto d = std::make_unique<ClothData>(); std::string err;
    if (!d->read(m_lent.wardrobeDir + (woman ? "\\woman\\" : "\\man\\") + wearItem(item).id + ".cloth", err)) { OutputDebugStringA((err + "\n").c_str()); d.reset(); }
    else { d->v[0].clear(); d->v[0].shrink_to_fit(); d->i[0].clear(); d->i[0].shrink_to_fit(); }      // the finest is the player's
    std::lock_guard<std::mutex> g(m_shelf); auto& at = m_garments[key]; if (!at) at = std::move(d); return at.get();
}

std::unique_ptr<StreetPeople::Cooked> StreetPeople::cook(const Job& j) {
    const auto t0 = std::chrono::steady_clock::now();
    auto c = std::make_unique<Cooked>(); const Who& w = j.who; c->look = w.look; c->who = w; c->near_ = j.near_;
    const bool woman = w.woman(); const int fine = j.near_ ? 1 : 2; const TfPersona& p = w.person;
    c->map = (woman ? 1 : 0) + (lot((uint32_t)w.look, w.salt + 3) < .5f ? 2 : 0);

    // Clothes, layer over layer, on the bare body.
    const WardBody& body = m_lent.wardrobe[woman ? 1 : 0]->body();
    const std::vector<Piece> on = dressFor(w); std::vector<WornPiece> worn; const ClothData* hat = nullptr;
    for (const Piece& q : on) if (const ClothData* d = garment(woman, q.item)) { if (d->head.cells && d->head.cells != (uint32_t)body.cells.size()) continue; worn.push_back({ q.item, d }); if (wearItem(q.item).slot == WS_HEAD) hat = d; }
    WardFit fit; fitOutfit(body, worn, fit, fine, fine, false);
    std::vector<Vec3> mean; paintPieces(on, worn, c->mats, mean);
    const Build build(m_rig, w); c->head = build.headSize();
    Level& L = c->level; std::vector<uint32_t> map;
    for (size_t k = 0; k < worn.size(); ++k) {
        const size_t from = L.cloth.size(); const std::vector<uint32_t>& ix = fit.idx[k * kFitLods + fine]; std::vector<uint32_t> at; compact(fit.verts[k * kFitLods + fine], ix, L.cloth, at, map);
        for (uint32_t a : at) L.clothIdx.push_back(a);
        for (size_t a = from; a < L.cloth.size(); ++a) {
            WardVertex& v = L.cloth[a]; const Vec3 q = build(Vec3(v.pos[0], v.pos[1], v.pos[2]), v.bone, v.weight); v.pos[0] = q.x; v.pos[1] = q.y; v.pos[2] = q.z;
            v.kind[0] = (uint8_t)std::min<size_t>(k * 6 + v.kind[0], kMats - 1);
        }
    }
    { const size_t from = L.cloth.size(); sewExtras(m_rig, w, fine, L, c->mats, (int)worn.size() * 6);
      for (size_t a = from; a < L.cloth.size(); ++a) { WardVertex& v = L.cloth[a]; const Vec3 q = build(Vec3(v.pos[0], v.pos[1], v.pos[2]), v.bone, v.weight); v.pos[0] = q.x; v.pos[1] = q.y; v.pos[2] = q.z; } }
    compact(body.skin[fine].v, fit.skin[fine], L.skin, L.skinIdx, map);
    for (SkinVertex& v : L.skin) v.pos = build(v.pos, v.bone, v.weight);

    // The head: the face and the eyes of one of the four, hair of its own.
    { const std::vector<SkinVertex>& hv = m_headV[c->map][fine]; std::vector<uint32_t> ix; for (size_t t = 0; t + 2 < m_headI[c->map][fine].size(); t += 3) { const uint32_t* q = &m_headI[c->map][fine][t]; if (hv[q[0]].mat[3] == 106) continue; ix.insert(ix.end(), q, q + 3); }
      compact(hv, ix, L.head, L.headIdx, map); }
    if (!hidesHair(w)) { std::vector<SkinVertex> hair; std::vector<uint32_t> hi; growHair(w, fine, hair, hi);
      if (hi.empty() && p.hair != TfHairdo::Bald) {      // not grown yet: what the resident of that head wears
          const int from = woman ? 3 : 2; const std::vector<SkinVertex>& hv = m_headV[from][fine]; std::vector<uint32_t> ix; for (size_t t = 0; t + 2 < m_headI[from][fine].size(); t += 3) { const uint32_t* q = &m_headI[from][fine][t]; if (hv[q[0]].mat[3] == 106) ix.insert(ix.end(), q, q + 3); }
          compact(hv, ix, hair, hi, map); }
      const uint32_t base = (uint32_t)L.head.size(); L.head.insert(L.head.end(), hair.begin(), hair.end()); for (uint32_t a : hi) L.headIdx.push_back(base + a); }
    if (hat) pressUnderHat(*hat, L.head);
    shapeFace(w, L.head);
    for (SkinVertex& v : L.head) v.pos = build(v.pos, v.bone, v.weight);

    // The numbers of street_skin.hlsl.
    const float age = saturate((p.fig.age - 45.f) / 40.f), own = lot((uint32_t)w.look + w.salt, 8) - .5f; Vec3 tone = p.skin * (1 + .16f * own); tone.x *= 1 + .05f * (lot(w.salt, 9) - .5f);
    Vec3 hairC = p.hairCol * (1 + .3f * (lot(w.salt, 10) - .5f)); const Vec3 beardC = lerp(hairC, Vec3(.30f, .29f, .28f), age * .5f);
    static const float kBeard[(int)TfBeard::Count] = { 0.f, .45f, .75f, .60f, .90f, 1.f, 1.f };
    float* s = c->skin; auto put = [&](int row, const Vec3& v, float a) { s[row * 4] = v.x; s[row * 4 + 1] = v.y; s[row * 4 + 2] = v.z; s[row * 4 + 3] = a; };
    const float dark = saturate((.30f - p.skin.x) / .25f);
    put(0, tone, 1.f - .25f * dark); put(1, hairC, p.hair == TfHairdo::Bald ? 1.f : 0.f); put(2, beardC, woman || p.fig.child ? 0.f : kBeard[(int)p.beard]); put(3, p.eye, age);
    put(4, kFaceMean[c->map], woman ? 1.f : 0.f); put(5, kNeckMean[c->map], p.hair == TfHairdo::Fringe ? 1.f : 0.f); put(6, kBodyMean[woman], age);
    const Vec3 lip = lerp(Vec3(.42f, .055f, .060f), Vec3(.25f, .030f, .045f), lot(w.salt, 11)); put(7, lip, p.makeup ? .75f : 0.f);

    // From further off: all of it in one mesh, the colours in its points.
    if (!j.near_) {
        Coarse all; auto add = [&](const std::vector<SkinVertex>& v, const std::vector<uint32_t>& i) { const uint32_t b = (uint32_t)all.v.size(); all.v.insert(all.v.end(), v.begin(), v.end()); for (uint32_t a : i) all.i.push_back(b + a); };
        std::vector<SkinVertex> cl(L.cloth.size());
        for (size_t a = 0; a < cl.size(); ++a) {
            const WardVertex& q = L.cloth[a]; SkinVertex& v = cl[a]; v.pos = Vec3(q.pos[0], q.pos[1], q.pos[2]); v.nrm = Vec3(q.nrm[0] / 32767.f, q.nrm[1] / 32767.f, q.nrm[2] / 32767.f);
            memcpy(v.bone, q.bone, 4); memcpy(v.weight, q.weight, 4); const WearMatCB& m = c->mats.m[q.kind[0]]; const int g = q.kind[0] / 6;
            v.col = q.kind[0] % 6 == 0 && g < (int)mean.size() ? mean[g] : Vec3(m.a[0], m.a[1], m.a[2]); v.mat[0] = (uint8_t)std::lround(clampf(m.a[3], .05f, 1.f) * 255); v.mat[1] = (uint8_t)std::lround(saturate(m.c[3]) * 200); v.mat[2] = q.seam[2]; v.mat[3] = m.b[3] > .3f ? 102 : 100;
            v.uv[0] = q.uv[0]; v.uv[1] = q.uv[1]; for (int k = 0; k < 3; ++k) v.tan[k] = q.tan[k]; v.tan[3] = 1;
        }
        add(cl, L.clothIdx);
        std::vector<SkinVertex> sk = L.skin; for (SkinVertex& v : sk) { v.col = tone; v.mat[0] = 140; v.mat[1] = 0; v.mat[3] = 101; } add(sk, L.skinIdx);
        std::vector<SkinVertex> hd = L.head; for (SkinVertex& v : hd) {
            const Vec3 q = (v.pos - Vec3(0, 1.678f, 0)) * 1000.f; const float ax = std::fabs(q.x);
            if (v.mat[3] == 106) { v.col = hairC * .85f; v.mat[0] = 165; v.mat[3] = 4; }
            else if (v.mat[3] == 109 || v.mat[3] == 110) { v.col = Vec3(.08f, .07f, .06f); v.mat[0] = 80; v.mat[3] = 100; }
            else {
                // The painted hairline, by where it lies: the crown and the back, not the forehead.
                const float line = q.z > 40 ? 62.f : q.z > 0 ? 30.f : -60.f; const bool scalp = p.hair != TfHairdo::Bald && q.y > line && !(ax > 66 && q.y < 20);
                Vec3 col = tone; const float front = q.z > 50 ? 1.f : 0.f;
                col = lerp(col, tone * .55f, front * bell(ax - 30, 13) * bell(q.y, 9) * .8f); col = lerp(col, beardC, front * bell(ax - 30, 17) * bell(q.y - 18, 5) * .75f);
                col = lerp(col, p.makeup ? lip : Vec3(tone.x * .75f, tone.y * .5f, tone.z * .5f), front * bell(q.y + 62, 6) * bell(ax, 20) * .7f);
                if (!woman && kBeard[(int)p.beard] > .5f && q.y < -45 && q.y > -112 && q.z > 0) col = lerp(col, beardC, .75f * kBeard[(int)p.beard]);
                v.col = scalp ? hairC * .7f : col; v.mat[0] = scalp ? 190 : 140; v.mat[3] = scalp ? 4 : 101;
            }
            v.mat[1] = 0;
        } add(hd, L.headIdx);
        c->coarse[0] = coarser(all, .031f, .023f); c->coarse[1] = coarser(all, .085f, .060f);
    }
    c->ms = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - t0).count();
    return c;
}

// ------------------------------------------------------------------ on the card ---
void StreetPeople::tend(Renderer& gfx) {
    if (!m_ready) return;
    ++m_frame; static const auto t0 = std::chrono::steady_clock::now(); m_time = std::chrono::duration<float>(std::chrono::steady_clock::now() - t0).count();
    for (int n = 0; n < kUpPerFrame; ++n) {
        std::unique_ptr<Cooked> c; { std::lock_guard<std::mutex> g(m_lock); if (m_done.empty()) break; c = std::move(m_done.front()); m_done.pop_front(); }
        m_cookMs = m_cookMs > 0 ? lerpf(m_cookMs, c->ms, .1f) : c->ms;
        auto& at = m_slots[c->look]; if (!at) { if (c->near_) { m_slots.erase(c->look); continue; } at = std::make_unique<Slot>(); at->seen = m_frame; }
        Slot& s = *at; gpu::Device* dev = gfx.device();
        if (!c->near_) {
            s.who = c->who; s.head = c->head; s.map = c->map;
            for (int k = 0; k < 2; ++k) { s.coarse[k].release(); s.coarse[k] = gfx.createSkinMesh(c->coarse[k].v, c->coarse[k].i); s.coarse[k].twoSided = true; s.bytes += c->coarse[k].v.size() * sizeof(SkinVertex) + c->coarse[k].i.size() * 4; m_bytes += c->coarse[k].v.size() * sizeof(SkinVertex) + c->coarse[k].i.size() * 4; }
            if (!s.clothCB) s.clothCB = dev->createConstantBuffer(sizeof(ClothMats)); if (!s.skinCB) s.skinCB = dev->createConstantBuffer(sizeof(c->skin));
            s.clothCB->update(&c->mats, sizeof(ClothMats)); s.skinCB->update(c->skin, sizeof(c->skin));
        }
        const int l = c->near_ ? 0 : 1; dropLevel(s, l); Up& u = s.level[l]; const Level& L = c->level;
        u.cloth.vb = dev->createBuffer(L.cloth.size() * sizeof(WardVertex), gpu::BufVertex, L.cloth.data()); u.cloth.ib = dev->createBuffer(L.clothIdx.size() * 4, gpu::BufIndex, L.clothIdx.data()); u.cloth.count = (uint32_t)L.clothIdx.size();
        if (!L.skinIdx.empty()) u.skin = gfx.createSkinMesh(L.skin, L.skinIdx); u.head = gfx.createSkinMesh(L.head, L.headIdx); u.head.twoSided = true;
        u.bytes = L.cloth.size() * sizeof(WardVertex) + (L.skin.size() + L.head.size()) * sizeof(SkinVertex) + (L.clothIdx.size() + L.skinIdx.size() + L.headIdx.size()) * 4; m_bytes += u.bytes;
        u.ready = u.cloth.vb && u.cloth.ib && u.head.vb; if (l == 0) { if (u.ready) ++m_near; s.nearAsked = false; s.nearSeen = m_frame; }
    }
    // Who has not been looked at for longest goes.
    while (m_near > kNearMost) { Slot* old = nullptr; for (auto& q : m_slots) if (q.second->level[0].ready && (!old || q.second->nearSeen < old->nearSeen)) old = q.second.get(); if (!old || old->nearSeen + 3 >= m_frame) break; dropLevel(*old, 0); }
    while ((int)m_slots.size() > kKeep) { auto old = m_slots.end(); for (auto q = m_slots.begin(); q != m_slots.end(); ++q) if (old == m_slots.end() || q->second->seen < old->second->seen) old = q; if (old == m_slots.end() || old->second->seen + 3 >= m_frame) break; drop(*old->second); m_asked.erase(old->first); m_slots.erase(old); }
}

void StreetPeople::speak(int look, float how) { auto it = m_slots.find(look); if (it != m_slots.end()) { it->second->speech = how; it->second->speechAt = m_time; } }

int StreetPeople::triangles(int look, int level) const {
    auto it = m_slots.find(look); if (it == m_slots.end()) return 0; const Slot& s = *it->second;
    if (level >= 2) return (int)s.coarse[level - 2].indexCount / 3;
    return (int)(s.level[level].cloth.count + s.level[level].skin.indexCount + s.level[level].head.indexCount) / 3;
}

bool StreetPeople::show(Renderer& gfx, Slot& s, float away, bool depthOnly) {
    const bool shadow = depthOnly && !gfx.inDepthPrepass(), rays = gfx.pass() == RenderPass::Rays;
    int l = away < kNear ? 0 : away < kMid ? 1 : away < kFar ? 2 : 3;
    if (shadow || rays) l = std::max(l + (l == 3 ? 0 : 1), 2);                   // up close a finer shadow than from afar
    if (l == 0) {
        s.nearSeen = m_frame;
        if (!s.level[0].ready) { if (!s.nearAsked) { s.nearAsked = true; ask(s.who, true); } l = 1; }
    }
    gfx.setSurface(nullptr);
    // The bones are the caller's; a big head, an old neck and a live face are put in here.
    const bool face = l < 2 && !shadow && !rays; const float stoop = saturate((s.who.person.fig.age - 62.f) / 20.f);
    if ((face || s.head != 1.f || stoop > 0) && !rays) {
        const Vec3 j(0, 1.612f, 0); const Mat4 first = matTranslate(j * -1.f) * matScale(Vec3(s.head, s.head, s.head)) * matTranslate(j + Vec3(0, -.022f, .050f) * stoop);
        FacePose f; if (face) { const float said = m_time - s.speechAt < .5f ? s.speech : 0; f = FaceMotion::idle(m_time, (uint32_t)s.who.look * 13u + s.who.salt, said); }
        gfx.amendBones(m_rig.head, first, face ? &f : nullptr);
    }
    if (l >= 2) { gfx.drawSkinned(s.coarse[l - 2], Vec3(1, 1, 1), depthOnly); return true; }
    const Up& u = s.level[l]; if (!u.ready) return false;
    gpu::Device* dev = gfx.device();
    if (u.cloth.count && gfx.bindProgram(m_cloth)) {
        const Wardrobe* w = m_lent.wardrobe[0];
        dev->setTexture(10, w->fabric(0)->srv()); dev->setTexture(11, w->fabric(1)->srv()); dev->setSampler(5, w->sampler());
        dev->setCB(9, s.clothCB); dev->setVertexBuffer(u.cloth.vb, sizeof(WardVertex)); dev->setIndexBuffer(u.cloth.ib); dev->drawIndexed(u.cloth.count);
        gfx.endProgram();
    }
    if (!depthOnly) { dev->setCB(9, s.skinCB); gfx.useSkinProgram(m_skin); }
    if (u.skin.indexCount) { gfx.setSurface(depthOnly ? nullptr : m_lent.wardrobe[s.map & 1]->skinMaps()); gfx.drawSkinned(u.skin, Vec3(1, 1, 1), depthOnly); }
    gfx.setSurface(depthOnly ? nullptr : m_lent.head[s.map]->headMaps()); gfx.drawSkinned(u.head, Vec3(1, 1, 1), depthOnly);
    gfx.setSurface(nullptr); gfx.useSkinProgram(-1);
    return true;
}

} // namespace pm
