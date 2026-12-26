// People in the cars: every model of the street has room for its driver, the head is under the roof, the
// hands are on the wheel, nobody comes through a door; the same for the benches of a bus and the hired cab.
//   bash tools/city/test.sh car_folk src/game/CarPose.cpp src/game/CarRoom.cpp
#include "../src/game/CarFolk.h"
#include "../src/game/FolkBody.h"
#include "../src/world/NyBus.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
using namespace pm;

static int g_failed = 0, g_checks = 0;
static void check(bool ok, const char* what, double got) { ++g_checks; g_failed += !ok; std::printf("  %s  %-72s %.4f\n", ok ? "ok  " : "FAIL", what, got); }

struct Worst { float wheel = 9, back = -9, head = -9, hand = 0, door = -9, hip = 0; int bad = 0; };
static float seat(const CarSitter& s, float scale, double t, float wall, Worst& w, bool fixed) {
    static FolkPose p;
    float through = CarFolk::pose(s, scale, t, p);
    for (int n = 0; n < 6 && !fixed && through > .012f; ++n) through = CarFolk::pose(s, scale -= .025f, t, p);
    const HumanRig& r = folkRig();
    if (s.duck < .01f) w.head = std::max(w.head, through);
    if (s.drives && s.wave + s.shake + s.duck < .01f) for (int i = 0; i < 2; ++i) {
        // How far the palm is from the ring itself.
        const Vec3 n = normalize(s.axis), d = folkPalm(p, i) - s.rim, flat = d - n * dot(d, n);
        w.hand = std::max(w.hand, std::sqrt(sq(length(flat) - s.rimR) + sq(dot(d, n))));
    }
    for (int i = 0; i < 2; ++i) for (int b : { r.upperarm[i], r.lowerarm[i], r.hand[i], r.calf[i] }) w.door = std::max(w.door, std::fabs(p.joint(b).x) + .03f - wall);
    w.hip = std::max(w.hip, std::fabs(.5f * (p.joint(r.thigh[0]).y + p.joint(r.thigh[1]).y) - s.hip.y));
    for (int b = 0; b < kHumanSkinBoneCount; ++b) { const Vec3& v = p.pose.worldPos[(size_t)b]; if (!(std::fabs(v.x) + std::fabs(v.y) + std::fabs(v.z) < 12.0f)) ++w.bad; }
    return scale;
}

int main() {
    Worst all;
    int rooms = 0, beside = 0, rear = 0;
    std::printf("  model          seats  roof over hip      head   hand   door  tallest\n");
    for (int id = 0; id < kNyCars; ++id) for (int look = 0; look < kNyCarLooks; ++look) {
        const NyCarModel m = makeNyCar((NyCarId)id, 0, look);
        const CarRoom room = carRoom(m);
        const NyCarInfo& f = nyCarInfo((NyCarId)id);
        rooms += !room.seats.empty();
        Worst w;
        float tallest = 9;
        for (const CarSeat& s : room.seats) {
            if (look == 0) { beside += s.place == CarPlace::Beside; rear += s.place == CarPlace::RearRight; }
            if (look == 0) for (float up : { .05f, .15f, .25f, .35f, .45f }) if (s.place == CarPlace::Driver) std::printf("%s%.3f", up < .1f ? "  back of the seat from the hip " : " ", carBehind(m, s.hip + Vec3(0, up, .25f)) - s.hip.z);
            if (look == 0 && s.place == CarPlace::Driver) std::printf("\n");
            for (int t = 0; t < 40; ++t) {
                CarSitter c;
                c.hip = s.hip; c.roof = s.roof; c.floor = s.floor; c.ahead = s.ahead; c.rest = s.rest; c.restLean = s.restLean; c.seed = 77u + (uint32_t)t * 31u;
                c.drives = s.place == CarPlace::Driver; c.rim = room.rim; c.axis = room.axis; c.rimR = room.rimR;
                c.steer = .5f * std::sin((float)t); c.glance = .6f * (float)(t % 3 - 1); c.hat = t % 4 == 0 ? .02f : 0.0f;
                if (t % 10 == 9) c.wave = 1; else if (t % 10 == 8) c.shake = .5f; else if (t % 10 == 7) c.duck = 1;
                const float want = .92f + .003f * (float)t, got = seat(c, want, 50.0 + t, .5f * f.wide, w, false);
                if (got < want) tallest = std::min(tallest, got);
                // The back of the ribs against the backrest there.
                static FolkPose q;
                if (c.duck > 0) continue;
                CarFolk::pose(c, got, 50.0 + t, q);
                const Vec3 ribs = q.joint(folkRig().chest);
                if (c.drives) {                                    // the nearest of the ring to the front of the ribs
                    const Vec3 n = normalize(room.axis), v = normalize(Vec3(0, -n.z, n.y)), low = room.rim - v * room.rimR;
                    const float k = saturate((ribs.y - low.y) / std::max(2 * room.rimR * v.y, .01f));
                    w.wheel = std::min(w.wheel, low.z + 2 * room.rimR * v.z * k - (ribs.z + .11f));
                }
                w.back = std::max(w.back, carBehind(m, Vec3(ribs.x, ribs.y, c.drives ? std::min(ribs.z + .30f, room.rim.z - .15f) : ribs.z + .30f)) - (ribs.z - .11f));
            }
        }
        if (look == 0) {
            std::printf("  %-14s %d%s%s%s  ", f.name, (int)room.seats.size(), room.at(CarPlace::Beside) ? "b" : "-", room.at(CarPlace::RearRight) ? "r" : "-", room.at(CarPlace::RearLeft) ? "l" : "-");
            for (const CarSeat& s : room.seats) std::printf("%.2f ", s.roof - s.hip.y);
            std::printf("  %6.3f %6.3f %6.3f  %.2f   floor %.2f ahead %.2f  wheel %.2f %.2f  back %.3f  wheel to ribs %.3f\n", w.head, w.hand, w.door, tallest, room.seats.empty() ? 0 : room.seats[0].hip.y - room.seats[0].floor, room.seats.empty() ? 0 : room.seats[0].ahead - room.seats[0].hip.z, room.rim.z - room.seats[0].hip.z, room.rim.y - room.seats[0].hip.y, w.back, w.wheel);
        }
        all.head = std::max(all.head, w.head); all.hand = std::max(all.hand, w.hand); all.door = std::max(all.door, w.door); all.hip = std::max(all.hip, w.hip); all.bad += w.bad; all.back = std::max(all.back, w.back);
    }
    check(rooms == kNyCars * kNyCarLooks, "every car has a seat for its driver", rooms);
    check(beside >= 26, "... and most have one beside", beside);
    check(rear >= 10, "... and saloons a bench behind (a coupe's is for bags)", rear);
    check(all.bad == 0, "every joint is somewhere", all.bad);
    check(all.head < .025f, "no head through a roof, m", all.head);
    check(all.back < .03f, "no chest inside a backrest, m", all.back);
    check(all.hand < .07f, "hands on the ring of the wheel, however it is turned, m", all.hand);
    check(all.door < 0.0f, "no elbow through a door, m", all.door);
    check(all.hip < .11f, "hips on the cushion, m", all.hip);

    Worst bus;
    int sits = 0, stands = 0;
    for (const BusPlace& p : busPlaces()) {
        sits += p.what == BusPlace::Seat; stands += p.what == BusPlace::Stands;
        if (p.what == BusPlace::Stands) continue;
        for (int t = 0; t < 30; ++t) {
            CarSitter c;
            c.hip = p.at; c.floor = p.floor; c.ahead = p.at.z + (p.what == BusPlace::Driver ? .60f : .40f); c.lean = .12f; c.seed = 5u + (uint32_t)t * 17u;
            c.roof = 2.36f;
            if (p.what == BusPlace::Driver) { c.drives = true; c.rim = busRim(); c.axis = Vec3(0, 1, -.12f); c.rimR = nybus::kRimR; c.steer = .4f * std::sin((float)t); }
            seat(c, .92f + .004f * (float)t, 20.0 + t, nybus::kWide - .02f, bus, true);
        }
    }
    std::printf("  wheel of a bus %.2f %.2f from the hip\n", busRim().z - busPlaces().front().at.z, busRim().y - busPlaces().front().at.y);
    std::printf("  a bus: %d sit, %d stand; head %.3f hand %.3f wall %.3f\n", sits, stands, bus.head, bus.hand, bus.door);
    check(sits >= 28 && stands >= 3, "places in a bus", sits + stands);
    check(bus.head < 0 && bus.hand < .08f && bus.door < 0 && bus.bad == 0, "nobody through the wall of a bus, its driver at the wheel, m", bus.hand);

    const CarRoom cab = CarFolk::cabRoom();
    Worst w;
    for (int t = 0; t < 30; ++t) {
        CarSitter c;
        c.hip = cab.seats[0].hip; c.roof = cab.seats[0].roof; c.floor = cab.seats[0].floor; c.ahead = cab.seats[0].ahead; c.drives = true;
        c.rim = cab.rim; c.axis = cab.axis; c.rimR = cab.rimR; c.seed = 9u + (uint32_t)t;
        seat(c, .98f, t, .9f, w, false);
    }
    std::printf("  the hired cab: roof %.2f over the hip, head %.3f hand %.3f door %.3f\n", cab.seats[0].roof - cab.seats[0].hip.y, w.head, w.hand, w.door);
    check(w.head < .02f && w.hand < .07f && w.door < 0, "the driver of the hired cab fits it", w.hand);

    // A pose that jumps is a hand that jumps.
    FolkPose a, b;
    float jump = 0;
    CarSitter c;
    c.hip = Vec3(-.37f, .55f, -.1f); c.roof = 1.42f; c.floor = .28f; c.ahead = .7f; c.drives = true; c.rim = Vec3(-.37f, .88f, .36f);
    for (int t = 0; t < 1200; ++t) {
        auto at = [&](int k) { const float s = (float)k / 60.0f; c.steer = .5f * std::sin(.9f * s); c.wave = smoothstep01(clampf(std::sin(.7f * s), 0, 1)); };
        at(t); CarFolk::pose(c, .98f, t / 60.0, a);
        at(t + 1); CarFolk::pose(c, .98f, (t + 1) / 60.0, b);
        for (int i = 0; i < kHumanSkinBoneCount; ++i) { const float d = length(a.joint(i) - b.joint(i)); if (d > .03f && d > jump) std::printf("  jump %.3f bone %d at %d: steer %.2f wave %.2f\n", d, i, t, c.steer, c.wave); jump = std::max(jump, d); }
    }
    check(jump < .05f, "nothing jumps from frame to frame, m", jump);
    check(CarFolk::crush(8.5f) > .6f && CarFolk::crush(3.0f) < .2f, "full in the morning, empty at night", CarFolk::crush(8.5f));
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed != 0;
}
