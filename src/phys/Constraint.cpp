// =============================================================================
//  Constraint.cpp - joints with one free coordinate (JointAxis), a rope's
//  links solved as one, joints that give way, and the makers in Constraint.h.
//
//  Every joint of the first kind comes down to one number q - a distance, a
//  travel, an angle, the length of rope over two pulleys, the slip between two
//  gears - and to how q moves with the bodies (AxisPose). The spring, the
//  motor, the friction and the limits are then the same few lines for all.
// =============================================================================
#include "Constraint.h"
#include <algorithm>
#include <cmath>

namespace pm {

namespace {

// A joint gives way once it has been overloaded this long: one outer step,
// however many sub steps the island takes.
const float kYieldTime = 1.0f / 240.0f;
// Drift is taken out no faster than this.
const float kMaxFix = 4.0f;          // m/s, rad/s

inline Vec3 turned(const RigidBody& b, const Vec3& v) {
    return Vec3(dot(b.iiw[0], v), dot(b.iiw[1], v), dot(b.iiw[2], v));
}

inline void push(RigidBody& b, const Vec3& p, const Vec3& r) {
    if (b.invMass <= 0.0f) return;
    b.v += p * b.invMass;
    b.w += turned(b, cross(r, p));
}

// One more body in q's rate; a body that is in it twice (two wheels on one
// frame) counts as one, or the mass would come out wrong.
void addSide(AxisPose& p, int body, const Vec3& l, const Vec3& r) {
    if (body < 0) return;
    for (int i = 0; i < p.n; ++i)
        if (p.body[i] == body) { p.l[i] += l; p.r[i] += r; return; }
    p.body[p.n] = body;
    p.l[p.n] = l;
    p.r[p.n++] = r;
}

// The rate of a hinge's angle or a slider's travel, `scale` times over.
void addTurnOrTravel(AxisPose& p, const Joint& j, const JointPose& jp, float scale) {
    if (j.kind == JointKind::Slider) {
        const Vec3 u = jp.X * scale;
        addSide(p, j.a, u, cross(jp.ra, u));
        // The rail turns with b: its lever is to where a is on it now.
        addSide(p, j.b, -u, -cross(jp.rb + jp.C, u));
    } else {
        addSide(p, j.a, Vec3(), jp.T * scale);
        addSide(p, j.b, Vec3(), jp.T * -scale);
    }
}

float followed(const Joint& j, const JointPose& jp) {
    return j.kind == JointKind::Slider ? dot(jp.C, jp.X) : j.axis.q + wrapPi(jp.twist - j.axis.q);
}

inline bool winds(const Joint& j) {
    return (j.kind == JointKind::Distance || j.kind == JointKind::Pulley) && j.axis.motorMax > 0.0f;
}

} // namespace

// ------------------------------------------------------------ one coordinate --
void RigidSet::prepareAxis(int ji) {
    Joint& j = m_joints[(size_t)ji];
    JointPose& jp = m_jpose[(size_t)ji];
    AxisPose& p = m_apose[(size_t)ji];
    const RigidBody& a = m_bodies[(size_t)j.a];
    const RigidBody* b = j.b >= 0 ? &m_bodies[(size_t)j.b] : nullptr;
    p.n = 0;
    jp.hasAxis = true;
    auto from = [](const Vec3& d, Vec3& u) {
        const float len = length(d);
        u = len > 1.0e-5f ? d / len : Vec3(0, 1, 0);
        return len;
    };
    switch (j.kind) {
    case JointKind::Distance: {
        // The big numbers first: at a kilometre they are only good to 0.06 mm.
        const Vec3 d = b ? (a.x - b->x) + (jp.ra - jp.rb) + (a.owed - b->owed) : (a.x - j.pb) + jp.ra + a.owed;
        Vec3 u;
        j.axis.q = from(d, u);
        addSide(p, j.a, u, cross(jp.ra, u));
        addSide(p, j.b, -u, -cross(jp.rb, u));
        break;
    }
    case JointKind::Pulley: {
        Vec3 ua, ub;
        j.axis.q = from((a.x - j.ga) + jp.ra + a.owed, ua);
        addSide(p, j.a, ua, cross(jp.ra, ua));
        if (b) {
            j.axis.q += j.ratio * from((b->x - j.gb) + jp.rb + b->owed, ub);
            ub = ub * j.ratio;
            addSide(p, j.b, ub, cross(jp.rb, ub));
        } else j.axis.q += j.ratio * length(j.pb - j.gb);
        break;
    }
    case JointKind::Gear: {
        Joint& A = m_joints[(size_t)j.ja];
        Joint& B = m_joints[(size_t)j.jb];
        const JointPose& pA = m_jpose[(size_t)j.ja];
        const JointPose& pB = m_jpose[(size_t)j.jb];
        A.axis.q = followed(A, pA);
        B.axis.q = followed(B, pB);
        j.axis.q = A.axis.q + j.ratio * B.axis.q;
        addTurnOrTravel(p, A, pA, 1.0f);
        addTurnOrTravel(p, B, pB, j.ratio);
        break;
    }
    default:
        j.axis.q = followed(j, jp);
        addTurnOrTravel(p, j, jp, 1.0f);
        break;
    }
    p.invM = 0.0f;
    for (int i = 0; i < p.n; ++i) {
        const RigidBody& o = m_bodies[(size_t)p.body[i]];
        p.il[i] = p.l[i] * o.invMass;
        p.ir[i] = o.invMass > 0.0f ? turned(o, p.r[i]) : Vec3();
        p.invM += dot(p.l[i], p.il[i]) + dot(p.r[i], p.ir[i]);
    }
    p.invE = p.invM;
    if (j.kind == JointKind::Slider) {
        p.invE = a.invMass + (b ? b->invMass : 0.0f);
    } else if (j.kind < JointKind::Distance && jp.kOk) {
        // A door turns about its pin, not about its middle.
        Vec3 u = cross(p.ir[0], jp.ra);
        if (b) u -= cross(p.ir[1], jp.rb);
        p.invE -= dot(u, Vec3(dot(jp.k0, u), dot(jp.k1, u), dot(jp.k2, u)));
        p.invE = std::max(p.invE, 0.01f * p.invM);
    }
    if (j.kind == JointKind::Slider) {
        auto k = [&](const Vec3& u, const Vec3& v) {
            const Vec3 ra = cross(jp.ra, u);
            float m = (u.x * v.x + u.y * v.y + u.z * v.z) * a.invMass + dot(cross(jp.ra, v), turned(a, ra));
            if (b) {
                const Vec3 r = jp.rb + jp.C;
                m += dot(u, v) * b->invMass + dot(cross(r, v), turned(*b, cross(r, u)));
            }
            return m;
        };
        const float yy = k(jp.Y, jp.Y), yz = k(jp.Y, jp.Z), zz = k(jp.Z, jp.Z);
        const float det = yy * zz - yz * yz;
        const float inv = det > 0.0f ? 1.0f / det : 0.0f;
        p.cyy = zz * inv;
        p.cyz = -yz * inv;
        p.czz = yy * inv;
    }
}

void RigidSet::warmAxis(int ji) {
    Joint& j = m_joints[(size_t)ji];
    const AxisPose& p = m_apose[(size_t)ji];
    const JointAxis& x = j.axis;
    const float acc = x.accLo + x.accHi + x.accSpring + x.accMotor + x.accFriction;
    for (int i = 0; i < p.n; ++i) {
        RigidBody& o = m_bodies[(size_t)p.body[i]];
        o.v += p.il[i] * acc;
        o.w += p.ir[i] * acc;
    }
    if (j.kind == JointKind::Slider) {
        const JointPose& jp = m_jpose[(size_t)ji];
        const Vec3 P = jp.Y * j.accP.y + jp.Z * j.accP.z;
        push(m_bodies[(size_t)j.a], P, jp.ra);
        if (j.b >= 0) push(m_bodies[(size_t)j.b], -P, jp.rb + jp.C);
    }
}

void RigidSet::solveAxis(int ji, float h, bool useBias, bool first) {
    Joint& j = m_joints[(size_t)ji];
    const AxisPose& p = m_apose[(size_t)ji];
    JointAxis& x = j.axis;
    const float invH = 1.0f / h;
    // The same spring that takes up any joint's drift.
    const float omega = 2.0f * PI * std::min(jointHertz, 0.25f * invH);
    const float a1 = 2.0f * jointDamping + h * omega, a2 = h * omega * a1;
    const float biasRate = omega / a1, impulseScale = 1.0f / (1.0f + a2), massScale = a2 * impulseScale;

    auto rate = [&]() {
        float v = 0.0f;
        for (int i = 0; i < p.n; ++i) {
            const RigidBody& o = m_bodies[(size_t)p.body[i]];
            v += dot(p.l[i], o.v) + dot(p.r[i], o.w);
        }
        return v;
    };
    auto give = [&](float imp) {
        if (imp == 0.0f) return;
        for (int i = 0; i < p.n; ++i) {
            RigidBody& o = m_bodies[(size_t)p.body[i]];
            o.v += p.il[i] * imp;
            o.w += p.ir[i] * imp;
        }
    };
    auto to = [&](float& acc, float now) { give(now - acc); acc = now; };

    if (p.invM > 0.0f) {
        const float m = 1.0f / p.invM;
        // The spring: force from where it stands now, damping from the speed
        // it ends the sub step with. That order neither adds nor eats energy
        // (a fully implicit spring at 2 Hz loses 16% of it a second), but it
        // is only stable while the spring is slow against the sub step, so
        // the stiffer it gets, the more of its force looks ahead. The relax
        // pass leaves it alone: a force is not a correction.
        if (useBias && (x.k > 0.0f || x.c > 0.0f || x.hertz > 0.0f)) {
            const float w = 2.0f * PI * x.hertz;
            const float k = x.hertz > 0.0f ? w * w / p.invE : x.k;
            const float c = x.hertz > 0.0f ? 2.0f * x.zeta * w / p.invE : x.c;
            const float a = h * h * k * p.invM;
            const float ahead = a > 0.25f ? 0.5f - 0.125f / a : 0.0f;
            const float g = h * (c + ahead * h * k);
            float now = x.accSpring - (h * k * (x.q - x.rest) + g * rate() + x.accSpring) / (1.0f + g * p.invM);
            if (x.pullOnly) now = x.q > x.rest ? std::min(now, 0.0f) : 0.0f;
            to(x.accSpring, clampf(now, -x.springMax * h, x.springMax * h));
        } else if (useBias) to(x.accSpring, 0.0f);          // switched off
        float hi = x.hi;
        if (x.motorMax > 0.0f && winds(j)) {
            // The drum. `hi` is the rope that is out; it follows the load in,
            // or takes up slack, no faster than the drum turns.
            const float speed = x.speed < 0.0f && x.hi <= x.lo ? 0.0f : x.speed;
            if (first && !useBias) {
                if (speed < 0.0f) x.hi = std::max(std::max(x.hi + speed * h, std::min(x.hi, x.q)), x.lo);
                else x.hi += speed * h;
            }
            const float want = std::max((x.hi - x.q) * invH + speed, std::min(speed, 0.0f));
            to(x.accMotor, speed < 0.0f ? clampf(x.accMotor - m * (rate() - want), -x.motorMax * h, 0.0f) : 0.0f);
            hi = x.hi + std::max(speed, 0.0f) * h;
        } else if (x.motorMax > 0.0f) {
            to(x.accMotor, clampf(x.accMotor - m * (rate() - x.speed), -x.motorMax * h, x.motorMax * h));
        } else to(x.accMotor, 0.0f);
        if (x.friction > 0.0f)
            to(x.accFriction, clampf(x.accFriction - m * rate(), -x.friction * h, x.friction * h));
        else to(x.accFriction, 0.0f);

        // Limits. Short of one, it may be reached this sub step and no more;
        // past it, or held between two that are equal, the drift spring.
        auto limit = [&](float C, float sign, float& acc, bool both) {
            float bias = C * invH, ms = 1.0f, is = 0.0f;
            if (both || C <= 0.0f) {
                bias = useBias ? clampf(C * biasRate, -kMaxFix, kMaxFix) : 0.0f;
                if (useBias) { ms = massScale; is = impulseScale; }
            }
            const float old = acc * sign;
            float now = old - m * ms * (rate() * sign + bias) - is * old;
            if (!both) now = std::max(now, 0.0f);
            to(acc, now * sign);
        };
        if (x.lo == hi) {
            limit(x.q - x.lo, 1.0f, x.accLo, true);
            x.accHi = 0.0f;
        } else {
            if (x.lo > -JointAxis::kFree) limit(x.q - x.lo, 1.0f, x.accLo, false); else x.accLo = 0.0f;
            if (hi < JointAxis::kFree) limit(hi - x.q, -1.0f, x.accHi, false); else x.accHi = 0.0f;
        }

        // Strength, along q.
        const float sum = x.accLo + x.accHi + x.accSpring + x.accMotor + x.accFriction;
        const bool turns = j.kind != JointKind::Slider && j.kind < JointKind::Distance;
        if (j.breakForce > 0.0f && !turns && std::fabs(sum) > j.breakForce * h) {
            float& acc = sum > 0.0f ? x.accLo : x.accHi;
            to(acc, acc + (sum > 0.0f ? j.breakForce : -j.breakForce) * h - sum);
            j.yielding = true;
        }
        if (!useBias && j.kind >= JointKind::Distance && j.kind != JointKind::Slider) j.lastForce = std::fabs(sum) * invH;
    }

    if (j.kind == JointKind::Slider) {
        // Across the rail, both ways at once.
        const JointPose& jp = m_jpose[(size_t)ji];
        RigidBody& a = m_bodies[(size_t)j.a];
        RigidBody* b = j.b >= 0 ? &m_bodies[(size_t)j.b] : nullptr;
        const Vec3 rb = jp.rb + jp.C;
        Vec3 v = a.v + cross(a.w, jp.ra);
        if (b) v -= b->v + cross(b->w, rb);
        float vy = dot(v, jp.Y), vz = dot(v, jp.Z), ms = 1.0f, is = 0.0f;
        if (useBias) {
            vy += clampf(dot(jp.C, jp.Y) * biasRate, -kMaxFix, kMaxFix);
            vz += clampf(dot(jp.C, jp.Z) * biasRate, -kMaxFix, kMaxFix);
            ms = massScale;
            is = impulseScale;
        }
        Vec3 d(0.0f, -(p.cyy * vy + p.cyz * vz) * ms - j.accP.y * is, -(p.cyz * vy + p.czz * vz) * ms - j.accP.z * is);
        if (j.breakForce > 0.0f) d = heldTo(j.accP, d, j.breakForce * h, j.yielding);
        j.accP += d;
        const Vec3 P = jp.Y * d.y + jp.Z * d.z;
        push(a, P, jp.ra);
        if (b) push(*b, -P, rb);
    }
}

// A weld is its point and its three turns at once, all six rows: solved one
// after the other, a bracket's own weight shook its weld 8% past the load for
// the first few steps, and one that should just hold gave.
void RigidSet::solveWeld(Joint& j, const JointPose& p, RigidBody& a, RigidBody* b, float h, bool useBias) {
    if (!p.kOk) return;
    const float omega = 2.0f * PI * std::min(jointHertz, 0.25f / h);
    const float a1 = 2.0f * jointDamping + h * omega, a2 = h * omega * a1;
    const float biasRate = useBias ? omega / a1 : 0.0f, is = useBias ? 1.0f / (1.0f + a2) : 0.0f, ms = 1.0f - is;
    const Vec3 axis[3] = { p.X, p.Y, p.Z };
    // How the point moves when the joint turns the bodies about each axis (B),
    // and what the point's own rows do about it (KB).
    Vec3 B[3], KB[3];
    float S[3][3];
    for (int i = 0; i < 3; ++i) {
        const Vec3 ia = a.invMass > 0.0f ? turned(a, axis[i]) : Vec3();
        const Vec3 ib = b && b->invMass > 0.0f ? turned(*b, axis[i]) : Vec3();
        B[i] = cross(ia, p.ra) + cross(ib, p.rb);
        KB[i] = Vec3(dot(p.k0, B[i]), dot(p.k1, B[i]), dot(p.k2, B[i]));
        for (int k = 0; k <= i; ++k) S[i][k] = S[k][i] = dot(axis[k], ia + ib) - dot(B[k], KB[i]);
    }
    const Vec3 wr = a.w - (b ? b->w : Vec3());
    Vec3 vr = a.v + cross(a.w, p.ra);
    if (b) vr -= b->v + cross(b->w, p.rb);
    vr += p.C * biasRate;
    const Quat q = p.R.w < 0.0f ? Quat(-p.R.x, -p.R.y, -p.R.z, -p.R.w) : p.R;
    const Vec3 e = Vec3(q.x, q.y, q.z) * (2.0f * biasRate);       // a small turn, times two
    const Vec3 u(dot(wr, axis[0]) + e.x - dot(KB[0], vr), dot(wr, axis[1]) + e.y - dot(KB[1], vr),
                 dot(wr, axis[2]) + e.z - dot(KB[2], vr));
    const Vec3 s0(S[0][0], S[0][1], S[0][2]), s1(S[1][0], S[1][1], S[1][2]), s2(S[2][0], S[2][1], S[2][2]);
    const Vec3 c0 = cross(s1, s2), c1 = cross(s2, s0), c2 = cross(s0, s1);
    const float det = dot(s0, c0);
    // Neither side can turn: the point alone.
    const Vec3 L = det > 0.0f ? Vec3(dot(c0, u), dot(c1, u), dot(c2, u)) * (-1.0f / det) : Vec3();
    const Vec3 v2 = vr + B[0] * L.x + B[1] * L.y + B[2] * L.z;
    Vec3 dL = L * ms - j.accLock * is;
    Vec3 dP = Vec3(dot(p.k0, v2), dot(p.k1, v2), dot(p.k2, v2)) * -ms - j.accP * is;
    if (j.breakForce > 0.0f) dP = heldTo(j.accP, dP, j.breakForce * h, j.yielding);
    if (j.breakTorque > 0.0f) dL = heldTo(j.accLock, dL, j.breakTorque * h, j.yielding);
    j.accP += dP;
    j.accLock += dL;
    const Vec3 T = p.X * dL.x + p.Y * dL.y + p.Z * dL.z;
    push(a, dP, p.ra);
    if (a.invMass > 0.0f) a.w += turned(a, T);
    if (b) {
        push(*b, -dP, p.rb);
        if (b->invMass > 0.0f) b->w -= turned(*b, T);
    }
    j.lastForce = length(j.accP) / h;
    j.lastTorque = length(j.accLock) / h;
}

// Is anything here going to move on by itself, however slowly?
bool RigidSet::jointsBusy(int g) const {
    for (int ji : m_groupJoints[(size_t)g]) {
        const Joint& j = m_joints[(size_t)ji];
        if (j.broken) continue;
        const JointAxis& x = j.axis;
        const bool line = j.kind == JointKind::Distance || j.kind == JointKind::Pulley;
        // Whatever hangs on a line swings slowly: at the end of a swing of a
        // hand's breadth on ten metres it is slower than sleepSpeed for longer
        // than sleepTime, and would go to sleep out of plumb.
        if (line && x.accHi + x.accLo != 0.0f) {
            const RigidBody& a = m_bodies[(size_t)j.a];
            if (dot(a.v, a.v) > sq(0.1f * sleepSpeed)) return true;
            if (j.b >= 0 && dot(m_bodies[(size_t)j.b].v, m_bodies[(size_t)j.b].v) > sq(0.1f * sleepSpeed)) return true;
        }
        if (x.motorMax <= 0.0f && x.k <= 0.0f && x.hertz <= 0.0f) continue;
        const AxisPose& p = m_apose[(size_t)ji];
        float v = 0.0f;
        for (int i = 0; i < p.n; ++i) {
            const RigidBody& o = m_bodies[(size_t)p.body[i]];
            v += dot(p.l[i], o.v) + dot(p.r[i], o.w);
        }
        // A weak motor on something heavy is slow to start. One that cannot
        // move it at all is not busy.
        if (x.motorMax > 0.0f && v * x.speed > 0.0f && std::fabs(v) > std::min(1.0e-3f, 0.2f * std::fabs(x.speed))) return true;
        v = std::fabs(v);
        if (winds(j) && x.speed < 0.0f && x.q < x.hi - 1.0e-3f && x.hi > x.lo) return true;   // taking up slack
        if ((x.k > 0.0f || x.hertz > 0.0f) && v > 1.0e-3f && std::fabs(x.q - x.rest) > 2.0e-3f &&
            !(x.pullOnly && x.q < x.rest)) return true;
    }
    return false;
}

// Whether a piece of rope lies still is seen from where it is. Its speed says
// little: a kilometre out a float knows a place to 0.06 mm, and ten grams
// between two neighbours shake at that for ever, on the spot, at centimetres a
// second; and at the end of a slow swing it has none.
bool RigidSet::pieceRests(int ji, const RigidBody& b, float stepDt) {
    ChainPose& c = m_cpose[(size_t)ji];
    if (dot(b.x - c.was, b.x - c.was) > sq(1.0e-3f)) {
        c.was = b.x;
        c.rest = 0.0f;
    }
    c.rest += stepDt;
    return c.rest > 0.5f;
}

// ------------------------------------------------------------ a rope's links --
// A rope is a row of light bodies with something heavy on the end. Solved a
// link at a time, each pass carries the load one link further and gives most
// of it back: a hundred kilos on a rope of hundred gram links sinks for a
// second and stretches by a third. But a link shares bodies only with the one
// before it and the one after, so the equations of a whole rope are a chain
// of 3 x 3 blocks and can be solved exactly, there and back once, for less
// than two ordinary passes cost.
//
// Each link gives like the length of rope it stands for (stretchK), which is
// both true and what keeps a snatch finite. In doubles: a rope that is tight
// is all cancellation - a link pinned at one end cannot move along itself.
namespace {

struct D3 { double x, y, z; };
struct M33 { double m[9]; };

// How the point at rv of a body moves when it is pushed at rp.
void pointResponse(const RigidBody& b, const Vec3& rv, const Vec3& rp, double scale, M33& K) {
    if (b.invMass <= 0.0f) return;
    if (b.invI.x == b.invI.y && b.invI.x == b.invI.z) {     // every piece of rope: (rp x p) x rv, multiplied out
        const double i = scale * b.invI.x, v[3] = { rv.x, rv.y, rv.z }, p[3] = { rp.x, rp.y, rp.z };
        const double d = scale * b.invMass + i * (v[0] * p[0] + v[1] * p[1] + v[2] * p[2]);
        for (int r = 0; r < 3; ++r)
            for (int c = 0; c < 3; ++c) K.m[r * 3 + c] += (r == c ? d : 0.0) - i * p[r] * v[c];
        return;
    }
    const double I[9] = { b.iiw[0].x, b.iiw[0].y, b.iiw[0].z, b.iiw[1].x, b.iiw[1].y, b.iiw[1].z,
                          b.iiw[2].x, b.iiw[2].y, b.iiw[2].z };
    // [r]x as rows: r x e
    const double P[9] = { 0, -(double)rp.z, rp.y, rp.z, 0, -(double)rp.x, -(double)rp.y, rp.x, 0 };
    const double V[9] = { 0, -(double)rv.z, rv.y, rv.z, 0, -(double)rv.x, -(double)rv.y, rv.x, 0 };
    double IP[9];
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 3; ++c)
            IP[r * 3 + c] = I[r * 3] * P[c] + I[r * 3 + 1] * P[3 + c] + I[r * 3 + 2] * P[6 + c];
    // v = w x rv = -[rv] w
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 3; ++c)
            K.m[r * 3 + c] += scale * ((r == c ? (double)b.invMass : 0.0) -
                                       (V[r * 3] * IP[c] + V[r * 3 + 1] * IP[3 + c] + V[r * 3 + 2] * IP[6 + c]));
}

inline D3 symMul(const double* d, const D3& v) {
    return { d[0] * v.x + d[1] * v.y + d[2] * v.z, d[1] * v.x + d[3] * v.y + d[4] * v.z,
             d[2] * v.x + d[4] * v.y + d[5] * v.z };
}

// Which body two links in a row share, and which side of each it is.
inline int shared(const Joint& p, const Joint& q, bool& onA, bool& onB) {
    onA = p.a == q.a || p.a == q.b;
    const int s = onA ? p.a : p.b;
    onB = q.a == s;
    return s;
}

} // namespace

void RigidSet::chainJoints(const std::vector<int>& row) {
    m_chainAt.resize(std::max(m_chainAt.size(), m_bodies.size()), -1);
    for (size_t i = 0; i < row.size(); ++i) {
        Joint& j = m_joints[(size_t)row[i]];
        j.chain = true;
        j.prev = i ? row[i - 1] : -1;
        j.next = i + 1 < row.size() ? row[i + 1] : -1;
        bool onA, onB;
        if (j.next < 0) continue;
        const int body = shared(j, m_joints[(size_t)j.next], onA, onB);
        if (!ropeAfter(row[i])) { m_tiedIn[(size_t)body] = 1; continue; }
        m_chainAt[(size_t)body] = row[i];
        // A place of its own for each piece: ropes are solved side by side.
        int& grip = m_cpose[(size_t)row[i]].grip;
        if (grip < 0) { grip = (int)m_grips.size(); m_grips.emplace_back(); }
        m_grips[(size_t)grip].body = body;
        m_grips[(size_t)grip].contacts = 0;
    }
}

// Is this body tied into the middle of the rope link ji is of? The two do not
// touch: a line runs over, under and through the lanterns on it.
bool RigidSet::tiedInto(int body, int ji) const {
    if (body < 0 || !m_tiedIn[(size_t)body]) return false;
    for (ji = chainHead(ji); ji >= 0; ji = m_joints[(size_t)ji].next)
        if (m_joints[(size_t)ji].next >= 0 && !ropeAfter(ji) && m_joints[(size_t)ji].b == body) return true;
    return false;
}

// All a link needs of its pose: where it is, and how it is bent.
void RigidSet::poseLink(int ji) {
    const Joint& j = m_joints[(size_t)ji];
    JointPose& p = m_jpose[(size_t)ji];
    const RigidBody& a = m_bodies[(size_t)j.a];
    p.hasAxis = false;                                  // the number may have been another joint's
    p.ra = rotate(a.q, j.pa);
    if (j.b < 0) return;
    const RigidBody& b = m_bodies[(size_t)j.b];
    p.rb = rotate(b.q, j.pb);
    if (!j.motor) return;
    // The turn from b to a, as a vector.
    const Quat r = a.q * conjugate(b.q);
    const Vec3 x(r.x, r.y, r.z);
    const float s = length(x), c = std::fabs(r.w);
    p.X = x * ((r.w < 0.0f ? -2.0f : 2.0f) * (s > 0.1f ? std::atan2(s, c) / s : 1.0f + s * s / 6.0f));
}

// A piece turns about any axis alike, so straightening two is one equation in
// a vector. That goes for twist too: a rope free to twist rolls to and fro on
// a table without end.
void RigidSet::bendLink(int ji, float h) {
    Joint& j = m_joints[(size_t)ji];
    RigidBody& a = m_bodies[(size_t)j.a];
    RigidBody& b = m_bodies[(size_t)j.b];
    const float k = 1.0f / j.motorCompliance, g = h * (j.motorDamping + h * k);
    const float gamma = 1.0f / g, ia = a.iiw[0].x, ib = b.iiw[0].x;
    const Vec3 p = (a.w - b.w + m_jpose[(size_t)ji].X * (h * k * gamma) + j.accMotor * gamma) * (-1.0f / (ia + ib + gamma));
    j.accMotor += p;
    a.w += p * ia;
    b.w -= p * ib;
}

int RigidSet::chainHead(int ji) const {
    while (m_joints[(size_t)ji].prev >= 0) ji = m_joints[(size_t)ji].prev;
    return ji;
}

// The piece between link ji and the next, given another inertia.
void RigidSet::setPiece(int ji, float inertia) {
    const Joint& j = m_joints[(size_t)ji];
    if (!ropeAfter(ji)) return;
    bool onA, onB;
    RigidBody& b = m_bodies[(size_t)shared(j, m_joints[(size_t)j.next], onA, onB)];
    // Heavier: the spin is shared out over it, so no energy comes of this.
    if (b.invI.x * inertia > 1.0f) b.w = b.w * (1.0f / (b.invI.x * inertia));
    const float i = 1.0f / inertia;
    b.invI = Vec3(i, i, i);
    b.iiw[0] = Vec3(i, 0, 0);
    b.iiw[1] = Vec3(0, i, 0);
    b.iiw[2] = Vec3(0, 0, i);
}

// What dies away never quite gets to nothing, and a float that small costs a
// hundred times the others.
static void settle(float& x) { if (std::fabs(x) < 1.0e-8f) x = 0.0f; }
static void settle(RigidBody& b) {
    for (float* x : { &b.v.x, &b.v.y, &b.v.z, &b.w.x, &b.w.y, &b.w.z, &b.q.x, &b.q.y, &b.q.z, &b.q.w }) settle(*x);
}

// A tight rope is a string, and its shortest wave - every piece tilted the
// other way from the last - has the frequency sqrt(T l / I): 350 Hz for
// 100 kg on 12 mm rope, twice what a sub step can follow, and it shakes itself
// to bits. That wave cannot be seen, so a piece under tension is given the
// inertia that brings it back within reach, and the wave is damped. Nothing
// else feels it: how the rope swings is in where its pieces are, not in how
// they turn.
void RigidSet::steadyChain(int head, float h) {
    float L = 0.0f;
    for (int ji = head; ji >= 0; ji = m_joints[(size_t)ji].next) {
        Joint& j = m_joints[(size_t)ji];
        if (!ropeAfter(ji)) continue;
        Joint& n = m_joints[(size_t)j.next];
        const float T = std::min(length(j.accP), length(n.accP)) / h;
        bool onA, onB;
        const RigidBody& b = m_bodies[(size_t)shared(j, n, onA, onB)];
        const float is = 1.0f / b.invI.x, need = std::max(j.pieceI, T * j.pieceL * h * h);
        const float now = need > is ? need : is + (need - is) * 0.05f;     // up at once, down slowly
        if (now != is) setPiece(ji, now);
        // Damped here, with what the solve made of the speeds, and not by the
        // bending motor: that has its say before the links have theirs, and a
        // wave this short is a third of its turn further by then - late enough
        // to be driven by its brake. Taking from two neighbours part of the
        // spin between them can only take energy out.
        if (!j.apart && j.b >= 0) {
            RigidBody& a = m_bodies[(size_t)j.a];
            RigidBody& o = m_bodies[(size_t)j.b];
            const float c = h * std::sqrt(length(j.accP) / h * j.pieceL * now);
            const Vec3 p = (o.w - a.w) * (c / (1.0f + c * (a.iiw[0].x + o.iiw[0].x)));
            a.w += p * a.iiw[0].x;
            o.w -= p * o.iiw[0].x;
        }
        // The air it is dragged through sideways (a cylinder's 1.2), and its
        // strands rubbing on each other: dry, a hundredth of its weight. A
        // slack coil would go on unwinding by millimetres without that.
        RigidBody& p = m_bodies[(size_t)shared(j, n, onA, onB)];
        const float air = 0.6f * 1.2f * 2.0f * p.radius * j.pieceL * p.invMass;
        const float v = length(p.v);
        p.v = p.v * (1.0f / (1.0f + h * (0.1f / (v + 0.005f) + air * v)));
        settle(p);
        settle(j.accP.x); settle(j.accP.y); settle(j.accP.z);
        settle(j.accMotor.x); settle(j.accMotor.y); settle(j.accMotor.z);
        L += j.pieceL;
    }
    // What hangs on it, it brakes where it bends, at the knots: a moment of
    // friction times pull times its radius. A lamp stops in a minute for it,
    // a ton on a crane does not. That is against what it hangs from, which
    // may itself be on its way somewhere.
    int tail = head;
    while (m_joints[(size_t)tail].next >= 0) tail = m_joints[(size_t)tail].next;
    for (int ji = head; ji >= 0; ji = m_joints[(size_t)ji].next) {
        const Joint& j = m_joints[(size_t)ji];
        if (!j.apart || j.b < 0) continue;
        const int from = ji != head && m_joints[(size_t)head].apart ? head : tail;
        const int o = m_joints[(size_t)from].b;
        if (from == ji || !m_joints[(size_t)from].apart || o == j.b) continue;
        RigidBody& b = m_bodies[(size_t)j.b];
        const RigidBody& p = m_bodies[(size_t)j.a];
        const Vec3 v = b.v - (o >= 0 ? m_bodies[(size_t)o].v : Vec3());
        const float speed = length(v), both = b.invMass + (o >= 0 ? m_bodies[(size_t)o].invMass : 0.0f);
        if (speed > 0.0f && both > 0.0f) {
            const Vec3 off = v * (std::min(p.friction * p.radius * length(j.accP) / std::max(L, 0.25f), speed / both) / speed);
            b.v -= off * b.invMass;
            if (o >= 0) m_bodies[(size_t)o].v += off * m_bodies[(size_t)o].invMass;
        }
        settle(b);
    }
    // Its last centimetre would still take it minutes. Once nothing on the
    // rope moves faster than that, it is brought to rest.
    const float gentle = sq(1.5f * sleepSpeed), keep = 1.0f - h;
    auto each = [&](auto&& f) {
        for (int ji = head; ji >= 0; ji = m_joints[(size_t)ji].next) {
            const Joint& j = m_joints[(size_t)ji];
            for (int body : { j.a, j.b })
                if (body >= 0 && m_bodies[(size_t)body].invMass > 0.0f && !f(m_bodies[(size_t)body])) return false;
        }
        return true;
    };
    if (each([&](const RigidBody& b) { return dot(b.v, b.v) < gentle; }))
        each([&](RigidBody& b) { b.v = b.v * keep; b.w = b.w * keep; return true; });
}

namespace {

constexpr float slipStart = 1.0e-3f;        // m/s: slower than this a rope is held, not sliding

// How fast the two sides of a contact part, along whatever is asked.
Vec3 parting(const std::vector<RigidBody>& bodies, const RigidContact& c) {
    const RigidBody& a = bodies[(size_t)c.a];
    Vec3 v = a.v + cross(a.w, c.ra);
    if (c.b >= 0) v -= bodies[(size_t)c.b].v + cross(bodies[(size_t)c.b].w, c.rb);
    return v;
}
float gapOf(const std::vector<RigidBody>& bodies, const RigidContact& c) {
    return gapNow(bodies[(size_t)c.a], c.b >= 0 ? &bodies[(size_t)c.b] : nullptr, c);
}
// How far that contact is from resting: negative, it sinks.
float lifting(const std::vector<RigidBody>& bodies, const RigidContact& c, const ChainGrip& g, float h) {
    const float gap = gapOf(bodies, c);
    // The last hair is closed gently: a kilometre out it is one bit of a float.
    const float hair = 2.0e-4f;
    return dot(parting(bodies, c), c.n) + gap * g.back + std::max(gap - hair, 0.0f) * (1.0f / h - g.back) + g.give * c.lambdaN;
}
// Friction is a brake that pulls in proportion to the slide, set so that at
// the speed it does slide it pulls just the limit. Finding that speed goes
// downhill all the way, and a brake can not throw anything backwards however
// far off the guess is; choosing between "sticks" and "slides" can, and with
// ten grams between a wall and a four kilo box it did. But it gets there
// slowly, a twentieth of the way a round. So what slides `steady`, the same
// way as before, has the line laid nearly flat through the limit instead.
void brake(ChainGrip& g, int i, const RigidContact& c, const Vec3& slide, float speed, float cap, bool steady) {
    constexpr float flat = 0.1f;
    g.soft[i] = steady ? speed / (flat * cap) : speed / cap;
    g.lead[i][0] = steady ? (1.0f / flat - 1.0f) * dot(slide, c.t1) : 0.0f;
    g.lead[i][1] = steady ? (1.0f / flat - 1.0f) * dot(slide, c.t2) : 0.0f;
}
void shove(std::vector<RigidBody>& bodies, const RigidContact& c, const Vec3& p) {
    push(bodies[(size_t)c.a], p, c.ra);
    if (c.b >= 0) push(bodies[(size_t)c.b], -p, c.rb);
}

} // namespace

// A rope over an edge, forty kilos on each end. The piece on the edge weighs
// ten grams, and that is all a contact solved by itself knows about: it pushes
// ten grams out of the way, the rope pulls them back, and the rope saws into
// the edge; its friction, too, holds ten grams and not the rope. So while a
// rope is tight, what its pieces are pressed against is solved with it: each
// such contact is one more thing the piece cannot do, which only changes how
// the piece answers a push at its ends, and the chain stays a chain. Slack,
// its contacts are like any other's.
void RigidSet::layChains(const int* groups, int n, float h, std::vector<RigidContact>& contacts) {
    bool any = false;
    for (int k = 0; k < n; ++k)
        for (int ji : m_groupJoints[(size_t)groups[k]])
            if (m_joints[(size_t)ji].chain && ropeAfter(ji)) {
                ChainGrip& g = m_grips[(size_t)m_cpose[(size_t)ji].grip];
                g.contacts = g.ways = 0;
                g.pinched = g.clamped = false;
                any = true;
            }
    if (!any) {
        if (!m_grips.empty()) for (RigidContact& c : contacts) c.held = false;      // a rope parted
        return;
    }
    // Deeper than that counts as no more: held there, not pushed out for it.
    auto stay = [&](RigidContact& c, float deep) {
        c.gap0 -= std::min(gapOf(m_bodies, c) + deep, 0.0f);
    };
    // How deep a pair is, told by all its contacts together. Of a piece run
    // through by an edge or a face the one on that face is never deeper than
    // the radius, however far in the rest of it is: pushed out by that one
    // alone, against its neighbour pushed out the other side, it winds the rope
    // up to tons.
    float deepest = 0.0f;
    size_t pairEnd = 0;
    auto samePair = [](const RigidContact& p, const RigidContact& q) {
        return p.a == q.a && p.b == q.b && p.shape == q.shape && p.pieceA == q.pieceA && p.pieceB == q.pieceB && p.spent == q.spent;
    };
    for (size_t i = 0; i < contacts.size(); ++i) {
        RigidContact& c = contacts[i];
        const bool fresh = !c.held;
        c.held = false;
        if (c.spent) continue;              // found again since: it only stays to be read
        for (int body : { c.a, c.b }) {
            const int ji = body >= 0 && body < (int)m_chainAt.size() ? m_chainAt[(size_t)body] : -1;
            if (ji < 0) continue;
            if (tiedInto(c.a == body ? c.b : c.a, ji)) {
                c.lambdaN = c.jt1 = c.jt2 = 0.0f;
                c.jr = Vec3(0.0f);
                c.held = true;
                continue;
            }
            ChainGrip& g = m_grips[(size_t)m_cpose[(size_t)ji].grip];
            const Vec3 way = c.a == body ? c.n : -c.n;
            const float room = gapOf(m_bodies, c), radius = m_bodies[(size_t)body].radius;
            for (int k = 0; k < g.ways; ++k) {
                if (dot(way, g.way[k]) > -0.3f) continue;
                g.pinched = true;
                g.clamped |= room + g.room[k] < -radius;
            }
            if (g.ways < 3) { g.room[g.ways] = room; g.way[g.ways++] = way; }
            if (c.held) continue;
            // Tight: many times the piece's own weight, and pulled, not
            // propped between two things like a stick.
            const Joint& from = m_joints[(size_t)ji];
            const Joint& to = m_joints[(size_t)from.next];
            // As hard as the rope can pull it a radius in. Harder than that it
            // is the thing that breaks the rope: a chain does not give, and is
            // caught a centimetre deep between two cars all the time.
            const float hard = (from.breakForce > 0.0f ? from.breakForce : 0.05f * from.stretchK * from.pieceL) / radius;
            const float soft = h * hard * (h + 0.008f);
            g.give = 1.0f / soft;
            g.back = hard * h / soft;
            const float pull = std::min(length(from.accP), length(to.accP));
            if (pull * m_bodies[(size_t)body].invMass < 200.0f * h) continue;
            if (dot(to.accP * (to.a == body ? 1.0f : -1.0f) - from.accP * (from.a == body ? 1.0f : -1.0f),
                    rotate(m_bodies[(size_t)body].q, Vec3(0, 1, 0))) < 0.0f) continue;
            // Its middle is inside the other thing: it does not lie on that but
            // runs through it. Let it, until it is slack: pushed out it would
            // stretch the whole rope, stopped there it would hang on nothing.
            if (i >= pairEnd) {
                deepest = gapOf(m_bodies, c);
                for (pairEnd = i + 1; pairEnd < contacts.size() && samePair(c, contacts[pairEnd]); ++pairEnd)
                    deepest = std::min(deepest, gapOf(m_bodies, contacts[pairEnd]));
            }
            if (deepest < -radius) {
                c.lambdaN = c.jt1 = c.jt2 = 0.0f;
                c.jr = Vec3(0.0f);
                c.held = true;
                continue;
            }
            if (g.contacts >= 3) continue;
            // Found deeper than what presses it there explains, it comes out
            // slowly: a spring wound up by nothing would throw it.
            if (fresh) stay(c, c.lambdaN / (h * hard) + 2.0e-4f);
            const float cap = c.friction * c.lambdaN, jt = std::sqrt(c.jt1 * c.jt1 + c.jt2 * c.jt2);
            Vec3 v = parting(m_bodies, c);
            v -= c.n * dot(c.n, v);
            const float s = length(v);
            g.on[g.contacts] = c.lambdaN > 0.0f;
            g.soft[g.contacts] = g.lead[g.contacts][0] = g.lead[g.contacts][1] = 0.0f;     // it sticks
            g.stale = false;
            if (cap <= 0.0f) g.soft[g.contacts] = -1.0f;
            else if (s >= slipStart || jt >= cap)
                brake(g, g.contacts, c, v, std::max(s, slipStart), cap,
                      s > 3.0f * slipStart && jt > 0.8f * cap && dot(v, c.t1 * c.jt1 + c.t2 * c.jt2) < -0.9f * s * jt);
            g.contact[g.contacts++] = (int)i;
            c.held = true;
        }
    }
    // Pinched between two things: ten grams can not carry one ton to another,
    // and shot out from between them if they tried. Such a piece is rubbed and
    // stopped, but not pushed out, for there is nowhere to go: what pinches it
    // meets around it. Once there is no room for it, no contact can be right,
    // and it only goes along with what has it.
    for (RigidContact& c : contacts)
        for (int body : { c.a, c.b }) {
            const int ji = !c.spent && body >= 0 && body < (int)m_chainAt.size() ? m_chainAt[(size_t)body] : -1;
            if (ji < 0) continue;
            ChainGrip& g = m_grips[(size_t)m_cpose[(size_t)ji].grip];
            if (!g.pinched) continue;
            g.contacts = 0;
            c.held = g.clamped;
            if (!g.clamped) { stay(c, 0.0f); continue; }
            c.lambdaN = c.jt1 = c.jt2 = 0.0f;
            c.jr = Vec3(0.0f);
            RigidBody& b = m_bodies[(size_t)body];
            // Nearly still, it stays put: it would sink through the floor by its
            // own weight.
            Vec3 v = parting(m_bodies, c);
            const float grab = 0.3f + 0.7f * std::max(1.0f - length(v) / 0.05f, 0.0f);
            v = v * (c.a == body ? grab : -grab);
            b.w = b.w * (1.0f - grab);
            b.v -= v;
            const int o = c.a == body ? c.b : c.a;
            if (o >= 0) push(m_bodies[(size_t)o], v * (1.0f / b.invMass), c.a == body ? c.rb : c.ra);
        }
}

// The directions the piece is held along, and how they push on each other
// through it.
void RigidSet::prepareGrip(ChainGrip& g, const std::vector<RigidContact>& contacts) {
    const RigidBody& b = m_bodies[(size_t)g.body];
    g.rows = 0;
    double other[9];
    for (int i = 0; i < g.contacts; ++i) {
        const RigidContact& c = contacts[(size_t)g.contact[i]];
        const bool asA = c.a == g.body;
        const int o = asA ? c.b : c.a;
        const Vec3& r = asA ? c.ra : c.rb;
        const Vec3& ro = asA ? c.rb : c.ra;
        const int k = !g.on[i] ? 0 : g.soft[i] < 0.0f ? 1 : 3;
        for (int e = 0; e < k; ++e) {
            const Vec3& u = e == 0 ? c.n : e == 1 ? c.t1 : c.t2;
            ChainGrip::Row& w = g.row[g.rows];
            w.contact = i;
            w.way = e;
            w.d = asA ? u : -u;
            w.arm = cross(r, w.d);
            w.turn = turned(b, w.arm);
            other[g.rows] = e == 0 ? g.give : g.soft[i];
            if (o >= 0 && m_bodies[(size_t)o].invMass > 0.0f) {
                const Vec3 t = cross(ro, w.d);
                other[g.rows] += m_leaners[(size_t)o] * (m_bodies[(size_t)o].invMass + dot(t, turned(m_bodies[(size_t)o], t)));
            }
            ++g.rows;
        }
    }
    const int n = g.rows;
    double m[9][9];
    for (int i = 0; i < n; ++i) {
        for (int k = 0; k < n; ++k)
            m[i][k] = (double)b.invMass * dot(g.row[i].d, g.row[k].d) + (double)dot(g.row[i].arm, g.row[k].turn);
        // Two points on a flat floor hold it from sliding along itself twice.
        m[i][i] = 1.001 * m[i][i] + other[i];
    }
    for (int c = 0; c < n; ++c) {
        const double d = 1.0 / m[c][c];
        m[c][c] = 1.0;
        for (int k = 0; k < n; ++k) m[c][k] *= d;
        for (int r = 0; r < n; ++r) {
            if (r == c) continue;
            const double f = m[r][c];
            m[r][c] = 0.0;
            for (int k = 0; k < n; ++k) m[r][k] -= f * m[c][k];
        }
    }
    for (int r = 0; r < n; ++r)
        for (int c = 0; c < n; ++c) g.s[r * 9 + c] = m[r][c];
}

// Brings the piece to where its contacts hold it.
void RigidSet::pressGrip(ChainGrip& g, float h, std::vector<RigidContact>& contacts) {
    double miss[9];
    for (int i = 0; i < g.rows; ++i) {
        const RigidContact& c = contacts[(size_t)g.contact[g.row[i].contact]];
        const int e = g.row[i].way;
        miss[i] = e == 0 ? lifting(m_bodies, c, g, h)
                         : dot(parting(m_bodies, c), e == 1 ? c.t1 : c.t2) + g.lead[g.row[i].contact][e - 1] +
                               g.soft[g.row[i].contact] * (e == 1 ? c.jt1 : c.jt2);
    }
    for (int i = 0; i < g.rows; ++i) {
        double d = 0.0;
        for (int k = 0; k < g.rows; ++k) d -= g.s[i * 9 + k] * miss[k];
        RigidContact& c = contacts[(size_t)g.contact[g.row[i].contact]];
        const int e = g.row[i].way;
        (e == 0 ? c.lambdaN : e == 1 ? c.jt1 : c.jt2) += (float)d;
        shove(m_bodies, c, (e == 0 ? c.n : e == 1 ? c.t1 : c.t2) * (float)d);
    }
}

// What the answer says of each contact: it pulls, so it is let go; it sinks,
// so it takes hold; it slides at another speed than was thought. True if the
// rope has to be solved again.
bool RigidSet::sortGrip(ChainGrip& g, float h, std::vector<RigidContact>& contacts, int round) {
    bool changed = false;
    for (int i = 0; i < g.contacts; ++i) {
        RigidContact& c = contacts[(size_t)g.contact[i]];
        if (!g.on[i]) {
            if (round >= 4 || lifting(m_bodies, c, g, h) > -1.0e-3f) continue;
            g.on[i] = changed = true;
            continue;
        }
        if (c.lambdaN <= 0.0f) {
            shove(m_bodies, c, c.n * -c.lambdaN - c.t1 * c.jt1 - c.t2 * c.jt2);
            c.lambdaN = c.jt1 = c.jt2 = 0.0f;
            g.on[i] = false;
            g.soft[i] = -1.0f;
            changed = true;
            continue;
        }
        const float cap = c.friction * c.lambdaN;
        if (cap <= 0.0f) continue;
        Vec3 v = parting(m_bodies, c);
        v -= c.n * dot(c.n, v);
        const float s = std::max(length(v), slipStart), was = g.soft[i];
        if (was == 0.0f && c.jt1 * c.jt1 + c.jt2 * c.jt2 <= cap * cap) continue;
        const float l0 = g.lead[i][0], l1 = g.lead[i][1];
        if (l0 != 0.0f || l1 != 0.0f) {
            // Still going the way it was, more or less as fast?
            const float ls = std::sqrt(l0 * l0 + l1 * l1), old = ls / 9.0f;
            const float on = (dot(v, c.t1) * l0 + dot(v, c.t2) * l1) / ls;
            const bool steady = on > 0.5f * old && on < 2.0f * old && on > 0.9f * s;
            brake(g, i, c, v, s, cap, steady);
            if (!steady) changed = true; else g.stale = true;
            continue;
        }
        brake(g, i, c, v, s, cap, false);
        const float off = std::fabs(g.soft[i] - was);
        if (round < 3 && off > 0.3f * g.soft[i]) changed = true;
        if (off > 0.01f * g.soft[i]) g.stale = true;                // the next pass had better know
    }
    return changed;
}

void RigidSet::prepareChain(int head, float h, const std::vector<RigidContact>* contacts) {
    // How the piece at one end of a link answers there, its contacts holding.
    auto response = [&](int body, int piece, const Vec3& rv, const Vec3& rp, double scale, M33& K) {
        const RigidBody& b = m_bodies[(size_t)body];
        if (piece < 0 && contacts) scale *= m_leaners[(size_t)body];
        pointResponse(b, rv, rp, scale, K);
        if (piece < 0 || !contacts || !gripOf(piece)) return;
        const ChainGrip& g = *gripOf(piece);
        Vec3 v[9], q[9];
        for (int i = 0; i < g.rows; ++i) {
            const Vec3 x = g.row[i].d * b.invMass;
            v[i] = x + cross(g.row[i].turn, rv);
            q[i] = x + cross(g.row[i].turn, rp);
        }
        for (int i = 0; i < g.rows; ++i) {
            double held[3] = {};
            for (int k = 0; k < g.rows; ++k) {
                const double s = scale * g.s[i * 9 + k];
                held[0] += s * q[k].x;
                held[1] += s * q[k].y;
                held[2] += s * q[k].z;
            }
            for (int c = 0; c < 3; ++c) {
                K.m[c] -= v[i].x * held[c];
                K.m[3 + c] -= v[i].y * held[c];
                K.m[6 + c] -= v[i].z * held[c];
            }
        }
    };
    // A crate the rope is tied to and lies on as well, or that hangs in a loop
    // of it, is in several of these equations at once, and each would have it
    // to itself. It is shared out between them, a part of its mass to each: that
    // never answers too much, however many there are.
    auto lean = [&](int d) {
        auto on = [&](int body) {
            if (body < 0 || m_bodies[(size_t)body].invMass <= 0.0f) return;
            m_leaners[(size_t)body] = d ? m_leaners[(size_t)body] + (float)d : 0.0f;
        };
        for (int ji = head; ji >= 0; ji = m_joints[(size_t)ji].next) {
            const Joint& j = m_joints[(size_t)ji];
            if (j.prev < 0 || j.next < 0) on(j.a);
            // What is tied into the middle is one thing to the links either side.
            if ((j.prev < 0 || j.next < 0 || j.apart) && !(j.prev >= 0 && m_joints[(size_t)j.prev].apart && m_joints[(size_t)j.prev].b == j.b)) on(j.b);
            if (!gripOf(ji)) continue;
            const ChainGrip& g = *gripOf(ji);
            for (int i = 0; i < g.contacts; ++i) {
                const RigidContact& c = (*contacts)[(size_t)g.contact[i]];
                if (g.on[i]) on(c.a == g.body ? c.b : c.a);
            }
        }
    };
    if (contacts) {
        lean(1);
        for (int ji = head; ji >= 0; ji = m_joints[(size_t)ji].next)
            if (ChainGrip* g = gripOf(ji)) prepareGrip(*g, *contacts);
    }
    for (int ji = head, was = -1; ji >= 0; was = ji, ji = m_joints[(size_t)ji].next) {
        const Joint& j = m_joints[(size_t)ji];
        const JointPose& p = m_jpose[(size_t)ji];
        ChainPose& c = m_cpose[(size_t)ji];
        // Pushed together it hardly resists: a rope is no stick.
        const Vec3 in = j.apart ? -p.ra : p.rb - p.ra;
        bool pushed = dot(j.accP, in) > 0.0f;
        if (dot(j.accP, j.accP) == 0.0f) {              // new: which way is it about to be?
            const RigidBody& a = m_bodies[(size_t)j.a];
            Vec3 v = a.v + cross(a.w, p.ra);
            if (j.b >= 0) v -= m_bodies[(size_t)j.b].v + cross(m_bodies[(size_t)j.b].w, p.rb);
            pushed = dot(v, in) < 0.0f;
        }
        const double k = pushed ? j.crushK : j.stretchK, g = h * ((double)h * k + (pushed ? 0.02 * j.crushK : j.stretchC));
        c.gamma = 1.0 / g;
        c.bias = k * h / g;
        M33 K = {};
        auto pieceOf = [&](int body) {
            const int at = body >= 0 && body < (int)m_chainAt.size() ? m_chainAt[(size_t)body] : -1;
            return at == ji || (was >= 0 && at == was) ? at : -1;
        };
        const int ga = pieceOf(j.a), gb = pieceOf(j.b);
        response(j.a, ga, p.ra, p.ra, 1.0, K);
        if (j.b >= 0) response(j.b, gb, p.rb, p.rb, 1.0, K);
        for (int i = 0; i < 9; i += 4) K.m[i] += c.gamma;
        if (was >= 0) {
            const Joint& o = m_joints[(size_t)was];
            const JointPose& op = m_jpose[(size_t)was];
            ChainPose& oc = m_cpose[(size_t)was];
            bool oa, ja;
            const int s = shared(o, j, oa, ja);
            M33 E = {};
            response(s, ropeAfter(was) ? was : -1, oa ? op.ra : op.rb, ja ? p.ra : p.rb, oa == ja ? 1.0 : -1.0, E);
            for (int i = 0; i < 9; ++i) oc.e[i] = E.m[i];
            // K -= E^T D E
            for (int col = 0; col < 3; ++col) {
                const D3 de = symMul(oc.d, { E.m[col], E.m[3 + col], E.m[6 + col] });
                for (int row = 0; row < 3; ++row)
                    K.m[row * 3 + col] -= E.m[row] * de.x + E.m[3 + row] * de.y + E.m[6 + row] * de.z;
            }
        }
        const double xx = K.m[0], xy = 0.5 * (K.m[1] + K.m[3]), xz = 0.5 * (K.m[2] + K.m[6]), yy = K.m[4],
                     yz = 0.5 * (K.m[5] + K.m[7]), zz = K.m[8];
        const double cx = yy * zz - yz * yz, cy = xz * yz - xy * zz, cz = xy * yz - xz * yy;
        const double inv = 1.0 / (xx * cx + xy * cy + xz * cz);
        c.d[0] = cx * inv;
        c.d[1] = cy * inv;
        c.d[2] = cz * inv;
        c.d[3] = (xx * zz - xz * xz) * inv;
        c.d[4] = (xy * xz - xx * yz) * inv;
        c.d[5] = (xx * yy - xy * xy) * inv;
    }
    if (contacts) lean(0);
}

void RigidSet::solveChain(int head, float h, bool first, std::vector<RigidContact>* contacts) {
    // Which contacts hold is a guess until the rope is solved, and then it is
    // solved again until the guess was right: ending on an answer that leaned
    // on a contact that is not there would throw a ten gram piece with the
    // whole load.
    for (int round = 0;; ++round) {
        bool any = false, stale = first || round;
        for (int ji = head; contacts && ji >= 0; ji = m_joints[(size_t)ji].next)
            if (ChainGrip* g = gripOf(ji)) {
                stale |= g->stale;
                g->stale = false;
                any = true;
            }
        if (stale) prepareChain(head, h, contacts);
        else if (holds(head)) break;
        for (int ji = head; any && ji >= 0; ji = m_joints[(size_t)ji].next)
            if (ChainGrip* g = gripOf(ji)) pressGrip(*g, h, *contacts);
        sweepChain(head);
        if (!any) break;
        for (int ji = head; ji >= 0; ji = m_joints[(size_t)ji].next)
            if (ChainGrip* g = gripOf(ji)) pressGrip(*g, h, *contacts);
        bool changed = false;
        for (int ji = head; ji >= 0; ji = m_joints[(size_t)ji].next)
            if (ChainGrip* g = gripOf(ji)) changed |= sortGrip(*g, h, *contacts, round);
        if (!changed) break;
    }
    // It parts at its most loaded link, now: the rope's own give has already
    // spread a snatch out. The two pieces go on without it. Only what is
    // pulled parts, and not where it is pinched: how hard two cars press on it
    // from both sides is not how hard it is pulled.
    auto spared = [&](int ji) {
        const Joint& j = m_joints[(size_t)ji];
        const JointPose& p = m_jpose[(size_t)ji];
        auto pinched = [&](int at) { return at >= 0 && ropeAfter(at) && m_grips[(size_t)m_cpose[(size_t)at].grip].pinched; };
        return dot(j.accP, j.apart ? -p.ra : p.rb - p.ra) > 0.0f || pinched(ji) || pinched(j.prev);
    };
    int weak = -1;
    float worst = 1.0f;
    for (int ji = head; ji >= 0; ji = m_joints[(size_t)ji].next) {
        Joint& j = m_joints[(size_t)ji];
        j.lastForce = length(j.accP) / h;
        if (j.breakForce > 0.0f && j.lastForce > worst * j.breakForce && !spared(ji)) { worst = j.lastForce / j.breakForce; weak = ji; }
    }
    if (weak < 0) return;
    Joint& j = m_joints[(size_t)weak];
    const JointPose& p = m_jpose[(size_t)weak];
    const int rest = j.next, before = j.prev;
    push(m_bodies[(size_t)j.a], -j.accP, p.ra);
    if (j.b >= 0) push(m_bodies[(size_t)j.b], j.accP, p.rb);
    jointGave(weak);
    if (before >= 0) solveChain(head, h, true, contacts);
    if (rest >= 0) solveChain(rest, h, true, contacts);
}

// Nothing has pulled at it since it was solved.
bool RigidSet::holds(int head) const {
    for (int ji = head; ji >= 0; ji = m_joints[(size_t)ji].next) {
        const Joint& j = m_joints[(size_t)ji];
        if (!j.apart || j.b < 0) continue;
        const JointPose& p = m_jpose[(size_t)ji];
        const ChainPose& c = m_cpose[(size_t)ji];
        const RigidBody& a = m_bodies[(size_t)j.a];
        const RigidBody& b = m_bodies[(size_t)j.b];
        const Vec3 v = a.v + cross(a.w, p.ra) - b.v - cross(b.w, p.rb), C = (a.x - b.x) + (p.ra - p.rb) + (a.owed - b.owed);
        const Vec3 off = v + C * (float)c.bias + j.accP * (float)c.gamma;
        if (dot(off, off) > 1.0e-8f) return false;
    }
    return true;
}

// There and back: every link's impulse at once.
void RigidSet::sweepChain(int head) {
    int tail = head;
    for (int ji = head, was = -1; ji >= 0; was = ji, ji = m_joints[(size_t)ji].next) {
        const Joint& j = m_joints[(size_t)ji];
        const JointPose& p = m_jpose[(size_t)ji];
        ChainPose& c = m_cpose[(size_t)ji];
        const RigidBody& a = m_bodies[(size_t)j.a];
        Vec3 v = a.v + cross(a.w, p.ra), C = a.x - j.pb + p.ra + a.owed;
        if (j.b >= 0) {
            const RigidBody& b = m_bodies[(size_t)j.b];
            v -= b.v + cross(b.w, p.rb);
            C = (a.x - b.x) + (p.ra - p.rb) + (a.owed - b.owed);
        }
        c.rhs[0] = -(v.x + c.bias * C.x + c.gamma * j.accP.x);
        c.rhs[1] = -(v.y + c.bias * C.y + c.gamma * j.accP.y);
        c.rhs[2] = -(v.z + c.bias * C.z + c.gamma * j.accP.z);
        if (was >= 0) {
            const ChainPose& o = m_cpose[(size_t)was];
            const D3 d = symMul(o.d, { o.rhs[0], o.rhs[1], o.rhs[2] });
            for (int i = 0; i < 3; ++i) c.rhs[i] -= o.e[i] * d.x + o.e[3 + i] * d.y + o.e[6 + i] * d.z;
        }
        tail = ji;
    }
    D3 P = { 0, 0, 0 };
    for (int ji = tail; ji >= 0; ji = m_joints[(size_t)ji].prev) {
        ChainPose& c = m_cpose[(size_t)ji];
        D3 r = { c.rhs[0], c.rhs[1], c.rhs[2] };
        if (ji != tail) {
            r.x -= c.e[0] * P.x + c.e[1] * P.y + c.e[2] * P.z;
            r.y -= c.e[3] * P.x + c.e[4] * P.y + c.e[5] * P.z;
            r.z -= c.e[6] * P.x + c.e[7] * P.y + c.e[8] * P.z;
        }
        P = symMul(c.d, r);
        c.rhs[0] = P.x; c.rhs[1] = P.y; c.rhs[2] = P.z;
    }
    for (int ji = head; ji >= 0; ji = m_joints[(size_t)ji].next) {
        Joint& j = m_joints[(size_t)ji];
        const JointPose& p = m_jpose[(size_t)ji];
        const ChainPose& c = m_cpose[(size_t)ji];
        const Vec3 d((float)c.rhs[0], (float)c.rhs[1], (float)c.rhs[2]);
        j.accP += d;
        push(m_bodies[(size_t)j.a], d, p.ra);
        if (j.b >= 0) push(m_bodies[(size_t)j.b], -d, p.rb);
    }
}

// ----------------------------------------------------------- giving way ------
void RigidSet::strain(int ji, float h) {
    Joint& j = m_joints[(size_t)ji];
    if (j.chain) return;
    j.overloaded = j.yielding ? j.overloaded + h : 0.0f;
    if (j.overloaded > kYieldTime - 0.5f * h) jointGave(ji);
}

void RigidSet::unchain(int ji) {
    Joint& j = m_joints[(size_t)ji];
    // The pieces either side of it are ordinary bodies again.
    for (int at : { ji, j.prev }) {
        if (at < 0 || !ropeAfter(at)) continue;
        bool onA, onB;
        setPiece(at, m_joints[(size_t)at].pieceI);
        m_chainAt[(size_t)shared(m_joints[(size_t)at], m_joints[(size_t)m_joints[(size_t)at].next], onA, onB)] = -1;
        m_grips[(size_t)m_cpose[(size_t)at].grip].contacts = 0;
    }
    if (j.prev >= 0) m_joints[(size_t)j.prev].next = -1;
    if (j.next >= 0) m_joints[(size_t)j.next].prev = -1;
    j.prev = j.next = -1;
}

// On whichever thread has the island: only what belongs to it is touched. The
// groups are settled afterwards, by settleJoints.
void RigidSet::jointGave(int ji) {
    Joint& j = m_joints[(size_t)ji];
    j.broken = true;
    unchain(ji);
    m_groupGave[(size_t)m_bodies[(size_t)j.a].group] = 1;
}

// Out of every list; the slot stays.
void RigidSet::dropJoint(int ji) {
    Joint& j = m_joints[(size_t)ji];
    j.broken = true;
    unchain(ji);
    std::vector<int>& list = m_groupJoints[(size_t)m_bodies[(size_t)j.a].group];
    list.erase(std::remove(list.begin(), list.end(), ji), list.end());
    if (j.apart) m_ties.erase(std::remove(m_ties.begin(), m_ties.end(), ji), m_ties.end());
    // Gears turning on it have nothing left to turn on.
    for (int t : list) {
        Joint& g = m_joints[(size_t)t];
        if (g.kind == JointKind::Gear && !g.broken && (g.ja == ji || g.jb == ji)) jointGave(t);
    }
}

// If nothing joins a to b any more, a's side becomes a group of its own. A
// rope is one group from end to end, whatever is tied into it: b = a splits a
// from whatever of its group has come away.
void RigidSet::splitAt(int a, int b) {
    if (a < 0 || b < 0) return;
    const int g = m_bodies[(size_t)a].group;
    if (!m_bodies[(size_t)a].alive || !m_bodies[(size_t)b].alive || m_bodies[(size_t)b].group != g) return;
    const std::vector<int>& joints = m_groupJoints[(size_t)g];
    std::vector<int>& side = m_side;
    side.assign(m_bodies.size(), 0);
    side[(size_t)a] = 1;
    for (bool grew = true; grew;) {
        grew = false;
        for (int ji : joints) {
            const Joint& j = m_joints[(size_t)ji];
            const bool knot = j.apart && j.chain && j.next >= 0 && !ropeAfter(ji);
            const int o = knot ? m_joints[(size_t)j.next].a : j.apart ? -1 : j.b;
            if (j.broken || o < 0 || side[(size_t)j.a] == side[(size_t)o]) continue;
            side[(size_t)j.a] = side[(size_t)o] = 1;
            grew = true;
        }
        if (a != b && side[(size_t)b]) return;
    }
    bool all = true;
    for (int i : m_groupBodies[(size_t)g]) all &= side[(size_t)i] != 0;
    if (all) return;
    const int ng = newGroup();
    m_groupGave[(size_t)ng] = m_groupGave[(size_t)g];                   // a break not told of yet
    auto move = [&](std::vector<int>& from, std::vector<int>& to, auto mine) {
        size_t keep = 0;
        for (int i : from) { if (mine(i)) to.push_back(i); else from[keep++] = i; }
        from.resize(keep);
    };
    move(m_groupBodies[(size_t)g], m_groupBodies[(size_t)ng], [&](int i) { return side[(size_t)i] != 0; });
    move(m_groupJoints[(size_t)g], m_groupJoints[(size_t)ng], [&](int i) { return side[(size_t)m_joints[(size_t)i].a] != 0; });
    for (int i : m_groupBodies[(size_t)ng]) m_bodies[(size_t)i].group = ng;
}

void RigidSet::settleJoints() {
    for (size_t g = 0; g < m_groupGave.size(); ++g) {
        if (!m_groupGave[g]) continue;
        m_groupGave[g] = 0;
        std::vector<int>& gone = m_walk;
        gone.clear();
        for (int ji : m_groupJoints[g]) if (m_joints[(size_t)ji].broken) gone.push_back(ji);
        for (int ji : gone) {
            Joint& j = m_joints[(size_t)ji];
            JointEvent e;
            e.joint = ji;
            e.a = j.a;
            e.b = j.b;
            e.user = j.user;
            e.at = m_bodies[(size_t)j.a].toWorld(j.pa);
            e.force = j.lastForce;
            e.torque = j.lastTorque;
            if (m_jointEvents.size() >= 256) m_jointEvents.erase(m_jointEvents.begin());
            m_jointEvents.push_back(e);
            dropJoint(ji);
            wakeJoint(ji);
            splitAt(j.a, j.apart ? j.a : j.b);
        }
    }
}

void RigidSet::removeJoint(int ji) {
    Joint& j = m_joints[(size_t)ji];
    if (!j.used) return;
    const bool held = !j.broken;
    if (held) wakeJoint(ji);
    dropJoint(ji);
    if (held) splitAt(j.a, j.apart ? j.a : j.b);
    j.used = false;
    m_freeJoints.push_back(ji);
}

void RigidSet::wakeJoint(int ji) {
    const Joint& j = m_joints[(size_t)ji];
    if (m_bodies[(size_t)j.a].alive) wakeGroup(m_bodies[(size_t)j.a].group);
    if (j.b >= 0 && m_bodies[(size_t)j.b].alive) wakeGroup(m_bodies[(size_t)j.b].group);
}

// A body is being removed: its joints go with it, and what it held together
// comes apart.
void RigidSet::bodyGone(int body) {
    std::vector<int>& mine = m_walk;
    mine.clear();
    for (int ji : m_groupJoints[(size_t)m_bodies[(size_t)body].group])
        if (m_joints[(size_t)ji].a == body || m_joints[(size_t)ji].b == body) mine.push_back(ji);
    for (int ji : m_ties)
        if ((m_joints[(size_t)ji].a == body || m_joints[(size_t)ji].b == body) &&
            std::find(mine.begin(), mine.end(), ji) == mine.end()) mine.push_back(ji);
    for (int ji : mine) { wakeJoint(ji); dropJoint(ji); }     // all of them, before anything is split
    int first = -1;
    for (int ji : mine) {
        const Joint& j = m_joints[(size_t)ji];
        if (!j.apart) {
            const int other = j.a == body ? j.b : j.a;
            if (first < 0) first = other;
            else splitAt(other, first);
        } else if (j.a != body) splitAt(j.a, j.a);
        m_joints[(size_t)ji].used = false;
        m_freeJoints.push_back(ji);
    }
    const int g = m_bodies[(size_t)body].group;
    if (m_groupBodies[(size_t)g].empty() && m_groupJoints[(size_t)g].empty()) m_freeGroups.push_back(g);
}

float RigidSet::jointTravel(int ji) {
    poseJoint(ji);
    return m_joints[(size_t)ji].axis.q = followed(m_joints[(size_t)ji], m_jpose[(size_t)ji]);
}

bool RigidSet::tie(int k, int& ga, int& gb) const {
    const Joint& j = m_joints[(size_t)m_ties[(size_t)k]];
    if (j.broken || j.b < 0) return false;
    ga = m_bodies[(size_t)j.a].group;
    gb = m_bodies[(size_t)j.b].group;
    return ga != gb;
}

// ----------------------------------------------------------------- makers ----
namespace {

// Anchors and frames from points in the world; X is the joint's axis.
Joint blank(const RigidSet& rs, int a, int b, JointKind kind, const Vec3& pa, const Vec3& pb, const Vec3& axis) {
    Joint j;
    j.a = a;
    j.b = b;
    j.kind = kind;
    const RigidBody& A = rs.body(a);
    j.pa = rotate(conjugate(A.q), pa - A.x);
    const Quat F = fromTo(Vec3(1, 0, 0), normalizeSafe(axis, Vec3(1, 0, 0)));
    j.fa = conjugate(A.q) * F;
    if (b >= 0) {
        const RigidBody& B = rs.body(b);
        j.pb = rotate(conjugate(B.q), pb - B.x);
        j.fb = conjugate(B.q) * F;
    } else {
        j.pb = pb;
        j.fb = F;
    }
    return j;
}

Joint line(const RigidSet& rs, int a, int b, const Vec3& pa, const Vec3& pb) {
    Joint j = blank(rs, a, b, JointKind::Distance, pa, pb, Vec3(1, 0, 0));
    j.apart = true;
    j.axis.q = length(pa - pb);
    return j;
}

} // namespace

int jointBall(RigidSet& rs, int a, int b, const Vec3& at) {
    return rs.addJoint(blank(rs, a, b, JointKind::Ball, at, at, Vec3(1, 0, 0)));
}

int jointHinge(RigidSet& rs, int a, int b, const Vec3& at, const Vec3& axis, float lo, float hi) {
    Joint j = blank(rs, a, b, JointKind::Hinge, at, at, axis);
    j.twistMin = lo;
    j.twistMax = hi;
    return rs.addJoint(j);
}

int jointSlider(RigidSet& rs, int a, int b, const Vec3& at, const Vec3& axis, float lo, float hi) {
    Joint j = blank(rs, a, b, JointKind::Slider, at, at, axis);
    j.axis.lo = std::min(lo, hi);
    j.axis.hi = std::max(lo, hi);
    return rs.addJoint(j);
}

int jointWeld(RigidSet& rs, int a, int b, const Vec3& at, float force, float torque) {
    Joint j = blank(rs, a, b, JointKind::Fixed, at, at, Vec3(1, 0, 0));
    j.breakForce = force;
    j.breakTorque = torque;
    return rs.addJoint(j);
}

int jointRope(RigidSet& rs, int a, int b, const Vec3& pa, const Vec3& pb, float len) {
    Joint j = line(rs, a, b, pa, pb);
    j.axis.hi = len > 0.0f ? len : j.axis.q;
    return rs.addJoint(j);
}

int jointRod(RigidSet& rs, int a, int b, const Vec3& pa, const Vec3& pb) {
    Joint j = line(rs, a, b, pa, pb);
    j.axis.lo = j.axis.hi = j.axis.q;
    return rs.addJoint(j);
}

int jointSpring(RigidSet& rs, int a, int b, const Vec3& pa, const Vec3& pb, float hertz, float zeta, float rest) {
    Joint j = line(rs, a, b, pa, pb);
    j.axis.hertz = hertz;
    j.axis.zeta = zeta;
    j.axis.rest = rest < 0.0f ? j.axis.q : rest;
    return rs.addJoint(j);
}

int jointSpringK(RigidSet& rs, int a, int b, const Vec3& pa, const Vec3& pb, float k, float c, float rest) {
    Joint j = line(rs, a, b, pa, pb);
    j.axis.k = k;
    j.axis.c = c;
    j.axis.rest = rest < 0.0f ? j.axis.q : rest;
    return rs.addJoint(j);
}

int jointPulley(RigidSet& rs, int a, int b, const Vec3& pa, const Vec3& pb, const Vec3& ga, const Vec3& gb, float ratio) {
    Joint j = blank(rs, a, b, JointKind::Pulley, pa, pb, Vec3(1, 0, 0));
    j.apart = true;
    j.ga = ga;
    j.gb = gb;
    j.ratio = ratio;
    j.axis.q = j.axis.hi = length(pa - ga) + ratio * length(pb - gb);
    return rs.addJoint(j);
}

int jointWinch(RigidSet& rs, int a, int b, const Vec3& pa, const Vec3& pb, float maxForce, float minLength) {
    Joint j = line(rs, a, b, pa, pb);
    j.axis.hi = j.axis.q;
    j.axis.lo = std::min(minLength, j.axis.q);
    j.axis.motorMax = maxForce;
    return rs.addJoint(j);
}

int jointGear(RigidSet& rs, int ja, int jb, float ratio, float backlash) {
    Joint j;
    j.kind = JointKind::Gear;
    j.a = rs.joint(ja).a;
    j.b = rs.joint(jb).a;
    j.ja = ja;
    j.jb = jb;
    j.ratio = ratio;
    const float q = rs.jointTravel(ja) + ratio * rs.jointTravel(jb);
    j.axis.q = q;
    j.axis.lo = q - backlash;
    j.axis.hi = q + backlash;
    return rs.addJoint(j);
}

void jointMotor(RigidSet& rs, int ji, float speed, float strength) {
    rs.joint(ji).axis.speed = speed;
    rs.joint(ji).axis.motorMax = strength;
    rs.wakeJoint(ji);
}

void jointServo(RigidSet& rs, int ji, float target, float hertz, float zeta, float strength) {
    JointAxis& x = rs.joint(ji).axis;
    x.rest = target;
    x.hertz = hertz;
    x.zeta = zeta;
    x.springMax = strength;
    rs.wakeJoint(ji);
}

void jointFriction(RigidSet& rs, int ji, float friction) {
    rs.joint(ji).axis.friction = friction;
    rs.wakeJoint(ji);
}

Vec3 jointAnchorA(const RigidSet& rs, int ji) { return rs.body(rs.joint(ji).a).toWorld(rs.joint(ji).pa); }

Vec3 jointAnchorB(const RigidSet& rs, int ji) {
    const Joint& j = rs.joint(ji);
    return j.b >= 0 ? rs.body(j.b).toWorld(j.pb) : j.pb;
}

} // namespace pm
