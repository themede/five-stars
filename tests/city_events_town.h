// city_events_town.h - the whole district as the events and the animals find it, and a
// picture of any moment in it.
#pragma once
#include "folk_draw.h"
#include "../src/world/Roads.h"
#include "../src/world/NyParts.h"
#include "../src/world/NewYork.h"
#include "../src/world/StandTops.h"
#include <chrono>
#include <cstdlib>
#include <cstring>

namespace pm {
struct Town {
    RoadNet net;
    NewYork city;
    NyDetail d;
    StandTops tops;
    void build() {
        NewYork::layRoads(net); city.build(net); buildNyParts(city, net, d);
        city.addSolids(d.solids); city.addUnder(d.cuts, d.vaults); city.standTops(tops);
    }
    // What stands within `reach` of p, near enough to be in a picture.
    void around(std::vector<NyPart>& out, const Vec3& p, float reach) const {
        NyPart ground;
        nymesh::box(ground.of(NySkin::Asphalt), Vec3(p.x, -.06f, p.z), Vec3(reach, .05f, reach), Vec3(.20f, .20f, .21f));
        for (const NyBlock* b : city.allBlocks()) {
            if (b->away(p) > reach) continue;
            nymesh::box(ground.of(NySkin::Pavement), Vec3(.5f * (b->px0 + b->px1), -.03f, .5f * (b->pz0 + b->pz1)), Vec3(.5f * (b->px1 - b->px0), .03f, .5f * (b->pz1 - b->pz0)), b->zone == NyZone::Park ? Vec3(.16f, .28f, .10f) : Vec3(.36f, .36f, .35f));
            for (const NyBox& x : b->boxes) if (x.drawn && lengthXZ(x.center - p) < reach + 20) nymesh::box(ground.of(x.skin), x.center, x.half, x.tint);
            for (const NyTree& t : b->trees) if (lengthXZ(t.pos - p) < reach) { nymesh::rod(ground.of(NySkin::Wood), t.pos, t.pos + Vec3(0, t.height * .5f, 0), .15f, .10f, Vec3(.25f, .18f, .12f)); nymesh::ball(ground.of(NySkin::Grass), t.pos + Vec3(0, t.height * .7f, 0), Vec3(t.radius, t.height * .3f, t.radius), Vec3(.16f, .30f, .10f)); }
        }
        out.push_back(std::move(ground));
        for (const NyPart& q : d.parts) {
            Vec3 lo, hi;
            q.bounds(lo, hi);
            if (lo.x < p.x + reach && hi.x > p.x - reach && lo.z < p.z + reach && hi.z > p.z - reach) out.push_back(q);
        }
    }
};
inline double nowMs() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
} // namespace pm
