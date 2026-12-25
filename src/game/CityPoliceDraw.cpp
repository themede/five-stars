// The one file of the services that knows there is a graphics card. See CityPoliceDraw.h.
#include "CityPoliceDraw.h"
#include "Folk.h"
#include "Soldier.h"
#include "../render/Renderer.h"
#include <algorithm>
#include <cmath>

namespace pm {

void CityPoliceDraw::makeMovers(std::vector<std::unique_ptr<NyMover>>& out) {
    auto add = [&](auto made, auto& mine) { mine = made.get(); out.push_back(std::move(made)); };
    add(std::make_unique<PoliceThings>(), m_things);
    add(std::make_unique<PoliceStable>(), m_stable);
    add(std::make_unique<PoliceHangar>(), m_hangar);
    add(std::make_unique<NyEventThings>(), m_events);
    add(std::make_unique<FolkProps>(), m_props);
}

void CityPoliceDraw::update(const CityPolice& police, double seconds, const FolkFrustum& v) {
    m_count = 0;
    if (!m_things) return;
    m_things->clear(); m_stable->clear(); m_events->clear(); m_props->clear();
    for (const PolicePieceAt& p : police.pieces()) m_things->add(p.what, p.at);
    for (const PoliceMount& h : police.mounts()) if (lengthXZ(h.pos - v.eye) < 170.0f) m_stable->add(h, seconds);
    m_hangar->show(police.copter(), seconds);

    const float sideX = std::sqrt(1.0f + sq(v.tanHalf * v.aspect)), sideY = std::sqrt(1.0f + sq(v.tanHalf));
    const std::vector<PoliceFigure>& all = police.figures();
    m_order.clear();
    for (size_t i = 0; i < all.size(); ++i) {
        const Vec3 d = all[i].body.pos + Vec3(0, all[i].mounted ? 1.7f : .95f, 0) - v.eye;
        const float away = length(d), z = dot(d, v.fwd), r = 1.5f;
        if (away > reach) continue;
        const bool out_ = z < -r || std::fabs(dot(d, v.right)) > z * v.tanHalf * v.aspect + r * sideX || std::fabs(dot(d, v.up)) > z * v.tanHalf + r * sideY;
        if (out_ && away > 13.0f) continue;                                    // near ones still throw a shadow into it
        m_order.push_back({ away, (int)i });
    }
    std::sort(m_order.begin(), m_order.end());
    if ((int)m_order.size() > cap) m_order.resize((size_t)cap);
    if (m_shown.size() < m_order.size()) m_shown.resize(m_order.size());
    for (const auto& o : m_order) {
        const PoliceFigure& f = all[(size_t)o.second];
        Shown& b = m_shown[m_count++];
        b.away = o.first; b.woman = f.woman; b.outfit = f.outfit; b.skin = f.skin; b.flinch = f.flinch;
        const Mat4 place = matFromQuatPos(Quat::rotY(f.body.yaw), f.body.pos);
        policePose(f, seconds, m_pose, m_held, m_dress);
        b.bones.resize((size_t)m_mesh.skel.skinCount());      // no sockets: with them the fingers are not placed
        folkBones(m_pose, m_mesh, place, b.bones.data());
        for (const PolicePieceAt& p : m_dress) {
            // A button is nothing at thirty metres; a helmet, a vest and a stretcher are.
            if (o.first > m_things->models[(size_t)p.what].part.range) continue;
            m_things->add(p.what, p.at * place);
        }
        if (o.first > 45.0f) continue;
        for (int i = 0; i < m_pose.items; ++i) m_props->add(m_pose.item[i].prop, matFromQuatPos(m_pose.item[i].rot, m_pose.item[i].pos) * place);
        for (const EventPiece& h : m_held) m_events->add(h.what, h.at * place);
    }
}

void CityPoliceDraw::draw(Renderer& gfx, const Soldier* people, bool shadowPass, bool shadowMap) const {
    for (size_t i = 0; i < m_count; ++i) {
        const Shown& b = m_shown[i];
        if (shadowMap && b.away > 13.0f) continue;
        const Soldier& body = people[b.woman & 1];
        if (!body.valid()) continue;
        gfx.setBones(b.bones.data(), (int)b.bones.size());
        body.drawPedestrian(gfx, b.away, shadowPass, b.outfit % Soldier::kPedestrianLooks, b.skin % Soldier::kPedestrianLooks, b.flinch);
    }
}

} // namespace pm
