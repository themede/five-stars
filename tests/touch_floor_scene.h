// =============================================================================
//  touch_floor_scene.h - people on the ground on the stage of touch_stage.h.
//  What touch_floor.cpp measures and touch_floor_view.cpp photographs.
//
//  FloorScene::step() is a frame in the order docs/touch/floor.md asks of the
//  game: controllers, the upright parted by BodyContact, FloorPeople, the gait
//  or the fall, Underfoot. `old` is the game as it was: cylinders, no layers.
// =============================================================================
#pragma once
#include "touch_stage.h"
#include "../src/touch/Underfoot.h"

namespace pm {

struct FloorScene {
    TouchScene sc;
    FloorPeople floor;
    std::vector<Underfoot> under;
    std::vector<char> hold, bend;        // stays down; is steered round trunks (the player)
    bool old = false;

    TouchPerson& add(float h, const Vec3& at, float yaw, float build = 0.0f) {
        TouchPerson& p = sc.add(h, at, yaw, build);
        under.emplace_back();
        under.back().init(&p.rig);
        hold.push_back(0); bend.push_back(0);
        return p;
    }
    // Somebody lying still by the time the first frame of the test comes.
    TouchPerson& lying(float h, const Vec3& at, float yaw, const Vec3& blow, float height = 1.2f) {
        TouchPerson& p = add(h, at, yaw);
        hold.back() = 1;
        p.fall.knock(p.ctrl, blow, height);
        for (int i = 0; i < 110; ++i) step();
        sc.time = 0.0f;
        return p;
    }
    void step() {
        const int n = sc.count();
        const float dt = sc.dt;
        if (sc.before) sc.before(dt);
        for (int i = 0; i < n; ++i) {
            TouchPerson& p = sc[i];
            if (hold[(size_t)i] && p.fall.grounded()) p.fall.holdDown();
            const Vec3 w = !old && bend[(size_t)i] ? floor.bend(i, p.pos(), p.wish) : p.wish;
            p.ctrl.update(w, p.gait, dt);
        }
        if (old) cylinders();
        else {
            std::vector<FloorMan> men;
            for (int i = 0; i < n; ++i)
                men.push_back({ i, &sc[i].rig, &sc[i].pose, &sc[i].ctrl, &sc[i].fall, under[(size_t)i].raised() });
            floor.gather(men.data(), n, dt);
            sc.contact.begin();
            std::vector<int> who;
            for (int i = 0; i < n; ++i)
                if (!floor.low(i)) { sc.contact.add(sc[i].rig, sc[i].pose, sc[i].ctrl, sc[i].fall.active()); who.push_back(i); }
            sc.contact.solve(dt);
            for (size_t k = 0; k < who.size(); ++k) sc.contact.apply((int)k, sc[who[k]].ctrl);
            floor.meet(dt);
        }
        for (int i = 0; i < n; ++i) {
            TouchPerson& p = sc[i];
            Underfoot& u = under[(size_t)i];
            if (p.fall.active()) {
                p.fall.update(dt, p.ctrl, p.pose);
                if (!old) u.fall(dt, floor, i, p.fall, p.pose);
                if (!p.fall.active()) p.loco.reset(p.ctrl.state());
            } else {
                p.loco.update(p.ctrl.state(), dt, p.pose);
                if (!old) {
                    u.walk(dt, floor, i, p.ctrl.state(), p.loco, p.pose);
                    float s;
                    if (u.consumeTrip(s)) p.fall.trip(p.ctrl, s);
                }
            }
            shapeFromPose(p.rig, p.pose, p.shape);
        }
        sc.time += dt;
    }

private:
    void cylinders() {
        for (int pass = 0; pass < 2; ++pass)
            for (int i = 0; i < sc.count(); ++i)
                for (int j = i + 1; j < sc.count(); ++j) {
                    Character& a = sc[i].ctrl;
                    Character& b = sc[j].ctrl;
                    const Vec3 d(b.state().pos.x - a.state().pos.x, 0, b.state().pos.z - a.state().pos.z);
                    const float dist = length(d), pen = sc[i].phys.radius() + sc[j].phys.radius() - dist;
                    if (pen <= 0.0f) continue;
                    const Vec3 u = dist > 1e-4f ? d * (1.0f / dist) : Vec3(1, 0, 0);
                    const float total = a.mass() + b.mass();
                    a.pushOut(u * (-pen * b.mass() / total), -u);
                    b.pushOut(u * (pen * a.mass() / total), u);
                }
    }
};

// Where on the lying body the walker's line crosses it.
struct Cross { const char* name; Part part; float along; };
constexpr Cross kCross[] = {
    { "shins", Part::ShinL, 0.5f }, { "knees", Part::ThighL, 0.95f }, { "hips", Part::Pelvis, 0.2f },
    { "chest", Part::Chest, 0.5f }, { "head", Part::Head, 0.6f } };

// A man asked to go straight across a lying one, from 2.6 m away. `side` +1 or
// -1: from which side of him. Returns the walker's index.
inline int crossing(FloorScene& f, float hWalker, float hLying, const Cross& c, int gait, bool faceDown, float side = 1.0f) {
    f.lying(hLying, Vec3(), PI * 0.5f, Vec3(faceDown ? 4.0f : -4.0f, 0, 0));
    const TouchCap& t = f.sc[0].shape.at(c.part);
    Vec3 at = lerp(t.a, t.b, c.along);
    if (c.part >= Part::ThighL) {           // between the two legs
        const TouchCap& u = f.sc[0].shape.at(sided(c.part, 1));
        at = (at + lerp(u.a, u.b, c.along)) * 0.5f;
    }
    f.add(hWalker, Vec3(at.x, 0, at.z - 2.6f * side), side > 0 ? 0.0f : PI);
    f.bend.back() = 1;
    f.sc[1].walk(Vec3(0, 0, side), gait);
    return 1;
}

} // namespace pm
