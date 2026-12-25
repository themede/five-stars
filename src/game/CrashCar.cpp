// =============================================================================
//  CrashCar.cpp - see CrashCar.h.
// =============================================================================
#include "CrashCar.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include "../world/Ground.h"
#include "../vehicle/VehicleFile.h"

namespace pm {

namespace {
constexpr int   kMostSteps = 8;           // a frame
constexpr float kStep = 1.0f / 240.0f;

bool there(const SolidBox& b) { return b.center.y > -500.0f && b.half.x > 0.0f && b.half.y > 0.0f && b.half.z > 0.0f; }
bool same(const SolidBox& a, const SolidBox& b) {
    return a.center.x == b.center.x && a.center.y == b.center.y && a.center.z == b.center.z &&
           a.half.x == b.half.x && a.half.y == b.half.y && a.half.z == b.half.z;
}
// Lamp posts, signs and bollards are boxes to the game.
bool post(const SolidBox& b) {
    const float wide = std::max(b.half.x, b.half.z), thin = std::min(b.half.x, b.half.z);
    return wide <= 0.25f && thin > 0.6f * wide && b.half.y > 3.0f * wide;
}
float ms(std::chrono::high_resolution_clock::time_point from) {
    return std::chrono::duration<float, std::milli>(std::chrono::high_resolution_clock::now() - from).count();
}
} // namespace

bool CrashCar::make(Renderer* gfx, const std::string& name, CarKind kind, std::string& err, const Vec3& rgb, const std::string& assets, const Vec3& ground, float yaw) {
    const VehicleDef def = vehicleNamed(name.empty() ? vehicleDefOf(kind).name : name, err, assets + "/vehicles");
    if (def.axles.empty()) return false;
    if (def.firstOf(PartKind::SteerWheel) < 0) { err = "\"" + def.name + "\" has no steering wheel, so nobody can drive it"; return false; }
    if (!m_up) {
        syncBlocks();
        m_static.build();
        m_world.init(&m_static, 0);
        m_world.maxStepsPerFrame = kMostSteps;
        m_hybrid.addSystem(&m_parts);
        m_up = true;
    }
    if (!m_hybrid.init(def, m_world)) { err = "no lattice can be made of \"" + def.name + "\""; return false; }
    m_hybrid.place(ground, yaw);
    m_skins.release();
    m_skins.load(def, assets + "/vehicles");
    if (gfx) m_skins.upload(*gfx);
    m_struck = false;
    m_severity = 0.0f;
    m_impacts.clear();
    paint(gfx, rgb);
    return true;
}

void CrashCar::paint(Renderer* gfx, const Vec3& rgb) {
    m_view.build(m_hybrid, m_parts, rgb);
    m_view.shell.clearGlass = true;
    m_skins.dress(m_view.shell);
    m_view.follow(0.0f);
    if (gfx) m_view.upload(*gfx);
}

void CrashCar::repair() {
    m_struck = false;
    m_hybrid.repair();
    m_view.restored();
    m_severity = 0.0f;
    m_impacts.clear();
}

void CrashCar::release() {
    m_hybrid.shutdown();
    m_view.release();
    m_skins.release();
}

void CrashCar::setGround(const Ground* g) {
    if (g) m_static.setGroundFn(&Ground::heightCb, const_cast<Ground*>(g));
    else   m_static.setGround(0.0f);
}

// The game's list, as it is now. Most frames nothing in it has changed.
void CrashCar::syncBlocks() {
    if (!m_blocks) return;
    bool changed = false;
    for (size_t i = 0; i < m_blocks->size(); ++i) {
        const SolidBox& b = (*m_blocks)[i];
        if (i == m_seen.size()) {
            m_seen.push_back(b);
            // Not there yet (wreckage has its places kept): a box to be moved.
            const bool in = there(b);
            m_shape.push_back(in && post(b)
                ? m_static.addCapsule(b.center - Vec3(0, b.half.y, 0), b.center + Vec3(0, b.half.y, 0), std::max(b.half.x, b.half.z), 0, (int)i)
                : m_static.addBox(b.center, in ? b.half : Vec3(0.01f), 0, (int)i));
            if (!in) m_static.disable(m_shape.back());
            changed = true;
            continue;
        }
        if (same(b, m_seen[i])) continue;
        m_seen[i] = b;
        changed = true;
        const int s = m_shape[i];
        if (!there(b)) { m_static.disable(s); continue; }
        if (m_static.shape(s).kind == StaticKind::Box) m_static.moveBox(s, b.center, b.half);
        m_static.enable(s);
    }
    if (changed) m_static.build();
}

void CrashCar::setMovers(const MovingHull* hulls, int count) {
    RigidSet& R = m_world.rigids();
    while ((int)m_movers.size() < count) {
        RigidBody b;
        b.shape = RigidShapeKind::Box;
        b.kinematic = true;
        b.half = Vec3(0.9f, 0.7f, 2.1f);
        b.x = Vec3(0.0f, -1000.0f, 0.0f);
        m_movers.push_back(R.addBody(b));
    }
    const Vec3 me = car().position();
    for (int i = 0; i < (int)m_movers.size(); ++i) {
        RigidBody& b = R.body(m_movers[(size_t)i]);
        const bool close = i < count && lengthSq(hulls[i].center - me) < 30.0f * 30.0f;
        if (!close) {
            if (b.x.y > -900.0f) { b.x = b.xp = Vec3(0.0f, -1000.0f, 0.0f); b.v = b.w = Vec3(); }
            continue;
        }
        b.half = hulls[i].half;
        b.x = hulls[i].center;
        b.q = hulls[i].rot;
        b.v = hulls[i].vel;
        b.w = hulls[i].angVel;
    }
}

// The old chassis asked of every box it touched whether it gives way, before
// it bounced off it. The lattice cannot ask, so what the car will be in by the
// end of the frame is asked now, and is out of its way when it gets there.
void CrashCar::askBarriers(float dt) {
    if (!m_barriers || !m_blocks) return;
    const Vehicle& c = car();
    if (length(c.velocity()) < 0.05f && length(c.angularVel()) < 0.05f) return;
    const ChassisSpec& s = c.spec;
    const Vec3 at = c.position() + c.velocity() * dt;
    const Vec3 fwd = normalizeSafe(Vec3(c.forward().x, 0, c.forward().z), Vec3(0, 0, 1));
    const Vec3 side = normalizeSafe(Vec3(c.right().x, 0, c.right().z), Vec3(1, 0, 0));
    const float hx = 0.5f * s.bodyWidth + 0.03f, hz = 0.5f * s.bodyLength + 0.03f;
    const float reach = std::sqrt(hx * hx + hz * hz);
    const float lo = at.y - s.cgHeight + s.groundClearance, hi = at.y - s.cgHeight + s.bodyHeight;
    m_near.clear();
    m_static.query(Vec3(at.x - reach, lo, at.z - reach), Vec3(at.x + reach, hi, at.z + reach), m_near);
    for (int shape : m_near) {
        const int block = m_static.shape(shape).user;
        if (block < 0 || block >= (int)m_blocks->size()) continue;
        const SolidBox b = (*m_blocks)[(size_t)block];
        if (!there(b) || b.center.y + b.half.y <= lo + 0.02f || b.center.y - b.half.y >= hi) continue;
        const Vec3 d(b.center.x - at.x, 0.0f, b.center.z - at.z);
        const Vec3 axes[4] = { side, fwd, Vec3(1, 0, 0), Vec3(0, 0, 1) };
        float least = 1.0e9f;
        Vec3 n;
        bool hit = true;
        for (int a = 0; a < 4 && hit; ++a) {
            const float over = hx * std::fabs(dot(side, axes[a])) + hz * std::fabs(dot(fwd, axes[a])) +
                               b.half.x * std::fabs(axes[a].x) + b.half.z * std::fabs(axes[a].z) - std::fabs(dot(d, axes[a]));
            hit = over > 0.0f;
            if (over < least) { least = over; n = axes[a] * (dot(d, axes[a]) > 0.0f ? -1.0f : 1.0f); }
        }
        if (!hit) continue;
        const Vec3 p = c.position() + side * clampf(dot(d, side), -hx, hx) + fwd * clampf(dot(d, fwd), -hz, hz) +
                       Vec3(0.0f, clampf(b.center.y, lo, hi) - at.y, 0.0f);
        const Vec3 v = c.velocity() + cross(c.angularVel(), p - c.position());
        const float vn = dot(v, n);
        if (vn >= 0.0f) continue;
        const Vec3 rn = rotate(conjugate(c.rotation()), cross(p - c.position(), n));
        const Vec3 I = c.inertia();
        const float m = 1.0f / (1.0f / s.mass + sq(rn.x) / I.x + sq(rn.y) / I.y + sq(rn.z) / I.z);
        const float energy = 0.5f * m * vn * vn;
        if (energy <= 4.0f) continue;
        const float eaten = m_barriers->barrierHit(block, p, n, normalizeSafe(v, n * -1.0f), energy, m);
        if (eaten < 0.0f) continue;
        const float after = -std::sqrt(std::max(vn * vn - 2.0f * eaten / m, 0.0f));
        // Splintering a fence marks the car; brushing a crate aside does not.
        push(n * (m * (after - vn)), p, eaten > 1500.0f ? 0.45f : 0.0f);
        BodyImpact im;
        im.point = p; im.normal = n; im.dir = n * -1.0f; im.energy = eaten; im.speed = -vn; im.block = block;
        if (eaten > 120.0f) m_impacts.push_back(im);
    }
}

void CrashCar::push(const Vec3& j, const Vec3& at, float radius) {
    Vehicle& c = m_hybrid.car;
    const float J = length(j);
    if (J <= 0.0f) return;
    SoftBody& b = m_hybrid.body;
    if (radius <= 0.0f && !m_hybrid.latticeAwake() && !m_struck) {
        c.addImpulse(j, at);
        b.placeRigid(c.rotation(), c.position(), m_hybrid.rest(), c.velocity(), c.angularVel());
        if (m_hybrid.propped()) m_hybrid.wakeNow();
        return;
    }
    const Vec3 way = j / J, o = b.origin;
    Vec3 rest = j;
    if (radius > 0.0f) {
        float m = 0.0f;
        for (int i = 0; i < b.nodeCount(); ++i)
            if (!b.gone(i) && length(o + b.x[(size_t)i] - at) < radius) m += b.nmass[(size_t)i];
        if (m > 0.0f) {
            const float dv = std::min(J / m, 9.0f);       // more, and it would be torn out, not pushed in
            for (int i = 0; i < b.nodeCount(); ++i)
                if (!b.gone(i) && length(o + b.x[(size_t)i] - at) < radius) b.v[(size_t)i] += way * dv;
            rest = way * (J - m * dv);
        }
    }
    const Vec3 I = c.inertia();
    const Vec3 t = rotate(conjugate(c.rotation()), cross(at - c.position(), rest));
    const Vec3 dw = rotate(c.rotation(), Vec3(t.x / I.x, t.y / I.y, t.z / I.z)), dv = rest / std::max(c.spec.mass, 1.0f);
    for (int i = 0; i < b.nodeCount(); ++i)
        if (!b.gone(i)) b.v[(size_t)i] += dv + cross(dw, o + b.x[(size_t)i] - c.position());
    m_hybrid.wakeNow();
    m_struck = true;
}

// ------------------------------------------------------------------ frame --
void CrashCar::update(float dt, const CarInput& in) {
    const auto t0 = std::chrono::high_resolution_clock::now();
    m_impacts.clear();
    syncBlocks();
    dt = clampf(dt, 1.0e-4f, (float)kMostSteps * kStep);
    askBarriers(dt);
    syncBlocks();                         // what gave way is gone

    // Whole steps that end with the frame, the way the chassis alone chops it:
    // left over parts of a step would be seen as a car that shudders.
    const int steps = std::min(std::max((int)std::ceil(dt / kStep - 0.001f), 1), kMostSteps);
    m_world.stepDt = dt / (float)steps;
    CarInput& to = m_hybrid.input;
    const bool up = to.shiftUp || in.shiftUp, down = to.shiftDown || in.shiftDown;
    to = in;
    to.shiftUp = up;
    to.shiftDown = down;
    Vehicle& c = m_hybrid.car;
    float energy = 0.0f, worst = 0.0f;
    Vec3 blow;
    for (int i = 0; i < steps; ++i) {
        const Vec3 was = c.velocity();
        m_world.stepOnce();
        m_struck = false;
        if (!m_hybrid.latticeAwake() || !(m_hybrid.body.contactCount() > 0 || m_hybrid.body.touching() > 0)) continue;
        const Vec3 d = c.velocity() - was;
        const float a = length(d) / m_world.stepDt;
        if (a < 25.0f) continue;          // tyres and gravity do that much
        energy += 0.5f * c.spec.mass * std::fabs(lengthSq(was) - lengthSq(c.velocity()));
        worst = std::max(worst, length(d));
        blow += d;
    }
    if (energy > 120.0f && length(blow) > 1.0e-3f) {
        // Where on the car: the side the blow came from.
        const Vec3 n = normalize(blow), l = rotate(conjugate(c.rotation()), n * -1.0f);
        const Vec3 half(0.5f * c.spec.bodyWidth, 0.4f * c.spec.bodyHeight, 0.5f * c.spec.bodyLength);
        const float out = std::min(half.x / std::max(std::fabs(l.x), 1e-3f), std::min(half.y / std::max(std::fabs(l.y), 1e-3f), half.z / std::max(std::fabs(l.z), 1e-3f)));
        BodyImpact im;
        im.point = c.position() + n * -out;
        im.normal = n;
        im.dir = n * -1.0f;
        im.energy = energy;
        im.speed = worst;
        m_impacts.push_back(im);
    }
    m_physMs = ms(t0);

    const auto t1 = std::chrono::high_resolution_clock::now();
    m_view.follow(dt);
    m_hybrid.events.clear();              // the shell has read them
    if (m_hybrid.latticeAwake()) judge();
    m_shellMs = ms(t1);
}

// How bad it is, for the HUD and the garage.
void CrashCar::judge() {
    const std::vector<PartDef>& p = m_hybrid.def.parts;
    float s = 0.0f;
    for (int i = 0; i < (int)p.size(); ++i) {
        const PartState st = m_parts.state(i);
        if (p[(size_t)i].kind >= PartKind::Hood && p[(size_t)i].kind <= PartKind::UnderrunBar)
            s += st == PartState::Off ? 0.06f : st == PartState::Loose ? 0.03f : 0.0f;
        if (m_parts.glass(i) != GlassState::Whole) s += 0.03f;
        if (m_parts.lampBroken(i)) s += 0.02f;
    }
    for (int k = 0; k < m_hybrid.lat.wheels; ++k) if (m_hybrid.wheel(k).lost) s += 0.15f;
    // How far its metal has moved, on the whole.
    const std::vector<Vec3>& was = m_hybrid.factory();
    const SoftBody& b = m_hybrid.body;
    const Quat back = conjugate(car().rotation());
    const Vec3 at = car().position() - b.origin;
    float moved = 0.0f;
    int n = 0;
    for (int i = 0; i < b.nodeCount(); ++i) {
        if (b.gone(i)) continue;
        moved += std::min(length(rotate(back, b.x[(size_t)i] - at) - was[(size_t)i]), 0.6f);
        ++n;
    }
    if (n) s += std::max(moved / (float)n - 0.01f, 0.0f) * 4.0f;
    m_severity = saturate(std::max(s, m_severity));
}

// ------------------------------------------------------------ what is shot --
namespace {
// Where a ray enters a box turned by q, in units of its direction; -1: never.
float rayBox(const Vec3& from, const Vec3& dir, const Vec3& c, const Vec3& h, const Quat& q) {
    const Vec3 o = rotate(conjugate(q), from - c), d = rotate(conjugate(q), dir);
    const float O[3] = { o.x, o.y, o.z }, D[3] = { d.x, d.y, d.z }, H[3] = { h.x, h.y, h.z };
    float in = 0.0f, out = 1.0e9f;
    for (int a = 0; a < 3; ++a) {
        if (std::fabs(D[a]) < 1.0e-6f) { if (std::fabs(O[a]) > H[a]) return -1.0f; continue; }
        const float t0 = (-H[a] - O[a]) / D[a], t1 = (H[a] - O[a]) / D[a];
        in = std::max(in, std::min(t0, t1));
        out = std::min(out, std::max(t0, t1));
    }
    return in <= out ? in : -1.0f;
}
}

// The game's trace has the car as one upright box, so the round is somewhere
// near its skin: what it meets from there on is looked for among the parts.
void CrashCar::bullet(const Vec3& at, const Vec3& dir, float energy) {
    const Vehicle& c = car();
    const Quat back = conjugate(c.rotation());
    const Vec3 d = normalizeSafe(rotate(back, dir), Vec3(0, 0, 1));
    const Vec3 from = rotate(back, at - c.position()) - d * 0.25f;
    constexpr float kFar = 1.6f;
    float first = kFar;
    int part = -1, wheel = -1;
    const std::vector<PartDef>& parts = m_hybrid.def.parts;
    for (int i = (int)parts.size() - 1; i >= 0; --i) {     // what is carried before what carries it
        const PartKind k = parts[(size_t)i].kind;
        if (m_parts.state(i) == PartState::Off || m_parts.glass(i) == GlassState::Burst) continue;
        if (k < PartKind::Hood || k > PartKind::Indicator) continue;
        const bool small = k >= PartKind::Windscreen;     // a pane or a lens is thinner than its frame
        const float t = rayBox(from, d, m_hybrid.def.toBody(parts[(size_t)i].center), parts[(size_t)i].half + Vec3(small ? 0.03f : 0.0f), parts[(size_t)i].rot);
        // ... and is met before the door whose box it sits in.
        if (t >= 0.0f && t - (small ? 0.15f : 0.0f) < first) { first = t; part = i; }
    }
    for (int k = 0; k < m_hybrid.lat.wheels; ++k) {
        if (m_hybrid.wheel(k).lost) continue;
        const TyreSpec& ty = c.axleOf(k).tyre;
        const float t = rayBox(from, d, rotate(back, c.wheel(k).pos - c.position()), Vec3(0.5f * ty.width + 0.02f, 0.85f * ty.radius, 0.85f * ty.radius), Quat::identity());
        if (t >= 0.0f && t < first + 0.05f) { first = t; wheel = k; part = -1; }
    }
    const Vec3 hit = c.position() + rotate(c.rotation(), from + d * first);
    if (wheel >= 0) {
        if (energy > 150.0f) m_hybrid.car.setTyreInflation(wheel, 0.0f);
    } else if (part >= 0) {
        const PartKind k = parts[(size_t)part].kind;
        if (k >= PartKind::Windscreen && k <= PartKind::SideWindow) m_parts.breakGlass(part, &hit);
        else if (k >= PartKind::HeadLamp && k <= PartKind::Indicator) m_parts.tearOff(part);
    }
    // A hole the size of a coin: bare metal round it.
    if (wheel < 0) {
        const Vec3 across = normalizeSafe(cross(d, Vec3(0.3f, 1.0f, 0.2f)), Vec3(1, 0, 0));
        m_view.shell.scratch(from + d * first, across * 0.035f, 0.035f, 1.0f);
    }
    push(normalizeSafe(dir, Vec3(0, 0, 1)) * std::min(energy * 0.004f, 40.0f), hit);
}

// `energy` J let go at `centre`, felt to `radius`. Half of it goes into the
// metal that faces it, the nearer the more; the lattice makes dents and a
// shove of that. Glass goes further out than metal bends.
void CrashCar::blast(const Vec3& centre, float energy, float radius) {
    if (radius <= 0.0f || energy < 300.0f) return;
    SoftBody& b = m_hybrid.body;
    const Vec3 at = centre - b.origin;
    std::vector<float> share((size_t)b.nodeCount(), 0.0f);
    float sum = 0.0f;
    for (int i = 0; i < b.nodeCount(); ++i) {
        if (b.gone(i)) continue;
        const float f = 1.0f - length(b.x[(size_t)i] - at) / radius;
        if (f <= 0.0f) continue;
        share[(size_t)i] = f;
        sum += 0.5f * b.nmass[(size_t)i] * sq(f);
    }
    if (sum <= 0.0f) return;
    const float v = std::min(std::sqrt(0.5f * energy / sum), 30.0f);
    const Vec3 mid = car().position() - b.origin;
    for (int i = 0; i < b.nodeCount(); ++i) {
        if (share[(size_t)i] <= 0.0f) continue;
        // Away from it; from a point on the skin that is into the car.
        const Vec3 out = normalizeSafe(b.x[(size_t)i] - at + normalizeSafe(mid - at, Vec3(0, 1, 0)) * 0.3f, Vec3(0, 1, 0));
        b.v[(size_t)i] += out * (v * share[(size_t)i]);
    }
    m_hybrid.wakeNow();
    m_struck = true;
    if (energy < 4000.0f) return;
    const std::vector<PartDef>& parts = m_hybrid.def.parts;
    for (int i = 0; i < (int)parts.size(); ++i) {
        const PartKind k = parts[(size_t)i].kind;
        if (k < PartKind::Windscreen || k > PartKind::Indicator) continue;
        const float r = length(car().position() + rotate(car().rotation(), m_hybrid.def.toBody(parts[(size_t)i].center)) - centre);
        if (k <= PartKind::SideWindow) { if (r < 0.6f * radius) m_parts.breakGlass(i); }
        else if (r < 0.4f * radius) m_parts.tearOff(i);
    }
}

// ----------------------------------------------------------- lamps, doors --
bool CrashCar::lamp(bool head, bool left, Vec3& at, Vec3& dir) const {
    const int p = m_hybrid.def.firstOf(head ? PartKind::HeadLamp : PartKind::TailLamp, left ? -1 : 1);
    if (p < 0 || m_parts.lampBroken(p) || m_parts.state(p) == PartState::Off) return false;
    // With the metal it sits in: as far as the nearest node has gone.
    const Vec3 built = m_hybrid.def.toBody(m_hybrid.def.parts[(size_t)p].center);
    const std::vector<Vec3>& was = m_hybrid.factory();
    int nearest = -1;
    float least = 1.0e9f;
    for (int i = 0; i < (int)was.size(); ++i) {
        const float d = lengthSq(was[(size_t)i] - built);
        if (d < least && !m_hybrid.body.gone(i)) { least = d; nearest = i; }
    }
    const Quat q = car().rotation();
    at = nearest < 0 ? car().position() + rotate(q, built) : m_parts.nodePos(nearest) + rotate(q, built - was[(size_t)nearest]);
    dir = rotate(q, normalize(Vec3(0.0f, head ? -0.06f : 0.0f, head ? 1.0f : -1.0f)));
    return true;
}

void CrashCar::door(bool left, float angle) {
    const int p = m_hybrid.def.firstOf(PartKind::Door, left ? -1 : 1);
    if (p < 0) return;
    if (m_parts.state(p) != PartState::On) angle = 0.0f;      // it swings by itself
    const PartJoint& j = m_hybrid.def.parts[(size_t)p].joint;
    Vec3 pin = j.at.empty() ? m_hybrid.def.parts[(size_t)p].center : Vec3();
    for (const Vec3& a : j.at) pin += a / (float)j.at.size();
    const Vec3 arm = m_hybrid.def.toBody(pin) - m_hybrid.def.toBody(m_view.shell.slots()[(size_t)p].origin);
    const Quat q = Quat::axisAngle(normalizeSafe(j.axis, Vec3(0, 1, 0)), std::min(angle, std::fabs(j.open)));
    m_view.shell.hold(p, q, arm - rotate(q, arm));
}

bool CrashCar::doorway(bool left, CarBody::CityDoor& out, Vec3& hinge, Vec3& axis, float& open) const {
    const VehicleDef& def = m_hybrid.def;
    const int p = def.firstOf(PartKind::Door, left ? -1 : 1);
    if (p < 0) return false;
    const PartDef& door = def.parts[(size_t)p];
    if (door.joint.at.empty() || std::fabs(door.joint.axis.y) < 0.5f) return false;
    hinge = Vec3();
    for (const Vec3& a : door.joint.at) hinge += a / (float)door.joint.at.size();
    hinge = def.toBody(hinge);
    axis = door.joint.axis;
    open = std::fabs(door.joint.open);
    const float side = left ? -1.0f : 1.0f;
    const Vec3 c = def.toBody(door.center), h = door.half;
    out = CarBody::CityDoor();
    out.hingeZ = hinge.z;
    out.rearZ = c.z - h.z;
    out.grip = Vec3(c.x + side * (h.x + 0.02f), c.y + 0.55f * h.y, out.rearZ + 0.16f);
    out.pull = Vec3(c.x - side * (h.x + 0.03f), c.y + 0.30f * h.y, c.z - 0.10f);
    out.sill = Vec3(c.x, c.y - h.y, c.z);
    const int seat = def.firstOf(PartKind::Seat, left ? -1 : 1), cell = def.firstOf(PartKind::Cabin);
    out.floorY = seat < 0 ? out.sill.y - 0.03f : def.toBody(def.parts[(size_t)seat].center).y - def.parts[(size_t)seat].half.y;
    const Vec3 cab = cell < 0 ? Vec3() : def.toBody(def.parts[(size_t)cell].center), half = cell < 0 ? Vec3() : def.parts[(size_t)cell].half;
    out.roofY = cell < 0 ? roof() : cab.y + half.y - 0.06f;
    out.roofX = std::max(half.x, std::fabs(c.x)) - 0.17f;
    return true;
}

void CrashCar::rim(const Quat& q) {
    const int p = m_hybrid.def.firstOf(PartKind::SteerWheel);
    if (p >= 0) m_view.shell.hold(p, q, Vec3());
}

Vec3 CrashCar::rimAt() const {
    const int p = m_hybrid.def.firstOf(PartKind::SteerWheel);
    return p < 0 ? Vec3() : m_hybrid.def.toBody(m_hybrid.def.parts[(size_t)p].center);
}

float CrashCar::rimRadius() const {
    const int p = m_hybrid.def.firstOf(PartKind::SteerWheel);
    return p < 0 ? 0.18f : m_hybrid.def.parts[(size_t)p].half.x;
}

bool CrashCar::doorOff(bool left) const {
    const int p = m_hybrid.def.firstOf(PartKind::Door, left ? -1 : 1);
    return p >= 0 && m_parts.state(p) == PartState::Off;
}

} // namespace pm
