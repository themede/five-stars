// =============================================================================
//  PsycheBody.h - hands for what they think.
//
//  ChatterBody has seen to the legs and the head. This lays the arms over it for whoever
//  has a gesture: a point, a wave, a shrug, both palms up. Only the arms, so that somebody
//  who walks can look at the watch and go on walking; and not while the hands are full.
//
//      after ChatterBody::update:   hands.update(folk, psyche, seconds, dt);
//
//  One for each Folk, with the salt of its ChatterBody.
// =============================================================================
#pragma once
#include <unordered_map>
#include "Folk.h"
#include "Psyche.h"

namespace pm {

class PsycheBody {
public:
    void init(const HumanRig& mesh, uint32_t salt = 0) { m_mesh = mesh; m_salt = salt; m_on.clear(); }
    void update(Folk& folk, const Psyche& psyche, double seconds, float dt);
    int  busy() const { return (int)m_on.size(); }

    // The arms of `h`, `since` seconds into it, over a finished pose. `target` in body space, metres.
    static void lay(PsyHand h, float since, const FolkWho& who, const Vec3& target, FolkPose& io);
    static const char* name(PsyHand h);

private:
    struct On { uint32_t life = 0; PsyHand hand = PsyHand::None; float since = 0.0f, in = 0.0f; Vec3 at; bool seen = false; };
    HumanRig m_mesh;
    uint32_t m_salt = 0;
    std::unordered_map<uint32_t, On> m_on;
    FolkPose m_work;
};

} // namespace pm
