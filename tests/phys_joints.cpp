// =============================================================================
//  phys_joints.cpp - do ropes, springs, sliders, doors, pulleys, winches,
//  gears and welds do what a textbook says?
//
//  Each check prints the number it judged next to the formula's answer:
//
//    * a ball on a rope and on a rod swings with the period of a pendulum of
//      its length and amplitude, and never gains energy;
//    * a mass on a spring bobs at sqrt(k / m), two on one at sqrt(k / mu), for
//      a minute without losing the swing; damping takes off what it should;
//    * a slider against friction F gathers speed at g - F / m, or stands; its
//      motor and its stops are as strong as they say;
//    * a door's motor turns it at M / I, its friction leaves it where it is, a
//      door closer shuts it, a servo sags by the torque it lacks;
//    * Atwood's machine falls at g (m1 - m2) / (m1 + m2), and at the right
//      rate through a 2:1 purchase;
//    * a winch lifts at its speed, holds what it cannot lift, lowers it again;
//    * a gear pair turns in its ratio and carries the torque, a rack its load;
//    * a weld gives at its force and at its torque, and what it held becomes
//      two things that hit each other and sleep by themselves;
//    * the same a kilometre from the origin.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\phys_joints.cpp
//       src\phys\Static.cpp src\phys\Soft.cpp src\phys\Rigid.cpp src\phys\Collide.cpp
//       src\phys\Constraint.cpp src\phys\Rope.cpp src\phys\PhysMaterial.cpp
//       src\phys\World.cpp src\phys\Jobs.cpp
//       /Fobuild\tobj\ /Fe:build\phys_joints.exe
// =============================================================================
#include "phys_joints.h"

using namespace pm;

static const float G = 9.81f;
static const Vec3 kNear(0, 0, 0), kFar(1000.0f, 0.0f, -1000.0f);

// ---------------------------------------------------------------- pendulum --
static void testPendulum(const Vec3& o, float tolT) {
    for (int rod = 0; rod < 2; ++rod) {
        Lab lab(false);
        lab.awake();
        const float L = 2.0f, amp = 0.5f;         // 29 degrees
        const Vec3 top = o + Vec3(0, 10, 0);
        const int b = lab.rs.addBody(ballBody(top + Vec3(L * std::sin(amp), -L * std::cos(amp), 0), 0.05f, 5.0f));
        if (rod) jointRod(lab.rs, b, -1, lab.rs.body(b).x, top);
        else jointRope(lab.rs, b, -1, lab.rs.body(b).x, top);
        Period p(top.x);
        const double e0 = lab.energy(), scale = 5.0 * G * L * (1.0 - std::cos(amp));
        double last = e0, top_ = e0, gap = 0.0;
        lab.run(20.0f, [&](float t) {
            p.add(t, lab.dt, lab.rs.body(b).x.x);
            last = lab.energy();
            top_ = std::max(top_, last);
            gap = std::max(gap, (double)std::fabs(length(lab.rs.body(b).x - top) - L));
        });
        // the amplitude's correction to 2 pi sqrt(L / g), to the fourth power
        const double want = 2.0 * PI * std::sqrt(L / G) * (1.0 + amp * amp / 16.0 + 11.0 * std::pow(amp, 4) / 3072.0);
        near_(p.period(), want, tolT, rod ? "on a rod, period s" : "on a rope, period s");
        check((top_ - e0) / scale < 2.0e-3, "  most energy it ever had over what it began with, share", (top_ - e0) / scale);
        const double lost = (e0 - last) / scale / 20.0;
        check(lost < 0.01, "  energy lost a second, share", lost);
        check(gap < 2.0e-3, "  furthest from its length, m", gap);
    }
}

// A rope is no rod: slack, it does nothing, then it catches.
static void testSlack() {
    Lab lab(false);
    const int b = lab.rs.addBody(ballBody(Vec3(0, 9.5f, 0), 0.05f, 5.0f));
    const int j = jointRope(lab.rs, b, -1, lab.rs.body(b).x, Vec3(0, 10, 0), 2.0f);
    const float fall = std::sqrt(2.0f * 1.5f / G);
    double lowest = 1e9, pull = 0.0;
    lab.run(fall - 0.01f, [&](float) { pull = std::max(pull, (double)lab.rs.joint(j).lastForce); });
    const float v = -lab.rs.body(b).v.y;
    lab.run(3.0f, [&](float) { lowest = std::min(lowest, (double)lab.rs.body(b).x.y); });
    near_(v, G * (fall - 0.01f), 0.01, "slack rope: free fall, m/s just before it is taut");
    check(pull == 0.0, "  and no pull in it, N", pull);
    check(lowest > 8.0 - 0.005, "  lowest point under 8 m of a 2 m rope, m", 8.0 - lowest);
    near_(lab.rs.joint(j).lastForce, 5.0 * G, 0.001, "  then it carries the weight, N");
    check(!lab.rs.body(b).awake, "  and sleeps", 0.0);
}

// ----------------------------------------------------------------- springs --
static void testSpring(const Vec3& o, float tol) {
    {
        Lab lab(false);
        lab.awake();
        const float m = 4.0f, k = 640.0f, top = 10.0f;       // 2.013 Hz
        const float eq = top - 1.0f - m * G / k;
        const int b = lab.rs.addBody(ballBody(o + Vec3(0, eq - 0.1f, 0), 0.05f, m));
        jointSpringK(lab.rs, b, -1, lab.rs.body(b).x, o + Vec3(0, top, 0), k, 0.0f, 1.0f);
        Period p(eq);
        double hi = -1e9;
        lab.run(60.0f, [&](float t) {
            p.add(t, lab.dt, lab.rs.body(b).x.y);
            if (t > 59.0f) hi = std::max(hi, (double)lab.rs.body(b).x.y - eq);
        });
        near_(1.0 / p.period(), std::sqrt(k / m) / (2.0 * PI), tol, "4 kg on 640 N/m, Hz");
        near_(hi, 0.1, std::max(tol, 0.01f), "  its 10 cm swing a minute later, m");
    }
    {
        // Two bodies in free fall on one spring: only the reduced mass counts.
        Lab lab(false);
        lab.awake();
        lab.pw.gravity = Vec3();
        const float m1 = 3.0f, m2 = 6.0f, k = 1000.0f;
        const int a = lab.rs.addBody(ballBody(o + Vec3(0, 5, 0), 0.05f, m1));
        const int b = lab.rs.addBody(ballBody(o + Vec3(1.1f, 5, 0), 0.05f, m2));
        jointSpringK(lab.rs, a, b, lab.rs.body(a).x, lab.rs.body(b).x, k, 0.0f, 1.0f);
        Period p(1.0f);
        lab.run(20.0f, [&](float t) { p.add(t, lab.dt, length(lab.rs.body(a).x - lab.rs.body(b).x)); });
        near_(1.0 / p.period(), std::sqrt(k * (m1 + m2) / (m1 * m2)) / (2.0 * PI), tol, "3 kg and 6 kg on 1000 N/m, Hz");
    }
    {
        // By frequency, damping ratio 0.1: each swing e^(-2 pi z / sqrt(1 - z^2)) of the last.
        Lab lab(false);
        lab.awake();
        lab.pw.gravity = Vec3();
        const int b = lab.rs.addBody(ballBody(o + Vec3(0, 8.8f, 0), 0.05f, 7.0f));
        jointSpring(lab.rs, b, -1, lab.rs.body(b).x, o + Vec3(0, 10, 0), 1.5f, 0.1f, 1.0f);
        std::vector<float> peaks;
        float a0 = 0.0f, a1 = 0.0f;
        lab.run(4.0f, [&](float) {
            const float a2 = 9.0f - lab.rs.body(b).x.y;
            if (a1 > a0 && a1 >= a2 && a1 > 0.0f) peaks.push_back(a1);
            a0 = a1;
            a1 = a2;
        });
        const double z = 0.1, want = std::exp(-2.0 * PI * z / std::sqrt(1.0 - z * z));
        near_(peaks.size() > 3 ? std::pow(peaks[3] / peaks[0], 1.0 / 3.0) : 0.0, want, 0.02, "1.5 Hz, damping 0.1: a swing over the one before");
    }
    {
        // A stiff one: 40 kg on 4 MN/m would be 50 Hz; it must stand, not ring.
        Lab lab(false);
        const int b = lab.rs.addBody(ballBody(o + Vec3(0, 9, 0), 0.05f, 40.0f));
        const int j = jointSpringK(lab.rs, b, -1, lab.rs.body(b).x, o + Vec3(0, 10, 0), 4.0e6f, 4.0e3f, 1.0f);
        lab.run(4.0f);
        near_(lab.rs.joint(j).lastForce, 40.0 * G, 0.01, "40 kg on 4 MN/m stands, N");
        check(!lab.rs.body(b).awake, "  and sleeps", (double)length(lab.rs.body(b).v));
    }
}

// ----------------------------------------------------------------- sliders --
static void testSlider(const Vec3& o, float tol) {
    // Down a vertical rail against dry friction.
    for (float f : { 30.0f, 120.0f }) {
        Lab lab(false);
        lab.awake();
        const float m = 10.0f;
        const int b = lab.rs.addBody(boxBody(o + Vec3(0, 20, 0), Vec3(0.2f), m));
        const int j = jointSlider(lab.rs, b, -1, lab.rs.body(b).x, Vec3(0, 1, 0));
        jointFriction(lab.rs, j, f);
        lab.run(1.0f);
        const float v = -lab.rs.body(b).v.y, d = o.y + 20.0f - lab.rs.body(b).x.y;
        if (f < m * G) {
            near_(v, G - f / m, tol, "10 kg down a rail with 30 N of friction, m/s after 1 s");
            near_(d, 0.5 * (G - f / m), std::max(0.01f, tol), "  and how far, m");
        } else {
            check(d < 1.0e-3f, "with 120 N it stays, m in 1 s", d);
        }
    }
    {
        // Loaded off centre, on a slanted rail, into its stop and against it.
        Lab lab(false);
        const Vec3 ax = normalize(Vec3(1, -1, 0.3f));
        const int b = lab.rs.addBody(boxBody(o + Vec3(0, 20, 0), Vec3(0.6f, 0.1f, 0.2f), 30.0f));
        const int j = jointSlider(lab.rs, b, -1, lab.rs.body(b).x + Vec3(0.5f, 0.1f, 0), ax, 0.0f, 1.0f);
        double over = 0.0, off = 0.0, turn = 0.0;
        lab.run(4.0f, [&](float) {
            const Joint& s = lab.rs.joint(j);
            const Vec3 d = jointAnchorA(lab.rs, j) - s.pb;
            over = std::max(over, (double)dot(d, ax) - 1.0);
            off = std::max(off, (double)length(d - ax * dot(d, ax)));
            const Quat q = lab.rs.body(b).q;
            turn = std::max(turn, 2.0 * std::sqrt((double)(q.x * q.x + q.y * q.y + q.z * q.z)) * RAD2DEG);
        });
        check(over < 2.0e-3, "a 30 kg plank on a slant, held by one end: past its stop, m", over);
        check(off < 2.0e-3, "  off the rail, m", off);
        check(turn < 0.1, "  turned on it, degrees", turn);
        check(!lab.rs.body(b).awake, "  and sleeps at the stop", 0.0);
    }
    {
        // A lift: 200 kg at 1 m/s with 2500 N to do it; then 2500 N is not enough.
        Lab lab(false);
        const int b = lab.rs.addBody(boxBody(o + Vec3(0, 5, 0), Vec3(0.5f), 200.0f));
        const int j = jointSlider(lab.rs, b, -1, lab.rs.body(b).x, Vec3(0, 1, 0), -5.0f, 3.0f);
        jointMotor(lab.rs, j, 1.0f, 2500.0f);
        const float a = 2500.0f / 200.0f - G;
        lab.run(0.2f);
        near_(lab.rs.body(b).v.y, a * 0.2f, 0.02, "a lift motor short of its speed: (F - m g) / m, m/s after 0.2 s");
        lab.run(1.3f);
        near_(lab.rs.body(b).v.y, 1.0, 0.005, "  up to speed, m/s");
        lab.run(4.0f);
        near_(lab.rs.body(b).x.y - 5.0f, 3.0, 0.002, "  against its top stop, m");
        check(!lab.rs.body(b).awake, "  and sleeps there with the motor on", 0.0);
        jointMotor(lab.rs, j, 0.2f, 1500.0f);
        lab.run(0.5f);
        near_(-lab.rs.body(b).v.y, (G - 1500.0f / 200.0f) * 0.5f, 0.02, "  a motor too weak gives way: g - F / m, m/s after 0.5 s");
    }
    {
        // A slow one must not be put to sleep half way: 3 cm/s for 3 s.
        Lab lab(false);
        const int b = lab.rs.addBody(boxBody(o + Vec3(0, 5, 0), Vec3(0.5f), 200.0f));
        const int j = jointSlider(lab.rs, b, -1, lab.rs.body(b).x, Vec3(0, 1, 0), 0.0f, 0.09f);
        jointMotor(lab.rs, j, 0.03f, 5000.0f);
        lab.run(5.0f);
        near_(lab.rs.joint(j).axis.q, 0.09, 0.02, "a gate at 3 cm/s gets there, m");
        check(!lab.rs.body(b).awake, "  and then sleeps", 0.0);
    }
}

// ------------------------------------------------------------------- doors --
struct Door { int body, joint; float I; };
static Door makeDoor(Lab& lab, const Vec3& o, float m = 25.0f, float w = 0.9f) {
    Door d;
    d.body = lab.rs.addBody(boxBody(o + Vec3(0.5f * w, 1.0f, 0), Vec3(0.5f * w, 1.0f, 0.02f), m));
    d.joint = jointHinge(lab.rs, d.body, -1, o + Vec3(0, 1.0f, 0), Vec3(0, 1, 0), -1.9f, 1.9f);
    d.I = m * (w * w / 3.0f + 0.04f * 0.04f / 12.0f);
    return d;
}

static void testDoor(const Vec3& o, float tol) {
    {
        Lab lab(false);
        lab.awake();
        const Door d = makeDoor(lab, o);
        jointMotor(lab.rs, d.joint, 2.0f, 5.0f);
        lab.run(0.5f);
        near_(lab.rs.body(d.body).w.y, 5.0 / d.I * 0.5, tol, "a door's motor, 5 N m: rad/s after 0.5 s = M / I t");
        lab.run(3.0f);
        jointMotor(lab.rs, d.joint, 0.0f, 0.0f);
    }
    {
        // Pushed and let go: friction T stops it after I w^2 / 2 T, and there it stays.
        Lab lab(false);
        const Door d = makeDoor(lab, o);
        const float T = 3.0f, w0 = 1.2f;
        jointFriction(lab.rs, d.joint, T);
        lab.rs.body(d.body).w = Vec3(0, w0, 0);
        lab.rs.body(d.body).v = Vec3(0, 0, -w0 * 0.45f);
        lab.run(4.0f);
        const float q = lab.rs.joint(d.joint).axis.q;
        near_(q, d.I * w0 * w0 / (2.0f * T), tol, "let go, 3 N m of friction: turns I w^2 / 2 T, rad");
        check(!lab.rs.body(d.body).awake, "  and sleeps, open", q);
        lab.rs.applyImpulse(d.body, Vec3(0, 0, -0.005f), lab.rs.body(d.body).x);
        lab.run(2.0f);
        check(std::fabs(lab.rs.joint(d.joint).axis.q - q) < 2.0e-4f, "  a breath on it does not move it, rad", lab.rs.joint(d.joint).axis.q - q);
    }
    {
        // A closer: opened to 80 degrees and let go, shut within half a degree.
        Lab lab(false);
        const Door d = makeDoor(lab, o);
        jointServo(lab.rs, d.joint, 0.0f, 0.25f, 1.2f, 40.0f);
        RigidBody& b = lab.rs.body(d.body);
        const float open = 80.0f * DEG2RAD;
        b.q = Quat::rotY(open);
        b.x = o + rotate(b.q, Vec3(0.45f, 0, 0)) + Vec3(0, 1, 0);
        float shut = -1.0f, under = 0.0f;
        lab.run(12.0f, [&](float t) {
            const float q = lab.rs.joint(d.joint).axis.q;
            under = std::min(under, q);
            if (shut < 0.0f && q < 0.5f * DEG2RAD) shut = t;
        });
        check(shut > 1.0f && shut < 8.0f, "a closer from 80 degrees: shut after, s", shut);
        check(under > -0.2f * DEG2RAD, "  without swinging through, degrees", under * RAD2DEG);
        check(!b.awake && std::fabs(lab.rs.joint(d.joint).axis.q) < 0.5f * DEG2RAD, "  and sleeps shut, degrees", lab.rs.joint(d.joint).axis.q * RAD2DEG);
    }
    {
        // A boom held level by a servo: it sags by what the spring lacks, and
        // past its strength it drops.
        for (float strength : { 400.0f, 150.0f }) {
            Lab lab(false);
            const float m = 20.0f, L = 2.0f;
            const int b = lab.rs.addBody(boxBody(o + Vec3(0.5f * L, 5, 0), Vec3(0.5f * L, 0.05f, 0.05f), m));
            const int j = jointHinge(lab.rs, b, -1, o + Vec3(0, 5, 0), Vec3(0, 0, 1));
            JointAxis& x = lab.rs.joint(j).axis;
            x.k = 4000.0f;
            x.c = 400.0f;
            x.springMax = strength;
            float low = 0.0f;
            lab.run(3.0f, [&](float) { low = std::min(low, x.q); });
            if (strength > 200.0f) {
                double q = -m * G * 0.5 * L / x.k;                 // k q = -m g L/2 cos q
                for (int i = 0; i < 20; ++i) q = -m * G * 0.5 * L * std::cos(q) / x.k;
                near_(x.q, q, 0.01, "a boom on a servo of 4000 N m/rad sags, rad");
            } else {
                // M q = m g L/2 sin q where it comes to a stop
                double q = 1.0;
                for (int i = 0; i < 60; ++i) q = m * G * 0.5 * L * std::sin(q) / strength;
                near_(-low, q, 0.01, "  with 150 N m against 196 it drops to, rad");
            }
        }
    }
    {
        // Past a full turn: a hand wheel with 1.5 turns between its stops.
        Lab lab(false);
        const int b = lab.rs.addBody(boxBody(o + Vec3(0, 5, 0), Vec3(0.3f, 0.3f, 0.05f), 5.0f));
        const int j = jointHinge(lab.rs, b, -1, o + Vec3(0, 5, 0), Vec3(0, 0, 1));
        lab.rs.joint(j).axis.lo = -3.0f * PI;
        lab.rs.joint(j).axis.hi = 3.0f * PI;
        jointMotor(lab.rs, j, 6.0f, 20.0f);
        lab.run(3.0f);
        near_(lab.rs.joint(j).axis.q, 3.0 * PI, 0.001, "a wheel that stops after a turn and a half, rad");
    }
}

// ------------------------------------------------------------------ pulley --
static void testPulley(const Vec3& o, float tol) {
    {
        Lab lab(false);
        lab.awake();
        const float m1 = 12.0f, m2 = 8.0f;
        const int a = lab.rs.addBody(boxBody(o + Vec3(-1, 10, 0), Vec3(0.15f), m1));
        const int b = lab.rs.addBody(boxBody(o + Vec3(1, 5, 0), Vec3(0.15f), m2));
        const int j = jointPulley(lab.rs, a, b, o + Vec3(-1, 10.15f, 0), o + Vec3(1, 5.15f, 0), o + Vec3(-1, 15, 0), o + Vec3(1, 15, 0));
        const double len = lab.rs.joint(j).axis.q;
        double stretch = 0.0;
        lab.run(1.5f, [&](float) { stretch = std::max(stretch, std::fabs((double)lab.rs.joint(j).axis.q - len)); });
        const double acc = G * (m1 - m2) / (m1 + m2);
        near_(-lab.rs.body(a).v.y, acc * 1.5, tol, "Atwood 12 : 8 kg, m/s after 1.5 s = g (m1-m2)/(m1+m2) t");
        near_(lab.rs.joint(j).lastForce, 2.0 * m1 * m2 / (m1 + m2) * G, 0.005, "  the rope's tension, N");
        check(stretch < 1.0e-3, "  rope longer or shorter by, m", stretch);
    }
    {
        // b hangs in a bight: it takes twice the pull and moves half as far.
        Lab lab(false);
        lab.awake();
        const float m1 = 10.0f, m2 = 30.0f;
        const int a = lab.rs.addBody(boxBody(o + Vec3(-1, 10, 0), Vec3(0.15f), m1));
        const int b = lab.rs.addBody(boxBody(o + Vec3(1, 5, 0), Vec3(0.15f), m2));
        jointPulley(lab.rs, a, b, o + Vec3(-1, 10.15f, 0), o + Vec3(1, 5.15f, 0), o + Vec3(-1, 15, 0), o + Vec3(1, 15, 0), 2.0f);
        lab.run(1.0f);
        const double acc = G * (m2 - 2.0 * m1) / (2.0 * m1 + 0.5 * m2);
        near_(lab.rs.body(a).v.y, acc, tol, "2:1 purchase, 10 kg against 30: m/s after 1 s");
        near_(-lab.rs.body(b).v.y, 0.5 * acc, tol, "  and the heavy side half that");
    }
    {
        // Set down, it goes slack; the light side drops only as far as the rope lets it.
        Lab lab(true);
        const int a = lab.rs.addBody(boxBody(Vec3(-1, 1.5f, 0), Vec3(0.15f), 12.0f));
        const int b = lab.rs.addBody(boxBody(Vec3(1, 1.0f, 0), Vec3(0.15f), 8.0f));
        jointPulley(lab.rs, a, b, Vec3(-1, 1.65f, 0), Vec3(1, 1.15f, 0), Vec3(-1, 5, 0), Vec3(1, 5, 0));
        lab.run(8.0f);
        near_(lab.rs.body(a).x.y, 0.15, 0.01, "the heavy side on the ground, m");
        near_(lab.rs.body(b).x.y, 2.35, 0.01, "  the light one hanging, m");
        check(!lab.rs.body(a).awake && !lab.rs.body(b).awake, "  both asleep", 0.0);
    }
}

// ------------------------------------------------------------------- winch --
static void testWinch(const Vec3& o, float tol) {
    Lab lab(false);
    const float m = 100.0f;
    const int b = lab.rs.addBody(boxBody(o + Vec3(0, 5, 0), Vec3(0.25f), m));
    const int j = jointWinch(lab.rs, b, -1, o + Vec3(0, 5.25f, 0), o + Vec3(0, 12, 0), 1500.0f, 1.0f);
    lab.run(1.0f);
    near_(lab.rs.body(b).x.y - o.y, 5.0, 0.001, "a winch at rest holds 100 kg, m");
    jointMotor(lab.rs, j, -0.5f, 1500.0f);
    lab.run(1.0f);
    float y0 = lab.rs.body(b).x.y;
    double worst = 0.0;
    lab.run(2.0f, [&](float) { worst = std::max(worst, std::fabs((double)lab.rs.body(b).v.y - 0.5)); });
    near_((lab.rs.body(b).x.y - y0) / 2.0f, 0.5, tol, "  winds in at 0.5 m/s, m/s");
    check(worst < 0.005, "  steadily, m/s off at worst", worst);
    near_(lab.rs.joint(j).lastForce, m * G, 0.01, "  with the weight on it, N");
    jointMotor(lab.rs, j, 0.4f, 1500.0f);
    lab.run(0.5f);
    y0 = lab.rs.body(b).x.y;
    lab.run(2.0f);
    near_((y0 - lab.rs.body(b).x.y) / 2.0f, 0.4, tol, "  lowers at 0.4 m/s, m/s");
    jointMotor(lab.rs, j, -0.5f, 800.0f);
    lab.run(0.5f);
    y0 = lab.rs.body(b).x.y;
    lab.run(2.0f);
    check(std::fabs(lab.rs.body(b).x.y - y0) < 1.0e-3f, "  800 N against 981: stands, on the brake, m", lab.rs.body(b).x.y - y0);
    check(!lab.rs.body(b).awake, "  and sleeps", 0.0);
    jointMotor(lab.rs, j, -2.0f, 1500.0f);
    lab.run(5.0f);
    near_(lab.rs.joint(j).axis.q, 1.0, 0.005, "  right up: stops with 1 m out, m");
    check(!lab.rs.body(b).awake, "  and sleeps", 0.0);
}

static void testWinchSlack() {
    // A crate on the ground and a slack rope: it winds in the slack, then drags.
    Lab lab(true);
    const float m = 50.0f, mu = 0.5f;
    const int b = lab.rs.addBody(boxBody(Vec3(0, 0.25f, 0), Vec3(0.25f), m, mu));
    const int j = jointWinch(lab.rs, b, -1, Vec3(0.25f, 0.25f, 0), Vec3(8, 0.25f, 0), 2000.0f, 1.0f);
    lab.rs.joint(j).axis.hi += 1.0f;
    jointMotor(lab.rs, j, -1.0f, 2000.0f);
    lab.run(0.95f);
    check(lab.rs.body(b).x.x < 1.0e-3f, "a metre of slack to wind in first, m", lab.rs.body(b).x.x);
    lab.run(3.0f);
    // The pull is a hand above the ground and level: the friction is mu m g.
    near_(lab.rs.joint(j).lastForce, mu * m * G, 0.03, "  then it drags 50 kg over the ground at mu m g, N");
    near_(lab.rs.body(b).v.x, 1.0, 0.01, "  at its speed, m/s");
}

// -------------------------------------------------------------------- gear --
static void testGear(const Vec3& o, float tol) {
    {
        // 20 teeth driving 60, by a motor; both discs' inertia goes through the teeth.
        Lab lab(false);
        lab.awake();
        const int a = lab.rs.addBody(boxBody(o + Vec3(0, 5, 0), Vec3(0.2f, 0.2f, 0.05f), 5.0f));
        const int b = lab.rs.addBody(boxBody(o + Vec3(0.8f, 5, 0), Vec3(0.6f, 0.6f, 0.05f), 30.0f));
        const int ja = jointHinge(lab.rs, a, -1, lab.rs.body(a).x, Vec3(0, 0, 1));
        const int jb = jointHinge(lab.rs, b, -1, lab.rs.body(b).x, Vec3(0, 0, 1));
        jointGear(lab.rs, ja, jb, 3.0f);
        jointMotor(lab.rs, ja, 1000.0f, 6.0f);
        const float Ia = 1.0f / lab.rs.body(a).invI.z, Ib = 1.0f / lab.rs.body(b).invI.z;
        lab.run(1.0f);
        near_(lab.rs.body(a).w.z, 6.0 / (Ia + Ib / 9.0), tol, "20 teeth driving 60: rad/s after 1 s = M / (Ia + Ib/9) t");
        near_(-lab.rs.body(b).w.z * 3.0, lab.rs.body(a).w.z, 0.001, "  the big one turns back a third as fast");
        jointMotor(lab.rs, ja, 40.0f, 6.0f);
        lab.run(10.0f);
        const float slip = lab.rs.joint(ja).axis.q + 3.0f * lab.rs.joint(jb).axis.q;
        check(lab.rs.joint(ja).axis.q > 300.0f, "  turned so far, rad", lab.rs.joint(ja).axis.q);
        check(std::fabs(slip) < 0.002f, "  and the teeth have not slipped, rad", slip);
    }
    {
        // A rack: a pinion of 5 cm lifts 40 kg; the hinge must see m g r.
        Lab lab(false);
        const float r = 0.05f, m = 40.0f;
        const int a = lab.rs.addBody(boxBody(o + Vec3(0, 5, 0), Vec3(0.05f, 0.05f, 0.02f), 1.0f));
        const int b = lab.rs.addBody(boxBody(o + Vec3(0.3f, 5, 0), Vec3(0.05f, 0.5f, 0.05f), m));
        const int ja = jointHinge(lab.rs, a, -1, lab.rs.body(a).x, Vec3(0, 0, 1));
        const int jb = jointSlider(lab.rs, b, -1, lab.rs.body(b).x, Vec3(0, 1, 0));
        const int g = jointGear(lab.rs, ja, jb, -1.0f / r);
        jointMotor(lab.rs, ja, 4.0f, 60.0f);
        lab.run(2.0f);
        near_(lab.rs.body(b).v.y, 4.0 * r, tol, "a rack on a 5 cm pinion at 4 rad/s, m/s");
        near_(lab.rs.joint(g).lastForce, m * G * r, 0.01, "  the torque it takes, N m");
        // The pinion's hinge goes: the rack falls, and the gear goes with it.
        lab.rs.removeJoint(ja);
        lab.run(0.5f);
        check(lab.rs.joint(g).broken, "  no pinion, no gear", 0.0);
        check(lab.rs.body(b).v.y < -4.0f, "  and the rack falls, m/s", lab.rs.body(b).v.y);
    }
}

// -------------------------------------------------------------- weld, break --
static void testBreak(const Vec3& o) {
    {
        // Loaded slowly until it lets go.
        Lab lab(false);
        const int b = lab.rs.addBody(boxBody(o + Vec3(0, 5, 0), Vec3(0.1f), 10.0f));
        const int j = jointWeld(lab.rs, b, -1, o + Vec3(0, 5.1f, 0), 500.0f);
        float load = 0.0f;
        for (int i = 0; i < 240 * 20 && !lab.rs.joint(j).broken; ++i) {
            load = 40.0f * (float)i * lab.dt;
            lab.rs.wakeJoint(j);
            lab.rs.body(b).force = Vec3(0, -load, 0);
            lab.pw.stepOnce();
        }
        near_(load + 10.0f * G, 500.0, 0.05, "a weld of 500 N, pulled harder and harder: gives at, N");
        check(lab.rs.jointEvents().size() == 1 && lab.rs.jointEvents()[0].joint == j, "  and says so once", (double)lab.rs.jointEvents().size());
        lab.run(0.5f);
        check(lab.rs.body(b).v.y < -4.0f, "  and the thing falls, m/s", lab.rs.body(b).v.y);
    }
    {
        // Bent: a bracket with a weight walked out along it.
        Lab lab(false);
        const float L = 1.0f, m = 2.0f;
        const int b = lab.rs.addBody(boxBody(o + Vec3(0.5f * L, 5, 0), Vec3(0.5f * L, 0.05f, 0.05f), m));
        const int j = jointWeld(lab.rs, b, -1, o + Vec3(0, 5, 0), 0.0f, 100.0f);
        float load = 0.0f;
        for (int i = 0; i < 240 * 20 && !lab.rs.joint(j).broken; ++i) {
            load = 20.0f * (float)i * lab.dt;
            lab.rs.wakeJoint(j);
            lab.rs.body(b).force = Vec3(0, -load, 0);
            lab.pw.stepOnce();
        }
        near_((load + m * G) * 0.5f * L, 100.0, 0.05, "a bracket's weld of 100 N m gives at, N m");
    }
    for (int k = 0; k < 2; ++k) {
        // The same at the end of a rope's one row and across a rail.
        Lab lab(false);
        const int b = lab.rs.addBody(boxBody(o + Vec3(0, 5, 0), Vec3(0.1f), 10.0f));
        const int j = k ? jointSlider(lab.rs, b, -1, lab.rs.body(b).x, Vec3(1, 0, 0))
                        : jointRope(lab.rs, b, -1, lab.rs.body(b).x, o + Vec3(0, 7, 0));
        lab.rs.joint(j).breakForce = 300.0f;
        float load = 0.0f;
        for (int i = 0; i < 240 * 20 && !lab.rs.joint(j).broken; ++i) {
            load = 40.0f * (float)i * lab.dt;
            lab.rs.wakeJoint(j);
            lab.rs.body(b).force = Vec3(0, -load, 0);
            lab.pw.stepOnce();
        }
        near_(load + 10.0f * G, 300.0, 0.05, k ? "a rail of 300 N, across it: gives at, N" : "a rope of 300 N parts at, N");
    }
    {
        // Just under its strength it holds for as long as you like.
        Lab lab(false);
        lab.awake();
        const int b = lab.rs.addBody(boxBody(o + Vec3(0.4f, 5, 0), Vec3(0.5f, 0.05f, 0.05f), 10.0f));
        const int j = jointWeld(lab.rs, b, -1, o + Vec3(-0.1f, 5, 0), 10.0f * G * 1.05f, 10.0f * G * 0.5f * 1.05f);
        lab.run(10.0f);
        check(!lab.rs.joint(j).broken, "a weld 5% stronger than it needs holds, N", lab.rs.joint(j).lastForce);
        near_(lab.rs.joint(j).lastTorque, 10.0 * G * 0.5, 0.01, "  its torque, N m");
    }
}

// A ram through a fence board: what a weld cannot take, it does not take.
static void testBreakBlow() {
    double left[3];
    const int subs[3] = { 4, 8, 16 };
    for (int k = 0; k < 3; ++k) {
        Lab lab(false);
        lab.pw.gravity = Vec3();
        lab.pw.rigidSubsteps = subs[k];
        const int board = lab.rs.addBody(boxBody(Vec3(0, 5, 0), Vec3(0.5f, 0.5f, 0.02f), 6.0f));
        const int j = jointWeld(lab.rs, board, -1, Vec3(0, 5, 0), 4000.0f, 400.0f);
        const int ram = lab.rs.addBody(boxBody(Vec3(0, 5, -0.6f), Vec3(0.3f, 0.3f, 0.5f), 1000.0f));
        lab.rs.body(ram).v = Vec3(0, 0, 10.0f);
        lab.run(0.5f);
        left[k] = lab.rs.body(ram).v.z;
        if (!k) {
            check(lab.rs.joint(j).broken, "a tonne at 10 m/s through a 6 kg board on a 4 kN weld: gives", 0.0);
            // Moving the board along takes 6 * 10 N s, the weld 4 kN for the time it held.
            check(left[k] > 9.8 && left[k] < 9.96, "  and the tonne hardly notices, m/s after", left[k]);
        }
    }
    check(std::fabs(left[2] - left[0]) < 0.02, "  the same at 16 sub steps as at 4, m/s apart", left[2] - left[0]);
}

static void testPieces() {
    // Four planks welded in a row on the ground, the middle weld cut: two
    // things, that sleep apart and hit each other.
    Lab lab(true);
    int b[4], j[3];
    for (int i = 0; i < 4; ++i) b[i] = lab.rs.addBody(boxBody(Vec3(0.5f * (float)i, 0.05f, 0), Vec3(0.25f, 0.05f, 0.1f), 5.0f));
    for (int i = 0; i < 3; ++i) j[i] = jointWeld(lab.rs, b[i + 1], b[i], Vec3(0.5f * (float)i + 0.25f, 0.05f, 0));
    lab.run(2.0f);
    check(!lab.rs.body(b[0]).awake && lab.rs.body(b[0]).group == lab.rs.body(b[3]).group, "four planks welded in a row sleep as one", 0.0);
    lab.rs.removeJoint(j[1]);
    check(lab.rs.body(b[1]).group == lab.rs.body(b[0]).group && lab.rs.body(b[2]).group == lab.rs.body(b[3]).group &&
          lab.rs.body(b[1]).group != lab.rs.body(b[2]).group, "the middle weld cut: two and two", 0.0);
    check(lab.rs.groupJoints(lab.rs.body(b[0]).group).size() == 1 && lab.rs.groupJoints(lab.rs.body(b[3]).group).size() == 1,
          "  a weld each", 0.0);
    lab.run(2.0f);
    check(!lab.rs.body(b[0]).awake && !lab.rs.body(b[3]).awake, "  asleep again", 0.0);
    // Lift one pair clear: the other sleeps on.
    lab.rs.body(b[2]).x.y += 2.0f;
    lab.rs.body(b[3]).x.y += 2.0f;
    lab.rs.wakeGroup(lab.rs.body(b[2]).group);
    lab.run(0.1f);
    check(!lab.rs.body(b[0]).awake && lab.rs.body(b[2]).awake, "  one lifted, the other sleeps on", 0.0);
    lab.rs.body(b[2]).x.x -= 0.5f;
    lab.rs.body(b[3]).x.x -= 0.5f;
    lab.run(3.0f);
    check(lab.rs.body(b[2]).x.y > 0.1f, "  dropped on it, it lies on top, m", lab.rs.body(b[2]).x.y);
    // Slots: a joint taken out is used again; a body gone takes its joints.
    const int before = lab.rs.jointCount();
    jointBall(lab.rs, b[1], b[2], lab.rs.body(b[1]).x);
    check(lab.rs.jointCount() == before, "  its slot is used again", (double)lab.rs.jointCount());
    lab.rs.removeBody(b[1]);
    lab.run(0.2f);
    check(lab.rs.joint(j[0]).broken && lab.rs.joint(j[1]).broken && !lab.rs.joint(j[2]).broken, "  a plank gone takes its two joints", 0.0);
}

// Tied together, still two things.
static void testTied() {
    Lab lab(true);
    const int a = lab.rs.addBody(boxBody(Vec3(0, 0.25f, 0), Vec3(0.25f), 20.0f, 0.2f));
    const int b = lab.rs.addBody(boxBody(Vec3(2, 0.25f, 0), Vec3(0.25f), 20.0f, 0.2f));
    jointSpringK(lab.rs, a, b, lab.rs.body(a).x, lab.rs.body(b).x, 400.0f, 10.0f, 0.1f);
    double closest = 1e9;
    lab.run(5.0f, [&](float) { closest = std::min(closest, (double)length(lab.rs.body(a).x - lab.rs.body(b).x)); });
    check(closest > 0.495, "two 50 cm crates pulled together by a spring meet at, m", closest);
    check(!lab.rs.body(a).awake && !lab.rs.body(b).awake, "  and sleep against each other", closest);
    lab.rs.applyImpulse(a, Vec3(-1, 0, 0), lab.rs.body(a).x);
    lab.pw.stepOnce();
    check(lab.rs.body(b).awake, "  one pushed wakes the other", 0.0);
}

// ----------------------------------------------------------------------------
// What a fresh pair of eyes found wrong.
static void testOdds() {
    {
        Lab lab(false);
        lab.awake();
        lab.pw.gravity = Vec3();
        const int a = lab.rs.addBody(boxBody(Vec3(0.5f, 5, 0), Vec3(0.5f, 0.02f, 0.02f), 5.0f)), b = lab.rs.addBody(boxBody(Vec3(-0.5f, 5, 0), Vec3(0.5f, 0.02f, 0.02f), 5.0f));
        const int j = jointHinge(lab.rs, a, b, Vec3(0, 5, 0), Vec3(0, 0, 1));
        jointServo(lab.rs, j, 0.1f, 2.0f, 0.0f);
        Period p(0.1f);
        lab.run(4.0f, [&](float t) { p.add(t, lab.dt, lab.rs.joint(j).axis.q); });
        near_(1.0 / p.period(), 2.0, 0.01, "two loose bars hinged end to end, a 2 Hz servo: Hz");
    }
    {
        Lab lab(false);
        lab.awake();
        const int a = lab.rs.addBody(boxBody(Vec3(0, 5, 0), Vec3(0.1f), 5.0f));
        const int j = jointSlider(lab.rs, a, -1, Vec3(0, 5, 0), Vec3(0, 1, 0));
        jointServo(lab.rs, j, 0.0f, 5.0f, 1.0f);
        lab.run(1.0f);
        jointServo(lab.rs, j, 0.0f, 0.0f, 0.0f);
        lab.run(1.0f);
        near_(lab.rs.body(a).v.y, -9.81, 0.01, "a servo switched off lets go: after 1 s, m/s");
    }
    {
        Lab lab(false);
        const int a = lab.rs.addBody(boxBody(Vec3(0, 5, 0), Vec3(0.1f), 5.0f));
        lab.rs.body(a).invI = Vec3();
        jointWeld(lab.rs, a, -1, Vec3(0, 5, 0));
        const int c = lab.rs.addBody(boxBody(Vec3(3, 2, 0), Vec3(0.1f), 5.0f));
        jointPulley(lab.rs, c, -1, Vec3(3, 2, 0), Vec3(4, 2, 0), Vec3(3, 5, 0), Vec3(4, 5, 0));
        lab.run(2.0f);
        check(lab.rs.body(a).x.y > 4.99f, "welded, a thing that can not turn stays, m", lab.rs.body(a).x.y);
        check(lab.rs.body(c).x.y > 1.99f, "over a pulley to a rope tied off, m", lab.rs.body(c).x.y);
    }
    {
        Lab lab(false);
        const int a = lab.rs.addBody(boxBody(Vec3(0, 5, 0), Vec3(2, 2, 0.2f), 1000.0f));
        jointMotor(lab.rs, jointHinge(lab.rs, a, -1, Vec3(0, 5, 0), Vec3(0, 0, 1)), 1.0f, 200.0f);
        lab.run(20.0f);
        near_(lab.rs.body(a).w.z, 1.0, 0.01, "a weak motor gets a heavy wheel going, rad/s");
    }
    {
        // A hub with four things on it, two of them joined to each other.
        Lab lab(false);
        lab.pw.gravity = Vec3();
        RigidSet& rs = lab.rs;
        int b[5];
        const Vec3 at[5] = { Vec3(0, 5, 0), Vec3(-1, 5, 0), Vec3(1, 5, 0), Vec3(1, 6, 0), Vec3(0, 7, 0) };
        for (int i = 0; i < 5; ++i) b[i] = rs.addBody(boxBody(at[i], Vec3(0.1f), 5.0f));
        for (int i = 1; i < 5; ++i) jointBall(rs, b[0], b[i], at[i]);
        jointBall(rs, b[2], b[3], at[3]);
        lab.run(0.05f);
        rs.removeBody(b[0]);
        int wrong = 0;
        for (int g = 0; g < rs.groupCount(); ++g)
            for (int j : rs.groupJoints(g)) wrong += !rs.joint(j).used || rs.body(rs.joint(j).a).group != g;
        check(wrong == 0 && rs.body(b[2]).group == rs.body(b[3]).group && rs.body(b[4]).group != rs.body(b[2]).group &&
                  rs.body(b[1]).group != rs.body(b[2]).group, "a hub taken out leaves its things apart, wrong lists", wrong);
        const int was = rs.groupCount();
        for (int i = 0; i < 100; ++i) rs.removeJoint(jointWeld(rs, b[1], b[4], Vec3(-0.5f, 6, 0)));
        check(rs.groupCount() <= was + 1, "a hundred welds made and undone: groups more", rs.groupCount() - was);
    }
}

int main() {
    std::printf("[a pendulum]\n");                       testPendulum(kNear, 0.002f);
    testSlack();
    std::printf("[springs]\n");                          testSpring(kNear, 0.003f);
    std::printf("[sliders]\n");                          testSlider(kNear, 0.005f);
    std::printf("[doors]\n");                            testDoor(kNear, 0.01f);
    std::printf("[pulleys]\n");                          testPulley(kNear, 0.005f);
    std::printf("[winches]\n");                          testWinch(kNear, 0.005f); testWinchSlack();
    std::printf("[gears]\n");                            testGear(kNear, 0.005f);
    std::printf("[welds that give]\n");                  testBreak(kNear); testBreakBlow(); testPieces(); testTied();
    std::printf("[odds and ends]\n");                  testOdds();
    std::printf("\n[the same a kilometre out: a float is good to 0.06 mm there]\n");
    testPendulum(kFar, 0.01f);
    testSpring(kFar, 0.01f);
    testSlider(kFar, 0.02f);
    testDoor(kFar, 0.02f);
    testPulley(kFar, 0.02f);
    testWinch(kFar, 0.02f);
    testGear(kFar, 0.02f);
    testBreak(kFar);
    std::printf(g_fail ? "\nFAILED (%d failures)\n" : "\nall good (0 failures)\n", g_fail);
    return g_fail ? 1 : 0;
}
