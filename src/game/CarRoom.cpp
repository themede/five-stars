// CarRoom.cpp - see the header.
#include "CarRoom.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {
constexpr float kOverCushion = .085f;                    // the hip joints over what one sits on
constexpr float kLining = .045f;                         // from the outer skin of a roof to what a head touches
constexpr float kNone = 1e9f;

// Every crossing of a line along one axis with a mesh. `a` the axis, the other two of `from` say where.
template <class F> void along(const SimpleMeshData& m, int a, const Vec3& from, F&& hit) {
    const int u = (a + 1) % 3, v = (a + 2) % 3;
    auto c = [](const Vec3& p, int i) { return i == 0 ? p.x : i == 1 ? p.y : p.z; };
    const float pu = c(from, u), pv = c(from, v);
    for (size_t i = 0; i + 2 < m.idx.size(); i += 3) {
        const Vec3 &p = m.verts[m.idx[i]].pos, &q = m.verts[m.idx[i + 1]].pos, &r = m.verts[m.idx[i + 2]].pos;
        const float qu = c(q, u) - c(p, u), qv = c(q, v) - c(p, v), ru = c(r, u) - c(p, u), rv = c(r, v) - c(p, v), area = qu * rv - ru * qv;
        if (std::fabs(area) < 1e-9f) continue;
        const float du = pu - c(p, u), dv = pv - c(p, v), s = (du * rv - ru * dv) / area, t = (qu * dv - du * qv) / area;
        if (s < 0 || t < 0 || s + t > 1) continue;
        hit(c(p, a) + s * (c(q, a) - c(p, a)) + t * (c(r, a) - c(p, a)));
    }
}
float below(const NyCarModel& m, const Vec3& from) {     // the first thing under a point; -kNone: nothing
    float y = -kNone;
    for (const SimpleMeshData* s : { &m.trim, &m.paint }) along(*s, 1, from, [&](float h) { if (h < from.y) y = std::max(y, h); });
    return y;
}
float behind(const NyCarModel& m, const Vec3& from) {
    float z = -kNone;
    along(m.trim, 2, from, [&](float h) { if (h < from.z) z = std::max(z, h); });
    return z;
}
float before(const NyCarModel& m, const Vec3& from) {
    float z = kNone;
    along(m.trim, 2, from, [&](float h) { if (h > from.z) z = std::min(z, h); });
    return z;
}
// The outer skin is the uppermost of what is overhead, less its thickness. A sign or a rack on the
// roof is trim: that is asked only where there is no paint and no glass, for a roof of cloth.
float roofOver(const NyCarModel& m, const Vec3& hip) {
    if (nyCarInfo(m.id).sort == NyCarSort::Open) return 99.0f;
    float low = 99.0f;
    for (float dx : { -.10f, 0.0f, .10f }) for (float dz : { -.30f, -.20f, -.10f, 0.0f }) {
        const Vec3 p(hip.x + dx, 0, hip.z + dz);
        float skin = -kNone, cloth = kNone;
        auto top = [&](float h) { if (h > hip.y + .45f) skin = std::max(skin, h); };
        along(m.paint, 1, p, top);
        for (const SimpleMeshData& g : m.pane) along(g, 1, p, top);
        if (skin < -1e8f) { along(m.trim, 1, p, [&](float h) { if (h > hip.y + .72f) cloth = std::min(cloth, h); }); if (cloth < 1e8f) skin = cloth + .03f; }
        if (skin > -1e8f) low = std::min(low, skin - kLining);
    }
    return low;
}
void legs(const NyCarModel& m, CarSeat& s, float most) {
    const float low = behind(m, s.hip + Vec3(0, .05f, .22f)), high = behind(m, s.hip + Vec3(0, .25f, .22f));
    if (s.hip.z - low < .40f && s.hip.z - high < .40f) { s.restLean = clampf((low - high) / .20f, 0.0f, .60f); s.rest = low + .05f * s.restLean; }
    const float y = below(m, s.hip + Vec3(0, -.02f, .52f));
    s.floor = clampf(y, s.hip.y - .55f, s.hip.y - .17f);
    s.ahead = std::min(before(m, Vec3(s.hip.x, s.floor + .10f, s.hip.z + .40f)) - .16f, s.hip.z + most);
    s.ahead = std::max(s.ahead, s.hip.z + .36f);
}
} // namespace

float carBehind(const NyCarModel& m, const Vec3& from) { return behind(m, from); }

CarRoom carRoom(const NyCarModel& m) {
    CarRoom r;
    if (m.lod != 0 || m.seat.y <= 0 || m.trim.idx.empty()) return r;
    r.rim = m.rim;
    if (m.rimR > 0) { r.axis = m.rimAxis; r.rimR = m.rimR; }
    CarSeat s;
    s.hip = m.seat;
    s.roof = roofOver(m, s.hip);
    legs(m, s, .80f);
    r.seats.push_back(s);
    const CarSeat driver = s;
    // Beside: the same seat on the other side, if there is one.
    s.place = CarPlace::Beside;
    s.hip.x = -driver.hip.x;
    const float cushion = below(m, s.hip + Vec3(0, .15f, .05f)) + kOverCushion;
    if (std::fabs(cushion - driver.hip.y) < .09f) { s.hip.y = cushion; s.roof = roofOver(m, s.hip); legs(m, s, .72f); r.seats.push_back(s); }
    // Behind: a back to lean on, and before it something to sit on that is no floor.
    for (int side = 0; side < 2; ++side) {
        const float x = side ? driver.hip.x : -driver.hip.x;
        float back = -kNone;                                                               // some backs are low
        for (float up : { .06f, .14f, .24f }) back = std::max(back, behind(m, Vec3(x, driver.hip.y + up, driver.hip.z - .46f)));
        if (driver.hip.z - back < .74f || driver.hip.z - back > 1.45f) continue;            // legs need room; and a load floor is no bench
        CarSeat b;
        b.place = side ? CarPlace::RearLeft : CarPlace::RearRight;
        b.hip = Vec3(x, 0, back + .17f);
        b.hip.y = below(m, b.hip + Vec3(0, driver.hip.y + .20f, .06f)) + kOverCushion;
        if (std::fabs(b.hip.y - driver.hip.y) > .16f) continue;
        b.roof = roofOver(m, b.hip);
        if (b.roof - b.hip.y < .64f) continue;                                             // for bags and dogs
        legs(m, b, .50f);
        b.ahead = std::min(b.ahead, std::max(driver.hip.z - .20f, b.hip.z + .36f));
        r.seats.push_back(b);
    }
    return r;
}

} // namespace pm
