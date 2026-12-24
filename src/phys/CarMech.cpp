#include "CarMech.h"
#include <algorithm>
#include <cmath>

namespace pm {

namespace {

// ---- where each gives ------------------------------------------------------
// How much of its room a part may lose. A radiator stands in a third of its
// own depth of air, before the fan and behind the bumper beam, and a battery
// in its tray in about as much; past that the metal works on the part itself.
const float kRadiatorRoom = 0.35f, kBatteryRoom = 0.35f;
// An engine has less: a hand's breadth to the bulkhead, where the loom, the
// injection and the intake are. The pan hangs in the same bay.
const float kEngineRoom = 0.20f, kGearboxRoom = 0.30f;
// An electric car's pack fills its floor to the walls.
const float kPackRoom = 0.05f;
// What is left between the radiator and the block when the fan has been folded
// flat and the belt behind it is off.
const float kFanFlat = 0.03f;
// A half shaft: its inner joint plunges 25 mm either way and the cup is as deep
// again; it bends 26 degrees. A propshaft has a few hundredths of its length.
const float kPlunge = 0.05f, kJointBend = 26.0f * DEG2RAD;
const float kSlip = 0.04f, kSlipLeast = 0.06f;
// A tie rod that is this much too long or too short is off its ball or folded.
// (Less is a wheel knocked out of line, which the lattice says by itself.)
const float kRodReach = 0.10f;
// The slack in a brake hose, past what the steering and the springs take.
const float kHoseSlack = 0.12f;

// How far the bodywork's say reaches past the box it is asked about, m.
const float kReach = 0.25f;

float cube(const Vec3& a, const Vec3& b, const Vec3& c) { return dot(a, cross(b, c)); }

float angleBetween(const Vec3& a, const Vec3& b) {
    return std::acos(clampf(dot(a, b) / std::max(length(a) * length(b), 1.0e-6f), -1.0f, 1.0f));
}

// Not the bodywork: what opens, bolts on or rides on top moves by itself.
bool movesByItself(PartKind k) {
    switch (k) {
    case PartKind::Frame: case PartKind::FrontEnd: case PartKind::Cabin: case PartKind::RearEnd: case PartKind::Radiator:
        return false;
    default:
        return true;
    }
}

} // namespace

// ------------------------------------------------------- the room of a part --
void CarMech::aim(const CarHybrid& car, Spot& s, const std::vector<int>& nodes, const Vec3& at, const Vec3& half) {
    s = Spot();
    s.at = at;
    s.half = half;
    float sum = 0.0f;
    for (int i : nodes) {
        if (car.body.gone(i)) continue;
        const Vec3 d = car.factory()[(size_t)i] - at;
        const Vec3 out(std::max(std::fabs(d.x) - half.x, 0.0f), std::max(std::fabs(d.y) - half.y, 0.0f),
                       std::max(std::fabs(d.z) - half.z, 0.0f));
        const float w = std::exp(-lengthSq(out) / sq(kReach));
        if (w < 1.0e-3f) continue;
        s.node.push_back(i);
        s.w.push_back(w);
        s.mid += car.factory()[(size_t)i] * w;
        sum += w;
    }
    if (s.node.size() < 4) { s.node.clear(); return; }
    s.mid = s.mid * (1.0f / sum);
    s.now = s.mid;                        // until measured: nothing happened
    s.axis[0] = Vec3(1, 0, 0); s.axis[1] = Vec3(0, 1, 0); s.axis[2] = Vec3(0, 0, 1);
    // Nodes nearly in one plane say little about what is across it: there the
    // map is pulled towards "nothing happened".
    float a[3][3] = { { 0.002f, 0, 0 }, { 0, 0.002f, 0 }, { 0, 0, 0.002f } };
    for (size_t j = 0; j < s.node.size(); ++j) {
        s.w[j] /= sum;
        const Vec3 p = car.factory()[(size_t)s.node[j]] - s.mid;
        s.p.push_back(p);
        const float v[3] = { p.x, p.y, p.z };
        for (int r = 0; r < 3; ++r) for (int c = 0; c < 3; ++c) a[r][c] += s.w[j] * v[r] * v[c];
    }
    const Vec3 r0(a[0][0], a[0][1], a[0][2]), r1(a[1][0], a[1][1], a[1][2]), r2(a[2][0], a[2][1], a[2][2]);
    const float det = cube(r0, r1, r2);
    const Vec3 c0 = cross(r1, r2) * (1.0f / det), c1 = cross(r2, r0) * (1.0f / det), c2 = cross(r0, r1) * (1.0f / det);
    const Vec3 col[3] = { c0, c1, c2 };
    for (int c = 0; c < 3; ++c) { s.inv[0][c] = col[c].x; s.inv[1][c] = col[c].y; s.inv[2][c] = col[c].z; }
}

// Where the map stands now. False if a node it leans on has left the car.
bool CarMech::measure(const CarHybrid& car, Spot& s) const {
    if (s.node.empty()) return true;
    const Quat qi = conjugate(car.car.rotation());
    const Vec3 c = car.car.position() - car.body.origin;
    Vec3 mid;
    for (size_t j = 0; j < s.node.size(); ++j) {
        if (car.body.gone(s.node[j])) return false;
        mid += car.body.x[(size_t)s.node[j]] * s.w[j];
    }
    Vec3 b[3] = { Vec3(0.002f, 0, 0), Vec3(0, 0.002f, 0), Vec3(0, 0, 0.002f) };   // as aim()'s
    for (size_t j = 0; j < s.node.size(); ++j) {
        const Vec3 q = rotate(qi, car.body.x[(size_t)s.node[j]] - mid) * s.w[j];
        b[0] += q * s.p[j].x;
        b[1] += q * s.p[j].y;
        b[2] += q * s.p[j].z;
    }
    for (int k = 0; k < 3; ++k) s.axis[k] = b[0] * s.inv[0][k] + b[1] * s.inv[1][k] + b[2] * s.inv[2][k];
    s.now = rotate(qi, mid - c);
    return true;
}

float CarMech::Spot::lost() const {
    return node.empty() ? 0.0f : clampf(1.0f - std::fabs(cube(axis[0], axis[1], axis[2])), 0.0f, 1.0f);
}

void CarMech::Fluid::drain(float dt) {
    if (hole <= 0.0f || level <= 0.0f || litres <= 0.0f) return;
    level = std::max(level - hole * std::sqrt(level) * dt / litres, 0.0f);
    if (level < 0.002f) level = 0.0f;
}

// ------------------------------------------------------------- the factory --
void CarMech::attach(CarHybrid& car) {
    m_car = &car;
    const VehicleDef& d = car.def;
    const Vehicle& v = car.car;
    for (Part& p : m_part) p = Part();
    for (int l = 0; l < (int)MechLink::Count; ++l)
        for (int k = 0; k < kMaxWheels; ++k) { m_link[l][k] = false; m_strain[l][k] = m_pull[l][k] = 0.0f; }
    m_prop = m_hurt = m_told[0] = m_told[1] = false;
    m_propStrain = 0.0f;
    m_water = m_oil = m_fuel = Fluid();
    m_electric = v.powered() && v.pt().engine().spec().kind == EngineKind::Electric;

    // Who speaks for the bodywork.
    std::vector<uint8_t> out(car.lat.groups.size(), 0);
    for (int k = 0; k < car.lat.wheels; ++k)
        if (car.lat.wheelGroup[k] >= 0) out[(size_t)car.lat.wheelGroup[k]] = 1;
    for (int n : car.lat.engine) out[(size_t)car.body.ngroup[(size_t)n]] = 1;
    const std::vector<int>& groupOf = car.lat.groupOfPart;
    if (groupOf.size() == d.parts.size() && !groupOf.empty())
        for (size_t i = 1; i < d.parts.size(); ++i)
            if (groupOf[i] >= 0 && groupOf[i] != groupOf[0] && movesByItself(d.parts[i].kind)) out[(size_t)groupOf[i]] = 1;
    m_shell.clear();
    for (int i = 0; i < car.body.nodeCount(); ++i)
        if (!out[(size_t)car.body.ngroup[(size_t)i]]) m_shell.push_back(i);

    auto room = [&](MechPart p, PartKind kind) {
        Part& m = m_part[(int)p];
        m.def = d.firstOf(kind);
        m.there = m.def >= 0;
        if (m.there) aim(car, m.spot, m_shell, d.toBody(d.parts[(size_t)m.def].center), d.parts[(size_t)m.def].half);
    };
    room(MechPart::Radiator, PartKind::Radiator);
    room(MechPart::Engine, PartKind::Engine);
    room(MechPart::Gearbox, PartKind::Gearbox);
    room(MechPart::Battery, PartKind::Battery);
    room(MechPart::FuelTank, PartKind::FuelTank);
    const Part& engine = m_part[(int)MechPart::Engine];
    const Part& box = m_part[(int)MechPart::Gearbox];
    if (engine.there && !m_electric) {
        // The pan is the lowest quarter of it; the belt runs before it.
        Part& pan = m_part[(int)MechPart::Sump];
        pan.there = true;
        pan.def = engine.def;
        aim(car, pan.spot, m_shell, engine.spot.at - Vec3(0.0f, 0.75f * engine.spot.half.y, 0.0f),
            Vec3(engine.spot.half.x, 0.25f * engine.spot.half.y, engine.spot.half.z));
        Part& belt = m_part[(int)MechPart::Belt];
        belt.there = true;
        belt.def = engine.def;
    }

    const float kg = engine.there ? d.parts[(size_t)engine.def].mass : 180.0f;
    m_water.litres = 0.038f * kg;                       // 7 in a car, 40 in a tractor
    m_oil.litres = 0.025f * kg;                         // 4.5 and 25
    m_heatMass = 190.0f * kg;                           // two fifths of its iron, 480 J/(kg K)
    if (m_part[(int)MechPart::FuelTank].there) {
        const Vec3 h = m_part[(int)MechPart::FuelTank].spot.half;
        m_fuel.litres = 0.8f * 8.0e3f * h.x * h.y * h.z;
        m_fuel.level = 0.6f;                            // neither filled this morning nor on its last
    }
    const Part& battery = m_part[(int)MechPart::Battery];
    if (d.brakeDelay > 0.0f && battery.there) {
        // The def has no part for them. They hang on the frame behind the
        // batteries, all in a row.
        Part& t = m_part[(int)MechPart::AirTanks];
        t.there = true;
        aim(car, t.spot, m_shell, battery.spot.at - Vec3(0.0f, 0.0f, battery.spot.half.z + 0.35f), Vec3(0.15f, 0.15f, 0.30f));
    }

    // The block and what hangs on it moves as one lump, whatever is round it.
    const std::vector<int>& lump = car.lat.engine.empty() ? m_shell : car.lat.engine;
    const Vec3 heart = box.there ? box.spot.at : engine.spot.at;
    if (engine.there) aim(car, m_block, lump, (engine.spot.at + heart) * 0.5f, engine.spot.half);
    for (int k = 0; k < car.lat.wheels; ++k) {
        if (car.lat.hubIn[k] < 0) continue;
        const Vec3 h = car.factory()[(size_t)car.lat.hubIn[k]];
        aim(car, m_corner[k], m_shell, Vec3(0.55f * h.x, h.y + 0.10f, h.z), Vec3(0.12f, 0.12f, 0.12f));
    }
    for (int a = 0; a < v.axleCount(); ++a) {
        m_diff[a] = Spot();
        m_transaxle[a] = false;
        if (!v.axle(a).driven || car.lat.hubIn[2 * a] < 0) continue;
        const Vec3 h = car.factory()[(size_t)car.lat.hubIn[2 * a]];
        m_transaxle[a] = engine.there && std::min(std::fabs(heart.z - h.z), std::fabs(engine.spot.at.z - h.z)) < 0.70f;
        aim(car, m_diff[a], m_shell, Vec3(0.0f, h.y, h.z), Vec3(0.15f, 0.10f, 0.15f));
    }

    m_hasAir = d.brakeDelay > 0.0f;
    if (m_hasAir) m_air.init(v);
    car.car.setFaults(ChassisFaults());
    car.car.pt().engine().setCare(EngineCare());
}

void CarMech::detach(CarHybrid& car) {
    car.car.setFaults(ChassisFaults());
    car.car.pt().engine().setCare(EngineCare());
}

void CarMech::repair(CarHybrid& car) {
    attach(car);
    car.car.pt().engine().mend();
}

// ------------------------------------------------------- reading the lattice --
void CarMech::look(CarHybrid& car, float dt) {
    // Something it leaned on has come off: ask what is left.
    auto see = [&](Spot& s, const std::vector<int>& nodes) {
        if (measure(car, s)) return;
        aim(car, s, nodes, Vec3(s.at), Vec3(s.half));
        measure(car, s);
    };
    for (Part& p : m_part) if (p.there) see(p.spot, m_shell);
    see(m_block, car.lat.engine.empty() ? m_shell : car.lat.engine);
    for (int k = 0; k < car.lat.wheels; ++k) { see(m_corner[k], m_shell); if (!(k & 1)) see(m_diff[k / 2], m_shell); }

    const Part& radiator = m_part[(int)MechPart::Radiator];
    const Part& engine = m_part[(int)MechPart::Engine];
    const float bay = engine.there ? engine.spot.lost() : 0.0f;
    if (radiator.there) strainPart(car, MechPart::Radiator, radiator.spot.lost() / kRadiatorRoom);
    if (engine.there) strainPart(car, MechPart::Engine, bay / kEngineRoom);
    if (m_part[(int)MechPart::Sump].there) strainPart(car, MechPart::Sump, m_part[(int)MechPart::Sump].spot.lost() / kEngineRoom);
    if (m_part[(int)MechPart::Belt].there) {
        // It goes with the bay, or with the radiator arriving at the block.
        float shut = bay / kEngineRoom;
        if (radiator.there && !m_block.node.empty()) {
            const Vec3 back = radiator.spot.at - Vec3(0.0f, 0.0f, radiator.spot.half.z);
            const Vec3 nose(back.x, back.y, engine.spot.at.z + engine.spot.half.z);
            const float was = back.z - nose.z, is = radiator.spot.to(back).z - m_block.to(nose).z;
            if (was > kFanFlat) shut = std::max(shut, (was - is) / (was - kFanFlat));
        }
        strainPart(car, MechPart::Belt, shut);
    }
    if (m_part[(int)MechPart::Gearbox].there) strainPart(car, MechPart::Gearbox, m_part[(int)MechPart::Gearbox].spot.lost() / kGearboxRoom);
    if (m_part[(int)MechPart::Battery].there)
        strainPart(car, MechPart::Battery, m_part[(int)MechPart::Battery].spot.lost() / (m_electric ? kPackRoom : kBatteryRoom));
    if (m_part[(int)MechPart::AirTanks].there) strainPart(car, MechPart::AirTanks, m_part[(int)MechPart::AirTanks].spot.lost() / kBatteryRoom);
    // The air over the fuel gives half its room for one bar more, and the walls
    // a little; then a seam opens.
    if (m_part[(int)MechPart::FuelTank].there)
        strainPart(car, MechPart::FuelTank, m_part[(int)MechPart::FuelTank].spot.lost() / (0.05f + 0.5f * (1.0f - m_fuel.level)));

    const Quat qi = conjugate(car.car.rotation());
    const Vec3 c = car.car.position() - car.body.origin;
    // The lattice's arms are springs and swing a hub out six centimetres and
    // back; steel ones do not. What stays is what pulls on a link, as it is
    // what bends a wheel (CarHybrid::updateWheels).
    const float settle = std::min(1.0f, dt / 0.05f);
    for (int k = 0; k < car.lat.wheels; ++k) {
        const int hub = car.lat.hubIn[k];
        if (hub < 0) continue;
        const ChassisAxle& ax = car.car.axleOf(k);
        float s[(int)MechLink::Count] = {};
        if (car.wheel(k).lost || car.body.gone(hub)) {
            for (float& x : s) x = 99.0f;
        } else if (!m_corner[k].node.empty()) {
            const Vec3 h0 = car.factory()[(size_t)hub], h = rotate(qi, car.body.x[(size_t)hub] - c);
            const Spot& body = m_corner[k];
            const Vec3 clip(0.72f * h0.x, h0.y + 0.25f, h0.z);
            s[(int)MechLink::BrakeHose] = length((h - body.to(clip)) - (h0 - clip)) / kHoseSlack;
            const Vec3 rack(0.43f * h0.x, h0.y - 0.05f, h0.z - 0.16f), arm(0.0f, -0.05f, -0.16f);
            s[(int)MechLink::TieRod] = std::fabs(length(h + arm - body.to(rack)) - length(h0 + arm - rack)) / kRodReach;
            const Spot& inner = m_transaxle[k / 2] ? m_block : m_diff[k / 2];
            if (!inner.node.empty()) {
                const Vec3 cup(0.35f * h0.x, h0.y, h0.z);
                const Vec3 now = h - inner.to(cup), was = h0 - cup;
                s[(int)MechLink::HalfShaft] = std::max(std::fabs(length(now) - length(was)) / kPlunge, angleBetween(now, was) / kJointBend);
            }
        }
        const bool has[] = { ax.driven, ax.steer != 0.0f, true };
        for (int l = 0; l < (int)MechLink::Count; ++l) {
            if (!has[l]) continue;
            float& now = m_pull[l][k];
            now = s[l] > 50.0f ? s[l] : now + (s[l] - now) * settle;
            m_strain[l][k] = std::max(m_strain[l][k], now);
            if (now >= 1.0f && !m_link[l][k]) failLink(car, (MechLink)l, k);
        }
    }

    const Part& box = m_part[(int)MechPart::Gearbox];
    for (int a = 0; a < car.car.axleCount(); ++a) {
        if (m_transaxle[a] || m_diff[a].node.empty() || m_block.node.empty() || !box.there) continue;
        const Vec3 tail = box.spot.at - Vec3(0.0f, 0.0f, box.spot.half.z), pinion(0.0f, m_diff[a].at.y, m_diff[a].at.z);
        const float was = length(tail - pinion), is = length(m_block.to(tail) - m_diff[a].to(pinion));
        const float s = std::fabs(is - was) / std::max(kSlip * was, kSlipLeast);
        m_propStrain = std::max(m_propStrain, s);
        if (s >= 1.0f && !m_prop) failPropshaft(car);
    }
}

// ------------------------------------------------------------- what gives ----
void CarMech::strainPart(CarHybrid& car, MechPart p, float strain) {
    Part& m = m_part[(int)p];
    m.worst = std::max(m.worst, strain);
    if (strain >= 1.0f && !m.broken) fail(car, p);
    if (!m.broken || strain < 1.0f) return;
    // A hole grows with what goes on making it. Water leaves at the 1.1 bar of
    // a hot engine (9 m/s through a ragged hole), from a tube split open to the
    // whole core folded; oil and fuel by their own weight.
    const float more = saturate((strain - 1.0f) / 0.7f);
    if (p == MechPart::Radiator) m_water.hole = std::max(m_water.hole, 8.9e-3f * (20.0f + 580.0f * more));
    if (p == MechPart::Sump) m_oil.hole = std::max(m_oil.hole, 0.9e-3f * (60.0f + 300.0f * more));
    if (p == MechPart::FuelTank) m_fuel.hole = std::max(m_fuel.hole, 1.2e-3f * (40.0f + 260.0f * more));
}

float CarMech::leaking(MechPart p) const {
    const Fluid* f = p == MechPart::Radiator ? &m_water : p == MechPart::Sump ? &m_oil : p == MechPart::FuelTank ? &m_fuel : nullptr;
    return f && f->level > 0.0f ? f->hole * std::sqrt(f->level) : 0.0f;
}

Vec3 CarMech::place(const CarHybrid& car, MechPart p) const {
    // The belt has no room of its own: it runs on the nose of the engine.
    const Spot& e = m_part[(int)MechPart::Engine].spot;
    const bool lump = p == MechPart::Engine || p == MechPart::Belt || p == MechPart::Gearbox || p == MechPart::Sump;
    Vec3 at = p == MechPart::Belt ? e.at + Vec3(0.0f, 0.0f, e.half.z) : m_part[(int)p].spot.at;
    const Spot& by = lump ? m_block : m_part[(int)p].spot;
    if (!by.node.empty()) at = by.to(at);
    return car.car.position() + rotate(car.car.rotation(), at);
}

void CarMech::tell(CarHybrid& car, CrashEventType type, const Vec3& at, int index, float value, int part) {
    CrashEvent e;
    e.type = type;
    e.index = index;
    e.point = at;
    e.dir = Vec3(0.0f, -1.0f, 0.0f);
    e.value = value;
    e.part = part;
    car.events.push_back(e);
}

void CarMech::fail(CarHybrid& car, MechPart p) {
    Part& m = m_part[(int)p];
    m.broken = m_hurt = true;
    const Vec3 at = place(car, p);
    Engine& e = car.car.pt().engine();
    switch (p) {
    case MechPart::Radiator: tell(car, CrashEventType::RadiatorLeak, at, -1, 8.9e-3f * 20.0f, m.def); break;
    case MechPart::Belt:     tell(car, CrashEventType::BeltBroken, at, -1, 0.0f, m.def); break;
    case MechPart::Sump:     tell(car, CrashEventType::OilLeak, at, -1, 0.9e-3f * 60.0f, m.def); break;
    case MechPart::FuelTank: tell(car, CrashEventType::FuelLeak, at, -1, 1.2e-3f * 40.0f, m.def); break;
    case MechPart::Battery:  tell(car, CrashEventType::BatteryDead, at, -1, 0.0f, m.def); break;
    case MechPart::Gearbox:  tell(car, CrashEventType::DrivelineBroken, at, -1, 0.0f, m.def); break;
    case MechPart::AirTanks:
        for (int c = 0; c < AirBrakes::Circuits; ++c) m_air.holeTank((AirBrakes::Circuit)c, 150.0f);
        tell(car, CrashEventType::BrakeLeak, at, -1, 0.0f, m.def);
        break;
    case MechPart::Engine:   if (!m_electric) e.seize(); break;      // run() says so
    default: break;
    }
}

void CarMech::failLink(CarHybrid& car, MechLink l, int wheel) {
    m_link[(int)l][wheel] = m_hurt = true;
    const Vec3 at = car.car.wheel(wheel).pos;
    if (l == MechLink::BrakeHose && m_hasAir) m_air.tearHose(wheel);
    static const CrashEventType kSays[] = { CrashEventType::DrivelineBroken, CrashEventType::SteeringBroken, CrashEventType::BrakeLeak };
    tell(car, kSays[(int)l], at, wheel, 0.0f, -1);
}

void CarMech::failPropshaft(CarHybrid& car) {
    m_prop = m_hurt = true;
    tell(car, CrashEventType::DrivelineBroken, place(car, MechPart::Gearbox), -1, 0.0f, -1);
}

void CarMech::breakPart(CarHybrid& car, MechPart p) {
    if (m_part[(int)p].there && !m_part[(int)p].broken) strainPart(car, p, 1.0f);
}
void CarMech::breakLink(CarHybrid& car, MechLink l, int wheel) {
    const ChassisAxle& ax = car.car.axleOf(wheel);
    if (m_link[(int)l][wheel] || (l == MechLink::HalfShaft && !ax.driven) || (l == MechLink::TieRod && ax.steer == 0.0f)) return;
    failLink(car, l, wheel);
}
void CarMech::breakPropshaft(CarHybrid& car) {
    if (!m_prop) failPropshaft(car);
}

// ------------------------------------------------------------ what follows ----
// The wheel on the same half of the brakes: across the car where the front
// wheels pull (they do the stopping, and one of them has to be left), the
// other end of the axle where the rear ones do.
int CarMech::brakeMate(const CarHybrid& car, int wheel) const {
    const bool diagonal = car.lat.wheels == 4 && car.car.axle(0).driven;
    return diagonal ? 3 - wheel : wheel ^ 1;
}

void CarMech::run(CarHybrid& car, float dt) {
    m_water.drain(dt);
    m_oil.drain(dt);
    m_fuel.drain(dt);
    if (!car.car.powered()) return;
    const Engine& e = car.car.pt().engine();
    const Vec3 at = place(car, MechPart::Engine);
    const int part = m_part[(int)MechPart::Engine].def;
    const bool dead = e.seized() || (m_electric && (broken(MechPart::Engine) || broken(MechPart::Battery)));
    if (dead && !m_told[1]) tell(car, CrashEventType::EngineDead, at, -1, 0.0f, part);
    m_told[1] = dead;
    const bool still = !e.running() && car.input.ignition && !dead;
    if (still && !m_told[0]) tell(car, CrashEventType::EngineStalled, at, -1, 0.0f, part);
    m_told[0] = still;
}

void CarMech::apply(CarHybrid& car) {
    if (car.car.powered()) {
        // The pump sucks air before the last of it is gone. A stopped pump
        // leaves what rises by itself. The oil pump's foot is near the bottom.
        EngineCare care;
        care.cooling = saturate((m_water.level - 0.3f) / 0.4f) * (broken(MechPart::Belt) ? 0.15f : 1.0f);
        care.oil = saturate((m_oil.level - 0.1f) / 0.2f);
        care.starter = !broken(MechPart::Battery);
        // A battery alone runs a spark for longer than anybody drives; neither
        // that nor an alternator, and there is none.
        care.fed = (m_fuel.level > 0.0f || m_fuel.litres <= 0.0f) &&
                   !(broken(MechPart::Battery) && broken(MechPart::Belt)) &&
                   !(m_electric && (broken(MechPart::Battery) || broken(MechPart::Engine)));
        care.heatMass = m_heatMass;
        car.car.pt().engine().setCare(care);
    }
    ChassisFaults f;
    if (m_hasAir) m_air.apply(f);
    for (int k = 0; k < car.lat.wheels; ++k) {
        f.shaft[k] = broken(MechLink::HalfShaft, k) || broken(MechPart::Gearbox) || (m_prop && !m_transaxle[k / 2]);
        f.tieRod[k] = broken(MechLink::TieRod, k);
        if (!m_hasAir && broken(MechLink::BrakeHose, k)) f.brakeLine[k] = f.brakeLine[brakeMate(car, k)] = 0.0f;
    }
    car.car.setFaults(f);
}

void CarMech::beforeStep(CarHybrid& car, float dt) {
    if (m_hasAir) {
        const bool held = m_air.springs() > 0.5f;
        m_air.update(dt, car.car, car.input.brake);
        if (!held && m_air.springs() > 0.5f) tell(car, CrashEventType::AirLost, car.car.position(), -1, m_air.pressure(AirBrakes::Park), -1);
    }
    if (m_hurt || m_hasAir) apply(car);
}

void CarMech::afterStep(CarHybrid& car, float dt) {
    if (car.latticeAwake()) look(car, dt);
    run(car, dt);
}

// ---------------------------------------------------------------- the save ----
void CarMech::save(std::vector<float>& out) const {
    auto flag = [&](bool b) { out.push_back(b ? 1.0f : 0.0f); };
    out.push_back((float)MechPart::Count);
    for (const Part& p : m_part) { flag(p.broken); out.push_back(p.worst); }
    out.push_back((float)kMaxWheels);
    for (int l = 0; l < (int)MechLink::Count; ++l)
        for (int k = 0; k < kMaxWheels; ++k) { flag(m_link[l][k]); out.push_back(m_strain[l][k]); }
    flag(m_prop);
    out.push_back(m_propStrain);
    for (const Fluid* f : { &m_water, &m_oil, &m_fuel }) { out.push_back(f->level); out.push_back(f->hole); }
    flag(m_told[0]);
    flag(m_told[1]);
    const Engine& e = m_car->car.pt().engine();
    out.push_back(e.coolantC());
    out.push_back(e.bearingC());
    flag(e.seized());
    flag(e.running());
    flag(m_hasAir);
    if (m_hasAir) m_air.save(out);
}

bool CarMech::load(CarHybrid& car, const float* in, int count) {
    const float* end = in + count;
    bool ok = true;
    auto num = [&]() { if (in >= end) { ok = false; return 0.0f; } return *in++; };
    if (num() != (float)MechPart::Count) return false;
    for (Part& p : m_part) { p.broken = num() != 0.0f; p.worst = num(); m_hurt |= p.broken; }
    if (num() != (float)kMaxWheels) return false;
    for (int l = 0; l < (int)MechLink::Count; ++l)
        for (int k = 0; k < kMaxWheels; ++k) { m_link[l][k] = num() != 0.0f; m_strain[l][k] = num(); m_hurt |= m_link[l][k]; }
    m_prop = num() != 0.0f;
    m_propStrain = num();
    m_hurt |= m_prop;
    for (Fluid* f : { &m_water, &m_oil, &m_fuel }) { f->level = num(); f->hole = num(); }
    m_told[0] = num() != 0.0f;
    m_told[1] = num() != 0.0f;
    const float water = num(), shells = num();
    const bool seized = num() != 0.0f, running = num() != 0.0f;
    if (!ok || (num() != 0.0f) != m_hasAir) return false;
    if (m_hasAir && !m_air.load(in, end)) return false;
    if (in != end) return false;
    if (car.car.powered()) car.car.pt().engine().putHeat(water, shells, seized, running);
    if (m_hurt || m_hasAir) apply(car);
    return true;
}

} // namespace pm
