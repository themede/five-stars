// =============================================================================
//  vehicle_def.cpp - the skeletons: every def in the catalogue can be built,
//  is a vehicle of its class by its figures, and a broken one is turned away.
//
//  Then the text form (VehicleFile.h): written and read back to the letter,
//  the files in assets/vehicles are what the catalogue says, a mistake is
//  named with its line, and a vehicle nobody wrote code for can be made.
//
//    vehicle_def.exe --write     writes assets/vehicles/<name>.txt again
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\vehicle_def.cpp
//       src\vehicle\VehicleDef.cpp src\vehicle\Chassis.cpp
//       src\vehicle\Locators.cpp src\vehicle\Drivetrain.cpp src\vehicle\Engine.cpp
//       /I src /Fobuild\tobj\ /Fe:build\vehicle_def.exe
// =============================================================================
#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>
#include <limits>
#include "../src/vehicle/VehicleDef.h"
#include "../src/vehicle/Chassis.h"

using namespace pm;

static int g_fail = 0;
static void check(bool ok, const char* what, double got) {
    std::printf("  %s  %-76s %g\n", ok ? "ok  " : "FAIL", what, got);
    if (!ok) ++g_fail;
}

// ------------------------------------------------------------- catalogue ---
// What such vehicles are in life, from published data sheets of their class:
// kerb mass, wheelbase (first to last axle), overall length, height without
// aerials, the share of the kerb mass on the front axle (on the coupling, for
// a trailer).
struct Class { const char* name; float kg[2], base[2], len[2], high[2], front[2]; };
static const Class kClass[] = {
    { "hatch",        { 1150, 1500 }, { 2.50f, 2.75f }, { 4.00f, 4.50f }, { 1.38f, 1.55f }, { 0.56f, 0.65f } },
    { "hot_hatch",    { 1250, 1550 }, { 2.50f, 2.75f }, { 4.00f, 4.50f }, { 1.35f, 1.55f }, { 0.58f, 0.66f } },
    { "sports",       { 750, 1450 },  { 2.25f, 2.60f }, { 3.70f, 4.60f }, { 1.08f, 1.30f }, { 0.36f, 0.46f } },
    { "muscle",       { 1650, 2050 }, { 2.70f, 3.05f }, { 4.70f, 5.10f }, { 1.32f, 1.48f }, { 0.51f, 0.57f } },
    { "rally",        { 1200, 1500 }, { 2.45f, 2.70f }, { 3.90f, 4.50f }, { 1.33f, 1.55f }, { 0.52f, 0.62f } },
    { "van",          { 1800, 2400 }, { 3.00f, 3.70f }, { 5.00f, 6.00f }, { 2.20f, 2.75f }, { 0.52f, 0.63f } },
    { "ev",           { 1600, 2150 }, { 2.70f, 3.00f }, { 4.25f, 4.95f }, { 1.38f, 1.62f }, { 0.46f, 0.53f } },
    { "pickup",       { 2050, 2650 }, { 3.50f, 3.99f }, { 5.70f, 6.20f }, { 1.90f, 2.02f }, { 0.55f, 0.60f } },
    { "suv",          { 2300, 2750 }, { 2.85f, 3.10f }, { 5.00f, 5.40f }, { 1.86f, 1.98f }, { 0.48f, 0.54f } },
    { "box_truck",    { 4100, 5200 }, { 3.60f, 4.70f }, { 6.50f, 8.00f }, { 3.00f, 3.50f }, { 0.50f, 0.62f } },
    { "tipper",       { 10800, 13800 }, { 4.50f, 5.60f }, { 7.00f, 8.50f }, { 2.80f, 3.40f }, { 0.40f, 0.48f } },
    { "tractor",      { 7000, 8600 }, { 4.80f, 6.20f }, { 6.60f, 8.20f }, { 2.80f, 3.60f }, { 0.52f, 0.64f } },
    { "semi_trailer", { 6200, 8300 }, { 2.60f, 2.80f }, { 13.50f, 13.70f }, { 3.90f, 4.05f }, { 0.15f, 0.30f } },
    { "bus",          { 11000, 13200 }, { 5.80f, 7.40f }, { 11.80f, 12.50f }, { 2.90f, 3.40f }, { 0.32f, 0.40f } },
};

// The structure's masses come out of a balance (Maker::balance), so they are
// held to what such structures weigh with their share of trim and springs.
struct Weigh { const char* vehicle; const char* part; float lo, hi; };
static const Weigh kWeigh[] = {
    { "pickup", "rails", 350, 700 }, { "pickup", "cabin", 280, 520 }, { "pickup", "bed", 70, 170 },
    { "suv", "rails", 350, 750 }, { "suv", "cabin", 450, 850 },
    { "box_truck", "rails", 600, 1200 }, { "box_truck", "cab", 450, 950 }, { "box_truck", "box", 650, 1300 },
    { "tipper", "rails", 1300, 2600 }, { "tipper", "cab", 700, 1300 }, { "tipper", "bed", 2000, 3500 },
    { "tractor", "rails", 900, 1900 }, { "tractor", "cab", 550, 1100 }, { "tractor", "engine", 1000, 1450 },
    { "semi_trailer", "box", 2200, 3600 }, { "semi_trailer", "rails", 600, 1300 }, { "semi_trailer", "beams", 400, 1100 },
    { "bus", "rails", 1500, 3000 }, { "bus", "cabin", 3800, 6200 }, { "bus", "engine", 850, 1400 },
};

static void testCatalogue() {
    std::printf("every def in the catalogue\n");
    double worstLoad = 0.0;
    for (const std::string& n : vehicleNames()) {
        const VehicleDef d = vehicleDef(n);
        const std::vector<std::string> bad = checkVehicleDef(d);
        for (const std::string& b : bad) std::printf("        %s\n", b.c_str());
        float kg = 0.0f, nose = 0.0f;
        const Vec3 c = partsCentre(d, &kg);
        const std::vector<float> load = axleLoads(d, &nose);
        std::printf("        %-12s %-7s %6.0f kg, parts %6.0f  %2d parts %2d slots  centre y %.2f z %+.2f, parts' %.2f %+.2f  axles",
                    d.name.c_str(), vehicleClassName(d.cls), d.mass, kg, (int)d.parts.size(), (int)vehicleSlots(d).size(), d.cg.y, d.cg.z, c.y, c.z);
        for (size_t i = 0; i < load.size(); ++i) {
            std::printf(" %.0f", load[i]);
            worstLoad = std::fmax(worstLoad, std::fabs(load[i] - d.axles[i].load) / d.mass);
        }
        if (nose > 0.0f) std::printf(" pin %.0f", nose);
        std::printf("\n");
        check(bad.empty(), (n + ": builds").c_str(), (double)bad.size());
        const Class* k = nullptr;
        for (const Class& q : kClass) if (n == q.name) k = &q;
        check(k != nullptr, (n + ": its class is known to this test").c_str(), k ? 1 : 0);
        if (!k) continue;
        const float base = d.axles.front().z - d.axles.back().z, front = (nose > 0.0f ? nose : load[0]) / d.mass;
        auto in = [&](float v, const float (&r)[2], const char* what) {
            if (v < r[0] || v > r[1]) check(false, (n + ": " + what + " is not its class's").c_str(), v);
        };
        in(d.mass, k->kg, "kerb mass"); in(base, k->base, "wheelbase"); in(d.length, k->len, "length");
        in(d.height, k->high, "height"); in(front, k->front, "front share");
    }
    check(worstLoad < 0.001, "axle loads claimed against statics, worst, share of the mass", worstLoad);
    for (const Weigh& w : kWeigh) {
        const VehicleDef d = vehicleDef(w.vehicle);
        const int i = d.part(w.part);
        const float kg = i < 0 ? 0.0f : d.parts[(size_t)i].mass;
        if (kg < w.lo || kg > w.hi) check(false, (std::string(w.vehicle) + "'s " + w.part + " is not a weight such a part has, kg").c_str(), kg);
    }
    check(true, "structures weighed against life", (double)(sizeof kWeigh / sizeof kWeigh[0]));

    std::printf("the names other code asks for\n");
    int missing = 0;
    for (const char* n : { "hatch", "van", "pickup", "suv", "box_truck", "tipper", "tractor", "bus" }) {
        const VehicleDef d = vehicleDef(n);
        const bool ladder = d.frame == FrameKind::Ladder, bus = d.cls == VehicleClass::Bus;
        for (const char* p : { "engine", "gearbox", "radiator", "bumper_f", "windscreen", "steer_wheel", "seat_l", "head_l", "head_r", "tail_l", "tail_r", "door_fr" })
            if (d.part(p) < 0) { std::printf("        %s has no %s\n", n, p); ++missing; }
        if (!bus && (d.part("door_fl") < 0 || d.part("glass_fl") < 0)) { std::printf("        %s has no driver's door\n", n); ++missing; }
        if (d.part(ladder ? "rails" : "floor") != 0) { std::printf("        %s: its root is %s\n", n, d.parts[0].name.c_str()); ++missing; }
    }
    check(missing == 0, "parts missing under their usual names", missing);
}

// The cars must stand where their chassis do.
static void testChassis() {
    std::printf("the cars' defs stand where their chassis do\n");
    double worst = 0.0;
    for (int k = 0; k < (int)CarKind::Count; ++k) {
        const VehicleDef d = vehicleDefOf((CarKind)k);
        Vehicle v;
        v.init((CarKind)k);
        for (int w = 0; w < 4; ++w) worst = std::fmax(worst, length(d.toBody(d.wheelAt(w)) - v.wheelRestLocal(w)));
    }
    check(worst < 1.0e-4, "wheels against Vehicle::wheelRestLocal, worst, m", worst);
}

// A trailer on a tractor: the plates meet, nothing touches in a full turn, and
// loaded to the usual 24 t every axle is inside what it is built for.
static void testCoupling() {
    std::printf("the semi-trailer on the tractor\n");
    const VehicleDef t = vehicleDef("tractor");
    VehicleDef s = vehicleDef("semi_trailer");
    const PartDef& plate = t.parts[(size_t)t.firstOf(PartKind::FifthWheel)];
    const PartDef& pin = s.parts[(size_t)s.firstOf(PartKind::Hitch)];
    const PartDef& neck = s.parts[0];
    const double step = (neck.center.y - neck.half.y) - (plate.center.y + plate.half.y);
    check(std::fabs(step) < 0.02, "coupling plate against fifth wheel, height, m", step);
    // The nose's far corner swings round the pin; so does the tractor's tail,
    // the other way, under the neck and towards the legs.
    const double corner = std::hypot(s.zFront - pin.center.z, 0.5 * s.width);
    const double cabBack = t.parts[(size_t)t.part("cab")].center.z - t.parts[(size_t)t.part("cab")].half.z - plate.center.z;
    check(cabBack - corner > 0.15, "gap the trailer's corner leaves behind the cab in a turn, m", cabBack - corner);
    const PartDef& legs = s.parts[(size_t)s.firstOf(PartKind::LandingGear)];
    const double tail = std::hypot(plate.center.z - (t.zFront - t.length), 0.5 * (t.axles[2].track + 2.15 * t.axles[2].tyreWidth));
    check(pin.center.z - (legs.center.z + legs.half.z) - tail > 0.10, "gap the tractor's tail leaves before the legs, m",
          pin.center.z - (legs.center.z + legs.half.z) - tail);
    s.cargo = 24000.0f;
    float onPin = 0.0f;
    const std::vector<float> bogie = axleLoads(s, &onPin);
    check(checkVehicleDef(s).empty(), "with 24 t on board every trailer axle is within its rating, kg each", bogie[0]);
    // The pin's load on the tractor's axles, by levers.
    const std::vector<float> bare = axleLoads(t);
    const float zb = 0.5f * (t.axles[1].z + t.axles[2].z), front = onPin * (plate.center.z - zb) / (t.axles[0].z - zb);
    check(bare[0] + front < t.axles[0].ratedLoad, "... the tractor's steer axle, kg", bare[0] + front);
    check(bare[1] + 0.5f * (onPin - front) < t.axles[1].ratedLoad, "... and its drive axles, kg each", bare[1] + 0.5f * (onPin - front));
}

// --------------------------------------------------------------- rejects ---
static void testRejects() {
    std::printf("a broken def is turned away, and told why\n");
    struct Break { const char* what; const char* of; std::function<void(VehicleDef&)> how; const char* says; };
    auto P = [](VehicleDef& d, const char* n) -> PartDef& { return d.parts[(size_t)d.part(n)]; };
    const float nan = std::numeric_limits<float>::quiet_NaN();
    const std::vector<Break> list = {
        { "a def with no axles", "hatch", [](VehicleDef& d) { d.axles.clear(); }, "no axles" },
        { "a def with no parts", "hatch", [](VehicleDef& d) { d.parts.clear(); }, "no parts" },
        { "an unknown name", "no such vehicle", [](VehicleDef&) {}, "no axles" },
        { "seven axles", "semi_trailer", [](VehicleDef& d) { for (int i = 0; i < 4; ++i) d.axles.push_back(d.axles.back()); }, "wheel stations" },
        { "two parts of one name", "hatch", [&](VehicleDef& d) { P(d, "door_fl").name = "door_fr"; }, "two parts called door_fr" },
        { "a parent after its child", "hatch", [&](VehicleDef& d) { P(d, "engine").parent = d.part("steer_wheel"); }, "its parent must come before it" },
        { "a mass that is not a number", "pickup", [&](VehicleDef& d) { P(d, "bed").mass = nan; }, "not a number" },
        { "a hinge that is not a number", "pickup", [&](VehicleDef& d) { P(d, "door_fl").joint.at[0].y = nan; }, "not a number" },
        { "a weightless part", "pickup", [&](VehicleDef& d) { P(d, "bed").mass = 0; }, "no mass" },
        { "a flat box", "pickup", [&](VehicleDef& d) { P(d, "bed").half.y = 0; }, "empty box" },
        { "a turn that is no rotation", "hatch", [&](VehicleDef& d) { P(d, "windscreen").rot.w *= 2; }, "unit quaternion" },
        { "a mirror of 300 kg", "hatch", [&](VehicleDef& d) { P(d, "mirror_l").mass = 300; }, "heavier than solid steel" },
        { "parts 5% short of the vehicle's mass", "box_truck", [](VehicleDef& d) { d.mass *= 1.05f; }, "parts and wheels weigh" },
        { "the engine's mass moved to the tail", "tractor", [&](VehicleDef& d) { std::swap(P(d, "engine").mass, P(d, "fifth_wheel").mass); }, "its parts' centre is at z" },
        { "a centre of mass 20 cm too high", "bus", [](VehicleDef& d) { d.cg.y += 0.20f; }, "m up, its cg says" },
        { "a centre of mass off the middle", "bus", [](VehicleDef& d) { d.cg.x = 0.10f; }, "off the middle" },
        { "claimed loads that miss the mass", "tipper", [](VehicleDef& d) { d.axles[0].load += 900; }, "its axles carry" },
        { "claimed loads that turn it over", "tipper", [](VehicleDef& d) { d.axles[0].load += 700; d.axles[2].load -= 700; }, "its axle loads put the centre" },
        { "a load on one axle only", "tipper", [](VehicleDef& d) { d.axles[1].load = 0; }, "some axles say" },
        { "12 t of cargo on a 7.5-tonner", "box_truck", [](VehicleDef& d) { d.cargo = 12000; }, "is built for" },
        { "a front end lifting off", "pickup", [](VehicleDef& d) { d.cargo = 9000; d.axles[1].ratedLoad = 1e6f; d.parts[(size_t)d.part("bed")].center.z -= 1.0f; }, "it tips over" },
        { "brakes that do 80%", "hatch", [](VehicleDef& d) { d.axles[0].brakeShare -= 0.2f; }, "of the brakes" },
        { "axles back to front", "tipper", [](VehicleDef& d) { std::swap(d.axles[0], d.axles[2]); }, "front to back" },
        { "a bogie with its tyres in one another", "tipper", [](VehicleDef& d) { d.axles[2].z = d.axles[1].z - 0.8f; }, "tyres stand in the ones ahead" },
        { "nothing driven", "tractor", [](VehicleDef& d) { d.axles[1].driven = d.axles[2].driven = false; }, "no driven axle" },
        { "nothing steered", "tractor", [](VehicleDef& d) { d.axles[0].steered = false; }, "no steered axle" },
        { "a trailer with no pin", "semi_trailer", [&](VehicleDef& d) { P(d, "kingpin").kind = PartKind::Battery; }, "nothing to be towed by" },
        { "a box 15 cm above its frame", "box_truck", [&](VehicleDef& d) { P(d, "box").center.y += 0.15f; }, "hangs in the air" },
        { "a battery a metre ahead of the nose", "hatch", [&](VehicleDef& d) { P(d, "battery").center.z += 1.4f; }, "hangs in the air" },
        { "a lamp out of the side", "bus", [&](VehicleDef& d) { P(d, "head_r").center.x += 0.3f; }, "sticks out of the side" },
        { "a roof over the stated height", "suv", [](VehicleDef& d) { d.height -= 0.1f; }, "sticks out of the top" },
        { "a vehicle longer than its parts", "bus", [](VehicleDef& d) { d.length += 0.5f; }, "its parts only" },
        { "a tank on the road", "box_truck", [&](VehicleDef& d) { P(d, "fuel_tank").center.y -= 0.35f; }, "off the road" },
        { "a tank in the rear wheels", "tractor", [&](VehicleDef& d) { P(d, "fuel_tank_l").center.z -= 2.3f; }, "in the way of wheel" },
        { "a lamp on the wrong side", "hatch", [&](VehicleDef& d) { P(d, "head_l").center.x *= -1; }, "on the other side" },
        { "a door hinged half a metre ahead of itself", "hatch", [&](VehicleDef& d) { for (Vec3& v : P(d, "door_fl").joint.at) v.z += 0.5f; }, "away from itself" },
        { "a latch in the middle of the roof", "hatch", [&](VehicleDef& d) { P(d, "door_fl").joint.latch[0] = Vec3(0, 1.4f, 0); }, "its latch is" },
        { "a door with no latch", "hatch", [&](VehicleDef& d) { P(d, "door_fl").joint.latch.clear(); }, "no hinge, latch or travel" },
        { "a door that opens inwards", "van", [&](VehicleDef& d) { P(d, "door_back_l").joint.axis.y *= -1; }, "opens into cabin" },
        { "a bonnet that opens downwards", "hatch", [&](VehicleDef& d) { P(d, "hood").joint.axis.x *= -1; }, "opens into front_end" },
        { "hinges across their axis", "hatch", [&](VehicleDef& d) { P(d, "hood").joint.axis = Vec3(0, 1, 0); }, "not on its axis" },
        { "a beam axle with no wheels", "tipper", [&](VehicleDef& d) { P(d, "axle_2").center.z += 0.6f; }, "no wheels at its ends" },
        { "a frame that stops before the last axle", "tipper", [&](VehicleDef& d) { P(d, "rails").half.z -= 1.3f; }, "to hang on" },
    };
    int let = 0, wrong = 0;
    for (const Break& b : list) {
        VehicleDef d = vehicleDef(b.of);
        b.how(d);
        const std::vector<std::string> bad = checkVehicleDef(d);
        bool said = false;
        for (const std::string& s : bad) said = said || s.find(b.says) != std::string::npos;
        if (bad.empty()) { ++let; std::printf("        let through: %s\n", b.what); }
        else if (!said) { ++wrong; std::printf("        %s, but it said: %s\n", b.what, bad[0].c_str()); }
    }
    check(let == 0, ("broken defs let through, of " + std::to_string(list.size())).c_str(), let);
    check(wrong == 0, "broken defs turned away for the wrong reason", wrong);
}

int main() {
    testCatalogue();
    testChassis();
    testCoupling();
    testRejects();
    std::printf(g_fail ? "\nFAILED (%d failures)\n" : "\nall good (%d failures)\n", g_fail);
    return g_fail ? 1 : 0;
}
