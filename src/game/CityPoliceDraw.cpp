// The one file of the services that knows there is a graphics card. See CityPoliceDraw.h.
#include "CityPoliceDraw.h"
#include "Folk.h"
#include "FolkSpeech.h"
#include "Soldier.h"
#include "../render/Renderer.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace pm {

void CityPoliceDraw::makeMovers(std::vector<std::unique_ptr<NyMover>>& out) {
    auto add = [&](auto made, auto& mine) { mine = made.get(); out.push_back(std::move(made)); };
    add(std::make_unique<PoliceThings>(), m_things);
    add(std::make_unique<PoliceStable>(), m_stable);
    add(std::make_unique<PoliceHangar>(), m_hangar);
    add(std::make_unique<NyEventThings>(), m_events);
    add(std::make_unique<FolkProps>(), m_props);
}

const char* CityPoliceDraw::memberOf(PoliceWear wear, bool woman, uint32_t seed) {
    const uint32_t k = folk::mix(seed, 0xC09u) >> 7;
    switch (wear) {
    case PoliceWear::Officer: case PoliceWear::OfficerVest: {
        static const char* const men[] = { "an officer", "a heavy officer", "an officer from the Heights", "an officer of few words" };
        static const char* const women[] = { "an officer with a bun", "a tall officer", "an officer on her first day" };
        return woman ? women[k % 3u] : men[k % 4u];
    }
    case PoliceWear::Sergeant:  return woman ? "a sergeant of long standing" : "a sergeant";
    case PoliceWear::Rider:     return woman ? "a mounted officer too" : "a mounted officer";
    case PoliceWear::Warden:    return woman ? "a warden with a book of tickets" : "a warden";
    case PoliceWear::Tow:       return "of the tow crew";
    case PoliceWear::Medic:     return woman ? "a medic on nights" : "a medic";
    case PoliceWear::Fireman: case PoliceWear::FireChief: return woman ? "a firefighter with a braid" : k & 1u ? "a firefighter" : "a firefighter of the second truck";
    default: return nullptr;
    }
}

bool CityPoliceDraw::hangs(PoliceThing what, const char* member, Mat4& fit) {
    // PoliceWear is cut for the old bodies. How much wider than that everybody of the cast is in their
    // clothes, measured on the cooked cloth (a belt a little more: a linen shirt stands further out than the other); the badge and the microphone go forward or back, in metres.
    struct Fit { const char* who; float belt, vest, up, low, leg, badge, radio; };
    static const Fit kFits[] = {
        { "a heavy officer", 1.32f, 1.23f, 1.00f, 1.00f, 1.00f, 0.016f, 0.024f },
        { "an officer from the Heights", 1.14f, 1.10f, 1.00f, 1.00f, 1.00f, -0.007f, 0.001f },
        { "an officer", 1.25f, 1.16f, 1.00f, 1.00f, 1.00f, 0.015f, 0.009f },
        { "an officer of few words", 1.24f, 1.13f, 1.00f, 1.00f, 1.00f, -0.000f, 0.008f },
        { "a tall officer", 1.20f, 1.13f, 1.00f, 1.00f, 1.00f, -0.010f, 0.012f },
        { "an officer on her first day", 1.15f, 1.07f, 1.00f, 1.00f, 1.00f, -0.019f, 0.003f },
        { "an officer with a bun", 1.15f, 1.07f, 1.00f, 1.00f, 1.00f, -0.019f, 0.003f },
        { "a sergeant", 1.28f, 1.18f, 1.30f, 1.00f, 1.00f, 0.018f, 0.012f },
        { "a sergeant of long standing", 1.19f, 1.12f, 1.07f, 1.00f, 1.00f, -0.010f, 0.015f },
        { "a mounted officer", 1.15f, 1.00f, 1.00f, 1.00f, 0.95f, -0.006f, 0.002f },
        { "a mounted officer too", 1.13f, 1.00f, 1.00f, 1.00f, 0.95f, -0.020f, 0.000f },
        { "a warden", 1.28f, 1.18f, 1.00f, 1.00f, 1.00f, 0.000f, 0.000f },
        { "a warden with a book of tickets", 1.20f, 1.12f, 1.00f, 1.00f, 1.00f, 0.000f, 0.000f },
        { "of the tow crew", 1.00f, 1.26f, 1.00f, 1.00f, 1.00f, 0.000f, 0.000f },
        { "a medic", 1.00f, 1.11f, 1.00f, 0.00f, 0.98f, 0.000f, 0.000f },
        { "a medic on nights", 1.00f, 1.11f, 1.00f, 0.00f, 1.00f, 0.000f, 0.000f },
        { "a firefighter", 1.03f, 1.18f, 1.15f, 1.16f, 1.02f, 0.000f, 0.000f },
        { "a firefighter of the second truck", 1.02f, 1.18f, 1.16f, 1.19f, 1.00f, 0.000f, 0.000f },
        { "a firefighter with a braid", 1.01f, 1.14f, 1.05f, 0.90f, 0.98f, 0.000f, 0.000f },
    };
    fit = Mat4::identity();
    const Fit* f = nullptr;
    if (member) for (const Fit& k : kFits) if (!std::strcmp(k.who, member)) f = &k;
    auto wider = [&](float k) { fit = matScale(Vec3(k, 1.0f, k)); };
    if (f) switch (what) {
    case PoliceThing::Belt: case PoliceThing::CoatSkirt: wider(f->belt); break;
    case PoliceThing::VestHi: case PoliceThing::VestBlue: case PoliceThing::VestMedic: case PoliceThing::CoatFront: wider(f->vest); break;
    case PoliceThing::StripeUp: case PoliceThing::Chevron: wider(f->up); break;
    case PoliceThing::StripeLow: if (f->low <= 0.0f) return false; wider(f->low); break;      // none on a bare arm
    case PoliceThing::LegStripe: wider(f->leg); break;
    case PoliceThing::Badge:    fit = matTranslate(Vec3(0, 0, f->badge)); break;
    case PoliceThing::RadioMic: fit = matTranslate(Vec3(0, 0, f->radio)); break;
    default: break;
    }
    switch (what) {
    // Sewn or shod: TfHat::Peaked, TfHat::Beanie, their boots; the coat is a jacket with sleeves.
    case PoliceThing::Cap: case PoliceThing::CapWhite: case PoliceThing::WardenCap: case PoliceThing::KnitCap: case PoliceThing::Boot: case PoliceThing::Toecap: return false;
    default: return true;
    }
}

void CityPoliceDraw::update(const CityPolice& police, double seconds, const FolkFrustum& v) {
    m_count = 0;
    if (!m_things) return;
    const bool real = folkReal(town) != nullptr;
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
        b.town = -1; b.says = 0.0f;
        if (real) {
            const char* name = memberOf(f.wear, f.woman != 0, f.body.seed);
            if (!name) name = f.body.member;
            b.town = name ? town->named(name, f.body.seed) : town->grown(f.body.seed, moment, f.woman & 1);
            b.says = f.does == PoliceDo::Radio ? .5f : f.does == PoliceDo::Halt || f.does == PoliceDo::Stunner ? .8f : f.does == PoliceDo::Nothing ? eventSays(f.body, seconds) : 0.0f;
        }
        const Mat4 place = matFromQuatPos(Quat::rotY(f.body.yaw), f.body.pos);
        policePose(f, seconds, m_pose, m_held, m_dress);
        b.bones.resize((size_t)m_mesh.skel.skinCount());      // no sockets: with them the fingers are not placed
        folkBones(m_pose, m_mesh, place, b.bones.data());
        b.head = transformPoint(place, m_pose.joint(folkRig().head));
        Mat4 fit;
        for (const PolicePieceAt& p : m_dress) {
            if (real && !hangs(p.what, b.town >= 0 ? town->memberOf(b.town).name : nullptr, fit)) continue;
            // A button is nothing at thirty metres; a helmet, a vest and a stretcher are.
            if (o.first > m_things->models[(size_t)p.what].part.range) continue;
            m_things->add(p.what, real ? fit * p.at * place : p.at * place);
        }
        if (o.first > 45.0f) continue;
        for (int i = 0; i < m_pose.items; ++i) m_props->add(m_pose.item[i].prop, matFromQuatPos(m_pose.item[i].rot, m_pose.item[i].pos) * place);
        for (const EventPiece& h : m_held) m_events->add(h.what, h.at * place);
    }
}

void CityPoliceDraw::faces(std::vector<FolkFace>& out) const {
    for (size_t i = 0; i < m_count; ++i) if (const Shown& b = m_shown[i]; b.town >= 0 && b.away < 14.0f) out.push_back({ b.head, b.town, b.says });
}

void CityPoliceDraw::draw(Renderer& gfx, const Soldier* people, bool shadowPass, bool shadowMap) const {
    for (size_t i = 0; i < m_count; ++i) {
        const Shown& b = m_shown[i];
        if (shadowMap && b.away > 13.0f) continue;
        if (b.town >= 0) { gfx.setBones(b.bones.data(), (int)b.bones.size()); town->draw(gfx, b.town, b.away, shadowPass); continue; }
        const Soldier& body = people[b.woman & 1];
        if (!body.valid()) continue;
        gfx.setBones(b.bones.data(), (int)b.bones.size());
        body.drawPedestrian(gfx, b.away, shadowPass, b.outfit % Soldier::kPedestrianLooks, b.skin % Soldier::kPedestrianLooks);
    }
}

} // namespace pm
