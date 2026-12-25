// =============================================================================
//  BikeWreck.cpp - see BikeWreck.h.
// =============================================================================
#include "BikeWreck.h"
#include <cmath>
#include "../phys/Hull.h"

namespace pm {
namespace {

// Parts that touch nothing, or are inside another that does.
bool buried(PartKind k) {
    return k == PartKind::Frame || k == PartKind::Chain || k == PartKind::Battery || k == PartKind::Radiator ||
           k == PartKind::SwingArm || k == PartKind::HeadLamp || k == PartKind::TailLamp || k == PartKind::Indicator ||
           k == PartKind::Mirror;            // folds away or breaks off, and holds nothing up
}
bool turnsWithBars(const VehicleDef& d, int part) {
    for (int p = part; p >= 0; p = d.parts[(size_t)p].parent)
        if (d.parts[(size_t)p].kind == PartKind::Fork) return true;
    return false;
}

} // namespace

bool BikeWreck::take(PhysWorld& world, Bike& bike) {
    if (taken() || bike.state() != BikeState::Down) return false;
    const VehicleDef& d = bike.def();
    std::vector<PropShape> shapes;
    std::vector<int> whose;
    std::vector<float> weight;
    float hidden = 0.0f;
    // Out of the world and into the def's axes, for what the bars have turned.
    const Mat4 body = bike.bodyMatrix(), fork = bike.forkMatrix();
    const Vec3 origin = transformPoint(body, Vec3());
    const Quat back = conjugate(bike.rotation());
    auto turned = [&](const Vec3& p) { return rotate(back, transformPoint(fork, p) - origin); };
    const Quat bars = back * bike.rider().bars;

    for (size_t i = 0; i < d.parts.size(); ++i) {
        const PartDef& p = d.parts[i];
        if (buried(p.kind)) { hidden += p.mass; continue; }
        PropShape s;
        s.c = p.center;
        s.q = p.rot;
        s.half = p.half;
        if (p.kind == PartKind::Handlebar) {             // a bar across, and nothing in its corners
            s.kind = PropShapeKind::Capsule;
            s.q = p.rot * Quat::rotZ(HALF_PI);
            s.radius = 0.025f;
            s.half = Vec3(0.025f, p.half.x - 0.025f, 0.025f);
        } else {
            // No part of it is square: its box with the corners well taken off.
            // With them it lay on edges nobody sees, and its wheels in the air.
            Vec3 h = p.half;
            if (p.kind == PartKind::Footpeg) {           // folded up
                s.c.x -= (s.c.x > 0.0f ? 0.6f : -0.6f) * h.x;
                h.x *= 0.4f;
            }
            if (p.kind == PartKind::Fairing && std::fabs(s.c.x) > 0.05f) s.c.x -= s.c.x > 0.0f ? 0.04f : -0.04f;      // a panel gives, and bends in
            s.kind = PropShapeKind::Hull;
            for (int k = 0; k < 8; ++k) {
                const Vec3 c(k & 1 ? h.x : -h.x, k & 2 ? h.y : -h.y, k & 4 ? h.z : -h.z);
                s.points.push_back(Vec3(c.x * 0.90f, c.y * 0.45f, c.z * 0.55f));
                s.points.push_back(Vec3(c.x * 0.45f, c.y * 0.92f, c.z * 0.92f));
            }
        }
        if (turnsWithBars(d, (int)i)) { s.c = turned(s.c); s.q = bars * s.q; }
        shapes.push_back(s);
        whose.push_back((int)i);
        weight.push_back(p.mass);
    }
    for (int w = 0; w < BikeWheels; ++w) {
        const AxleDef& a = d.axleAt(w);
        PropShape s;
        s.kind = PropShapeKind::Hull;
        s.c = rotate(back, bike.wheel(w).pos - origin);
        s.q = w == BikeFront ? bars : Quat::identity();
        for (int k = 0; k < 12; ++k) {
            const float t = TWO_PI * (float)k / 12.0f;
            for (float x : { -0.36f, 0.36f })            // round across: narrower than it is wide
                s.points.push_back(Vec3(x * a.tyreWidth, a.tyreRadius * std::sin(t), a.tyreRadius * std::cos(t)));
        }
        shapes.push_back(s);
        whose.push_back(1000 + w);
        weight.push_back(a.wheelMass);
    }
    std::vector<ShapeIn> in(shapes.size());
    const float all = d.mass - hidden;
    for (size_t i = 0; i < shapes.size(); ++i) {
        in[i].shape = &shapes[i];
        in[i].mass = weight[i] * (d.mass / std::max(all, 1.0f));   // the hidden weight is on what holds it
        in[i].piece = whose[i];
    }
    RigidBody b;
    if (!makeBody(in.data(), (int)in.size(), origin, bike.rotation(), b)) return false;
    // Metal, plastic and rubber on asphalt together: a machine on its side stops
    // at about four and a half metres a second every second.
    b.friction = 0.46f;
    b.restitution = 0.12f;
    b.rolling = 0.004f;
    b.w = bike.angularVel();
    b.v = bike.velocity() + cross(b.w, b.x - bike.position());
    world.keepContacts = true;
    m_world = &world;
    m_bike = &bike;
    m_body = world.rigids().addBody(b);
    m_still = 0.0f;
    m_scrapes.clear();
    return m_body >= 0;
}

bool BikeWreck::resting() const {
    if (m_body < 0) return m_lifting;
    return !m_world->rigids().body(m_body).awake || m_still > 0.25f;
}

void BikeWreck::follow(float dt) {
    m_scrapes.clear();
    if (m_body < 0) return;
    RigidBody& b = m_world->rigids().body(m_body);
    const VehicleDef& d = m_bike->def();
    const Quat rot = b.modelRot();
    const Vec3 at = b.modelPos() + rotate(rot, Vec3(0.0f, d.cg.y, d.cg.z));
    m_bike->setBodyState(at, rot, b.pointVel(at), b.w);
    // Still is what has not gone anywhere. Lying on a bar end and a silencer it
    // may rock by a hair for ever, too fast for the world to put it to sleep.
    if (length(b.x - m_layAt) > 0.012f || std::fabs(dot(b.q, m_lay)) < 0.99985f) {
        m_layAt = b.x;
        m_lay = b.q;
        m_still = 0.0f;
    } else m_still += dt;
    if (m_still > 1.0f && b.awake && length(b.v) < 0.15f && length(b.w) < 0.3f) {
        b.v = b.w = Vec3();
        b.awake = false;
    }
    if (!b.awake) return;
    for (const RigidContact& c : m_world->contacts()) {
        if (c.a != m_body && c.b != m_body) continue;
        const bool first = c.a == m_body;
        Scrape s;
        s.at = b.x + (first ? c.ra : c.rb);
        s.normal = first ? c.n : -c.n;
        s.vel = projectOnPlane(b.pointVel(s.at), s.normal);
        const int part = first ? c.pieceA : c.pieceB;
        s.part = part >= 1000 ? -1 : part;
        if (s.part >= 0) {
            const PartMaterial m = d.parts[(size_t)s.part].material;
            s.metal = m == PartMaterial::Steel || m == PartMaterial::HighSteel || m == PartMaterial::Aluminium || m == PartMaterial::Iron;
        } else s.metal = false;
        s.power = length(c.sumT) / m_world->stepDt * length(s.vel);
        if (s.power > 20.0f) m_scrapes.push_back(s);
    }
}

void BikeWreck::drop() {
    if (m_body >= 0) m_world->rigids().removeBody(m_body);
    m_body = -1;
    m_lifting = false;
    m_scrapes.clear();
}

void BikeWreck::lift(float share) {
    if (!taken()) return;
    if (!m_lifting) {
        Bike stands = *m_bike;
        stands.pickUp();
        m_lay = m_bike->rotation();
        m_layAt = m_bike->toWorld(Vec3());
        m_stand = stands.rotation();
        m_standAt = stands.toWorld(Vec3());
        drop();
        m_lifting = true;
    }
    if (share >= 1.0f) { pickUp(); return; }
    // Up about its wheels, which shuffle under it.
    const float k = saturate(share);
    const Quat q = slerp(m_lay, m_stand, k);
    const VehicleDef& d = m_bike->def();
    m_bike->setBodyState(lerp(m_layAt, m_standAt, k) + rotate(q, Vec3(0.0f, d.cg.y, d.cg.z)), q, Vec3(), Vec3());
}

void BikeWreck::letGo() {
    if (!m_lifting) return;
    m_lifting = false;
    take(*m_world, *m_bike);
}

void BikeWreck::pickUp() {
    if (!taken()) return;
    drop();
    m_bike->pickUp();
}

} // namespace pm
