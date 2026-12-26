#include "Kings.h"
#include "KingsKit.h"

namespace pm {
namespace kingspart {
void gable(NyPart& p, const Vec3& c, const Vec3& r, float halfRun, float halfDeep, float rise, float over, const Vec3& tiles, NySkin wall, const Vec3& tint) {
    const Vec3 d = cross(kUp, r), top = c + kUp * rise;
    const float slope = rise / halfDeep, t = .12f;
    for (float s : { -1.0f, 1.0f }) {
        const Vec3 e = c + d * (s * (halfDeep + over)) - kUp * (slope * over), a = r * (halfRun + over);
        facing(p.of(NySkin::RoofShingle), kUp + d * (s * .3f), e - a + kUp * t, e + a + kUp * t, top + a + kUp * t, top - a + kUp * t, tiles);
        facing(p.of(NySkin::SignBoard), d * s, e - a, e + a, e + a + kUp * t, e - a + kUp * t, kWhite * .8f);       // the gutter board
        facing(p.of(NySkin::SignBoard), -kUp - d * (s * .3f), e - a, e + a, top + a, top - a, kWhite * .6f);
        for (float q : { -1.0f, 1.0f })
            facing(p.of(NySkin::SignBoard), r * q, e + a * q, top + a * q, top + a * q + kUp * t, e + a * q + kUp * t, kWhite * .8f);
        tri(p.of(wall), r * s, c + r * (s * halfRun) - d * halfDeep, c + r * (s * halfRun) + d * halfDeep, top + r * (s * halfRun), tint);
    }
}
void hip(SimpleMeshData& m, const Vec3& c, float hx, float hz, float rise, float over, const Vec3& tiles) {
    const float X = hx + over, Z = hz + over, ridge = std::fabs(X - Z), drop = rise * over / std::max(.1f, std::min(hx, hz));
    const Vec3 along = X > Z ? Vec3(ridge, 0, 0) : Vec3(0, 0, ridge), a = c + kUp * rise - along, b = c + kUp * rise + along;
    const Vec3 v[4] = { c + Vec3(-X, -drop, -Z), c + Vec3(X, -drop, -Z), c + Vec3(X, -drop, Z), c + Vec3(-X, -drop, Z) };
    auto face = [&](const Vec3& out, const Vec3& p, const Vec3& q, const Vec3& s, const Vec3& t) {
        if (length(s - t) < .05f) tri(m, out, p, q, s, tiles);
        else facing(m, out, p, q, s, t, tiles);
    };
    const bool x = X > Z;
    face(Vec3(0, .6f, -1), v[0], v[1], x ? b : a, a);
    face(Vec3(0, .6f, 1), v[3], v[2], b, x ? a : b);
    face(Vec3(-1, .6f, 0), v[0], v[3], x ? a : b, a);
    face(Vec3(1, .6f, 0), v[1], v[2], b, x ? b : a);
    facing(m, -kUp, v[0], v[1], v[2], v[3], kWhite * .5f);
}
namespace {
struct Rides : NyMover {
    std::vector<std::unique_ptr<Ride>> all;
    void update(double seconds, float hour, const Vec3&) override {
        for (auto& r : all) r->pose(models, seconds, hour);
    }
};
}
}

void buildKings(const NewYork& city, const RoadNet& net, NyDetail& out) {
    using namespace kingspart;
    bridge(city, out);
    memorialArch(out);
    waterfront(city, out);
    dock(city, out);
    porches(city, out);
    gardens(city, out);
    shops(city, out);
    lofts(city, out);
    yards(city, out);
    streets(city, net, out);
    beach(city, out);
    pier(out);
    fair(city, out);
    coaster(out);
    wheel(out);
}

std::unique_ptr<NyMover> makeKings() {
    using namespace kingspart;
    auto m = std::make_unique<Rides>();
    for (auto make : { coasterTrain, wheelRide, fairRides, dockCrane }) {
        m->all.push_back(make());
        m->all.back()->models(m->models);
    }
    return m;
}
} // namespace pm
