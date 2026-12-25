// =============================================================================
//  StandIns.h - people who only stand there: a passenger at the kerb, a customer.
//
//  They do not walk, think or fall. Each has one of a few bodies that breathe and
//  shift their weight, worked out once a frame at the origin and carried to every
//  place it is needed. A crowd actor costs a hundred times as much.
// =============================================================================
#pragma once
#include <vector>
#include "Townsfolk.h"
#include "../anim/Locomotion.h"
#include "../anim/Skeleton.h"

namespace pm {

class Soldier;
class Renderer;

struct StandIn { Vec3 pos; float yaw = 0.0f; int look = 0; };       // look: any number, always the same person

class StandIns {
public:
    const Townsfolk* town = nullptr;           // as for Folk
    TownsfolkMoment  moment;                   // the weather they dress for
    void init(const HumanRig& mesh);
    void update(float dt);
    // `people`: the two bodies the crowd is dressed from.
    void draw(Renderer& gfx, const std::vector<StandIn>& who, const Soldier* people, const Vec3& eye, bool shadowPass, bool shadowMap,
              float reach = 70.0f) const;

private:
    static constexpr int kBodies = 4;
    struct Body {
        HumanRig rig;
        Locomotion loco;
        Pose pose;
        std::vector<Mat4> bones;
    };
    std::vector<Body> m_body;
    const HumanRig* m_mesh = nullptr;
};

} // namespace pm
