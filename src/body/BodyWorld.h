// =============================================================================
//  BodyWorld.h - the physics the falling people of the game live in.
//
//  One PhysWorld for all of them, with the game's own ground, boxes and stairs
//  as its static half. It costs nothing while everybody is on his feet: the
//  boxes are compared with the game's list and the world stepped only while
//  somebody has his sixteen parts.
//
//      BodyWorld w;  w.init(&obstacles);  w.setGround(fn, user);  w.addSolid(c, h);
//      person.setWorld(&w.phys(), &w.company());
//      each frame, before anybody falls:   w.step(dt, eye);
// =============================================================================
#pragma once
#include <functional>
#include <vector>
#include "BodyDirector.h"

namespace pm {

struct BodyBox { Vec3 center, half; };

class BodyWorld {
public:
    // Both cut from the same cloth: anything with a centre and half sizes.
    template <class Box> void sync(const std::vector<Box>& list) {
        for (size_t i = 0; i < list.size(); ++i) put(i, list[i].center, list[i].half);
        finish();
    }
    void init();
    void setGround(StaticWorld::HeightFn fn, void* user) { m_static.setGroundFn(fn, user); }
    void addSolid(const Vec3& c, const Vec3& half) { m_static.addBox(c, half); m_dirty = true; }
    // Things that move by themselves (cars): solid to a body, not moved by it.
    // Anything with center, half, rot, vel and angVel.
    template <class Hull> void movers(const Hull* h, int count) {
        for (int i = 0; i < count; ++i) mover(i, h[i].center, h[i].half, h[i].rot, h[i].vel, h[i].angVel);
        parkMovers(count);
    }

    // Before the first of them falls: the game's boxes may have moved since
    // anybody looked. `fn` is a sync() of the game's list.
    void onWake(std::function<void()> fn) { m_wake = std::move(fn); }
    void wake() { if (!busy() && m_wake) m_wake(); }
    void step(float dt, const Vec3& eye);
    bool busy() const { return m_company.awake > 0; }
    PhysWorld&   phys() { return m_phys; }
    BodyCompany& company() { return m_company; }
    float ms() const { return m_ms; }           // the last step()

private:
    void mover(int i, const Vec3& c, const Vec3& half, const Quat& q, const Vec3& v, const Vec3& w);
    void parkMovers(int from);
    void put(size_t i, const Vec3& c, const Vec3& half);
    void finish();
    StaticWorld m_static;
    PhysWorld   m_phys;
    BodyCompany m_company;
    std::vector<BodyBox> m_seen;
    std::function<void()> m_wake;
    std::vector<int>     m_shape, m_mover;
    bool  m_dirty = false;
    float m_ms = 0.0f;
};

} // namespace pm
