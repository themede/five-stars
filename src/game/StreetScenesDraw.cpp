// The one file of the scenes that knows there is a graphics card.
#include "StreetScenesDraw.h"
#include "Folk.h"
#include "FolkSpeech.h"
#include "Soldier.h"
#include "../render/Renderer.h"
#include <algorithm>
#include <cmath>

namespace pm {

void StreetScenesDraw::makeMovers(std::vector<std::unique_ptr<NyMover>>& out) {
    auto things = std::make_unique<NyScenesThings>();
    auto props = std::make_unique<FolkProps>();
    m_things = things.get(); m_props = props.get();
    out.push_back(std::move(things));
    out.push_back(std::move(props));
}

// A child has to look like one: the first of a few tries that is, remembered.
int StreetScenesDraw::dressed(const SceneActor& a) {
    if (a.scale > .88f) return town->grown(a.seed, moment);
    const auto was = m_children.find(a.seed);
    if (was != m_children.end()) return was->second;
    if (m_children.size() > 300) m_children.clear();
    int look = -1;
    for (uint32_t k = 0; k < 40 && look < 0; ++k) { const int l = town->lookFor(a.seed * 2654435761u + 900u + k * 7919u, moment); if (l >= 0 && town->child(l)) look = l; }
    return m_children[a.seed] = look >= 0 ? look : town->grown(a.seed, moment);
}

void StreetScenesDraw::update(const StreetScenes& s, double seconds, const FolkFrustum& v) {
    m_count = 0;
    if (!m_things) return;
    m_things->show(s.things());
    m_props->clear();
    const float sideX = std::sqrt(1.0f + sq(v.tanHalf * v.aspect)), sideY = std::sqrt(1.0f + sq(v.tanHalf));
    m_order.clear();
    for (const auto& w : s.shows()) for (const std::vector<SceneActor>* all : { &w->cast, &w->gone }) for (const SceneActor& a : *all) {
        if (!a.here) continue;
        const Vec3 d = a.pos + Vec3(0, .95f, 0) - v.eye;
        const float away = length(d), z = dot(d, v.fwd), r = 1.5f;             // with a pole over the head
        if (away > reach) continue;
        const bool out_ = z < -r || std::fabs(dot(d, v.right)) > z * v.tanHalf * v.aspect + r * sideX || std::fabs(dot(d, v.up)) > z * v.tanHalf + r * sideY;
        if (out_ && away > 13.0f) continue;                                    // near ones still throw a shadow into it
        m_order.push_back({ away, &a, w->site });
    }
    std::sort(m_order.begin(), m_order.end(), [](const Seen& a, const Seen& b) { return a.away < b.away; });
    if ((int)m_order.size() > cap) m_order.resize((size_t)cap);
    if (m_shown.size() < m_order.size()) m_shown.resize(m_order.size());
    for (const Seen& o : m_order) {
        const SceneActor& a = *o.who;
        Shown& b = m_shown[m_count++];
        b.away = o.away;
        b.look = (int)(a.seed >> 3 & 1023u);
        b.town = town ? dressed(a) : -1;
        b.place = matFromQuatPos(Quat::rotY(a.yaw), a.pos);
        scenePose(a, s.sites()[(size_t)o.site], seconds, m_pose, m_held);
        b.says = 0.0f;
        if (a.posed == ScenePose::Act) {
            FolkWho who; who.seed = a.seed; who.pair = a.pair; who.role = a.role;
            if (a.speed < .2f) b.says = folkSays(a.act, (float)std::fmod(seconds, 7200.0) + 10.0f * folk::unit(a.pair ? a.pair : a.seed, 77), who);
        } else if (a.posed == ScenePose::Quarrel || a.posed == ScenePose::Preach || a.posed == ScenePose::Sing || a.posed == ScenePose::HoldMic) b.says = .85f;
        else if (a.posed == ScenePose::Cheer || a.posed == ScenePose::Laugh) b.says = .6f;
        b.bones.resize((size_t)m_mesh.skel.skinCount());      // no sockets: with them the fingers are not placed
        folkBones(m_pose, m_mesh, b.place, b.bones.data());
        if (o.away > 45.0f) continue;                                          // a cup is nothing at that distance
        for (int i = 0; i < m_pose.items; ++i) m_props->add(m_pose.item[i].prop, matFromQuatPos(m_pose.item[i].rot, m_pose.item[i].pos) * b.place);
        for (const SceneHeld& h : m_held) m_things->add(h.what, h.at * b.place);
    }
}

void StreetScenesDraw::faces(std::vector<FolkFace>& out) const {
    for (size_t i = 0; i < m_count; ++i) if (const Shown& b = m_shown[i]; b.town >= 0 && b.away < 14.0f) out.push_back({ transformPoint(b.place, Vec3(0, 1.6f, 0)), b.town, b.says });
}

void StreetScenesDraw::draw(Renderer& gfx, const Soldier* people, bool shadowPass, bool shadowMap) const {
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

void StreetScenesDraw::particles(const StreetScenes& s, std::vector<ParticleVertex>& out) const {
    for (const EventPuff& p : s.puffs()) {
        ParticleVertex v;
        v.pos = p.pos; v.vel = p.vel * .03f; v.size = p.size; v.alpha = p.alpha; v.rnd = p.rnd;
        v.kind = p.wet ? 5.0f : 3.0f;
        out.push_back(v);
    }
}

} // namespace pm
