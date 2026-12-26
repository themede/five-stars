// =============================================================================
//  MindsThings.h - what goes about with people who have an aim: shopping that grows from
//  shop to shop, a cigarette and its smoke, a pram, a dog on a lead.
//
//  The dogs are the ones of NyAnimals: MindDog says how such a dog walks beside its
//  owner, sits when he stands and sniffs at what it likes, and gives an AnimalPose.
// =============================================================================
#pragma once
#include "../world/NyAnimals.h"
#include "MindsPose.h"

namespace pm {

enum class MindThing : uint8_t { Bag0 = 0, Bag1, Bag2, Bag3, Cigarette, Ember, Puff, Pram0, Pram1, Pram2, Lead, Count };

class MindsThings : public NyMover {
public:
    MindsThings();
    void clear() { for (NyModel& m : models) m.at.clear(); }
    void add(MindThing t, const Mat4& at) { models[(size_t)t].at.push_back(at); }
    void update(double, float, const Vec3&) override {}
};

struct MindDog {
    int   look = 0;
    float scale = 1.0f;
    Vec3  pos, hill;                       // hill: MindBody's
    float yaw = 0.0f, speed = 0.0f, beat = 0.0f, side = 1.0f, sit = 0.0f, down = 0.0f, mood = 0.0f, glance = 0.0f;
    bool  on = false;
    void  begin(uint32_t seed, const MindBody& owner);
    void  step(float dt, uint32_t seed, float t, const MindBody& owner);
    void  pose(float t, AnimalPose& out) const;
    Vec3  collar() const;
};
// The lead from a hand to a collar, in short pieces: slack when the dog is near.
// `ground` is under him, `there` under the dog.
void mindLead(MindsThings& out, const Vec3& hand, const Vec3& collar, float metres, float ground, float there);
inline void mindLead(MindsThings& out, const Vec3& hand, const Vec3& collar, float metres, float ground) { mindLead(out, hand, collar, metres, ground, ground); }

} // namespace pm
