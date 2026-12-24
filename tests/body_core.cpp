// =============================================================================
//  body_core.cpp - is the active body this person's body, and does it change
//                  hands without a jerk?
//
//  Movement 1 of docs/body/PLAN.md, measured: a pose becomes sixteen parts and
//  a pose again with no bone out of place, the bones keep their lengths, the
//  joints keep their limits, a shove a person takes standing is taken standing
//  and one three times as hard is not. On three bodies, at 30, 60 and 144
//  frames a second, at the origin and a kilometre from it.
//
//  Crowds of bodies, sleep and corpses are in body_core_many.cpp, the director
//  in body_core_director.cpp.
//
//  Build: node tools\phys\ctest.js body_core --wx --dir build_body_core
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\body_core.cpp
//       src\body\ActiveBody.cpp src\body\BodyTypes.cpp
//       src\anim\Skeleton.cpp src\anim\Locomotion.cpp src\game\Character.cpp src\game\Physique.cpp
//       src\phys\Static.cpp src\phys\Soft.cpp src\phys\Rigid.cpp src\phys\Collide.cpp src\phys\World.cpp src\phys\Jobs.cpp
//       /Fobuild\tobj\ /Fe:build\body_core.exe
// =============================================================================
#include <cstring>
#include "body_core_rig.h"

// ------------------------------------------------------------- the build ----
static void testBuild() {
    std::printf("[sixteen parts of three people]\n");
    BodyStage st;
    st.build();
    for (const BodySize& s : kBodies) {
        Run r;
        r.init(st.phys, s);
        const Pose p = standAt(r.rig, st.flat);
        r.take(p, p, 1.0f / 60.0f);
        const RigidSet& rs = st.phys.rigids();
        float m = 0.0f;
        for (int i = 0; i < kPartCount; ++i) m += rs.body(r.body.rigidOf((Part)i)).mass();
        char what[96];
        std::snprintf(what, sizeof what, "kg, the parts of a %.2f m / %.0f kg body, of its mass", s.height, s.mass);
        range(m / s.mass, 0.999, 1.001, what);
        range(r.body.poseExcess(p) * RAD2DEG, 0.0, 0.0, "deg, the bind pose outside a limit");
        range(r.body.deepest(), 0.0, 0.001, "m, the bind pose in the ground");
        r.body.release();
    }
    // Which way each joint goes. Local rotations on the rig, as an animator
    // writes them, left and right.
    std::printf("[limits bend the right way, the same on both sides]\n");
    Run r;
    r.init(st.phys, kBodies[1]);
    const HumanRig& g = r.rig;
    struct Bend { const char* what; int bone[2]; Vec3 deg; bool mirror; float lo, hi; };
    // deg: a rotation about x, then z, then y; z and y change sign on the right.
    const Bend bends[] = {
        { "elbow bent 130, forearm forward",        { g.lowerarm[0], g.lowerarm[1] }, Vec3(-130, 0, 0), true, 0, 0 },
        { "elbow bent 20 backwards",                { g.lowerarm[0], g.lowerarm[1] }, Vec3(4, 0, 0),    true, 0.5f, 3 },
        { "knee bent 130, foot back",               { g.calf[0], g.calf[1] },         Vec3(130, 0, 0),  true, 0, 0 },
        { "knee bent 25 forwards",                  { g.calf[0], g.calf[1] },         Vec3(-25, 0, 0),  true, 20, 25 },
        { "thigh 110 forward",                      { g.thigh[0], g.thigh[1] },       Vec3(-110, 0, 0), true, 0, 0 },
        { "thigh 45 back",                          { g.thigh[0], g.thigh[1] },       Vec3(45, 0, 0),   true, 20, 40 },
        { "thigh 40 out",                           { g.thigh[0], g.thigh[1] },       Vec3(0, -40, 0),  true, 0, 5 },
        { "thigh 50 in",                            { g.thigh[0], g.thigh[1] },       Vec3(0, 50, 0),   true, 15, 40 },
        { "arm 165 forward, straight up",           { g.upperarm[0], g.upperarm[1] }, Vec3(-165, 0, 0), true, 0, 8 },
        { "arm 90 back",                            { g.upperarm[0], g.upperarm[1] }, Vec3(90, 0, 0),   true, 30, 60 },
        { "arm 100 out to the side",                { g.upperarm[0], g.upperarm[1] }, Vec3(0, -100, 0), true, 0, 0 },
        { "arm 80 through the ribs",                { g.upperarm[0], g.upperarm[1] }, Vec3(0, 80, 0),   true, 25, 60 },
        { "toes 40 down",                           { g.foot[0], g.foot[1] },         Vec3(40, 0, 0),   true, 0, 0 },
        { "toes 60 up",                             { g.foot[0], g.foot[1] },         Vec3(-60, 0, 0),  true, 20, 30 },
        { "bow 60 at the chest joint",              { g.chest, -1 },                  Vec3(60, 0, 0),   false, 15, 25 },
        { "nod 45",                                 { g.head, -1 },                   Vec3(45, 0, 0),   false, 0, 0 },
    };
    for (const Bend& b : bends) {
        float e[2] = { 0, 0 };
        for (int s = 0; s < 2; ++s) {
            if (b.bone[s] < 0) { e[s] = e[0]; continue; }
            const float m = s == 0 ? 1.0f : -1.0f;
            Pose p = standAt(g, st.flat);
            p.localRot[(size_t)b.bone[s]] = Quat::rotX(b.deg.x * DEG2RAD) * Quat::rotZ(m * b.deg.y * DEG2RAD);
            p.computeWorld(g.skel);
            e[s] = r.body.poseExcess(p) * RAD2DEG;
        }
        char what[96];
        std::snprintf(what, sizeof what, "deg past the limit: %s", b.what);
        range(e[0], b.lo, b.hi, what);
        if (std::fabs(e[0] - e[1]) > 0.05f) { std::printf("  FAIL  ... but %.2f on the right\n", e[1]); ++g_fail; }
    }
}

// ----------------------------------------------- out of a walk, and falling --
static void testHandover() {
    std::printf("[a walk, a jog and a sprint handed to the physics, 5 moments of the stride each]\n");
    for (const Vec3& origin : { Vec3(0, 0, 0), Vec3(1000, 0, 1000) }) {
        BodyStage st;
        st.build(origin);
        for (const BodySize& s : kBodies) {
            float at0 = 0, stretch = 0, gap = 0, vel = 0;
            Worst joint, deep, slip, blowErr, blowSlip, drawn;
            for (int rate : kRates) {
                const float dt = 1.0f / (float)rate;
                for (int gait = 0; gait < 3; ++gait)
                    for (int k = 0; k < 5; ++k) {
                        Run r;
                        r.init(st.phys, s);
                        Walker w;
                        w.init(r.rig, r.phys, st.flat.at + Vec3(0, 0, -6));
                        const int n = (int)((1.6f + 0.13f * (float)k) * (float)rate);
                        for (int i = 0; i < n; ++i) w.step(dt, Vec3(0, 0, 1), gait);
                        r.take(w.now, w.before, dt);
                        at0 = std::max(at0, worstBone(r.pose, w.now));
                        vel = std::max(vel, length(r.body.sense().comVel - senseFromPose(r.rig, r.phys, w.now, w.before, dt, origin.y).comVel));
                        for (int i = 0; i < rate; ++i) {
                            // The muscles keep the pose for a moment, then let go.
                            r.goal.pose.localRot = w.now.localRot;
                            r.goal.setStrength(i < rate / 5 ? 1.0f : 0.3f);
                            r.step(dt);
                        }
                        slip.take(r.slip);
                        stretch = std::max(stretch, r.follow.stretch);
                        joint.take(r.jointErr);
                        deep.take(r.deep);
                        drawn.take(r.drawn);
                        blowErr.take(r.blowErr);
                        blowSlip.take(r.blowSlip);
                        gap = std::max(gap, r.gap);
                    }
            }
            std::printf("  %.2f m, %.0f kg, %.0f m from the origin (30, 60, 144 fps)\n", s.height, s.mass, origin.x);
            range(at0, 0.0, 0.0005, "m, worst bone, the pose handed over against the one given back");
            range(vel, 0.0, 0.05, "m/s, speed of the centre of mass lost in the hand-over");
            range(slip, 1.0, 0.0, 0.010, "m a frame, a bone beyond its own speed");
            range(stretch, 0.0, 0.001, "m, a bone's length changed");
            range(joint, RAD2DEG, 0.0, 5.0, "deg, a joint past its limit");
            range(gap, 0.0, 0.01, "m, the ends of a joint apart");
            range(deep, 1.0, 0.0, 0.02, "m, a part in the ground");
            range(drawn, RAD2DEG, 0.0, 5.0, "deg, a joint drawn past its limit, blows too");
            range(blowErr, RAD2DEG, 0.0, 15.0, "deg, ... and the parts', as they hit the ground");
            range(blowSlip, 1.0, 0.0, 0.06, "m a frame, a bone against its part, as they hit the ground");
        }
    }
}

// ----------------------------------------------------------------- shoves ----
static void testPush() {
    std::printf("[shoved in the chest, from behind and from the side, standing with a 0.3 helping hand]\n");
    for (const Vec3& origin : { Vec3(0, 0, 0), Vec3(1000, 0, 1000) })
        for (const BodySize& s : kBodies) {
            BodyStage st;
            st.build(origin);
            float swayMost = 0, swayLeast = 9;
            Worst joint, deep, slip, blowErr, blowSlip, drawn;
            int stood = 0, fell = 0, runs = 0;
            for (int rate : kRates)
                for (int dir = 0; dir < 3; ++dir)
                    for (int hard = 0; hard < 2; ++hard) {
                        const float dt = 1.0f / (float)rate;
                        Run r;
                        r.init(st.phys, s);
                        const Pose p = standAt(r.rig, st.flat);
                        r.take(p, p, dt);
                        const Vec3 d = dir == 0 ? Vec3(0, 0, 1) : dir == 1 ? Vec3(0, 0, -1) : Vec3(1, 0, 0);
                        // 60 and 180 N s on 75 kg, the same speed on the others.
                        const float J = (hard ? 180.0f : 60.0f) * s.mass / 75.0f;
                        float sway = 0.0f;
                        const Vec3 c0 = r.body.sense().com;
                        for (int i = 0; i < 3 * rate; ++i) {
                            if (i == rate / 4) {
                                r.body.impulse(Part::Chest, d * J, r.body.sense().at(Part::Chest).pos);
                                r.sinceBlow = 0.0f;
                            }
                            r.goal.reset(r.rig.skel);
                            // Whoever is falling is not being helped to stand.
                            const BodySense& b = r.body.sense();
                            r.goal.aid = b.up.y > 0.8f && lengthXZ(b.capture - st.flat.at) < 0.55f * s.height ? 0.3f : 0.0f;
                            r.step(dt);
                            sway = std::max(sway, lengthXZ(r.body.sense().com - c0));
                        }
                        joint.take(r.jointErr);
                        deep.take(r.deep);
                        slip.take(r.slip);
                        drawn.take(r.drawn);
                        blowErr.take(r.blowErr);
                        blowSlip.take(r.blowSlip);
                        const bool standing = r.body.sense().up.y > 0.95f && r.body.sense().comAbove > 0.5f * s.height;
                        if (hard) { fell += standing ? 0 : 1; ++runs; }
                        else {
                            stood += standing ? 1 : 0;
                            swayMost = std::max(swayMost, sway);
                            swayLeast = std::min(swayLeast, sway);
                        }
                    }
            std::printf("  %.2f m, %.0f kg, %.0f m from the origin\n", s.height, s.mass, origin.x);
            range(stood, runs, runs, "of 9 still standing after 0.8 m/s (60 N s on 75 kg)");
            range(swayLeast, 0.03, 0.5, "m, the least it swayed");
            range(swayMost, 0.03, 0.5, "m, the most it swayed");
            range(fell, runs, runs, "of 9 on the ground after 2.4 m/s (180 N s on 75 kg)");
            range(joint, RAD2DEG, 0.0, 5.0, "deg, a joint past its limit");
            range(slip, 1.0, 0.0, 0.010, "m a frame, a bone beyond its own speed");
            range(deep, 1.0, 0.0, 0.02, "m, a part in the ground");
            range(drawn, RAD2DEG, 0.0, 5.0, "deg, a joint drawn past its limit, blows too");
            range(blowErr, RAD2DEG, 0.0, 15.0, "deg, ... and the parts', as they hit the ground");
            range(blowSlip, 1.0, 0.0, 0.06, "m a frame, a bone against its part, as they hit the ground");
        }
}

// ------------------------------------------------------ in the air, no hands --
static void testFlight() {
    std::printf("[thrown, all muscles busy: nothing inside a body moves it]\n");
    BodyStage st;
    st.world.setGround(-1.0e4f);
    st.build();
    Run r;
    r.init(st.phys, kBodies[1]);
    const float dt = 1.0f / 60.0f;
    Pose p = standAt(r.rig, { st.flat.at + Vec3(0, 60, 0), 0.0f });
    r.take(p, movedBack(r.rig, p, Vec3(3, 2, 5), dt), dt);
    const RigidSet& rs = st.phys.rigids();
    const auto spinOf = [&](Vec3& L) {
        const BodySense& s = r.body.sense();
        L = Vec3();
        for (int i = 0; i < kPartCount; ++i) {
            const RigidBody& b = rs.body(r.body.rigidOf((Part)i));
            const Vec3 l = rotate(conjugate(b.q), b.w);
            L += rotate(b.q, Vec3(l.x / b.invI.x, l.y / b.invI.y, l.z / b.invI.z)) +
                 cross(b.x - s.com, (b.v - s.comVel) * b.mass());
        }
    };
    r.body.impulse(Part::HandL, Vec3(0, 12, 6), r.body.sense().at(Part::HandL).pos);
    const Vec3 c0 = r.body.sense().com, v0 = r.body.sense().comVel;
    Vec3 L0, L;
    spinOf(L0);
    float off = 0.0f, turn = 0.0f;
    for (int i = 1; i <= 90; ++i) {
        r.goal.reset(r.rig.skel);
        const float a = (float)i * dt;
        // A windmill, a tuck, and one hand sent somewhere.
        for (int s = 0; s < 2; ++s) {
            r.goal.pose.localRot[(size_t)r.rig.upperarm[s]] = Quat::rotX(-1.4f + 1.2f * std::sin(9.0f * a + (float)s)) * Quat::rotZ(s ? 0.7f : -0.7f);
            r.goal.pose.localRot[(size_t)r.rig.thigh[s]] = Quat::rotX(-1.0f + 0.8f * std::sin(6.0f * a + 2.0f * (float)s));
            r.goal.pose.localRot[(size_t)r.rig.calf[s]] = Quat::rotX(1.2f);
        }
        r.goal.limb(Limb::HandR).weight = 1.0f;
        r.goal.limb(Limb::HandR).at = r.body.sense().at(Part::Chest).pos + Vec3(0.2f, 0.1f, 0.3f);
        r.step(dt);
        const float t = (float)i * dt;
        // The solver steps speed first, then place: g t (t + h) / 2.
        const Vec3 want = c0 + v0 * t + Vec3(0, -0.5f * 9.81f * t * (t + 1.0f / 960.0f), 0);
        off = std::max(off, length(r.body.sense().com - want));
        spinOf(L);
        turn = std::max(turn, length(L - L0));
    }
    range(off, 0.0, 0.01, "m, the centre of mass off its parabola in 1.5 s");
    std::printf("        spin %.2f kg m^2/s\n", length(L0));
    range(turn, 0.0, 1.0, "kg m^2/s, spin gained or lost in 1.5 s");
    range(r.jointErr, RAD2DEG, 0.0, 5.0, "deg, a joint past its limit");
}

// ------------------------------------------------------- hands, feet, grips --
static void testReach() {
    std::printf("[a hand on a wall, a foot on a step, a hang by the hands]\n");
    for (const BodySize& s : kBodies) {
        BodyStage st;
        // A ledge just above arm's reach, for the hang.
        st.addBox(Vec3(-10.0f, 1.45f * s.height, 0.45f + 0.5f), Vec3(1.0f, 0.10f, 0.5f));
        st.build();
        const float k = s.height / kRefHeight, dt = 1.0f / 60.0f;
        char what[96];
        std::printf("  %.2f m, %.0f kg\n", s.height, s.mass);
        {
            Run r;
            r.init(st.phys, s);
            const Pose p = standAt(r.rig, { st.wall.at + Vec3(0, 0, BodyStage::kWallZ - 0.45f * k), 0.0f });
            r.take(p, p, dt);
            float off = 0.0f, lie = 0.0f;
            for (int i = 0; i < 120; ++i) {
                r.goal.reset(r.rig.skel);
                r.goal.aid = 0.3f;
                for (int h = 0; h < 2; ++h) {
                    LimbReach& l = r.goal.reach[h];
                    l.weight = 1.0f;
                    l.at = st.wall.at + Vec3((h ? 0.2f : -0.2f) * k, 1.30f * k, BodyStage::kWallZ);
                    l.normal = Vec3(0, 0, -1);
                }
                r.step(dt);
                if (i > 60)
                    for (int h = 0; h < 2; ++h) {
                        off = std::max(off, length(r.body.palm(h) - r.goal.reach[h].at));
                        const Quat q = r.body.sense().at(sided(Part::HandL, h)).rot;
                        lie = std::max(lie, std::acos(clampf(dot(rotate(q, Vec3(h ? -1.0f : 1.0f, 0, 0)), Vec3(0, 0, 1)), -1, 1)));
                    }
            }
            range(off, 0.0, 0.02, "m, a palm from its place on a wall 0.45 of 1.79 ahead");
            range(lie * RAD2DEG, 0.0, 15.0, "deg, a palm not flat on it");
        }
        {
            Run r;
            r.init(st.phys, s);
            const Pose p = standAt(r.rig, { st.kerb.at + Vec3(0, 0, BodyStage::kKerbZ - 0.30f * k), 0.0f });
            r.take(p, p, dt);
            const Vec3 to = st.kerb.at + Vec3(0.10f * k, BodyStage::kKerbH, BodyStage::kKerbZ + 0.10f * k);
            for (int i = 0; i < 90; ++i) {
                r.goal.reset(r.rig.skel);
                r.goal.aid = 0.5f;
                LimbReach& l = r.goal.limb(Limb::FootR);
                l.weight = 1.0f;
                // Up first, then over: a foot is not a ghost.
                const float u = saturate((float)i / 40.0f);
                const Vec3 from = st.kerb.at + Vec3(0.095f * k, 0, BodyStage::kKerbZ - 0.245f * k);
                l.at = lerp(from, to, smoothstep01(u)) + Vec3(0, 0.12f * std::sin(PI * u), 0);
                r.step(dt);
            }
            range(length(r.body.sole(1) - to), 0.0, 0.03, "m, a sole from its place on the kerb");
            range(r.body.sense().up.y, 0.95, 1.0, "upright with one foot up");
        }
        for (int weak = 0; weak < 2; ++weak) {
            Run r;
            r.init(st.phys, s);
            const float lipY = 1.45f * s.height + 0.10f, grip = weak ? 0.35f * s.mass * 9.81f : 2.0f * s.mass * 9.81f;
            Pose p = standAt(r.rig, { Vec3(-10.0f, lipY - 2.10f * k, 0.45f - 0.29f * k), 0.0f });
            for (int h = 0; h < 2; ++h) p.localRot[(size_t)r.rig.upperarm[h]] = Quat::rotX(-2.7f);
            p.computeWorld(r.rig.skel);
            r.take(p, p, dt);
            const auto lip = [&](int h) { return Vec3(-10.0f + (h ? 0.19f : -0.19f) * k, lipY - 0.05f, 0.45f); };
            float drift = 0.0f, force = 0.0f, most = 0.0f;
            int held = 0;
            for (int i = 0; i < 240; ++i) {
                r.goal.reset(r.rig.skel);
                r.goal.setStrength(0.6f);
                for (int h = 0; h < 2; ++h) {
                    r.goal.pose.localRot[(size_t)r.rig.upperarm[h]] = Quat::rotX(-2.8f);
                    LimbReach& l = r.goal.reach[h];
                    l.weight = 1.0f;
                    l.at = lip(h);
                    l.normal = Vec3(0, 0, -1);
                    l.grip = grip;
                }
                r.step(dt);
                held = (r.body.gripping(Limb::HandL) ? 1 : 0) + (r.body.gripping(Limb::HandR) ? 1 : 0);
                if (i >= 120 && held == 2) {
                    drift = std::max(drift, length(r.body.palm(0) - lip(0)));
                    const float f = r.body.gripForce(Limb::HandL) + r.body.gripForce(Limb::HandR);
                    force += f / 120.0f;
                    most = std::max(most, f);
                }
            }
            if (weak) {
                std::snprintf(what, sizeof what, "hands still holding after 4 s with %.0f N each", grip);
                range(held, 0, 0, what);
            } else {
                range(held, 2, 2, "hands still holding after 4 s of hanging");
                range(drift, 0.0, 0.01, "m, a hand slipped");
                range(force / (s.mass * 9.81f), 0.95, 1.40, "of body weight on both hands, over 2 s");
                range(most / (s.mass * 9.81f), 0.95, 2.0, "of body weight at the most, swinging");
                range(r.jointErr, RAD2DEG, 0.0, 5.0, "deg, a joint past its limit");
            }
        }
    }
}

// ---------------------------------------------------- the pose takes it back --
static void testPath() {
    std::printf("[lying, taken by a pose where it lies in 0.3 s and carried up by it in 0.9 s]\n");
    for (int rate : kRates)
        for (const Vec3& origin : { Vec3(0, 0, 0), Vec3(1000, 0, 1000) }) {
            const float dt = 1.0f / (float)rate;
            BodyStage st;
            st.build(origin);
            Run r;
            r.init(st.phys, kBodies[1]);
            Pose p = standAt(r.rig, st.flat);
            r.take(p, movedBack(r.rig, p, Vec3(0, 0, 1), dt), dt);
            for (int i = 0; i < 2 * rate; ++i) {
                r.goal.reset(r.rig.skel);
                r.goal.setStrength(0.2f);
                if (i == 0) r.body.impulse(Part::Chest, Vec3(0, 0, 150), r.body.sense().at(Part::Chest).pos);
                r.step(dt);
            }
            const Vec3 lay = r.body.sense().at(Part::Pelvis).pos;
            const Pose stand = standAt(r.rig, { Vec3(lay.x, origin.y, lay.z), 0.0f });
            // Speeds against the speeds of a pose nobody hands over: what is
            // more than that is the hand-over's own.
            const Pose lie = r.pose;
            Pose want = lie, was = lie, last = r.pose;
            float jump = 0.0f, fastest = 0.0f;
            const int n = (int)(1.2f * (float)rate);
            for (int i = 1; i <= n + rate / 5; ++i) {
                // First the pose takes hold of the body where it lies, then it moves.
                const float u = smoothstep01(((float)i / (float)n - 0.25f) / 0.75f);
                r.goal.reset(r.rig.skel);
                for (size_t b = 0; b < lie.localRot.size(); ++b) {
                    r.goal.pose.localPos[b] = lerp(lie.localPos[b], stand.localPos[b], u);
                    r.goal.pose.localRot[b] = slerp(lie.localRot[b], stand.localRot[b], u);
                }
                r.goal.path = smoothstep01((float)i / (0.25f * (float)n));
                was = want;
                want.localPos = r.goal.pose.localPos;
                want.localRot = r.goal.pose.localRot;
                want.computeWorld(r.rig.skel);
                r.step(dt);
                for (size_t b = 1; b < kHumanSkinBoneCount; ++b) {
                    const Vec3 own = want.worldPos[b] - was.worldPos[b], did = r.pose.worldPos[b] - last.worldPos[b];
                    jump = std::max(jump, length(did - own));
                    fastest = std::max(fastest, length(own) / dt);
                }
                last = r.pose;
            }
            std::printf("  %d fps, %.0f m from the origin (the pose's own fastest bone: %.1f m/s)\n", rate, origin.x, fastest);
            range(worstBone(r.pose, stand), 0.0, 0.0005, "m, worst bone from the pose at path 1");
            range(jump, 0.0, 0.010, "m a frame, a bone beyond the pose's own speed");
            range(r.jointErr, RAD2DEG, 0.0, 5.0, "deg, a joint past its limit");
        }
    std::printf("[lying, then drawn onto a standing pose that does not wait for it, in 1.2 s]\n");
    for (int rate : kRates) {
            const float dt = 1.0f / (float)rate;
            BodyStage st;
            st.build();
            Run r;
            r.init(st.phys, kBodies[1]);
            Pose p = standAt(r.rig, st.flat);
            r.take(p, movedBack(r.rig, p, Vec3(0, 0, 1), dt), dt);
            for (int i = 0; i < 2 * rate; ++i) {
                r.goal.reset(r.rig.skel);
                r.goal.setStrength(0.2f);
                if (i == 0) r.body.impulse(Part::Chest, Vec3(0, 0, 150), r.body.sense().at(Part::Chest).pos);
                r.step(dt);
            }
            const Vec3 lay = r.body.sense().at(Part::Pelvis).pos;
            const Pose stand = standAt(r.rig, { Vec3(lay.x, 0.0f, lay.z), 0.0f });
            float fastest = 0.0f;
            Pose last = r.pose;
            const int n = (int)(1.2f * (float)rate);
            for (int i = 1; i <= n + rate / 5; ++i) {
                r.goal.reset(r.rig.skel);
                r.goal.pose.localPos = stand.localPos;
                r.goal.pose.localRot = stand.localRot;
                r.goal.path = smoothstep01((float)i / (float)n);
                r.step(dt);
                for (size_t b = 1; b < kHumanSkinBoneCount; ++b)
                    fastest = std::max(fastest, length(r.pose.worldPos[b] - last.worldPos[b]) / dt);
                last = r.pose;
            }
            std::printf("  %d fps\n", rate);
            range(worstBone(r.pose, stand), 0.0, 0.0005, "m, worst bone from the pose at path 1");
            range(fastest, 0.0, 9.0, "m/s, the fastest any bone was drawn");
        }
}

int main(int argc, char** argv) {
    int named = argc - 1;
    for (int i = 1; i + 1 < argc; ++i)
        if (!std::strcmp(argv[i], "passes")) { g_passes = (int)std::strtol(argv[i + 1], nullptr, 10); named -= 2; }
    const auto on = [&](const char* n) {
        for (int i = 1; i < argc; ++i) if (!std::strcmp(argv[i], n)) return true;
        return named <= 0;
    };
    if (on("build")) testBuild();
    if (on("handover")) testHandover();
    if (on("push")) testPush();
    if (on("flight")) testFlight();
    if (on("reach")) testReach();
    if (on("path")) testPath();
    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
