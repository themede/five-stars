// DeckContact.h - a car against the parapets of a bridge. Decks says where the
// rail is and which way it pushes; this is the push. Used by the game and by the
// driving test, so what the test proves is what the player drives.
#pragma once
#include "../vehicle/Chassis.h"
#include "../world/Highway.h"
#include <algorithm>
#include <cmath>

namespace pm {
// True when the car leaned on a rail this step.
inline bool holdOnDeck(Vehicle& v, const Decks& decks, float under) {
    const Vec3 f = rotate(v.rotation(), Vec3(0, 0, 1));
    Decks::Contact c;
    if (!decks.hold(v.position(), std::atan2(f.x, f.z), 0.5f * v.spec.bodyWidth, 0.5f * v.spec.bodyLength, under, c)) return false;
    v.nudge(c.push);
    const Vec3 vel = v.velocity();
    const float into = -dot(vel, c.normal);
    if (into <= 0.0f) return true;
    const Vec3 slide = vel + c.normal * into;
    const float rub = std::min(0.25f * into, length(slide));
    const Vec3 at(c.point.x, v.position().y, c.point.z);
    v.addImpulse((c.normal * (into * 1.05f) - normalizeSafe(slide, Vec3()) * rub) * v.spec.mass,
                 lerp(v.position(), at, into > 2.0f ? 0.25f : 0.08f));
    if (into > 0.8f) v.noteContact(c.point, c.normal, vel, 0.5f * v.spec.mass * into * into, into, 0.35f);
    return true;
}
}
