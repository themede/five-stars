// =============================================================================
//  Remotes.h - the other players as bodies in this city.
//
//  A snapshot is metres and a facing. This file is what those metres become
//  on this machine: the same Character + Locomotion the crowd already is, so
//  a stranger walks with planted feet instead of sliding a tinted capsule.
//
//  The wire owns the pose. Collision here only shoves *us* (and the NPCs)
//  out of that pose - pushing the remote would be overwritten by the next
//  datagram and look like a stutter. Health goes the other way: a punch or
//  a round becomes a Hit on the session, and their own machine writes it.
//
//  Slots are the session ids. The locomotion points at that slot's own rig,
//  so the array is never compacted - a copy would leave the gait pointing
//  at a neighbour's skeleton.
// =============================================================================
#pragma once
#include "Session.h"
#include "../game/Character.h"
#include "../game/Physique.h"
#include "../game/Crowd.h"
#include "../anim/Locomotion.h"
#include "../anim/Skeleton.h"
#include "../world/Ground.h"
#include "../anim/Melee.h"
#include "../anim/Seated.h"
#include "../vehicle/Chassis.h"
#include <vector>

namespace pm {

class DevUI;

struct RemoteBody {
    char      name[kOnlineName] = {};
    uint8_t   id = 0;
    int       entity = 0;
    Physique  phys;
    HumanRig  rig;
    Character ctrl;
    Locomotion loco;
    SeatedPose seated;
    Pose      pose;
    std::vector<Mat4> bones;
    int       meshVariant = 1;
    float     radius = 0.30f;
    float     health = 100.0f;
    CarKind   carKind = CarKind::Hatchback;
    float     steer = 0.0f;            // -1..1, same as the chassis
    float     wheelSpin = 0.0f;
    Vec3      paint = Vec3(0.55f, 0.56f, 0.58f);
    bool      driving = false;
    bool      live = false;
};

class Remotes {
public:
    void init(HumanRig* meshRig);
    void setGround(const Ground* g) { m_ground = g; }
    void setHeightQuery(Locomotion::HeightFn fn, void* user);

    void sync(const Session& s, float dt);
    void animate(float dt);
    void shoveLocal(Character& player, float radius, float mass);
    void shoveCrowd(Crowd& crowd);
    void paintNames(DevUI& ui, const Mat4& view, const Mat4& proj,
                    float screenW, float screenH, const Vec3& viewPos) const;

    bool hitByStrike(const Melee::Strike& s, uint8_t& outId, float& damage) const;
    const RemoteBody* findEntity(int entity) const;

    int count() const;
    // Packed index 0..count()-1 of live remotes.
    const RemoteBody* at(int i) const;
    const RemoteBody& slot(int id) const { return m_body[id]; }

private:
    void spawn(uint8_t id, const char* name);
    void plant(RemoteBody& b);
    void apply(RemoteBody& b, const OnlinePose& p);

    HumanRig* m_rig = nullptr;
    const Ground* m_ground = nullptr;
    Locomotion::HeightFn m_heightFn = nullptr;
    void* m_heightUser = nullptr;
    RemoteBody m_body[kOnlineMaxPeers];
};

} // namespace pm
