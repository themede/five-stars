// =============================================================================
//  joints.inl - phys_view scenes: ropes, springs, sliders, pulleys, welds that give, chains and hanging things.
//  Included by tests/phys_view.cpp after Scene and its helpers.
//
//  Scenes:
//    joint_rope    ropes let fall: over a crate, over a beam with a crate on
//                  each end, slack between two posts, a chain in a heap
//    joint_close   the first of them close up, where it goes over the edges
//    joint_hang    a lamp on a flex, a swing, a chain with a weight, a sign on
//                  two chains; a gust at 1 s
//    joint_crane   a wrecking ball on a crane's cable let go into a wall
//    joint_works   a pulley, a winch, three springs, a lift on a slider, a
//                  rack and pinion
//    joint_door    three doors shoved alike: free, stiff, with a closer; a
//                  seesaw with a crate dropped on it
//    joint_weld    a shelf on welds with more and more put on it
//    joint_tow     a crate towed at the end of a rope round a post, then a
//                  rope too weak for what it is asked to stop
//
//    joint_tied    things tied into the middle of ropes: a bridge of planks
//                  with a crate dropped on it, lamps along a line, a doll
//                  hanging on by one hand
//
//  A rope is drawn as the game would: a tube through ropePoints.
// =============================================================================
#include "../../src/phys/Constraint.h"
#include "../../src/phys/Rope.h"

namespace jointview {

struct Line { int joint; float thick; Vec3 col; bool coil; };

struct Show {
    std::vector<Rope> ropes;
    std::vector<Vec3> ropeCol;
    std::vector<Line> lines;                   // joints with nothing of their own to see
    std::vector<int> mark;                     // whatever the scene wants to find again
    std::vector<SimpleVertex> vs;
    std::vector<uint32_t> is;
    DynMesh mesh;
    int parted = 0;
    float peak = 0.0f;
};

static void tube(Show& s, const std::vector<Vec3>& p, float r, const Vec3& col) {
    const int n = (int)p.size(), sides = 10;
    if (n < 2) return;
    Vec3 side = normalizeSafe(cross(p[1] - p[0], std::fabs((p[1] - p[0]).y) < 0.9f * length(p[1] - p[0]) ? Vec3(0, 1, 0) : Vec3(1, 0, 0)), Vec3(1, 0, 0));
    const uint32_t base = (uint32_t)s.vs.size();
    for (int i = 0; i < n; ++i) {
        const Vec3 ax = normalizeSafe(p[(size_t)std::min(i + 1, n - 1)] - p[(size_t)std::max(i - 1, 0)], Vec3(0, 1, 0));
        side = normalizeSafe(side - ax * dot(side, ax), Vec3(1, 0, 0));
        const Vec3 up = cross(ax, side);
        for (int k = 0; k < sides; ++k) {
            const float a = TWO_PI * (float)k / (float)sides;
            SimpleVertex v;
            v.nrm = side * std::cos(a) + up * std::sin(a);
            v.pos = p[(size_t)i] + v.nrm * r;
            v.col = col;
            v.uv[0] = (float)k; v.uv[1] = (float)i;
            v.tan[0] = 127; v.tan[1] = 0; v.tan[2] = 0; v.tan[3] = 127;
            s.vs.push_back(v);
        }
    }
    for (int i = 0; i + 1 < n; ++i)
        for (int k = 0; k < sides; ++k) {
            const uint32_t a = base + (uint32_t)(i * sides + k), b = base + (uint32_t)(i * sides + (k + 1) % sides);
            for (uint32_t x : { a, b, a + sides, b, b + sides, a + sides }) s.is.push_back(x);
        }
}

// Through the points and round between them.
static std::vector<Vec3> smooth(const Vec3* p, int n) {
    std::vector<Vec3> out;
    for (int i = 0; i + 1 < n; ++i) {
        const Vec3 a = p[std::max(i - 1, 0)], b = p[i], c = p[i + 1], d = p[std::min(i + 2, n - 1)];
        for (int k = 0; k < 6; ++k) {
            const float t = (float)k / 6.0f, t2 = t * t, t3 = t2 * t;
            out.push_back((b * 2.0f + (c - a) * t + (a * 2.0f - b * 5.0f + c * 4.0f - d) * t2 + (b * 3.0f - a - c * 3.0f + d) * t3) * 0.5f);
        }
    }
    out.push_back(p[n - 1]);
    return out;
}

static std::shared_ptr<Show> stage(Scene& sc) {
    auto s = std::make_shared<Show>();
    sc.world.build();
    sc.pw.init(&sc.world, 0);
    sc.gfxFrame = [s](Scene& z, Renderer& gfx) {
        const RigidSet& rs = z.pw.rigids();
        s->vs.clear();
        s->is.clear();
        std::vector<Vec3> p;
        std::vector<int> starts;
        for (size_t r = 0; r < s->ropes.size(); ++r) {
            ropePoints(rs, s->ropes[r], p, starts);
            for (size_t k = 0; k < starts.size(); ++k) {
                const int a = starts[k], b = k + 1 < starts.size() ? starts[k + 1] : (int)p.size();
                if (b - a > 1) tube(*s, smooth(&p[(size_t)a], b - a), s->ropes[r].spec.radius * 1.1f, s->ropeCol[r]);
            }
            s->peak = std::max(s->peak, ropeTension(rs, s->ropes[r]));
        }
        for (const Line& l : s->lines) {
            const Joint& j = rs.joint(l.joint);
            if (j.broken || !j.used) continue;
            const Vec3 a = jointAnchorA(rs, l.joint), b = jointAnchorB(rs, l.joint);
            if (j.kind == JointKind::Pulley) {
                tube(*s, { a, j.ga }, l.thick, l.col);
                tube(*s, { j.ga, j.gb }, l.thick, l.col);
                tube(*s, { j.gb, b }, l.thick, l.col);
            } else if (l.coil) {
                std::vector<Vec3> c;
                const Vec3 ax = normalizeSafe(b - a, Vec3(0, 1, 0)), u = normalizeSafe(cross(ax, Vec3(0, 0, 1)), Vec3(1, 0, 0)), v = cross(ax, u);
                for (int i = 0; i <= 160; ++i) {
                    const float t = (float)i / 160.0f, w = t * TWO_PI * 10.0f;
                    c.push_back(lerp(a, b, t) + (u * std::cos(w) + v * std::sin(w)) * 0.05f);
                }
                tube(*s, c, l.thick, l.col);
            } else tube(*s, { a, b }, l.thick, l.col);
        }
        s->mesh.upload(gfx, s->vs, s->is);
    };
    sc.gfxDraw = [s](Scene&, Renderer& gfx, bool shadow) {
        if (s->mesh.empty()) return;
        if (!shadow) gfx.setMaterial(Materials::polymer());
        gfx.drawStatic(s->mesh.gpu(), Mat4::identity(), Vec3(1, 1, 1), shadow);
    };
    sc.gfxDone = [s](Scene&, Renderer&) { s->mesh.release(); };
    sc.report = [s](Scene& z, FILE* f, float t) {
        const RigidSet& rs = z.pw.rigids();
        int awake = 0, all = 0;
        for (int i = 0; i < rs.bodyCount(); ++i) if (rs.body(i).alive) { ++all; awake += rs.body(i).awake ? 1 : 0; }
        std::fprintf(f, "t=%5.2f  awake %d of %d  hardest pull on a rope so far %.0f N", t, awake, all, s->peak);
        for (int m : s->mark) std::fprintf(f, "  #%d at %.2f %.2f %.2f", m, rs.body(m).x.x, rs.body(m).x.y, rs.body(m).x.z);
        std::fprintf(f, "\n");
    };
    return s;
}

static int crate(Scene& sc, const Vec3& at, const Vec3& half, float mass, float mu = 0.6f) {
    RigidBody b;
    b.shape = RigidShapeKind::Box;
    b.half = half;
    b.x = at;
    b.friction = mu;
    b.restitution = 0.0f;
    rigidSetMass(b, mass);
    return sc.pw.rigids().addBody(b);
}
static int ball(Scene& sc, const Vec3& at, float r, float mass) {
    RigidBody b;
    b.shape = RigidShapeKind::Sphere;
    b.radius = r;
    b.x = at;
    b.friction = 0.6f;
    b.restitution = 0.0f;
    rigidSetMass(b, mass);
    return sc.pw.rigids().addBody(b);
}
static int rope(Show& s, Rope r, const Vec3& col) {
    s.ropes.push_back(std::move(r));
    s.ropeCol.push_back(col);
    return (int)s.ropes.size() - 1;
}

static const Vec3 kHemp(0.72f, 0.58f, 0.36f), kSteel(0.42f, 0.44f, 0.48f), kBlack(0.06f, 0.06f, 0.07f), kBlue(0.12f, 0.28f, 0.62f), kRed(0.75f, 0.10f, 0.07f);

static void sceneRope(Scene& sc, bool close) {
    sc.world.setGround(0.0f);
    sc.world.addBox(Vec3(0.0f, 0.4f, 0.0f), Vec3(0.5f, 0.4f, 0.5f));                                   // the crate
    for (float z : { -0.9f, 0.9f }) sc.world.addBox(Vec3(3.2f, 1.25f, z), Vec3(0.08f, 1.25f, 0.08f));   // the beam and its posts
    sc.world.addBox(Vec3(3.2f, 2.6f, 0.0f), Vec3(0.1f, 0.1f, 1.1f));
    for (float x : { -5.2f, -2.2f }) sc.world.addBox(Vec3(x, 0.9f, 0.0f), Vec3(0.06f, 0.9f, 0.06f));
    auto s = stage(sc);
    RigidSet& rs = sc.pw.rigids();
    rope(*s, makeRopeAlong(rs, ropeSpec(RopeKind::Rope, 0.024f), { Vec3(-1.5f, 1.3f, 0.1f), Vec3(1.5f, 1.3f, -0.1f) }, { Vec3(), -1, false }, { Vec3(), -1, false }), kHemp);
    const int a = crate(sc, Vec3(3.2f - 0.4f, 1.0f, 0.0f), Vec3(0.2f), 20.0f), b = crate(sc, Vec3(3.2f + 0.4f, 1.0f, 0.0f), Vec3(0.2f), 24.0f);
    const Vec3 ta(2.8f, 1.2f, 0.0f), tb(3.6f, 1.2f, 0.0f);
    rope(*s, makeRopeAlong(rs, ropeSpec(RopeKind::Rope, 0.024f), { ta, Vec3(3.08f, 2.73f, 0.0f), Vec3(3.32f, 2.73f, 0.0f), tb }, { ta, a }, { tb, b }), kBlue);
    rope(*s, makeRope(rs, ropeSpec(RopeKind::Rope, 0.02f), { Vec3(-5.14f, 1.75f, 0.0f) }, { Vec3(-2.26f, 1.75f, 0.0f) }, 3.6f), kRed);
    std::vector<Vec3> coil;
    for (int i = 0; i <= 40; ++i) { const float w = 0.6f * (float)i; coil.push_back(Vec3(0.2f + 0.3f * std::cos(w), 0.1f + 0.045f * (float)i, 2.0f + 0.3f * std::sin(w))); }
    rope(*s, makeRopeAlong(rs, ropeSpec(RopeKind::Chain, 0.008f), coil, { Vec3(), -1, false }, { Vec3(), -1, false }), kSteel);
    sc.shots = { 0.25f, 0.6f, 1.2f, 2.5f, 5.0f, 12.0f };
    sc.focus = Vec3(-0.6f, 0.8f, 0.4f);
    sc.camDist = 6.6f; sc.camHeight = 1.7f; sc.camAng = 0.25f;
    if (close) {
        sc.shots = { 0.6f, 3.0f, 12.0f };
        sc.focus = Vec3(0.35f, 0.7f, 0.0f);
        sc.camDist = 1.35f; sc.camHeight = 0.55f; sc.camAng = 0.6f;
    }
}

static void sceneHang(Scene& sc) {
    sc.world.setGround(0.0f);
    sc.world.addBox(Vec3(0.0f, 3.1f, 0.0f), Vec3(4.0f, 0.1f, 0.12f));
    for (float x : { -3.9f, 3.9f }) sc.world.addBox(Vec3(x, 1.5f, 0.0f), Vec3(0.1f, 1.5f, 0.12f));
    auto s = stage(sc);
    RigidSet& rs = sc.pw.rigids();
    const int lamp = crate(sc, Vec3(-2.8f, 1.75f, 0.0f), Vec3(0.2f, 0.12f, 0.2f), 2.0f);
    rope(*s, makeRope(rs, ropeSpec(RopeKind::Wire, 0.008f), { Vec3(-2.8f, 3.0f, 0.0f) }, { Vec3(-2.8f, 1.87f, 0.0f), lamp }), kBlack);
    const int seat = crate(sc, Vec3(-0.8f, 0.55f, 0.0f), Vec3(0.3f, 0.02f, 0.12f), 3.0f);
    const int rider = crate(sc, Vec3(-0.8f, 0.82f, 0.0f), Vec3(0.15f, 0.25f, 0.1f), 30.0f, 0.8f);
    jointWeld(rs, rider, seat, Vec3(-0.8f, 0.57f, 0.0f));
    for (float x : { -0.96f, -0.64f })         // held by the hands, above the middle
        rope(*s, makeRope(rs, ropeSpec(RopeKind::Rope, 0.02f), { Vec3(x, 3.0f, 0.0f) }, { Vec3(x, 1.0f, 0.0f), rider }), kHemp);
    const int w = ball(sc, Vec3(0.9f, 1.2f, 0.0f), 0.16f, 60.0f);
    rope(*s, makeRope(rs, ropeSpec(RopeKind::Chain, 0.008f), { Vec3(0.9f, 3.0f, 0.0f) }, { Vec3(0.9f, 1.36f, 0.0f), w }), kSteel);
    const int sign = crate(sc, Vec3(2.6f, 2.1f, 0.0f), Vec3(0.7f, 0.3f, 0.02f), 12.0f);
    for (float x : { 2.0f, 3.2f })
        rope(*s, makeRope(rs, ropeSpec(RopeKind::Chain, 0.005f), { Vec3(x, 3.0f, 0.0f) }, { Vec3(x, 2.4f, 0.0f), sign }), kSteel);
    s->mark = { lamp, rider, w, sign };
    sc.tick = [=](Scene& z, float t) {
        if (t < 1.0f - 1.0e-4f || t > 1.0f + 1.0f / 120.0f) return;
        RigidSet& r = z.pw.rigids();
        const std::pair<int, float> kick[] = { { lamp, 1.5f }, { seat, 2.5f }, { rider, 2.5f }, { w, 1.5f }, { sign, 1.2f } };
        for (const auto& k : kick) { r.wakeGroup(r.body(k.first).group); r.body(k.first).v.z += k.second; }
    };
    sc.shots = { 0.9f, 1.4f, 1.9f, 2.6f, 5.0f, 20.0f };
    sc.focus = Vec3(0.0f, 1.7f, 0.0f);
    sc.camDist = 6.4f; sc.camHeight = 0.5f; sc.camAng = 0.75f;
}

static void sceneCrane(Scene& sc) {
    sc.world.setGround(0.0f);
    sc.world.addBox(Vec3(-4.0f, 4.0f, 0.0f), Vec3(0.3f, 4.0f, 0.3f));
    sc.world.addBox(Vec3(-1.8f, 8.1f, 0.0f), Vec3(2.6f, 0.15f, 0.2f));
    auto s = stage(sc);
    RigidSet& rs = sc.pw.rigids();
    const Vec3 top(0.0f, 7.95f, 0.0f);
    const float L = 6.0f, a = 0.9f;
    const Vec3 hook = top + Vec3(0.0f, -std::cos(a), -std::sin(a)) * L;
    const int w = ball(sc, hook + Vec3(0.0f, -std::cos(a), -std::sin(a)) * 0.45f, 0.45f, 800.0f);
    rope(*s, makeRope(rs, ropeSpec(RopeKind::Cable, 0.03f), { top }, { hook, w }), kSteel);
    // Two bricks deep, in bond.
    for (int row = 0; row < 8; ++row)
        for (int i = 0; i < 6; ++i)
            crate(sc, Vec3(-1.5f + 0.6f * (float)i + (row & 1 ? 0.3f : 0.0f), 0.15f + 0.3f * (float)row, 1.3f), Vec3(0.298f, 0.15f, 0.2f), 60.0f);
    s->mark = { w };
    sc.shots = { 0.5f, 1.2f, 1.45f, 1.8f, 2.8f, 14.0f };
    sc.focus = Vec3(-0.5f, 3.2f, 0.0f);
    sc.camDist = 11.5f; sc.camHeight = 1.5f; sc.camAng = 0.5f * PI - 0.25f;
}

static void sceneWorks(Scene& sc) {
    sc.world.setGround(0.0f);
    sc.world.addBox(Vec3(0.0f, 3.6f, -0.6f), Vec3(5.2f, 0.1f, 0.1f));
    for (float x : { -5.1f, 5.1f }) sc.world.addBox(Vec3(x, 1.75f, -0.6f), Vec3(0.1f, 1.75f, 0.1f));
    auto s = stage(sc);
    RigidSet& rs = sc.pw.rigids();
    // Atwood's: 30 kg against 20.
    const int a = crate(sc, Vec3(-4.4f, 2.6f, -0.6f), Vec3(0.2f), 30.0f), b = crate(sc, Vec3(-3.4f, 0.2f, -0.6f), Vec3(0.17f), 20.0f);
    const int p = jointPulley(rs, a, b, Vec3(-4.4f, 2.8f, -0.6f), Vec3(-3.4f, 0.37f, -0.6f), Vec3(-4.4f, 3.5f, -0.6f), Vec3(-3.4f, 3.5f, -0.6f));
    s->lines.push_back({ p, 0.012f, kHemp, false });
    // A winch.
    const int c = crate(sc, Vec3(-2.2f, 0.25f, -0.6f), Vec3(0.25f), 100.0f);
    const int w = jointWinch(rs, c, -1, Vec3(-2.2f, 0.5f, -0.6f), Vec3(-2.2f, 3.5f, -0.6f), 3000.0f, 1.2f);
    jointMotor(rs, w, -0.5f, 3000.0f);
    s->lines.push_back({ w, 0.01f, kBlack, false });
    // Springs of one length under one weight: 1 Hz let ring, 2 Hz, 2 Hz damped out.
    const float hz[3] = { 1.0f, 2.0f, 2.0f }, zeta[3] = { 0.02f, 0.02f, 0.7f };
    int hung[3];
    for (int i = 0; i < 3; ++i) {
        const float x = -1.0f + 0.7f * (float)i;
        hung[i] = crate(sc, Vec3(x, 2.4f, -0.6f), Vec3(0.15f), 10.0f);
        s->lines.push_back({ jointSpring(rs, hung[i], -1, Vec3(x, 2.55f, -0.6f), Vec3(x, 3.5f, -0.6f), hz[i], zeta[i]), 0.008f, kRed, true });
    }
    // A lift: a platform on a slider, driven up to its stop with a crate on it.
    const int lift = crate(sc, Vec3(2.0f, 0.1f, -0.6f), Vec3(0.5f, 0.06f, 0.4f), 40.0f);
    const int sl = jointSlider(rs, lift, -1, Vec3(2.0f, 0.1f, -0.6f), Vec3(0, 1, 0), 0.0f, 1.8f);
    jointMotor(rs, sl, 0.6f, 4000.0f);
    crate(sc, Vec3(2.1f, 0.41f, -0.55f), Vec3(0.25f), 80.0f);
    // A pinion (a crank: a long box on a hinge) that drives a rack.
    const int crank = crate(sc, Vec3(3.8f, 1.2f, -0.6f), Vec3(0.3f, 0.05f, 0.05f), 10.0f), rack = crate(sc, Vec3(3.8f, 0.8f, -0.45f), Vec3(0.8f, 0.05f, 0.05f), 10.0f);
    const int hj = jointHinge(rs, crank, -1, Vec3(3.8f, 1.2f, -0.6f), Vec3(0, 0, 1)), rj = jointSlider(rs, rack, -1, Vec3(3.8f, 0.8f, -0.45f), Vec3(1, 0, 0), -0.7f, 0.7f);
    jointGear(rs, rj, hj, -0.2f);
    jointMotor(rs, hj, 1.0f, 200.0f);
    s->mark = { a, b, c, hung[0], hung[1], hung[2], lift, rack };
    sc.shots = { 0.1f, 0.5f, 1.0f, 2.0f, 3.5f, 8.0f };
    sc.focus = Vec3(0.0f, 1.8f, -0.6f);
    sc.camDist = 7.6f; sc.camHeight = 0.7f; sc.camAng = 0.12f;
}

static void sceneDoor(Scene& sc) {
    sc.world.setGround(0.0f);
    for (int i = 0; i < 4; ++i) sc.world.addBox(Vec3(-4.6f + 1.3f * (float)i, 1.1f, 0.0f), Vec3(0.15f, 1.1f, 0.1f));
    sc.world.addBox(Vec3(3.0f, 0.2f, 0.0f), Vec3(0.12f, 0.2f, 0.4f));
    auto s = stage(sc);
    RigidSet& rs = sc.pw.rigids();
    int door[3];
    for (int i = 0; i < 3; ++i) {
        const float x = -4.40f + 1.3f * (float)i;
        door[i] = crate(sc, Vec3(x + 0.45f, 1.03f, 0.0f), Vec3(0.43f, 1.0f, 0.025f), 25.0f);
        const int j = jointHinge(rs, door[i], -1, Vec3(x, 1.03f, 0.0f), Vec3(0, 1, 0), -1.9f, 0.0f);
        if (i == 0) jointFriction(rs, j, 0.3f);
        if (i == 1) jointFriction(rs, j, 12.0f);
        if (i == 2) jointServo(rs, j, 0.0f, 0.35f, 1.0f);
        rs.body(door[i]).w = Vec3(0, -2.4f, 0);
        rs.body(door[i]).v = cross(rs.body(door[i]).w, Vec3(0.45f, 0, 0));
    }
    const int plank = crate(sc, Vec3(3.0f, 0.46f, 0.0f), Vec3(1.5f, 0.04f, 0.2f), 20.0f);
    jointFriction(rs, jointHinge(rs, plank, -1, Vec3(3.0f, 0.42f, 0.0f), Vec3(0, 0, 1)), 2.0f);
    const int light = crate(sc, Vec3(1.75f, 0.71f, 0.0f), Vec3(0.2f), 10.0f);
    const int heavy = crate(sc, Vec3(4.25f, 2.6f, 0.0f), Vec3(0.2f), 30.0f);
    s->mark = { door[0], door[1], door[2], light, heavy };
    sc.shots = { 0.2f, 0.6f, 0.85f, 1.1f, 2.0f, 6.0f };
    sc.focus = Vec3(-0.4f, 1.1f, 0.0f);
    sc.camDist = 6.4f; sc.camHeight = 2.0f; sc.camAng = 0.25f;
}

static void sceneWeld(Scene& sc) {
    sc.world.setGround(0.0f);
    sc.world.addBox(Vec3(0.0f, 1.5f, -0.6f), Vec3(1.6f, 1.5f, 0.1f));
    auto s = stage(sc);
    RigidSet& rs = sc.pw.rigids();
    const int shelf = crate(sc, Vec3(0.0f, 1.4f, -0.25f), Vec3(1.0f, 0.03f, 0.25f), 8.0f);
    int first = -1;
    for (float x : { -0.8f, 0.8f }) {
        const int leg = crate(sc, Vec3(x, 1.22f, -0.42f), Vec3(0.03f, 0.15f, 0.08f), 1.0f);
        const int j = jointWeld(rs, leg, -1, Vec3(x, 1.22f, -0.5f), 4000.0f, 170.0f);
        jointWeld(rs, shelf, leg, Vec3(x, 1.37f, -0.42f), 4000.0f, 170.0f);
        if (first < 0) first = j;
    }
    // One 15 kg box a second, right to left.
    std::vector<int> box;
    for (int i = 0; i < 12; ++i) box.push_back(crate(sc, Vec3(-3.0f - 0.4f * (float)i, 0.15f, 1.5f), Vec3(0.15f), 15.0f));
    sc.tick = [=](Scene& z, float t) {
        RigidSet& r = z.pw.rigids();
        for (int i = 0; i < 12; ++i) {
            const float when = 0.5f + 0.7f * (float)i;
            if (t < when - 1.0e-4f || t > when + 1.0f / 120.0f) continue;
            RigidBody& b = r.body(box[(size_t)i]);
            r.wakeGroup(b.group);
            b.x = Vec3(0.75f - 0.32f * (float)(i % 5), 1.60f + 0.305f * (float)(i / 5), -0.22f);
            b.v = b.w = Vec3();
            b.q = Quat::identity();
        }
        for (const JointEvent& e : r.jointEvents()) { ++s->parted; std::printf("weld %d gave way\n", e.joint); }
        r.clearJointEvents();
    };
    sc.report = [=](Scene& z, FILE* f, float t) {
        const RigidSet& r = z.pw.rigids();
        std::fprintf(f, "t=%5.2f  shelf at %.2f m  welds gone %d  left one holds %.0f N %.1f N m\n", t, r.body(shelf).x.y, s->parted,
                     r.joint(first).lastForce, r.joint(first).lastTorque);
    };
    sc.shots = { 0.4f, 3.0f, 5.5f, 7.0f, 8.0f, 12.0f };
    sc.focus = Vec3(-0.2f, 0.9f, 0.0f);
    sc.camDist = 3.8f; sc.camHeight = 1.2f; sc.camAng = 0.45f;
}

static void sceneTied(Scene& sc) {
    sc.world.setGround(0.0f);
    for (float x : { -3.2f, 3.2f }) sc.world.addBox(Vec3(x, 0.9f, 0.0f), Vec3(0.2f, 0.9f, 0.7f));
    for (float x : { -3.2f, 3.2f }) sc.world.addBox(Vec3(x, 1.7f, -2.0f), Vec3(0.06f, 1.7f, 0.06f));
    sc.world.addBox(Vec3(-4.6f, 3.9f, 0.0f), Vec3(1.4f, 0.1f, 0.1f));
    sc.world.addBox(Vec3(-5.9f, 1.9f, 0.0f), Vec3(0.1f, 1.9f, 0.1f));
    auto s = stage(sc);
    RigidSet& rs = sc.pw.rigids();
    std::vector<Vec3> p;
    std::vector<int> st;
    int r[2];
    for (int i = 0; i < 2; ++i) {
        const float z = i ? 0.4f : -0.4f;
        r[i] = rope(*s, makeRope(rs, ropeSpec(RopeKind::Rope, 0.024f), { Vec3(-3, 1.85f, z) }, { Vec3(3, 1.85f, z) }, 6.3f), kHemp);
    }
    ropePoints(rs, s->ropes[(size_t)r[0]], p, st);
    for (size_t i = 2; i + 2 < p.size(); i += 2) {
        const int k = crate(sc, p[i] + Vec3(0, 0, 0.4f), Vec3(0.12f, 0.02f, 0.5f), 4.0f);
        for (int x : r) tieRope(rs, s->ropes[(size_t)x], s->ropes[(size_t)x].along[i], k);
    }
    const int man = crate(sc, Vec3(-0.6f, 2.6f, 0.0f), Vec3(0.25f, 0.3f, 0.25f), 80.0f);
    const int l = rope(*s, makeRope(rs, ropeSpec(RopeKind::Wire, 0.008f), { Vec3(-3.2f, 3.35f, -1.9f) }, { Vec3(3.2f, 3.35f, -1.9f) }, 6.7f), kBlack);
    ropePoints(rs, s->ropes[(size_t)l], p, st);
    for (size_t i = 5; i + 5 < p.size(); i += 5) tieRope(rs, s->ropes[(size_t)l], s->ropes[(size_t)l].along[i], ball(sc, p[i] - Vec3(0, 0.09f, 0), 0.08f, 0.6f));
    // The doll's right hand has the rope a metre above its end.
    const int first = rs.bodyCount();
    buildHuman(rs, Quat::identity(), Vec3(-4.0f, 0.75f, 0.0f));
    int hand = first;
    for (int i = first; i < rs.bodyCount(); ++i) if (rs.body(i).x.x < rs.body(hand).x.x) hand = i;
    const Vec3 h = rs.body(hand).x;
    const int c = rope(*s, makeRope(rs, ropeSpec(RopeKind::Rope, 0.024f), { Vec3(h.x, 3.8f, 0) }, { h - Vec3(0, 1.2f, 0), -1, false }), kHemp);
    tieRope(rs, s->ropes[(size_t)c], 3.8f - h.y, hand);
    s->mark = { man, hand };
    sc.shots = { 0.1f, 0.6f, 1.2f, 2.5f, 5.0f, 15.0f };
    sc.focus = Vec3(-0.9f, 1.8f, -0.4f);
    sc.camDist = 6.6f; sc.camHeight = 1.0f; sc.camAng = 0.2f;
}

static void sceneTow(Scene& sc) {
    sc.world.setGround(0.0f);
    sc.world.addCapsule(Vec3(0.0f, 0.0f, 0.0f), Vec3(0.0f, 1.0f, 0.0f), 0.15f);
    sc.world.addBox(Vec3(4.0f, 3.6f, -1.5f), Vec3(0.8f, 0.1f, 0.1f));
    sc.world.addBox(Vec3(4.7f, 1.75f, -1.5f), Vec3(0.1f, 1.75f, 0.1f));
    auto s = stage(sc);
    RigidSet& rs = sc.pw.rigids();
    // A crate on ice is the tug: it is pushed along by hand below.
    const int tug = crate(sc, Vec3(1.2f, 0.4f, 0.8f), Vec3(0.4f), 400.0f, 0.0f), load = crate(sc, Vec3(-3.0f, 0.25f, 0.5f), Vec3(0.25f), 60.0f);
    const Vec3 ta(-2.75f, 0.35f, 0.5f), tb(0.8f, 0.35f, 0.8f);
    rope(*s, makeRopeAlong(rs, ropeSpec(RopeKind::Rope, 0.02f), { ta, Vec3(-1.0f, 0.35f, 0.7f), tb }, { ta, load }, { tb, tug }), kHemp);
    // The weak one: 80 kg let go with slack in a cord good for 700 N.
    const int drop = crate(sc, Vec3(4.0f, 2.95f, -1.5f), Vec3(0.2f), 80.0f);
    RopeSpec cord = ropeSpec(RopeKind::Rope, 0.012f);
    cord.strength = 700.0f;
    rope(*s, makeRope(rs, cord, { Vec3(4.0f, 3.5f, -1.5f) }, { Vec3(4.0f, 3.15f, -1.5f), drop }, 1.6f), kRed);
    sc.tick = [=](Scene& z, float t) {
        RigidSet& r = z.pw.rigids();
        r.wakeGroup(r.body(tug).group);
        const Vec3 want = t < 4.0f ? Vec3(0.8f, 0.0f, -0.9f) : Vec3(0.0f);
        r.body(tug).v += (want - Vec3(r.body(tug).v.x, 0.0f, r.body(tug).v.z)) * 0.2f;
    };
    s->mark = { tug, load, drop };
    sc.shots = { 0.1f, 0.65f, 1.0f, 2.5f, 4.0f, 8.0f };
    sc.focus = Vec3(0.9f, 0.7f, -0.6f);
    sc.camDist = 4.6f; sc.camHeight = 2.4f; sc.camAng = 0.35f;
}

} // namespace jointview

static bool viewJoints(const std::string& name, Scene& sc) {
    using namespace jointview;
    if (name == "joint_rope" || name == "joint_close") sceneRope(sc, name == "joint_close");
    else if (name == "joint_hang") sceneHang(sc);
    else if (name == "joint_crane") sceneCrane(sc);
    else if (name == "joint_works") sceneWorks(sc);
    else if (name == "joint_door") sceneDoor(sc);
    else if (name == "joint_weld") sceneWeld(sc);
    else if (name == "joint_tow") sceneTow(sc);
    else if (name == "joint_tied") sceneTied(sc);
    else return false;
    return true;
}
