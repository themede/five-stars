// =============================================================================
//  phys_break_kit.h - what the phys_break_* tests and the brk_* scenes share:
//  a world with things in it, a car that rides on springs, and what to measure.
// =============================================================================
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <string>
#include <vector>
#include "../src/phys/Break.h"

namespace breakkit {
using namespace pm;

// 1.35 t as wide and high as a hatchback's front, on four springs over the
// ground, so it is not dragged along on its belly.
struct Car : PhysStepHook {
    PhysWorld* pw = nullptr;
    const StaticWorld* st_ = nullptr;
    int   body = -1;
    bool  brake = false;
    float ride = 0.62f;             // height of the box's centre, standing
    void afterStep(float) override {}
    void beforeStep(float) override {
        if (body < 0) return;
        PhysWorld& w = *pw;
        const StaticWorld& st = *st_;
        RigidBody& b = w.rigids().body(body);
        if (!b.alive || !b.awake) return;
        const float m = b.mass(), k = m * 9.81f / 4.0f / 0.10f, c = 0.6f * std::sqrt(k * m / 4.0f);
        const Vec3 fwd = rotate(b.q, Vec3(0, 0, 1)), side = rotate(b.q, Vec3(1, 0, 0));
        for (int i = 0; i < 4; ++i) {
            const Vec3 r = rotate(b.q, Vec3(i & 1 ? 0.75f : -0.75f, 0.0f, i & 2 ? 1.30f : -1.30f));
            const Vec3 at = b.x + r;
            const float down = ride + 0.10f - (at.y - st.groundAt(at.x, at.z));
            if (down <= 0.0f) continue;
            const Vec3 v = b.v + cross(b.w, r);
            const float load = std::max(0.0f, k * down - c * v.y);
            // Tyres hold sideways, and along when it brakes.
            const float grip = 0.8f * load, stiff = m * 6.0f;
            Vec3 f(0, load, 0);
            f -= side * clampf(dot(v, side) * stiff, -grip, grip);
            f -= fwd * (brake ? clampf(dot(v, fwd) * stiff, -grip, grip) : clampf(dot(v, fwd) * stiff, -0.012f * load, 0.012f * load));
            b.force += f;
            b.torque += cross(r, f);
        }
    }
};

struct World {
    StaticWorld st;
    PhysWorld   pw;
    BreakWorld  bw;                 // after pw: leaves the world before it goes
    Car         car;
    std::map<std::string, int> happened;
    float worst = 0.0f, spent = 0.0f;
    int   steps = 0;

    World() {
        st.setGround(0.0f);
        pw.init(&st, 0);
        car.pw = &pw;
        car.st_ = &st;
        pw.addHook(&car);
        bw.init(pw, st);
    }
    ~World() { pw.removeHook(&car); }
    uint32_t add(const char* name, const Vec3& at = Vec3(), const Quat& q = Quat::identity()) {
        const uint32_t id = bw.add(propBuild(name), at, q);
        st.build();
        return id;
    }
    void addCar(const Vec3& at, const Vec3& dir, float speed, float mass = 1350.0f) {
        RigidBody b;
        b.half = Vec3(0.88f, 0.36f, 2.05f);
        b.q = fromTo(Vec3(0, 0, 1), dir);
        b.x = Vec3(at.x, car.ride + at.y, at.z);
        b.v = dir * speed;
        b.material = (uint8_t)PhysMat::SheetSteel;
        b.friction = 0.4f;
        rigidSetMass(b, mass);
        car.body = pw.rigids().addBody(b);
    }
    int addBall(const Vec3& at, const Vec3& v, float r, float mass, PhysMat m = PhysMat::Stone) {
        RigidBody b;
        b.shape = RigidShapeKind::Sphere;
        b.radius = r;
        b.half = Vec3(r);
        b.x = at;
        b.v = v;
        b.material = (uint8_t)m;
        b.friction = 0.5f;
        b.rolling = 0.02f;
        rigidSetMass(b, mass);
        balls.push_back(pw.rigids().addBody(b));
        return balls.back();
    }
    std::vector<int> balls;         // thrown at things: how far they roll is not ours
    const RigidBody& body(int i) const { return pw.rigids().body(i); }
    float carSpeed() const { return length(body(car.body).v); }
    void step() {
        const float had = watch ? energy() : 0.0f;
        pw.stepOnce();
        if (watch) gain = std::max(gain, energy() - had);
        worst = std::max(worst, bw.stats().ms);
        spent += bw.stats().ms;
        ++steps;
        static const char* k[] = { "gone", "bent", "broken", "cracked", "held", "cleared", "pierced" };
        for (const BreakEvent& e : bw.events) ++happened[k[e.kind]];
        bw.events.clear();
    }
    void run(float seconds) { for (int i = (int)(seconds * 240.0f + 0.5f); i > 0; --i) step(); }
    int  count(const char* what) const { const auto i = happened.find(what); return i == happened.end() ? 0 : i->second; }

    int awake(bool car_ = false) const {
        int n = 0;
        for (int i = 0; i < pw.rigids().bodyCount(); ++i) n += body(i).alive && body(i).awake && (car_ || i != car.body);
        for (int i : balls) n -= body(i).alive && body(i).awake;
        return n;
    }
    // How far the lowest corner of anything loose is under the ground, m.
    float under() const {
        float d = 0.0f;
        bw.each([&](const BreakView& v) {
            if (!v.loose) return;
            auto at = [&](const Vec3& p) {
                const Vec3 x = v.pos + rotate(v.rot, p);
                d = std::max(d, st.groundAt(x.x, x.z) - x.y);
            };
            if (v.shard) for (const Vec3& c : v.shard->corners) at(c);
            if (v.whole) for (const PropShape& s : v.whole->shapes) {
                Vec3 c, h;
                Quat q;
                propShapeBox(s, c, q, h);
                for (int k = 0; k < 8; ++k) at(c + rotate(q, Vec3(k & 1 ? h.x : -h.x, k & 2 ? h.y : -h.y, k & 4 ? h.z : -h.z)));
            }
        });
        return d;
    }
    // All the energy there is, with the height of what stands, J: no step may
    // add to it.
    float energy() const {
        const RigidSet& rs = pw.rigids();
        double e = 0.0;
        for (int i = 0; i < rs.bodyCount(); ++i) {
            const RigidBody& b = rs.body(i);
            if (!b.alive || b.invMass <= 0.0f) continue;
            const Vec3 l = rotate(conjugate(b.q), b.w);
            e += 0.5f * b.mass() * lengthSq(b.v) + b.mass() * 9.81f * b.x.y + 0.5f * (l.x * l.x / b.invI.x + l.y * l.y / b.invI.y + l.z * l.z / b.invI.z);
        }
        bw.each([&](const BreakView& v) {
            if (v.loose || (!v.shard && !v.whole)) return;
            const auto m = v.shard ? shardMass(*v.shard, physMaterial(v.mat).density) : pieceMass(*v.whole);
            e += m.mass * 9.81f * (v.pos + rotate(v.rot, m.com)).y;
        });
        return (float)e;
    }
    bool  watch = false;            // energy each step: slow
    float gain = 0.0f;              // the most a step added, J
    // How far the farthest loose piece has got from a spot, m.
    float farthest(const Vec3& from = Vec3()) const {
        float d = 0.0f;
        bw.each([&](const BreakView& v) {
            if (!v.loose || (!v.shard && !v.whole)) return;
            d = std::max(d, length(v.pos + rotate(v.rot, v.shard ? shardMass(*v.shard, 1.0f).com : pieceMass(*v.whole).com) - from));
        });
        return d;
    }
    // Weight of all there is of the things, standing and loose, kg.
    float mass() const {
        float m = 0.0f;
        bw.each([&](const BreakView& v) {
            if (v.shard) m += shardMass(*v.shard, physMaterial(v.mat).density).mass;
            else if (v.whole) m += pieceMass(*v.whole).mass;
        });
        return m;
    }
    // Momentum and spin of every body about a point.
    void moves(Vec3& P, Vec3& L, const Vec3& about = Vec3()) const {
        P = L = Vec3();
        for (int i = 0; i < pw.rigids().bodyCount(); ++i) {
            const RigidBody& b = body(i);
            if (!b.alive || b.invMass <= 0.0f) continue;
            P += b.v * b.mass();
            const Vec3 s = rotate(conjugate(b.q), b.w);
            L += cross(b.x - about, b.v) * b.mass() + rotate(b.q, Vec3(s.x / b.invI.x, s.y / b.invI.y, s.z / b.invI.z));
        }
    }
    void tell(const char* what) const {
        std::printf("    %-34s loose %3d awake %3d under %.4f  worst step %.2f ms", what, bw.looseCount(), awake(), under(), worst);
        if (car.body >= 0) std::printf("  car %.2f m/s", carSpeed());
        for (const auto& h : happened) std::printf("  %s %d", h.first.c_str(), h.second);
        std::printf("\n");
    }
};
} // namespace breakkit
