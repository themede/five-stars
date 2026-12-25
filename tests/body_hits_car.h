// =============================================================================
//  body_hits_car.h - somebody crosses the road and a car is there first
//  (header only). What body_hits measures for row 9 and body_hits_body_view
//  draws.
//
//    BodyStage st;  st.build();
//    Struck k;      k.init(st, bodies3()[1], seed);
//    Street s;      s.kmh = 40; s.face = PI * 0.5f;       // see below
//    k.setup(s, dt);
//    while (k.t < 6) k.step();
// =============================================================================
#pragma once
#include "body_hits_body.h"
#include "../src/body/AirReact.h"
#include "../src/body/Balance.h"
#include "../src/body/CarHit.h"
#include "../src/body/FallReact.h"

namespace pm {

struct Street {
    float kmh = 40.0f;
    float face = PI * 0.5f;       // which way the person faces, 0 = the way the car goes, PI = into it
    float across = 0.0f;          // m from the middle of the car they are hit at, + = its right
    int   gait = 0;               // -1 stands
    bool  sees = false;
    float brakeAfter = 0.15f;     // s after the contact until the brakes bite; < 0 never
    float brake = 7.0f;           // m/s^2
    float push = 0.0f;            // m/s^2 the engine still pulls with, for a car that does not stop
    CarBuild build;
    bool  rail = false;           // a car that does not notice what it hit
    Vec3  spot;                   // from the stage's flat place
};

struct Struck {
    BodyStage* st = nullptr;
    Walker     w;
    ActiveBody body;
    CarBoxes   car;
    CarRam     ram;
    CarHit     hit;
    FallReact  fall;
    AirReact   air;
    Balance    balance;
    BodyGoal   goal;
    Pose       pose, prev;
    BodyMode   mode = BodyMode::Animated;
    std::string trail;
    Street     s;
    Vec3       carPos, carVel, carDir = Vec3(0, 0, 1);
    float      carV0 = 0.0f, carLost = 0.0f;
    float      dt = 1.0f / 60.0f, t = 0.0f, since = -1.0f;    // since: s from the first touch
    float      deepest = 0.0f, joint = 0.0f, top = 0.0f, high = 0.0f, spin = 0.0f, worstPart = 0.0f;
    Part       jointWho = Part::Pelvis, fastWho = Part::Pelvis;
    float      fastWhen = 0.0f, fastCar = 0.0f;     // ... and while the car had them
    bool       sane = true, stood = false;
    Vec3       com0;
    float      headT = -1.0f, legT = -1.0f, headV = 0.0f;
    CarPart    headOn = CarPart::Count, legOn = CarPart::Count;
    float      pinned = 0.0f, press = 0.0f, inCar = 0.0f, legsUp = 0.0f;
    float      palmT = 0.0f;                // s a palm lay on the bonnet
    std::vector<BodyHitImpact> blows;

    void init(BodyStage& stage, const Person3& p, uint32_t seed) {
        st = &stage;
        w.init(p, seed);
        body.init(w.rig, w.phys, stage.phys);
        ram.init(stage.phys);
        hit.init(w.rig, w.phys, seed);
        fall.init(w.rig, w.phys, seed);
        air.init(w.rig, w.phys, seed);
        balance.init(w.rig, w.phys, seed);
        goal.reset(w.rig.skel);
    }
    VehicleSense sense() const {
        VehicleSense v;
        v.pos = carPos;
        v.vel = v.bodyVel = carVel;
        v.fwd = carDir;
        v.halfLength = s.build.halfLength;
        v.halfWidth = s.build.halfWidth;
        v.bumper = s.build.bumper;
        return v;
    }
    // The car comes along +Z. They have been walking for `warm` seconds, and
    // the car is one second away.
    void setup(const Street& street, float step, float warm = 1.6f) {
        s = street;
        dt = step;
        const Vec3 at = st->flat.at + s.spot;
        w.ctrl.init(at, s.face);
        w.ctrl.applyPhysique(w.phys);
        w.loco.reset(w.ctrl.state());
        const Vec3 a0 = w.ctrl.state().pos;
        for (float x = 0; x < warm; x += dt) w.step(dt, s.gait);
        // Back to the place, a second short of it.
        const Vec3 v = w.ctrl.state().velocity, off = at - v - w.ctrl.state().pos;
        (void)a0;
        w.ctrl.teleport(w.ctrl.state().pos + off);
        w.ctrl.setVelocity(v);
        w.loco.reset(w.ctrl.state());
        for (float x = 0; x < 0.25f; x += dt) w.step(dt, s.gait);
        const float gone = 0.25f;
        car.set(s.build);
        carV0 = s.kmh / 3.6f;
        carVel = carDir * carV0;
        carPos = at - carDir * (s.build.halfLength + 0.20f + carV0 * (1.0f - gone)) - Vec3(s.across, 0, 0);
        car.place(carPos, carDir, carVel, 0.0f, true);
        ram.attach(&car);
        pose = w.pose;
        prev = w.prev;
        trail = "gait";
        t = 0.0f;
    }
    void go(BodyMode next) {
        if (next == mode) return;
        const BodySense& b = body.sense();
        trail += std::string(">") + bodyModeName(next);
        if (next == BodyMode::Fall) fall.begin(b, BodyEvent());
        if (next == BodyMode::Air) air.begin(b, BodyEvent());
        if (next == BodyMode::Balance) balance.begin(b, BodyEvent());
        if (next == BodyMode::Animated) stood = true;
        mode = next;
    }
    void step() {
        // The game's own car.
        const Vec3 loss = car.takeLoss();
        if (!s.rail) { carVel -= loss; carLost += dot(loss, carDir); }
        if (since >= 0.0f && s.brakeAfter >= 0.0f && since > s.brakeAfter)
            carVel -= normalizeSafe(carVel, Vec3()) * std::min(s.brake * dt, length(carVel));
        carVel += carDir * (s.push * dt);
        car.place(carPos, carDir, carVel, 0.0f);
        carPos += carVel * dt;

        if (mode == BodyMode::Animated && !stood) {
            prev = pose;
            w.step(dt, s.gait);
            pose = w.pose;
            hit.layer(dt, pose);
            const VehicleSense v = sense();
            if (hit.watch(v, w.ctrl.state().pos, w.ctrl.state().velocity, s.sees, dt)) {
                const float limp[2] = { 0, 0 };
                body.takeOver(pose, prev, dt);
                body.setPerson(100.0f, 0.0f, limp, true, true);
                hit.setContact(&ram, &body);
                BodyEvent e;
                e.kind = BodyEventKind::Car;
                e.part = Part::ShinL;
                e.surfaceVel = carVel;
                hit.begin(body.sense(), e);
                mode = BodyMode::Car;
                trail += ">car";
            }
            st->phys.step(dt);
            t += dt;
            return;
        }
        const BodySense& b = body.sense();
        goal.reset(w.rig.skel);
        BodyMode next = mode;
        switch (mode) {
        case BodyMode::Car:     next = hit.update(b, dt, goal); break;
        case BodyMode::Fall:    next = fall.update(b, dt, goal); break;
        case BodyMode::Air:     next = air.update(b, dt, goal); break;
        case BodyMode::Balance: next = balance.update(b, dt, goal); break;
        case BodyMode::Animated:                            // on their feet: the gait would have them
            goal.pose = pose;
            goal.aid = 1.0f;
            goal.aidYaw = 0.0f;
            goal.path = 0.6f;
            break;
        default:
            goal.setStrength(0.12f);
            goal.stiffness = 0.4f;
            break;
        }
        if ((next == BodyMode::Fall || next == BodyMode::Air) && mode != BodyMode::Car && hit.caughtAgain(b)) {
            trail += ">car";
            next = mode = BodyMode::Car;
        }
        go(next);
        body.setGoal(goal);
        st->phys.step(dt);
        t += dt;
        record();
        body.writePose(pose);
    }
    void record() {
        const BodySense& b = body.sense();
        const CarTouchState* T = ram.touches(&body);
        if (T)
            for (int p = 0; p < kPartCount; ++p) {
                if (!T[p].ever) continue;
                if (since < 0.0f) { since = 0.0f; com0 = b.com; m_t0 = T[p].first; }
                m_t0 = std::min(m_t0, T[p].first);
                if (p >= (int)Part::ThighL && (legT < 0.0f || T[p].first < legT)) { legT = T[p].first; legOn = T[p].on; }
                if (p == (int)Part::Head && headT < 0.0f) { headT = T[p].first; headOn = T[p].on; headV = T[p].closing; }
            }
        if (since >= 0.0f) since += dt;
        BodyHitImpact one[16];
        for (int n; (n = hit.impacts().take(one, 16)) > 0;) blows.insert(blows.end(), one, one + n);
        deepest = std::max(deepest, body.deepest());
        Part who = Part::Pelvis;
        const float je = body.worstJointError(&who);
        if (je > joint) { joint = je; jointWho = who; }
        top = std::max(top, length(b.comVel));
        high = std::max(high, b.com.y - b.groundY);
        spin = std::max(spin, length(b.at(Part::Chest).spin));
        legsUp = std::max(legsUp, std::min(b.at(Part::FootL).pos.y, b.at(Part::FootR).pos.y) - b.at(Part::Chest).pos.y);
        if (T && ((T[(int)Part::HandL].now && T[(int)Part::HandL].last == CarPart::Bonnet) ||
                  (T[(int)Part::HandR].now && T[(int)Part::HandR].last == CarPart::Bonnet))) palmT += dt;
        // How far a part's middle got into the car as it is drawn.
        CarSkinShape sh[CarRam::kMaxShapes];
        const int n = car.skin(sh, CarRam::kMaxShapes);
        for (int i = 0; i < n; ++i) {
            if (sh[i].part == CarPart::Mirror) continue;
            for (int p = 0; p < kPartCount; ++p) {
                const Vec3 l = rotate(conjugate(sh[i].q), b.part[p].pos - sh[i].c);
                const float in = std::min(std::min(sh[i].half.x - std::fabs(l.x), sh[i].half.y - std::fabs(l.y)), sh[i].half.z - std::fabs(l.z));
                inCar = std::max(inCar, in);
            }
        }
        pinned = std::max(pinned, ram.pinned());
        press = std::max(press, ram.pushing());
        for (int p = 0; p < kPartCount; ++p) {
            const float pv = length(b.part[p].vel);
            if (mode == BodyMode::Car) fastCar = std::max(fastCar, pv);
            if (pv > worstPart) { worstPart = pv; fastWho = (Part)p; fastWhen = since; }
            if (!std::isfinite(lengthSq(b.part[p].pos) + lengthSq(b.part[p].vel))) sane = false;
        }
    }
    float headAfter() const { return headT < 0.0f ? -1.0f : headT - m_t0; }
    float legAfter() const { return legT < 0.0f ? -1.0f : legT - m_t0; }
    float thrown() { const Vec3 d = body.sense().com - com0; return since < 0.0f ? 0.0f : dot(d, carDir); }

private:
    float m_t0 = 0.0f;
};


// ---------------------------------------------------------------------------
//  The cases body_hits measures, so that any one of them can also be looked at:
//      body_hits_body_view road <road> <body> <fps 0..2> <k>
// ---------------------------------------------------------------------------
enum class Road { Forty, Fifty, Ten, Mirror, Wall, NoBrake, Count };
inline const char* const kRoadName[] = { "40 km/h", "50 km/h", "10 km/h", "the mirror", "against a wall", "never brakes" };
inline uint32_t roadSeed(int body, int k) { return 500u + (uint32_t)(k * 17 + body * 5); }
inline Street roadCase(Road rd, uint32_t seed, BodyStage& st, float& warm) {
    uint32_t g = seed * 2654435761u + (uint32_t)rd * 131u + 7u;
    const auto rnd = [&](float a, float b) {
        g ^= g << 13; g ^= g >> 17; g ^= g << 5;
        return a + (b - a) * (float)(g >> 8) * (1.0f / 16777216.0f);
    };
    for (int i = 0; i < 4; ++i) rnd(0, 1);
    Street s;
    const float side = seed & 1 ? 1.0f : -1.0f;
    s.face = PI * 0.5f * side + rnd(-0.35f, 0.35f);             // crossing, from either side
    s.across = rnd(-0.40f, 0.40f) - 0.12f * side;
    s.sees = (seed % 3) == 0;
    s.brakeAfter = rnd(0.05f, 0.30f);
    s.brake = rnd(6.5f, 8.0f);
    s.gait = (seed % 5) == 4 ? -1 : 0;
    s.kmh = 40.0f;
    warm = rnd(1.2f, 2.2f);
    switch (rd) {
    case Road::Fifty: s.kmh = 50.0f; break;
    case Road::Ten:
        s.kmh = 10.0f;
        if (seed % 4 == 1) { s.face = PI + rnd(-0.4f, 0.4f); s.gait = -1; }
        s.brakeAfter = rnd(0.0f, 0.2f);
        break;
    case Road::Mirror:
        s.across = side * rnd(1.17f, 1.24f);
        s.gait = -1;
        s.face = rnd(-0.3f, 0.3f) + (seed % 4 < 2 ? 0.0f : PI);
        s.brakeAfter = -1.0f;
        break;
    case Road::Wall:
        s.kmh = rnd(6.0f, 14.0f);
        s.gait = -1;
        s.push = 1.5f;
        s.brakeAfter = 1.0f;
        st.addBox(Vec3(0, 1.5f, rnd(0.55f, 1.1f)), Vec3(4.0f, 1.5f, 0.2f));
        s.face = PI + rnd(-0.8f, 0.8f);
        break;
    case Road::NoBrake: s.kmh = 45.0f; s.brakeAfter = -1.0f; break;
    default: break;
    }
    return s;
}

} // namespace pm
