// TalesPropsCars.cpp - the cars of the side stories, by themselves: they need the traffic
// and the renderer, which nothing else of the tales does.
#include "TalesProps.h"
#include "Traffic.h"

namespace pm {

void TaleProps::drawCars(Renderer& gfx, const Traffic& traffic, const Vec3& eye, bool shadowPass) const {
    static const Vec3 kPaint[] = { { .30f, .05f, .05f }, { .05f, .09f, .17f }, { .34f, .33f, .29f }, { .07f, .13f, .09f } };
    for (const TaleProp& p : m_props)
        if (p.car)                               // a car's place is its centre of mass
            traffic.drawCar(gfx, shadowPass, eye, p.look % 2 ? CarKind::Hatchback : CarKind::Muscle, p.pos + Vec3(0, 0.52f, 0), p.yaw, 0, 0, kPaint[std::abs(p.look) % 4]);
}

} // namespace pm
