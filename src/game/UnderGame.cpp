#include "UnderGame.h"
#include "../world/NyUnder.h"
#include <algorithm>
#include <cmath>

namespace pm {

void UnderGame::init(const NewYork& city, const NyDetail& detail) {
    m_city = &city;
    m_solids.clear();
    for (const NewYork::Solid& s : detail.solids) if (s.center.y - s.half.y < -0.5f) m_solids.push_back(s);
}

void UnderGame::update(const UnderFeed& f, TrainRide&) { m_now = f; }

bool UnderGame::ambient(const Vec3& eye, const TrainRide& ride, float room, float& out) const {
    if (ride.under && ride.aboard()) { out = 0.30f; return true; }
    if (eye.y > -1.6f || room > 0.5f) return false;      // not under, or near enough to the sky
    out = room;                                          // the same at midnight as at noon: it is lit by its own lamps
    return true;
}

void UnderGame::lights(Renderer& gfx, double seconds, const Vec3& eye, const TrainRide& ride) const {
    auto tube = [&](const nysub::Car& c, float z, float power) {
        PunctualLight p;
        p.position = nysub::inside(c, 0.0f, 1.78f, z);
        p.color = Vec3(1.0f, .97f, .90f);
        p.intensity = power; p.range = 6.5f;
        gfx.addLight(p);
    };
    if (ride.under && ride.aboard()) {
        const nysub::Car c = nysub::car(seconds, ride.train, ride.index);
        for (float z : { -5.2f, -1.8f, 1.8f, 5.2f }) tube(c, z, 5.5f);
        for (int e : { -1, 1 }) if (ride.index + e >= 0 && ride.index + e < nysub::carsOf(ride.train)) tube(nysub::car(seconds, ride.train, ride.index + e), 0.0f, 9.0f);
        return;
    }
    if (eye.y > -2.0f) return;
    struct Near { float d; nysub::Car c; };
    std::vector<Near> all;
    for (int t = 0; t < nysub::trainCount(); ++t) {
        const int n = nysub::carsOf(t);
        if (lengthSq(nysub::car(seconds, t, n / 2).pos - eye) > sq(90.0f)) continue;
        for (int i = 0; i < n; ++i) { const nysub::Car c = nysub::car(seconds, t, i); const float d = length(c.pos - eye); if (d < 26.0f) all.push_back({ d, c }); }
    }
    std::sort(all.begin(), all.end(), [](const Near& a, const Near& b) { return a.d < b.d; });
    for (size_t i = 0; i < all.size() && i < 3; ++i) for (float z : { -3.6f, 3.6f }) tube(all[i].c, z, 7.0f);
}

bool UnderGame::tour(int n, Vec3& feet, float& yaw) {
    using namespace nysub;
    int k = 0;
    for (int i = 0; i < stationCount(); ++i) {
        const Station& t = stationAt(i);
        const LineLook& l = lineOf(t.line);
        auto at = [&](float a, float y, float s, float da, float ds) {
            feet = (l.ns ? Vec3(l.o.x + a, y, s) : Vec3(s, y, l.o.z + a));
            yaw = l.ns ? std::atan2(da, ds) : std::atan2(ds, da);
        };
        const auto plats = platformMiddles(i);
        // Along the platform from one end; across it; the shaft from its foot, or the hall.
        if (n == k++) { at(plats.first, t.platformY(), t.mid - 0.55f * t.half, 0.25f, 1.0f); return true; }
        if (n == k++) { at(plats.first, t.platformY(), t.mid + 0.3f * t.half, plats.second, 0.35f); return true; }
        if (const Shaft q = shaftOf(i); q.any) {
            if (n == k++) { at(q.mid, q.yBot, q.foot + 1.0f * (float)q.dir, 0, -(float)q.dir); return true; }
        }
        if (t.host < 0 && t.kerb > 0) { if (n == k++) { feet = Vec3(t.avenue - 3.0f, kHallY, t.cross - 5.0f); yaw = 0.5f; return true; } }
    }
    return false;
}

} // namespace pm
