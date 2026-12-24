// Both sides of every street that has room for it (RoadLink::parking), nose to
// tail, with the odd gap somebody has just driven out of. Nobody parks at a corner,
// before a hydrant, or in front of the doors that fire engines and ambulances use.
#include "NyParking.h"
#include "NyStreetKit.h"
#include <algorithm>

namespace pm {
using namespace nystreet;
namespace {
struct Clear { float x, z, r; };
const Clear kClear[] = {
    { 298.0f, 320.0f, 11.0f },          // Engine Company 41
    { -289.0f, 320.0f, 8.0f },          // the precinct's yard
    { -95.0f, 225.0f, 9.0f } };         // the garage

Car anyCar(uint32_t& rng) {
    const float r = rnd(rng);
    return r < .52f ? Car::Saloon : r < .78f ? Car::Estate : r < .85f ? Car::Van : r < .93f ? Car::Pickup : Car::Taxi;
}
} // namespace

void buildNyParking(const NewYork& city, const RoadNet& net, NyDetail& out) {
    NyPatches cars(80.0f, 170.0f);
    std::vector<Clear> shut(std::begin(kClear), std::end(kClear));
    for (const auto* all : { &city.blocks(), &city.kings() })
        for (const NyBlock& b : *all)
            for (const CityFixture& f : b.fixtures) if (f.kind == FixtureKind::Hydrant) shut.push_back({ f.base.x, f.base.z, 4.4f });
    for (int li = 0; li < net.linkCount(); ++li) {
        const RoadLink& L = net.link(li);
        if (L.parking <= 0.0f || L.fast() || L.shape >= 0) continue;
        uint32_t rng = 0x9E3779B9u ^ ((uint32_t)li * 2654435761u + 77u);
        rng |= 1u;
        for (int side = -1; side <= 1; side += 2) {
            const float from = L.trim[0] + 9.0f, to = L.length - L.trim[1] - 9.0f;
            const Vec3 a = net.node(L.a).pos, face = L.dir * (float)side;      // on the right, facing the way that side runs
            float s = from + pick(rng, 0.0f, 3.0f);
            while (s < to - 4.0f) {
                const Car c = anyCar(rng);
                const CarSize size = carSize(c);
                if (s + size.len > to) break;
                const Vec3 at = a + L.dir * (s + 0.5f * size.len) + L.right * ((float)side * (L.halfWidth() - 0.5f * size.wide - pick(rng, 0.05f, 0.16f)));
                bool open = rnd(rng) > 0.16f && city.decks().ceiling(at.x, at.z, 0.5f) > 100.0f;
                for (const Clear& k : shut) open = open && (at.x - k.x) * (at.x - k.x) + (at.z - k.z) * (at.z - k.z) > k.r * k.r;
                if (open) {
                    // Now and then one has come in nose first from the other side.
                    Kit k(cars.at(at), out, Frame::facing(at, rnd(rng) < 0.04f ? face * -1.0f : face));
                    car(k, c, c == Car::Taxi ? Vec3(.72f, .42f, .02f) : c == Car::Van && rnd(rng) < .6f ? ink::white : carPaint(rng));
                    carSolid(k, c);
                }
                s += size.len + pick(rng, 0.7f, 1.5f);
            }
        }
    }
    cars.into(out);
}
} // namespace pm
