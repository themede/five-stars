// CityRides.cpp - decks, seats and gangways. See CityRides.h.
#include "CityRides.h"
#include "../world/NyHarbour.h"
#include "../world/NyPark.h"
#include "../world/NyPlay.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace pm {
using namespace nyplay;
namespace {
// Where feet may be on a deck: inside one of the floors, outside every wall. The
// numbers are the meshes' own (NyHarbourBoats.cpp), drawn in by half a body.
struct Slab { float x0, z0, x1, z1; bool in(float x, float z) const { return x >= x0 && x <= x1 && z >= z0 && z <= z1; } };
struct DeckPlan {
    const char* name;
    float y, rise;                              // height amidships, and how the sheer lifts it to the ends
    std::vector<Slab> floor, wall;
};
const std::vector<DeckPlan>& plans(CityRide::Kind k) {
    static const std::vector<DeckPlan> ferry = {
        // The car deck is open at both ends only; the house between them has no way through.
        { "the car deck", 2.30f, .00044f, { { -4.3f, 21.4f, 4.3f, 22.5f }, { -3.6f, 22.5f, 3.6f, 23.7f }, { -2.9f, 23.7f, 2.9f, 25.0f }, { -4.3f, -22.5f, 4.3f, -21.4f }, { -3.6f, -23.7f, 3.6f, -22.5f }, { -2.9f, -25.0f, 2.9f, -23.7f } }, {} },
        { "the promenade deck", 5.52f, 0, { { -6.62f, -23.5f, 6.62f, 23.5f } }, { { -6.40f, -17.8f, 6.40f, 17.8f } } },
        { "the sun deck", 8.60f, 0, { { -5.7f, -16.7f, 5.7f, 16.7f } },
          { { -1.85f, -1.85f, 1.85f, 1.85f }, { -4.6f, 12.0f, 4.6f, 16.8f }, { -4.6f, -16.8f, 4.6f, -12.0f }, { 1.95f, -6.2f, 3.25f, -4.8f }, { 1.95f, 4.8f, 3.25f, 6.2f } } } };
    static const std::vector<DeckPlan> tour = {
        { "the foredeck", 1.60f, .0036f, { { -2.5f, 8.4f, 2.5f, 10.0f }, { -1.9f, 10.0f, 1.9f, 12.0f }, { -1.1f, 12.0f, 1.1f, 13.8f } }, {} },
        { "the upper deck", 4.12f, 0, { { -3.1f, -12.5f, 3.1f, 7.5f } },
          { { -3.35f, -12.1f, -.45f, 2.3f }, { .45f, -12.1f, 3.35f, 2.3f }, { -2.2f, 3.1f, 2.2f, 6.9f } } } };
    static const std::vector<DeckPlan> none;
    return k == CityRide::Kind::Ferry ? ferry : k == CityRide::Kind::Tour ? tour : none;
}
bool onPlan(const DeckPlan& d, float x, float z) {
    for (const Slab& w : d.wall) if (x > w.x0 && x < w.x1 && z > w.z0 && z < w.z1) return false;
    for (const Slab& f : d.floor) if (f.in(x, z)) return true;
    return false;
}
// The nearest place on a deck to (x, z): the corners and edges of its floors and walls.
Vec3 nearestOn(const DeckPlan& d, float x, float z) {
    if (onPlan(d, x, z)) return Vec3(x, 0, z);
    Vec3 best;
    float near_ = 1e9f;
    auto offer = [&](float a, float b) {
        const float l = sq(a - x) + sq(b - z);
        if (l < near_ && onPlan(d, a, b)) { near_ = l; best = Vec3(a, 0, b); }
    };
    const float e = .002f;
    for (const Slab& f : d.floor) offer(clampf(x, f.x0, f.x1), clampf(z, f.z0, f.z1));
    for (const Slab& w : d.wall) {
        for (float a : { w.x0 - e, w.x1 + e }) for (float b : { clampf(z, w.z0, w.z1), w.z0 - e, w.z1 + e }) offer(a, b);
        for (float b : { w.z0 - e, w.z1 + e }) offer(clampf(x, w.x0, w.x1), b);
    }
    // Shut in between them: look round on a grid.
    if (near_ > 1e8f)
        for (const Slab& f : d.floor)
            for (int i = 0; i <= 24; ++i) for (int k = 0; k <= 24; ++k) offer(lerpf(f.x0, f.x1, (float)i / 24), lerpf(f.z0, f.z1, (float)k / 24));
    return best;
}
constexpr float kHip = .92f;                      // a standing body's hips over its feet
const Vec3 kCabin(.42f, 1.12f, .55f);             // the passenger's seat in the helicopter
constexpr float kFerryReach = 5.5f;

void minutes(float s, char* out, int n) {
    const int all = (int)std::ceil(std::max(s, 0.0f));
    std::snprintf(out, (size_t)n, "%d:%02d", all / 60, all % 60);
}
}

int CityRide::decks(Kind k) { return (int)plans(k).size(); }
bool CityRide::stands(Kind k, int deck, float x, float z, float& y) {
    const std::vector<DeckPlan>& p = plans(k);
    if (deck < 0 || deck >= (int)p.size()) return false;
    const DeckPlan& d = p[(size_t)deck];
    y = d.y + d.rise * sq(z);
    return onPlan(d, x, z);
}

Craft CityRide::craft(double t) const {
    return kind == Kind::Ferry ? ferry(t, index) : kind == Kind::Tour ? tour(t) : copter(t);
}
Vec3 CityRide::spot() const {
    float y = 0;
    stands(kind, deck, local.x, local.z, y);
    return Vec3(local.x, y, local.z);
}

bool CityRide::find(double t, const Vec3& p, CityRide& r) {
    r = CityRide();
    // The ferry, from the gates at the head of each slip, on either bank.
    for (int i = 0; i < 2; ++i) {
        const Landing l = ferryLanding(t, i);
        if (!l.in || l.left < 1.0f) continue;
        const float z = (i ? 1.0f : -1.0f) * nyharbour::kSlipZ;
        const Vec3 gate = l.home ? Vec3(809.8f, nyharbour::kDeck, z) : Vec3(nyharbour::kBankX + 3.0f, 0, z);
        if (lengthXZ(p - gate) > kFerryReach || std::fabs(p.y - gate.y) > 1.2f) continue;
        r.kind = Kind::Ferry;
        r.index = i;
        // Her +z looks to the far bank: over the after end here, the forward one there.
        r.local = Vec3(clampf(-(p.z - z), -2.5f, 2.5f), 0, l.home ? -24.0f : 24.0f);
        r.face = l.home ? 0.0f : PI;
        return true;
    }
    if (lengthXZ(p - kTourGate) < 2.6f && std::fabs(p.y - kTourGate.y) < 1.2f && tourLanding(t).in) {
        r.kind = Kind::Tour;
        r.deck = 1;
        r.local = Vec3(0, 0, 2.7f);
        return true;
    }
    if (lengthXZ(p - kPad) < 4.2f && std::fabs(p.y - kPad.y) < 1.2f && copterLanding(t).in) {
        r.kind = Kind::Copter;
        return true;
    }
    if (carouselStill(t) && lengthXZ(p - nypark::kCarousel) < nypark::kCarouselR + 2.0f && std::fabs(p.y - nypark::kCarouselY) < .9f) {
        float best = sq(2.2f);
        for (int i = 0; i < kMounts; ++i) {
            const Vec3 d = mount(t, i).seat - p;
            const float l = d.x * d.x + d.z * d.z;
            if (l < best) { best = l; r.kind = Kind::Carousel; r.index = i; }
        }
        if (r.aboard()) return true;
    }
    if (std::fabs(p.y) < .6f && std::fabs(p.z - nypark::kSwingZ) < 2.2f) {
        float best = .8f;
        for (int i = 0; i < kSwings; ++i) {
            const float d = std::fabs(p.x - swingSeat(t, i).x);
            if (d < best) { best = d; r.kind = Kind::Swing; r.index = i; }
        }
    }
    return r.aboard();
}
bool CityRide::offer(double t, const Vec3& p, char* out, int n) {
    CityRide r;
    char when[16];
    if (find(t, p, r)) {
        switch (r.kind) {
        case Kind::Ferry:    minutes(ferryLanding(t, r.index).left, when, 16); std::snprintf(out, (size_t)n, "F  board the ferry, sails in %s", when); break;
        case Kind::Tour:     minutes(tourLanding(t).left, when, 16); std::snprintf(out, (size_t)n, "F  board the River Belle, sails in %s", when); break;
        case Kind::Copter:   minutes(copterLanding(t).left, when, 16); std::snprintf(out, (size_t)n, "F  take a seat, up in %s", when); break;
        case Kind::Carousel: std::snprintf(out, (size_t)n, mount(t, r.index).chariot ? "F  sit in the chariot" : "F  get on the horse"); break;
        default:             std::snprintf(out, (size_t)n, "F  sit on the swing");
        }
        return true;
    }
    // At the gate with nothing there: when it will be.
    for (int i = 0; i < 2; ++i) {
        const float z = (i ? 1.0f : -1.0f) * nyharbour::kSlipZ;
        for (const Vec3& gate : { Vec3(809.8f, nyharbour::kDeck, z), Vec3(nyharbour::kBankX + 3.0f, 0, z) }) {
            if (lengthXZ(p - gate) > kFerryReach || std::fabs(p.y - gate.y) > 1.2f) continue;
            const Landing l = ferryLanding(t, i);
            const bool here = gate.x < 1000.0f;
            // Until she is in: this crossing if she is headed here, else also a stay and the next one.
            float wait = l.left;
            if (!l.in) {
                const Landing after = ferryLanding(t + l.left + 1.0, i);
                if (after.home != here) wait += 300.0f;
            } else wait += 180.0f;
            minutes(wait, when, 16);
            std::snprintf(out, (size_t)n, "The ferry is in at %s from now", when);
            return true;
        }
    }
    if (lengthXZ(p - kTourGate) < 2.6f && std::fabs(p.y - kTourGate.y) < 1.2f) {
        minutes(tourLanding(t).left, when, 16);
        std::snprintf(out, (size_t)n, "The River Belle is back in %s", when);
        return true;
    }
    if (lengthXZ(p - kPad) < 9.0f && std::fabs(p.y - kPad.y) < 1.2f) {
        minutes(copterLanding(t).left, when, 16);
        std::snprintf(out, (size_t)n, copterLanding(t).in ? "Sky Tours: up in %s" : "Sky Tours: back in %s", when);
        return true;
    }
    return false;
}

Vec3 CityRide::seat(double t) const {
    switch (kind) {
    case Kind::Copter:   return transformPoint(craft(t).at, kCabin);
    case Kind::Carousel: return mount(t, index).seat;
    case Kind::Swing:    return swingSeat(t, index);
    default:             return where(t) + Vec3(0, kHip, 0);
    }
}
Vec3 CityRide::where(double t) const {
    if (walks()) return transformPoint(craft(t).at, spot());
    return aboard() ? seat(t) - Vec3(0, kHip, 0) : Vec3();
}
float CityRide::carrier(double t) const {
    return walks() || kind == Kind::Copter ? craft(t).yaw : kind == Kind::Carousel ? mount(t, index).yaw : 0.0f;
}
float CityRide::yaw(double t) const { return wrapPi(carrier(t) + (walks() ? face : 0.0f)); }

void CityRide::walk(double t, float dt, const Vec3& v) {
    const float speed = lengthXZ(v);
    if (!walks() || !(speed > .02f) || !(dt > 0)) return;
    const float turn = carrier(t), c = std::cos(turn), s = std::sin(turn);
    const Vec3 go(v.x * c - v.z * s, 0, v.x * s + v.z * c);     // into her space
    face = std::atan2(go.x, go.z);
    const DeckPlan& d = plans(kind)[(size_t)deck];
    // In strides short enough that no wall is stepped through; along a wall, not stuck to it.
    float left = std::min(speed * std::min(dt, .25f), 3.0f);
    const Vec3 u = go * (1 / speed);
    while (left > 0) {
        const float step = std::min(left, .08f);
        left -= step;
        const Vec3 to = local + u * step;
        if (onPlan(d, to.x, to.z)) local = to;
        else if (onPlan(d, to.x, local.z)) local.x = to.x;
        else if (onPlan(d, local.x, to.z)) local.z = to.z;
        else break;
    }
}
bool CityRide::climb(double) {
    if (!walks()) return false;
    const std::vector<DeckPlan>& p = plans(kind);
    const int to = deck + 1 < (int)p.size() ? deck + 1 : 0;
    // Down from the top is all the way down, by the ladder at the same end.
    const Vec3 at = nearestOn(p[(size_t)to], local.x, local.z);
    deck = to;
    local = at;
    return true;
}
void CityRide::other(double t) {
    if (kind == Kind::Swing) index = (index + 1) % kSwings;
    if (kind == Kind::Carousel && carouselStill(t)) index = (index + 1) % kMounts;
}

bool CityRide::leave(double t, Vec3& p) {
    switch (kind) {
    case Kind::Ferry: {
        const Landing l = ferryLanding(t, index);
        if (!l.in) return false;
        const float z = (index ? 1.0f : -1.0f) * nyharbour::kSlipZ;
        p = l.home ? Vec3(808.8f, nyharbour::kDeck, z) : Vec3(nyharbour::kBankX + 4.0f, 0, z);
        break;
    }
    case Kind::Tour:
        if (!tourLanding(t).in) return false;
        p = kTourGate - Vec3(.5f, 0, 0);
        break;
    case Kind::Copter:
        if (!copterLanding(t).in) return false;
        // Out to the side and clear of the skids, the tail rotor left behind.
        p = transformPoint(copter(t).at, Vec3(2.1f, 0, .6f));
        p.y = kPad.y;
        break;
    case Kind::Carousel: {
        if (!carouselStill(t)) return false;
        const Vec3 o = mount(t, index).seat - nypark::kCarousel;
        const float a = std::atan2(o.x, o.z);
        // Down on the outside of the horse; off the platform altogether from the rim.
        const float r = lengthXZ(o) + .75f;
        p = nypark::kCarousel + Vec3(std::sin(a) * r, 0, std::cos(a) * r);
        p.y = nypark::kCarouselY;
        break;
    }
    case Kind::Swing:
        // Jumped off forward, where the seat is.
        p = swingSeat(t, index);
        p.y = 0;
        p.z += .45f;
        break;
    default: return false;
    }
    kind = Kind::None;
    return true;
}

void CityRide::line(double t, char* out, int n) const {
    char when[16];
    switch (kind) {
    case Kind::Ferry: {
        const Landing l = ferryLanding(t, index);
        minutes(l.left, when, 16);
        const bool west = l.in ? l.home : ferryLanding(t + l.left + 1.0, index).home;
        if (l.in) std::snprintf(out, (size_t)n, "%s, sails in %s  -  F ashore, Q %s", west ? "Riverfront Walk" : "Front Street Landing", when, deck + 1 < decks(kind) ? "up" : "down");
        else std::snprintf(out, (size_t)n, "%s in %s  -  Q to go %s", west ? "Riverfront Walk" : "Front Street Landing", when, deck + 1 < decks(kind) ? "up" : "down");
        break;
    }
    case Kind::Tour: {
        const Landing l = tourLanding(t);
        minutes(l.left, when, 16);
        if (l.in) { std::snprintf(out, (size_t)n, "The River Belle sails in %s  -  F ashore, Q %s", when, deck ? "down" : "up"); break; }
        const Vec3 p = tour(t).pos;
        const char* const by = std::fabs(p.z - ny::kCrossZ) < 90 ? "Kings Bridge" : std::fabs(p.z) < 70 ? "the ferry house" : p.z > 300 ? "Kings Basin" : p.z < -540 ? "Stevens Dock"
                             : std::fabs(p.z + 240) < 60 ? "Pier 17 and the barque Meridian" : std::fabs(p.z + 480) < 50 ? "the old timber pier" : "the river";
        std::snprintf(out, (size_t)n, "Passing %s, Pier 19 in %s  -  Q to go %s", by, when, deck ? "down" : "up");
        break;
    }
    case Kind::Copter: {
        const Landing l = copterLanding(t);
        minutes(l.left, when, 16);
        if (l.in) std::snprintf(out, (size_t)n, "Up in %s  -  F to get out", when);
        else std::snprintf(out, (size_t)n, "Over %s, %d m up, down in %s", copterView(t), (int)(copter(t).pos.y - kPad.y), when);
        break;
    }
    case Kind::Carousel: {
        const double u = std::fmod(t, kCarouselCycle);
        minutes((float)(u > kCarouselRide ? kCarouselCycle - u : kCarouselRide - u), when, 16);
        std::snprintf(out, (size_t)n, u > kCarouselRide ? "Starts in %s  -  F to get off, Q another horse" : "Round and round, %s left", when);
        break;
    }
    case Kind::Swing: std::snprintf(out, (size_t)n, "F to jump off, Q another swing"); break;
    default: if (n > 0) out[0] = 0;
    }
}
} // namespace pm
