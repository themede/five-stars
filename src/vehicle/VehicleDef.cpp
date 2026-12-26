// =============================================================================
//  VehicleDef.cpp - see VehicleDef.h.
// =============================================================================
#include "VehicleDef.h"
#include <algorithm>
#include <cmath>
#include <cstdarg>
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
    const AxleDef& a = axleAt(station);
    if (a.single) return Vec3(0.0f, a.tyreRadius, a.z);
    return Vec3((station & 1) ? 0.5f * a.track : -0.5f * a.track, a.tyreRadius, a.z);
}

namespace {
template <class E, size_t N>
const char* nameIn(const char* const (&n)[N], E e) {
    static_assert(N == (size_t)E::Count, "a name for each");
    return (size_t)e < N ? n[(size_t)e] : "?";
}
} // namespace

int VehicleDef::cargoPart() const {
    for (PartKind k : { PartKind::CargoBox, PartKind::Tank, PartKind::FlatBed, PartKind::Cabin }) {
        const int i = firstOf(k);
        if (i >= 0) return i;
    }
    return -1;
}

// A box or a tank is full from end to end, a bus's load is the people in it. A
// bed with walls (its box takes them in: a pickup's, a tipper's tub) is loaded
// between them; a bare deck carries its load on top.
Vec3 VehicleDef::cargoCentre() const {
    const int i = cargoPart();
    if (i < 0) return cg;
    const PartDef& p = parts[(size_t)i];
    const bool deck = p.kind == PartKind::FlatBed && p.half.y < 0.25f;
    return deck ? p.center + Vec3(0.0f, p.half.y + 0.55f, 0.0f) : p.center;
}

const char* partKindName(PartKind k) {
    static const char* const n[] = {
        "frame", "front_end", "cabin", "rear_end", "cargo_box", "flat_bed", "tank",
        "engine", "gearbox", "radiator", "battery", "fuel_tank",
        "hood", "trunk", "tailgate", "door", "slide_door", "roll_door",
        "bumper_front", "bumper_rear", "fender", "mirror", "grille", "side_skirt", "underrun_bar",
        "windscreen", "rear_window", "side_window", "head_lamp", "tail_lamp", "indicator",
        "seat", "steer_wheel", "hitch", "fifth_wheel", "axle", "landing_gear", "spoiler",
        "fork", "swing_arm", "handlebar", "footpeg", "fairing", "exhaust", "chain" };
    return nameIn(n, k);
}

const char* vehicleClassName(VehicleClass c) {
    static const char* const n[] = { "car", "suv", "pickup", "van", "truck", "tractor", "bus", "trailer", "motorcycle" };
    return nameIn(n, c);
}

const char* frameKindName(FrameKind k) {
    static const char* const n[] = { "unibody", "ladder" };
    return nameIn(n, k);
}

const char* partMaterialName(PartMaterial m) {
    static const char* const n[] = { "steel", "high_steel", "aluminium", "plastic", "fibreglass", "laminated",
                                     "tempered", "rubber", "wood", "iron" };
    return nameIn(n, m);
}

const char* holdKindName(HoldKind k) {
    static const char* const n[] = { "welded", "bolted", "hinged", "sliding", "mounted", "glued" };
    return nameIn(n, k);
}

const char* suspensionKindName(SuspensionKind k) {
    static const char* const n[] = { "strut", "wishbone", "twist_beam", "solid_leaf", "solid_air", "bogie", "fork", "swing_arm" };
    return nameIn(n, k);
}

const char* powertrainName(CarKind k) {
    static const char* const n[] = { "hatch", "hot_hatch", "sports", "muscle", "rally", "van", "ev",
                                     "sedan", "wagon", "suv_diesel", "delivery_truck", "commuter_bus" };
    static_assert(sizeof n / sizeof n[0] == (size_t)kOriginalCars, "a name for each");
    if (const FleetVariant* v = fleetVariant(k)) return v->file;
    return (size_t)k < (size_t)kOriginalCars ? n[(size_t)k] : "?";
}

// The sides of a part one sees from outside with everything shut.
static uint8_t seenSides(const VehicleDef& d, const PartDef& p) {
    const uint8_t beside = p.center.x < 0.0f ? SlotLeft : SlotRight;
    const uint8_t round = SlotLeft | SlotRight | SlotTop | SlotBack | SlotFront;
    switch (p.kind) {
    case PartKind::Cabin: case PartKind::CargoBox: case PartKind::Tank: return round;
    case PartKind::FlatBed: return round;
    // A frame's front end is a rail's; a unibody's has the face over it.
    case PartKind::FrontEnd: return d.frame == FrameKind::Unibody ? SlotFront : 0;
    case PartKind::RearEnd: return SlotLeft | SlotRight | SlotTop | SlotBack;
    // A nose that tilts has its wings and its face on it.
    case PartKind::Hood: return p.half.y < 0.15f ? SlotTop : SlotTop | SlotFront | SlotLeft | SlotRight;
    case PartKind::Trunk: return SlotTop;
    // One leaf of a pair stands across the back.
    case PartKind::Door: return p.half.z < p.half.x ? (uint8_t)SlotBack : beside;
    case PartKind::SlideDoor: case PartKind::Fender: case PartKind::SideWindow: case PartKind::SideSkirt: return beside;
    case PartKind::Tailgate: case PartKind::RollDoor: case PartKind::BumperRear: case PartKind::RearWindow:
    case PartKind::TailLamp: case PartKind::UnderrunBar: return SlotBack;
    case PartKind::BumperFront: case PartKind::Grille: case PartKind::Windscreen: case PartKind::HeadLamp: return SlotFront;
    default: return 0;
    }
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
        s.shut = seenSides(d, p);
        if (p.joint.kind == HoldKind::Hinged && !p.joint.at.empty()) {
            s.origin = Vec3();
            for (const Vec3& a : p.joint.at) s.origin += a;
            s.origin = s.origin / (float)p.joint.at.size();
        }
        s.lo = Vec3(1.0e9f, 1.0e9f, 1.0e9f);
        s.hi = s.lo * -1.0f;
        auto room = [&](const PartDef& q, const Vec3& half) {
            for (int c = 0; c < 8; ++c) {
                const Vec3 k(c & 1 ? half.x : -half.x, c & 2 ? half.y : -half.y, c & 4 ? half.z : -half.z);
                const Vec3 l = rotate(conjugate(s.rot), q.center + rotate(q.rot, k) - s.origin);
                s.lo = Vec3(std::min(s.lo.x, l.x), std::min(s.lo.y, l.y), std::min(s.lo.z, l.z));
                s.hi = Vec3(std::max(s.hi.x, l.x), std::max(s.hi.y, l.y), std::max(s.hi.z, l.z));
            }
        };
        room(p, p.half);
        // The frame goes over the window; beside it the door's own edges do.
        if (p.kind == PartKind::Door)
            for (const PartDef& w : d.parts)
                if (w.parent == (int)i && w.kind == PartKind::SideWindow) room(w, Vec3(w.half.x, w.half.y + 0.05f, std::min(w.half.z, p.half.z)));
        out.push_back(s);
    }
    for (int w = 0; w < d.wheelCount(); ++w) {
        const AxleDef& a = d.axleAt(w);
        VehicleSlot s;
        s.name = "wheel_" + std::to_string(w);
        s.wheel = w;
        s.origin = d.wheelAt(w);
        if (!a.single && !(w & 1)) s.rot = Quat::rotY(PI);
        s.hi = Vec3(0.5f * a.tyreWidth * (a.dual ? 2.15f : 1.0f), a.tyreRadius, a.tyreRadius);
        s.lo = s.hi * -1.0f;
        s.shut = a.single ? SlotLeft | SlotRight : SlotRight;
        out.push_back(s);
    }
    return out;
}

bool isShell(PartKind k) {
    return k == PartKind::Cabin || k == PartKind::CargoBox || k == PartKind::FlatBed || k == PartKind::Tank ||
           k == PartKind::FrontEnd || k == PartKind::RearEnd;
}

Vec3 vehicleInertia(const VehicleDef& d) {
    double M = 0.0;
    Vec3 c;
    for (const PartDef& p : d.parts) { M += p.mass; c += p.center * p.mass; }
    for (int s = 0; s < d.wheelCount(); ++s) { M += d.axleAt(s).wheelMass; c += d.wheelAt(s) * d.axleAt(s).wheelMass; }
    const int hold = d.cargo > 0.0f ? d.cargoPart() : -1;
    if (hold >= 0) { M += d.cargo; c += d.cargoCentre() * d.cargo; }
    if (M <= 0.0) return Vec3();
    c = c / (float)M;
    Vec3 I;
    auto point = [&](const Vec3& at, float m) {
        const Vec3 r = at - c;
        I += Vec3(r.y * r.y + r.z * r.z, r.x * r.x + r.z * r.z, r.x * r.x + r.y * r.y) * m;
    };
    if (hold >= 0) {
        const Vec3 h = d.parts[(size_t)hold].half, s = Vec3(h.x * h.x, h.y * h.y, h.z * h.z) / 3.0f;
        point(d.cargoCentre(), d.cargo);
        I += Vec3(s.y + s.z, s.x + s.z, s.x + s.y) * d.cargo;
    }
    for (const PartDef& p : d.parts) {
        point(p.center, p.mass);
        const Vec3 h = p.half;
        Vec3 s;            // mean square of x, y, z over the part
        if (isShell(p.kind)) {
            // Six plates, by area: a plate's own axis is all at the far face.
            const float a[3] = { h.y * h.z, h.x * h.z, h.x * h.y };
            const float A = a[0] + a[1] + a[2];
            s = Vec3(h.x * h.x * (a[0] + (a[1] + a[2]) / 3.0f), h.y * h.y * (a[1] + (a[0] + a[2]) / 3.0f),
                     h.z * h.z * (a[2] + (a[0] + a[1]) / 3.0f)) / A;
        } else {
            s = Vec3(h.x * h.x, h.y * h.y, h.z * h.z) / 3.0f;
        }
        I += Vec3(s.y + s.z, s.x + s.z, s.x + s.y) * p.mass;
    }
    for (int s = 0; s < d.wheelCount(); ++s) point(d.wheelAt(s), d.axleAt(s).wheelMass);
    return I;
}

// ----------------------------------------------------------------- weight ---
Vec3 partsCentre(const VehicleDef& d, float* kg) {
    double m = 0.0, x = 0.0, y = 0.0, z = 0.0;
    auto put = [&](const Vec3& p, float w) { m += w; x += (double)w * p.x; y += (double)w * p.y; z += (double)w * p.z; };
    for (const PartDef& p : d.parts) put(p.center, p.mass);
    for (int w = 0; w < d.wheelCount(); ++w) put(d.wheelAt(w), d.axleAt(w).wheelMass);
    if (kg) *kg = (float)m;
    if (m <= 0.0) return Vec3();
    return Vec3((float)(x / m), (float)(y / m), (float)(z / m));
}

static bool isTrailer(const VehicleDef& d) { return !d.hasPowertrain && d.firstOf(PartKind::Hitch) >= 0; }

std::vector<float> axleLoads(const VehicleDef& d, float* coupling) {
    std::vector<float> out(d.axles.size(), 0.0f);
    if (coupling) *coupling = 0.0f;
    if (d.axles.empty()) return out;
    const float mass = d.totalMass(), moment = mass * d.totalCg().z;
    // The supports: bogies, and the tractor under a trailer's nose. Each takes
    // a + b z: what a stiff body on equal springs gives, and plain statics
    // whenever there are two of them.
    struct Support { float z = 0.0f; int n = 0; int first = -1; };
    std::vector<Support> s;
    if (isTrailer(d)) {
        Support c;
        c.z = d.parts[(size_t)d.firstOf(PartKind::Hitch)].center.z;
        c.n = 1;
        s.push_back(c);
    }
    for (size_t i = 0; i < d.axles.size(); ++i) {
        if (i == 0 || d.axles[i - 1].z - d.axles[i].z > 2.0f) { Support c; c.first = (int)i; s.push_back(c); }
        Support& c = s.back();
        c.z = (c.z * (float)c.n + d.axles[i].z) / (float)(c.n + 1);
        ++c.n;
    }
    float n = 0.0f, nz = 0.0f, nzz = 0.0f;
    for (const Support& c : s) { n += (float)c.n; nz += (float)c.n * c.z; nzz += (float)c.n * c.z * c.z; }
    const float det = n * nzz - nz * nz;
    const float a = det > 1.0e-3f ? (mass * nzz - moment * nz) / det : mass / n;
    const float b = det > 1.0e-3f ? (moment * n - mass * nz) / det : 0.0f;
    for (const Support& c : s) {
        const float each = a + b * c.z;
        if (c.first < 0) { if (coupling) *coupling = each; continue; }
        for (int i = 0; i < c.n; ++i) out[(size_t)(c.first + i)] = each;
    }
    return out;
}

// ----------------------------------------------------------------- checks ---
namespace {

struct Obb {
    Vec3 c, h, ax[3];
    explicit Obb(const PartDef& p) : c(p.center), h(p.half) {
        ax[0] = rotate(p.rot, Vec3(1, 0, 0)); ax[1] = rotate(p.rot, Vec3(0, 1, 0)); ax[2] = rotate(p.rot, Vec3(0, 0, 1));
    }
    Obb(const Vec3& centre, const Vec3& half) : c(centre), h(half) { ax[0] = Vec3(1, 0, 0); ax[1] = Vec3(0, 1, 0); ax[2] = Vec3(0, 0, 1); }
    float reach(const Vec3& n) const { return std::fabs(dot(n, ax[0])) * h.x + std::fabs(dot(n, ax[1])) * h.y + std::fabs(dot(n, ax[2])) * h.z; }
    // How far a point is outside the box, 0 inside it.
    float away(const Vec3& p) const {
        const Vec3 r = p - c;
        const Vec3 o(std::max(std::fabs(dot(r, ax[0])) - h.x, 0.0f), std::max(std::fabs(dot(r, ax[1])) - h.y, 0.0f),
                     std::max(std::fabs(dot(r, ax[2])) - h.z, 0.0f));
        return length(o);
    }
};

// The widest gap a plane can be put in between two boxes (separating axes);
// below zero: how deep they are in one another.
float gapBetween(const Obb& a, const Obb& b) {
    const Vec3 d = b.c - a.c;
    float best = -1.0e9f;
    auto axis = [&](const Vec3& v) {
        const float l = length(v);
        if (l < 1.0e-3f) return;
        const Vec3 n = v * (1.0f / l);
        best = std::max(best, std::fabs(dot(n, d)) - a.reach(n) - b.reach(n));
    };
    for (int i = 0; i < 3; ++i) { axis(a.ax[i]); axis(b.ax[i]); }
    for (int i = 0; i < 3; ++i) for (int k = 0; k < 3; ++k) axis(cross(a.ax[i], b.ax[k]));
    return best;
}

std::string fmt(const char* f, ...) {
    char b[256];
    va_list v;
    va_start(v, f);
    std::vsnprintf(b, sizeof b, f, v);
    va_end(v);
    return b;
}

bool finite(const Vec3& v) { return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z); }

// How far off a part may be and still be built. A bracket, a rubber mount or
// a door's gap is a few centimetres; an axle hangs a spring's length below.
constexpr float kBracket = 0.06f, kSpring = 0.36f;
constexpr float kPinOff = 0.08f;       // a hinge pin or a bolt off its part's box
constexpr float kOutside = 0.03f;      // past the vehicle's stated size
constexpr float kShort = 0.10f;        // ... or short of it
constexpr float kDensest = 8000.0f;    // kg/m3: nothing here is heavier than solid steel

// What is solid enough to be in a tyre's way. Panels and shells have arches.
bool solidPart(PartKind k) {
    switch (k) {
    case PartKind::Engine: case PartKind::Gearbox: case PartKind::Radiator: case PartKind::Battery: case PartKind::FuelTank:
    case PartKind::Tank: case PartKind::BumperFront: case PartKind::BumperRear: case PartKind::SideSkirt:
    case PartKind::UnderrunBar: case PartKind::Seat: case PartKind::Hitch: case PartKind::FifthWheel: case PartKind::Axle:
    case PartKind::LandingGear: return true;
    default: return false;
    }
}

} // namespace

std::vector<std::string> checkVehicleDef(const VehicleDef& d) {
    std::vector<std::string> bad;
    auto say = [&](const std::string& s) { bad.push_back(d.name + ": " + s); };
    if (d.name.empty()) say("no name");
    if (d.axles.empty()) say("no axles");
    if (d.wheelCount() > kMaxWheels) say(fmt("more than %d wheel stations", kMaxWheels));
    if (d.parts.empty()) { say("no parts"); return bad; }

    // --- numbers that are numbers ---
    if (!(std::isfinite(d.mass) && d.mass > 0.0f) || !finite(d.cg) || !std::isfinite(d.zFront) || !std::isfinite(d.cargo) || d.cargo < 0.0f ||
        !(std::isfinite(d.length) && d.length > 0.0f) || !(std::isfinite(d.width) && d.width > 0.0f) ||
        !(std::isfinite(d.height) && d.height > 0.0f) || !(std::isfinite(d.clearance) && d.clearance >= 0.0f)) {
        say("its mass, centre or size is not a proper number");
        return bad;
    }
    bool usable = true;
    for (size_t i = 0; i < d.parts.size(); ++i) {
        const PartDef& p = d.parts[i];
        const PartJoint& j = p.joint;
        if (p.name.empty()) say(fmt("part %d has no name", (int)i));
        for (size_t k = 0; k < i; ++k) if (d.parts[k].name == p.name) say("two parts called " + p.name);
        if (i == 0 ? p.parent != -1 : (p.parent < 0 || p.parent >= (int)i)) { say(p.name + ": its parent must come before it"); usable = false; }
        bool num = finite(p.center) && finite(p.half) && std::isfinite(p.mass) && finite(j.axis) && std::isfinite(j.open) &&
                   std::isfinite(p.rot.x + p.rot.y + p.rot.z + p.rot.w) && std::isfinite(p.strength + j.strength + j.latchStrength);
        for (const Vec3& a : j.at) num = num && finite(a);
        for (const Vec3& a : j.latch) num = num && finite(a);
        if (!num) { say(p.name + ": a number that is not a number"); usable = false; continue; }
        if (!(p.mass > 0.0f)) say(p.name + ": no mass");
        if (!(p.half.x > 0.0f && p.half.y > 0.0f && p.half.z > 0.0f)) { say(p.name + ": an empty box"); usable = false; continue; }
        if (std::fabs(dot(p.rot, p.rot) - 1.0f) > 1.0e-3f) { say(p.name + ": its turn is not a unit quaternion"); usable = false; }
        if (!(p.strength > 0.0f) || j.strength < 0.0f || j.latchStrength < 0.0f) say(p.name + ": a strength below zero");
        const float rho = p.mass / (8.0f * p.half.x * p.half.y * p.half.z);
        if (rho > kDensest) say(p.name + fmt(": %.0f kg in its box is heavier than solid steel", p.mass));
        if (p.side < -1 || p.side > 1 || (p.side != 0 && p.center.x * (float)p.side <= 0.0f)) say(p.name + ": on the other side of the car than it says");
    }
    for (size_t i = 0; i < d.axles.size(); ++i) {
        const AxleDef& a = d.axles[i];
        if (!std::isfinite(a.z + a.track + a.tyreRadius + a.tyreWidth + a.steerShare + a.brakeShare + a.load + a.ratedLoad + a.wheelMass)) {
            say(fmt("axle %d: a number that is not a number", (int)i)); usable = false; continue;
        }
        if (a.single != d.axles[0].single) { say("single wheels and pairs on one vehicle"); usable = false; }
        if (a.single && a.dual) say(fmt("axle %d: a single wheel and a double one", (int)i));
        if (i && a.z >= d.axles[i - 1].z) say("axles must run front to back");
        else if (i && d.axles[i - 1].z - a.z < a.tyreRadius + d.axles[i - 1].tyreRadius) say(fmt("axle %d: its tyres stand in the ones ahead", (int)i));
        if (!(a.tyreRadius > 0.1f && a.tyreWidth > 0.05f && (a.single || a.track > 0.5f) && a.wheelMass > 0.0f)) { say(fmt("axle %d has no wheels", (int)i)); usable = false; }
    }
    if (!(d.steerLock > 0.0f && d.steerLock < 1.2f) || !(d.brakeDelay >= 0.0f && d.brakeDelay < 1.0f)) say("no such steering lock or brake delay");
    if (!usable) return bad;      // what follows measures between parts

    // --- weight ---
    float sum = 0.0f;
    const Vec3 c = partsCentre(d, &sum);
    const float span = std::max(d.axles.empty() ? 0.0f : d.axles.front().z - d.axles.back().z, 0.4f * d.length);
    if (std::fabs(sum - d.mass) > 0.01f * d.mass) say(fmt("parts and wheels weigh %.0f kg, the vehicle %.0f", sum, d.mass));
    else {
        // 2% of the wheelbase is 2% of the weight on the wrong axle.
        if (std::fabs(c.z - d.cg.z) > 0.02f * span) say(fmt("its parts' centre is at z %.2f, its cg says %.2f", c.z, d.cg.z));
        if (std::fabs(c.y - d.cg.y) > 0.06f * d.cg.y) say(fmt("its parts' centre is %.2f m up, its cg says %.2f", c.y, d.cg.y));
        if (std::fabs(c.x - d.cg.x) > 0.03f) say(fmt("its parts' centre is %.2f m off the middle, its cg says %.2f", c.x, d.cg.x));
    }
    if (!d.axles.empty()) {
        float coupling = 0.0f;
        const std::vector<float> stand = axleLoads(d, &coupling);
        const int hitch = d.firstOf(PartKind::Hitch);
        for (size_t i = 0; i < stand.size(); ++i) {
            if (stand[i] <= 0.0f) say(fmt("it tips over: axle %d would carry %.0f kg", (int)i, stand[i]));
            if (d.axles[i].ratedLoad > 0.0f && stand[i] > d.axles[i].ratedLoad)
                say(fmt("axle %d carries %.0f kg and is built for %.0f", (int)i, stand[i], d.axles[i].ratedLoad));
        }
        if (isTrailer(d) && coupling <= 0.0f) say(fmt("it stands on its tail: %.0f kg on the coupling", coupling));
        // Claimed loads: whatever shares them out, they must hold the weight
        // up and not turn it over.
        int given = 0;
        float load = 0.0f, moment = 0.0f;
        for (const AxleDef& a : d.axles) if (a.load > 0.0f) { ++given; load += a.load; moment += a.load * a.z; }
        if (given && given < (int)d.axles.size()) say("some axles say what they carry and some do not");
        else if (given) {
            if (isTrailer(d)) { const float nose = d.mass - load; load += nose; moment += nose * d.parts[(size_t)hitch].center.z; }
            if (std::fabs(load - d.mass) > 0.01f * d.mass) say(fmt("its axles carry %.0f kg, it weighs %.0f", load, d.mass));
            else if (std::fabs(moment / d.mass - d.cg.z) > 0.02f * span)
                say(fmt("its axle loads put the centre of mass at z %.2f, its cg says %.2f", moment / d.mass, d.cg.z));
        }
        float brakes = 0.0f;
        bool steered = false, driven = false;
        for (const AxleDef& a : d.axles) { brakes += a.brakeShare; steered = steered || a.steered; driven = driven || a.driven; }
        if (std::fabs(brakes - 1.0f) > 0.02f) say(fmt("its axles share out %.0f%% of the brakes", 100.0f * brakes));
        if (d.hasPowertrain) {
            if (!driven) say("an engine and no driven axle");
            if (!steered) say("no steered axle");
            if (d.firstOf(PartKind::Engine) < 0) say("a powertrain and no engine part");
            const MotorDrive& m = d.motor;
            if (m.litres > 0.0f && d.diesel.litres > 0.0f) say("a diesel and a motorcycle's engine");
            if (m.litres > 0.0f && !(std::isfinite(m.litres + m.torque + m.limiterRpm) && m.cylinders >= 1 && m.cylinders <= kMaxCylinders && m.torque > 0.0f && m.torqueRpm > 1000.0f &&
                                     m.powerRpm > m.torqueRpm && m.limiterRpm >= m.powerRpm && m.gears >= 1 && m.gears <= kMaxGears && m.topGear > 0.0f && m.firstGear >= m.topGear && m.finalDrive > 0.0f))
                say("its engine's figures do not make an engine and a box");
            if (m.litres > 0.0f && m.variatorRpm != 0.0f && !(m.variatorRpm > 1000.0f && m.variatorRpm < m.limiterRpm && m.variatorTop > 0.0f && m.variatorTop < m.topGear && m.gears == 1))
                say("its belt drive's figures do not make one");
            const RideDef& r = d.ride;
            if (d.singleTrack() && !(r.rake > 0.1f && r.rake < 0.9f && r.trail > 0.0f && r.trail < 0.3f && r.dragArea > 0.0f && r.leanMax > 0.2f && r.leanMax < 1.05f && r.mu[0] > 0.2f && r.mu[1] > 0.2f &&
                                     r.camber[0] >= 0.0f && r.camber[1] >= 0.0f && r.brakes > 0.0f && r.rider > 20.0f && r.hz[0] > 0.8f && r.hz[1] > 0.8f && r.travel[0] > 0.03f && r.travel[1] > 0.03f &&
                                     finite(r.hip) && finite(r.grip) && finite(r.peg) && finite(r.knee)))
                say("nobody could ride it: its rake, lean, grip, springs or rider");
            const DieselDrive& e = d.diesel;
            if (e.litres > 0.0f && !(std::isfinite(e.litres + e.engineBrakeKW) && e.torque > 0.0f && e.powerKW > 0.0f && e.engineBrakeKW >= 0.0f && e.torqueFrom > 0.0f &&
                                     e.torqueTo > e.torqueFrom && e.ratedRpm > e.torqueTo && e.gears >= 1 && e.gears <= kMaxGears && e.topGear > 0.0f && e.firstGear >= e.topGear && e.finalDrive > 0.0f))
                say("its diesel's figures do not make an engine and a box");
            // At its rated speed it cannot give more than its flat torque does.
            else if (e.litres > 0.0f && e.powerKW * 1000.0f > e.torque * e.ratedRpm * TWO_PI / 60.0f)
                say(fmt("its diesel claims %.0f kW, %.0f Nm at %.0f rpm are less", e.powerKW, e.torque, e.ratedRpm));
        } else {
            if (driven) say("a driven axle and no powertrain");
            if (hitch < 0) say("no powertrain and nothing to be towed by");
            else if (d.parts[(size_t)hitch].center.z <= d.axles[0].z) say("its coupling is behind its axles");
        }
    }

    // --- what is under the bonnet clears it ---
    // An engine rocks on its mounts: 5 cm over it, or it knocks on the bonnet.
    // (A truck's nose that tilts is a box with the engine in it.)
    for (const PartDef& hood : d.parts) {
        if (hood.kind != PartKind::Hood || hood.half.y >= 0.15f) continue;
        for (const PartDef& p : d.parts) {
            const bool engine = p.kind == PartKind::Engine;
            if (!engine && p.kind != PartKind::Gearbox && p.kind != PartKind::Radiator && p.kind != PartKind::Battery) continue;
            float room = 1.0e9f;
            for (int k = 0; k < 4; ++k) {
                const Vec3 top = p.center + rotate(p.rot, Vec3(k & 1 ? p.half.x : -p.half.x, p.half.y, k & 2 ? p.half.z : -p.half.z));
                const Vec3 l = rotate(conjugate(hood.rot), top - hood.center);
                if (std::fabs(l.x) <= hood.half.x && std::fabs(l.z) <= hood.half.z) room = std::min(room, -hood.half.y - l.y);
            }
            if (room < (engine ? 0.05f : 0.0f)) say(p.name + fmt(": %.3f m under ", room) + hood.name + (engine ? ", it needs 0.05" : ""));
        }
    }

    // --- where the parts are ---
    const float zBack = d.zFront - d.length;
    Vec3 lo(1e9f, 1e9f, 1e9f), hi(-1e9f, -1e9f, -1e9f);
    for (size_t i = 0; i < d.parts.size(); ++i) {
        const PartDef& p = d.parts[i];
        const PartJoint& j = p.joint;
        const Obb o(p);
        const Vec3 r(o.reach(Vec3(1, 0, 0)), o.reach(Vec3(0, 1, 0)), o.reach(Vec3(0, 0, 1)));
        lo = minV(lo, p.center - r);
        const bool wing = p.kind == PartKind::Mirror || p.kind == PartKind::Indicator;   // not counted in a vehicle's width
        hi = maxV(hi, wing ? Vec3(hi.x, p.center.y + r.y, p.center.z + r.z) : p.center + r);
        if (p.center.y - r.y < -0.01f) say(p.name + ": under the road");
        else if (p.kind != PartKind::Axle && p.center.y - r.y < d.clearance - kOutside)
            say(p.name + fmt(": %.2f m off the road, the clearance is %.2f", p.center.y - r.y, d.clearance));
        if (p.center.y + r.y > d.height + kOutside) say(p.name + fmt(": sticks out of the top, %.2f m", p.center.y + r.y));
        if (!wing && std::fabs(p.center.x) + r.x > 0.5f * d.width + kOutside) say(p.name + fmt(": sticks out of the side, %.2f m", std::fabs(p.center.x) + r.x));
        if (p.center.z + r.z > d.zFront + kOutside) say(p.name + ": sticks out of the front");
        if (p.center.z - r.z < zBack - kOutside) say(p.name + ": sticks out of the back");

        if (p.kind == PartKind::Axle) {
            bool mine = false;
            for (const AxleDef& a : d.axles) mine = mine || std::fabs(a.z - p.center.z) < 0.10f;
            if (!mine) say(p.name + ": a beam with no wheels at its ends");
        }
        if (solidPart(p.kind))
            for (int w = 0; w < d.wheelCount(); ++w) {
                const AxleDef& a = d.axleAt(w);
                // The square inside the tyre: what is in that is in the wheel.
                const Obb tyre(d.wheelAt(w), Vec3(a.tyreWidth * (a.dual ? 1.075f : 0.5f), 0.7f * a.tyreRadius, 0.7f * a.tyreRadius));
                if (gapBetween(o, tyre) < -0.02f) say(p.name + fmt(": in the way of wheel %d", w));
            }

        const bool opens = j.kind == HoldKind::Hinged || j.kind == HoldKind::Sliding;
        if (opens && (j.at.empty() || j.latch.empty() || !(j.open > 0.0f) || length(j.axis) < 0.5f)) {
            say(p.name + ": opens, but has no hinge, latch or travel");
            continue;
        }
        if (i == 0) continue;
        const Obb par(d.parts[(size_t)p.parent]);
        const std::string on = d.parts[(size_t)p.parent].name;
        const float gap = gapBetween(o, par);
        if (gap > (p.kind == PartKind::Axle ? kSpring : kBracket)) say(p.name + fmt(": hangs in the air, %.2f m from ", gap) + on);
        for (const Vec3& a : j.at) {
            if (o.away(a) > kPinOff) { say(p.name + fmt(": held %.2f m away from itself", o.away(a))); break; }
            if (p.kind != PartKind::Axle && par.away(a) > 2.0f * kPinOff) { say(p.name + fmt(": held %.2f m away from ", par.away(a)) + on); break; }
        }
        for (const Vec3& a : j.latch) if (o.away(a) > kPinOff) { say(p.name + fmt(": its latch is %.2f m away from it", o.away(a))); break; }
        if (j.kind == HoldKind::Hinged) {
            const Vec3 ax = normalize(j.axis);
            if (j.at.size() >= 2 && std::fabs(dot(normalize(j.at.back() - j.at.front()), ax)) < 0.98f) say(p.name + ": its hinges are not on its axis");
            const Vec3 shut = p.center - j.at[0], open = rotate(Quat::axisAngle(ax, j.open), shut);
            if (par.away(j.at[0] + open) < par.away(p.center) + 0.02f) say(p.name + ": opens into " + on);
        }
    }
    for (int w = 0; w < d.wheelCount(); ++w) {
        const AxleDef& a = d.axleAt(w);
        const int axle = d.singleTrack() ? w : w / 2;
        const float out = (a.single ? 0.0f : 0.5f * a.track) + a.tyreWidth * (a.dual ? 1.075f : 0.5f);
        hi.x = std::max(hi.x, out);
        lo.x = std::min(lo.x, -out);
        if (!a.single && (w & 1)) continue;
        if (out > 0.5f * d.width + kOutside) say(fmt("axle %d: its tyres stick out of the side, %.2f m", axle, out));
        if (a.z + a.tyreRadius > d.zFront || a.z - a.tyreRadius < zBack) say(fmt("axle %d: past the end of the vehicle", axle));
        const Obb root(d.parts[0]);
        // A motorcycle's wheels hang on its fork and arm, out past the frame,
        // and are the ends of it.
        if (a.single) { hi.z = std::max(hi.z, a.z + a.tyreRadius); lo.z = std::min(lo.z, a.z - a.tyreRadius); continue; }
        if (a.z > d.parts[0].center.z + root.reach(Vec3(0, 0, 1)) || a.z < d.parts[0].center.z - root.reach(Vec3(0, 0, 1)))
            say(fmt("axle %d: nothing of ", axle) + d.parts[0].name + " above it to hang on");
    }
    if (hi.z < d.zFront - kShort || lo.z > zBack + kShort) say(fmt("%.2f m long, its parts only %.2f", d.length, hi.z - lo.z));
    if (hi.y < d.height - kShort) say(fmt("%.2f m high, its parts only %.2f", d.height, hi.y));
    if (hi.x < 0.5f * d.width - kShort) say(fmt("%.2f m wide, its parts only %.2f", d.width, 2.0f * hi.x));
    return bad;
}

// --------------------------------------------------------------- building ---
namespace {

float tidy(float v) { return (float)(std::round((double)v * 1.0e5) / 1.0e5); }
void  tidy(Vec3& v) { v = Vec3(tidy(v.x), tidy(v.y), tidy(v.z)); }

struct Maker {
    VehicleDef d;
    // A heavy vehicle has on each axle the brakes that stop what the axle is
    // plated for.
    void brakesByPlate() {
        float all = 0.0f;
        for (const AxleDef& a : d.axles) all += a.ratedLoad;
        for (AxleDef& a : d.axles) a.brakeShare = a.ratedLoad / all;
    }
    int add(const char* name, PartKind k, const char* parent, const Vec3& c, const Vec3& half, float kg,
            PartMaterial m = PartMaterial::Steel, int side = 0) {
        PartDef p;
        p.name = name; p.kind = k; p.center = c; p.half = half; p.mass = kg; p.material = m; p.side = side;
        p.parent = parent ? d.part(parent) : -1;
        d.parts.push_back(p);
        return (int)d.parts.size() - 1;
    }
    // The same, by its faces.
    int span(const char* name, PartKind k, const char* parent, float x0, float x1, float y0, float y1, float z0, float z1, float kg,
             PartMaterial m = PartMaterial::Steel, int side = 0) {
        return add(name, k, parent, Vec3(0.5f * (x0 + x1), 0.5f * (y0 + y1), 0.5f * (z0 + z1)),
                   Vec3(0.5f * std::fabs(x1 - x0), 0.5f * std::fabs(y1 - y0), 0.5f * std::fabs(z1 - z0)), kg, m, side);
    }
    PartDef& last() { return d.parts.back(); }
    void hinge(const Vec3& a, const Vec3& b, const Vec3& axis, float open, std::vector<Vec3> latch, float holdN, float latchN) {
        PartJoint& j = last().joint;
        j.kind = HoldKind::Hinged;
        j.at = { a, b };
        j.axis = axis; j.open = open; j.strength = holdN;
        j.latch = std::move(latch);
        j.latchStrength = latchN;
    }
    void slide(const Vec3& a, const Vec3& b, const Vec3& way, float open, const Vec3& latch, float holdN, float latchN) {
        hinge(a, b, way, open, { latch }, holdN, latchN);
        last().joint.kind = HoldKind::Sliding;
    }
    void hold(HoldKind k, float N, std::vector<Vec3> at = {}) {
        last().joint.kind = k;
        last().joint.strength = N;
        last().joint.at = std::move(at);
    }
    // Bolts in pairs at +-x, n of them from z0 to z1.
    void bolts(HoldKind k, float N, float x, float y, float z0, float z1, int n) {
        std::vector<Vec3> at;
        for (int i = 0; i < n; ++i)
            for (int s = -1; s <= 1; s += 2) at.push_back(Vec3(s * x, y, n > 1 ? lerpf(z0, z1, (float)i / (float)(n - 1)) : z0));
        hold(k, N, at);
    }
    // The beam of axle i, sprung from `parent` at +-seatX.
    void axleBeam(int i, const char* parent, float kg, float seatX, float seatN) {
        const AxleDef& a = d.axles[(size_t)i];
        const float hx = 0.5f * a.track - a.tyreWidth * (a.dual ? 1.075f : 0.5f) - 0.02f;
        const float hy = (a.driven ? 0.30f : 0.17f) * a.tyreRadius, hz = (a.driven ? 0.32f : 0.20f) * a.tyreRadius;
        add(("axle_" + std::to_string(i)).c_str(), PartKind::Axle, parent, Vec3(0.0f, a.tyreRadius, a.z), Vec3(hx, hy, hz), kg, PartMaterial::Iron);
        hold(HoldKind::Mounted, seatN, { Vec3(-seatX, a.tyreRadius + hy, a.z), Vec3(seatX, a.tyreRadius + hy, a.z) });
    }

    // What the spec sheet says of the whole - its mass, where its centre is -
    // is known; what a bare floor or cab weighs with its share of the wiring,
    // the springs and the trim is an estimate. So the structure's masses come
    // in as estimates (set by add) and are all tilted by one smooth field,
    // exp(a + b y + c z), until the parts add up to the sheet. Nothing jumps,
    // nothing goes negative, and tests/vehicle_def holds the result to what
    // such structures weigh.
    void balance(std::initializer_list<const char*> structure) {
        std::vector<PartDef*> s;
        double rest = 0.0, ry = 0.0, rz = 0.0, m0 = 0.0;
        for (PartDef& p : d.parts) {
            bool mine = false;
            for (const char* n : structure) mine = mine || p.name == n;
            if (mine) { s.push_back(&p); m0 += p.mass; continue; }
            rest += p.mass; ry += (double)p.mass * p.center.y; rz += (double)p.mass * p.center.z;
        }
        for (const AxleDef& a : d.axles) { const double m = (a.single ? 1.0 : 2.0) * a.wheelMass; rest += m; ry += m * a.tyreRadius; rz += m * a.z; }
        const double M = d.mass - rest;
        if (s.empty() || M <= 0.0) return;      // checkVehicleDef will say so
        const double ty = (d.mass * (double)d.cg.y - ry) / M, tz = (d.mass * (double)d.cg.z - rz) / M;
        std::vector<double> w(s.size());
        double b = 0.0, c = 0.0;
        for (int it = 0; it < 80; ++it) {
            double W = 0.0, gy = 0.0, gz = 0.0, yy = 1.0e-9, zz = 1.0e-9, yz = 0.0;
            for (size_t i = 0; i < s.size(); ++i) {
                const double y = s[i]->center.y - ty, z = s[i]->center.z - tz;
                w[i] = s[i]->mass / m0 * std::exp(b * y + c * z);
                W += w[i]; gy += w[i] * y; gz += w[i] * z; yy += w[i] * y * y; zz += w[i] * z * z; yz += w[i] * y * z;
            }
            for (double& v : w) v /= W;
            gy /= W; gz /= W;
            yy = yy / W - gy * gy; zz = zz / W - gz * gz; yz = yz / W - gy * gz;
            const double det = yy * zz - yz * yz;
            if (det < 1.0e-12 || gy * gy + gz * gz < 1.0e-12) break;
            double sb = -(gy * zz - gz * yz) / det, sc = -(gz * yy - gy * yz) / det;
            const double big = std::max(std::fabs(sb) / 2.0, std::fabs(sc) / 1.0);
            if (big > 1.0) { sb /= big; sc /= big; }
            b += sb; c += sc;
        }
        for (size_t i = 0; i < s.size(); ++i) s[i]->mass = (float)(std::round(w[i] * M * 10.0) / 10.0);
    }

    // Axle loads by statics, and every length to a hundredth of a millimetre:
    // a def is read and edited as text.
    VehicleDef done() {
        d.zFront = tidy(d.zFront);
        tidy(d.cg);
        for (AxleDef& a : d.axles) { a.z = tidy(a.z); a.brakeShare = tidy(a.brakeShare); }
        for (PartDef& p : d.parts) {
            tidy(p.center); tidy(p.half);
            p.mass = tidy(p.mass);
            for (Vec3& v : p.joint.at) tidy(v);
            for (Vec3& v : p.joint.latch) tidy(v);
        }
        const std::vector<float> load = axleLoads(d);
        for (size_t i = 0; i < load.size(); ++i) d.axles[i].load = std::round(load[i]);
        return d;
    }
};

const char* sideName(const char* stem, int side, char* buf, size_t n) {
    std::snprintf(buf, n, "%s_%c", stem, side < 0 ? 'l' : 'r');
    return buf;
}

} // namespace

// The seven cars, from the numbers they already drive on. Their lattice was
// there first (phys/CarLattice, tuned against crash tests), so the bulkhead,
// the pillars, the belt, the bonnet and the engine are where it has them.
// The sheet the skeletons are cut from: the car's own, but for the roadster. Its
// new body moved its wheels and its weight to fit the shape (0.56 of 890 kg over
// the nose, the engine behind the seats), and no set of parts adds up to that.
// Its skeleton stays the car that could be built until those figures are.
ChassisSpec skeletonSheet(CarKind kind) {
    ChassisSpec c = carChassis(kind);
    if (kind == CarKind::Sports) {
        c.frontWeight = 0.40f;
        c.wheelbase = 2.30f; c.trackFront = 1.45f; c.trackRear = 1.47f;
        c.bodyLength = 3.80f; c.bodyWidth = 1.72f; c.bodyHeight = 1.14f;
        c.tyre.radius = 0.29f; c.tyre.width = 0.195f;
    }
    return c;
}

VehicleDef vehicleDefOf(CarKind kind) {
    const ChassisSpec c = skeletonSheet(kind);
    Maker B;
    VehicleDef& d = B.d;
    d.name = powertrainName(kind);
    d.cls = kind == CarKind::Van ? VehicleClass::Van : VehicleClass::Car;
    d.frame = FrameKind::Unibody;
    d.mass = c.mass;
    d.powertrain = kind;
    d.length = c.bodyLength; d.width = c.bodyWidth; d.height = c.bodyHeight; d.clearance = c.groundClearance;
    d.cg = Vec3(0.0f, c.cgHeight, c.wheelbase * (c.frontWeight - 0.5f));
    d.zFront = d.cg.z + 0.5f * c.bodyLength;
    const bool midEngine = kind == CarKind::Sports, electric = kind == CarKind::EV, van = d.cls == VehicleClass::Van;
    const bool hatch = kind == CarKind::Hatchback || kind == CarKind::HotHatch || kind == CarKind::Rally;
    const bool fourDoors = chassisHasRearSeats(c);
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
        // Rim and tyre grow with the tyre, 17 kg for a hatch's; the hub, the
        // disc, the caliper and the knuckle are 14 more. From memory.
        x.wheelMass = 14.0f + 17.0f * sq(x.tyreRadius / 0.316f) * (x.tyreWidth / 0.205f);
        d.axles.push_back(x);
    }

    const float W = c.bodyWidth, H = c.bodyHeight, L = c.bodyLength, lo = c.groundClearance;
    const float zF = d.zFront, zR = zF - L, zAxF = d.axles[0].z, zAxR = d.axles[1].z;
    const float hoodF = van ? lo + 0.62f : std::max(lo + 0.40f, 0.47f * H);       // the bonnet at the nose
    const float hoodR = van ? lo + 0.86f : std::max(hoodF + 0.10f, 0.62f * H);    // ... and at the windscreen
    const float belt = van ? hoodR + 0.10f : std::max(0.66f * H, hoodR + 0.05f);  // where the glass starts
    const float zWall = zAxF - (midEngine ? 0.12f : 0.28f);                       // the bulkhead
    const float zB = zWall - std::min(1.00f, 0.30f * L), zC = zB - (fourDoors ? 0.85f : 0.32f);
    const float zBack = van ? zR + 0.055f : zC - 0.05f;                            // behind the last seats
    // The windscreen's foot and head; the end of the roof and the glass's foot behind.
    const Vec3 screenFoot(0.0f, belt + 0.02f, zWall), screenTop(0.0f, H - 0.03f, zWall - (H - belt) * (van ? 0.55f : 1.75f));
    const Vec3 rearTop(0.0f, H - 0.04f, zC - 0.05f), rearFoot(0.0f, belt + 0.06f, zC - 0.60f);
    // A hatch's tailgate: one slope from the end of the roof down to the bumper.
    const Vec3 gateTop(0.0f, H - 0.06f, zR + 0.38f), gateFoot(0.0f, lo + 0.38f, zR + 0.06f);
    const float gateRake = std::atan2(gateTop.z - gateFoot.z, gateTop.y - gateFoot.y);
    auto gateAt = [&](float y) { return gateTop.z - (gateTop.y - y) * std::tan(gateRake); };
    const float zCabin = hatch ? gateAt(belt) : van ? zBack : rearFoot.z;         // the roof goes on over the boot
    char nm[32];

    B.span("floor", PartKind::Frame, nullptr, -0.5f * W, 0.5f * W, lo, lo + 0.16f, zR + 0.12f, zF - 0.12f, 0.200f * c.mass, PartMaterial::HighSteel);
    B.span("front_end", PartKind::FrontEnd, "floor", -0.44f * W, 0.44f * W, lo + 0.05f, hoodR - 0.08f, zWall, zF - 0.10f, 0.080f * c.mass);
    B.span("cabin", PartKind::Cabin, "floor", -0.5f * W, 0.5f * W, lo + 0.10f, H, zCabin, zWall, 0.190f * c.mass, PartMaterial::HighSteel);
    if (!van) B.span("rear_end", PartKind::RearEnd, "floor", -0.48f * W, 0.48f * W, lo + 0.05f, belt, zR + 0.08f, zBack, 0.080f * c.mass);

    // The bonnet slopes down to the nose, and what is under it has to fit.
    const Vec3 cowl(0.0f, hoodR - 0.02f, zWall + 0.04f), nose(0.0f, hoodF - 0.01f, zF - 0.10f);
    const float hoodRake = std::atan2(cowl.y - nose.y, nose.z - cowl.z);
    auto underHood = [&](float z) { return cowl.y - (z - cowl.z) * std::tan(hoodRake) - 0.025f / std::cos(hoodRake); };

    // Across the nose with the gearbox beside it; or behind the seats with the gearbox behind.
    const float engFront = midEngine ? zC - 0.10f : std::min(zAxF + (electric ? 0.18f : 0.55f), zF - 0.45f);
    const float engBack = midEngine ? engFront - 0.55f : electric ? engFront - 0.36f : std::max(engFront - 0.55f, zWall + 0.10f);
    const float zEng = 0.5f * (engFront + engBack), hEng = 0.5f * (engFront - engBack);
    // It rocks on its mounts: 6 cm and a bit under the bonnet, and as low as the car is.
    const float engLow = electric ? lo + 0.09f : midEngine ? lo + 0.085f : lo + 0.03f;
    const float engTop = electric ? lo + 0.38f : midEngine ? std::min(lo + 0.565f, c.cgHeight + 0.26f) : std::min(lo + 0.565f, underHood(engFront) - 0.065f);
    const float yEng = 0.5f * (engTop + engLow), tall = 0.5f * (engTop - engLow);
    const char* bay = midEngine ? "rear_end" : "front_end";
    B.add("engine", PartKind::Engine, bay, Vec3(0.0f, yEng, zEng), Vec3(0.30f, tall, hEng),
          // With its gearbox what the crash lattice's block weighs, but a V8's
          // and a mid engine's, which are heavier than that.
          electric ? 90.0f : kind == CarKind::Muscle ? 230.0f : midEngine ? 150.0f : 190.0f * std::sqrt(c.mass / 1350.0f) - 55.0f, PartMaterial::Iron);
    B.hold(HoldKind::Mounted, 45000.0f, { Vec3(-0.32f, yEng, zEng), Vec3(0.32f, yEng, zEng), Vec3(0.0f, yEng - tall + 0.04f, engBack + 0.03f) });
    if (midEngine) B.add("gearbox", PartKind::Gearbox, "engine", Vec3(0.0f, yEng - 0.06f, engBack - 0.22f), Vec3(0.18f, 0.16f, 0.22f), 55.0f, PartMaterial::Aluminium);
    else B.add("gearbox", PartKind::Gearbox, "engine", Vec3(0.34f, yEng - 0.08f, zEng - 0.06f), Vec3(0.18f, electric ? 0.10f : 0.16f, 0.16f), electric ? 25.0f : 55.0f, PartMaterial::Aluminium);
    B.hold(HoldKind::Bolted, 90000.0f);
    const float radTop = std::min(lo + 0.51f, underHood(zF - 0.17f) - 0.02f), radLow = lo + 0.09f;
    B.add("radiator", PartKind::Radiator, "front_end", Vec3(0.0f, 0.5f * (radTop + radLow), zF - 0.20f), Vec3(0.34f, 0.5f * (radTop - radLow), 0.03f), 9.0f, PartMaterial::Aluminium);
    B.hold(HoldKind::Bolted, 5000.0f);
    if (electric) {
        B.add("battery", PartKind::Battery, "floor", Vec3(0.0f, lo + 0.09f, 0.0f), Vec3(0.62f, 0.07f, 0.85f), 420.0f, PartMaterial::Aluminium);
        B.bolts(HoldKind::Bolted, 30000.0f, 0.60f, lo + 0.12f, 0.75f, -0.75f, 4);
    } else {
        B.add("battery", PartKind::Battery, "front_end", Vec3(-0.52f, hoodF - 0.16f, zWall + 0.22f), Vec3(0.12f, 0.10f, 0.09f), 16.0f, PartMaterial::Plastic);
        B.hold(HoldKind::Bolted, 3000.0f);
        // Under the rear seats; in a mid-engined car between the seats and the engine.
        if (midEngine) B.add("fuel_tank", PartKind::FuelTank, "floor", Vec3(0.0f, lo + 0.18f, zC + 0.10f), Vec3(0.45f, 0.14f, 0.12f), 42.0f, PartMaterial::Plastic);
        else B.add("fuel_tank", PartKind::FuelTank, "floor", Vec3(0.0f, lo + 0.14f, zAxR + 0.45f), Vec3(0.42f, 0.11f, 0.24f), 48.0f, PartMaterial::Plastic);
        B.hold(HoldKind::Bolted, 25000.0f);
    }

    B.add("hood", PartKind::Hood, "front_end", (cowl + nose) * 0.5f, Vec3(0.41f * W, 0.025f, 0.5f * length(nose - cowl)), 17.0f);
    B.last().rot = Quat::rotX(hoodRake);
    B.hinge(cowl + Vec3(-0.36f * W, 0, 0), cowl + Vec3(0.36f * W, 0, 0), Vec3(-1, 0, 0), 1.05f, { nose + Vec3(0, -0.02f, -0.03f) }, 9000.0f, 6000.0f);
    if (van) {
        // Two doors across the back, each on its own corner; they shut on one another.
        for (int s = -1; s <= 1; s += 2) {
            B.add(sideName("door_back", s, nm, sizeof nm), PartKind::Door, "cabin", Vec3(s * 0.22f * W, lo + 0.5f * (H - lo) + 0.05f, zR + 0.05f),
                  Vec3(0.215f * W, 0.42f * (H - lo), 0.03f), 24.0f, PartMaterial::Steel, s);
            B.hinge(Vec3(s * 0.43f * W, lo + 0.4f, zR + 0.05f), Vec3(s * 0.43f * W, H - 0.3f, zR + 0.05f), Vec3(0, (float)-s, 0), 1.6f,
                    { Vec3(s * 0.01f, lo + 0.6f, zR + 0.05f) }, 8000.0f, 9000.0f);
        }
    } else if (hatch) {
        B.add("trunk", PartKind::Tailgate, "cabin", (gateTop + gateFoot) * 0.5f, Vec3(0.41f * W, 0.5f * length(gateTop - gateFoot), 0.03f), 22.0f);
        B.last().rot = Quat::rotX(gateRake);
        B.hinge(gateTop + Vec3(-0.30f * W, 0, 0), gateTop + Vec3(0.30f * W, 0, 0), Vec3(1, 0, 0), 1.25f, { gateFoot + Vec3(0, 0.04f, 0.02f) }, 8000.0f, 7000.0f);
        // A lip over the glass, or a rally car's wing, level with the roof.
        if (kind == CarKind::HotHatch) {
            B.add("spoiler", PartKind::Spoiler, "trunk", gateTop + Vec3(0, 0.015f, -0.09f), Vec3(0.38f * W, 0.022f, 0.10f), 1.8f, PartMaterial::Plastic);
            B.hold(HoldKind::Bolted, 2000.0f);
        } else if (kind == CarKind::Rally) {
            B.add("spoiler", PartKind::Spoiler, "trunk", gateTop + Vec3(0, -0.05f, -0.18f), Vec3(0.42f * W, 0.10f, 0.17f), 4.5f, PartMaterial::Plastic);
            B.hold(HoldKind::Bolted, 2500.0f);
        }
    } else {
        const Vec3 front(0.0f, belt + 0.05f, rearFoot.z - 0.02f), tail(0.0f, belt + 0.02f, zR + 0.07f);
        B.add("trunk", PartKind::Trunk, "rear_end", (front + tail) * 0.5f, Vec3(0.40f * W, 0.025f, 0.5f * length(front - tail)), 16.0f);
        B.last().rot = Quat::rotX(-std::atan2(front.y - tail.y, front.z - tail.z));
        B.hinge(front + Vec3(-0.34f * W, 0, 0), front + Vec3(0.34f * W, 0, 0), Vec3(1, 0, 0), 1.2f, { tail + Vec3(0, -0.02f, 0.02f) }, 8000.0f, 7000.0f);
    }
    // Doors: hinged on their front edge, latched on the pillar behind. A van's
    // second pair is blind and tall, for the load.
    for (int s = -1; s <= 1; s += 2) {
        const float x = s * (0.5f * W - 0.045f), y0 = lo + 0.15f;
        for (int row = 0; row < (fourDoors ? 2 : 1); ++row) {
            const float y1 = van && row ? H - 0.35f : belt - 0.01f;
            const float z1 = row ? zB - 0.02f : zWall - 0.02f, z0 = row ? zC + 0.02f : zB + 0.02f;
            char dn[32];
            std::snprintf(dn, sizeof dn, "door_%c%c", row ? 'r' : 'f', s < 0 ? 'l' : 'r');
            B.add(dn, PartKind::Door, "cabin", Vec3(x, 0.5f * (y0 + y1), 0.5f * (z0 + z1)), Vec3(0.05f, 0.5f * (y1 - y0), 0.5f * (z1 - z0)), row ? (van ? 34.0f : 23.0f) : 28.0f,
                  PartMaterial::Steel, s);
            B.hinge(Vec3(x, y0 + 0.12f, z1), Vec3(x, y1 - 0.10f, z1), Vec3(0, (float)-s, 0), 1.15f, { Vec3(x, 0.5f * (y0 + y1), z0) }, 16000.0f, 16000.0f);
            if (van && row) continue;
            char wn[32];
            std::snprintf(wn, sizeof wn, "glass_%c%c", row ? 'r' : 'f', s < 0 ? 'l' : 'r');
            const float g0 = belt + 0.03f, g1 = (van ? belt + 0.62f : H - 0.07f);
            B.add(wn, PartKind::SideWindow, dn, Vec3(s * 0.46f * W, 0.5f * (g0 + g1), 0.5f * (z0 + z1)), Vec3(0.004f, 0.5f * (g1 - g0), 0.5f * (z1 - z0) - 0.04f),
                  3.6f, PartMaterial::Tempered, s);
            B.hold(HoldKind::Glued, 1500.0f);
        }
        B.add(sideName("mirror", s, nm, sizeof nm), PartKind::Mirror, s < 0 ? "door_fl" : "door_fr", Vec3(s * (0.5f * W + 0.10f), belt + 0.06f, zWall - 0.24f), Vec3(0.10f, 0.07f, 0.05f), 1.1f,
              PartMaterial::Plastic, s);
        B.hold(HoldKind::Bolted, 900.0f);
        B.span(sideName("fender", s, nm, sizeof nm), PartKind::Fender, "front_end", s * 0.45f * W, s * 0.495f * W, lo + 0.18f, hoodR - 0.02f, zWall + 0.01f, zF - 0.12f, 4.0f, PartMaterial::Steel, s);
        B.hold(HoldKind::Bolted, 3500.0f);
        B.add(sideName("head", s, nm, sizeof nm), PartKind::HeadLamp, "front_end", Vec3(s * 0.36f * W, hoodF - 0.09f, zF - 0.15f), Vec3(0.16f, 0.06f, 0.08f), 2.4f, PartMaterial::Plastic, s);
        B.hold(HoldKind::Bolted, 1500.0f);
        if (van) B.add(sideName("tail", s, nm, sizeof nm), PartKind::TailLamp, "cabin", Vec3(s * 0.465f * W, lo + 0.95f, zR + 0.06f), Vec3(0.028f * W, 0.22f, 0.05f), 1.2f, PartMaterial::Plastic, s);
        // Upright beside a tailgate, lying across under a boot lid.
        else if (hatch) B.add(sideName("tail", s, nm, sizeof nm), PartKind::TailLamp, "rear_end", Vec3(s * 0.448f * W, belt - 0.13f, gateAt(belt - 0.13f) + 0.01f), Vec3(0.034f * W, 0.12f, 0.05f), 1.2f, PartMaterial::Plastic, s);
        else B.add(sideName("tail", s, nm, sizeof nm), PartKind::TailLamp, "rear_end", Vec3(s * 0.40f * W, belt - 0.13f, zR + 0.07f), Vec3(0.12f, 0.08f, 0.05f), 1.2f, PartMaterial::Plastic, s);
        B.hold(HoldKind::Bolted, 1500.0f);
        B.add(sideName("seat", s, nm, sizeof nm), PartKind::Seat, "cabin", Vec3(s * 0.21f * W, lo + (H < 1.25f ? 0.36f : van ? 0.62f : 0.46f), zB + 0.24f), Vec3(0.24f, van ? 0.42f : 0.34f, 0.28f), 18.0f, PartMaterial::Steel, s);
        B.hold(HoldKind::Bolted, 40000.0f);
    }
    if (fourDoors && !van) {
        B.add("seat_rear", PartKind::Seat, "cabin", Vec3(0.0f, lo + 0.46f, zC + 0.24f), Vec3(0.36f * W, 0.34f, 0.28f), 26.0f);
        B.hold(HoldKind::Bolted, 40000.0f);
    }
    B.add("bumper_f", PartKind::BumperFront, "front_end", Vec3(0.0f, lo + 0.25f, zF - 0.06f), Vec3(0.48f * W, 0.13f, 0.06f), 9.0f, PartMaterial::Plastic);
    B.hold(HoldKind::Bolted, 6000.0f);
    B.add("bumper_r", PartKind::BumperRear, van ? "floor" : "rear_end", Vec3(0.0f, lo + 0.27f, zR + 0.06f), Vec3(0.48f * W, 0.13f, 0.06f), 8.0f, PartMaterial::Plastic);
    B.hold(HoldKind::Bolted, 5000.0f);

    auto pane = [&](const char* name, PartKind k, const char* on, const Vec3& top, const Vec3& foot, float hw, float kg, PartMaterial m, float N) {
        B.add(name, k, on, (top + foot) * 0.5f, Vec3(hw, 0.5f * length(top - foot) - 0.02f, 0.004f), kg, m);
        B.last().rot = Quat::rotX(std::atan2(top.z - foot.z, top.y - foot.y));
        B.hold(HoldKind::Glued, N);
    };
    pane("windscreen", PartKind::Windscreen, "cabin", screenTop, screenFoot, 0.40f * W, 13.0f, PartMaterial::Laminated, 4000.0f);
    if (hatch) {
        const Vec3 off(0.0f, 0.0f, -0.012f);
        const float y0 = belt + 0.05f, y1 = H - 0.14f;
        pane("rear_window", PartKind::RearWindow, "trunk", Vec3(0, y1, gateAt(y1)) + off, Vec3(0, y0, gateAt(y0)) + off, 0.35f * W, 7.0f, PartMaterial::Tempered, 2500.0f);
    } else if (!van) pane("rear_window", PartKind::RearWindow, "cabin", rearTop, rearFoot, 0.38f * W, 8.0f, PartMaterial::Tempered, 2500.0f);
    B.add("steer_wheel", PartKind::SteerWheel, "cabin", Vec3(-0.21f * W, van ? belt - 0.02f : belt - 0.11f, zB + 0.68f), Vec3(0.18f, 0.18f, 0.04f), 3.0f, PartMaterial::Aluminium, -1);
    B.hold(HoldKind::Bolted, 9000.0f);
    if (van) B.axleBeam(1, "floor", 72.0f, 0.55f, 60000.0f);
    if (van) B.balance({ "floor", "front_end", "cabin" });
    else B.balance({ "floor", "front_end", "cabin", "rear_end" });
    return B.done();
}

// A body on a ladder frame, light: a crew-cab pickup with an open bed, or a
// three-row SUV whose cabin goes on to the tail. Half-ton class figures.
static VehicleDef bodyOnFrame(bool pickup) {
    Maker B;
    VehicleDef& d = B.d;
    d.name = pickup ? "pickup" : "suv";
    d.cls = pickup ? VehicleClass::Pickup : VehicleClass::Suv;
    d.frame = FrameKind::Ladder;
    d.powertrain = CarKind::Muscle;            // a big petrol engine and an automatic
    d.mass = pickup ? 2350.0f : 2480.0f;
    d.length = pickup ? 5.89f : 5.18f; d.width = pickup ? 2.03f : 2.045f; d.height = pickup ? 1.95f : 1.90f; d.clearance = 0.22f;
    const float wb = pickup ? 3.69f : 2.95f, share = pickup ? 0.565f : 0.51f;
    d.zFront = 0.5f * wb + (pickup ? 0.96f : 0.98f);
    d.cg = Vec3(0.0f, pickup ? 0.745f : 0.78f, wb * (share - 0.5f));
    AxleDef f;
    f.z = 0.5f * wb; f.track = pickup ? 1.72f : 1.745f; f.tyreRadius = 0.405f; f.tyreWidth = 0.275f; f.steered = true;
    f.brakeShare = 0.60f; f.suspension = SuspensionKind::Wishbone; f.wheelMass = 60.0f; f.ratedLoad = 1750.0f;
    AxleDef r = f;
    r.z = -f.z; r.steered = false; r.driven = true; r.handbrake = true; r.brakeShare = 0.40f; r.ratedLoad = 1900.0f;
    r.suspension = pickup ? SuspensionKind::SolidLeaf : SuspensionKind::Wishbone;
    r.wheelMass = pickup ? 46.0f : 54.0f;
    d.axles = { f, r };

    const float zF = d.zFront, zR = zF - d.length, W = d.width, H = d.height;
    const float belt = pickup ? 1.21f : 1.19f, sill = 0.42f, zWall = f.z - f.tyreRadius - 0.10f;
    const Vec3 gateTop(0.0f, H - 0.09f, zR + 0.34f), gateFoot(0.0f, 0.66f, zR + 0.07f);
    const float gateRake = std::atan2(gateTop.z - gateFoot.z, gateTop.y - gateFoot.y);
    auto gateAt = [&](float y) { return gateTop.z - (gateTop.y - y) * std::tan(gateRake); };
    const float zCab = pickup ? zR + 1.85f : gateAt(belt);
    const char* cab = "cabin";
    char nm[32], dn[32];

    B.span("rails", PartKind::Frame, nullptr, -0.42f, 0.42f, 0.42f, 0.60f, zR + 0.10f, zF - 0.12f, 480.0f, PartMaterial::HighSteel);
    B.span("front_end", PartKind::FrontEnd, "rails", -0.90f, 0.90f, 0.50f, belt - 0.07f, zWall, zF - 0.10f, 90.0f);
    B.bolts(HoldKind::Mounted, 40000.0f, 0.42f, 0.58f, zWall + 0.10f, zF - 0.25f, 2);
    B.span("cabin", PartKind::Cabin, "rails", -0.5f * W + 0.02f, 0.5f * W - 0.02f, sill, H, zCab, zWall, pickup ? 430.0f : 650.0f, PartMaterial::HighSteel);
    B.bolts(HoldKind::Mounted, 45000.0f, 0.42f, 0.58f, zWall - 0.12f, zCab + 0.15f, pickup ? 3 : 4);
    if (pickup) {
        B.span("bed", PartKind::FlatBed, "rails", -0.5f * W + 0.02f, 0.5f * W - 0.02f, 0.62f, 1.34f, zR + 0.09f, zCab - 0.04f, 130.0f, PartMaterial::Steel);
        B.bolts(HoldKind::Bolted, 35000.0f, 0.42f, 0.62f, zCab - 0.20f, zR + 0.30f, 4);
        B.span("tailgate", PartKind::Tailgate, "bed", -0.80f, 0.80f, 0.76f, 1.33f, zR + 0.03f, zR + 0.09f, 26.0f);
        B.hinge(Vec3(-0.78f, 0.78f, zR + 0.06f), Vec3(0.78f, 0.78f, zR + 0.06f), Vec3(-1, 0, 0), 1.55f, { Vec3(-0.78f, 1.28f, zR + 0.06f), Vec3(0.78f, 1.28f, zR + 0.06f) }, 9000.0f, 7000.0f);
    } else {
        B.add("tailgate", PartKind::Tailgate, cab, (gateTop + gateFoot) * 0.5f, Vec3(0.80f, 0.5f * length(gateTop - gateFoot), 0.03f), 36.0f);
        B.last().rot = Quat::rotX(gateRake);
        B.hinge(gateTop + Vec3(-0.6f, 0, 0), gateTop + Vec3(0.6f, 0, 0), Vec3(1, 0, 0), 1.4f, { gateFoot + Vec3(0, 0.05f, 0.02f) }, 10000.0f, 9000.0f);
    }

    const float zEng = f.z - 0.02f;
    B.add("engine", PartKind::Engine, "rails", Vec3(0.0f, 0.77f, zEng), Vec3(0.34f, 0.29f, 0.36f), 235.0f, PartMaterial::Iron);
    B.hold(HoldKind::Mounted, 60000.0f, { Vec3(-0.38f, 0.60f, zEng), Vec3(0.38f, 0.60f, zEng), Vec3(0.0f, 0.54f, zEng - 0.34f) });
    B.add("gearbox", PartKind::Gearbox, "engine", Vec3(0.0f, 0.61f, zEng - 0.78f), Vec3(0.21f, 0.18f, 0.44f), 140.0f, PartMaterial::Aluminium);
    B.hold(HoldKind::Bolted, 110000.0f);
    B.add("radiator", PartKind::Radiator, "front_end", Vec3(0.0f, 0.80f, zF - 0.28f), Vec3(0.40f, 0.27f, 0.03f), 16.0f, PartMaterial::Aluminium);
    B.hold(HoldKind::Bolted, 6000.0f);
    B.add("battery", PartKind::Battery, "front_end", Vec3(-0.58f, 0.98f, f.z + 0.55f), Vec3(0.14f, 0.10f, 0.09f), 22.0f, PartMaterial::Plastic, -1);
    B.hold(HoldKind::Bolted, 4000.0f);
    B.add("fuel_tank", PartKind::FuelTank, "rails", Vec3(-0.10f, 0.52f, r.z + (pickup ? 1.25f : 0.95f)), Vec3(0.27f, 0.14f, 0.45f), 95.0f, PartMaterial::Plastic);
    B.hold(HoldKind::Bolted, 25000.0f);

    const float zCowl = zWall + 0.05f;
    B.span("hood", PartKind::Hood, "front_end", -0.80f, 0.80f, belt - 0.06f, belt, zCowl, zF - 0.11f, 16.0f, PartMaterial::Aluminium);
    B.hinge(Vec3(-0.72f, belt - 0.03f, zCowl + 0.01f), Vec3(0.72f, belt - 0.03f, zCowl + 0.01f), Vec3(-1, 0, 0), 1.0f, { Vec3(0.0f, belt - 0.06f, zF - 0.14f) }, 10000.0f, 7000.0f);
    // Doors of a row: two on a pickup and on the first two rows of an SUV.
    const float zD1 = zWall - 0.04f, zD2 = zD1 - 0.98f, zD3 = zD2 - (pickup ? 0.93f : 0.86f), xDoor = 0.5f * W - 0.05f, y0 = sill + 0.06f;
    for (int s = -1; s <= 1; s += 2) {
        for (int row = 0; row < 2; ++row) {
            const float z1 = row ? zD2 - 0.04f : zD1, z0 = row ? zD3 : zD2;
            std::snprintf(dn, sizeof dn, "door_%c%c", row ? 'r' : 'f', s < 0 ? 'l' : 'r');
            B.add(dn, PartKind::Door, cab, Vec3(s * xDoor, 0.5f * (y0 + belt), 0.5f * (z0 + z1)), Vec3(0.05f, 0.5f * (belt - y0), 0.5f * (z1 - z0)), row ? 31.0f : 37.0f, PartMaterial::Steel, s);
            B.hinge(Vec3(s * xDoor, y0 + 0.14f, z1), Vec3(s * xDoor, belt - 0.12f, z1), Vec3(0, (float)-s, 0), 1.2f, { Vec3(s * xDoor, 0.5f * (y0 + belt), z0) }, 18000.0f, 18000.0f);
            std::snprintf(nm, sizeof nm, "glass_%c%c", row ? 'r' : 'f', s < 0 ? 'l' : 'r');
            B.add(nm, PartKind::SideWindow, dn, Vec3(s * (0.5f * W - 0.09f), 0.5f * (belt + H) - 0.03f, 0.5f * (z0 + z1)), Vec3(0.004f, 0.5f * (H - belt) - 0.08f, 0.5f * (z1 - z0) - 0.05f), 4.6f, PartMaterial::Tempered, s);
            B.hold(HoldKind::Glued, 1700.0f);
        }
        if (!pickup) {
            B.span(s < 0 ? "glass_ql" : "glass_qr", PartKind::SideWindow, cab, s * (0.5f * W - 0.094f), s * (0.5f * W - 0.086f), belt + 0.05f, H - 0.11f, zR + 0.42f, zD3 - 0.12f, 5.2f, PartMaterial::Tempered, s);
            B.hold(HoldKind::Glued, 1700.0f);
        }
        B.add(sideName("mirror", s, nm, sizeof nm), PartKind::Mirror, s < 0 ? "door_fl" : "door_fr", Vec3(s * (0.5f * W + 0.12f), belt + 0.09f, zD1 - 0.12f), Vec3(0.12f, 0.12f, 0.06f), 1.9f, PartMaterial::Plastic, s);
        B.hold(HoldKind::Bolted, 1100.0f);
        B.span(sideName("fender", s, nm, sizeof nm), PartKind::Fender, "front_end", s * (0.5f * W - 0.10f), s * (0.5f * W - 0.02f), 0.56f, belt - 0.01f, zWall + 0.02f, zF - 0.17f, 6.5f, PartMaterial::Steel, s);
        B.hold(HoldKind::Bolted, 4500.0f);
        B.add(sideName("head", s, nm, sizeof nm), PartKind::HeadLamp, "front_end", Vec3(s * 0.76f, 0.94f, zF - 0.12f), Vec3(0.17f, 0.10f, 0.08f), 3.4f, PartMaterial::Plastic, s);
        B.hold(HoldKind::Bolted, 1800.0f);
        if (pickup) B.add(sideName("tail", s, nm, sizeof nm), PartKind::TailLamp, "bed", Vec3(s * 0.905f, 1.06f, zR + 0.07f), Vec3(0.08f, 0.22f, 0.05f), 1.8f, PartMaterial::Plastic, s);
        else B.add(sideName("tail", s, nm, sizeof nm), PartKind::TailLamp, cab, Vec3(s * 0.905f, 1.06f, gateAt(1.06f) + 0.02f), Vec3(0.08f, 0.20f, 0.06f), 1.8f, PartMaterial::Plastic, s);
        B.hold(HoldKind::Bolted, 1800.0f);
        B.add(sideName("seat", s, nm, sizeof nm), PartKind::Seat, cab, Vec3(s * 0.42f, 0.90f, zD2 + 0.22f), Vec3(0.27f, 0.42f, 0.30f), 27.0f, PartMaterial::Steel, s);
        B.hold(HoldKind::Bolted, 45000.0f);
    }
    B.add("seat_rear", PartKind::Seat, cab, Vec3(0.0f, 0.90f, zD3 + 0.28f), Vec3(0.70f, 0.42f, 0.30f), 44.0f);
    B.hold(HoldKind::Bolted, 45000.0f);
    if (!pickup) {
        B.add("seat_third", PartKind::Seat, cab, Vec3(0.0f, 0.95f, zD3 - 0.62f), Vec3(0.60f, 0.38f, 0.27f), 38.0f);
        B.hold(HoldKind::Bolted, 40000.0f);
    }
    B.add("grille", PartKind::Grille, "front_end", Vec3(0.0f, 0.94f, zF - 0.08f), Vec3(0.56f, 0.15f, 0.03f), 4.0f, PartMaterial::Plastic);
    B.hold(HoldKind::Bolted, 1800.0f);
    B.span("bumper_f", PartKind::BumperFront, "rails", -0.97f, 0.97f, 0.46f, 0.74f, zF - 0.14f, zF, pickup ? 24.0f : 14.0f, pickup ? PartMaterial::Steel : PartMaterial::Plastic);
    B.hold(HoldKind::Bolted, 14000.0f, { Vec3(-0.40f, 0.52f, zF - 0.13f), Vec3(0.40f, 0.52f, zF - 0.13f) });
    B.span("bumper_r", PartKind::BumperRear, "rails", -0.95f, 0.95f, 0.50f, 0.72f, zR, zR + 0.13f, pickup ? 28.0f : 13.0f, pickup ? PartMaterial::Steel : PartMaterial::Plastic);
    B.hold(HoldKind::Bolted, 14000.0f, { Vec3(-0.40f, 0.54f, zR + 0.12f), Vec3(0.40f, 0.54f, zR + 0.12f) });

    const float rake = 0.90f, half = 0.5f * (H - belt) / std::cos(rake) - 0.06f;
    B.add("windscreen", PartKind::Windscreen, cab, Vec3(0.0f, 0.5f * (belt + H) - 0.01f, zWall + 0.02f - half * std::sin(rake)), Vec3(0.78f, half, 0.004f), 17.0f, PartMaterial::Laminated);
    B.last().rot = Quat::rotX(-rake);
    B.hold(HoldKind::Glued, 4500.0f);
    if (pickup) {
        B.add("rear_window", PartKind::RearWindow, cab, Vec3(0.0f, 0.5f * (belt + H) - 0.03f, zCab + 0.03f), Vec3(0.70f, 0.5f * (H - belt) - 0.09f, 0.004f), 9.0f, PartMaterial::Tempered);
        B.last().rot = Quat::rotX(0.06f);
    } else {
        const float y = 0.5f * (belt + H) - 0.03f;
        B.add("rear_window", PartKind::RearWindow, "tailgate", Vec3(0.0f, y, gateAt(y) - 0.015f), Vec3(0.70f, 0.5f * (H - belt) - 0.09f, 0.004f), 9.0f, PartMaterial::Tempered);
        B.last().rot = Quat::rotX(gateRake);
    }
    B.hold(HoldKind::Glued, 2800.0f);
    B.add("steer_wheel", PartKind::SteerWheel, cab, Vec3(-0.42f, 1.10f, zD2 + 0.66f), Vec3(0.19f, 0.19f, 0.04f), 3.6f, PartMaterial::Aluminium, -1);
    B.hold(HoldKind::Bolted, 9000.0f);
    if (pickup) {
        B.axleBeam(1, "rails", 112.0f, 0.42f, 80000.0f);
        B.balance({ "rails", "front_end", "cabin", "bed" });
    } else B.balance({ "rails", "front_end", "cabin" });
    return B.done();
}

// ----------------------------------------------------------------- trucks ---
// A cab over its engine: a tall box on four rubber mounts that tips forward to
// get at the engine, doors beside the wheels, one flat windscreen across it.
struct CabOver {
    float hw, y0, y1, len;                  // the shell: half width, floor, roof, front to back
    float belt, doorFoot, doorAt, doorLen;  // doorAt: from the front face to the door's front edge
    float kg, mountN;
    float small;                            // its doors, glass and seats against a 7.5-tonner's
    const char* lampsOn; float lampX, lampY;
};

static void cabOver(Maker& B, const CabOver& c) {
    const float zF = B.d.zFront, zB = zF - 0.05f - c.len;
    char nm[32];
    B.span("cab", PartKind::Cabin, "rails", -c.hw, c.hw, c.y0, c.y1, zB, zF - 0.05f, c.kg);
    B.hold(HoldKind::Mounted, c.mountN, { Vec3(-0.43f, c.y0 + 0.06f, zF - 0.30f), Vec3(0.43f, c.y0 + 0.06f, zF - 0.30f),
                                          Vec3(-0.43f, c.y0 + 0.06f, zB + 0.12f), Vec3(0.43f, c.y0 + 0.06f, zB + 0.12f) });
    const float zd1 = zF - c.doorAt, zd0 = zd1 - c.doorLen, yd = 0.5f * (c.doorFoot + c.belt), k = c.small;
    for (int s = -1; s <= 1; s += 2) {
        const char* door = s < 0 ? "door_fl" : "door_fr";
        const float x = s * (c.hw - 0.02f);
        B.add(door, PartKind::Door, "cab", Vec3(x, yd, 0.5f * (zd0 + zd1)), Vec3(0.05f, 0.5f * (c.belt - c.doorFoot), 0.5f * c.doorLen), 42.0f * k, PartMaterial::Steel, s);
        B.hinge(Vec3(x, c.doorFoot + 0.17f, zd1), Vec3(x, c.belt - 0.12f, zd1), Vec3(0, (float)-s, 0), 1.2f, { Vec3(x, yd, zd0) }, 18000.0f * k, 18000.0f * k);
        const float yw0 = c.belt + 0.02f, yw1 = c.y1 - 0.10f;
        B.add(s < 0 ? "glass_fl" : "glass_fr", PartKind::SideWindow, door, Vec3(s * (c.hw - 0.03f), 0.5f * (yw0 + yw1), 0.5f * (zd0 + zd1)),
              Vec3(0.004f, 0.5f * (yw1 - yw0), 0.5f * c.doorLen - 0.04f), 5.0f * k, PartMaterial::Tempered, s);
        B.hold(HoldKind::Glued, 2000.0f * k);
        B.add(sideName("mirror", s, nm, sizeof nm), PartKind::Mirror, door, Vec3(s * (c.hw + 0.18f), c.belt + 0.23f, zd1 + 0.10f), Vec3(0.12f, 0.24f, 0.06f), 5.5f * k, PartMaterial::Plastic, s);
        B.hold(HoldKind::Bolted, 1600.0f * k);
        B.add(sideName("head", s, nm, sizeof nm), PartKind::HeadLamp, c.lampsOn, Vec3(s * c.lampX, c.lampY, zF - (std::string(c.lampsOn) == "cab" ? 0.10f : 0.05f)), Vec3(0.17f, 0.10f, 0.08f), 4.0f * k, PartMaterial::Plastic, s);
        B.hold(HoldKind::Bolted, 2500.0f * k);
        B.add(sideName("seat", s, nm, sizeof nm), PartKind::Seat, "cab", Vec3(s * 0.60f * c.hw, c.doorFoot + 0.42f, zd0 + 0.08f), Vec3(0.26f, 0.42f, 0.28f), 32.0f * k, PartMaterial::Steel, s);
        B.hold(HoldKind::Bolted, 40000.0f);
    }
    B.span("windscreen", PartKind::Windscreen, "cab", -c.hw + 0.08f, c.hw - 0.08f, c.belt - 0.18f, c.y1 - 0.06f, zF - 0.104f, zF - 0.096f, 24.0f * k, PartMaterial::Laminated);
    B.last().rot = Quat::rotX(-0.12f);
    B.hold(HoldKind::Glued, 6000.0f * k);
    B.span("grille", PartKind::Grille, "cab", -c.hw + 0.22f, c.hw - 0.22f, c.y0 + 0.32f, c.belt - 0.28f, zF - 0.09f, zF - 0.03f, 9.0f * k, PartMaterial::Plastic);
    B.hold(HoldKind::Bolted, 2500.0f * k);
    B.add("steer_wheel", PartKind::SteerWheel, "cab", Vec3(-0.60f * c.hw, c.belt - 0.22f, zd1 - 0.44f), Vec3(0.22f, 0.10f, 0.22f), 5.0f, PartMaterial::Aluminium, -1);
    B.hold(HoldKind::Bolted, 9000.0f);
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
    f.brakeShare = 0.5f; f.suspension = SuspensionKind::SolidLeaf; f.wheelMass = 62.0f; f.ratedLoad = 3200.0f;
    AxleDef r = f;
    r.z = -0.5f * wb; r.track = 1.72f; r.dual = true; r.steered = false; r.driven = true; r.handbrake = true; r.wheelMass = 120.0f;
    r.ratedLoad = 5300.0f;
    d.axles = { f, r };
    d.zFront = 0.5f * wb + 1.15f;
    d.cg = Vec3(0.0f, 1.08f, wb * (2580.0f / 4700.0f - 0.5f));      // 2.58 t on the front axle
    const float zF = d.zFront, zR = zF - d.length, zCab = zF - 1.75f, W = d.width;
    char nm[32];

    B.span("rails", PartKind::Frame, nullptr, -0.43f, 0.43f, 0.61f, 0.83f, zR + 0.10f, zF - 0.22f, 820.0f, PartMaterial::HighSteel);
    CabOver c;
    c.hw = 1.02f; c.y0 = 0.72f; c.y1 = 2.32f; c.len = 1.70f; c.belt = 1.72f; c.doorFoot = 0.88f; c.doorAt = 0.28f; c.doorLen = 1.00f;
    c.kg = 620.0f; c.mountN = 60000.0f; c.small = 1.0f; c.lampsOn = "cab"; c.lampX = 0.78f; c.lampY = 0.92f;
    cabOver(B, c);
    B.add("engine", PartKind::Engine, "rails", Vec3(0.0f, 0.84f, zF - 1.05f), Vec3(0.34f, 0.38f, 0.48f), 460.0f, PartMaterial::Iron);
    B.hold(HoldKind::Mounted, 90000.0f, { Vec3(-0.40f, 0.76f, zF - 0.75f), Vec3(0.40f, 0.76f, zF - 0.75f), Vec3(-0.40f, 0.76f, zF - 1.45f), Vec3(0.40f, 0.76f, zF - 1.45f) });
    B.add("gearbox", PartKind::Gearbox, "engine", Vec3(0.0f, 0.74f, zF - 1.85f), Vec3(0.22f, 0.22f, 0.32f), 140.0f, PartMaterial::Aluminium);
    B.hold(HoldKind::Bolted, 120000.0f);
    B.add("radiator", PartKind::Radiator, "rails", Vec3(0.0f, 0.95f, zF - 0.38f), Vec3(0.36f, 0.34f, 0.05f), 32.0f, PartMaterial::Aluminium);
    B.hold(HoldKind::Bolted, 9000.0f);
    B.add("battery", PartKind::Battery, "rails", Vec3(-0.66f, 0.68f, 0.35f), Vec3(0.18f, 0.16f, 0.26f), 78.0f, PartMaterial::Plastic, -1);
    B.hold(HoldKind::Bolted, 16000.0f);
    B.add("fuel_tank", PartKind::FuelTank, "rails", Vec3(0.72f, 0.66f, 0.10f), Vec3(0.25f, 0.24f, 0.42f), 115.0f, PartMaterial::Steel, 1);
    B.hold(HoldKind::Bolted, 22000.0f);
    B.axleBeam(0, "rails", 190.0f, 0.43f, 120000.0f);
    B.axleBeam(1, "rails", 290.0f, 0.43f, 160000.0f);
    B.span("box", PartKind::CargoBox, "rails", -0.5f * W, 0.5f * W, 0.86f, 3.24f, zR + 0.05f, zCab - 0.12f, 850.0f, PartMaterial::Aluminium);
    B.bolts(HoldKind::Bolted, 40000.0f, 0.43f, 0.88f, zCab - 0.40f, zR + 0.45f, 4);
    B.span("roll_door", PartKind::RollDoor, "box", -0.5f * W + 0.10f, 0.5f * W - 0.10f, 1.00f, 3.00f, zR + 0.03f, zR + 0.09f, 85.0f, PartMaterial::Aluminium);
    B.slide(Vec3(-0.5f * W + 0.10f, 2.00f, zR + 0.06f), Vec3(0.5f * W - 0.10f, 2.00f, zR + 0.06f), Vec3(0, 1, 0), 2.0f, Vec3(0.0f, 1.02f, zR + 0.06f), 9000.0f, 9000.0f);
    B.span("bumper_f", PartKind::BumperFront, "rails", -1.08f, 1.08f, 0.41f, 0.75f, zF - 0.19f, zF - 0.01f, 58.0f);
    B.hold(HoldKind::Bolted, 30000.0f, { Vec3(-0.43f, 0.66f, zF - 0.20f), Vec3(0.43f, 0.66f, zF - 0.20f) });
    B.span("underrun", PartKind::UnderrunBar, "rails", -1.05f, 1.05f, 0.44f, 0.60f, zR + 0.06f, zR + 0.18f, 46.0f);
    B.hold(HoldKind::Bolted, 50000.0f, { Vec3(-0.43f, 0.60f, zR + 0.16f), Vec3(0.43f, 0.60f, zR + 0.16f) });
    for (int s = -1; s <= 1; s += 2) {
        B.add(sideName("tail", s, nm, sizeof nm), PartKind::TailLamp, "underrun", Vec3(s * 0.90f, 0.66f, zR + 0.08f), Vec3(0.16f, 0.07f, 0.04f), 2.0f, PartMaterial::Plastic, s);
        B.hold(HoldKind::Bolted, 2500.0f);
        // Side guards hang from the box's floor.
        B.add(sideName("skirt", s, nm, sizeof nm), PartKind::SideSkirt, "box", Vec3(s * 1.08f, 0.62f, -0.60f), Vec3(0.02f, 0.22f, 0.55f), 14.0f, PartMaterial::Aluminium, s);
        B.hold(HoldKind::Bolted, 5000.0f, { Vec3(s * 1.08f, 0.84f, -0.15f), Vec3(s * 1.08f, 0.84f, -1.05f) });
    }
    B.balance({ "rails", "cab", "box" });
    return B.done();
}

// A 26 tonne 6x4 tipper: the heavy cab-over, two driven axles on a leaf bogie,
// a steel tub hinged behind the last axle and lifted by a ram at its front.
static VehicleDef tipper() {
    Maker B;
    VehicleDef& d = B.d;
    d.name = "tipper";
    d.cls = VehicleClass::Truck;
    d.frame = FrameKind::Ladder;
    d.mass = 12100.0f;
    d.length = 7.55f; d.width = 2.55f; d.height = 3.10f; d.clearance = 0.32f;
    d.diesel = dieselDrive(DieselKind::Medium);
    d.steerLock = 0.84f;
    d.brakeDelay = 0.30f;
    AxleDef f;
    f.z = 2.50f; f.track = 2.05f; f.tyreRadius = 0.52f; f.tyreWidth = 0.315f; f.steered = true;
    f.suspension = SuspensionKind::SolidLeaf; f.wheelMass = 180.0f; f.ratedLoad = 8000.0f;
    AxleDef r = f;
    r.z = -1.10f; r.track = 1.83f; r.dual = true; r.steered = false; r.driven = true; r.handbrake = true;
    r.wheelMass = 285.0f; r.ratedLoad = 9500.0f; r.suspension = SuspensionKind::Bogie;
    AxleDef r2 = r;
    r2.z = -2.50f;
    d.axles = { f, r, r2 };
    B.brakesByPlate();
    d.zFront = f.z + 1.475f;
    d.cg = Vec3(0.0f, 1.24f, (5500.0f * f.z + 6600.0f * 0.5f * (r.z + r2.z)) / d.mass);   // 5.5 t on the front axle
    const float zF = d.zFront, zR = zF - d.length;
    char nm[32];

    B.span("rails", PartKind::Frame, nullptr, -0.43f, 0.43f, 0.79f, 1.07f, zR + 0.05f, zF - 0.25f, 2100.0f, PartMaterial::HighSteel);
    B.span("bumper_f", PartKind::BumperFront, "rails", -1.24f, 1.24f, 0.36f, 0.96f, zF - 0.23f, zF - 0.01f, 150.0f);
    B.hold(HoldKind::Bolted, 60000.0f, { Vec3(-0.43f, 0.86f, zF - 0.24f), Vec3(0.43f, 0.86f, zF - 0.24f) });
    CabOver c;
    c.hw = 1.20f; c.y0 = 1.00f; c.y1 = 2.97f; c.len = 1.90f; c.belt = 2.02f; c.doorFoot = 1.12f; c.doorAt = 0.32f; c.doorLen = 1.05f;
    c.kg = 950.0f; c.mountN = 90000.0f; c.small = 1.3f; c.lampsOn = "bumper_f"; c.lampX = 0.98f; c.lampY = 0.70f;
    cabOver(B, c);
    B.add("engine", PartKind::Engine, "rails", Vec3(0.0f, 1.00f, zF - 1.30f), Vec3(0.42f, 0.46f, 0.62f), 1060.0f, PartMaterial::Iron);
    B.hold(HoldKind::Mounted, 180000.0f, { Vec3(-0.42f, 0.92f, zF - 0.90f), Vec3(0.42f, 0.92f, zF - 0.90f), Vec3(-0.42f, 0.92f, zF - 1.80f), Vec3(0.42f, 0.92f, zF - 1.80f) });
    B.add("gearbox", PartKind::Gearbox, "engine", Vec3(0.0f, 0.90f, zF - 2.32f), Vec3(0.28f, 0.30f, 0.40f), 300.0f, PartMaterial::Aluminium);
    B.hold(HoldKind::Bolted, 250000.0f);
    B.add("radiator", PartKind::Radiator, "rails", Vec3(0.0f, 1.15f, zF - 0.48f), Vec3(0.45f, 0.42f, 0.08f), 95.0f, PartMaterial::Aluminium);
    B.hold(HoldKind::Bolted, 18000.0f);
    B.add("battery", PartKind::Battery, "rails", Vec3(-0.75f, 0.80f, 0.70f), Vec3(0.28f, 0.22f, 0.36f), 150.0f, PartMaterial::Plastic, -1);
    B.hold(HoldKind::Bolted, 30000.0f);
    B.add("fuel_tank", PartKind::FuelTank, "rails", Vec3(0.78f, 0.78f, 0.75f), Vec3(0.31f, 0.31f, 0.60f), 270.0f, PartMaterial::Steel, 1);
    B.hold(HoldKind::Bolted, 45000.0f);
    B.axleBeam(0, "rails", 330.0f, 0.43f, 220000.0f);
    B.axleBeam(1, "rails", 720.0f, 0.43f, 300000.0f);        // its share of the bogie's springs and rods too
    B.axleBeam(2, "rails", 690.0f, 0.43f, 300000.0f);
    // The tub, 4.85 m, on a subframe a hand and a half high over the rails: its load has to sit well back, or 26 t are more than the
    // front axle bears. Its headboard stands as high as the box, its sides as high as
    // the tailgate. It turns on two pivots behind the bogie; the ram and the
    // hold-downs at its front are its latch.
    B.span("bed", PartKind::FlatBed, "rails", -1.25f, 1.25f, 1.08f, 3.08f, zR + 0.09f, zR + 4.94f, 2700.0f);
    B.hinge(Vec3(-0.43f, 1.12f, zR + 0.25f), Vec3(0.43f, 1.12f, zR + 0.25f), Vec3(-1, 0, 0), 0.87f,
            { Vec3(-0.43f, 1.12f, zR + 4.67f), Vec3(0.43f, 1.12f, zR + 4.67f) }, 400000.0f, 150000.0f);
    B.span("tailgate", PartKind::Tailgate, "bed", -1.18f, 1.18f, 1.48f, 2.56f, zR + 0.01f, zR + 0.09f, 190.0f);
    B.hinge(Vec3(-1.15f, 2.54f, zR + 0.05f), Vec3(1.15f, 2.54f, zR + 0.05f), Vec3(1, 0, 0), 1.2f, { Vec3(-0.95f, 1.50f, zR + 0.05f), Vec3(0.95f, 1.50f, zR + 0.05f) }, 40000.0f, 35000.0f);
    B.span("underrun", PartKind::UnderrunBar, "rails", -1.15f, 1.15f, 0.48f, 0.78f, zR + 0.06f, zR + 0.18f, 85.0f);
    B.hold(HoldKind::Bolted, 90000.0f, { Vec3(-0.43f, 0.78f, zR + 0.12f), Vec3(0.43f, 0.78f, zR + 0.12f) });
    for (int s = -1; s <= 1; s += 2) {
        B.add(sideName("tail", s, nm, sizeof nm), PartKind::TailLamp, "underrun", Vec3(s * 0.92f, 0.69f, zR + 0.05f), Vec3(0.19f, 0.07f, 0.04f), 3.0f, PartMaterial::Plastic, s);
        B.hold(HoldKind::Bolted, 3000.0f);
    }
    B.balance({ "rails", "cab", "bed" });
    return B.done();
}

// A 6x4 tractor, long nose: the engine ahead of the cab under a fibreglass
// bonnet that tips forward with its wings, saddle tanks, a fifth wheel over
// the bogie.
static VehicleDef tractor() {
    Maker B;
    VehicleDef& d = B.d;
    d.name = "tractor";
    d.cls = VehicleClass::Tractor;
    d.frame = FrameKind::Ladder;
    d.mass = 7700.0f;
    d.length = 7.30f; d.width = 2.50f; d.height = 2.98f; d.clearance = 0.30f;
    d.diesel = dieselDrive(DieselKind::Heavy);
    d.steerLock = 0.87f;
    d.brakeDelay = 0.30f;
    AxleDef f;
    f.z = 2.63f; f.track = 2.06f; f.tyreRadius = 0.51f; f.tyreWidth = 0.295f; f.steered = true;
    f.suspension = SuspensionKind::SolidLeaf; f.wheelMass = 155.0f; f.ratedLoad = 5450.0f;
    AxleDef r = f;
    r.z = -1.31f; r.track = 1.83f; r.dual = true; r.steered = false; r.driven = true; r.handbrake = true;
    r.wheelMass = 250.0f; r.ratedLoad = 7700.0f; r.suspension = SuspensionKind::SolidAir;
    AxleDef r2 = r;
    r2.z = -2.63f;
    d.axles = { f, r, r2 };
    B.brakesByPlate();
    d.zFront = f.z + 1.25f;
    d.cg = Vec3(0.0f, 0.93f, (4350.0f * f.z + 3350.0f * 0.5f * (r.z + r2.z)) / d.mass);   // 4.35 t on the steer axle
    const float zF = d.zFront, zR = zF - d.length, zC1 = zF - 1.62f, zC0 = zF - 2.95f;
    char nm[32];

    B.span("rails", PartKind::Frame, nullptr, -0.43f, 0.43f, 0.72f, 1.00f, zR, zF - 0.22f, 1500.0f, PartMaterial::HighSteel);
    B.span("bumper_f", PartKind::BumperFront, "rails", -1.21f, 1.21f, 0.38f, 0.76f, zF - 0.20f, zF, 70.0f);
    B.hold(HoldKind::Bolted, 45000.0f, { Vec3(-0.43f, 0.74f, zF - 0.20f), Vec3(0.43f, 0.74f, zF - 0.20f) });
    B.span("cab", PartKind::Cabin, "rails", -1.05f, 1.05f, 0.98f, 2.97f, zC0, zC1, 760.0f, PartMaterial::Aluminium);
    B.hold(HoldKind::Mounted, 80000.0f, { Vec3(-0.43f, 1.00f, zC1 - 0.12f), Vec3(0.43f, 1.00f, zC1 - 0.12f), Vec3(-0.43f, 1.00f, zC0 + 0.12f), Vec3(0.43f, 1.00f, zC0 + 0.12f) });
    B.add("engine", PartKind::Engine, "rails", Vec3(0.0f, 1.02f, zF - 1.20f), Vec3(0.40f, 0.50f, 0.65f), 1300.0f, PartMaterial::Iron);
    B.hold(HoldKind::Mounted, 180000.0f, { Vec3(-0.42f, 0.90f, zF - 0.80f), Vec3(0.42f, 0.90f, zF - 0.80f), Vec3(-0.42f, 0.90f, zF - 1.75f), Vec3(0.42f, 0.90f, zF - 1.75f) });
    B.add("gearbox", PartKind::Gearbox, "engine", Vec3(0.0f, 0.88f, zF - 2.22f), Vec3(0.28f, 0.28f, 0.38f), 300.0f, PartMaterial::Aluminium);
    B.hold(HoldKind::Bolted, 250000.0f);
    B.add("radiator", PartKind::Radiator, "rails", Vec3(0.0f, 1.22f, zF - 0.42f), Vec3(0.50f, 0.48f, 0.08f), 110.0f, PartMaterial::Aluminium);
    B.hold(HoldKind::Bolted, 18000.0f);
    // The bonnet turns on its lower front edge, the wings and lamps with it.
    B.span("hood", PartKind::Hood, "rails", -0.62f, 0.62f, 1.00f, 1.90f, zC1 + 0.03f, zF - 0.16f, 90.0f, PartMaterial::Fibreglass);
    B.hinge(Vec3(-0.40f, 1.01f, zF - 0.20f), Vec3(0.40f, 1.01f, zF - 0.20f), Vec3(1, 0, 0), 1.35f, { Vec3(-0.58f, 1.06f, zC1 + 0.05f), Vec3(0.58f, 1.06f, zC1 + 0.05f) }, 20000.0f, 6000.0f);
    B.span("grille", PartKind::Grille, "hood", -0.46f, 0.46f, 1.04f, 1.70f, zF - 0.17f, zF - 0.11f, 9.0f, PartMaterial::Plastic);
    B.hold(HoldKind::Bolted, 2500.0f);
    for (int s = -1; s <= 1; s += 2) {
        const char* wing = s < 0 ? "fender_l" : "fender_r";
        B.span(wing, PartKind::Fender, "hood", s * 0.62f, s * 1.20f, 0.62f, 1.32f, f.z - 0.56f, f.z + 0.70f, 24.0f, PartMaterial::Fibreglass, s);
        B.hold(HoldKind::Bolted, 8000.0f, { Vec3(s * 0.62f, 1.20f, f.z - 0.30f), Vec3(s * 0.62f, 1.20f, f.z + 0.50f) });
        B.add(sideName("head", s, nm, sizeof nm), PartKind::HeadLamp, wing, Vec3(s * 0.92f, 1.00f, f.z + 0.72f), Vec3(0.17f, 0.12f, 0.10f), 5.0f, PartMaterial::Plastic, s);
        B.hold(HoldKind::Bolted, 2500.0f);
        const char* door = s < 0 ? "door_fl" : "door_fr";
        const float zd1 = zC1 - 0.22f, zd0 = zC0 + 0.12f;
        B.span(door, PartKind::Door, "cab", s * 0.98f, s * 1.08f, 1.06f, 1.94f, zd0, zd1, 45.0f, PartMaterial::Aluminium, s);
        B.hinge(Vec3(s * 1.03f, 1.20f, zd1), Vec3(s * 1.03f, 1.82f, zd1), Vec3(0, (float)-s, 0), 1.25f, { Vec3(s * 1.03f, 1.50f, zd0) }, 20000.0f, 20000.0f);
        B.span(s < 0 ? "glass_fl" : "glass_fr", PartKind::SideWindow, door, s * 1.008f, s * 1.016f, 1.97f, 2.72f, zd0 + 0.05f, zd1 - 0.05f, 6.5f, PartMaterial::Tempered, s);
        B.hold(HoldKind::Glued, 2200.0f);
        B.add(sideName("mirror", s, nm, sizeof nm), PartKind::Mirror, door, Vec3(s * 1.24f, 2.12f, zd1 - 0.02f), Vec3(0.13f, 0.28f, 0.07f), 7.0f, PartMaterial::Plastic, s);
        B.hold(HoldKind::Bolted, 1800.0f);
        B.add(sideName("seat", s, nm, sizeof nm), PartKind::Seat, "cab", Vec3(s * 0.58f, 1.55f, zC0 + 0.36f), Vec3(0.27f, 0.45f, 0.30f), 38.0f, PartMaterial::Steel, s);
        B.hold(HoldKind::Bolted, 40000.0f);
        B.add(sideName("fuel_tank", s, nm, sizeof nm), PartKind::FuelTank, "rails", Vec3(s * 0.80f, 0.68f, 1.25f), Vec3(0.32f, 0.32f, 0.70f), 330.0f, PartMaterial::Aluminium, s);
        B.hold(HoldKind::Bolted, 45000.0f);
        B.add(sideName("tail", s, nm, sizeof nm), PartKind::TailLamp, "rails", Vec3(s * 0.30f, 0.86f, zR + 0.02f), Vec3(0.11f, 0.08f, 0.03f), 2.0f, PartMaterial::Plastic, s);
        B.hold(HoldKind::Bolted, 2500.0f);
    }
    B.add("battery", PartKind::Battery, "rails", Vec3(-0.71f, 0.72f, 0.08f), Vec3(0.24f, 0.20f, 0.30f), 130.0f, PartMaterial::Plastic, -1);
    B.hold(HoldKind::Bolted, 30000.0f);
    const float rake = 0.42f, half = 0.46f;
    B.add("windscreen", PartKind::Windscreen, "cab", Vec3(0.0f, 2.32f, zC1 - 0.02f - half * std::sin(rake)), Vec3(0.94f, half, 0.004f), 26.0f, PartMaterial::Laminated);
    B.last().rot = Quat::rotX(-rake);
    B.hold(HoldKind::Glued, 6000.0f);
    B.add("rear_window", PartKind::RearWindow, "cab", Vec3(0.0f, 2.32f, zC0 + 0.01f), Vec3(0.55f, 0.26f, 0.004f), 7.0f, PartMaterial::Tempered);
    B.hold(HoldKind::Glued, 2500.0f);
    B.add("steer_wheel", PartKind::SteerWheel, "cab", Vec3(-0.58f, 1.82f, zC0 + 0.86f), Vec3(0.23f, 0.11f, 0.23f), 6.0f, PartMaterial::Aluminium, -1);
    B.hold(HoldKind::Bolted, 9000.0f);
    B.axleBeam(0, "rails", 300.0f, 0.43f, 200000.0f);
    B.axleBeam(1, "rails", 520.0f, 0.43f, 280000.0f);
    B.axleBeam(2, "rails", 490.0f, 0.43f, 280000.0f);
    B.add("fifth_wheel", PartKind::FifthWheel, "rails", Vec3(0.0f, 1.10f, -1.80f), Vec3(0.46f, 0.10f, 0.46f), 200.0f, PartMaterial::Iron);
    B.bolts(HoldKind::Bolted, 160000.0f, 0.43f, 1.02f, -1.45f, -2.15f, 2);
    B.balance({ "rails", "cab", "engine" });
    return B.done();
}

// A 13.6 m box semi-trailer: a shallow neck over the tractor, deep beams behind
// it, three axles on air. It stands on its legs or on a fifth wheel; the pin's
// plate is where the tractor's is (1.20 m).
static VehicleDef semiTrailer() {
    Maker B;
    VehicleDef& d = B.d;
    d.name = "semi_trailer";
    d.cls = VehicleClass::Trailer;
    d.frame = FrameKind::Ladder;
    d.hasPowertrain = false;
    d.brakeDelay = 0.40f;
    d.mass = 7200.0f;
    d.length = 13.60f; d.width = 2.55f; d.height = 4.00f; d.clearance = 0.32f;
    AxleDef a;
    a.track = 2.04f; a.tyreRadius = 0.53f; a.tyreWidth = 0.385f; a.brakeShare = 1.0f / 3.0f;
    a.suspension = SuspensionKind::SolidAir; a.wheelMass = 180.0f; a.ratedLoad = 9000.0f;
    for (int i = 0; i < 3; ++i) { a.z = 1.31f * (float)(1 - i); a.handbrake = i > 0; d.axles.push_back(a); }
    const float zPin = 7.70f;
    d.zFront = zPin + 1.60f;
    d.cg = Vec3(0.0f, 1.62f, zPin * 1300.0f / d.mass);            // 1.3 t on the pin
    const float zF = d.zFront, zR = zF - d.length;
    char nm[32];

    B.span("rails", PartKind::Frame, nullptr, -0.50f, 0.50f, 1.20f, 1.36f, zR + 0.06f, zF - 0.04f, 900.0f, PartMaterial::HighSteel);
    B.span("beams", PartKind::Frame, "rails", -0.50f, 0.50f, 0.88f, 1.21f, zR + 0.10f, 4.90f, 750.0f, PartMaterial::HighSteel);
    B.span("box", PartKind::CargoBox, "rails", -1.275f, 1.275f, 1.36f, 4.00f, zR + 0.06f, zF, 2900.0f, PartMaterial::Aluminium);
    B.bolts(HoldKind::Bolted, 60000.0f, 0.50f, 1.36f, zF - 0.40f, zR + 0.40f, 8);
    for (int s = -1; s <= 1; s += 2) {
        B.span(sideName("door_back", s, nm, sizeof nm), PartKind::Door, "box", s * 0.01f, s * 1.255f, 1.42f, 3.92f, zR, zR + 0.06f, 115.0f, PartMaterial::Aluminium, s);
        B.hinge(Vec3(s * 1.24f, 1.70f, zR + 0.03f), Vec3(s * 1.24f, 3.60f, zR + 0.03f), Vec3(0, (float)-s, 0), 1.6f,
                { Vec3(s * 0.03f, 1.45f, zR + 0.03f), Vec3(s * 0.03f, 3.89f, zR + 0.03f) }, 25000.0f, 20000.0f);
        B.span(sideName("skirt", s, nm, sizeof nm), PartKind::SideSkirt, "box", s * 1.21f, s * 1.25f, 0.50f, 1.33f, 2.00f, 4.75f, 42.0f, PartMaterial::Aluminium, s);
        B.hold(HoldKind::Bolted, 8000.0f, { Vec3(s * 1.23f, 1.32f, 2.10f), Vec3(s * 1.23f, 1.32f, 3.38f), Vec3(s * 1.23f, 1.32f, 4.65f) });
    }
    B.add("kingpin", PartKind::Hitch, "rails", Vec3(0.0f, 1.16f, zPin), Vec3(0.25f, 0.05f, 0.25f), 32.0f, PartMaterial::Steel);
    B.hold(HoldKind::Bolted, 250000.0f);
    B.span("legs", PartKind::LandingGear, "rails", -0.66f, 0.66f, 0.34f, 1.22f, 5.00f, 5.20f, 115.0f);
    B.hold(HoldKind::Bolted, 70000.0f, { Vec3(-0.50f, 1.20f, 5.10f), Vec3(0.50f, 1.20f, 5.10f) });
    for (int i = 0; i < 3; ++i) B.axleBeam(i, "beams", 330.0f, 0.50f, 200000.0f);
    B.span("underrun", PartKind::UnderrunBar, "beams", -1.22f, 1.22f, 0.46f, 0.88f, zR + 0.05f, zR + 0.17f, 75.0f);
    B.hold(HoldKind::Bolted, 90000.0f, { Vec3(-0.50f, 0.87f, zR + 0.12f), Vec3(0.50f, 0.87f, zR + 0.12f) });
    for (int s = -1; s <= 1; s += 2) {
        B.add(sideName("tail", s, nm, sizeof nm), PartKind::TailLamp, "underrun", Vec3(s * 0.96f, 0.76f, zR + 0.04f), Vec3(0.22f, 0.07f, 0.04f), 3.0f, PartMaterial::Plastic, s);
        B.hold(HoldKind::Bolted, 3000.0f);
    }
    B.balance({ "rails", "beams", "box" });
    return B.done();
}

// A 12 m city bus: one long body bolted all along a low ladder, the engine
// across the back, doors on the kerb side only, glass down both sides.
static VehicleDef cityBus() {
    Maker B;
    VehicleDef& d = B.d;
    d.name = "bus";
    d.cls = VehicleClass::Bus;
    d.frame = FrameKind::Ladder;
    d.mass = 12250.0f;
    d.length = 12.19f; d.width = 2.59f; d.height = 3.10f; d.clearance = 0.32f;
    d.diesel = dieselDrive(DieselKind::Bus);
    d.steerLock = 0.91f;
    d.brakeDelay = 0.30f;
    AxleDef f;
    f.z = 3.60f; f.track = 2.17f; f.tyreRadius = 0.485f; f.tyreWidth = 0.305f; f.steered = true;
    f.suspension = SuspensionKind::SolidAir; f.wheelMass = 150.0f; f.ratedLoad = 7100.0f;   // two 305/70 R22.5 at 3550 kg
    AxleDef r = f;
    r.z = -3.60f; r.track = 1.88f; r.dual = true; r.steered = false; r.driven = true; r.handbrake = true;
    r.wheelMass = 255.0f; r.ratedLoad = 11800.0f;
    d.axles = { f, r };
    B.brakesByPlate();
    d.zFront = f.z + 2.18f;
    d.cg = Vec3(0.0f, 1.12f, f.z * (4350.0f - 7900.0f) / d.mass);    // 4.35 t on the front axle
    const float zF = d.zFront, zR = zF - d.length;
    char nm[32];

    B.span("rails", PartKind::Frame, nullptr, -0.45f, 0.45f, 0.36f, 0.58f, zR + 0.13f, zF - 0.13f, 2300.0f, PartMaterial::HighSteel);
    B.span("cabin", PartKind::Cabin, "rails", -1.295f, 1.295f, 0.34f, 3.10f, zR + 0.08f, zF - 0.08f, 5200.0f);
    B.bolts(HoldKind::Bolted, 60000.0f, 0.45f, 0.57f, zF - 0.50f, zR + 0.60f, 9);
    B.add("engine", PartKind::Engine, "rails", Vec3(0.0f, 0.95f, zR + 1.30f), Vec3(0.45f, 0.45f, 0.60f), 1000.0f, PartMaterial::Iron);
    B.hold(HoldKind::Mounted, 150000.0f, { Vec3(-0.45f, 0.58f, zR + 0.90f), Vec3(0.45f, 0.58f, zR + 0.90f), Vec3(-0.45f, 0.58f, zR + 1.70f), Vec3(0.45f, 0.58f, zR + 1.70f) });
    B.add("gearbox", PartKind::Gearbox, "engine", Vec3(0.0f, 0.72f, zR + 2.28f), Vec3(0.28f, 0.25f, 0.40f), 390.0f, PartMaterial::Aluminium);
    B.hold(HoldKind::Bolted, 220000.0f);
    B.add("radiator", PartKind::Radiator, "rails", Vec3(0.0f, 1.05f, zR + 0.45f), Vec3(0.60f, 0.45f, 0.07f), 110.0f, PartMaterial::Aluminium);
    B.hold(HoldKind::Bolted, 15000.0f);
    B.add("battery", PartKind::Battery, "rails", Vec3(-0.78f, 0.52f, -1.80f), Vec3(0.28f, 0.14f, 0.36f), 150.0f, PartMaterial::Plastic, -1);
    B.hold(HoldKind::Bolted, 30000.0f);
    B.add("fuel_tank", PartKind::FuelTank, "rails", Vec3(0.82f, 0.52f, 2.00f), Vec3(0.34f, 0.17f, 0.90f), 370.0f, PartMaterial::Steel, 1);
    B.hold(HoldKind::Bolted, 45000.0f);
    B.axleBeam(0, "rails", 330.0f, 0.45f, 220000.0f);
    B.axleBeam(1, "rails", 780.0f, 0.45f, 300000.0f);   // dropped, with its hub gears

    // Two doors on the kerb side: ahead of the front axle and between the axles.
    const float xSide = 1.27f;
    struct Door { const char* name; float z0, z1; };
    const Door doors[2] = { { "door_fr", zF - 1.55f, zF - 0.35f }, { "door_rr", -1.40f, -0.10f } };
    for (const Door& q : doors) {
        B.span(q.name, PartKind::SlideDoor, "cabin", xSide - 0.03f, xSide + 0.02f, 0.38f, 2.42f, q.z0, q.z1, 85.0f, PartMaterial::Aluminium, 1);
        B.slide(Vec3(xSide, 2.40f, q.z0 + 0.1f), Vec3(xSide, 2.40f, q.z1 - 0.1f), Vec3(0, 0, -1), 1.05f, Vec3(xSide, 1.30f, q.z1), 12000.0f, 6000.0f);
    }
    // Panes between the pillars, front to back.
    const float left[][2] = { { 5.30f, 4.10f }, { 4.00f, 2.55f }, { 2.45f, 1.00f }, { 0.90f, -0.55f }, { -0.65f, -2.10f }, { -2.20f, -3.65f }, { -3.75f, -5.20f } };
    const float right[][2] = { { 4.10f, 2.80f }, { 2.70f, 1.40f }, { 1.30f, 0.00f }, { -1.50f, -2.80f }, { -2.90f, -4.05f }, { -4.15f, -5.20f } };
    auto pane = [&](int s, int i, const float (&z)[2]) {
        std::snprintf(nm, sizeof nm, "glass_%c%d", s < 0 ? 'l' : 'r', i);
        B.span(nm, PartKind::SideWindow, "cabin", s * 1.283f, s * 1.291f, 1.32f, 2.44f, z[1], z[0], 12.5f * (z[0] - z[1]), PartMaterial::Tempered, s);
        B.hold(HoldKind::Glued, 3000.0f);
    };
    for (int i = 0; i < (int)(sizeof left / sizeof left[0]); ++i) pane(-1, i, left[i]);
    for (int i = 0; i < (int)(sizeof right / sizeof right[0]); ++i) pane(1, i, right[i]);
    B.span("windscreen", PartKind::Windscreen, "cabin", -1.19f, 1.19f, 1.18f, 2.62f, zF - 0.174f, zF - 0.166f, 62.0f, PartMaterial::Laminated);
    B.last().rot = Quat::rotX(-0.10f);
    B.hold(HoldKind::Glued, 8000.0f);
    B.add("rear_window", PartKind::RearWindow, "cabin", Vec3(0.0f, 2.10f, zR + 0.09f), Vec3(0.90f, 0.32f, 0.004f), 15.0f, PartMaterial::Tempered);
    B.hold(HoldKind::Glued, 3500.0f);
    B.span("bumper_f", PartKind::BumperFront, "rails", -1.24f, 1.24f, 0.36f, 0.76f, zF - 0.14f, zF, 48.0f, PartMaterial::Plastic);
    B.hold(HoldKind::Bolted, 30000.0f, { Vec3(-0.45f, 0.48f, zF - 0.13f), Vec3(0.45f, 0.48f, zF - 0.13f) });
    B.span("bumper_r", PartKind::BumperRear, "rails", -1.24f, 1.24f, 0.36f, 0.76f, zR, zR + 0.14f, 46.0f, PartMaterial::Plastic);
    B.hold(HoldKind::Bolted, 30000.0f, { Vec3(-0.45f, 0.48f, zR + 0.13f), Vec3(0.45f, 0.48f, zR + 0.13f) });
    for (int s = -1; s <= 1; s += 2) {
        B.add(sideName("head", s, nm, sizeof nm), PartKind::HeadLamp, "cabin", Vec3(s * 1.00f, 0.94f, zF - 0.10f), Vec3(0.18f, 0.10f, 0.06f), 5.0f, PartMaterial::Plastic, s);
        B.hold(HoldKind::Bolted, 2500.0f);
        B.add(sideName("tail", s, nm, sizeof nm), PartKind::TailLamp, "cabin", Vec3(s * 1.14f, 1.25f, zR + 0.07f), Vec3(0.09f, 0.26f, 0.04f), 3.0f, PartMaterial::Plastic, s);
        B.hold(HoldKind::Bolted, 2500.0f);
        B.add(sideName("mirror", s, nm, sizeof nm), PartKind::Mirror, "cabin", Vec3(s * 1.44f, 2.20f, zF - 0.14f), Vec3(0.13f, 0.24f, 0.08f), 7.0f, PartMaterial::Plastic, s);
        B.hold(HoldKind::Bolted, 1800.0f);
        B.span(sideName("seats", s, nm, sizeof nm), PartKind::Seat, "cabin", s * 0.36f, s * 1.20f, 0.84f, 1.80f, -5.10f, s < 0 ? 2.70f : -1.55f, s < 0 ? 210.0f : 100.0f, PartMaterial::Steel, s);
        B.hold(HoldKind::Bolted, 25000.0f);
    }
    B.add("seat_l", PartKind::Seat, "cabin", Vec3(-0.75f, 1.22f, zF - 1.40f), Vec3(0.27f, 0.47f, 0.30f), 45.0f, PartMaterial::Steel, -1);
    B.hold(HoldKind::Bolted, 40000.0f);
    B.add("steer_wheel", PartKind::SteerWheel, "cabin", Vec3(-0.75f, 1.42f, zF - 0.86f), Vec3(0.24f, 0.09f, 0.24f), 6.0f, PartMaterial::Aluminium, -1);
    B.hold(HoldKind::Bolted, 9000.0f);
    B.balance({ "rails", "cabin", "engine" });
    return B.done();
}

// Where the trucks' weights come from: all of them - whole vehicles, axle
// loads, engines, axles, cabs, bodies - are from memory of what such vehicles
// weigh, not from a data sheet. tests/vehicle_def.cpp holds them to the ranges
// of their class, and those are from memory too.

// -------------------------------------------------------------- catalogue ---
namespace {
VehicleDef pickup() { return bodyOnFrame(true); }
VehicleDef suv() { return bodyOnFrame(false); }
struct Listed { const char* name; VehicleDef (*make)(); };
// The cars that have a skeleton of their own here. The rest of the fleet is
// bodies on a ChassisSpec so far.
constexpr int kCarDefs = (int)CarKind::EV + 1;
const Listed kLadder[] = { { "pickup", pickup }, { "suv", suv }, { "box_truck", boxTruck }, { "tipper", tipper },
                           { "tractor", tractor }, { "semi_trailer", semiTrailer }, { "bus", cityBus } };
} // namespace

std::vector<std::string> vehicleNames() {
    std::vector<std::string> n;
    for (int k = 0; k < kCarDefs; ++k) n.push_back(powertrainName((CarKind)k));
    for (const Listed& l : kLadder) n.push_back(l.name);
    return n;
}

VehicleDef vehicleDef(const std::string& name) {
    for (const Listed& l : kLadder) if (name == l.name) return l.make();
    for (int k = 0; k < kCarDefs; ++k)
        if (name == powertrainName((CarKind)k)) return vehicleDefOf((CarKind)k);
    VehicleDef none;
    none.name = name;
    return none;
}

} // namespace pm
