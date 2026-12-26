// The one file of the seasons' people that knows there is a graphics card.
#include "NySeasonsLifeDraw.h"
#include "Folk.h"
#include "FolkSpeech.h"
#include "Soldier.h"
#include "../render/Renderer.h"
#include <algorithm>
#include <cmath>

namespace pm {

void NySeasonsLifeDraw::makeMovers(std::vector<std::unique_ptr<NyMover>>& out) {
    auto things = std::make_unique<NySeasonsThings>();
    auto events = std::make_unique<NyEventThings>();
    auto props = std::make_unique<FolkProps>();
    m_things = things.get(); m_events = events.get(); m_props = props.get();
    out.push_back(std::move(things));
    out.push_back(std::move(events));
    out.push_back(std::move(props));
}

// Whose clothes. A bather dresses for thirty degrees and somebody on the ice for frost,
// whatever the thermometer says; a child has to look like one, so a few numbers are tried.
int NySeasonsLifeDraw::dressed(const SeasonPerson& p) {
    TownsfolkMoment m = moment;
    if (p.dress == SeasonDress::Thick) m.degrees = std::min(m.degrees, -2.0f);
    if (p.dress == SeasonDress::Light) m.degrees = std::max(m.degrees, 27.0f);
    const uint32_t seed = p.body.seed;
    if (!p.child) return p.body.member ? town->named(p.body.member, seed) : town->grown(seed, m);
    const uint32_t key = seed * 4u + (uint32_t)p.dress;
    const auto was = m_children.find(key);
    if (was != m_children.end()) return was->second;
    if (m_children.size() > 600) m_children.clear();
    int look = -1;
    for (uint32_t k = 0; k < 40 && look < 0; ++k) {
        const int l = town->lookFor(seed * 2654435761u + 900u + k * 7919u, m);
        if (l >= 0 && town->child(l)) look = l;
    }
    return m_children[key] = look >= 0 ? look : town->grown(seed, m);
}

void NySeasonsLifeDraw::hold(const Mat4& place) {
    for (int i = 0; i < m_pose.items; ++i) m_props->add(m_pose.item[i].prop, matFromQuatPos(m_pose.item[i].rot, m_pose.item[i].pos) * place);
    for (const EventPiece& h : m_heldEvents) m_events->add(h.what, h.at * place);
    for (const SeasonPieceAt& h : m_held) m_things->add(h.what, h.at * place);
}

void NySeasonsLifeDraw::update(const SeasonScene& s, double seconds, const FolkFrustum& v) {
    m_count = 0;
    if (!m_things) return;
    m_things->clear(); m_props->clear();
    m_events->show(s.pieces);
    for (const SeasonPieceAt& p : s.things) m_things->add(p.what, p.at);
    const float sideX = std::sqrt(1.0f + sq(v.tanHalf * v.aspect)), sideY = std::sqrt(1.0f + sq(v.tanHalf));
    m_order.clear();
    for (size_t i = 0; i < s.people.size(); ++i) {
        const Vec3 d = s.people[i].body.pos + Vec3(0, .95f, 0) - v.eye;
        const float away = length(d), z = dot(d, v.fwd), r = 1.6f;             // with a flag over the head
        if (away > reach) continue;
        const bool out_ =
            z < -r || std::fabs(dot(d, v.right)) > z * v.tanHalf * v.aspect + r * sideX || std::fabs(dot(d, v.up)) > z * v.tanHalf + r * sideY;
        if (out_ && away > 13.0f) continue;                                    // near ones still throw a shadow into it
        m_order.push_back({ away, (int)i });
    }
    std::sort(m_order.begin(), m_order.end());
    if ((int)m_order.size() > cap) m_order.resize((size_t)cap);
    if (m_shown.size() < m_order.size()) m_shown.resize(m_order.size());
    for (const auto& o : m_order) {
        const SeasonPerson& p = s.people[(size_t)o.second];
        Shown& b = m_shown[m_count++];
        b.away = o.first;
        b.look = (int)(p.body.seed >> 3 & 1023u);
        b.town = town ? dressed(p) : -1;
        b.place = matFromQuatPos(Quat::rotY(p.body.yaw), p.body.pos);
        seasonPose(p, seconds, m_pose, m_heldEvents, m_held);
        b.says = p.pose == SeasonPose::Sing ? .8f : p.pose == SeasonPose::None ? eventSays(p.body, seconds) : 0.0f;
        b.bones.resize((size_t)m_mesh.skel.skinCount());      // no sockets: with them the fingers are not placed
        folkBones(m_pose, m_mesh, b.place, b.bones.data());
        // A cup is nothing at forty-five metres; a dragon's pole, a flag and a cape are.
        if (o.first < 45.0f || p.pose == SeasonPose::Pole || p.pose == SeasonPose::WaveUp || p.pose == SeasonPose::HoldUp ||
            p.cloak != SeasonThing::Count)
            hold(b.place);
    }
}

void NySeasonsLifeDraw::faces(std::vector<FolkFace>& out) const {
    for (size_t i = 0; i < m_count; ++i) if (const Shown& b = m_shown[i]; b.town >= 0 && b.away < 14.0f) out.push_back({ transformPoint(b.place, Vec3(0, 1.6f, 0)), b.town, b.says });
}

void NySeasonsLifeDraw::rider(const SeasonRide& r, double seconds, const HumanRig& rig, std::vector<Mat4>& bones) {
    if (!r.on || !m_things) return;
    SeasonPerson p = r.body;
    p.body.pos = r.pos; p.body.yaw = r.yaw;
    const Mat4 place = matFromQuatPos(Quat::rotY(r.yaw), r.pos);
    seasonPose(p, seconds, m_pose, m_heldEvents, m_held);
    bones.resize((size_t)rig.skel.skinCount());
    folkBones(m_pose, rig, place, bones.data());
    hold(place);
}

void NySeasonsLifeDraw::draw(Renderer& gfx, const Soldier* people, bool shadowPass, bool shadowMap) const {
    for (size_t i = 0; i < m_count; ++i) {
        const Shown& b = m_shown[i];
        if (shadowMap && b.away > 13.0f) continue;
        if (b.town >= 0) { gfx.setBones(b.bones.data(), (int)b.bones.size()); town->draw(gfx, b.town, b.away, shadowPass); continue; }
        const Soldier& body = people[b.look & 1];
        if (!body.valid()) continue;
        gfx.setBones(b.bones.data(), (int)b.bones.size());
        body.drawPedestrian(gfx, b.away, shadowPass, (b.look * 7 + 3) % Soldier::kPedestrianLooks, (b.look * 5 + 1) % Soldier::kPedestrianLooks);
    }
}

void NySeasonsLifeDraw::particles(const SeasonScene& s, std::vector<ParticleVertex>& out) const {
    for (const EventPuff& p : s.puffs) {
        ParticleVertex v;
        v.pos = p.pos; v.vel = p.vel * .03f; v.size = p.size; v.alpha = p.alpha; v.rnd = p.rnd;
        v.kind = p.wet ? 5.0f : 3.0f;
        out.push_back(v);
    }
}

} // namespace pm
