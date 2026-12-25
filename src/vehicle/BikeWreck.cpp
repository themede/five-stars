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
           k == PartKind::SwingArm || k == PartKind::HeadLamp || k == PartKind::TailLamp || k == PartKind::Indicator;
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
            // Rounded parts: a box a little inside the one that is given.
            s.half = Vec3(p.half.x * 0.88f, p.half.y * 0.85f, p.half.z * 0.92f);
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
    if (!taken()) return false;
    const RigidBody& b = m_world->rigids().body(m_body);
    return !b.awake || (length(b.v) < 0.08f && length(b.w) < 0.12f);
}

void BikeWreck::follow(float dt) {
    m_scrapes.clear();
    if (!taken()) return;
    const RigidBody& b = m_world->rigids().body(m_body);
    const VehicleDef& d = m_bike->def();
    const Quat rot = b.modelRot();
    const Vec3 at = b.modelPos() + rotate(rot, Vec3(0.0f, d.cg.y, d.cg.z));
    m_bike->setBodyState(at, rot, b.pointVel(at), b.w);
    m_still = resting() ? m_still + dt : 0.0f;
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
    if (taken()) m_world->rigids().removeBody(m_body);
    m_body = -1;
    m_scrapes.clear();
}

void BikeWreck::pickUp() {
    if (!taken()) return;
    drop();
    m_bike->pickUp();
}

} // namespace pm
