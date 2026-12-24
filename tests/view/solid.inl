// =============================================================================
//  solid.inl - phys_view scenes: hulls, several shapes to a body, stacks and heaps, fast small things.
//  Included by tests/phys_view.cpp after Scene and its helpers.
//
//  Scenes:
//    solid_heap    150 boxes, balls, capsules, drums, stools, wedges and
//                  shards poured onto a floor with a kerb round it
//    solid_stacks  a tower of 20, a pyramid of 55, drums on end, stools on
//                  stools, a hundred kilos on a column of two-kilo boxes; at
//                  4 s a ball of 80 kg goes through the pyramid
//    solid_slide   the same block of six materials on a slab of concrete at
//                  32 degrees
//    solid_fall    the same pyramid and ball, close, every quarter second
//    solid_burst   ninety 3 cm chunks let loose at 100 m/s in a closed room
//                  whose walls are single triangles (the near one and the roof
//                  are seen from behind, so not at all), a 2 cm board in it
//    solid_query   lines and swept balls into a heap: a pin where each came
//                  in, along the normal; green what moves, blue what stands
// =============================================================================
#include "../phys_solid_kit.h"
#include "../../src/phys/PhysMaterial.h"
#include "../../src/phys/Query.h"

static RigidBody solidShard(solidkit::Rng& r, const Vec3& size, float mass = 0.0f) {
    PropPiece p;
    PropShape s;
    s.kind = PropShapeKind::Hull;
    for (int i = 0; i < 10; ++i) s.points.push_back(r.in(1.0f) * size);
    p.shapes.push_back(s);
    p.material = PhysMat::Brick;
    p.mass = mass;
    RigidBody b;
    makeBody(p, Vec3(), Quat::identity(), b);
    return b;
}

static int solidAwake(Scene& z) {
    int n = 0;
    for (int i = 0; i < z.pw.rigids().bodyCount(); ++i) n += z.pw.rigids().body(i).awake;
    return n;
}

static void solidPour(Scene& sc, int n, float over) {
    solidkit::Rng r(11);
    for (int i = 0; i < n; ++i) {
        RigidBody b = i % 7 == 6 ? solidShard(r, Vec3(0.16f, 0.08f, 0.12f)) : solidkit::thing(i % 7, Vec3());
        b.q = r.turn();
        b.v = r.in(1.0f);
        b.x = Vec3(r.range(-over, over), 0.5f + 0.09f * (float)i, r.range(-over, over));
        sc.pw.rigids().addBody(b);
    }
}

static void sceneSolidHeap(Scene& sc) {
    sc.world.setGround(0.0f);
    for (int k = 0; k < 4; ++k) {
        const float s = (k & 1) ? 1.7f : -1.7f;
        sc.world.addBox(k < 2 ? Vec3(s, 0.12f, 0) : Vec3(0, 0.12f, s), k < 2 ? Vec3(0.1f, 0.12f, 1.8f) : Vec3(1.8f, 0.12f, 0.1f));
    }
    sc.world.build();
    sc.pw.init(&sc.world, 0);
    solidPour(sc, 150, 0.7f);
    sc.shots = { 0.6f, 1.5f, 2.5f, 4.0f, 6.0f, 10.0f };
    sc.focus = Vec3(0, 0.45f, 0);
    sc.camDist = 4.4f; sc.camHeight = 2.0f;
    sc.report = [](Scene& z, FILE* f, float t) { std::fprintf(f, "t=%5.2f  awake %d of 150\n", t, solidAwake(z)); };
}

static void sceneSolidStacks(Scene& sc) {
    using namespace solidkit;
    sc.world.setGround(0.0f);
    sc.world.build();
    sc.pw.init(&sc.world, 0);
    RigidSet& rs = sc.pw.rigids();
    auto crate = [&](const Vec3& at, const Vec3& half, float mass) {
        RigidBody b;
        b.half = half; b.x = at; b.friction = 0.5f; b.restitution = 0.0f;
        rigidSetMass(b, mass);
        rs.addBody(b);
    };
    for (int i = 0; i < 20; ++i) crate(Vec3(-3.4f, 0.15f + 0.3f * (float)i, 0), Vec3(0.2f, 0.15f, 0.2f), 12.0f);
    for (int k = 0; k < 10; ++k)
        for (int i = 0; i < 10 - k; ++i) crate(Vec3(0.42f * ((float)i - 0.5f * (float)(9 - k)), 0.15f + 0.3f * (float)k, 0), Vec3(0.2f, 0.15f, 0.2f), 12.0f);
    for (int i = 0; i < 8; ++i) {
        RigidBody b = thing(kDrum, Vec3());
        b.placeModel(Vec3(2.9f, 0.2f + 0.4f * (float)i, 0), Quat::rotX(0.5f * PI));
        rs.addBody(b);
    }
    for (int i = 0; i < 5; ++i) {
        RigidBody b = thing(kStool, Vec3());
        b.placeModel(Vec3(3.7f, 0.45f * (float)i, 0), Quat::rotY(0.3f * (float)i));
        rs.addBody(b);
    }
    for (int i = 0; i < 4; ++i) crate(Vec3(4.6f, 0.1f + 0.2f * (float)i, 0), Vec3(0.2f, 0.1f, 0.2f), 2.0f);
    crate(Vec3(4.6f, 1.05f, 0), Vec3(0.25f), 100.0f);
    sc.tick = [](Scene& z, float t) {
        if (t < 4.0f - 1.0e-4f || z.pw.rigids().body(z.pw.rigids().bodyCount() - 1).shape == RigidShapeKind::Sphere) return;
        RigidBody b;
        b.shape = RigidShapeKind::Sphere;
        b.radius = 0.25f; b.friction = 0.5f; b.restitution = 0.2f;
        b.x = Vec3(0.4f, 1.0f, -2.5f); b.v = Vec3(0, 1.5f, 10);
        rigidSetMass(b, 80.0f);
        z.pw.rigids().addBody(b);
    };
    sc.shots = { 0.1f, 3.9f, 4.3f, 4.6f, 5.5f, 9.0f };
    sc.focus = Vec3(0.6f, 2.2f, 0);
    sc.camDist = 8.6f; sc.camHeight = 1.6f; sc.camAng = PI + 0.35f;
    sc.report = [](Scene& z, FILE* f, float t) { std::fprintf(f, "t=%5.2f  awake %d of %d\n", t, solidAwake(z), z.pw.rigids().bodyCount()); };
}

static void sceneSolidFall(Scene& sc) {
    sceneSolidStacks(sc);
    sc.shots = { 4.25f, 4.5f, 4.75f, 5.0f, 5.25f, 5.5f, 5.75f, 6.0f, 8.0f };
    sc.focus = Vec3(0.2f, 1.2f, 0);
    sc.camDist = 4.6f; sc.camHeight = 1.0f; sc.camAng = PI + 0.3f;
}

static void sceneSolidSlide(Scene& sc) {
    static const PhysMat mats[] = { PhysMat::Ice, PhysMat::Steel, PhysMat::Wood, PhysMat::Glass, PhysMat::Brick, PhysMat::Rubber };
    const Quat q = Quat::rotX(32.0f * DEG2RAD);
    sc.world.setGround(0.0f);
    sc.world.setGroundMaterial((uint8_t)PhysMat::Concrete);
    sc.world.addOBox(rotate(q, Vec3(0, -0.1f, 0)) + Vec3(0, 1.6f, 0), Vec3(2.2f, 0.1f, 2.8f), q, (uint8_t)PhysMat::Concrete);
    sc.world.build();
    sc.pw.init(&sc.world, 0);
    for (int i = 0; i < 6; ++i) {
        RigidBody b;
        b.half = Vec3(0.18f, 0.12f, 0.18f);
        b.q = q;
        b.x = rotate(q, Vec3(-1.75f + 0.7f * (float)i, 0.12f, -2.3f)) + Vec3(0, 1.6f, 0);
        b.material = (uint8_t)mats[i];
        rigidSetMass(b, 10.0f);
        sc.pw.rigids().addBody(b);
    }
    sc.shots = { 0.05f, 0.6f, 1.1f, 1.8f, 3.0f, 6.0f };
    sc.focus = Vec3(0, 1.3f, 0.3f);
    sc.camDist = 5.6f; sc.camHeight = 2.2f; sc.camAng = 0.7f;
    sc.report = [](Scene& z, FILE* f, float t) {
        std::fprintf(f, "t=%5.2f ", t);
        for (int i = 0; i < 6; ++i)
            std::fprintf(f, " %s (friction %.2f) at %.2f %.2f%s", physMaterial(mats[i]).name, physFriction(mats[i], PhysMat::Concrete),
                         z.pw.rigids().body(i).x.y, z.pw.rigids().body(i).x.z, z.pw.rigids().body(i).awake ? "" : " asleep");
        std::fprintf(f, "\n");
    };
}

static void sceneSolidBurst(Scene& sc) {
    solidkit::Rng r(4);
    sc.world.setNoGround();
    // All six sides of single triangles, facing in.
    auto quad = [&](const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d) { sc.world.addTri(a, b, c); sc.world.addTri(a, c, d); };
    const float s = 1.0f, h = 1.5f;
    quad(Vec3(-s, 0, -s), Vec3(-s, 0, s), Vec3(s, 0, s), Vec3(s, 0, -s));
    quad(Vec3(-s, 0, s), Vec3(-s, h, s), Vec3(s, h, s), Vec3(s, 0, s));
    quad(Vec3(-s, 0, -s), Vec3(-s, h, -s), Vec3(-s, h, s), Vec3(-s, 0, s));
    quad(Vec3(s, 0, s), Vec3(s, h, s), Vec3(s, h, -s), Vec3(s, 0, -s));
    quad(Vec3(s, 0, -s), Vec3(s, h, -s), Vec3(-s, h, -s), Vec3(-s, 0, -s));
    quad(Vec3(-s, h, -s), Vec3(s, h, -s), Vec3(s, h, s), Vec3(-s, h, s));
    sc.world.build();
    sc.pw.init(&sc.world, 0);
    RigidBody board;
    board.half = Vec3(0.3f, 0.45f, 0.01f);
    board.x = Vec3(-0.35f, 0.451f, 0.5f);
    board.q = Quat::rotY(0.3f);
    board.material = (uint8_t)PhysMat::Wood;
    rigidSetMass(board, 9.0f);
    sc.pw.rigids().addBody(board);
    sc.tick = [r](Scene& z, float t) mutable {
        RigidSet& rs = z.pw.rigids();
        if (t < 0.5f - 1.0e-4f || rs.bodyCount() > 1) return;
        for (int i = 0; i < 90; ++i) {
            RigidBody b = solidShard(r, Vec3(0.02f, 0.012f, 0.016f), 0.03f);
            if (i % 3 == 0) {
                b = RigidBody();
                b.half = Vec3(0.015f);
                b.material = (uint8_t)PhysMat::Brick;
                rigidSetMass(b, 0.03f);
            }
            b.x = Vec3(0.2f, 0.7f, -0.2f) + r.in(0.12f);
            b.v = normalize(r.in(1.0f)) * r.range(60.0f, 100.0f);
            b.w = r.in(60.0f);
            b.q = r.turn();
            rs.addBody(b);
        }
    };
    sc.shots = { 0.45f, 0.5f + 1.0f / 60.0f, 0.5f + 2.0f / 60.0f, 0.6f, 1.0f, 4.0f };
    sc.focus = Vec3(0, 0.55f, 0.2f);
    sc.camDist = 2.7f; sc.camHeight = 0.9f; sc.camAng = PI + 0.15f;
    sc.report = [](Scene& z, FILE* f, float t) {
        const RigidSet& rs = z.pw.rigids();
        int out = 0;
        float fastest = 0.0f;
        for (int i = 0; i < rs.bodyCount(); ++i) {
            const Vec3& p = rs.body(i).x;
            out += p.y < 0.0f || p.y > 1.5f || std::fabs(p.x) > 1.0f || std::fabs(p.z) > 1.0f;
            fastest = std::max(fastest, length(rs.body(i).v));
        }
        std::fprintf(f, "t=%5.3f  chunks %d, out of the room %d, fastest %.1f m/s, awake %d\n", t, rs.bodyCount() - 1, out, fastest, solidAwake(z));
    };
}

static void sceneSolidQuery(Scene& sc) {
    sceneSolidHeap(sc);
    sc.world.addOBox(Vec3(0.2f, 1.0f, -1.2f), Vec3(1.2f, 0.05f, 0.3f), Quat::rotZ(0.3f));
    sc.world.build();
    struct Mark { Vec3 a, b; float r; Vec3 col; };
    struct Own { std::vector<Mark> marks; GpuMesh box, ball; };
    auto own = std::make_shared<Own>();
    sc.gfxInit = [own](Scene&, Renderer& g) {
        SimpleMeshData md;
        buildUnitBox(md);
        own->box = g.createSimpleMesh(md.verts, md.idx);
        buildUnitSphere(md);
        own->ball = g.createSimpleMesh(md.verts, md.idx);
    };
    sc.gfxDone = [own](Scene&, Renderer&) { own->box.release(); own->ball.release(); };
    sc.gfxFrame = [own](Scene& z, Renderer&) {
        PhysQuery q;
        q.refresh(z.world, z.pw.rigids());
        own->marks.clear();
        const Vec3 moving(0.15f, 0.8f, 0.25f), still(0.2f, 0.4f, 0.95f);
        QueryFilter f;
        QueryHit h;
        for (int i = -9; i <= 9; ++i)
            for (int j = -9; j <= 9; ++j) {
                const Vec3 a(0.17f * (float)i, 2.4f, 0.17f * (float)j);
                if (!q.ray(a, a - Vec3(0, 3, 0), f, h)) continue;
                own->marks.push_back({ h.point, h.point + h.normal * 0.09f, 0.008f, h.body >= 0 ? moving : still });
            }
        // Balls of 8 cm from one side: where each stops, and its way.
        for (int i = -4; i <= 4; ++i) {
            const Vec3 a(0.3f * (float)i, 0.45f, -2.4f), way(0, 0, 4.0f);
            const bool hit = q.sweep(PhysQuery::ball(0.08f), a, way, f, h);
            const Vec3 e = a + way * (hit ? h.t : 1.0f);
            own->marks.push_back({ a, e, 0.005f, Vec3(0.95f, 0.75f, 0.1f) });
            own->marks.push_back({ e, e, 0.08f, Vec3(0.95f, 0.75f, 0.1f) });
        }
    };
    sc.gfxDraw = [own](Scene&, Renderer& g, bool shadow) {
        if (!shadow) g.setMaterial(Materials::polymer());
        for (const Mark& m : own->marks) {
            const Vec3 d = m.b - m.a;
            const float l = length(d);
            if (l < 1.0e-5f) g.drawStatic(own->ball, matScale(Vec3(m.r * 2.0f)) * matTranslate(m.a), m.col, shadow);
            else g.drawStatic(own->box, matScale(Vec3(m.r * 2.0f, l, m.r * 2.0f)) * matFromQuatPos(fromTo(Vec3(0, 1, 0), d / l), (m.a + m.b) * 0.5f), m.col, shadow);
        }
    };
    sc.shots = { 1.2f, 6.0f };
    sc.camDist = 4.0f; sc.camHeight = 2.4f; sc.camAng = PI + 0.6f;
}

static bool viewSolid(const std::string& name, Scene& sc) {
    if (name == "solid_heap") sceneSolidHeap(sc);
    else if (name == "solid_stacks") sceneSolidStacks(sc);
    else if (name == "solid_fall") sceneSolidFall(sc);
    else if (name == "solid_slide") sceneSolidSlide(sc);
    else if (name == "solid_burst") sceneSolidBurst(sc);
    else if (name == "solid_query") sceneSolidQuery(sc);
    else return false;
    return true;
}
