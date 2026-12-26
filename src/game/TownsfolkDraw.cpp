// The one file of the townsfolk that talks to the graphics card.
#include "Townsfolk.h"
#include <algorithm>

namespace pm {

namespace {
constexpr int kFineMost = 56;                 // so many people at most have their finest mesh up
constexpr int kFinePerFrame = 2;              // and so many get it in one frame
size_t bytesOf(const tfolk::TfMesh::Part& p) { return p.v.size() * sizeof(SkinVertex) + p.idx.size() * sizeof(uint32_t); }
} // namespace

bool Townsfolk::init(Renderer& gfx) {
    release();
    m_up.resize(m_models.size());
    for (size_t i = 0; i < m_models.size(); ++i) {
        for (int l = 1; l < 3; ++l) for (int k = 0; k < 2; ++k) {
            const tfolk::TfMesh::Part& p = m_models[i].mesh[l].part[k];
            m_up[i].part[l][k] = gfx.createSkinMesh(p.v, p.idx);
            m_bytes += bytesOf(p);
        }
        // Shadows and far depth do not care for colour: both parts in one.
        std::vector<SkinVertex> v = m_models[i].mesh[2].part[0].v;
        std::vector<uint32_t> idx = m_models[i].mesh[2].part[0].idx;
        const uint32_t base = (uint32_t)v.size();
        const tfolk::TfMesh::Part& d = m_models[i].mesh[2].part[1];
        v.insert(v.end(), d.v.begin(), d.v.end());
        for (uint32_t n : d.idx) idx.push_back(n + base);
        m_up[i].depth = gfx.createSkinMesh(v, idx);
        m_bytes += v.size() * sizeof(SkinVertex) + idx.size() * sizeof(uint32_t);
        if (!m_up[i].depth.vb) { release(); return false; }
    }
    return !m_up.empty();
}

bool Townsfolk::dress(Renderer& gfx, const HumanRig& rig, const StreetPeople::Lent& lent, std::string& error) {
    m_street = std::make_unique<StreetPeople>();
    if (m_street->load(gfx, rig, lent, error)) return true;
    m_street.reset();
    return false;
}

street::Who Townsfolk::whoIs(int look) const {
    const Model& m = m_models[(size_t)modelOf(look)];
    street::Who w;
    w.look = look; w.salt = (uint32_t)faceOf(look) * 977u + (uint32_t)m.member * 31u;
    w.person = m_cast[(size_t)m.member].who;
    w.wear = m_cast[(size_t)m.member].wear[m.dress];
    (w.wear.over != tfolk::TfOver::None ? w.wear.cOver : w.wear.cTop) = tintOf(look);
    return w;
}

void Townsfolk::release() {
    m_street.reset();
    for (Up& u : m_up) { for (auto& l : u.part) for (GpuMesh& m : l) m.release(); u.depth.release(); }
    m_up.clear(); m_wanted.clear();
    m_fine = 0; m_bytes = 0;
}

void Townsfolk::tend(Renderer& gfx) {
    ++m_frame;
    if (m_street) m_street->tend(gfx);
    int brought = 0;
    for (int w : m_wanted) {
        Up& u = m_up[(size_t)w];
        if (u.fine) continue;
        if (brought++ >= kFinePerFrame) break;
        if (m_fine >= kFineMost) {
            // Whoever has not been looked at for longest gives theirs back.
            Up* old = nullptr;
            for (Up& o : m_up) if (o.fine && (!old || o.seen < old->seen)) old = &o;
            if (!old || old->seen + 2 >= m_frame) break;                     // all of them are being looked at
            for (int k = 0; k < 2; ++k) old->part[0][k].release();
            old->fine = false; --m_fine;
        }
        for (int k = 0; k < 2; ++k) { const tfolk::TfMesh::Part& p = m_models[(size_t)w].mesh[0].part[k]; u.part[0][k] = gfx.createSkinMesh(p.v, p.idx); }
        u.fine = true; u.seen = m_frame; ++m_fine;
    }
    m_wanted.clear();
}

void Townsfolk::draw(Renderer& gfx, int look, float away, bool depthOnly) const {
    if (m_up.empty()) return;
    if (m_street && !oldLook && m_street->draw(gfx, look, away, depthOnly, [&] { return whoIs(look); })) return;
    const int id = modelOf(look);
    const Up& u = m_up[(size_t)id];
    // Prepass and picture take the same mesh; which are up changes only in tend(), between frames.
    const bool shadow = depthOnly && !gfx.inDepthPrepass();
    int l = levelFor(away, shadow);
    gfx.setSurface(nullptr);
    if (l == 0) {
        u.seen = m_frame;
        if (!u.fine) { if (m_wanted.size() < 32) m_wanted.push_back(id); l = 1; }
    }
    if (depthOnly && l == 2) { gfx.drawSkinned(u.depth, Vec3(1, 1, 1), true); return; }
    gfx.drawSkinned(u.part[l][0], Vec3(1, 1, 1), depthOnly);
    gfx.drawSkinned(u.part[l][1], depthOnly ? Vec3(1, 1, 1) : tintOf(look), depthOnly);
}

} // namespace pm
