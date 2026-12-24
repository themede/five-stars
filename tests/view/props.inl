// =============================================================================
//  props.inl - phys_view scenes: things picked up, carried, thrown, pushed, floating and blown about.
//  Included by tests/phys_view.cpp after Scene and its helpers.
//
//  Things are drawn as the pieces they are described by, in their material's
//  colour. A person is a stick figure on the pusher's capsule, arms to what
//  they hold. Water is a net at its surface, to see what is under it.
//
//  Scenes:
//    props_carry   12 kg off the floor, round, over to a table and down on it
//    props_drag    a 70 kg cupboard dragged; next to it one of 300 kg that stays
//    props_throw   four people throw 145 g, 600 g, 7 kg and 20 kg; a dot every 1/20 s
//    props_push    a walk through cartons, against a 25 kg crate, up on a box
//    props_mess    somebody runs through a heap of things, somebody throws a
//                  crate at a pyramid of tins, a third jumps on to a table
//    props_parts   things of several pieces: a ball and a crate under tables, a chair on
//                  one, a hammer thrown end over end
//    props_float   a pool: crate, drum, plank, table, ball, cube, a raft with somebody on it
//    props_swell   the same on waves
//    props_sink    from under water: a leaky cabinet, a stone, a ball coming up
//    props_blast   2 kg in a yard, with a wall and a safe to hide behind
//    props_sound   a crate, a drum and a ball come down steps: a ball at every
//                  thud, as big as it is loud; red where it scrapes, green where it rolls
//
//@src src\phys\Prop.cpp src\phys\PhysMaterial.cpp src\phys\Hold.cpp src\phys\Pusher.cpp
//@src src\phys\Buoyancy.cpp src\phys\Blast.cpp src\phys\PhysEvents.cpp
// =============================================================================
#include "../phys_props_kit.h"
#include "../../src/phys/Blast.h"
#include "../../src/phys/Buoyancy.h"
#include "../../src/phys/Hold.h"
#include "../../src/phys/PhysEvents.h"
#include "../../src/phys/Pusher.h"

namespace propview {

struct Mark { Vec3 p; float r; Vec3 col; };

struct Person {
    Hold   hold;
    Pusher man;
    float  yaw = 0.0f, pitch = 0.0f;
    Vec3   coat = Vec3(0.20f, 0.33f, 0.55f);
    int    stage = 0;
    Vec3 dir() const { return Vec3(std::sin(yaw) * std::cos(pitch), std::sin(pitch), std::cos(yaw) * std::cos(pitch)); }
    Vec3 eye() const { return man.feet() + Vec3(0, 1.62f, 0); }
    void look() { hold.aim(eye(), dir(), 1.0f / 60.0f); }
    void lookAt(const Vec3& p) {
        const Vec3 d = p - eye();
        yaw = std::atan2(d.x, d.z);
        pitch = std::atan2(d.y, lengthXZ(d));
    }
};

struct Stage {
    PropWorld  props;
    Buoyancy   water;
    PhysEvents events;
    std::vector<std::unique_ptr<Person>> people;
    std::vector<Mark> marks;
    // water, if there is any
    bool  wet = false;
    float level = 0.0f, amp = 0.0f, k = 0.5f, half = 5.0f;
    Vec3  mid;
    double now = 0.0;
    GpuMesh box, sphere, tube;
    DynMesh net;
    std::vector<SimpleVertex> vs;
    std::vector<uint32_t> is;

    static bool sea(void* u, float x, float, double t, WaterAt& w) {
        const Stage& s = *(const Stage*)u;
        w = WaterAt();
        w.height = s.level;
        w.fade = s.k;
        if (s.amp > 0.0f) {
            const float om = std::sqrt(9.81f * s.k), p = s.k * x - (float)std::fmod(om * t, 2.0 * 3.14159265358979);
            w.height += s.amp * std::sin(p);
            w.vel = Vec3(s.amp * om * std::sin(p), -s.amp * om * std::cos(p), 0);
        }
        return true;
    }
    Person& person(const Vec3& at, float yaw = 0.0f) {
        people.push_back(std::make_unique<Person>());
        Person& p = *people.back();
        p.hold.init(props);
        p.man.init(props, at);
        p.man.setHold(&p.hold);
        p.yaw = yaw;
        return p;
    }
    void leave() {
        for (auto& p : people) { p->man.shutdown(); p->hold.shutdown(); }
        events.shutdown();
        water.shutdown();
        props.shutdown();
        box.release(); sphere.release(); tube.release(); net.release();
    }
};

static Vec3 colourOf(PhysMat m) {
    switch (m) {
    case PhysMat::Plank: case PhysMat::Wood: case PhysMat::Chipboard: return Vec3(0.62f, 0.44f, 0.26f);
    case PhysMat::Cardboard: return Vec3(0.66f, 0.52f, 0.36f);
    case PhysMat::SheetSteel: return Vec3(0.30f, 0.44f, 0.52f);
    case PhysMat::Steel: case PhysMat::Iron: return Vec3(0.24f, 0.26f, 0.29f);
    case PhysMat::Rubber: return Vec3(0.75f, 0.30f, 0.12f);
    case PhysMat::Plastic: return Vec3(0.80f, 0.74f, 0.20f);
    case PhysMat::Stone: case PhysMat::Brick: return Vec3(0.52f, 0.46f, 0.42f);
    default: return Vec3(0.6f, 0.6f, 0.6f);
    }
}

static void stick(Renderer& g, const Stage& s, const Vec3& a, const Vec3& b, float d, const Vec3& col, bool shadow) {
    const float L = length(b - a);
    if (L < 1e-4f) return;
    g.drawStatic(s.tube, matScale(Vec3(d, L, d)) * matFromQuatPos(fromTo(Vec3(0, 1, 0), (b - a) / L), (a + b) * 0.5f), col, shadow);
    g.drawStatic(s.sphere, matScale(Vec3(d)) * matTranslate(a), col, shadow);
    g.drawStatic(s.sphere, matScale(Vec3(d)) * matTranslate(b), col, shadow);
}

static void drawPerson(Renderer& g, const Stage& s, const Person& p, float alpha, bool shadow) {
    const Vec3 f = p.man.feet(alpha), side(std::cos(p.yaw), 0, -std::sin(p.yaw)), up(0, 1, 0);
    const Vec3 fw(std::sin(p.yaw), 0, std::cos(p.yaw));
    // Legs that walk by the ground they have covered.
    const float go = dot(p.man.vel() - p.man.carried(), fw), swing = clampf(go * 0.22f, -0.35f, 0.35f) * std::sin((f.x + f.z) * 4.5f);
    const Vec3 hip = f + up * 0.92f, neck = f + up * 1.46f;
    const Vec3 dark(0.13f, 0.14f, 0.18f), skin(0.78f, 0.58f, 0.46f);
    stick(g, s, hip + side * 0.09f, f + side * 0.10f + fw * swing + up * 0.05f, 0.14f, dark, shadow);
    stick(g, s, hip - side * 0.09f, f - side * 0.10f - fw * swing + up * 0.05f, 0.14f, dark, shadow);
    stick(g, s, hip, neck - up * 0.08f, 0.30f, p.coat, shadow);
    g.drawStatic(s.sphere, matScale(Vec3(0.21f, 0.25f, 0.23f)) * matTranslate(f + up * 1.64f), skin, shadow);
    const int b = p.hold.body();
    for (int k = -1; k <= 1; k += 2) {
        const Vec3 sh = neck + side * (0.21f * (float)k) - up * 0.06f;
        Vec3 hand = sh - up * 0.55f + fw * (0.05f - (float)k * swing * 0.6f);
        if (b >= 0) {
            const RigidBody& o = s.props.phys().rigids().body(b);
            const Vec3 x = transformPoint(s.props.matrix(p.hold.prop(), alpha), s.props.massOf(s.props.type(p.hold.prop())).com);
            // To the side of it they stand at.
            const float w = o.shape == RigidShapeKind::Box || o.shape == RigidShapeKind::Compound ? std::min(std::min(o.half.x, o.half.z), 0.28f) : o.radius;
            hand = x + side * (w * (float)k) - fw * (w * 0.6f);
            if (p.hold.state() == HoldState::Drag) hand = p.hold.grip() + side * (0.22f * (float)k);
            hand = sh + clampLength(hand - sh, 0.72f);
        }
        const Vec3 mid = (sh + hand) * 0.5f - up * std::sqrt(std::max(0.09f - 0.25f * lengthSq(hand - sh) * 0.7f, 0.0f)) * 0.7f;
        stick(g, s, sh, mid, 0.09f, p.coat, shadow);
        stick(g, s, mid, hand, 0.075f, skin, shadow);
    }
}

static void drawAll(Scene& sc, Renderer& g, Stage& s, bool shadow) {
    const float a = sc.pw.alpha();
    if (!shadow) g.setMaterial(Materials::wood());
    for (int i = 0; i < s.props.slots(); ++i) {
        const PropHandle h = s.props.at(i);
        if (!s.props.alive(h)) continue;
        const Mat4 m = s.props.matrix(h, a);
        for (const PropPiece& p : s.props.def(s.props.type(h)).pieces) {
            const Vec3 col = colourOf(p.material);
            for (const PropShape& q : p.shapes) {
                const Mat4 at = matFromQuatPos(q.q, q.c) * m;
                const float d = 2.0f * q.radius;
                if (q.kind == PropShapeKind::Sphere) {
                    g.drawStatic(s.sphere, matScale(Vec3(d)) * at, col, shadow);
                    g.drawStatic(s.tube, matScale(Vec3(d * 1.012f, d * 0.10f, d * 1.012f)) * at, col * 0.45f, shadow);
                } else if (q.kind == PropShapeKind::Capsule) {
                    g.drawStatic(s.tube, matScale(Vec3(d, q.half.y * 2.0f, d)) * at, col, shadow);
                    for (int k = -1; k <= 1; ++k) {
                        const Mat4 end = matTranslate(Vec3(0, q.half.y * (float)k, 0)) * at;
                        if (k) g.drawStatic(s.sphere, matScale(Vec3(d)) * end, col * 0.9f, shadow);
                        g.drawStatic(s.tube, matScale(Vec3(d * 1.03f, 0.03f, d * 1.03f)) * end, col * 0.6f, shadow);
                    }
                    g.drawStatic(s.box, matScale(Vec3(0.05f, q.half.y * 1.6f, d * 1.02f)) * at, Vec3(0.8f, 0.8f, 0.75f), shadow);
                } else {
                    g.drawStatic(s.box, matScale(q.half * 2.0f) * at, col, shadow);
                }
            }
        }
    }
    for (const auto& p : s.people) drawPerson(g, s, *p, a, shadow);
    if (shadow) return;
    if (!shadow) g.setMaterial(Materials::polymer());
    for (const Mark& m : s.marks) g.drawStatic(s.sphere, matScale(Vec3(2.0f * m.r)) * matTranslate(m.p), m.col, shadow);
    if (s.wet && !s.net.empty()) g.drawStatic(s.net.gpu(), Mat4::identity(), Vec3(1, 1, 1), shadow);
}

// The surface as a net of flat ribbons, half a metre to a mesh.
static void weave(Scene& sc, Stage& s) {
    s.vs.clear();
    s.is.clear();
    const Vec3 blue(0.10f, 0.42f, 0.72f);
    const int n = (int)(s.half * 2.0f / 0.5f);
    const double t = sc.pw.timeNow();
    auto H = [&](float x, float z) { WaterAt w; Stage::sea(&s, x, z, t, w); return Vec3(x, w.height, z); };
    for (int i = 0; i <= n; ++i)
        for (int j = 0; j < n; ++j) {
            const float u = -s.half + 0.5f * (float)i, v0 = -s.half + 0.5f * (float)j, v1 = v0 + 0.5f;
            addRod(s.vs, s.is, H(s.mid.x + u, s.mid.z + v0), H(s.mid.x + u, s.mid.z + v1), 0.014f, blue);
            addRod(s.vs, s.is, H(s.mid.x + v0, s.mid.z + u), H(s.mid.x + v1, s.mid.z + u), 0.014f, blue);
        }
}

static std::shared_ptr<Stage> open(Scene& sc) {
    auto s = std::make_shared<Stage>();
    sc.world.setGround(0.0f);
    sc.world.setGroundMaterial((uint8_t)PhysMat::Concrete);
    sc.bodies = false;
    sc.rods = false;
    sc.gfxInit = [s](Scene&, Renderer& g) {
        SimpleMeshData md;
        buildUnitBox(md);
        s->box = g.createSimpleMesh(md.verts, md.idx);
        buildUnitSphere(md);
        s->sphere = g.createSimpleMesh(md.verts, md.idx);
        buildUnitCylinder(md);
        s->tube = g.createSimpleMesh(md.verts, md.idx);
    };
    sc.gfxFrame = [s](Scene& c, Renderer& g) {
        if (!s->wet) return;
        weave(c, *s);
        s->net.upload(g, s->vs, s->is);
    };
    sc.gfxDraw = [s](Scene& c, Renderer& g, bool shadow) { drawAll(c, g, *s, shadow); };
    sc.gfxDone = [s](Scene&, Renderer&) { s->leave(); };
    return s;
}
static void start(Scene& sc, Stage& s) {
    sc.world.build();
    sc.pw.init(&sc.world, 2);
    s.props.init(sc.pw);
}
static void fill(Stage& s, float level) {
    s.wet = true;
    s.level = level;
    s.water.init(s.props, &Stage::sea, &s);
}

// ------------------------------------------------------------- by hand ----
static void carry(Scene& sc) {
    auto s = open(sc);
    sc.world.addBox(Vec3(2.6f, 0.375f, 0.4f), Vec3(0.4f, 0.375f, 0.7f), (uint8_t)PhysMat::Plank);
    start(sc, *s);
    const PropHandle h = s->props.spawn(props::block("load", Vec3(0.42f, 0.34f, 0.34f), PhysMat::Cardboard, 12.0f), Vec3(0, 0, 0.75f));
    s->person(Vec3());
    sc.focus = Vec3(1.1f, 0.85f, 0.4f);
    sc.camDist = 4.4f; sc.camHeight = 0.9f; sc.camAng = 2.9f;
    sc.shots = { 0.5f, 1.0f, 1.8f, 2.6f, 3.4f, 4.6f, 5.2f, 6.2f, 7.5f };
    sc.tick = [s, h](Scene&, float t) {
        Person& p = *s->people[0];
        if (t < 0.6f) p.lookAt(s->props.pos(h) + Vec3(0, 0.17f, 0));
        if (t >= 0.6f && p.stage == 0) { p.hold.grab(); p.stage = 1; }
        if (t > 0.7f) p.pitch = std::min(p.pitch + 1.6f / 60.0f, -0.25f);
        if (t > 1.8f) p.yaw = std::min(p.yaw + 2.5f / 60.0f, 0.5f * PI);
        if (t > 2.7f) p.man.want = p.man.feet().x < 1.86f ? Vec3(1.2f, 0, 0.10f) : Vec3();
        if (t > 4.8f && p.stage == 1) { p.hold.putDown(); p.stage = 2; }
        if (t > 6.3f) p.man.want = Vec3(-0.9f, 0, 0);
        p.look();
    };
    sc.report = [s, h](Scene&, FILE* f, float t) {
        const Person& p = *s->people[0];
        const Vec3 x = s->props.pos(h);
        std::fprintf(f, "t=%4.2f  hands %d  box %.2f %.2f %.2f  feet %.2f %.2f %.2f  on the arms %.0f N\n", t, (int)p.hold.state(),
                     x.x, x.y, x.z, p.man.feet().x, p.man.feet().y, p.man.feet().z, -p.hold.reaction().y);
    };
}

static void dragIt(Scene& sc) {
    auto s = open(sc);
    start(sc, *s);
    auto h = std::make_shared<std::vector<PropHandle>>();
    for (int i = 0; i < 2; ++i) {
        h->push_back(s->props.spawn(props::block(i ? "safe" : "cupboard", Vec3(0.8f, 1.3f, 0.5f), i ? PhysMat::Steel : PhysMat::Chipboard, i ? 300.0f : 70.0f),
                                    Vec3(i ? 1.8f : 0.0f, 0, 0.9f)));
        s->person(Vec3(i ? 1.8f : 0.0f, 0, 0));
    }
    sc.focus = Vec3(0.9f, 0.7f, -0.8f);
    sc.camDist = 4.9f; sc.camHeight = 1.4f; sc.camAng = 2.2f;
    sc.shots = { 0.5f, 1.5f, 2.5f, 3.5f, 4.5f, 6.0f };
    sc.tick = [s, h](Scene&, float t) {
        for (int i = 0; i < 2; ++i) {
            Person& p = *s->people[(size_t)i];
            if (t < 0.6f) p.lookAt(s->props.pos((*h)[(size_t)i]) + Vec3(0, 0.9f, 0));
            if (t >= 0.6f && !p.stage) { p.hold.grab(); p.stage = 1; }
            if (t > 0.8f) p.man.want = t < 4.6f ? Vec3(0, 0, -1.2f) : Vec3();
            p.look();
        }
    };
    sc.report = [s, h](Scene&, FILE* f, float t) {
        std::fprintf(f, "t=%4.2f ", t);
        for (int i = 0; i < 2; ++i)
            std::fprintf(f, " | thing at %.2f, person at %.2f, pulls %.0f N, hands %d", s->props.pos((*h)[(size_t)i]).z,
                         s->people[(size_t)i]->man.feet().z, length(s->people[(size_t)i]->hold.reaction()), (int)s->people[(size_t)i]->hold.state());
        std::fprintf(f, "\n");
    };
}

static void throwIt(Scene& sc) {
    auto s = open(sc);
    start(sc, *s);
    auto h = std::make_shared<std::vector<PropHandle>>();
    const PropDef d[4] = { props::ball("baseball", 0.037f, PhysMat::Rubber, 0.145f), props::ball("basketball", 0.12f, PhysMat::Rubber, 0.6f, 0.95f),
                           props::ball("shot", 0.06f, PhysMat::Iron, 7.26f), props::crate("crate", 0.6f) };
    for (int i = 0; i < 4; ++i) {
        h->push_back(s->props.spawn(d[i], Vec3(1.6f * (float)i, 0, 0.8f)));
        s->person(Vec3(1.6f * (float)i, 0, 0));
    }
    sc.focus = Vec3(2.4f, 1.0f, 4.5f);
    sc.camDist = 9.5f; sc.camHeight = 3.0f; sc.camAng = -1.25f;
    sc.shots = { 1.6f, 1.9f, 2.3f, 2.8f, 3.5f, 5.0f };
    sc.tick = [s, h](Scene&, float t) {
        for (int i = 0; i < 4; ++i) {
            Person& p = *s->people[(size_t)i];
            if (t < 0.5f) p.lookAt(s->props.pos((*h)[(size_t)i]) + Vec3(0, 0.05f, 0));
            if (t >= 0.5f && p.stage == 0) { p.hold.grab(); p.stage = 1; }
            if (t > 0.6f) { p.yaw = 0.0f; p.pitch = std::min(p.pitch + 2.0f / 60.0f, 0.35f); }
            if (t >= 1.7f && p.stage == 1) { p.hold.throwIt(p.dir()); p.stage = 2; }
            p.look();
            if (p.stage == 2 && (int)std::lround(t * 60.0f) % 3 == 0 && s->marks.size() < 400)
                s->marks.push_back({ transformPoint(s->props.matrix((*h)[(size_t)i]), s->props.massOf(s->props.type((*h)[(size_t)i])).com), 0.03f, Vec3(0.95f, 0.85f, 0.2f) });
        }
    };
    sc.report = [s, h](Scene& c, FILE* f, float t) {
        std::fprintf(f, "t=%4.2f ", t);
        for (int i = 0; i < 4; ++i) {
            const RigidBody& b = c.pw.rigids().body(s->props.body((*h)[(size_t)i]));
            std::fprintf(f, " | %.1f m out, %.1f m up, %.1f m/s", b.x.z, b.x.y, length(b.v));
        }
        std::fprintf(f, "\n");
    };
}

static void push(Scene& sc) {
    auto s = open(sc);
    start(sc, *s);
    // Three ways down the same yard.
    for (int i = 0; i < 9; ++i)
        s->props.spawn(props::block("carton", Vec3(0.4f, 0.3f, 0.4f), PhysMat::Cardboard, 0.8f), Vec3(-2.0f + 0.42f * (float)(i % 3 - 1), 0.3f * (float)(i / 3), 1.6f));
    const PropHandle c = s->props.spawn(props::crate(), Vec3(0, 0, 1.6f));
    s->props.spawn(props::block("low box", Vec3(0.7f, 0.28f, 0.7f), PhysMat::Plank, 40.0f), Vec3(2.0f, 0, 1.4f));
    s->props.spawn(props::block("anvil", Vec3(0.5f, 0.6f, 0.4f), PhysMat::Iron, 220.0f), Vec3(2.0f, 0, 3.2f));
    for (int i = 0; i < 3; ++i) s->person(Vec3(-2.0f + 2.0f * (float)i, 0, 0));
    s->people[1]->coat = Vec3(0.55f, 0.22f, 0.20f);
    s->people[2]->coat = Vec3(0.24f, 0.45f, 0.28f);
    sc.focus = Vec3(0, 0.6f, 2.2f);
    sc.camDist = 5.6f; sc.camHeight = 2.4f; sc.camAng = 2.55f;
    sc.shots = { 0.4f, 1.3f, 1.8f, 2.4f, 3.2f, 4.5f };
    sc.tick = [s](Scene&, float t) {
        for (auto& p : s->people) { p->man.want = t > 0.4f && t < 3.4f ? Vec3(0, 0, 1.4f) : Vec3(); p->look(); }
    };
    sc.report = [s, c](Scene&, FILE* f, float t) {
        std::fprintf(f, "t=%4.2f  people at z", t);
        for (auto& p : s->people) std::fprintf(f, " %.2f (up %.2f, %.0f N)", p->man.feet().z, p->man.feet().y, p->man.pushing());
        std::fprintf(f, "  crate %.2f\n", s->props.pos(c).z);
    };
}

// --------------------------------------------------------------- water ----
static void pool(Scene& sc, bool swell) {
    auto s = open(sc);
    start(sc, *s);
    s->half = 4.0f;
    fill(*s, 3.0f);
    if (swell) { s->amp = 0.35f; s->k = 2.0f * PI / 9.0f; }
    auto& w = s->props;
    w.spawn(props::crate(), Vec3(-2.6f, 3.6f, 1.6f), Quat::axisAngle(Vec3(1, 0, 0.4f), 0.5f));
    w.spawn(props::drum(), Vec3(-0.9f, 2.8f, 1.8f));
    w.spawn(props::board(), Vec3(1.2f, 3.4f, 2.2f), Quat::axisAngle(Vec3(0, 0, 1), 1.2f));
    w.spawn(props::table(), Vec3(2.6f, 2.7f, 0.4f), Quat::axisAngle(Vec3(1, 0, 0), 0.4f));
    w.spawn(props::ball("football", 0.11f, PhysMat::Plastic, 0.43f, 0.95f), Vec3(-2.6f, 1.6f, -0.3f));
    w.spawn(props::block("cube", Vec3(0.45f), PhysMat::Plank), Vec3(-1.3f, 3.0f, -0.4f), Quat::axisAngle(normalize(Vec3(1, 0, 0.6f)), 0.1f));
    const PropHandle raft = w.spawn(props::block("raft", Vec3(1.8f, 0.25f, 1.8f), PhysMat::Plank), Vec3(0.8f, 2.9f, -1.6f));
    Person& p = s->person(Vec3(0.9f, 3.16f, -1.6f));
    p.yaw = 2.0f;
    sc.focus = Vec3(0, 3.0f, 0.2f);
    sc.camDist = 5.4f; sc.camHeight = 2.1f; sc.camAng = 2.75f;
    sc.shots = { 0.1f, 0.6f, 1.2f, 2.0f, 4.0f, 8.0f };
    if (swell) sc.shots = { 3.0f, 3.6f, 4.2f, 4.8f, 6.5f, 9.0f };
    sc.tick = [s](Scene&, float) { for (auto& q : s->people) q->look(); };
    sc.report = [s, raft](Scene& c, FILE* f, float t) {
        std::fprintf(f, "t=%4.2f  under", t);
        int up = 0;
        for (int i = 0; i < s->props.slots(); ++i) {
            const PropHandle h = s->props.at(i);
            std::fprintf(f, "  %s %.2f", s->props.def(s->props.type(h)).name.c_str(), s->water.under(h));
            up += c.pw.rigids().body(s->props.body(h)).awake;
        }
        std::fprintf(f, "  awake %d  on the raft %d\n", up, s->people[0]->man.standingOn() == raft);
    };
}

static void sink(Scene& sc) {
    auto s = open(sc);
    start(sc, *s);
    s->half = 4.0f;
    fill(*s, 4.0f);
    const PropHandle c = s->props.spawn(props::cabinet("cabinet", 0.06f), Vec3(-0.6f, 3.9f, 0.9f), Quat::axisAngle(Vec3(1, 0, 0), -1.4f));
    s->props.spawn(props::block("stone", Vec3(0.35f, 0.25f, 0.3f), PhysMat::Stone), Vec3(1.8f, 5.2f, 0.3f), Quat::axisAngle(Vec3(0, 0, 1), 0.5f));
    const PropHandle b = s->props.spawn(props::ball("football", 0.11f, PhysMat::Plastic, 0.43f, 0.95f), Vec3(-2.2f, 0.3f, 0.2f));
    s->props.spawn(props::crate(), Vec3(0.8f, 5.0f, -1.2f), Quat::axisAngle(Vec3(1, 0.3f, 0), 0.6f));
    sc.focus = Vec3(0, 2.3f, 0);
    sc.camDist = 6.2f; sc.camHeight = 0.35f; sc.camAng = 2.9f;
    sc.shots = { 0.1f, 0.8f, 1.6f, 25.0f, 45.0f, 55.0f, 58.0f, 61.0f, 70.0f };
    sc.tick = [s](Scene&, float) {};
    sc.report = [s, c, b](Scene& k, FILE* f, float t) {
        const RigidBody& o = k.pw.rigids().body(s->props.body(c));
        std::fprintf(f, "t=%5.2f  cabinet: %.0f l in it, %.2f under, at %.2f m, %.2f m/s | ball at %.2f m\n", t, s->props.wet(c).inside * 1000.0f,
                     s->water.under(c), o.x.y, o.v.y, s->props.pos(b).y);
    };
}

// --------------------------------------------------------------- a bang ---
static void bang(Scene& sc) {
    auto s = open(sc);
    sc.world.addBox(Vec3(2.2f, 1.0f, 1.6f), Vec3(0.1f, 1.0f, 1.2f), (uint8_t)PhysMat::Brick);
    start(sc, *s);
    auto& w = s->props;
    for (int k = 0; k < 3; ++k) w.spawn(props::crate(), Vec3(-1.9f, 0.6f * (float)(k == 2), 0.65f * (float)(k == 1) + 0.3f * (float)(k == 2)));
    for (int k = 0; k < 3; ++k) w.spawn(props::drum(), Vec3(0.2f + 0.7f * (float)k, 0, -2.4f));
    for (int k = 0; k < 2; ++k) w.spawn(props::crate(), Vec3(2.8f, 0, 1.1f + 0.8f * (float)k));
    w.spawn(props::block("safe", Vec3(0.8f, 1.0f, 0.8f), PhysMat::Steel, 700.0f, 0.9f), Vec3(-0.4f, 0, 2.2f));
    w.spawn(props::block("carton", Vec3(0.4f, 0.3f, 0.4f), PhysMat::Cardboard, 0.8f), Vec3(-0.4f, 0, 3.0f));
    w.spawn(props::block("carton", Vec3(0.4f, 0.3f, 0.4f), PhysMat::Cardboard, 0.8f), Vec3(-1.9f, 0, 2.4f));
    w.spawn(props::table(), Vec3(2.2f, 0, -0.9f));
    w.spawn(props::block("door", Vec3(0.9f, 2.0f, 0.04f), PhysMat::Plank, 22.0f), Vec3(-1.9f, 0.01f, -1.8f), Quat::axisAngle(Vec3(0, 1, 0), 0.8f));
    auto gone = std::make_shared<bool>(false);
    sc.focus = Vec3(-0.6f, 0.4f, 0.6f);
    sc.camDist = 11.5f; sc.camHeight = 6.5f; sc.camAng = 2.4f;
    sc.shots = { 0.9f, 1.05f, 1.2f, 1.5f, 2.0f, 5.0f };
    s->marks.push_back({ Vec3(0, 0.15f, 0), 0.10f, Vec3(0.9f, 0.1f, 0.05f) });
    sc.tick = [s, gone](Scene&, float t) {
        if (t >= 1.0f && !*gone) { *gone = true; s->marks.clear(); blastProps(s->props, { Vec3(0, 0.15f, 0), 2.0f }); }
    };
    sc.report = [s](Scene& c, FILE* f, float t) {
        std::fprintf(f, "t=%4.2f ", t);
        for (int i = 0; i < s->props.slots(); ++i) {
            const RigidBody& b = c.pw.rigids().body(s->props.body(s->props.at(i)));
            std::fprintf(f, " %s %.1f m/s", s->props.def(s->props.type(s->props.at(i))).name.c_str(), length(b.v));
        }
        std::fprintf(f, "\n");
    };
}

// ------------------------------------------------- several pieces to it --
static void parts(Scene& sc) {
    auto s = open(sc);
    start(sc, *s);
    auto& w = s->props;
    w.spawn(props::table(), Vec3());
    w.spawn(props::crate("under", 0.5f), Vec3(0.15f, 0, 0));
    const PropHandle b = w.spawn(props::ball("football", 0.11f, PhysMat::Plastic, 0.43f, 0.95f), Vec3(-2.0f, 0, 1.6f));
    w.spawn(props::table("second"), Vec3(-2.0f, 0, 0));
    const PropHandle over = w.spawn(props::table("third"), Vec3(2.2f, 0, 0));
    const PropHandle h = w.spawn(props::hammer(), Vec3(-1.6f, 1.2f, -2.2f));
    const PropHandle c = w.spawn(propBuild("chair"), Vec3(-0.2f, 1.6f, 0), Quat::axisAngle(normalize(Vec3(1, 0.2f, 0.6f)), 0.7f));
    w.phys().rigids().body(w.body(b)).v = Vec3(0, 0, -2.6f);
    RigidBody& k = w.phys().rigids().body(w.body(h));
    k.v = Vec3(3.2f, 3.0f, 0);
    k.w = Vec3(0, 0, -9.0f);
    w.phys().rigids().body(w.body(over)).w = Vec3(0, 0, -2.6f);
    w.phys().rigids().body(w.body(over)).v = Vec3(1.7f, 0.4f, 0);
    sc.focus = Vec3(0.1f, 0.6f, -0.3f);
    sc.camDist = 6.0f; sc.camHeight = 2.4f; sc.camAng = 2.9f;
    sc.shots = { 0.02f, 0.15f, 0.3f, 0.45f, 0.6f, 0.75f, 1.0f, 1.5f, 5.0f };
    sc.tick = [](Scene&, float) {};
    sc.report = [s, b, h, c](Scene& v, FILE* f, float t) {
        int awake = 0;
        for (int i = 0; i < s->props.slots(); ++i) awake += v.pw.rigids().body(s->props.body(s->props.at(i))).awake;
        std::fprintf(f, "t=%4.2f  ball z %.2f, hammer at %.2f %.2f, chair at %.2f m, %d awake\n", t, s->props.pos(b).z, v.pw.rigids().body(s->props.body(h)).x.x,
                     v.pw.rigids().body(s->props.body(h)).x.y, v.pw.rigids().body(s->props.body(c)).x.y, awake);
    };
}

// ----------------------------------------------------------------- sound --
static void mess(Scene& sc) {
    auto s = open(sc);
    start(sc, *s);
    for (int i = 0; i < 24; ++i)
        s->props.spawn(props::block("carton", Vec3(0.4f, 0.3f, 0.4f), PhysMat::Cardboard, 0.8f), Vec3(-2.0f + 0.42f * (float)(i % 4 - 2), 0.3f * (float)(i / 8), 2.2f + 0.42f * (float)(i / 4 % 2)));
    s->props.spawn(props::crate(), Vec3(-1.9f, 0, 4.0f), Quat::axisAngle(Vec3(0, 1, 0), 0.4f));
    s->props.spawn(props::crate(), Vec3(-2.6f, 0, 4.2f));
    s->props.spawn(props::ball("football", 0.11f, PhysMat::Plastic, 0.43f, 0.95f), Vec3(-2.0f, 0, 1.5f));
    s->props.spawn(props::drum(), Vec3(-1.4f, 0, 5.2f));
    const PropHandle c = s->props.spawn(props::crate("small crate", 0.36f), Vec3(1.0f, 0.02f, 0.75f));
    for (int row = 0; row < 5; ++row)
        for (int i = 0; i < 5 - row; ++i)
            s->props.spawn(props::block("tin", Vec3(0.17f, 0.18f, 0.17f), PhysMat::SheetSteel, 1.3f, 0.9f), Vec3(1.0f + 0.2f * ((float)i - 0.5f * (float)(4 - row)), 0.181f * (float)row, 4.6f));
    s->props.spawn(props::table(), Vec3(3.4f, 0, 2.6f));
    s->person(Vec3(-2.0f, 0, -1.5f));
    s->person(Vec3(1.0f, 0, 0));
    s->person(Vec3(3.4f, 0, 0));
    s->people[1]->coat = Vec3(0.55f, 0.22f, 0.20f);
    s->people[2]->coat = Vec3(0.24f, 0.45f, 0.28f);
    sc.focus = Vec3(0.4f, 0.5f, 2.6f);
    sc.camDist = 7.4f; sc.camHeight = 3.2f; sc.camAng = 2.45f;
    sc.shots = { 0.4f, 1.3f, 1.7f, 2.0f, 2.3f, 2.7f, 3.2f, 4.0f, 6.0f };
    sc.tick = [s, c](Scene&, float t) {
        Person &a = *s->people[0], &b = *s->people[1], &d = *s->people[2];
        a.man.want = t > 0.5f && t < 2.8f ? Vec3(0, 0, 4.0f) : Vec3();
        if (t < 0.5f) b.lookAt(s->props.pos(c) + Vec3(0, 0.2f, 0));
        if (t >= 0.5f && b.stage == 0) { b.hold.grab(); b.stage = 1; }
        if (t > 0.6f) { b.yaw = 0.0f; b.pitch = std::min(b.pitch + 2.0f / 60.0f, 0.12f); }
        if (t >= 1.8f && b.stage == 1) { b.hold.throwIt(b.dir()); b.stage = 2; }
        d.man.want = t > 0.5f && d.man.feet().z < 2.6f ? Vec3(0, 0, 2.5f) : Vec3();
        if (d.stage == 0 && d.man.feet().z > 1.35f) { d.man.jump(4.2f); d.stage = 1; }
        for (auto& p : s->people) p->look();
    };
    sc.report = [s](Scene& w, FILE* f, float t) {
        std::fprintf(f, "t=%4.2f ", t);
        for (auto& p : s->people) std::fprintf(f, " | at %.2f up %.2f, %.1f m/s, %.0f N", p->man.feet().z, p->man.feet().y, length(p->man.vel()), p->man.pushing());
        int awake = 0;
        float fast = 0.0f;
        for (int i = 0; i < s->props.slots(); ++i) {
            const PropHandle h = s->props.at(i);
            if (h.index < 0) continue;
            const RigidBody& b = w.pw.rigids().body(s->props.body(h));
            awake += b.awake;
            fast = std::max(fast, length(b.v));
        }
        std::fprintf(f, " | awake %d, fastest %.1f m/s\n", awake, fast);
    };
}

static void sound(Scene& sc) {
    auto s = open(sc);
    for (int i = 0; i < 6; ++i)
        sc.world.addBox(Vec3(0, 0.09f * (float)(6 - i), -0.35f + 0.3f * (float)i), Vec3(2.4f, 0.09f * (float)(6 - i), 0.15f), (uint8_t)PhysMat::Stone);
    sc.world.addBox(Vec3(0, 0.63f, -1.3f), Vec3(2.4f, 0.63f, 0.8f), (uint8_t)PhysMat::Stone);
    start(sc, *s);
    s->events.init(s->props);
    const PropHandle c = s->props.spawn(props::crate("crate", 0.45f), Vec3(-1.5f, 1.35f, -0.9f), Quat::axisAngle(Vec3(1, 0.2f, 0), 0.4f));
    const PropHandle d = s->props.spawn(props::drum(), Vec3(0.4f, 1.56f, -0.9f), Quat::axisAngle(Vec3(0, 0, 1), 0.5f * PI));
    const PropHandle b = s->props.spawn(props::ball("basketball", 0.12f, PhysMat::Rubber, 0.6f, 0.95f), Vec3(1.8f, 1.5f, -0.9f));
    for (PropHandle h : { c, d, b }) sc.pw.rigids().body(s->props.body(h)).v = Vec3(0, 0, h == b ? 1.6f : 2.2f);
    auto n = std::make_shared<std::vector<int>>(6, 0);
    sc.focus = Vec3(0, 0.6f, 1.2f);
    sc.camDist = 5.4f; sc.camHeight = 2.6f; sc.camAng = 0.75f;
    sc.shots = { 0.1f, 0.5f, 0.9f, 1.4f, 2.2f, 5.0f };
    sc.tick = [s, n](Scene&, float) {
        for (const PhysEvent& e : s->events.events()) {
            ++(*n)[(size_t)e.kind];
            if (e.kind == PhysEventKind::Impact) s->marks.push_back({ e.at, 0.02f + 0.14f * physLoud(e.energy), Vec3(0.95f, 0.85f, 0.2f) });
        }
        s->events.clear();
        for (const PhysRub& r : s->events.rubs())
            if (s->marks.size() < 1500) s->marks.push_back({ r.at, 0.018f, r.rolling ? Vec3(0.15f, 0.8f, 0.2f) : Vec3(0.9f, 0.12f, 0.08f) });
    };
    sc.report = [s, n](Scene&, FILE* f, float t) {
        std::fprintf(f, "t=%4.2f  thuds %d  scrapes %d/%d  rolls %d/%d  going on:", t, (*n)[0], (*n)[1], (*n)[2], (*n)[3], (*n)[4]);
        for (const PhysRub& r : s->events.rubs()) std::fprintf(f, " %s %s %.2f m/s %.1f W", s->props.def(s->props.type(r.prop)).name.c_str(), r.rolling ? "rolls" : "scrapes", r.speed, r.power);
        std::fprintf(f, "\n");
    };
}

} // namespace propview

static bool viewProps(const std::string& name, Scene& sc) {
    if (name == "props_carry") propview::carry(sc);
    else if (name == "props_drag") propview::dragIt(sc);
    else if (name == "props_throw") propview::throwIt(sc);
    else if (name == "props_push") propview::push(sc);
    else if (name == "props_mess") propview::mess(sc);
    else if (name == "props_parts") propview::parts(sc);
    else if (name == "props_float") propview::pool(sc, false);
    else if (name == "props_swell") propview::pool(sc, true);
    else if (name == "props_sink") propview::sink(sc);
    else if (name == "props_blast") propview::bang(sc);
    else if (name == "props_sound") propview::sound(sc);
    else return false;
    return true;
}
