// =============================================================================
//  BodyPerson.h - a BodyDirector that knows everything a body here can do.
//
//  What the game puts where it had a Knockdown. It owns one of each skill
//  (balance, stumble, fall, air, getting up, collapse, a car, the flinch on top
//  of the gait) and tells each the little it has to know about the others: how
//  hard the landing was, whose legs are broken, where the wounds are.
//
//  Header only, on purpose: nothing in src/ needs it until the game does.
//
//      BodyPerson p;
//      p.init(&rig, seed);  p.setBody(physique);  p.setWorld(&phys, &company);
// =============================================================================
#pragma once
#include "AirReact.h"
#include "Balance.h"
#include "BodyDirector.h"
#include "CarHit.h"
#include "Collapse.h"
#include "FallReact.h"
#include "GetUp.h"
#include "HitReact.h"
#include "Stumble.h"

namespace pm {

class BodyPerson : public BodyDirector {
public:
    void init(HumanRig* rig, uint32_t seed = 1u) override {
        m_seed = seed;
        BodyDirector::init(rig, seed);
    }
    void setBody(const Physique& p) override {
        BodyDirector::setBody(p);
        if (m_kit) m_kit->init(*rig(), p, m_seed);
    }
    void setWorld(PhysWorld* w, BodyCompany* company = nullptr) override {
        BodyDirector::setWorld(w, company);
        if (!w || !rig() || m_kit) return;
        m_kit = std::make_unique<Kit>();
        Kit& k = *m_kit;
        k.init(*rig(), physique(), m_seed);
        use(&k.balance, BodyMode::Balance);
        use(&k.stumble, BodyMode::Balance, { BodyEventKind::Trip, BodyEventKind::Slip });
        use(&k.fall, BodyMode::Fall);
        use(&k.air, BodyMode::Air);
        use(&k.up, BodyMode::Lie);
        use(&k.up, BodyMode::Rise);
        use(&k.limp, BodyMode::Limp);
        use(&k.car, BodyMode::Car);
    }

    // The skills themselves, for a test, a wound or a sound. Null in a person
    // without a world.
    HitReact*  react()   { return m_kit ? &m_kit->react : nullptr; }
    Balance*   balance() { return m_kit ? &m_kit->balance : nullptr; }
    Stumble*   stumble() { return m_kit ? &m_kit->stumble : nullptr; }
    FallReact* fall()    { return m_kit ? &m_kit->fall : nullptr; }
    AirReact*  air()     { return m_kit ? &m_kit->air : nullptr; }
    GetUp*     getUp()   { return m_kit ? &m_kit->up : nullptr; }
    Collapse*  collapse() { return m_kit ? &m_kit->limp : nullptr; }
    CarHit*    carHit()  { return m_kit ? &m_kit->car : nullptr; }

    // What a landing on the feet did to the legs, 0..1: add it to the limp.
    float legHurt(int side) const override { return m_kit ? m_kit->leg[side] : 0.0f; }
    // Healed, helped up, a new life.
    void mend() {
        if (!m_kit) return;
        m_kit->air.forget();
        m_kit->leg[0] = m_kit->leg[1] = 0.0f;
        m_kit->broken = 0.0f;
        m_kit->react.reset();
    }
    // Somebody whose legs a landing broke lies this long before he gets up on
    // what is left of them. 0: until mend().
    float brokenFor = 9.0f;

    // Once a frame for the car that will be at this person first, while the
    // gait has them. True: it has them now. `ram` is that car in the physics.
    bool carComing(const VehicleSense& c, CarRam& ram, Character& body, bool sees, float dt) {
        if (!m_kit || active()) return false;
        if (!m_kit->car.watch(c, body.state().pos, body.state().velocity, sees, dt)) return false;
        m_kit->car.setContact(&ram, parts());
        BodyEvent e;
        e.kind = BodyEventKind::Car;
        e.part = Part::ShinL;
        e.surfaceVel = c.bodyVel;
        return start(body, BodyMode::Car, e);
    }

    void hurry(bool on) override { if (m_kit) m_kit->up.setHurry(on); }

protected:
    void think(float dt, const BodySense& s) override {
        Kit& k = *m_kit;
        const BodyLanding& l = k.air.landing();
        for (int i = 0; i < 2; ++i) k.leg[i] = std::max(k.leg[i], l.leg[i]);
        if (l.staysDown && (mode() == BodyMode::Lie || mode() == BodyMode::Rise) && brokenFor > 0.0f) {
            k.broken += dt;
            if (k.broken > brokenFor) { k.air.forget(); k.broken = 0.0f; }
        }
        k.up.setHold(held() || k.air.landing().staysDown);
        k.fall.setSpent(k.air.landing().staysDown);
        if (mode() == BodyMode::Limp && k.limp.settled() && !parts()->asleep())
            parts()->sleep();
        (void)s;
    }
    BodyMode again(BodyMode m, const BodySense& s) override {
        return (m == BodyMode::Fall || m == BodyMode::Air) && m_kit->car.kind() != CarHitKind::None &&
               m_kit->car.caughtAgain(s) ? BodyMode::Car : m;
    }
    void beforeBegin(BodyBehaviour& b, const BodySense&, const BodyEvent&) override {
        if (&b == &m_kit->up) m_kit->up.setLanding(landingSpeed());
    }
    void struck(BodyBehaviour& b, const BodySense& s, const BodyEvent& e) override {
        if (&b == &m_kit->up) m_kit->up.hit(s, e.impulse);
        if ((e.kind == BodyEventKind::Bullet || e.kind == BodyEventKind::Punch) && drawn()) m_kit->react.hit(*drawn(), e);
    }
    void flinch(const Pose& pose, const BodyEvent& e) override { m_kit->react.hit(pose, e); }
    void layer(float dt, Pose& pose) override {
        if (!m_kit) return;
        m_kit->react.layer(dt, pose);
        m_kit->car.layer(dt, pose);
    }
    void dress(BodyMode m, const BodySense& s, float, BodyGoal& goal) override {
        if (m == BodyMode::Lie && m_kit->react.wounds() > 0) m_kit->react.dress(s, goal, 0.6f);
    }
    BodyMode verdict(const BodySense& s, const BodyEvent& e, float height) const override {
        // A round is worth its momentum, whatever the catalogue says it is.
        return e.kind == BodyEventKind::Bullet ? m_kit->react.verdict(s, e) : BodyDirector::verdict(s, e, height);
    }

private:
    struct Kit {
        HitReact  react;
        Balance   balance;
        Stumble   stumble;
        FallReact fall;
        AirReact  air;
        GetUp     up;
        Collapse  limp;
        CarHit    car;
        float     leg[2] = { 0, 0 };
        float     broken = 0.0f;
        void init(const HumanRig& r, const Physique& p, uint32_t seed) {
            react.init(&r, p, seed + 1u);
            balance.init(r, p, seed + 2u);
            stumble.init(r, p, seed + 3u);
            fall.init(r, p, seed + 4u);
            air.init(r, p, seed + 5u);
            up.init(r, p, seed + 6u);
            limp.init(r, p, seed + 7u);
            limp.setHits(&react);
            car.init(r, p, seed + 8u);
        }
    };
    std::unique_ptr<Kit> m_kit;
    uint32_t m_seed = 1u;
};

} // namespace pm
