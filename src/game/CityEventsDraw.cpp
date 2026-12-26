// The one file of the events that knows there is a graphics card.
#include "CityEventsDraw.h"
#include "CityEventsStage.h"
#include "Folk.h"
#include "FolkSpeech.h"
#include "Soldier.h"
#include "../render/Renderer.h"
#include <algorithm>
#include <cmath>

namespace pm {

EventWagons::EventWagons() {
    static const struct { WagonKind kind; int look; } used[] = {
        { WagonKind::BoxLorry, 1 }, { WagonKind::BoxLorry, 2 }, { WagonKind::BoxLorry, 3 }, { WagonKind::FoodTruck, 1 }, { WagonKind::Flatbed, 0 },
        { WagonKind::Flatbed, 1 }, { WagonKind::FireEngine, 0 }, { WagonKind::FireEngine, 1 }, { WagonKind::PoliceCar, 0 }, { WagonKind::Carriage, 0 } };
    for (const auto& u : used) {
        WagonModel m = makeWagon(u.kind, u.look);
        Set s{ u.kind, u.look, models.size(), {} };
        for (WagonPiece& p : m.pieces) {
            NyModel one;
            one.part = std::move(p.part);
            one.part.range = p.always ? 260.0f : 90.0f;
            models.push_back(std::move(one));
            p.part = NyPart();
            s.pieces.push_back(std::move(p));
        }
        m_sets.push_back(std::move(s));
    }
}
void EventWagons::show(const std::vector<EventWagon>& all, const Vec3& eye, const WagonSomeone& someone) {
    for (NyModel& m : models) m.at.clear();
    for (const EventWagon& w : all)
        for (const Set& s : m_sets)
            if (s.kind == w.kind && s.look == w.look) {
                std::vector<const WagonPiece*> of;
                for (const WagonPiece& p : s.pieces) of.push_back(&p);
                const uint32_t seed = folk::mix((uint32_t)(int)std::floor(w.state.pos.x) * 31u + (uint32_t)(int)std::floor(w.state.pos.z), (uint32_t)w.kind);
                poseWagonWith(of, w.state, w.kind, w.look, w.state.spin == 0.0f ? seed : (uint32_t)w.kind * 77u + (uint32_t)w.look, length(w.state.pos - eye), someone,
                              [&](size_t i, const std::vector<Mat4>& at) { std::vector<Mat4>& to = models[s.first + i].at; to.insert(to.end(), at.begin(), at.end()); });
            }
}

void CityEventsDraw::faces(std::vector<FolkFace>& out) const {
    for (size_t i = 0; i < m_count; ++i) if (const Shown& b = m_shown[i]; b.town >= 0 && b.away < 14.0f) out.push_back({ transformPoint(b.place, Vec3(0, 1.6f, 0)), b.town, b.says });
}
void CityEventsDraw::init(const HumanRig& mesh) { m_mesh = mesh; }

void CityEventsDraw::makeMovers(std::vector<std::unique_ptr<NyMover>>& out) {
    auto things = std::make_unique<NyEventThings>();
    auto wagons = std::make_unique<EventWagons>();
    auto props = std::make_unique<FolkProps>();
    m_things = things.get(); m_wagons = wagons.get(); m_props = props.get();
    out.push_back(std::move(things));
    out.push_back(std::move(wagons));
    out.push_back(std::move(props));
}

void CityEventsDraw::update(const EventScene& s, double seconds, const FolkFrustum& v, const std::vector<EventPerson>* more) {
    m_count = 0;
    if (!m_things) return;
    m_things->show(s.things);
    m_wagons->show(s.wagons, v.eye, someone);
    m_props->clear();
    const float sideX = std::sqrt(1.0f + sq(v.tanHalf * v.aspect)), sideY = std::sqrt(1.0f + sq(v.tanHalf));
    m_order.clear();
    const size_t own = s.people.size(), all = own + (more ? more->size() : 0);
    auto who = [&](size_t i) -> const EventPerson& { return i < own ? s.people[i] : (*more)[i - own]; };
    for (size_t i = 0; i < all; ++i) {
        const Vec3 d = who(i).pos + Vec3(0, .95f, 0) - v.eye;
        const float away = length(d), z = dot(d, v.fwd), r = 1.6f;            // with a board over the head
        if (away > reach) continue;
        const bool out_ = z < -r || std::fabs(dot(d, v.right)) > z * v.tanHalf * v.aspect + r * sideX || std::fabs(dot(d, v.up)) > z * v.tanHalf + r * sideY;
        if (out_ && away > 13.0f) continue;                                    // near ones still throw a shadow into it
        m_order.push_back({ away, (int)i });
    }
    std::sort(m_order.begin(), m_order.end());
    if ((int)m_order.size() > cap) m_order.resize((size_t)cap);
    if (m_shown.size() < m_order.size()) m_shown.resize(m_order.size());
    for (const auto& o : m_order) {
        const EventPerson& p = who((size_t)o.second);
        Shown& b = m_shown[m_count++];
        b.away = o.first;
        b.look = (int)(p.seed >> 3 & 1023u);
        b.town = !town ? -1 : p.member ? town->named(p.member, p.seed) : town->grown(p.seed, moment);
        b.place = matFromQuatPos(Quat::rotY(p.yaw), p.pos);
        eventPose(p, seconds, m_pose, m_held);
        b.says = eventSays(p, seconds);
        b.bones.resize((size_t)m_mesh.skel.skinCount());      // no sockets: with them the fingers are not placed
        folkBones(m_pose, m_mesh, b.place, b.bones.data());
        if (o.first > 45.0f) continue;                                         // a cup is nothing at that distance
        for (int i = 0; i < m_pose.items; ++i) m_props->add(m_pose.item[i].prop, matFromQuatPos(m_pose.item[i].rot, m_pose.item[i].pos) * b.place);
        for (const EventPiece& h : m_held) m_things->add(h.what, h.at * b.place);
    }
    // Boards and drums are read from further off than cups.
    for (const auto& o : m_order) {
        if (o.first <= 45.0f) continue;
        const EventPerson& p = who((size_t)o.second);
        if (p.pose != EventPose::Sign && p.pose != EventPose::BassDrum) continue;
        eventPose(p, seconds, m_pose, m_held);
        for (const EventPiece& h : m_held) m_things->add(h.what, h.at * matFromQuatPos(Quat::rotY(p.yaw), p.pos));
    }
}

void CityEventsDraw::draw(Renderer& gfx, const Soldier* people, bool shadowPass, bool shadowMap) const {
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

void CityEventsDraw::particles(const EventScene& s, std::vector<ParticleVertex>& out) const {
    for (const EventPuff& p : s.puffs) {
        ParticleVertex v;
        v.pos = p.pos; v.vel = p.vel * .03f; v.size = p.size; v.alpha = p.alpha; v.rnd = p.rnd;
        v.kind = p.wet ? 5.0f : 3.0f;
        out.push_back(v);
    }
}

} // namespace pm
