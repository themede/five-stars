// =============================================================================
//  running.inl - phys_view scenes: axles, suspension, trailers, and what stops working when it is crushed.
//  Included by tests/phys_view.cpp after Scene and its helpers.
//
//  Scenes:
//    run_line   everything the running gear is tested on, laden, standing: a
//               box truck, a 26 t rigid, a bus, a 6x4 rig, a trailer by itself
//    run_tip    the 26 t rigid at 60 km/h, its wheel wound on until it goes
//               over: leaning, inner wheels off, on its way, on its side
//    run_rig    the 40 t rig round a tight circle at walking pace, from above:
//               blue is where the steer axle went, orange the trailer's middle one
//    run_jack   the same rig on a wet road, its trailer's brakes gone and the
//               tractor's wheels locked: it folds up
//    run_mech   three hatchbacks into a wall, at 30, at 60 and backwards at 50:
//               the lattice as rods, what CarMech watches green or red in it
//
//  Nothing here is a model: each part of the def is its box and each tyre a
//  cylinder where the chassis has it. A wheel that carries nothing is red.
// =============================================================================
#include "../veh_defs.h"
#include "../../src/phys/CarMech.h"
#include "../../src/vehicle/Coupling.h"

namespace runview {

struct Show {
    std::vector<std::unique_ptr<Vehicle>> v;
    Coupling rig;                              // v[0] and v[1], when joined; after them, so that it goes first
    std::vector<Vec3> lead, follow;            // trails on the road
    GpuMesh box, wheel;
    float ay = 0.0f;
};

static std::shared_ptr<Show> stage(Scene& sc) {
    auto s = std::make_shared<Show>();
    sc.world.setGround(0.0f);
    sc.world.build();
    sc.pw.init(&sc.world, 0);
    sc.gfxInit = [s](Scene&, Renderer& gfx) {
        SimpleMeshData md;
        buildUnitBox(md);
        s->box = gfx.createSimpleMesh(md.verts, md.idx);
        buildUnitCylinder(md);
        for (float y : { -0.5f, 0.5f })        // the sidewalls: the helper leaves the ends open
            for (int j = 0; j < 20; ++j) {
                const float a = TWO_PI * (float)j / 20.0f, b = TWO_PI * (float)(j + 1) / 20.0f;
                const Vec3 n(0.0f, y * 2.0f, 0.0f);
                pushTri(md, Vec3(0.0f, y, 0.0f), Vec3(0.5f * std::cos(a), y, 0.5f * std::sin(a)), Vec3(0.5f * std::cos(b), y, 0.5f * std::sin(b)), n, n, n);
            }
        s->wheel = gfx.createSimpleMesh(md.verts, md.idx);
    };
    sc.gfxDone = [s](Scene&, Renderer&) { s->box.release(); s->wheel.release(); };
    sc.gfxDraw = [s](Scene&, Renderer& gfx, bool shadow) {
        if (!shadow) gfx.setMaterial(Materials::concrete());
        for (const auto& v : s->v) {
            const VehicleDef& d = *v->def();
            for (const PartDef& p : d.parts) {
                Vec3 tint(0.55f, 0.57f, 0.60f);
                if (p.kind == PartKind::Cabin) tint = Vec3(0.30f, 0.45f, 0.62f);
                else if (p.kind == PartKind::CargoBox) tint = Vec3(0.80f, 0.79f, 0.74f);
                else if (p.kind == PartKind::Frame) tint = Vec3(0.25f, 0.25f, 0.27f);
                gfx.drawStatic(s->box, matScale(p.half * 2.0f) * matFromQuatPos(v->rotation(), v->position() + rotate(v->rotation(), d.toBody(p.center))), tint, shadow);
            }
            for (int i = 0; i < v->wheelCount(); ++i) {
                const WheelState& w = v->wheel(i);
                const AxleDef& a = d.axles[(size_t)(i / 2)];
                const Vec3 tint = w.load > 0.0f ? Vec3(0.10f, 0.10f, 0.11f) : Vec3(0.75f, 0.12f, 0.08f);
                for (int k = a.dual ? -1 : 0; k <= 1; k += 2) {
                    const Vec3 at = w.pos + rotate(w.rot, Vec3((float)k * 0.54f * a.tyreWidth, 0.0f, 0.0f));
                    gfx.drawStatic(s->wheel, matScale(Vec3(2.0f * a.tyreRadius, a.tyreWidth, 2.0f * a.tyreRadius)) * matFromQuatPos(w.rot * Quat::rotZ(0.5f * PI), at), tint, shadow);
                    if (!a.dual) break;
                }
            }
        }
        if (shadow) return;
        for (const Vec3& p : s->lead) gfx.drawStatic(s->box, matScale(Vec3(0.16f, 0.02f, 0.16f)) * matTranslate(p), Vec3(0.10f, 0.25f, 0.85f), false);
        for (const Vec3& p : s->follow) gfx.drawStatic(s->box, matScale(Vec3(0.16f, 0.02f, 0.16f)) * matTranslate(p), Vec3(0.90f, 0.40f, 0.05f), false);
    };
    return s;
}

static Vehicle& add(Show& s, VehicleDef d, float cargo) {
    d.cargo = cargo;
    s.v.push_back(std::make_unique<Vehicle>());
    s.v.back()->init(d);
    return *s.v.back();
}
static void cruise(const Vehicle& v, CarInput& in, float kmh) {
    const float e = kmh / 3.6f - lengthXZ(v.velocity());
    in.throttle = clampf(0.6f * e + 0.15f, 0.0f, 1.0f);
    if (e < -1.0f) in.brake = clampf(-0.15f * e, 0.0f, 0.4f);
}
static float leanOf(const Vehicle& v) { return std::asin(clampf(v.right().y, -1.0f, 1.0f)) * RAD2DEG; }

static void line(Scene& sc) {
    auto s = stage(sc);
    Vehicle& t = add(*s, vehicleDef("tractor"), 0.0f);
    Vehicle& b = add(*s, vehicleDef("semi_trailer"), 25100.0f);
    s->rig.join(t, b);
    s->rig.place(Vec3(-6.0f, 0.0f, 4.0f), 0.0f);
    add(*s, vehicleDef("tipper"), 13900.0f).place(Vec3(-1.5f, 0.0f, 2.0f), 0.0f);
    add(*s, vehicleDef("bus"), 6000.0f).place(Vec3(3.0f, 0.0f, 0.0f), 0.0f);
    add(*s, vehicleDef("box_truck"), 2800.0f).place(Vec3(7.0f, 0.0f, 2.0f), 0.0f);
    add(*s, vehicleDef("semi_trailer"), 25100.0f).place(Vec3(-11.0f, 0.0f, -2.0f), 0.0f);
    sc.tick = [s](Scene&, float) {
        CarInput in; in.handbrake = 1.0f;
        s->rig.update(1.0f / 60.0f, in);
        for (size_t i = 2; i < s->v.size(); ++i) s->v[i]->update(1.0f / 60.0f, in);
    };
    sc.shots = { 1.0f, 3.0f };
    sc.focus = Vec3(-2.0f, 1.0f, 0.0f);
    sc.camDist = 18.0f; sc.camHeight = 5.5f; sc.camAng = -0.45f; sc.camSpin = 1.0f;
    sc.report = [s](Scene&, FILE* f, float t0) {
        for (const auto& v : s->v) {
            std::fprintf(f, "t=%4.1f  %-12s %6.0f kg, axles t:", t0, v->def()->name.c_str(), v->spec.mass);
            for (int a = 0; a < v->axleCount(); ++a) std::fprintf(f, " %.2f", (v->wheel(2 * a).load + v->wheel(2 * a + 1).load) / 9810.0f);
            std::fprintf(f, "\n");
        }
    };
}

static void tip(Scene& sc) {
    auto s = stage(sc);
    Vehicle* v = &add(*s, vehicleDef("tipper"), 13900.0f);
    v->place(Vec3(), 0.0f);
    // Up to speed before the first frame.
    for (float t = 0.0f; t < 60.0f && v->speedKmh() < 60.0f; t += 1.0f / 60.0f) { CarInput in; in.throttle = 1.0f; v->update(1.0f / 60.0f, in); }
    auto lift = std::make_shared<float>(-1.0f);
    sc.tick = [s, v, lift](Scene& z, float t) {
        CarInput in; in.steer = std::min(0.03f * t, 1.0f);
        cruise(*v, in, 60.0f);
        if (v->up().y < 0.7f) in = CarInput();
        v->update(1.0f / 60.0f, in);
        s->ay = damp(s->ay, lengthXZ(v->velocity()) * v->angularVel().y / 9.81f, 4.0f, 1.0f / 60.0f);
        if (*lift < 0.0f && t > 1.0f && v->wheel(3).load <= 0.0f && v->wheel(5).load <= 0.0f) {
            *lift = t;
            z.shots = { 100.0f };
            z.shots = { t + 0.02f, t + 1.2f, t + 2.2f, t + 2.8f, t + 6.0f };
        }
        // From ahead, on the outside of the bend.
        const Vec3 f = v->forward();
        z.focus = Vec3(v->position().x, 1.5f, v->position().z);
        z.camAng = std::atan2(f.x, f.z) - 0.5f;
        z.groundAt = Vec3(v->position().x, 0.0f, v->position().z);
    };
    sc.shots = { 8.0f, 100.0f };
    sc.camDist = 11.0f; sc.camHeight = 1.6f;
    sc.report = [s, v](Scene&, FILE* f, float t) {
        float tyre = 1e9f, side = 1e9f;        // the lowest of its tyres, and of its boxes
        for (int i = 0; i < v->wheelCount(); ++i) {
            const Vec3 ax = rotate(v->wheel(i).rot, Vec3(1, 0, 0));
            const TyreSpec& y = v->axle(i / 2).tyre;
            tyre = std::min(tyre, v->wheel(i).pos.y - y.radius * std::sqrt(std::max(1.0f - ax.y * ax.y, 0.0f)) - 0.5f * y.width * std::fabs(ax.y));
        }
        for (const PartDef& p : v->def()->parts) for (int c = 0; c < 8; ++c) {
            const Vec3 at = p.center + Vec3(c & 1 ? p.half.x : -p.half.x, c & 2 ? p.half.y : -p.half.y, c & 4 ? p.half.z : -p.half.z);
            side = std::min(side, (v->position() + rotate(v->rotation(), v->def()->toBody(at))).y);
        }
        std::fprintf(f, "t=%5.2f  lowest tyre %.2f m, box %.2f m  %.0f km/h  %.2f g  lean %.1f deg  inner loads kN %.0f %.0f %.0f  outer %.0f %.0f %.0f\n", t, tyre, side, v->speedKmh(), s->ay, leanOf(*v),
                     v->wheel(1).load / 1000.0f, v->wheel(3).load / 1000.0f, v->wheel(5).load / 1000.0f,
                     v->wheel(0).load / 1000.0f, v->wheel(2).load / 1000.0f, v->wheel(4).load / 1000.0f);
    };
}

static void leaveTrail(Show& s, const Vehicle& a, const Vehicle& b) {
    auto mid = [](const Vehicle& v, int axle) { const Vec3 p = (v.wheel(2 * axle).pos + v.wheel(2 * axle + 1).pos) * 0.5f; return Vec3(p.x, 0.01f, p.z); };
    const Vec3 p = mid(a, 0), q = mid(b, 1);
    if (s.lead.empty() || length(p - s.lead.back()) > 0.3f) s.lead.push_back(p);
    if (s.follow.empty() || length(q - s.follow.back()) > 0.3f) s.follow.push_back(q);
}

static void rig(Scene& sc) {
    auto s = stage(sc);
    Vehicle* a = &add(*s, vehdefs::tractor42(), 0.0f);
    Vehicle* b = &add(*s, vehicleDef("semi_trailer"), 25680.0f);
    s->rig.join(*a, *b);
    s->rig.place(Vec3(), 0.0f);
    sc.tick = [s, a, b](Scene& z, float t) {
        CarInput in;
        in.steer = clampf((t - 3.0f) * 0.5f, 0.0f, 0.50f);
        cruise(*a, in, 9.0f);
        s->rig.update(1.0f / 60.0f, in);
        leaveTrail(*s, *a, *b);
        z.focus = Vec3(8.0f, 0.0f, 2.0f);
    };
    sc.shots = { 6.0f, 12.0f, 20.0f, 30.0f };
    sc.camDist = 6.0f; sc.camHeight = 27.0f; sc.camAng = PI;
    sc.report = [s, a](Scene&, FILE* f, float t) {
        std::fprintf(f, "t=%5.2f  %.1f km/h  bent %.1f deg  pin gap %.4f m  force on the trailer kN %.1f %.1f %.1f\n", t, a->speedKmh(), s->rig.angle() * RAD2DEG,
                     s->rig.gap(), s->rig.force().x / 1000.0f, s->rig.force().y / 1000.0f, s->rig.force().z / 1000.0f);
    };
}

static void jack(Scene& sc) {
    auto s = stage(sc);
    Vehicle* a = &add(*s, vehicleDef("tractor"), 0.0f);
    Vehicle* b = &add(*s, vehicleDef("semi_trailer"), 25100.0f);
    s->rig.join(*a, *b);
    s->rig.place(Vec3(), 0.0f);
    a->setGrip(0.45f); b->setGrip(0.45f);
    a->setAbs(false); b->spec.brakeTorque = 0.0f;
    for (float t = 0.0f; t < 90.0f && a->speedKmh() < 60.0f; t += 1.0f / 60.0f) { CarInput in; in.throttle = 1.0f; s->rig.update(1.0f / 60.0f, in); }
    sc.tick = [s, a, b](Scene& z, float t) {
        CarInput in;
        in.steer = 0.08f;
        if (t < 1.0f) cruise(*a, in, 60.0f); else in.brake = 1.0f;
        s->rig.update(1.0f / 60.0f, in);
        leaveTrail(*s, *a, *b);
        z.focus = Vec3(0.5f * (a->position().x + b->position().x), 0.0f, 0.5f * (a->position().z + b->position().z));
        z.groundAt = z.focus;
    };
    sc.shots = { 1.0f, 4.5f, 6.0f, 7.0f, 8.0f, 12.0f };
    sc.camDist = 9.0f; sc.camHeight = 19.0f; sc.camAng = -2.2f;
    sc.report = [s, a](Scene&, FILE* f, float t) {
        std::fprintf(f, "t=%5.2f  %.1f km/h  bent %.1f deg%s  pin gap %.4f m\n", t, a->speedKmh(), s->rig.angle() * RAD2DEG, s->rig.touchingCab() ? " against the cab" : "", s->rig.gap());
    };
}

// Three hatchbacks: into a wall at 30, at 60, and backwards at 50. The lattice
// as rods, and what CarMech keeps an eye on as boxes where it says they are:
// green whole, red broken.
struct Wrecks {
    CarHybrid car[3];
    CarMech mech[3];
    DynMesh rods;
    GpuMesh box;
    size_t told[3] = {};
};
static void mech(Scene& sc) {
    sc.world.setGround(0.0f);
    for (int i = 0; i < 3; ++i) sc.world.addBox(Vec3(3.4f * (float)(i - 1), 0.5f, 3.15f), Vec3(1.3f, 0.5f, 0.15f));
    sc.world.build();
    sc.pw.init(&sc.world, 0);
    auto w = std::make_shared<Wrecks>();
    for (int i = 0; i < 3; ++i) {
        CarHybrid& h = w->car[i];
        h.init(CarKind::Hatchback, sc.pw);
        h.addSystem(&w->mech[i]);
        h.place(Vec3(3.4f * (float)(i - 1), 0.0f, 0.3f), i == 2 ? PI : 0.0f);
        const float kmh[] = { 30.0f, 60.0f, 50.0f };
        h.car.setBodyState(h.car.position(), h.car.rotation(), Vec3(0.0f, 0.0f, kmh[i] / 3.6f), Vec3());
    }
    sc.gfxInit = [w](Scene&, Renderer& gfx) {
        SimpleMeshData md;
        buildUnitBox(md);
        w->box = gfx.createSimpleMesh(md.verts, md.idx);
    };
    sc.gfxFrame = [w](Scene&, Renderer& gfx) {
        std::vector<SimpleVertex> vs;
        std::vector<uint32_t> is;
        for (const CarHybrid& h : w->car)
            for (const Beam& b : h.body.beams)
                if (!b.broken && b.kind != BeamKind::Limit && b.kind != BeamKind::Support)
                    addRod(vs, is, h.body.pos(b.a), h.body.pos(b.b), 0.006f, Vec3(0.45f, 0.46f, 0.50f));
        w->rods.upload(gfx, vs, is);
    };
    sc.gfxDraw = [w](Scene&, Renderer& gfx, bool shadow) {
        if (!shadow) gfx.setMaterial(Materials::polymer());
        gfx.drawStatic(w->rods.gpu(), Mat4::identity(), Vec3(1, 1, 1), shadow);
        static const char* const names[] = { "radiator", "", "", "engine", "gearbox", "battery", "fuel_tank" };
        for (int i = 0; i < 3; ++i) for (int p = 0; p < 7; ++p) {
            const VehicleDef& d = w->car[i].def;
            if (!names[p][0] || !w->mech[i].has((MechPart)p)) continue;
            const Vec3 size = d.parts[(size_t)d.part(names[p])].half * 2.0f;
            gfx.drawStatic(w->box, matScale(size) * matFromQuatPos(w->car[i].car.rotation(), w->mech[i].place(w->car[i], (MechPart)p)),
                           w->mech[i].broken((MechPart)p) ? Vec3(0.80f, 0.06f, 0.04f) : Vec3(0.10f, 0.55f, 0.15f), shadow);
        }
    };
    sc.gfxDone = [w](Scene&, Renderer&) { w->rods.release(); w->box.release(); };
    sc.shots = { 0.01f, 0.2f, 1.5f, 1.52f };
    sc.tick = [](Scene& z, float t) { if (t > 1.505f) { z.camAng = 0.3f; z.camHeight = 7.0f; } };
    sc.focus = Vec3(0.0f, 0.6f, 1.0f);
    sc.camDist = 6.0f; sc.camHeight = 3.0f; sc.camAng = 1.1f;
    sc.report = [w](Scene&, FILE* f, float t) {
        for (int i = 0; i < 3; ++i) {
            const CarMech& m = w->mech[i];
            std::fprintf(f, "t=%5.2f  car %d  water %.2f oil %.2f fuel %.2f  %.0f rpm  strain:", t, i, m.coolant(), m.oil(), m.fuel(), w->car[i].car.out().engineRpm);
            for (int p = 0; p < 7; ++p) std::fprintf(f, " %.2f", m.strain((MechPart)p));
            std::fprintf(f, "\n");
        }
    };
}

} // namespace runview

static bool viewRunning(const std::string& name, Scene& sc) {
    if (name == "run_line") runview::line(sc);
    else if (name == "run_tip") runview::tip(sc);
    else if (name == "run_rig") runview::rig(sc);
    else if (name == "run_jack") runview::jack(sc);
    else if (name == "run_mech") runview::mech(sc);
    else return false;
    return true;
}
