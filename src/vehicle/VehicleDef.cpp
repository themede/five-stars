// =============================================================================
//  VehicleDef.cpp - see VehicleDef.h.
// =============================================================================
#include "VehicleDef.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include "Chassis.h"
#include "Locators.h"

namespace pm {

// ---------------------------------------------------------------- lookups ---
int VehicleDef::part(const char* partName) const {
    for (size_t i = 0; i < parts.size(); ++i)
        if (parts[i].name == partName) return (int)i;
    return -1;
}

int VehicleDef::firstOf(PartKind k, int side) const {
    for (size_t i = 0; i < parts.size(); ++i)
        if (parts[i].kind == k && (side == 2 || parts[i].side == side)) return (int)i;
    return -1;
}

Vec3 VehicleDef::wheelAt(int station) const {
    const AxleDef& a = axles[(size_t)(station / 2)];
    return Vec3((station & 1) ? 0.5f * a.track : -0.5f * a.track, a.tyreRadius, a.z);
}

int VehicleDef::cargoPart() const {
    for (PartKind k : { PartKind::CargoBox, PartKind::Tank, PartKind::FlatBed, PartKind::Cabin }) {
        const int i = firstOf(k);
        if (i >= 0) return i;
    }
    return -1;
}

// A box or a tank is full from end to end, a flat bed carries its load on top,
// a bus's is the people in it.
Vec3 VehicleDef::cargoCentre() const {
    const int i = cargoPart();
    if (i < 0) return cg;
    const PartDef& p = parts[(size_t)i];
    return p.kind == PartKind::FlatBed ? p.center + Vec3(0.0f, p.half.y + 0.55f, 0.0f) : p.center;
}

const char* partKindName(PartKind k) {
    static const char* n[(int)PartKind::Count] = {
        "frame", "front_end", "cabin", "rear_end", "cargo_box", "flat_bed", "tank",
        "engine", "gearbox", "radiator", "battery", "fuel_tank",
        "hood", "trunk", "tailgate", "door", "slide_door", "roll_door",
        "bumper_front", "bumper_rear", "fender", "mirror", "grille", "side_skirt", "underrun_bar",
        "windscreen", "rear_window", "side_window", "head_lamp", "tail_lamp", "indicator",
        "seat", "steer_wheel", "hitch", "fifth_wheel" };
    return (int)k < (int)PartKind::Count ? n[(int)k] : "?";
}

const char* vehicleClassName(VehicleClass c) {
    static const char* n[(int)VehicleClass::Count] = { "car", "suv", "pickup", "van", "truck", "tractor", "bus", "trailer" };
    return (int)c < (int)VehicleClass::Count ? n[(int)c] : "?";
}

std::vector<VehicleSlot> vehicleSlots(const VehicleDef& d) {
    std::vector<VehicleSlot> out;
    for (size_t i = 0; i < d.parts.size(); ++i) {
        const PartDef& p = d.parts[i];
        VehicleSlot s;
        s.name = p.name;
        s.part = (int)i;
        s.origin = p.center;
        s.rot = p.rot;
        s.size = p.half * 2.0f;
        if (p.joint.kind == HoldKind::Hinged && !p.joint.at.empty()) {
            s.origin = Vec3();
            for (const Vec3& a : p.joint.at) s.origin += a;
            s.origin = s.origin / (float)p.joint.at.size();
        }
        out.push_back(s);
    }
    for (int w = 0; w < d.wheelCount(); ++w) {
        const AxleDef& a = d.axles[(size_t)(w / 2)];
        VehicleSlot s;
        s.name = "wheel_" + std::to_string(w);
        s.wheel = w;
        s.origin = d.wheelAt(w);
        s.size = Vec3(a.tyreWidth * (a.dual ? 2.15f : 1.0f), 2.0f * a.tyreRadius, 2.0f * a.tyreRadius);
        out.push_back(s);
    }
    return out;
}

// ----------------------------------------------------------------- checks ---
std::vector<std::string> checkVehicleDef(const VehicleDef& d) {
    std::vector<std::string> bad;
    auto say = [&](const std::string& s) { bad.push_back(d.name + ": " + s); };
    if (d.axles.empty()) say("no axles");
    if (d.wheelCount() > kMaxWheels) say("more than " + std::to_string(kMaxWheels) + " wheel stations");
    if (d.parts.empty()) { say("no parts"); return bad; }
    float sum = 0.0f;
    for (size_t i = 0; i < d.parts.size(); ++i) {
        const PartDef& p = d.parts[i];
        if (p.name.empty()) say("a part without a name");
        for (size_t j = 0; j < i; ++j) if (d.parts[j].name == p.name) say("two parts called " + p.name);
        if (i == 0 ? p.parent != -1 : (p.parent < 0 || p.parent >= (int)i)) say(p.name + ": its parent must come before it");
        if (!(p.mass > 0.0f)) say(p.name + ": no mass");
        if (!(p.half.x > 0.0f && p.half.y > 0.0f && p.half.z > 0.0f)) say(p.name + ": an empty box");
        if (p.center.y - p.half.y < -0.01f) say(p.name + ": under the road");
        if ((p.joint.kind == HoldKind::Hinged || p.joint.kind == HoldKind::Sliding) &&
            (p.joint.at.empty() || p.joint.latch.empty() || p.joint.open == 0.0f))
            say(p.name + ": opens, but has no hinge, latch or travel");
        sum += p.mass;
    }
    for (size_t i = 0; i < d.axles.size(); ++i) {
        const AxleDef& a = d.axles[i];
        sum += 2.0f * a.wheelMass;
        if (i && a.z >= d.axles[i - 1].z) say("axles must run front to back");
        if (!(a.tyreRadius > 0.1f && a.track > 0.5f)) say("an axle without wheels");
    }
    if (std::fabs(sum - d.mass) > 0.01f * d.mass) {
        char b[96];
        std::snprintf(b, sizeof b, "parts and wheels weigh %.0f kg, the vehicle %.0f", sum, d.mass);
        say(b);
    }
    return bad;
}

// --------------------------------------------------------------- building ---
namespace {

struct Maker {
    VehicleDef d;
    int add(const char* name, PartKind k, const char* parent, const Vec3& c, const Vec3& half, float kg,
            PartMaterial m = PartMaterial::Steel, int side = 0) {
        PartDef p;
        p.name = name; p.kind = k; p.center = c; p.half = half; p.mass = kg; p.material = m; p.side = side;
        p.parent = parent ? d.part(parent) : -1;
        d.parts.push_back(p);
        return (int)d.parts.size() - 1;
    }
    PartDef& last() { return d.parts.back(); }
    void hinge(const Vec3& a, const Vec3& b, const Vec3& axis, float open, const Vec3& latch, float holdN, float latchN) {
        PartJoint& j = last().joint;
        j.kind = HoldKind::Hinged;
        j.at = { a, b };
        j.axis = axis; j.open = open; j.strength = holdN;
        j.latch = { latch };
        j.latchStrength = latchN;
    }
    void hold(HoldKind k, float N, std::vector<Vec3> at = {}) {
        last().joint.kind = k;
        last().joint.strength = N;
        last().joint.at = std::move(at);
    }
    // The root carries whatever the named parts and the wheels do not.
    void close() {
        float s = 0.0f;
        for (size_t i = 1; i < d.parts.size(); ++i) s += d.parts[i].mass;
        for (const AxleDef& a : d.axles) s += 2.0f * a.wheelMass;
        d.parts[0].mass = d.mass - s;
    }
};

const char* sideName(const char* stem, int side, char* buf, size_t n) {
    std::snprintf(buf, n, "%s_%c", stem, side < 0 ? 'l' : 'r');
    return buf;
}

} // namespace

VehicleDef vehicleDefOf(CarKind kind) {
    static const char* names[(int)CarKind::Count] = { "hatch", "hot_hatch", "sports", "muscle", "rally", "van", "ev" };
    const ChassisSpec c = carChassis(kind);
    Maker B;
    VehicleDef& d = B.d;
    d.name = names[(int)kind];
    d.cls = kind == CarKind::Van ? VehicleClass::Van : VehicleClass::Car;
    d.frame = FrameKind::Unibody;
    d.mass = c.mass;
    d.powertrain = kind;
    d.length = c.bodyLength; d.width = c.bodyWidth; d.height = c.bodyHeight; d.clearance = c.groundClearance;
    d.cg = Vec3(0.0f, c.cgHeight, c.wheelbase * (c.frontWeight - 0.5f));
    d.zFront = d.cg.z + 0.5f * c.bodyLength;
    const bool midEngine = kind == CarKind::Sports, electric = kind == CarKind::EV, van = d.cls == VehicleClass::Van;
    const bool fourDoors = chassisHasRearSeats(c) && !van;
    for (int a = 0; a < 2; ++a) {
        AxleDef x;
        x.z = (a ? -0.5f : 0.5f) * c.wheelbase;
        x.track = a ? c.trackRear : c.trackFront;
        x.tyreRadius = c.tyre.radius; x.tyreWidth = c.tyre.width;
        x.steered = a == 0;
        x.driven = a == 0 ? !(kind == CarKind::Sports || kind == CarKind::Muscle)
                          : (kind == CarKind::Sports || kind == CarKind::Muscle || kind == CarKind::Rally || electric);
        x.brakeShare = a ? 1.0f - c.brakeBias : c.brakeBias;
        x.handbrake = a == 1;
        x.suspension = a == 0 ? SuspensionKind::Strut : (van ? SuspensionKind::SolidLeaf : SuspensionKind::TwistBeam);
        x.ratedLoad = c.mass * 0.75f;
        d.axles.push_back(x);
    }

    const float W = c.bodyWidth, H = c.bodyHeight, L = c.bodyLength, lo = c.groundClearance;
    const float zF = d.zFront, zR = zF - L, zAxF = d.axles[0].z, zAxR = d.axles[1].z;
    const float belt = lo + 0.56f * (H - lo);                       // where the glass starts
    const float zWall = zAxF - c.tyre.radius - 0.10f;               // the bulkhead, behind the front wheels
    const float zBack = van ? zR + 0.10f : std::max(zAxR + 0.05f, zR + 0.55f);   // behind the rear seats
    const float zMid = 0.5f * (zWall + zBack);
    auto box = [](float x0, float x1, float y0, float y1, float z0, float z1, Vec3& ctr, Vec3& half) {
        ctr = Vec3(0.5f * (x0 + x1), 0.5f * (y0 + y1), 0.5f * (z0 + z1));
        half = Vec3(0.5f * std::fabs(x1 - x0), 0.5f * std::fabs(y1 - y0), 0.5f * std::fabs(z1 - z0));
    };
    Vec3 p, h;
    char nm[32];

    box(-0.5f * W, 0.5f * W, lo, lo + 0.16f, zR + 0.12f, zF - 0.12f, p, h);
    B.add("floor", PartKind::Frame, nullptr, p, h, 1.0f, PartMaterial::HighSteel);
    box(-0.44f * W, 0.44f * W, lo + 0.05f, belt - 0.05f, zWall, zF - 0.10f, p, h);
    B.add("front_end", PartKind::FrontEnd, "floor", p, h, 0.070f * c.mass);
    box(-0.5f * W, 0.5f * W, lo + 0.10f, H, zBack, zWall, p, h);
    B.add("cabin", PartKind::Cabin, "floor", p, h, 0.180f * c.mass, PartMaterial::HighSteel);
    if (!van) {
        box(-0.48f * W, 0.48f * W, lo + 0.05f, belt, zR + 0.08f, zBack, p, h);
        B.add("rear_end", PartKind::RearEnd, "floor", p, h, 0.070f * c.mass);
    }

    const float zEng = midEngine ? zAxR + 0.35f : zAxF + 0.02f;
    const char* bay = midEngine ? "rear_end" : "front_end";
    B.add("engine", PartKind::Engine, bay, Vec3(0.0f, lo + 0.34f, zEng), Vec3(0.32f, 0.26f, 0.26f),
          electric ? 90.0f : (kind == CarKind::Muscle ? 230.0f : 150.0f), PartMaterial::Iron);
    B.hold(HoldKind::Mounted, 45000.0f, { Vec3(-0.34f, lo + 0.34f, zEng), Vec3(0.34f, lo + 0.34f, zEng), Vec3(0.0f, lo + 0.12f, zEng - 0.24f) });
    B.add("gearbox", PartKind::Gearbox, "engine", Vec3(0.28f, lo + 0.22f, zEng - 0.20f), Vec3(0.20f, 0.16f, 0.18f), electric ? 25.0f : 55.0f, PartMaterial::Aluminium);
    B.hold(HoldKind::Bolted, 90000.0f);
    B.add("radiator", PartKind::Radiator, "front_end", Vec3(0.0f, lo + 0.33f, zF - 0.26f), Vec3(0.34f, 0.22f, 0.03f), 9.0f, PartMaterial::Aluminium);
    B.hold(HoldKind::Bolted, 5000.0f);
    if (electric) B.add("battery", PartKind::Battery, "floor", Vec3(0.0f, lo + 0.09f, 0.0f), Vec3(0.62f, 0.07f, 0.85f), 420.0f, PartMaterial::Aluminium);
    else {
        B.add("battery", PartKind::Battery, "front_end", Vec3(-0.52f, lo + 0.48f, zAxF + 0.28f), Vec3(0.12f, 0.10f, 0.09f), 16.0f, PartMaterial::Plastic);
        B.hold(HoldKind::Bolted, 3000.0f);
        B.add("fuel_tank", PartKind::FuelTank, "floor", Vec3(0.0f, lo + 0.14f, zAxR + 0.42f), Vec3(0.42f, 0.11f, 0.24f), 48.0f, PartMaterial::Plastic);
        B.hold(HoldKind::Bolted, 25000.0f);
    }

    const float zCowl = zWall + 0.06f, hoodLen = zF - 0.10f - zCowl;
    B.add("hood", PartKind::Hood, "front_end", Vec3(0.0f, belt - 0.02f, zCowl + 0.5f * hoodLen), Vec3(0.41f * W, 0.03f, 0.5f * hoodLen), 17.0f);
    B.hinge(Vec3(-0.36f * W, belt, zCowl), Vec3(0.36f * W, belt, zCowl), Vec3(1, 0, 0), -1.05f, Vec3(0.0f, belt - 0.04f, zF - 0.12f), 9000.0f, 6000.0f);
    if (van) {
        for (int s = -1; s <= 1; s += 2) {
            B.add(sideName("door_back", s, nm, sizeof nm), PartKind::Door, "cabin", Vec3(s * 0.24f * W, lo + 0.5f * (H - lo) + 0.05f, zR + 0.05f),
                  Vec3(0.23f * W, 0.42f * (H - lo), 0.03f), 24.0f, PartMaterial::Steel, s);
            B.hinge(Vec3(s * 0.47f * W, lo + 0.4f, zR + 0.05f), Vec3(s * 0.47f * W, H - 0.3f, zR + 0.05f), Vec3(0, (float)s, 0), 1.6f,
                    Vec3(0.0f, lo + 0.6f, zR + 0.05f), 8000.0f, 9000.0f);
        }
    } else {
        const bool hatch = kind == CarKind::Hatchback || kind == CarKind::HotHatch || kind == CarKind::Rally;
        B.add("trunk", hatch ? PartKind::Tailgate : PartKind::Trunk, "rear_end", Vec3(0.0f, belt, zR + 0.10f + (hatch ? 0.0f : 0.25f)),
              hatch ? Vec3(0.40f * W, 0.22f * H, 0.04f) : Vec3(0.40f * W, 0.03f, 0.27f), hatch ? 24.0f : 16.0f);
        const float yh = hatch ? H - 0.10f : belt + 0.02f, zh = hatch ? zR + 0.45f : zBack;
        B.hinge(Vec3(-0.34f * W, yh, zh), Vec3(0.34f * W, yh, zh), Vec3(1, 0, 0), 1.2f, Vec3(0.0f, lo + 0.30f, zR + 0.06f), 8000.0f, 7000.0f);
    }
    // Doors: hinged on their front edge, latched on the pillar behind.
    const float zDoorF = zWall - 0.05f, doorEnd = van ? zDoorF - 1.05f : (fourDoors ? zMid - 0.02f : zMid - 0.25f);
    for (int s = -1; s <= 1; s += 2) {
        const float x = s * 0.49f * W, y0 = lo + 0.14f;
        for (int row = 0; row < (fourDoors ? 2 : 1); ++row) {
            const float z1 = row ? doorEnd - 0.04f : zDoorF, z0 = row ? zBack + 0.12f : doorEnd;
            char dn[32];
            std::snprintf(dn, sizeof dn, "door_%c%c", row ? 'r' : 'f', s < 0 ? 'l' : 'r');
            B.add(dn, PartKind::Door, "cabin", Vec3(x, 0.5f * (y0 + belt), 0.5f * (z0 + z1)), Vec3(0.05f, 0.5f * (belt - y0), 0.5f * (z1 - z0)), row ? 23.0f : 28.0f,
                  PartMaterial::Steel, s);
            B.hinge(Vec3(x, y0 + 0.12f, z1), Vec3(x, belt - 0.10f, z1), Vec3(0, (float)-s, 0), 1.15f, Vec3(x, 0.5f * (y0 + belt), z0), 16000.0f, 16000.0f);
            char wn[32];
            std::snprintf(wn, sizeof wn, "glass_%c%c", row ? 'r' : 'f', s < 0 ? 'l' : 'r');
            B.add(wn, PartKind::SideWindow, dn, Vec3(s * 0.46f * W, 0.5f * (belt + H) - 0.03f, 0.5f * (z0 + z1)), Vec3(0.004f, 0.5f * (H - belt) - 0.07f, 0.5f * (z1 - z0) - 0.05f),
                  3.6f, PartMaterial::Tempered, s);
            B.hold(HoldKind::Glued, 1500.0f);
        }
        B.add(sideName("mirror", s, nm, sizeof nm), PartKind::Mirror, s < 0 ? "door_fl" : "door_fr", Vec3(s * (0.5f * W + 0.10f), belt + 0.06f, zDoorF - 0.12f), Vec3(0.10f, 0.07f, 0.05f), 1.1f,
              PartMaterial::Plastic, s);
        B.hold(HoldKind::Bolted, 900.0f);
        B.add(sideName("fender", s, nm, sizeof nm), PartKind::Fender, "front_end", Vec3(s * 0.48f * W, 0.5f * (lo + belt) + 0.12f, 0.5f * (zWall + zF) - 0.02f),
              Vec3(0.03f, 0.5f * (belt - lo) - 0.10f, 0.5f * (zF - zWall) - 0.10f), 4.0f, PartMaterial::Steel, s);
        B.hold(HoldKind::Bolted, 3500.0f);
        B.add(sideName("head", s, nm, sizeof nm), PartKind::HeadLamp, "front_end", Vec3(s * 0.36f * W, lo + 0.42f, zF - 0.10f), Vec3(0.16f, 0.07f, 0.08f), 2.4f, PartMaterial::Plastic, s);
        B.hold(HoldKind::Bolted, 1500.0f);
        B.add(sideName("tail", s, nm, sizeof nm), PartKind::TailLamp, van ? "cabin" : "rear_end", Vec3(s * 0.40f * W, lo + 0.55f, zR + 0.05f), Vec3(0.10f, 0.08f, 0.05f), 1.2f, PartMaterial::Plastic, s);
        B.hold(HoldKind::Bolted, 1500.0f);
        B.add(sideName("seat", s, nm, sizeof nm), PartKind::Seat, "cabin", Vec3(s * 0.21f * W, lo + 0.38f, zMid + (fourDoors ? 0.30f : 0.10f)), Vec3(0.24f, 0.30f, 0.27f), 18.0f, PartMaterial::Steel, s);
        B.hold(HoldKind::Bolted, 40000.0f);
    }
    B.add("bumper_f", PartKind::BumperFront, "front_end", Vec3(0.0f, lo + 0.25f, zF - 0.06f), Vec3(0.48f * W, 0.13f, 0.06f), 9.0f, PartMaterial::Plastic);
    B.hold(HoldKind::Bolted, 6000.0f);
    B.add("bumper_r", PartKind::BumperRear, van ? "floor" : "rear_end", Vec3(0.0f, lo + 0.27f, zR + 0.06f), Vec3(0.48f * W, 0.13f, 0.06f), 8.0f, PartMaterial::Plastic);
    B.hold(HoldKind::Bolted, 5000.0f);

    const float rakeF = van ? 0.75f : 0.95f;
    B.add("windscreen", PartKind::Windscreen, "cabin", Vec3(0.0f, 0.5f * (belt + H) - 0.02f, zWall - 0.32f), Vec3(0.40f * W, 0.5f * (H - belt) / std::cos(rakeF) - 0.05f, 0.004f), 13.0f, PartMaterial::Laminated);
    B.last().rot = Quat::axisAngle(Vec3(1, 0, 0), -rakeF);
    B.hold(HoldKind::Glued, 4000.0f);
    if (!van) {
        B.add("rear_window", PartKind::RearWindow, "cabin", Vec3(0.0f, 0.5f * (belt + H) - 0.02f, zBack - 0.12f), Vec3(0.38f * W, 0.5f * (H - belt) - 0.04f, 0.004f), 8.0f, PartMaterial::Tempered);
        B.last().rot = Quat::axisAngle(Vec3(1, 0, 0), 0.45f);
        B.hold(HoldKind::Glued, 2500.0f);
    }
    B.add("steer_wheel", PartKind::SteerWheel, "cabin", Vec3(-0.21f * W, belt - 0.05f, zMid + 0.68f), Vec3(0.18f, 0.18f, 0.04f), 3.0f, PartMaterial::Aluminium, -1);
    B.hold(HoldKind::Bolted, 9000.0f);
    B.close();
    return d;
}

// A 7.5 tonne cab-over with a box: two rails, a cab that tips forward on its
// front mounts, the engine under it, a plywood box on the rails behind.
static VehicleDef boxTruck() {
    Maker B;
    VehicleDef& d = B.d;
    d.name = "box_truck";
    d.cls = VehicleClass::Truck;
    d.frame = FrameKind::Ladder;
    d.mass = 4700.0f;
    d.length = 7.60f; d.width = 2.30f; d.height = 3.25f; d.clearance = 0.32f;
    d.diesel = dieselDrive(DieselKind::Light);
    d.steerLock = 0.87f;
    d.brakeDelay = 0.25f;
    const float wb = 4.20f;
    AxleDef f;
    f.z = 0.5f * wb; f.track = 1.90f; f.tyreRadius = 0.40f; f.tyreWidth = 0.225f; f.steered = true;
    f.brakeShare = 0.5f; f.suspension = SuspensionKind::SolidLeaf; f.wheelMass = 62.0f; f.load = 2700.0f; f.ratedLoad = 3200.0f;
    AxleDef r = f;
    r.z = -0.5f * wb; r.track = 1.72f; r.dual = true; r.steered = false; r.driven = true; r.handbrake = true; r.wheelMass = 120.0f;
    r.load = 2000.0f; r.ratedLoad = 5300.0f;
    d.axles = { f, r };
    d.zFront = 0.5f * wb + 1.15f;
    d.cg = Vec3(0.0f, 1.02f, wb * (2700.0f / 4700.0f - 0.5f));
    const float zF = d.zFront, zR = zF - d.length, zCab = zF - 1.75f, W = d.width;

    B.add("rails", PartKind::Frame, nullptr, Vec3(0.0f, 0.72f, 0.5f * (zF - 0.25f + zR + 0.10f)), Vec3(0.43f, 0.11f, 0.5f * (zF - 0.25f - zR - 0.10f)), 1.0f, PartMaterial::HighSteel);
    B.add("cab", PartKind::Cabin, "rails", Vec3(0.0f, 1.52f, zF - 0.90f), Vec3(1.02f, 0.80f, 0.85f), 520.0f);
    B.hold(HoldKind::Mounted, 60000.0f, { Vec3(-0.43f, 0.85f, zF - 0.30f), Vec3(0.43f, 0.85f, zF - 0.30f), Vec3(-0.43f, 0.90f, zCab + 0.12f), Vec3(0.43f, 0.90f, zCab + 0.12f) });
    B.add("engine", PartKind::Engine, "rails", Vec3(0.0f, 0.84f, zF - 1.05f), Vec3(0.34f, 0.38f, 0.48f), 430.0f, PartMaterial::Iron);
    B.hold(HoldKind::Mounted, 90000.0f, { Vec3(-0.40f, 0.76f, zF - 0.75f), Vec3(0.40f, 0.76f, zF - 0.75f), Vec3(-0.40f, 0.76f, zF - 1.45f), Vec3(0.40f, 0.76f, zF - 1.45f) });
    B.add("gearbox", PartKind::Gearbox, "engine", Vec3(0.0f, 0.74f, zF - 1.85f), Vec3(0.22f, 0.22f, 0.30f), 130.0f, PartMaterial::Aluminium);
    B.hold(HoldKind::Bolted, 120000.0f);
    B.add("radiator", PartKind::Radiator, "rails", Vec3(0.0f, 0.95f, zF - 0.38f), Vec3(0.36f, 0.34f, 0.05f), 26.0f, PartMaterial::Aluminium);
    B.hold(HoldKind::Bolted, 9000.0f);
    B.add("battery", PartKind::Battery, "rails", Vec3(-0.66f, 0.68f, 0.35f), Vec3(0.18f, 0.16f, 0.26f), 78.0f, PartMaterial::Plastic, -1);
    B.hold(HoldKind::Bolted, 16000.0f);
    B.add("fuel_tank", PartKind::FuelTank, "rails", Vec3(0.72f, 0.66f, 0.10f), Vec3(0.25f, 0.24f, 0.42f), 115.0f, PartMaterial::Steel, 1);
    B.hold(HoldKind::Bolted, 22000.0f);
    B.add("box", PartKind::CargoBox, "rails", Vec3(0.0f, 2.08f, 0.5f * (zCab - 0.12f + zR + 0.05f)), Vec3(0.5f * W, 1.16f, 0.5f * (zCab - 0.12f - zR - 0.05f)), 1050.0f, PartMaterial::Aluminium);
    B.last().joint.kind = HoldKind::Bolted;
    B.last().joint.strength = 40000.0f;
    for (int k = 0; k < 4; ++k)
        for (int s = -1; s <= 1; s += 2)
            B.last().joint.at.push_back(Vec3(s * 0.43f, 0.90f, lerpf(zCab - 0.40f, zR + 0.45f, (float)k / 3.0f)));
    B.add("roll_door", PartKind::RollDoor, "box", Vec3(0.0f, 2.05f, zR + 0.06f), Vec3(0.5f * W - 0.10f, 1.05f, 0.03f), 85.0f, PartMaterial::Aluminium);
    {
        PartJoint& j = B.last().joint;
        j.kind = HoldKind::Sliding;
        j.at = { Vec3(-0.5f * W + 0.10f, 2.05f, zR + 0.06f), Vec3(0.5f * W - 0.10f, 2.05f, zR + 0.06f) };
        j.axis = Vec3(0, 1, 0); j.open = 2.0f; j.strength = 9000.0f;
        j.latch = { Vec3(0.0f, 1.02f, zR + 0.06f) }; j.latchStrength = 9000.0f;
    }
    char nm[32];
    for (int s = -1; s <= 1; s += 2) {
        const char* door = s < 0 ? "door_fl" : "door_fr";
        B.add(door, PartKind::Door, "cab", Vec3(s * 1.00f, 1.30f, zF - 0.78f), Vec3(0.05f, 0.42f, 0.50f), 42.0f, PartMaterial::Steel, s);
        B.hinge(Vec3(s * 1.00f, 1.05f, zF - 0.28f), Vec3(s * 1.00f, 1.60f, zF - 0.28f), Vec3(0, (float)-s, 0), 1.2f, Vec3(s * 1.00f, 1.30f, zF - 1.28f), 18000.0f, 18000.0f);
        B.add(sideName("glass_f", s, nm, sizeof nm), PartKind::SideWindow, door, Vec3(s * 0.99f, 1.98f, zF - 0.78f), Vec3(0.004f, 0.24f, 0.46f), 5.0f, PartMaterial::Tempered, s);
        B.hold(HoldKind::Glued, 2000.0f);
        B.add(sideName("mirror", s, nm, sizeof nm), PartKind::Mirror, door, Vec3(s * 1.20f, 1.95f, zF - 0.18f), Vec3(0.12f, 0.24f, 0.06f), 5.5f, PartMaterial::Plastic, s);
        B.hold(HoldKind::Bolted, 1600.0f);
        B.add(sideName("head", s, nm, sizeof nm), PartKind::HeadLamp, "cab", Vec3(s * 0.78f, 0.92f, zF - 0.10f), Vec3(0.17f, 0.10f, 0.08f), 4.0f, PartMaterial::Plastic, s);
        B.hold(HoldKind::Bolted, 2500.0f);
        B.add(sideName("tail", s, nm, sizeof nm), PartKind::TailLamp, "rails", Vec3(s * 0.90f, 0.72f, zR + 0.10f), Vec3(0.16f, 0.07f, 0.04f), 2.0f, PartMaterial::Plastic, s);
        B.hold(HoldKind::Bolted, 2500.0f);
        B.add(sideName("seat", s, nm, sizeof nm), PartKind::Seat, "cab", Vec3(s * 0.62f, 1.30f, zF - 1.20f), Vec3(0.26f, 0.42f, 0.28f), 32.0f, PartMaterial::Steel, s);
        B.hold(HoldKind::Bolted, 40000.0f);
        B.add(sideName("skirt", s, nm, sizeof nm), PartKind::SideSkirt, "rails", Vec3(s * 1.08f, 0.62f, -0.60f), Vec3(0.02f, 0.22f, 0.55f), 14.0f, PartMaterial::Aluminium, s);
        B.hold(HoldKind::Bolted, 5000.0f);
    }
    B.add("windscreen", PartKind::Windscreen, "cab", Vec3(0.0f, 1.90f, zF - 0.10f), Vec3(0.94f, 0.36f, 0.004f), 24.0f, PartMaterial::Laminated);
    B.last().rot = Quat::axisAngle(Vec3(1, 0, 0), -0.12f);
    B.hold(HoldKind::Glued, 6000.0f);
    B.add("grille", PartKind::Grille, "cab", Vec3(0.0f, 1.24f, zF - 0.06f), Vec3(0.80f, 0.20f, 0.03f), 9.0f, PartMaterial::Plastic);
    B.hold(HoldKind::Bolted, 2500.0f);
    B.add("bumper_f", PartKind::BumperFront, "rails", Vec3(0.0f, 0.58f, zF - 0.10f), Vec3(1.08f, 0.17f, 0.09f), 58.0f);
    B.hold(HoldKind::Bolted, 30000.0f, { Vec3(-0.43f, 0.66f, zF - 0.22f), Vec3(0.43f, 0.66f, zF - 0.22f) });
    B.add("underrun", PartKind::UnderrunBar, "rails", Vec3(0.0f, 0.46f, zR + 0.12f), Vec3(1.05f, 0.06f, 0.06f), 46.0f);
    B.hold(HoldKind::Bolted, 50000.0f, { Vec3(-0.43f, 0.60f, zR + 0.20f), Vec3(0.43f, 0.60f, zR + 0.20f) });
    B.add("steer_wheel", PartKind::SteerWheel, "cab", Vec3(-0.62f, 1.50f, zF - 0.72f), Vec3(0.22f, 0.10f, 0.22f), 5.0f, PartMaterial::Aluminium, -1);
    B.hold(HoldKind::Bolted, 9000.0f);
    B.close();
    return d;
}

std::vector<std::string> vehicleNames() {
    std::vector<std::string> n;
    for (int k = 0; k < (int)CarKind::Count; ++k) n.push_back(vehicleDefOf((CarKind)k).name);
    n.push_back("box_truck");
    return n;
}

VehicleDef vehicleDef(const std::string& name) {
    if (name == "box_truck") return boxTruck();
    for (int k = 0; k < (int)CarKind::Count; ++k) {
        VehicleDef d = vehicleDefOf((CarKind)k);
        if (d.name == name) return d;
    }
    VehicleDef none;
    none.name = name;
    return none;
}

} // namespace pm
