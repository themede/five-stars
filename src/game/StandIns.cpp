#include "StandIns.h"
#include "Character.h"
#include "Soldier.h"
#include "../render/Renderer.h"

namespace pm {

void StandIns::init(const HumanRig& mesh) {
    m_mesh = &mesh;
    m_body.resize(kBodies);              // before anything points into it
    const float height[kBodies] = { 1.78f, 1.64f, 1.86f, 1.70f };
    CharacterState still;
    for (int i = 0; i < kBodies; ++i) {
        Body& b = m_body[(size_t)i];
        b.rig.build(height[i]);
        b.loco.init(&b.rig);
        b.loco.cfg.toeOutAngle += 0.05f * (float)(i - 1);
        b.loco.setGroundY(0.0f);
        b.loco.reset(still);
        b.pose.init(b.rig.skel);
        for (int k = 0; k < 30 + 37 * i; ++k) b.loco.update(still, 1.0f / 30.0f, b.pose);    // out of step with each other
    }
    update(1.0f / 60.0f);
}

void StandIns::update(float dt) {
    if (!m_mesh) return;
    const CharacterState still;
    for (Body& b : m_body) {
        b.loco.update(still, dt, b.pose);
        b.pose.skinningMatrices(m_mesh->skel, b.rig.scale / std::max(m_mesh->scale, 0.01f), b.bones);
    }
}

void StandIns::draw(Renderer& gfx, const std::vector<StandIn>& who, const Soldier* people, const Vec3& eye,
                    bool shadowPass, bool shadowMap, float reach) const {
    std::vector<Mat4> bones;
    for (const StandIn& p : who) {
        const float d = length(p.pos + Vec3(0, 0.9f, 0) - eye);
        if (d > (shadowMap ? 12.0f : reach) || m_body.empty()) continue;
        const int look = std::abs(p.look);
        const Body& b = m_body[(size_t)(look % kBodies)];
        const Mat4 place = matFromQuatPos(Quat::rotY(p.yaw), p.pos);
        bones.resize(b.bones.size());
        for (size_t i = 0; i < bones.size(); ++i) bones[i] = b.bones[i] * place;
        if (town) { gfx.setBones(bones.data(), (int)bones.size()); town->draw(gfx, town->grown((uint32_t)look * 2654435761u + 77u, moment, look & 1), d, shadowPass); continue; }
        const Soldier& person = people[look & 1];
        if (!person.valid()) continue;
        gfx.setBones(bones.data(), (int)bones.size());
        person.drawPedestrian(gfx, d, shadowPass, (look * 7 + 3) % Soldier::kPedestrianLooks, (look * 5 + 1) % Soldier::kPedestrianLooks, 0.0f);
    }
}

} // namespace pm
