// =============================================================================
//  CrowdFall.h - the physical fall of the people nearby.
//
//  One of these per actor, behind Knockdown::setFallBody. It costs two poses
//  until the first fall near the eye; then the sixteen parts and the skills are
//  made and kept. How many may fall at once is BodyWorld's company (16, 60 m):
//  whoever comes after them has Knockdown's pendulum from the first frame to
//  the last, nobody changes over on the way down.
//
//      crowd.setFallBodies(CrowdFall::make, &bodyWorld);       // after crowd.init()
//
//  The crowd must not move its actors afterwards (it never does after init).
// =============================================================================
#pragma once
#include <memory>
#include "../body/BodyPerson.h"
#include "../body/BodyWorld.h"
#include "Crowd.h"

namespace pm {

class CrowdFall final : public FallBody {
public:
    CrowdFall(BodyWorld& w, Actor& a) : m_world(w), m_who(a) {}
    static std::shared_ptr<FallBody> make(void* world, Actor& a) {
        return std::make_shared<CrowdFall>(*static_cast<BodyWorld*>(world), a);
    }

    void watch(float dt, const Character& body, const Pose& pose) override {
        if (!nearEye(body.state().pos)) { m_poses = 0; return; }
        std::swap(m_before, m_now);
        m_now = pose;
        m_dt = dt;
        m_poses = std::min(m_poses + 1, 2);
    }
    bool take(const FallStart& why, Character& body, const Pose& pose) override {
        const BodyCompany& c = m_world.company();
        if (!nearEye(body.state().pos) || c.awake >= c.most) return false;
        if (!m_body) {
            m_body = std::make_unique<BodyPerson>();
            m_body->init(&m_who.rig, 0xFA11u + (uint32_t)m_who.entity * 7919u);
            m_body->setBody(m_who.phys);
            m_body->setWorld(&m_world.phys(), &m_world.company());
        }
        m_world.wake();                         // the boxes as they stand now
        tell();
        if (m_poses > 1) m_body->watch(m_dt, body, m_before);
        if (m_poses > 0) m_body->watch(m_dt, body, m_now);
        m_poses = 0;
        return m_body->take(why, body, pose);
    }
    FallPhase carry(float dt, Character& body, Pose& pose) override { tell(); return m_body->carry(dt, body, pose); }
    void  push(Character& body, const Vec3& dv, float height) override { m_body->push(body, dv, height); }
    void  stayDown() override { m_body->stayDown(); }
    void  hurry(bool on) override { if (m_body) m_body->hurry(on); }
    void  drop() override { m_poses = 0; if (m_body) m_body->drop(); }
    float fallTilt() const override { return m_body ? m_body->fallTilt() : 0.0f; }
    float risen() const override { return m_body ? m_body->risen() : 0.0f; }
    bool  landedAt(float& speed) override { return m_body && m_body->landedAt(speed); }

private:
    bool nearEye(const Vec3& at) const {
        const BodyCompany& c = m_world.company();
        return lengthXZ(at - c.eye) <= c.range;
    }
    // Who stays down for good is the game's to say, with holdDown(): to the body
    // nobody in the crowd is ever quite out of it.
    void tell() {
        const float limp[2] = { 0.0f, 0.0f };
        m_body->setPerson(std::max(m_who.health, 10.0f), m_who.ctrl.strain(), limp, true, true);
    }

    BodyWorld& m_world;
    Actor&     m_who;
    std::unique_ptr<BodyPerson> m_body;
    Pose  m_before, m_now;
    float m_dt = 1.0f / 60.0f;
    int   m_poses = 0;
};

} // namespace pm
