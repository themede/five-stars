// =============================================================================
//  StoryProps.h - what the story puts into the city, for the eye. See StoryProp.
//
//  Built like JobProps: things are models of the district, people are StandIns, cars
//  borrow the traffic's bodies. People who are followed or chased glide on their feet
//  until somebody gives them a walk: a StandIn only stands.
// =============================================================================
#pragma once
#include <vector>
#include "StandIns.h"
#include "Story.h"
#include "../world/NyDetail.h"

namespace pm {

class Traffic;
class Renderer;

class StoryProps : public NyMover {
public:
    StoryProps();
    void show(const StoryState& s);                      // once a frame, before update()
    void update(double seconds, float hour, const Vec3& eye) override;

    const std::vector<StandIn>& people() const { return m_people; }
    void drawCars(Renderer& gfx, const Traffic& traffic, const Vec3& eye, bool shadowPass) const;      // in StoryPropsCars.cpp

private:
    enum { Papers = 0, Marks, Book, Cat, Barrel, Umbrella, Dog, Clock, Bubble, Count };
    std::vector<StoryProp> m_props;
    std::vector<StandIn> m_people;
};

} // namespace pm
