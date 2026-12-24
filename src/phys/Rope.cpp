// =============================================================================
//  Rope.cpp - building ropes, cutting them, and the curve they hang in.
// =============================================================================
#include "Rope.h"
#include "Constraint.h"
#include "PhysMaterial.h"
#include <algorithm>
#include <cmath>

namespace pm {

RopeSpec ropeSpec(RopeKind kind, float diameter) {
    // Catalogue figures all go as the square of the diameter d in millimetres.
    // No catalogue has the bending: far less than a solid bar's, for the
    // strands slide on each other, and that friction goes as the cube. The
    // numbers are by eye: 30 cm of 12 mm rope held out level droops by 10.
    const float d = diameter * 1000.0f, d2 = d * d, d3 = d2 * d, d4 = d2 * d2;
    RopeSpec s;
    s.radius = 0.5f * diameter;
    switch (kind) {
    case RopeKind::Rope:        // manila, EN 698: 12 mm is 0.104 kg/m, parts at 10.5 kN 13% longer
        s.mass = 0.00072f * d2;
        s.strength = 73.0f * d2;
        s.stretch = 560.0f * d2;
        s.bend = 6.0e-6f * d3;
        s.friction = 0.6f;
        s.settle = 0.008f;
        s.material = (uint8_t)PhysMat::Cloth;
        break;
    case RopeKind::Cable:       // 6 x 19 steel, EN 12385: 10 mm is 0.36 kg/m, parts at 58 kN
        s.mass = 0.0036f * d2;
        s.strength = 584.0f * d2;
        s.stretch = 38000.0f * d2;
        s.bend = 2.0e-4f * d4;
        s.friction = 0.3f;
        s.material = (uint8_t)PhysMat::Steel;
        break;
    case RopeKind::Chain:       // short link, EN 818: 8 mm is 1.4 kg/m, 40 kN in grade 4
        s.mass = 0.022f * d2;
        s.strength = 628.0f * d2;
        s.stretch = 45000.0f * d2;
        s.bend = 0.0f;
        s.radius = 1.7f * diameter;
        s.friction = 0.4f;
        s.link = std::max(3.0f * diameter, 0.08f);
        s.material = (uint8_t)PhysMat::Chain;
        break;
    case RopeKind::Wire:        // three-core flex: 8 mm is 0.1 kg/m around 4.5 mm^2 of copper
        s.mass = 0.0016f * d2;
        s.strength = 14.0f * d2;
        s.stretch = 5000.0f * d2;
        s.bend = 2.0e-5f * d3;
        s.friction = 0.5f;
        s.material = (uint8_t)PhysMat::Rubber;
        break;
    }
    return s;
}

void ropeCurve(const Vec3& a, const Vec3& b, float length_, int n, std::vector<Vec3>& out) {
    out.clear();
    const Vec3 d = b - a;
    const double D = std::sqrt((double)d.x * d.x + (double)d.z * d.z), V = d.y, L = length_;
    if (L * L <= (D * D + V * V) * (1.0 + 1.0e-6)) {     // in floats "just taut" is a hair more or less
        for (int i = 0; i <= n; ++i) out.push_back(a + d * ((float)i / (float)n));
        return;
    }
    if (D < 1.0e-3 * L) {
        // Straight down and up again.
        const double down = 0.5 * (L - V);
        for (int i = 0; i <= n; ++i) {
            const double s = L * i / n;
            out.push_back(a + Vec3(d.x, 0.0f, d.z) * ((float)i / (float)n) +
                          Vec3(0.0f, (float)(s < down ? -s : s - 2.0 * down), 0.0f));
        }
        return;
    }
    // sinh(u) / u = sqrt(L^2 - V^2) / D, u = D / 2c for the catenary y = c cosh(x / c).
    const double want = std::sqrt(L * L - V * V) / D;
    double lo = 0.0, hi = 1.0;
    while (std::sinh(hi) < want * hi && hi < 700.0) hi *= 2.0;
    for (int i = 0; i < 60; ++i) {
        const double u = 0.5 * (lo + hi);
        if (std::sinh(u) < want * u) lo = u; else hi = u;
    }
    const double c = 0.5 * D / (0.5 * (lo + hi));
    // Where the lowest point is, from a, and the arc from it to a.
    const double x0 = 0.5 * D - c * std::atanh(V / L);
    const double s0 = c * std::sinh(-x0 / c), y0 = c * std::cosh(-x0 / c);
    for (int i = 0; i <= n; ++i) {
        const double s = s0 + L * i / n;
        const double x = x0 + c * std::asinh(s / c), y = std::sqrt(s * s + c * c) - y0;
        const float t = (float)(x / D);
        out.push_back(Vec3(a.x + d.x * t, a.y + (float)y, a.z + d.z * t));
    }
}

// The rope's joint in its i-th place, or (`after`) the second one of a knot
// there; -1 if it has gone. One goes with the crate it was tied to, and its
// number may be somebody else's by now.
static int linkAt(const RigidSet& rs, const Rope& rope, size_t i, bool after = false) {
    const int ji = after ? rope.knot[i] : rope.joint[i];
    if (ji < 0) return -1;
    const bool before = !after && (i == rope.body.size() || rope.knot[i] >= 0);
    const Joint& j = rs.joint(ji);
    return j.used && j.place == (int)i * 2 + after && j.a == rope.body[before ? i - 1 : i] ? ji : -1;
}
static bool whole(const RigidSet& rs, int ji) { return ji >= 0 && !rs.joint(ji).broken; }

// Every run of whole links is solved as one.
static void chain(RigidSet& rs, const Rope& rope) {
    std::vector<int> row;
    auto done = [&] { if (!row.empty()) rs.chainJoints(row); row.clear(); };
    for (size_t i = 0; i < rope.joint.size(); ++i)
        for (bool after : { false, true }) {
            if (after && rope.knot[i] < 0) continue;
            const int ji = linkAt(rs, rope, i, after);
            if (whole(rs, ji)) row.push_back(ji); else done();
        }
    done();
}

// How a link gives that stands for `l` metres.
static void give(Joint& j, const RopeSpec& spec, float l) {
    j.stretchK = spec.stretch / l;
    j.stretchC = spec.settle * j.stretchK;
    // Pushed, it holds what buckles it (10 E I / l^2) a tenth of a piece in.
    j.crushK = std::min(j.stretchK, 100.0f * spec.bend / (l * l * l) + 1.0e4f * spec.mass * l);
}
static void straighten(Joint& j, const RopeSpec& spec, float l) {
    j.motor = true;                                     // to straight, as hard as it is stiff
    j.motorCompliance = l / std::max(spec.bend, 1.0e-6f);
    j.motorDamping = j.bendC = 0.02f * spec.mass * l * l * l + 0.05f * spec.bend / l;
}

// Where it is tied on, the capsule starts a little way along: what it is tied
// to is right there, and would push it off its own knot.
static float clearOf(const RopeSpec& spec, float l) { return std::min(4.0f * spec.radius, 0.4f * l); }

static Rope build(RigidSet& rs, const RopeSpec& spec, std::vector<Vec3> at, float length_, const RopeEnd& ea,
                  const RopeEnd& eb) {
    if (at.size() < 2) at.push_back(at.front());
    length_ = std::max(length_, 0.01f);
    Rope rope;
    rope.spec = spec;
    rope.length = length_;
    const int n = (int)at.size() - 1;
    // The pieces share the length out as the points lie.
    std::vector<float> len((size_t)n);
    float line = 0.0f;
    for (int i = 0; i < n; ++i) line += len[(size_t)i] = length(at[(size_t)i + 1] - at[(size_t)i]);
    for (float& l : len) l = line > 1.0e-6f ? std::max(l * length_ / line, 0.2f * length_ / (float)n) : length_ / (float)n;
    auto inertia = [&](float l) { return spec.mass * l * (l * l / 12.0f + 0.25f * spec.radius * spec.radius); };
    const int group = rs.newGroup();
    Vec3 dir(0, 1, 0);
    Quat q = Quat::identity();
    std::vector<Vec3> from((size_t)n), to((size_t)n);          // each piece's two ends in its own axes
    for (int i = 0; i < n; ++i) {
        const float l = len[(size_t)i], m = spec.mass * l;
        // Turned from the last piece the shortest way, so nothing is twisted.
        const Vec3 next = normalizeSafe(at[(size_t)i + 1] - at[(size_t)i], dir);
        q = normalize(fromTo(dir, next) * q);
        dir = next;
        const float gap = clearOf(spec, l);
        const float g0 = i == 0 && ea.tied ? gap : 0.0f, g1 = i == n - 1 && eb.tied ? gap : 0.0f;
        const float shift = 0.5f * (g0 - g1);
        RigidBody b;
        b.shape = RigidShapeKind::Capsule;
        b.radius = spec.radius;
        b.half = Vec3(0.0f, std::max(0.5f * (l - g0 - g1) - spec.radius, 0.1f * spec.radius), 0.0f);
        b.x = (at[(size_t)i] + at[(size_t)i + 1]) * 0.5f + dir * shift;
        b.q = q;
        b.group = group;
        b.friction = spec.friction;
        b.restitution = 0.0f;
        b.rolling = spec.radius;
        b.material = spec.material;
        b.ropePiece = true;
        // The same inertia every way: how fast a bit of rope turns about its
        // own length cannot be seen, and a needle's tiny one there only makes
        // the solver's life hard.
        b.invMass = 1.0f / m;
        b.invI = Vec3(1.0f / inertia(l), 1.0f / inertia(l), 1.0f / inertia(l));
        from[(size_t)i] = Vec3(0.0f, -0.5f * l - shift, 0.0f);
        to[(size_t)i] = Vec3(0.0f, 0.5f * l - shift, 0.0f);
        rope.body.push_back(rs.addBody(b));
    }
    rope.along.push_back(0.0f);
    for (float l : len) rope.along.push_back(rope.along.back() + l);
    for (int i = 0; i <= n; ++i) {
        const bool first = i == 0, end = i == n;
        const float l0 = first ? 0.0f : len[(size_t)i - 1], l1 = end ? 0.0f : len[(size_t)i], l = 0.5f * (l0 + l1);
        if ((first && !ea.tied) || (end && !eb.tied)) { rope.joint.push_back(-1); continue; }
        Joint j;
        j.kind = JointKind::Ball;
        j.a = rope.body[(size_t)(end ? n - 1 : i)];
        j.pa = end ? to[(size_t)n - 1] : from[(size_t)i];
        if (first || end) {
            const RopeEnd& e = first ? ea : eb;
            j.b = e.body;
            j.pb = e.body >= 0 ? rotate(conjugate(rs.body(e.body).q), e.at - rs.body(e.body).x) : e.at;
            j.apart = true;
        } else {
            j.b = rope.body[(size_t)i - 1];
            j.pb = to[(size_t)i - 1];
            straighten(j, spec, l);
        }
        // Of the piece after it: see RigidSet::steadyChain.
        j.pieceI = end ? 0.0f : inertia(l1);
        j.pieceL = l1;
        j.breakForce = spec.strength;
        // A link gives as the half pieces either side of it do.
        give(j, spec, l);
        j.place = i * 2;
        rope.joint.push_back(rs.addJoint(j));
    }
    rope.knot.assign(rope.joint.size(), -1);
    chain(rs, rope);
    return rope;
}

static int pieces(const RopeSpec& spec, float length_) {
    return std::clamp((int)std::lround(length_ / std::max(spec.link, 2.5f * spec.radius)), 1, 200);
}

Rope makeRope(RigidSet& rs, const RopeSpec& spec, const RopeEnd& a, const RopeEnd& b, float length_) {
    const float L = length_ > 0.0f ? length_ : length(b.at - a.at);
    std::vector<Vec3> at;
    ropeCurve(a.at, b.at, L, pieces(spec, L), at);
    return build(rs, spec, at, L, a, b);
}

Rope makeRopeAlong(RigidSet& rs, const RopeSpec& spec, const std::vector<Vec3>& path, const RopeEnd& a, const RopeEnd& b) {
    // Every corner of the path is a joint: a piece laid across one would start
    // inside whatever the path goes around.
    float L = 0.0f;
    std::vector<Vec3> at = { path.empty() ? a.at : path.front() };
    for (size_t i = 1; i < path.size(); ++i) {
        const float l = length(path[i] - path[i - 1]);
        if (l < 1.0e-4f) continue;
        const int n = pieces(spec, l);
        for (int k = 1; k <= n; ++k) at.push_back(lerp(path[i - 1], path[i], (float)k / (float)n));
        L += l;
    }
    return build(rs, spec, at, L, a, b);
}

// The piece's capsule drawn back from its end (side 1: the far one) by `by`,
// its links staying where they are.
static void drawBack(RigidSet& rs, const Rope& rope, size_t i, float side, float by) {
    RigidBody& b = rs.body(rope.body[i]);
    const Vec3 shift(0.0f, -0.5f * side * by, 0.0f);
    b.half.y = std::max(b.half.y - 0.5f * by, 0.1f * b.radius);
    b.x += rotate(b.q, shift);
    for (int ji : { linkAt(rs, rope, i), linkAt(rs, rope, i, true), linkAt(rs, rope, i + 1), linkAt(rs, rope, i + 1, true) }) {
        if (ji < 0) continue;
        Joint& j = rs.joint(ji);
        if (j.a == rope.body[i]) j.pa -= shift;
        if (j.b == rope.body[i]) j.pb -= shift;
    }
}

int tieRope(RigidSet& rs, Rope& rope, float at, int body) {
    int i = -1;
    for (int k = 1; k + 1 < (int)rope.joint.size(); ++k)
        if (rope.knot[(size_t)k] < 0 && whole(rs, linkAt(rs, rope, (size_t)k)) &&
            (i < 0 || std::fabs(rope.along[(size_t)k] - at) < std::fabs(rope.along[(size_t)i] - at))) i = k;
    if (i < 0) return -1;
    const size_t k = (size_t)i;
    // The link becomes two, each piece's to the body, and what it carried they
    // go on carrying.
    const float l0 = rope.along[k] - rope.along[k - 1], l1 = rope.along[k + 1] - rope.along[k];
    const int old = rope.joint[k];
    Joint after = rs.joint(old);
    const RigidBody& b = rs.body(body);
    const Vec3 p = rs.body(after.a).toWorld(after.pa);
    after.accMotor = Vec3();
    after.motor = false;
    after.apart = true;
    after.chain = false;
    after.broken = false;
    Joint before = after;
    before.a = after.b;
    before.pa = after.pb;
    before.accP = -after.accP;
    before.pieceI = before.pieceL = 0.0f;               // what comes after it is no rope
    before.b = after.b = body;
    before.pb = after.pb = rotate(conjugate(b.q), p - b.x);
    give(before, rope.spec, 0.5f * l0);
    give(after, rope.spec, 0.5f * l1);
    before.place = i * 2;
    after.place = i * 2 + 1;
    rope.joint[k] = rs.addJoint(before);
    rope.knot[k] = rs.addJoint(after);
    chain(rs, rope);                                    // tied before it is untied: it stays one group
    rs.removeJoint(old);
    drawBack(rs, rope, k - 1, 1.0f, clearOf(rope.spec, l0));
    drawBack(rs, rope, k, -1.0f, clearOf(rope.spec, l1));
    chain(rs, rope);
    return i;
}

void untieRope(RigidSet& rs, Rope& rope, int knot) {
    const size_t k = (size_t)knot;
    if (knot < 1 || k + 1 >= rope.joint.size() || rope.knot[k] < 0) return;
    const float l0 = rope.along[k] - rope.along[k - 1], l1 = rope.along[k + 1] - rope.along[k];
    drawBack(rs, rope, k - 1, 1.0f, -clearOf(rope.spec, l0));
    drawBack(rs, rope, k, -1.0f, -clearOf(rope.spec, l1));
    const int jb = linkAt(rs, rope, k), ja = linkAt(rs, rope, k, true);
    const bool held = whole(rs, jb) && whole(rs, ja);
    Joint j = held ? rs.joint(ja) : Joint();
    const Joint before = held ? rs.joint(jb) : Joint();
    if (jb >= 0) rs.removeJoint(jb);
    if (ja >= 0) rs.removeJoint(ja);
    rope.joint[k] = rope.knot[k] = -1;
    if (held) {
        j.b = before.a;
        j.pb = before.pa;
        j.apart = false;
        j.chain = false;
        give(j, rope.spec, 0.5f * (l0 + l1));
        straighten(j, rope.spec, 0.5f * (l0 + l1));
        j.place = knot * 2;
        rope.joint[k] = rs.addJoint(j);
    }
    chain(rs, rope);
}

void removeRope(RigidSet& rs, Rope& rope) {
    for (size_t i = 0; i < rope.joint.size(); ++i)      // the parted ones keep their slots until told
        for (int ji : { linkAt(rs, rope, i), linkAt(rs, rope, i, true) })
            if (ji >= 0 && rs.joint(ji).broken) rs.removeJoint(ji);
    for (int b : rope.body) rs.removeBody(b);           // its joints go with it
    rope.body.clear();
    rope.joint.clear();
    rope.knot.clear();
    rope.along.clear();
}

void cutRope(RigidSet& rs, Rope& rope, float at) {
    const int n = (int)rope.body.size();
    if (n < 1) return;
    int i = n > 1 ? 1 : 0;                              // one piece: off its nearer end
    while (i + 1 < std::max(n, 2) && std::fabs(rope.along[(size_t)i + 1] - at) < std::fabs(rope.along[(size_t)i] - at)) ++i;
    const int ji = linkAt(rs, rope, (size_t)i);
    if (ji >= 0) rs.removeJoint(ji);
    rope.joint[(size_t)i] = -1;
}

float ropeTension(const RigidSet& rs, const Rope& rope) {
    float t = 0.0f;
    for (size_t i = 0; i < rope.joint.size(); ++i)
        for (int ji : { linkAt(rs, rope, i), linkAt(rs, rope, i, true) })
            if (whole(rs, ji)) t = std::max(t, rs.joint(ji).lastForce);
    return t;
}

void ropePoints(const RigidSet& rs, const Rope& rope, std::vector<Vec3>& points, std::vector<int>& starts) {
    points.clear();
    starts.clear();
    const size_t n = rope.body.size();
    auto held = [&](size_t i) { return whole(rs, linkAt(rs, rope, i)); };
    auto tied = [&](size_t i) { return rope.knot[i] >= 0; };
    // A piece's own end: past its cap at a loose end or a break.
    auto endOf = [&](size_t i, float side) {
        const RigidBody& b = rs.body(rope.body[i]);
        return b.toWorld(Vec3(0.0f, side * std::max(b.half.y + b.radius, 0.0f), 0.0f));
    };
    for (size_t i = 0; i < n; ++i) {
        const int from = linkAt(rs, rope, i, tied(i));
        if (i == 0 || !held(i) || !whole(rs, from)) {
            starts.push_back((int)points.size());
            points.push_back((i == 0 || tied(i)) && whole(rs, from) ? jointAnchorA(rs, from) : endOf(i, -1.0f));
        }
        // Where two pieces meet, half way between their two ideas of it.
        if (i + 1 == n || tied(i + 1)) points.push_back(held(i + 1) ? jointAnchorA(rs, rope.joint[i + 1]) : endOf(i, 1.0f));
        else if (held(i + 1)) points.push_back((jointAnchorA(rs, rope.joint[i + 1]) + jointAnchorB(rs, rope.joint[i + 1])) * 0.5f);
        else points.push_back(endOf(i, 1.0f));
    }
}

} // namespace pm
