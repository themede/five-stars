#include "StreetHit.h"
#include <algorithm>
#include <chrono>

namespace pm {
namespace {
float headingOf(const Quat& q) { const Vec3 f = rotate(q, Vec3(0, 0, 1)); return std::atan2(f.x, f.z); }
float turn(float a) { while (a > PI) a -= TWO_PI; while (a < -PI) a += TWO_PI; return a; }
} // namespace

void StreetHit::init(std::vector<StreetThing> things, StaticWorld::HeightFn ground, void* user) {
    shutdown();
    m_things = std::move(things);
    m_state.assign(m_things.size(), State());
    for (int i = 0; i < (int)m_things.size(); ++i) m_cells[cell(m_things[(size_t)i].foot.x, m_things[(size_t)i].foot.z)].push_back(i);
    m_static.setGroundFn(ground, user);
    m_static.setGroundMaterial((uint8_t)PhysMat::Asphalt);
    for (int i = 0; i < kWalls; ++i) {
        m_walls.push_back(m_static.addBox(Vec3(0, -1000, 0), Vec3(0.01f)));
        m_static.scenery(m_walls.back());
        m_static.disable(m_walls.back());
    }
    m_static.build();
    m_world.init(&m_static, 0);
    m_world.maxStepsPerFrame = 24;                  // ten frames a second, whole
    m_break.init(m_world, m_static);
    m_break.farAway = homeAfter * 1.5f;             // we decide when it goes
    m_world.addHook(this);
    m_ready = true;
}

void StreetHit::shutdown() {
    if (m_ready) { m_world.removeHook(this); m_break.shutdown(); m_world.shutdown(); m_static.clear(); }
    m_things.clear(); m_state.clear(); m_cells.clear(); m_planted.clear(); m_down.clear(); m_pieces.clear(); m_walls.clear();
    m_body = -1;
    m_ready = false;
}

int StreetHit::find(const Vec3& foot) const {
    for (int dx = -1; dx <= 1; ++dx) for (int dz = -1; dz <= 1; ++dz) {
        if ((dx || dz) && cell(foot.x + 0.05f * (float)dx, foot.z + 0.05f * (float)dz) == cell(foot.x, foot.z)) continue;
        const auto c = m_cells.find(cell(foot.x + 0.05f * (float)dx, foot.z + 0.05f * (float)dz));
        if (c == m_cells.end()) continue;
        for (int i : c->second) if (sameFoot(m_things[(size_t)i].foot, foot)) return i;
    }
    return -1;
}

void StreetHit::setWalls(const std::vector<Wall>& w) {
    if (!m_ready) return;
    for (size_t i = 0; i < m_walls.size(); ++i) {
        if (i >= w.size()) { m_static.disable(m_walls[i]); continue; }
        const StaticShape& s = m_static.shape(m_walls[i]);
        if (s.c.x != w[i].center.x || s.c.y != w[i].center.y || s.c.z != w[i].center.z || s.h.x != w[i].half.x || s.h.y != w[i].half.y || s.h.z != w[i].half.z)
            m_static.moveBox(m_walls[i], w[i].center, w[i].half);
        m_static.enable(m_walls[i]);
    }
    m_static.build();
}

bool StreetHit::under(const StreetCar& car, const Vec3& p) const {
    const Vec3 in = rotate(conjugate(car.rot), p - car.center);
    return std::fabs(in.x) < car.half.x + 0.25f && std::fabs(in.z) < car.half.z + 0.25f && std::fabs(p.y - car.center.y) < 12.0f;
}

// The car was put somewhere, not driven there: what it was put on makes way.
void StreetHit::makeWay(const StreetCar& car) {
    for (size_t k = m_planted.size(); k-- > 0;) {
        const int i = m_planted[k];
        if (!under(car, m_things[(size_t)i].foot)) continue;
        m_break.remove(m_state[(size_t)i].id);
        m_state[(size_t)i].id = 0;
        m_planted.erase(m_planted.begin() + (std::ptrdiff_t)k);
    }
    std::vector<int> lies;
    for (const StreetPiece& p : m_pieces) if (under(car, p.pos)) lies.push_back(p.thing);
    for (int i : lies) if (m_state[(size_t)i].down) home(i);
}

void StreetHit::plantNear(const StreetCar& car) {
    const float reach = 10.0f + 0.9f * length(car.vel);
    static thread_local std::vector<std::pair<float, int>> want;
    want.clear();
    const int n = (int)(reach / 16.0f) + 1;
    for (int x = -n; x <= n; ++x) for (int z = -n; z <= n; ++z) {
        const auto c = m_cells.find(cell(car.center.x + 16.0f * (float)x, car.center.z + 16.0f * (float)z));
        if (c == m_cells.end()) continue;
        for (int i : c->second) {
            if (m_state[(size_t)i].id) continue;
            const Vec3 d = m_things[(size_t)i].foot - car.center;
            // A car put down on top of a post (a door opened there, a saved game) is not
            // thrown off it: the post is not there for the car until it has moved away.
            if (under(car, m_things[(size_t)i].foot)) continue;
            if (lengthXZ(d) < reach && std::fabs(d.y) < 12.0f) want.push_back({ lengthXZ(d), i });
        }
    }
    if (want.empty()) return;
    std::sort(want.begin(), want.end());
    // A few a frame, but never leave out what the car is about to touch.
    const float must = length(car.half) + 1.5f + 0.25f * length(car.vel);
    for (size_t k = 0; k < want.size() && (k < 8 || want[k].first < must); ++k) {
        const int i = want[k].second;
        const StreetThing& t = m_things[(size_t)i];
        m_state[(size_t)i].id = m_break.add(streetDef(t), t.foot, Quat::rotY(t.yaw), i);
        if (m_state[(size_t)i].id) m_planted.push_back(i);
    }
    m_static.build();
}

bool StreetHit::closeTo(const StreetCar& car) const {
    const float r = length(car.half) + 2.0f + 0.12f * length(car.vel);
    for (int i : m_planted) if (!m_state[(size_t)i].down && lengthXZ(m_things[(size_t)i].foot - car.center) < r) return true;
    for (const StreetPiece& p : m_pieces) if (lengthXZ(p.pos - car.center) < r + 4.0f) return true;
    return false;
}

bool StreetHit::still(const StreetCar& car) { return length(car.vel) < 0.12f && length(car.spin) < 0.12f; }

void StreetHit::stand(const StreetCar& car, const Vec3& from, float yawBack) {
    // Standing still it is only something in the way: as a live body it would keep
    // all that lies against it from ever going to sleep.
    const bool stands = still(car);
    if (m_body >= 0 && m_world.rigids().body(m_body).kinematic != stands) leave();
    if (m_body < 0) {
        RigidBody b;
        b.kinematic = stands;
        b.half = car.half;
        b.material = (uint8_t)PhysMat::SheetSteel;
        b.bounce = 0.25f;                       // a wing folds, it does not spring back
        b.noScenery = true;
        rigidSetMass(b, car.mass);
        m_body = m_world.rigids().addBody(b);
    }
    RigidBody& b = m_world.rigids().body(m_body);
    b.x = b.xp = from;
    b.q = b.qp = normalize(Quat::rotY(-yawBack) * car.rot);
    b.v = stands ? Vec3() : car.vel;
    b.w = stands ? Vec3() : car.spin;
    b.awake = true;
    b.still = 0.0f;
    m_x0 = from;
    m_v0 = car.vel;
    m_t = 0.0f;
    for (int i = 0; i < 4; ++i) {
        m_wheel[i] = Vec3(i & 1 ? 0.8f * car.half.x : -0.8f * car.half.x, 0, i & 2 ? 0.65f * car.half.z : -0.65f * car.half.z);
        m_y0[i] = (b.x + rotate(b.q, m_wheel[i])).y;
    }
}

void StreetHit::leave() {
    if (m_body >= 0) m_world.rigids().removeBody(m_body);
    m_body = -1;
}

void StreetHit::beforeStep(float dt) {
    RigidSet& R = m_world.rigids();
    if (m_body >= 0 && !R.body(m_body).kinematic) {
        // Held up at four corners, where the car's own springs would have it.
        RigidBody& b = R.body(m_body);
        const float m = b.mass(), k = m * 9.81f / 4 / 0.10f, c = 0.6f * std::sqrt(k * m / 4);
        m_t += dt;
        for (int i = 0; i < 4; ++i) {
            const Vec3 r = rotate(b.q, m_wheel[i]);
            const float load = std::max(0.0f, m * 9.81f / 4 + k * (m_y0[i] + m_v0.y * m_t - (b.x + r).y) - c * (b.pointVel(b.x + r).y - m_v0.y));
            b.force += Vec3(0, load, 0);
            b.torque += cross(r, Vec3(0, load, 0));
        }
    }
    // Air, and ground that is not a table top: without them a cone slides for a hundred metres.
    for (int i = 0; i < R.bodyCount(); ++i) {
        if (i == m_body) continue;
        RigidBody& b = R.body(i);
        if (!b.alive || !b.awake || b.invMass <= 0.0f) continue;
        const float v = length(b.v), m = b.mass();
        const Vec3 h = b.half;
        const float face = 4.0f * std::cbrt(sq(h.x * h.y * h.z + 1e-9f));         // of a box as big, turned any way
        b.force -= b.v * (0.5f * 1.2f * 1.05f * face * v);
        Vec3 lo, hi;
        rigidBounds(b, lo, hi);
        if (lo.y > m_static.groundAt(b.x.x, b.x.z) + 0.06f) continue;
        const Vec3 flat(b.v.x, 0, b.v.z);
        const float s = length(flat);
        if (s > 0.05f) b.force -= flat * (m * std::min(5.5f / s, 1.0f / (4.0f * dt)));
        if (b.x.y > m_static.groundAt(b.x.x, b.x.z) + 0.7f) continue;            // still coming down: let it
        const Vec3 L = rotate(b.q, [&] { const Vec3 w = rotate(conjugate(b.q), b.w); return Vec3(w.x / std::max(b.invI.x, 1e-9f), w.y / std::max(b.invI.y, 1e-9f), w.z / std::max(b.invI.z, 1e-9f)); }());
        b.torque -= L * 3.0f;
    }
}

// What comes down is heard: the body's hardest blow of the step.
void StreetHit::afterStep(float dt) {
    const RigidSet& R = m_world.rigids();
    m_quiet.resize((size_t)R.bodyCount(), 0.0f);
    for (int i = 0; i < R.bodyCount(); ++i) {
        float& q = m_quiet[(size_t)i];
        q = std::max(0.0f, q - dt);
        const RigidBody& b = R.body(i);
        if (i == m_body || !b.alive || !b.awake || b.invMass <= 0.0f || q > 0.0f) continue;
        const float energy = 0.5f * b.hitPeak * b.hitPeak * b.invMass;
        if (energy < 12.0f || news.size() > 64) continue;
        const uint32_t id = m_break.ofBody(i);
        const int thing = id ? m_break.user(id) : -1;
        if (thing < 0) continue;
        q = 0.15f;
        StreetNews n;
        n.kind = StreetNews::Knock; n.thing = thing; n.at = b.x; n.energy = energy;
        news.push_back(n);
    }
}

StreetPush StreetHit::update(float dt, const StreetCar* car, const Vec3& eye, const Vec3& look) {
    StreetPush out;
    m_stats.ms = 0.0f;
    if (!m_ready || dt <= 0.0f) return out;
    const auto t0 = std::chrono::steady_clock::now();
    if (car) {
        if (lengthXZ(car->center - car->vel * dt - m_lastCar) > 1.0f) makeWay(*car);
        m_lastCar = car->center;
        if (length(car->vel) > 0.2f) plantNear(*car);
    }
    m_stats.plantMs = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - t0).count();
    const bool here = car && closeTo(*car);
    if (!here) leave();
    float back = 0.0f;
    if (here) {
        back = car->spin.y * dt;
        stand(*car, car->center - car->vel * dt, back);
    }
    const Vec3 v0 = car ? car->vel : Vec3();
    const float yaw0 = here ? headingOf(m_world.rigids().body(m_body).q) : 0.0f;
    const bool live = here && !still(*car);
    if (live || m_stats.awake > 0) {
        const float ran = (float)m_world.step(dt) * m_world.stepDt;
        m_stats.awake = m_world.stats().awakeRigid - (m_body >= 0 && m_world.rigids().body(m_body).awake ? 1 : 0);
        if (live && ran > 0.0f) {
            const RigidBody& b = m_world.rigids().body(m_body);     // looked up again: a thing that broke made bodies
            out.dv = Vec3(b.v.x - v0.x, 0, b.v.z - v0.z);
            out.dx = Vec3(b.x.x - m_x0.x - v0.x * ran, 0, b.x.z - m_x0.z - v0.z * ran);
            out.dw = b.w.y - car->spin.y;
            out.dyaw = turn(headingOf(b.q) - yaw0 - car->spin.y * ran);
            out.any = length(out.dv) > 0.004f || std::fabs(out.dw) > 0.004f || length(out.dx) > 0.002f;
            const float was = lengthXZ(v0), is = lengthXZ(b.v);
            out.energy = std::max(0.0f, 0.5f * car->mass * (was * was - is * is));
            out.at = car->center + rotate(car->rot, Vec3(0, 0, car->half.z * (dot(v0, rotate(car->rot, Vec3(0, 0, 1))) < 0 ? -1.0f : 1.0f)));
        }
        float best = 0.0f;
        for (const BreakEvent& e : m_break.events) {
            const int i = m_break.user(e.id);
            if (i < 0 || i >= count()) continue;
            StreetNews n;
            n.thing = i; n.at = e.at; n.dir = e.dir; n.energy = e.energy;
            if (e.kind == BreakEvent::BondBroke || e.kind == BreakEvent::PieceBroke || e.kind == BreakEvent::BondBent) {
                if (!m_state[(size_t)i].down) {
                    m_state[(size_t)i].down = true;
                    m_down.push_back(i);
                    m_planted.erase(std::remove(m_planted.begin(), m_planted.end(), i), m_planted.end());
                    if (onChange) onChange(i, true);
                    n.kind = StreetNews::Down;
                } else n.kind = StreetNews::Snapped;
                if (e.energy >= best) { best = e.energy; if (out.any) out.at = e.at; }
                news.push_back(n);
            }
        }
        m_break.events.clear();
    }
    if (!m_down.empty()) {
        m_break.frame(dt, eye, look);
        m_break.events.clear();
        m_pieces.clear();
        m_break.each([&](const BreakView& v) {
            if (v.user < 0 || !v.whole) return;
            m_pieces.push_back({ v.user, (int)std::max(v.piece, 0), matFromQuatPos(v.rot, v.pos), v.pos + rotate(v.rot, v.whole->shapes[0].c) });
        }, true);
        for (size_t k = 0; k < m_down.size(); ++k)
            if (lengthXZ(m_things[(size_t)m_down[k]].foot - eye) > homeAfter || (int)m_down.size() > lyingMost) { home(m_down[k]); break; }     // one a frame
    } else m_pieces.clear();
    m_stats.planted = (int)m_planted.size();
    m_stats.down = (int)m_down.size();
    m_stats.ms = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - t0).count();
    return out;
}

void StreetHit::home(int i) {
    if (m_state[(size_t)i].id) m_break.remove(m_state[(size_t)i].id);
    m_state[(size_t)i] = State();
    m_down.erase(std::remove(m_down.begin(), m_down.end(), i), m_down.end());
    m_pieces.erase(std::remove_if(m_pieces.begin(), m_pieces.end(), [&](const StreetPiece& p) { return p.thing == i; }), m_pieces.end());
    if (onChange) onChange(i, false);
}

void StreetHit::reset() {
    while (!m_down.empty()) home(m_down.back());
}

} // namespace pm
