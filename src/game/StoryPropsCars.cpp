// StoryPropsCars.cpp - the story's cars, by themselves: they need the traffic and the
// renderer, which nothing else of the story does.
#include "StoryProps.h"
#include "Traffic.h"

namespace pm {

void StoryProps::drawCars(Renderer& gfx, const Traffic& traffic, const Vec3& eye, bool shadowPass) const {
    static const Vec3 kPaint[] = { { .16f, .17f, .18f }, { .05f, .05f, .06f }, { .30f, .31f, .32f } };       // grey hats, grey cars
    for (const StoryProp& p : m_props)
        if (p.thing == StoryThing::Car)          // a car's place is its centre of mass
            traffic.drawCar(gfx, shadowPass, eye, p.id % 2 ? CarKind::Hatchback : CarKind::Muscle, p.pos + Vec3(0, 0.52f, 0), p.yaw, 0, 0, kPaint[std::abs(p.id) % 3]);
}

} // namespace pm
