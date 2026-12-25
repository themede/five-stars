// =============================================================================
//  breaks.inl - phys_view scenes: crates, fences, benches and panes that come apart into their pieces.
//  Included by tests/phys_view.cpp after Scene and its helpers.
//
//  Scenes:
//    brk_fence   1.35 t at 30 km/h through a fence bay, from the boards' side
//    brk_run     the same at 50 km/h, slantwise, through a run of ten bays
//    brk_bench   the same at 30 km/h into a bench
//    brk_drop    a crate from 0.5 m and from 5 m, a cardboard box, a pallet
//    brk_glass   a 1 kg ball at 12 m/s into plain, tempered and laminated panes
//    brk_wall    the car at 40 km/h into a brick wall
//    brk_hang    a rail whose post was pulled out, a table with two legs gone,
//                a door without its latch
//    brk_block   the car at 30 km/h into a concrete block
//    brk_blast   a charge between a fence, a crate and a table
//
//  They run in a world of their own, so that the viewer does not draw its
//  boxes over them: what is seen is the pieces and the shards as they are.
// =============================================================================
#include "../../src/phys/Break.h"
#include "../phys_break_kit.h"

namespace breakview {

struct Show {
    StaticWorld st;
    PhysWorld   pw;
    BreakWorld  bw;                             // after pw: leaves the world before it goes
    std::vector<int> movers;                    // cars and balls: drawn as they collide
    GpuMesh box, ball;
    struct Heap { std::vector<SimpleVertex> v; std::vector<uint32_t> i; DynMesh mesh; } heap[4];     // wood, masonry, glass, metal and plastic
    std::map<std::string, int> happened;
    std::function<void(Show&, float)> act;
    breakkit::Car car;
    float stopZ = -2.0f;                        // where the driver brakes, m past the thing
    float worst = 0.0f;
    ~Show() { pw.removeHook(&car); }
};

static int bucket(PhysMat m) {
    switch (physMaterial(m).sound) {
    case MatSound::Wood: case MatSound::Cardboard: return 0;
    case MatSound::Hard: return 1;
    case MatSound::Glass: return 2;
    default: return 3;
    }
}

static Vec3 tint(PhysMat m, int piece, bool planted) {
    const float r = 0.92f + 0.16f * (float)((unsigned)piece * 2654435761u >> 24) / 255.0f;
    Vec3 c(0.55f, 0.55f, 0.58f);
    switch (m) {
    case PhysMat::Wood: c = Vec3(0.46f, 0.30f, 0.17f); break;
    case PhysMat::Plank: c = Vec3(0.68f, 0.50f, 0.30f); break;
    case PhysMat::Cardboard: c = Vec3(0.62f, 0.46f, 0.30f); break;
    case PhysMat::Brick: c = Vec3(0.56f, 0.24f, 0.17f); break;
    case PhysMat::Concrete: c = Vec3(0.60f, 0.60f, 0.58f); break;
    case PhysMat::Glass: c = Vec3(0.45f, 0.68f, 0.72f); break;
    case PhysMat::TemperedGlass: c = Vec3(0.50f, 0.72f, 0.66f); break;
    case PhysMat::Iron: c = Vec3(0.13f, 0.14f, 0.15f); break;
    case PhysMat::Plastic: c = Vec3(0.80f, 0.25f, 0.12f); break;
    default: break;
    }
    return c * (planted ? r : r * 1.12f);
}

static void solid(Show::Heap& h, const std::vector<Vec3>& p, const std::vector<std::vector<int>>& faces, const Vec3& at, const Quat& q, const Vec3& col) {
    Shard s;
    s.corners = p;
    s.faces = faces;
    std::vector<Vec3> pos, nrm;
    shardTriangles(s, pos, nrm);
    for (size_t i = 0; i < pos.size(); ++i) {
        SimpleVertex v;
        v.pos = at + rotate(q, pos[i]);
        v.nrm = rotate(q, nrm[i / (nrm.size() == pos.size() ? 1 : 3)]);
        v.col = col;
        h.i.push_back((uint32_t)h.v.size());
        h.v.push_back(v);
    }
}

static void boxOf(Show::Heap& h, const Vec3& c, const Quat& q, const Vec3& half, const Vec3& at, const Quat& r, const Vec3& col) {
    std::vector<Vec3> p;
    for (int k = 0; k < 8; ++k) p.push_back(c + rotate(q, Vec3(k & 1 ? half.x : -half.x, k & 2 ? half.y : -half.y, k & 4 ? half.z : -half.z)));
    static const std::vector<std::vector<int>> f = { { 0, 4, 6, 2 }, { 1, 3, 7, 5 }, { 0, 1, 5, 4 }, { 2, 6, 7, 3 }, { 0, 2, 3, 1 }, { 4, 5, 7, 6 } };
    solid(h, p, f, at, r, col);
}

static void remesh(Show& s) {
    for (Show::Heap& h : s.heap) { h.v.clear(); h.i.clear(); }
    s.bw.each([&](const BreakView& v) {
        Show::Heap& h = s.heap[bucket(v.mat)];
        const Vec3 col = tint(v.mat, v.piece, !v.loose);
        if (v.show < 0.3f) return;
        if (v.shard && v.grain > 0.0f) {
            static std::vector<Crumb> crumbs;
            crumbs.clear();
            shardCrumbs(*v.shard, v.grain, v.apart, crumbs);
            for (const Crumb& c : crumbs) boxOf(h, c.at, c.q, c.half, v.pos, v.rot, col);
        } else if (v.shard) { solid(h, v.shard->corners, v.shard->faces, v.pos, v.rot, col); }
        else if (v.whole)
            for (const PropShape& p : v.whole->shapes) {
                if (p.kind == PropShapeKind::Hull) {
                    std::vector<std::vector<int>> f;
                    propHullFaces(p.points, f);
                    std::vector<Vec3> at;
                    for (const Vec3& c : p.points) at.push_back(p.c + rotate(p.q, c));
                    solid(h, at, f, v.pos, v.rot, col);
                } else {
                    Vec3 c, half;
                    Quat q;
                    propShapeBox(p, c, q, half);
                    boxOf(h, c, q, half, v.pos, v.rot, col);
                }
            }
        if (v.web)
            for (size_t k = 0; k + 1 < v.web->size(); k += 2) {
                const Vec3 a = (*v.web)[k], b = (*v.web)[k + 1], d = b - a;
                const float l = length(d);
                if (l < 1.0e-4f) continue;
                boxOf(h, (a + b) * 0.5f, fromTo(Vec3(1, 0, 0), d / l), Vec3(0.5f * l, 0.0012f, 0.0045f), v.pos, v.rot, Vec3(0.95f, 0.98f, 1.0f));
            }
    });
}

static std::shared_ptr<Show> stage(Scene& sc) {
    auto s = std::make_shared<Show>();
    sc.world.setGround(0.0f);
    sc.world.build();
    sc.pw.init(&sc.world, 0);
    sc.rods = false;
    s->st.setGround(0.0f);
    s->pw.init(&s->st, 0);
    s->bw.init(s->pw, s->st);
    sc.gfxInit = [s](Scene&, Renderer& gfx) {
        SimpleMeshData md;
        buildUnitBox(md);
        s->box = gfx.createSimpleMesh(md.verts, md.idx);
        buildUnitSphere(md);
        s->ball = gfx.createSimpleMesh(md.verts, md.idx);
    };
    sc.gfxDone = [s](Scene&, Renderer&) { s->box.release(); s->ball.release(); };
    sc.tick = [s](Scene&, float t) {
        if (s->act) s->act(*s, t);
        if (s->car.body >= 0) s->car.brake |= s->pw.rigids().body(s->car.body).x.z < s->stopZ;
        for (int i = 0; i < 4; ++i) {
            s->pw.stepOnce();
            s->worst = std::max(s->worst, s->bw.stats().ms);
        }
        s->bw.frame(1.0f / 60.0f, Vec3(0, 1.7f, 0), Vec3(0, 0, 1));
        static const char* k[] = { "bonds gone", "bent", "pieces broken", "cracked", "held", "cleared" };
        for (const BreakEvent& e : s->bw.events) ++s->happened[k[e.kind]];
        s->bw.events.clear();
    };
    sc.gfxFrame = [s](Scene&, Renderer& gfx) {
        remesh(*s);
        for (Show::Heap& h : s->heap) if (!h.v.empty()) h.mesh.upload(gfx, h.v, h.i);
    };
    sc.gfxDraw = [s](Scene&, Renderer& gfx, bool shadow) {
        if (!shadow) gfx.setMaterial(Materials::gunmetal());
        for (int m : s->movers) {
            const RigidBody& b = s->pw.rigids().body(m);
            if (b.shape == RigidShapeKind::Sphere) gfx.drawStatic(s->ball, matScale(Vec3(2.0f * b.radius)) * b.matrix(), Vec3(0.7f, 0.1f, 0.1f), shadow);
            else gfx.drawStatic(s->box, matScale(b.half * 2.0f) * b.matrix(), Vec3(0.20f, 0.30f, 0.48f), shadow);
            for (int k = 0; k < 4 && m == s->car.body; ++k)
                gfx.drawStatic(s->ball, matScale(Vec3(0.22f, 0.62f, 0.62f)) * matTranslate(Vec3(k & 1 ? 0.78f : -0.78f, 0.31f - s->car.ride, k & 2 ? 1.30f : -1.30f)) * b.matrix(), Vec3(0.05f, 0.05f, 0.05f), shadow);
        }
        for (int k = 0; k < 4; ++k) {
            if (s->heap[k].v.empty()) continue;
            if (!shadow) gfx.setMaterial(k == 0 ? Materials::wood() : k == 1 ? Materials::concrete() : k == 2 ? Materials::polymer() : Materials::gunmetal());
            gfx.drawStatic(s->heap[k].mesh.gpu(), Mat4::identity(), Vec3(1, 1, 1), shadow);
        }
    };
    sc.report = [s](Scene&, FILE* f, float t) {
        std::fprintf(f, "t %.2f  loose %d", t, s->bw.looseCount());
        if (s->car.body >= 0) std::fprintf(f, "  car %.2f m/s", length(s->pw.rigids().body(s->car.body).v));
        int awake = 0;
        for (int i = 0; i < s->pw.rigids().bodyCount(); ++i) awake += s->pw.rigids().body(i).alive && s->pw.rigids().body(i).awake;
        std::fprintf(f, "  awake %d", awake);
        for (const auto& h : s->happened) std::fprintf(f, "  %s %d", h.first.c_str(), h.second);
        std::fprintf(f, "  worst step %.2f ms\n", s->worst);
    };
    return s;
}

// 1.35 t, as wide and high as a hatchback, on four springs. Past
// the thing it brakes.
static void addCar(Show& s, const Vec3& at, const Vec3& dir, float speed) {
    RigidBody b;
    b.half = Vec3(0.88f, 0.36f, 2.05f);
    b.q = fromTo(Vec3(0, 0, 1), dir);
    b.x = Vec3(at.x, s.car.ride, at.z);
    b.v = dir * speed;
    b.material = (uint8_t)PhysMat::SheetSteel;
    b.friction = 0.4f;
    rigidSetMass(b, 1350.0f);
    s.car.pw = &s.pw;
    s.car.st_ = &s.st;
    s.pw.addHook(&s.car);
    s.car.body = s.pw.rigids().addBody(b);
    s.movers.push_back(s.car.body);
}

static void addBall(Show& s, const Vec3& at, const Vec3& v, float r, float mass) {
    RigidBody b;
    b.shape = RigidShapeKind::Sphere;
    b.radius = r;
    b.half = Vec3(r);
    b.x = at;
    b.v = v;
    b.material = (uint8_t)PhysMat::Steel;
    b.friction = 0.4f;
    rigidSetMass(b, mass);
    s.movers.push_back(s.pw.rigids().addBody(b));
}

} // namespace breakview

static bool viewBreaks(const std::string& name, Scene& sc) {
    using namespace breakview;
    if (name.compare(0, 4, "brk_") != 0) return false;
    const std::shared_ptr<Show> s = stage(sc);
    BreakWorld& bw = s->bw;
    sc.name = name;
    sc.focus = Vec3(0, 0.7f, 0);
    sc.camDist = 5.5f;
    sc.camHeight = 1.9f;
    if (name == "brk_fence") {
        bw.add(propBuild("fence_bay"), Vec3());
        addCar(*s, Vec3(0, 0.62f, 3.6f), Vec3(0, 0, -1), 8.33f);
        sc.camAng = 0.75f;
        sc.shots = { 0.05f, 0.20f, 0.26f, 0.35f, 0.50f, 0.8f, 1.2f, 2.5f, 8.0f };
    } else if (name == "brk_run") {
        bw.add(propBuild("fence_run"), Vec3());
        const Vec3 d = normalize(Vec3(0.55f, 0, -1.0f));
        addCar(*s, Vec3(0, 0.62f, 0) - d * 4.5f, d, 13.9f);
        sc.camAng = 0.4f;
        sc.camDist = 6.5f;
        sc.camHeight = 2.4f;
        sc.shots = { 0.10f, 0.20f, 0.30f, 0.45f, 0.70f, 1.2f, 2.0f, 4.0f, 9.0f };
    } else if (name == "brk_bench") {
        bw.add(propBuild("bench"), Vec3());
        addCar(*s, Vec3(0.3f, 0.62f, 3.2f), Vec3(0, 0, -1), 8.33f);
        s->stopZ = 1.9f;                            // as soon as it hits
        sc.focus = Vec3(0, 0.5f, -4.5f);
        sc.camAng = 2.3f;
        sc.camDist = 6.5f;
        sc.shots = { 0.05f, 0.15f, 0.20f, 0.26f, 0.35f, 0.5f, 0.8f, 2.0f, 8.0f };
    } else if (name == "brk_drop") {
        bw.add(propBuild("crate"), Vec3(-2.4f, 0.5f, 0), Quat::rotY(0.3f));
        bw.add(propBuild("crate"), Vec3(-0.8f, 5.0f, 0), normalize(Quat::rotZ(0.5f) * Quat::rotX(0.4f)));
        bw.add(propBuild("cardboard_box"), Vec3(0.7f, 4.0f, 0), Quat::rotZ(0.6f));
        bw.add(propBuild("pallet"), Vec3(2.4f, 5.0f, 0), normalize(Quat::rotX(1.2f) * Quat::rotZ(0.3f)));
        sc.camAng = 0.15f;
        sc.camDist = 4.2f;
        sc.camHeight = 1.0f;
        sc.focus = Vec3(0, 0.5f, 0);
        sc.shots = { 0.30f, 0.95f, 1.0f, 1.05f, 1.15f, 1.4f, 2.0f, 4.0f, 9.0f };
    } else if (name == "brk_glass") {
        int k = 0;
        for (const char* w : { "window", "window_tempered", "window_laminated" }) {
            const float x = -1.4f + 1.4f * (float)k++;
            bw.add(propBuild(w), Vec3(x, -0.4f, 0));
            addBall(*s, Vec3(x + 0.12f, 1.12f, 1.2f), Vec3(0, 0.6f, -12.0f), 0.035f, 1.0f);
        }
        sc.camAng = 0.25f;
        sc.camDist = 2.9f;
        sc.camHeight = 0.5f;
        sc.focus = Vec3(0, 0.7f, 0);
        sc.shots = { 0.02f, 0.10f, 0.13f, 0.18f, 0.25f, 0.4f, 0.7f, 2.0f, 6.0f };
    } else if (name == "brk_wall") {
        bw.add(propBuild("brick_wall"), Vec3());
        addCar(*s, Vec3(0.2f, 0.62f, 3.6f), Vec3(0, 0, -1), 11.1f);
        sc.focus = Vec3(0, 0.5f, -1.2f);
        sc.camAng = 2.5f;
        sc.camDist = 5.0f;
        sc.shots = { 0.05f, 0.15f, 0.20f, 0.26f, 0.35f, 0.5f, 0.8f, 2.0f, 8.0f };
    } else if (name == "brk_hang") {
        const uint32_t f = bw.add(propBuild("fence_run"), Vec3(-1.0f, 0, -1.8f));
        const uint32_t t = bw.add(propBuild("table"), Vec3(0.2f, 0, 0));
        const uint32_t d = bw.add(propBuild("door"), Vec3(2.3f, 0, 0));
        (void)f; (void)t; (void)d;
        s->act = [f, t, d, done = 0](Show& w, float now) mutable {
            if (now > 1.2f && done == 1) {
                // And the post knocked off its nails.
                ++done;
                BreakBlow b;
                b.at = Vec3(-1.0f, 0.6f, -1.75f);
                b.dir = Vec3(0, 0, -1);
                b.mass = 60.0f; b.speed = 7.0f; b.reach = 0.02f; b.stiffness = 2.0e6f;
                w.bw.strike(b);
            }
            if (now > 0.3f && done == 0) {
                ++done;
                // A jack under the post, kicks at two legs, a boot at the lock.
                w.bw.pull(f, Vec3(-1.0f, 1.8f, -1.8f), Vec3(0, 3700.0f, 0));
                for (float z : { -0.325f, 0.325f }) {
                    BreakBlow b;
                    b.at = Vec3(0.2f - 0.58f, 0.35f, z);
                    b.dir = Vec3(1, 0, 0);
                    b.mass = 20.0f; b.speed = 9.0f; b.stiffness = 2.0e5f;
                    w.bw.strike(b);
                }
                BreakBlow b;
                b.at = Vec3(2.3f + 0.36f, 1.0f, -0.02f);
                b.dir = Vec3(0, 0, 1);
                b.mass = 10.0f; b.speed = 7.0f; b.stiffness = 1.0e5f;
                w.bw.strike(b);
            }
        };
        sc.focus = Vec3(-1.0f, 0.8f, -1.8f);
        sc.camAng = 0.1f;
        sc.camDist = 5.6f;
        sc.shots = { 0.20f, 0.35f, 0.5f, 0.7f, 1.0f, 1.5f, 2.5f, 5.0f, 9.0f };
    } else if (name == "brk_block") {
        bw.add(propBuild("concrete_block"), Vec3());
        addCar(*s, Vec3(0, 0.62f, 3.2f), Vec3(0, 0, -1), 8.33f);
        sc.camAng = 2.4f;
        sc.shots = { 0.05f, 0.15f, 0.25f, 0.5f, 1.0f, 3.0f };
    } else if (name == "brk_blast") {
        bw.add(propBuild("fence_bay"), Vec3(0, 0, -1.6f));
        bw.add(propBuild("crate"), Vec3(-1.5f, 0, 0.4f));
        bw.add(propBuild("table"), Vec3(1.4f, 0, 0.6f), Quat::rotY(0.4f));
        s->act = [done = false](Show& w, float now) mutable {
            if (now > 0.2f && !done) { done = true; w.bw.blast(Vec3(0, 0.2f, 0), 700.0f, 12.0f); }    // a kilogram of TNT
        };
        sc.camAng = 0.5f;
        sc.camDist = 7.5f;
        sc.camHeight = 2.6f;
        sc.shots = { 0.10f, 0.24f, 0.30f, 0.40f, 0.6f, 1.0f, 1.8f, 4.0f, 9.0f };
    } else {
        return false;
    }
    s->st.build();
    return true;
}
