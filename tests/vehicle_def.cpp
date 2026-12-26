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
//       src\vehicle\VehicleDef.cpp src\vehicle\VehicleFile.cpp src\vehicle\Chassis.cpp
//       src\vehicle\Locators.cpp src\vehicle\Drivetrain.cpp src\vehicle\Engine.cpp
//       /I src /Fobuild\tobj\ /Fe:build\vehicle_def.exe
// =============================================================================
#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>
#include <limits>
#include <filesystem>
#include <fstream>
#include <sstream>
#include "../src/vehicle/VehicleDef.h"
#include "../src/vehicle/VehicleFile.h"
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

// What somebody making a model for a slot is told: where, how big, which way
// is out.
static void testSlots() {
    std::printf("the slots: a place, room and sides to close\n");
    int none = 0, off = 0, doors = 0, open = 0;
    float over = 1.0e9f, away = 0.0f;
    for (const std::string& n : vehicleNames()) {
        const VehicleDef d = vehicleDef(n);
        const std::vector<VehicleSlot> slots = vehicleSlots(d);
        uint8_t seen = 0;
        for (const VehicleSlot& s : slots) {
            if (!(s.hi.x > s.lo.x && s.hi.y > s.lo.y && s.hi.z > s.lo.z)) ++none;
            if (s.wheel >= 0) { if (s.shut != SlotRight || std::fabs(s.hi.y + s.lo.y) > 1.0e-5f) ++off; continue; }
            const PartDef& p = d.parts[(size_t)s.part];
            if (p.rot.w > 0.9999f) seen |= s.shut;
            // A hinge stands at the room's edge, a hand off it at most.
            const Vec3 in(clampf(0.0f, s.lo.x, s.hi.x), clampf(0.0f, s.lo.y, s.hi.y), clampf(0.0f, s.lo.z, s.hi.z));
            away = std::fmax(away, length(in));
            if (p.kind != PartKind::Door || p.half.z < p.half.x) continue;
            for (const PartDef& w : d.parts) {
                if (w.parent != s.part || w.kind != PartKind::SideWindow) continue;
                ++doors;
                over = std::fmin(over, s.origin.y + s.hi.y - (w.center.y + w.half.y));
            }
        }
        for (uint8_t side : { SlotLeft, SlotRight, SlotTop, SlotBack, SlotFront }) if (!(seen & side)) { std::printf("        nobody closes %s from side %d\n", n.c_str(), side); ++open; }
    }
    check(none == 0, "slots with no room", none);
    check(off == 0, "wheels not about their middle, outside at +X", off);
    check(away < 0.10f, "furthest a slot's origin is from its room, m", away);
    check(doors > 20 && over > 0.03f, "least of a door's frame over its glass, m", over);
    check(open == 0, "sides of a vehicle nobody has to close", open);
}

// The cars must stand where their chassis do.
static void testChassis() {
    std::printf("the cars' defs stand where their chassis do\n");
    double worst = 0.0;
    for (int k = 0; k < (int)CarKind::Count; ++k) {
        const VehicleDef d = vehicleDefOf((CarKind)k);
        Vehicle v;
        v.init(carSpec((CarKind)k), skeletonSheet((CarKind)k));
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
        { "a diesel of seventeen gears", "tractor", [](VehicleDef& d) { d.diesel.gears = kMaxGears + 1; }, "do not make an engine and a box" },
        { "a diesel with more power than its torque gives", "bus", [](VehicleDef& d) { d.diesel.powerKW *= 2.0f; }, "Nm at 2200 rpm are less" },
        { "brakes that take two seconds", "tipper", [](VehicleDef& d) { d.brakeDelay = 2.0f; }, "steering lock or brake delay" },
        { "wheels that turn right round", "tipper", [](VehicleDef& d) { d.steerLock = 1.8f; }, "steering lock or brake delay" },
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
        { "an engine up against the bonnet", "hatch", [&](VehicleDef& d) { P(d, "engine").center.y += 0.05f; }, "under hood, it needs" },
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

// ------------------------------------------------------------------ text ---
static std::string slurp(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

static bool sameBits(const VehicleDef& a, const VehicleDef& b, std::string& why) {
    auto v3 = [](const Vec3& p, const Vec3& q) { return p.x == q.x && p.y == q.y && p.z == q.z; };
    auto all = [&](const std::vector<Vec3>& p, const std::vector<Vec3>& q) {
        if (p.size() != q.size()) return false;
        for (size_t i = 0; i < p.size(); ++i) if (!v3(p[i], q[i])) return false;
        return true;
    };
    if (a.name != b.name || a.cls != b.cls || a.frame != b.frame || a.mass != b.mass || !v3(a.cg, b.cg) || a.length != b.length || a.width != b.width ||
        a.height != b.height || a.clearance != b.clearance || a.zFront != b.zFront || a.hasPowertrain != b.hasPowertrain || a.cargo != b.cargo ||
        (a.hasPowertrain && a.powertrain != b.powertrain) || a.steerLock != b.steerLock || a.brakeDelay != b.brakeDelay) { why = "the head"; return false; }
    const DieselDrive &e = a.diesel, &f = b.diesel;
    if (e.litres != f.litres || e.torque != f.torque || e.torqueFrom != f.torqueFrom || e.torqueTo != f.torqueTo || e.powerKW != f.powerKW || e.ratedRpm != f.ratedRpm ||
        e.engineBrakeKW != f.engineBrakeKW || e.gears != f.gears || e.firstGear != f.firstGear || e.topGear != f.topGear || e.finalDrive != f.finalDrive || e.converter != f.converter) { why = "the diesel"; return false; }
    if (a.axles.size() != b.axles.size() || a.parts.size() != b.parts.size()) { why = "a count"; return false; }
    for (size_t i = 0; i < a.axles.size(); ++i) {
        const AxleDef &p = a.axles[i], &q = b.axles[i];
        if (p.z != q.z || p.track != q.track || p.tyreRadius != q.tyreRadius || p.tyreWidth != q.tyreWidth || p.dual != q.dual || p.steered != q.steered ||
            p.driven != q.driven || p.steerShare != q.steerShare || p.brakeShare != q.brakeShare || p.handbrake != q.handbrake || p.load != q.load ||
            p.ratedLoad != q.ratedLoad || p.suspension != q.suspension || p.wheelMass != q.wheelMass) { why = "axle " + std::to_string(i); return false; }
    }
    for (size_t i = 0; i < a.parts.size(); ++i) {
        const PartDef &p = a.parts[i], &q = b.parts[i];
        const PartJoint &j = p.joint, &k = q.joint;
        if (p.name != q.name || p.kind != q.kind || p.parent != q.parent || !v3(p.center, q.center) || !v3(p.half, q.half) || p.rot.x != q.rot.x ||
            p.rot.y != q.rot.y || p.rot.z != q.rot.z || p.rot.w != q.rot.w || p.mass != q.mass || p.material != q.material || p.strength != q.strength ||
            p.side != q.side || j.kind != k.kind || j.strength != k.strength || !v3(j.axis, k.axis) || j.open != k.open || j.latchStrength != k.latchStrength ||
            !all(j.at, k.at) || !all(j.latch, k.latch)) { why = p.name; return false; }
    }
    return true;
}

static void testText(bool write) {
    std::printf("a def as text\n");
    int defs = 0, texts = 0, files = 0;
    std::string err;
    for (const std::string& n : vehicleNames()) {
        const VehicleDef d = vehicleDef(n);
        const std::string t = writeVehicleDef(d), path = "assets/vehicles/" + n + ".txt";
        VehicleDef e;
        std::string why;
        if (!readVehicleDef(t, e, err)) { std::printf("        %s: %s\n", n.c_str(), err.c_str()); ++defs; ++texts; }
        else {
            if (!sameBits(d, e, why)) { std::printf("        %s comes back different: %s\n", n.c_str(), why.c_str()); ++defs; }
            if (writeVehicleDef(e) != t) ++texts;
        }
        if (write && !saveVehicleFile(path, d)) std::printf("        could not write %s\n", path.c_str());
        if (slurp(path) != t) { std::printf("        %s is not what the catalogue says (vehicle_def.exe --write)\n", path.c_str()); ++files; }
        VehicleDef f;
        if (!loadVehicleFile(path, f, err)) { std::printf("        %s\n", err.c_str()); ++files; }
    }
    check(defs == 0, "defs that came back different, to the last bit", defs);
    check(texts == 0, "texts that came back different, to the letter", texts);
    check(files == 0, "files in assets/vehicles that are not the catalogue's", files);

    // Mistakes a person makes, each with the line it is on and what it says.
    struct Slip { const char* from; const char* to; const char* says; };
    const Slip slips[] = {
        { "vehicle 1", "vehicel 1", "starts with" }, { "vehicle 1", "vehicle 7", "version 1" },
        { "class truck", "class lorry", "no \"lorry\" here; one of: car suv" }, { "mass 4700", "mass heavy", "\"heavy\" is not a number" },
        { "mass 4700", "mass", "takes one number, 0 given" }, { "cg 0 1.08", "cg 1.08", "takes three numbers, 2 given" },
        { "mass 4700", "mass nan", "is not a number" }, { "mass 4700", "weight 4700", "says nothing about a vehicle" },
        { "    gears 6 6.37 0.78", "    gears 6.5 6.37 0.78", "\"6.5\" is not a number of gears" }, { "diesel 4.6", "diesel 0", "no litres" },
        { "    final 3.9", "    final drive 3.9", "takes one number, 2 given" }, { "brake_delay 0.25", "brake_delay .25s", "\".25s\" is not a number" },
        { "    dual", "    dual 2", "takes nothing" }, { "    drive", "    driven", "says nothing about an axle" },
        { "part engine", "part cab", "a second part called cab" }, { "    kind engine", "    kind motor", "no \"motor\" here" },
        { "    on engine", "    on motor", "no part called motor above gearbox" }, { "    on engine", "    on gearbox", "cannot be on itself" },
        { "    of iron", "    of cheese", "no \"cheese\" here" }, { "    side left", "    side near", "left or right" },
        { "    held hinged 18000", "    held hinged", "how and how many N, 1 given" }, { "    open 1.2", "    opens 1.2", "says nothing about a part" },
    };
    const std::string good = writeVehicleDef(vehicleDef("box_truck"));
    int missed = 0;
    for (const Slip& s : slips) {
        const size_t at = good.find(std::string(s.from) + (std::string(s.from).find("cg") == 0 ? "" : "\n"));
        if (at == std::string::npos) { std::printf("        the text has no \"%s\"\n", s.from); ++missed; continue; }
        std::string t = good;
        t.replace(at, std::string(s.from).size(), s.to);
        int line = 1;
        for (size_t i = 0; i < at; ++i) line += good[i] == '\n';
        VehicleDef d;
        const bool read = readVehicleDef(t, d, err);
        const std::string where = "line " + std::to_string(line) + ": ";
        if (read || err.find(where) != 0 || err.find(s.says) == std::string::npos) {
            std::printf("        \"%s\" on line %d: %s\n", s.to, line, read ? "read without a word" : err.c_str());
            ++missed;
        }
    }
    check(missed == 0, ("mistakes not named with their line, of " + std::to_string(sizeof slips / sizeof slips[0])).c_str(), missed);
}

// A vehicle nobody wrote code for: words and numbers only.
static void testByHand() {
    std::printf("a vehicle made in a text editor\n");
    const char* text =
        "vehicle 1          # a garden trailer: a deck, one axle and a drawbar\n"
        "name cart\n"
        "class trailer\n"
        "frame ladder\n"
        "powertrain none\n"
        "mass 620\n"
        "cg 0 0.66 0.123\n"
        "size 4.9 1.9 1.0\n"
        "clearance 0.3\n"
        "front 3.0\n"
        "\n"
        "axle 0\n"
        "  track 1.62\n  tyre 0.32 0.2\n  brake 1\n  rated 1500\n  spring solid_leaf\n  wheel 30\n"
        "part rails\n  kind frame\n  at 0 0.62 0.45\n  half 0.4 0.06 2.35\n  kg 210\n  of high_steel\n"
        "part deck\n  kind flat_bed\n  on rails\n  at 0 0.84 -0.1\n  half 0.95 0.16 1.8\n  kg 280\n  of steel\n  held bolted 20000\n"
        "part axle_0\n  kind axle\n  on rails\n  at 0 0.32 0\n  half 0.68 0.05 0.05\n  kg 60\n  of iron\n  held mounted 40000\n"
        "part tow_eye\n  kind hitch\n  on rails\n  at 0 0.62 2.9\n  half 0.06 0.05 0.1\n  kg 6\n  of steel\n  held bolted 60000\n"
        "part tail_l\n  kind tail_lamp\n  on deck\n  at -0.8 0.74 -1.88\n  half 0.1 0.05 0.03\n  kg 2\n  of plastic\n  side left\n  held bolted 1000\n"
        "part tail_r\n  kind tail_lamp\n  on deck\n  at 0.8 0.74 -1.88\n  half 0.1 0.05 0.03\n  kg 2\n  of plastic\n  side right\n  held bolted 1000\n";
    VehicleDef d;
    std::string err;
    const bool read = readVehicleDef(text, d, err);
    if (!read) std::printf("        %s\n", err.c_str());
    check(read, "it reads", read);
    const std::vector<std::string> bad = checkVehicleDef(d);
    for (const std::string& b : bad) std::printf("        %s\n", b.c_str());
    check(bad.empty(), "and can be built", (double)bad.size());
    float nose = 0.0f;
    const std::vector<float> load = axleLoads(d, &nose);
    check(!load.empty() && nose > 0.04f * d.mass && nose < 0.15f * d.mass, "a drawbar's usual share of it on the eye, 4 to 15%, kg", nose);
}

// One wheel behind the other: the same text, the same checks, and the car's
// chassis has to turn it away rather than give it four wheels.
static void testSingleTrack() {
    std::printf("a motorcycle\n");
    const char* text =
        "vehicle 1\n"
        "name plain_600\n"
        "class motorcycle\n"
        "frame ladder\n"
        "mass 190\n"
        "cg 0 0.5 0.02\n"
        "size 2.05 0.72 1.12\n"
        "clearance 0.13\n"
        "front 1.03\n"
        "motor 0.6\n"
        "  cylinders 4 inline\n  torque 64 9500\n  power_at 11500\n  limiter 13000\n  gears 6 2.75 1\n  final 5.8\n"
        "axle 0.7\n  single\n  tyre 0.3 0.12\n  steer 1\n  brake 0.7\n  rated 180\n  spring fork\n  wheel 14\n"
        "axle -0.7\n  single\n  tyre 0.31 0.18\n  drive\n  brake 0.3\n  rated 250\n  spring swing_arm\n  wheel 17\n"
        "part frame\n  kind frame\n  at 0 0.62 0.02\n  half 0.13 0.2 0.36\n  kg 32\n  of aluminium\n"
        "part engine\n  kind engine\n  on frame\n  at 0 0.4 0.06\n  half 0.2 0.2 0.2\n  kg 62\n  of aluminium\n  held bolted 60000\n"
        "part fork\n  kind fork\n  on frame\n  at 0 0.6 0.56\n  half 0.1 0.3 0.2\n  kg 15\n  of aluminium\n  held bolted 50000\n"
        "part arm\n  kind swing_arm\n  on engine\n  at 0 0.34 -0.42\n  half 0.12 0.05 0.28\n  kg 9\n  of aluminium\n  held bolted 50000\n"
        "part bars\n  kind handlebar\n  on fork\n  at 0 0.93 0.45\n  half 0.36 0.05 0.06\n  kg 6\n  of aluminium\n  held bolted 9000\n"
        "part tank\n  kind fuel_tank\n  on frame\n  at 0 0.86 0.14\n  half 0.15 0.1 0.22\n  kg 15\n  of steel\n  held bolted 9000\n"
        "part seat\n  kind seat\n  on frame\n  at 0 0.8 -0.36\n  half 0.13 0.05 0.28\n  kg 7\n  of plastic\n  held bolted 6000\n"
        "part tail\n  kind fairing\n  on seat\n  at 0 0.86 -0.8\n  half 0.09 0.06 0.2\n  kg 3\n  of plastic\n  held bolted 2000\n"
        "part screen\n  kind fairing\n  on fork\n  at 0 0.96 0.65\n  half 0.16 0.14 0.15\n  kg 4\n  of plastic\n  held bolted 2000\n"
        "part pipe\n  kind exhaust\n  on engine\n  at 0.17 0.4 -0.38\n  half 0.05 0.07 0.3\n  kg 6\n  of steel\n  side right\n  held bolted 6000\n";
    VehicleDef d;
    std::string err;
    const bool read = readVehicleDef(text, d, err);
    if (!read) std::printf("        %s\n", err.c_str());
    check(read, "it reads", read);
    const std::vector<std::string> bad = checkVehicleDef(d);
    for (const std::string& b : bad) std::printf("        %s\n", b.c_str());
    check(bad.empty(), "and can be built", (double)bad.size());
    check(d.wheelCount() == 2 && d.wheelAt(0).x == 0.0f && d.wheelAt(1).z == -0.7f, "two wheels, both in the middle", d.wheelCount());
    int wheels = 0;
    for (const VehicleSlot& s : vehicleSlots(d)) wheels += s.wheel >= 0;
    check(wheels == 2, "a slot for each", wheels);
    VehicleDef again;
    const std::string out = writeVehicleDef(d);
    check(readVehicleDef(out, again, err) && writeVehicleDef(again) == out && again.motor.cylinders == 4 && again.axles[1].single, "written and read, the same", 1);
    Vehicle car;
    check(!car.init(d), "the car's chassis turns it away", 0);
    d.axles[1].single = false;
    check(!checkVehicleDef(d).empty(), "a single wheel and a pair on one vehicle is a mistake", (double)checkVehicleDef(d).size());
    d.axles[1].single = true;
    d.motor.cylinders = 0;
    check(!checkVehicleDef(d).empty(), "and so is an engine of no cylinders", (double)checkVehicleDef(d).size());
}

// A file is a vehicle: nobody has to tell the code.
static void testNamed() {
    std::printf("a vehicle by its file\n");
    namespace fs = std::filesystem;
    const fs::path dir = fs::temp_directory_path() / "pm_vehicle_named";
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir, ec);
    const std::string root = dir.string();
    std::string err;
    VehicleDef d = vehicleDef("pickup");
    d.name = "farm_pickup";
    saveVehicleFile(root + "/farm_pickup.txt", d);
    const std::vector<std::string> names = allVehicleNames(root);
    check(names.size() == vehicleNames().size() + 1 && names.back() == "farm_pickup", "a new file is one more name", (double)names.size());
    const VehicleDef a = vehicleNamed("farm_pickup", err, root);
    check(err.empty() && a.parts.size() == d.parts.size() && a.axles.size() == 2, "and that vehicle, parts", (double)a.parts.size());
    d = vehicleDef("hatch");
    d.brakeDelay = 0.125f;
    saveVehicleFile(root + "/hatch.txt", d);
    check(vehicleNamed("hatch", err, root).brakeDelay == 0.125f, "a file goes before the catalogue", 0.125);
    check(vehicleNamed("van", err, root).axles.size() == 2 && err.empty(), "without a file, the catalogue's", 2);
    saveVehicleFile(root + "/other.txt", d);
    check(vehicleNamed("other", err, root).axles.empty() && !err.empty(), "a file under another's name is refused", 0);
    check(vehicleNamed("nothing", err, root).axles.empty() && !err.empty(), "and so is a name nobody has", 0);
    fs::remove_all(dir, ec);
}

int main(int argc, char** argv) {
    testNamed();
    testCatalogue();
    testSlots();
    testChassis();
    testCoupling();
    testRejects();
    testText(argc > 1 && !std::strcmp(argv[1], "--write"));
    testByHand();
    testSingleTrack();
    std::printf(g_fail ? "\nFAILED (%d failures)\n" : "\nall good (%d failures)\n", g_fail);
    return g_fail ? 1 : 0;
}
