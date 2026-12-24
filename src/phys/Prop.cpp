// =============================================================================
//  Prop.cpp - things in and out of the world, their state as text, and the ray.
// =============================================================================
#include "Prop.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstdio>

namespace pm {

// ------------------------------------------------------- weight and size ---
static float shapeVolume(const PropShape& s) {
    RigidBody b;
    b.half = s.half;
    b.radius = s.radius;
    switch (s.kind) {
    case PropShapeKind::Sphere:  b.shape = RigidShapeKind::Sphere; break;
    case PropShapeKind::Capsule: b.shape = RigidShapeKind::Capsule; break;
    case PropShapeKind::Box:     b.shape = RigidShapeKind::Box; break;
    case PropShapeKind::Hull: {
        // Until bodies take hulls: the box round its corners.
        Vec3 lo(1e30f), hi(-1e30f);
        for (const Vec3& p : s.points) { lo = minV(lo, p); hi = maxV(hi, p); }
        if (s.points.empty()) return 0.0f;
        const Vec3 d = hi - lo;
        return d.x * d.y * d.z;
    }
    }
    return rigidVolume(b);
}

static void shapeBounds(const PropShape& s, Vec3& lo, Vec3& hi) {
    if (s.kind == PropShapeKind::Hull) {
        for (const Vec3& p : s.points) {
            const Vec3 w = s.c + rotate(s.q, p);
            lo = minV(lo, w);
            hi = maxV(hi, w);
        }
        return;
    }
    Vec3 e(s.radius);
    if (s.kind == PropShapeKind::Capsule) {
        const Vec3 a = rotate(s.q, Vec3(0, s.half.y, 0));
        e += Vec3(std::fabs(a.x), std::fabs(a.y), std::fabs(a.z));
    } else if (s.kind == PropShapeKind::Box) {
        const Vec3 x = rotate(s.q, Vec3(s.half.x, 0, 0)), y = rotate(s.q, Vec3(0, s.half.y, 0)),
                   z = rotate(s.q, Vec3(0, 0, s.half.z));
        e = Vec3(std::fabs(x.x) + std::fabs(y.x) + std::fabs(z.x), std::fabs(x.y) + std::fabs(y.y) + std::fabs(z.y),
                 std::fabs(x.z) + std::fabs(y.z) + std::fabs(z.z));
    }
    lo = minV(lo, s.c - e);
    hi = maxV(hi, s.c + e);
}

static const PropShape* onlyShape(const PropDef& def) {
    if (def.pieces.size() != 1 || def.pieces[0].shapes.size() != 1) return nullptr;
    const PropShape& s = def.pieces[0].shapes[0];
    return s.kind == PropShapeKind::Hull ? nullptr : &s;
}

PropMass propMass(const PropDef& def) {
    PropMass m;
    m.lo = Vec3(1e30f);
    m.hi = Vec3(-1e30f);
    float stuff = 0.0f;                     // volume of the shapes as drawn
    for (const PropPiece& p : def.pieces)
        for (const PropShape& s : p.shapes) {
            shapeBounds(s, m.lo, m.hi);
            stuff += shapeVolume(s);
        }
    if (stuff <= 0.0f) { m.lo = m.hi = Vec3(); return m; }
    const Vec3 d = m.hi - m.lo;
    // What the air meets from each side: the pieces' own boxes, and never
    // more than the box round them all.
    for (const PropPiece& p : def.pieces)
        for (const PropShape& s : p.shapes) {
            Vec3 lo(1e30f), hi(-1e30f);
            shapeBounds(s, lo, hi);
            const Vec3 e = hi - lo;
            m.face += Vec3(e.y * e.z, e.x * e.z, e.x * e.y);
        }
    m.face = minV(m.face, Vec3(d.y * d.z, d.x * d.z, d.x * d.y));
    if (const PropShape* one = onlyShape(def)) {
        if (one->kind != PropShapeKind::Box) { m.face = m.face * (0.25f * PI); m.airDrag = one->kind == PropShapeKind::Sphere ? 0.47f : 0.8f; }
    }
    m.outside = onlyShape(def) ? stuff : d.x * d.y * d.z;
    // A barrel drawn as one solid shape is mostly air: the shell is what is
    // left of it. A crate drawn as six boards already is only its boards.
    const float room = (1.0f - clampf(def.hollow, 0.0f, 0.999f)) * m.outside;
    const float share = stuff > room ? room / stuff : 1.0f;
    float heaviest = 0.0f;
    for (const PropPiece& p : def.pieces) {
        float v = 0.0f;
        Vec3 c;
        for (const PropShape& s : p.shapes) {
            const float sv = shapeVolume(s);
            v += sv;
            c += s.c * sv;
        }
        if (v <= 0.0f) continue;
        const float rho = physMaterial(p.material).density;
        const float kg = p.mass > 0.0f ? p.mass : v * share * rho;
        m.mass += kg;
        m.solid += kg / rho;
        m.com += c * (kg / v);
        if (kg > heaviest) { heaviest = kg; m.material = p.material; }
    }
    m.com = m.com / m.mass;
    return m;
}

float propBounce(const PropDef& def) {
    if (const PropShape* s = onlyShape(def))
        return s->kind == PropShapeKind::Sphere ? 1.0f : s->kind == PropShapeKind::Capsule ? 0.6f : 0.45f;
    return def.pieces.size() > 1 ? 0.30f : 0.45f;
}

// One box round everything, or the one plain shape the thing is. When bodies
// take many shapes (Hull.h, makeBody) this becomes a call to it, and modelAt /
// modelQ what it reports.
bool propBody(const PropDef& def, const PropMass& m, const Vec3& pos, const Quat& rot, RigidBody& out,
              Vec3& modelAt, Quat& modelQ) {
    out = RigidBody();
    if (m.mass <= 0.0f) return false;
    Vec3 c = (m.lo + m.hi) * 0.5f;
    Quat q = Quat::identity();
    if (const PropShape* one = onlyShape(def)) {
        c = one->c;
        q = one->q;
        out.half = one->half;
        out.radius = one->radius;
        out.shape = one->kind == PropShapeKind::Sphere ? RigidShapeKind::Sphere
                  : one->kind == PropShapeKind::Capsule ? RigidShapeKind::Capsule : RigidShapeKind::Box;
        if (out.shape == RigidShapeKind::Box) out.radius = 0.0f;
        if (out.shape == RigidShapeKind::Sphere) out.half = Vec3();
        rigidSetMass(out, m.mass);
        // A shell turns harder than a lump: five thirds as hard, for a thin
        // cube or ball.
        out.invI = out.invI / lerpf(1.0f, 1.0f + 2.0f / 3.0f, saturate(def.hollow));
    } else {
        out.shape = RigidShapeKind::Box;
        out.half = (m.hi - m.lo) * 0.5f;
        out.radius = 0.0f;
        rigidSetMass(out, m.mass);
        // The pieces where they are, about the middle: boards on the outside
        // turn harder than a block of the same weight.
        Vec3 I;
        const float room = (1.0f - clampf(def.hollow, 0.0f, 0.999f)) * m.outside;
        float stuff = 0.0f;
        for (const PropPiece& p : def.pieces)
            for (const PropShape& s : p.shapes) stuff += shapeVolume(s);
        const float share = stuff > room ? room / stuff : 1.0f;
        for (const PropPiece& p : def.pieces) {
            float v = 0.0f;
            for (const PropShape& s : p.shapes) v += shapeVolume(s);
            if (v <= 0.0f) continue;
            const float kg = p.mass > 0.0f ? p.mass : v * share * physMaterial(p.material).density;
            for (const PropShape& s : p.shapes) {
                const float k = kg * shapeVolume(s) / v;
                Vec3 lo(1e30f), hi(-1e30f);
                shapeBounds(s, lo, hi);
                const Vec3 h = (hi - lo) * 0.5f, r = (lo + hi) * 0.5f - c;
                I.x += k * ((h.y * h.y + h.z * h.z) / 3.0f + r.y * r.y + r.z * r.z);
                I.y += k * ((h.x * h.x + h.z * h.z) / 3.0f + r.x * r.x + r.z * r.z);
                I.z += k * ((h.x * h.x + h.y * h.y) / 3.0f + r.x * r.x + r.y * r.y);
            }
        }
        out.invI = Vec3(1.0f / std::max(I.x, 1e-6f), 1.0f / std::max(I.y, 1e-6f), 1.0f / std::max(I.z, 1e-6f));
    }
    modelQ = conjugate(q);
    modelAt = rotate(modelQ, -c);
    out.x = pos + rotate(rot, c);
    out.q = normalize(rot * q);
    const PhysMaterial& mat = physMaterial(m.material);
    out.friction = mat.friction;
    out.bounce = propBounce(def);
    out.restitution = mat.restitution * out.bounce;
    out.rolling = mat.rolling;
    out.material = (uint8_t)m.material;
    return true;
}

// ----------------------------------------------------------- the world ----
static void bodyBox(const RigidBody& b, Vec3& lo, Vec3& hi) {
    Vec3 e(b.shape == RigidShapeKind::Box ? 0.0f : b.radius);
    const Vec3 y = rotate(b.q, Vec3(0, b.half.y, 0));
    if (b.shape == RigidShapeKind::Capsule) e += Vec3(std::fabs(y.x), std::fabs(y.y), std::fabs(y.z));
    if (b.shape == RigidShapeKind::Box) {
        const Vec3 x = rotate(b.q, Vec3(b.half.x, 0, 0)), z = rotate(b.q, Vec3(0, 0, b.half.z));
        e = Vec3(std::fabs(x.x) + std::fabs(y.x) + std::fabs(z.x), std::fabs(x.y) + std::fabs(y.y) + std::fabs(z.y),
                 std::fabs(x.z) + std::fabs(y.z) + std::fabs(z.z));
    }
    lo = b.x - e;
    hi = b.x + e;
}

// What lay against something that is no longer there has to notice: a
// sleeping box on a crate that was taken away would hang in the air.
static void wakeAround(RigidSet& rs, int body) {
    Vec3 lo, hi;
    bodyBox(rs.body(body), lo, hi);
    lo -= Vec3(0.05f);
    hi += Vec3(0.05f);
    for (int i = 0; i < rs.bodyCount(); ++i) {
        const RigidBody& b = rs.body(i);
        if (i == body || !b.alive || b.awake) continue;
        Vec3 l, h;
        bodyBox(b, l, h);
        if (l.x > hi.x || h.x < lo.x || l.y > hi.y || h.y < lo.y || l.z > hi.z || h.z < lo.z) continue;
        rs.wakeGroup(b.group);
    }
}

void PropWorld::init(PhysWorld& world) {
    shutdown();
    m_world = &world;
    world.addHook(this);
}

void PropWorld::shutdown() {
    if (!m_world) return;
    for (Item& it : m_items)
        if (it.body >= 0 && it.body < m_world->rigids().bodyCount()) m_world->rigids().removeBody(it.body);
    m_world->removeHook(this);
    m_items.clear();
    m_free.clear();
    m_ofBody.clear();
    m_types.clear();
    m_live = 0;
    m_world = nullptr;
}

int PropWorld::findType(const std::string& name) const {
    for (size_t i = 0; i < m_types.size(); ++i)
        if (m_types[i]->def.name == name) return (int)i;
    return -1;
}

int PropWorld::define(const PropDef& def) {
    const int have = findType(def.name);
    if (have >= 0) return have;
    auto t = std::make_unique<Type>();
    t->def = def;
    t->mass = propMass(def);
    if (t->mass.mass <= 0.0f) return -1;
    m_types.push_back(std::move(t));
    return (int)m_types.size() - 1;
}

PropHandle PropWorld::spawn(int type, const Vec3& pos, const Quat& rot, int user) {
    if (type < 0 || type >= (int)m_types.size()) return PropHandle();
    int slot;
    if (!m_free.empty()) {
        slot = m_free.back();
        m_free.pop_back();
    } else {
        slot = (int)m_items.size();
        m_items.push_back(Item());
    }
    Item& it = m_items[(size_t)slot];
    const uint32_t gen = it.gen;
    const int group = it.homeGroup;
    it = Item();
    it.gen = gen;
    it.type = type;
    it.user = user;
    it.homePos = pos;
    it.homeRot = rot;
    RigidSet& rs = m_world->rigids();
    RigidBody b;
    propBody(def(type), massOf(type), pos, rot, b, it.modelAt, it.modelQ);
    b.user = slot;
    // The group the last thing in this slot had, if nobody is in it: groups
    // are never given back, and a street that keeps breaking and restocking
    // would leave a trail of empty ones for every step to walk past.
    if (group >= 0 && group < rs.groupCount() && rs.groupBodies(group).empty()) b.group = group;
    it.body = rs.addBody(b);
    it.homeGroup = rs.body(it.body).group;
    it.px = b.x;
    it.pq = b.q;
    if ((int)m_ofBody.size() <= it.body) m_ofBody.resize((size_t)it.body + 1, -1);
    m_ofBody[(size_t)it.body] = slot;
    ++m_live;
    return PropHandle{ slot, it.gen };
}

void PropWorld::remove(PropHandle h) {
    if (!alive(h)) return;
    Item& it = m_items[(size_t)h.index];
    wakeAround(m_world->rigids(), it.body);
    m_world->rigids().removeBody(it.body);
    m_ofBody[(size_t)it.body] = -1;
    it.body = -1;
    ++it.gen;
    m_free.push_back(h.index);
    --m_live;
}

PropHandle PropWorld::at(int slot) const {
    const Item& it = m_items[(size_t)slot];
    return it.body >= 0 ? PropHandle{ slot, it.gen } : PropHandle();
}

PropHandle PropWorld::ofBody(int body) const {
    if (body < 0 || body >= (int)m_ofBody.size() || m_ofBody[(size_t)body] < 0) return PropHandle();
    return at(m_ofBody[(size_t)body]);
}

void PropWorld::toBody(const Item& it, const Vec3& pos, const Quat& rot, Vec3& x, Quat& q) const {
    q = normalize(rot * conjugate(it.modelQ));
    x = pos - rotate(q, it.modelAt);
}

Vec3 PropWorld::pos(PropHandle h) const {
    const Item& it = m_items[(size_t)h.index];
    const RigidBody& b = m_world->rigids().body(it.body);
    return b.x + rotate(b.q, it.modelAt);
}

Quat PropWorld::rot(PropHandle h) const {
    const Item& it = m_items[(size_t)h.index];
    return normalize(m_world->rigids().body(it.body).q * it.modelQ);
}

Mat4 PropWorld::matrix(PropHandle h, float alpha) const {
    const Item& it = m_items[(size_t)h.index];
    const RigidBody& b = m_world->rigids().body(it.body);
    const Vec3 x = b.awake ? lerp(it.px, b.x, saturate(alpha)) : b.x;
    const Quat q = b.awake ? nlerp(it.pq, b.q, saturate(alpha)) : b.q;
    return matFromQuatPos(normalize(q * it.modelQ), x + rotate(q, it.modelAt));
}

void PropWorld::place(PropHandle h, const Vec3& pos, const Quat& rot) {
    if (!alive(h)) return;
    Item& it = m_items[(size_t)h.index];
    RigidSet& rs = m_world->rigids();
    wakeAround(rs, it.body);
    RigidBody& b = rs.body(it.body);
    toBody(it, pos, rot, b.x, b.q);
    b.xp = it.px = b.x;
    b.qp = it.pq = b.q;
    b.v = b.w = Vec3();
    rs.wakeGroup(b.group);
}

void PropWorld::hit(PropHandle h, const Vec3& impulse, const Vec3& at) {
    if (alive(h)) m_world->rigids().applyImpulse(m_items[(size_t)h.index].body, impulse, at);
}

void PropWorld::reset(PropHandle h) {
    if (!alive(h)) return;
    Item& it = m_items[(size_t)h.index];
    it.wet.inside = 0.0f;
    place(h, it.homePos, it.homeRot);
}

void PropWorld::reset() {
    for (int i = 0; i < slots(); ++i)
        if (m_items[(size_t)i].body >= 0) reset(at(i));
}

void PropWorld::beforeStep(float dt) {
    RigidSet& rs = m_world->rigids();
    for (Item& it : m_items) {
        if (it.body < 0) continue;
        RigidBody& b = rs.body(it.body);
        if (!b.awake) continue;
        it.px = b.x;
        it.pq = b.q;
        // The air, once it is fast enough to be felt at all.
        const float v2 = lengthSq(b.v), w2 = lengthSq(b.w);
        if (v2 + 0.1f * w2 < 1.0f || airDensity <= 0.0f) continue;
        const PropMass& m = m_types[(size_t)it.type]->mass;
        const float w = std::sqrt(w2), k = 0.5f * airDensity * m.airDrag;
        const Vec3 d = rotate(conjugate(b.q * it.modelQ), b.v);
        const float c = k * (std::fabs(d.x) * m.face.x + std::fabs(d.y) * m.face.y + std::fabs(d.z) * m.face.z);
        b.force -= b.v * (c / (1.0f + c * b.invMass * dt));
        // Turning, its sides go through the air half its length out.
        const float r = 0.25f * length(m.hi - m.lo), t = k * (m.face.x + m.face.y + m.face.z) * (1.0f / 3.0f) * r * r * r * w;
        const float inv = std::max(b.invI.x, std::max(b.invI.y, b.invI.z));
        if (m.airDrag > 0.5f) b.torque -= b.w * (t / (1.0f + t * inv * dt));
    }
}

// ------------------------------------------------------------- as text ----
// prop <type> <user> pos 3 rot 4 vel 3 spin 3 water asleep home 3 rot 4 - one
// line, words after the ones known here are left alone, so a later version can
// add some; the home may be missing. The type is one word: a space in it is
// written %20, like in a link.
static std::string oneWord(const std::string& s) {
    std::string out;
    for (char c : s) {
        if ((unsigned char)c > 32 && c != '%') { out += c; continue; }
        char hex[4];
        std::snprintf(hex, sizeof(hex), "%%%02X", (unsigned)(unsigned char)c);
        out += hex;
    }
    return out.empty() ? "%" : out;
}

static std::string asItWas(const std::string& s) {
    std::string out;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] != '%') { out += s[i]; continue; }
        if (i + 2 < s.size()) { out += (char)std::strtol(s.substr(i + 1, 2).c_str(), nullptr, 16); i += 2; }
    }
    return out;
}

std::string writePropState(const PropState& s) {
    char buf[640];
    int n = std::snprintf(buf, sizeof(buf), " %d %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %d",
                  s.user, s.pos.x, s.pos.y, s.pos.z, s.rot.x, s.rot.y, s.rot.z, s.rot.w, s.vel.x,
                  s.vel.y, s.vel.z, s.spin.x, s.spin.y, s.spin.z, s.water, s.asleep ? 1 : 0);
    if (s.hasHome)
        std::snprintf(buf + n, sizeof(buf) - (size_t)n, " %.9g %.9g %.9g %.9g %.9g %.9g %.9g", s.home.x, s.home.y, s.home.z, s.homeRot.x,
                      s.homeRot.y, s.homeRot.z, s.homeRot.w);
    return "prop " + oneWord(s.type) + buf;
}

bool readPropState(const std::string& line, PropState& s) {
    if (line.compare(0, 5, "prop ") != 0) return false;
    const size_t end = line.find(' ', 5);
    if (end == std::string::npos || end == 5) return false;
    int asleep = 0;
    PropState r;
    const int n = sscanf_s(line.c_str() + end, "%d %f %f %f %f %f %f %f %f %f %f %f %f %f %f %d %f %f %f %f %f %f %f", &r.user, &r.pos.x, &r.pos.y, &r.pos.z, &r.rot.x, &r.rot.y, &r.rot.z,
                           &r.rot.w, &r.vel.x, &r.vel.y, &r.vel.z, &r.spin.x, &r.spin.y, &r.spin.z, &r.water, &asleep, &r.home.x, &r.home.y,
                           &r.home.z, &r.homeRot.x, &r.homeRot.y, &r.homeRot.z, &r.homeRot.w);
    if (n < 16) return false;
    r.hasHome = n == 23;
    const float all[] = { r.pos.x, r.pos.y, r.pos.z, r.rot.x, r.rot.y, r.rot.z, r.rot.w, r.vel.x,
                          r.vel.y, r.vel.z, r.spin.x, r.spin.y, r.spin.z, r.water,
                          r.home.x, r.home.y, r.home.z, r.homeRot.x, r.homeRot.y, r.homeRot.z, r.homeRot.w };
    for (float f : all) if (!std::isfinite(f)) return false;
    r.type = asItWas(line.substr(5, end - 5));
    r.asleep = asleep != 0;
    s = r;
    return true;
}

PropState PropWorld::state(PropHandle h) const {
    PropState s;
    if (!alive(h)) return s;
    const Item& it = m_items[(size_t)h.index];
    const RigidBody& b = m_world->rigids().body(it.body);
    s.type = def(it.type).name;
    s.user = it.user;
    s.pos = pos(h);
    s.rot = rot(h);
    s.vel = b.v;
    s.spin = b.w;
    s.water = it.wet.inside;
    s.asleep = !b.awake;
    s.hasHome = true;
    s.home = it.homePos;
    s.homeRot = it.homeRot;
    return s;
}

void PropWorld::setState(PropHandle h, const PropState& s) {
    if (!alive(h)) return;
    place(h, s.pos, s.rot);
    Item& it = m_items[(size_t)h.index];
    RigidSet& rs = m_world->rigids();
    RigidBody& b = rs.body(it.body);
    it.user = s.user;
    if (s.hasHome) { it.homePos = s.home; it.homeRot = s.homeRot; }
    it.wet.inside = s.water;
    b.v = s.vel;
    b.w = s.spin;
    if (s.asleep) rs.sleepGroup(b.group);
}

std::string PropWorld::write() const {
    std::string out;
    for (int i = 0; i < slots(); ++i)
        if (m_items[(size_t)i].body >= 0) out += writePropState(state(at(i))) + "\n";
    return out;
}

bool PropWorld::read(const std::string& text, std::string* missing) {
    std::vector<PropState> all;
    size_t p = 0;
    while (p < text.size()) {
        size_t e = text.find('\n', p);
        if (e == std::string::npos) e = text.size();
        const std::string line = text.substr(p, e - p);
        p = e + 1;
        if (line.empty() || line.compare(0, 5, "prop ") != 0) continue;
        PropState s;
        if (!readPropState(line, s)) return false;      // a torn file: leave the world as it is
        all.push_back(s);
    }
    for (int i = 0; i < slots(); ++i)
        if (m_items[(size_t)i].body >= 0) remove(at(i));
    std::vector<std::pair<PropHandle, const PropState*>> made;
    for (const PropState& s : all) {
        const int t = findType(s.type);
        if (t < 0) {
            if (missing) *missing += (missing->empty() ? "" : ", ") + s.type;
            continue;
        }
        made.push_back({ spawn(t, s.pos, s.rot, s.user), &s });
    }
    // Asleep only once all of them are there: putting one down wakes what it
    // touches.
    for (auto& m : made) { PropState s = *m.second; s.asleep = false; setState(m.first, s); }
    for (auto& m : made)
        if (m.second->asleep) m_world->rigids().sleepGroup(m_world->rigids().body(body(m.first)).group);
    return true;
}

// --------------------------------------------------------------- the ray ---
// Ray against a box, a round-ended rod (a ball is a rod of no length) and a
// triangle: distances along d, 0..1, the nearest entry only. From inside a
// solid the ray sees nothing of it.
static bool rayBox(const Vec3& o, const Vec3& d, const Vec3& h, float& t, Vec3& n) {
    float t0 = 0.0f, t1 = t;
    int axis = -1;
    float side = 0.0f;
    const float O[3] = { o.x, o.y, o.z }, D[3] = { d.x, d.y, d.z }, H[3] = { h.x, h.y, h.z };
    for (int k = 0; k < 3; ++k) {
        if (std::fabs(D[k]) < 1.0e-12f) {
            if (std::fabs(O[k]) > H[k]) return false;
            continue;
        }
        const float s = D[k] > 0.0f ? -1.0f : 1.0f;     // the face it comes in by
        const float in = (s * H[k] - O[k]) / D[k], outT = (-s * H[k] - O[k]) / D[k];
        if (in > t0) { t0 = in; axis = k; side = s; }
        t1 = std::min(t1, outT);
        if (t0 > t1) return false;
    }
    if (axis < 0) return false;
    t = t0;
    n = Vec3(axis == 0 ? side : 0.0f, axis == 1 ? side : 0.0f, axis == 2 ? side : 0.0f);
    return true;
}

static bool raySphere(const Vec3& o, const Vec3& d, float r, float& t, Vec3& n) {
    const float a = dot(d, d), b = dot(o, d), c = dot(o, o) - r * r;
    const float disc = b * b - a * c;
    if (a < 1.0e-16f || c < 0.0f || disc < 0.0f) return false;
    const float s = (-b - std::sqrt(disc)) / a;
    if (s < 0.0f || s > t) return false;
    t = s;
    n = normalize(o + d * s);
    return true;
}

static bool rayCapsule(const Vec3& o, const Vec3& d, const Vec3& a, const Vec3& b, float r, float& t, Vec3& n) {
    bool any = raySphere(o - a, d, r, t, n);
    const Vec3 ab = b - a;
    const float L2 = dot(ab, ab);
    if (L2 < 1.0e-10f) return any;
    any = raySphere(o - b, d, r, t, n) || any;
    // The wall: the ray and the axis with the part along the axis taken out.
    const Vec3 m = o - a;
    const Vec3 dp = d - ab * (dot(d, ab) / L2), mp = m - ab * (dot(m, ab) / L2);
    const float A = dot(dp, dp), B = dot(mp, dp), C = dot(mp, mp) - r * r;
    const float disc = B * B - A * C;
    if (A > 1.0e-16f && C >= 0.0f && disc >= 0.0f) {
        const float s = (-B - std::sqrt(disc)) / A;
        const float along = dot(m + d * s, ab) / L2;
        if (s >= 0.0f && s <= t && along >= 0.0f && along <= 1.0f) {
            t = s;
            n = normalize(mp + dp * s);
            any = true;
        }
    }
    return any;
}

static bool rayTri(const Vec3& o, const Vec3& d, const StaticShape& s, float& t, Vec3& n) {
    const Vec3 e1 = s.h - s.c, e2 = s.t - s.c;
    Vec3 nn = normalize(cross(e1, e2));
    const float dn = dot(d, nn);
    if (std::fabs(dn) < 1.0e-12f || (s.r <= 0.0f && dn > 0.0f)) return false;
    const float k = (dot(s.c - o, nn)) / dn;
    if (k < 0.0f || k > t) return false;
    const Vec3 p = o + d * k - s.c;
    const float d00 = dot(e1, e1), d01 = dot(e1, e2), d11 = dot(e2, e2), d20 = dot(p, e1), d21 = dot(p, e2);
    const float den = d00 * d11 - d01 * d01;
    if (std::fabs(den) < 1.0e-16f) return false;
    const float v = (d11 * d20 - d01 * d21) / den, w = (d00 * d21 - d01 * d20) / den;
    if (v < 0.0f || w < 0.0f || v + w > 1.0f) return false;
    t = k;
    n = dn > 0.0f ? -nn : nn;
    return true;
}

bool physRayBody(const RigidBody& b, const Vec3& from, const Vec3& to, float& t, Vec3& normal) {
    const Quat iq = conjugate(b.q);
    const Vec3 o = rotate(iq, from - b.x), d = rotate(iq, to - from);
    Vec3 n;
    bool hit = false;
    switch (b.shape) {
    case RigidShapeKind::Box:     hit = rayBox(o, d, b.half, t, n); break;
    case RigidShapeKind::Sphere:  hit = raySphere(o, d, b.radius, t, n); break;
    case RigidShapeKind::Capsule: hit = rayCapsule(o, d, Vec3(0, -b.half.y, 0), Vec3(0, b.half.y, 0), b.radius, t, n); break;
    }
    if (hit) normal = rotate(b.q, n);
    return hit;
}

bool physRayStatic(const StaticWorld& world, const Vec3& from, const Vec3& to, PhysRayHit& out) {
    // One list per thread, so a ray allocates nothing once it has grown.
    static thread_local std::vector<int> cand;
    cand.clear();
    world.query(minV(from, to), maxV(from, to), cand);
    return physRayShapes(world, cand, from, to, out);
}

bool physRayShapes(const StaticWorld& world, const std::vector<int>& cand, const Vec3& from, const Vec3& to, PhysRayHit& out) {
    const Vec3 d = to - from;
    bool any = false;
    for (int si : cand) {
        const StaticShape& s = world.shape(si);
        float t = out.t;
        Vec3 n;
        bool hit = false;
        switch (s.kind) {
        case StaticKind::Box:  hit = rayBox(from - s.c, d, s.h, t, n); break;
        case StaticKind::OBox: {
            const Quat iq = conjugate(s.q);
            hit = rayBox(rotate(iq, from - s.c), rotate(iq, d), s.h, t, n);
            n = rotate(s.q, n);
            break;
        }
        case StaticKind::Capsule: hit = rayCapsule(from, d, s.c, s.h, s.r, t, n); break;
        case StaticKind::Tri:     hit = rayTri(from, d, s, t, n); break;
        }
        if (!hit) continue;
        any = true;
        out.t = t;
        out.normal = n;
        out.body = -1;
        out.shape = si;
        out.material = s.material;
    }
    if (world.hasGround() && from.y >= world.groundAt(from.x, from.z)) {
        // The ground is a height function: walk along it, then close in on
        // where it was crossed (on flat ground the first guess is right).
        const float run = lengthXZ(d);
        const int steps = std::min(512, 1 + (int)(run * out.t / 0.25f));
        float a = 0.0f, ya = from.y - world.groundAt(from.x, from.z);
        for (int i = 1; i <= steps; ++i) {
            const float s = out.t * (float)i / (float)steps;
            const Vec3 p = from + d * s;
            const float y = p.y - world.groundAt(p.x, p.z);
            if (y >= 0.0f) { a = s; ya = y; continue; }
            float b = s, yb = y;
            for (int k = 0; k < 24; ++k) {
                const float m = k & 1 ? 0.5f * (a + b) : a + (b - a) * ya / (ya - yb);
                const Vec3 q = from + d * m;
                const float ym = q.y - world.groundAt(q.x, q.z);
                if (std::fabs(ym) < 1.0e-5f) { a = m; break; }
                if (ym >= 0.0f) { a = m; ya = ym; } else { b = m; yb = ym; }
            }
            any = true;
            out.t = a;
            const Vec3 g = from + d * a;
            out.normal = world.groundNormal(g.x, g.z);
            out.body = -1;
            out.shape = -1;
            SurfaceHit sh;
            out.material = world.sphereVsGround(g, 0.0f, 0.1f, sh) ? sh.material : (uint8_t)0;
            break;
        }
    }
    if (any) out.point = from + d * out.t;
    return any;
}

bool physRay(const PhysWorld& world, const Vec3& from, const Vec3& to, PhysRayHit& out, int skip) {
    out = PhysRayHit();
    bool any = physRayStatic(world.statics(), from, to, out);
    const RigidSet& rs = world.rigids();
    const Vec3 lo = minV(from, to), hi = maxV(from, to);
    for (int i = 0; i < rs.bodyCount(); ++i) {
        const RigidBody& b = rs.body(i);
        if (!b.alive || i == skip) continue;
        const float r = length(b.half) + b.radius;
        if (b.x.x + r < lo.x || b.x.x - r > hi.x || b.x.y + r < lo.y || b.x.y - r > hi.y || b.x.z + r < lo.z ||
            b.x.z - r > hi.z) continue;
        float t = out.t;
        Vec3 n;
        if (!physRayBody(b, from, to, t, n)) continue;
        any = true;
        out.t = t;
        out.normal = n;
        out.body = i;
        out.shape = -2;
        out.material = b.material;
    }
    if (any) out.point = from + (to - from) * out.t;
    return any;
}

} // namespace pm
