// =============================================================================
//  lattice.inl - phys_view scenes: the lattice itself: how each vehicle folds, from every side.
//  Included by tests/phys_view.cpp after Scene and its helpers.
//
//  Scenes:
//    lat_row       everything on a frame the catalogue has, as its beams
//    lat_row_top   the same from above
//    lat_truck50   the box truck into a rigid wall at 50 km/h: from the side
//                  through the crash, then from above and from the front corner
//    lat_truck80   the same at 80
//    lat_truck80x  the same, beams only
//    lat_rear50    a car standing, 1100 kg at 50 km/h into its back (UN R153),
//                  seen from the barrier: the car comes at it backwards
//    lat_corner50  a car, a quarter of its nose into a wall at 50 km/h: from
//                  above in the crash, then its nose from the side, the front,
//                  the crushed corner and above
//    lat_corner50x the same, beams only
//    lat_scrape    a rail as high as the doors drawn along the side at 40 km/h,
//                  the car leaning 2 degrees into it
//    lat_glance    10 degrees into a long wall at 50 km/h
//    lat_poke      sideways at 8 km/h onto a post, the front door's middle
//                  Each: in the touch, then the side whole, the wing, the doors, the
//                  quarter close, and the side nothing touched
// =============================================================================
#include "../../src/game/VehicleShell.h"

struct LatticeShot {
    VehicleShell shell;
    CarLattice lat;
    SoftBody* car = nullptr;
    std::vector<Vec3> rest, x;
    Mat4 at;
    Vec3 mid;              // the cabin's middle
    float yaw = 0.0f, nose = 0.0f;
    int broken = 0;

    Vec3 look(float right, float up, float ahead) const {
        return mid + Vec3(std::cos(yaw), 0, -std::sin(yaw)) * right + Vec3(0, up, 0) + Vec3(std::sin(yaw), 0, std::cos(yaw)) * ahead;
    }
};

// Its lattice in the scene's world, drawn by its shell. `nose` is where it ends.
static std::shared_ptr<LatticeShot> latticeCar(Scene& sc, const VehicleDef& d, bool shell) {
    auto st = std::make_shared<LatticeShot>();
    auto car = std::make_unique<SoftBody>();
    if (!buildVehicleLattice(d, *car, st->lat)) return nullptr;
    st->rest = car->x;
    st->shell.build(d, usualPaint(d));
    st->shell.bind(*car, st->lat, st->rest);
    car->transform(Quat::identity(), Vec3(0.0f, d.totalCg().y, 0.0f));
    car->canSleep = false;
    st->nose = -1e9f;
    for (int i = 0; i < car->nodeCount(); ++i) st->nose = std::max(st->nose, car->pos(i).z + car->radius[(size_t)i]);
    st->car = car.get();
    sc.softs.push_back(std::move(car));
    auto pose = [st]() {
        Quat q; Vec3 c, c0;
        carSpaceNodes(*st->car, st->lat.cabin, st->rest, st->x, &q, &c, &c0);
        const Vec3 ahead = rotate(q, Vec3(0, 0, 1));
        st->yaw = std::atan2(ahead.x, ahead.z);
        st->mid = c;
        st->at = matTranslate(c0 * -1.0f) * matFromQuatPos(q, c);
    };
    pose();
    sc.rods = !shell;
    sc.skin = false;
    sc.gfxFrame = [st, pose, shell](Scene&, Renderer& gfx) {
        pose();
        if (!shell) return;
        int broken = 0;
        for (const Beam& b : st->car->beams) broken += b.broken;
        if (broken != st->broken) { st->shell.torn(*st->car); st->broken = broken; }
        st->shell.pose(st->x);
        st->shell.upload(gfx);
    };
    if (shell) {
        sc.gfxInit = [st](Scene&, Renderer& gfx) { st->shell.upload(gfx); };
        sc.gfxDone = [st](Scene&, Renderer&) { st->shell.release(); };
        sc.gfxDraw = [st](Scene&, Renderer& gfx, bool shadow) { st->shell.draw(gfx, st->at, Vec3(1, 1, 1), shadow); };
    }
    sc.report = [st](Scene&, FILE* f, float t) {
        std::fprintf(f, "t=%.2f  plastic %.0f kJ, %d beams torn, %.1f km/h\n", t, st->car->plasticWork() / 1000.0f, st->car->brokenBeams(),
                     length(st->car->momentum()) / st->car->mass() * 3.6f);
    };
    return st;
}

static void latticeRow(Scene& sc, bool top) {
    sc.world.setGround(0.0f);
    sc.world.build();
    sc.pw.init(&sc.world, 0);
    float x = 0.0f;
    for (const char* n : { "suv", "pickup", "box_truck", "tipper", "tractor", "semi_trailer", "bus" }) {
        const VehicleDef d = vehicleDef(n);
        auto car = std::make_unique<SoftBody>();
        CarLattice lat;
        if (!buildVehicleLattice(d, *car, lat)) continue;
        // Noses in line.
        car->transform(Quat::identity(), Vec3(x, d.totalCg().y, d.totalCg().z - d.zFront));
        car->sleep();
        sc.softs.push_back(std::move(car));
        x += 40.0f;
    }
    sc.skin = false;
    sc.groundHalf = 300.0f;
    for (size_t k = 0; k < sc.softs.size(); ++k) sc.shots.push_back((float)(k + 1) / 60.0f - 0.001f);    // one a frame
    // Close enough to see the beams: past the one in front there is only sky.
    sc.tick = [top](Scene& s, float t) {
        const size_t k = std::min((size_t)(t * 60.0f + 0.5f), s.softs.size() - 1);
        const SoftBody& b = *s.softs[k];
        Vec3 lo = b.pos(0), hi = lo;
        for (int i = 1; i < b.nodeCount(); ++i) { lo = minV(lo, b.pos(i)); hi = maxV(hi, b.pos(i)); }
        const Vec3 c = (lo + hi) * 0.5f;
        const float len = hi.z - lo.z;
        s.focus = c;
        s.rodThick = 0.002f * len + 0.004f;
        s.camAng = top ? HALF_PI : 0.75f;
        s.camDist = top ? 0.2f : 0.35f * len + 2.6f;
        s.camHeight = top ? 0.62f * len + 1.8f : 0.16f * len + 1.6f;
    };
}

static void latticeTruck(Scene& sc, float kmh, bool shell) {
    const VehicleDef d = vehicleDef("box_truck");
    auto st = latticeCar(sc, d, shell);
    if (!st) return;
    sc.world.setGround(0.0f);
    sc.world.addBox(Vec3(0.0f, 1.6f, st->nose + 0.51f), Vec3(2.4f, 1.6f, 0.5f));
    sc.world.build();
    sc.pw.init(&sc.world, 0);
    sc.pw.add(st->car);
    for (int i = 0; i < 240; ++i) {
        sc.pw.stepOnce();
        for (Vec3& v : st->car->v) v = v * 0.96f;
    }
    st->car->setVelocity(Vec3(0.0f, 0.0f, kmh / 3.6f));
    sc.shots = { 0.02f, 0.06f, 0.12f, 2.00f, 2.04f, 2.08f };
    sc.rodThick = 0.016f;
    sc.tick = [st](Scene& s, float t) {
        s.focus = st->look(0.0f, 0.1f, t < 2.02f ? -1.0f : 0.2f);
        s.camAng = -HALF_PI; s.camDist = 7.0f; s.camHeight = 0.6f;
        if (t > 2.02f) { s.camAng = st->yaw - 0.01f; s.camDist = 0.5f; s.camHeight = 7.0f; }
        if (t > 2.06f) { s.camAng = st->yaw - 0.95f; s.camDist = 4.6f; s.camHeight = 1.9f; }
    };
}

static void latticeRear(Scene& sc) {
    const VehicleDef d = vehicleDef("hatch");
    auto st = latticeCar(sc, d, true);
    if (!st) return;
    float back = 1e9f;
    for (int i = 0; i < st->car->nodeCount(); ++i) back = std::min(back, st->car->pos(i).z - st->car->radius[(size_t)i]);
    sc.world.setGround(0.0f);
    sc.world.addBox(Vec3(0.0f, 0.575f, back - 0.51f), Vec3(1.25f, 0.4f, 0.5f));
    sc.world.build();
    sc.pw.init(&sc.world, 0);
    sc.pw.add(st->car);
    for (int i = 0; i < 120; ++i) sc.pw.stepOnce();
    st->car->setVelocity(Vec3(0.0f, 0.0f, -50.0f / 3.6f));
    sc.shots = { 0.02f, 0.06f, 0.12f, 0.50f, 0.54f, 0.58f };
    // What pushed the car a frame ago slowed the barrier, and we ride on that
    // (phys_car's rearHit does it by the step).
    auto was = std::make_shared<float>(st->car->momentum().z), ab = std::make_shared<float>(0.0f);
    sc.tick = [st, was, ab](Scene& s, float t) {
        SoftBody& b = *st->car;
        const float frame = 1.0f / 60.0f, push = b.momentum().z - *was + b.mass() * *ab * frame;
        *was = b.momentum().z;
        *ab = -push / (1100.0f * frame);
        for (int i = 0; i < b.nodeCount(); ++i) b.addForce(i, Vec3(0.0f, 0.0f, -*ab * frame / s.pw.stepDt * b.nmass[(size_t)i]));
        s.focus = st->look(0.0f, 0.0f, -0.7f);
        s.camAng = -HALF_PI; s.camDist = 5.2f; s.camHeight = 0.7f;
        if (t > 0.52f) { s.camAng = st->yaw + 0.01f; s.camDist = 0.4f; s.camHeight = 5.6f; }
        if (t > 0.56f) { s.camAng = st->yaw + PI + 0.6f; s.camDist = 3.6f; s.camHeight = 2.4f; }
    };
}

static void latticeCorner(Scene& sc, bool shell) {
    const VehicleDef d = vehicleDef("hatch");
    auto st = latticeCar(sc, d, shell);
    if (!st) return;
    sc.world.setGround(0.0f);
    sc.world.addBox(Vec3(-3.225f, 1.0f, st->nose + 0.51f), Vec3(2.775f, 1.0f, 0.5f));      // x -6 .. -0.45, as corner50
    sc.world.build();
    sc.pw.init(&sc.world, 0);
    sc.pw.add(st->car);
    for (int i = 0; i < 120; ++i) sc.pw.stepOnce();
    st->car->setVelocity(Vec3(0.0f, 0.0f, 50.0f / 3.6f));
    sc.shots = { 0.04f, 0.12f, 1.20f, 1.24f, 1.28f, 1.32f };
    sc.tick = [st](Scene& s, float t) {
        const float y = st->yaw;
        s.focus = st->look(0.0f, 0.0f, 0.6f);
        s.camAng = y; s.camDist = 0.4f; s.camHeight = 5.4f;
        if (t > 1.0f) { s.focus = st->look(0.0f, 0.1f, 0.9f); s.camAng = y - HALF_PI; s.camDist = 4.0f; s.camHeight = 0.5f; }
        if (t > 1.22f) { s.camAng = y; s.camDist = 4.2f; }
        if (t > 1.26f) { s.camAng = y - 0.8f; s.camDist = 3.8f; s.camHeight = 1.4f; }
        if (t > 1.30f) { s.camAng = y; s.camDist = 0.4f; s.camHeight = 4.4f; }
    };
}

// What only the outside of a car should feel, on the car as the game has it.
static void latticeSide(Scene& sc, const std::string& what) {
    const bool rail = what == "scrape", glance = what == "glance";
    const float side = 0.91f, nose = 2.2f;    // the hatch's lit side and its front
    if (rail) sc.world.addCapsule(Vec3(side + 0.03f, 0.76f, nose + 0.3f), Vec3(side + 0.03f, 0.76f, nose + 3.0f), 0.10f);
    else if (glance) sc.world.addBox(Vec3(side + 1.0f, 0.5f, nose + 5.3f), Vec3(0.5f, 0.5f, 5.0f));
    else sc.world.addCapsule(Vec3(side + 0.12f, 0.0f, 0.25f), Vec3(side + 0.12f, 2.0f, 0.25f), 0.08f);
    auto st = kitWreck(sc, "hatch");
    if (!st) return;
    CarHybrid* h = sc.hybrid.get();
    const float a = (rail ? 2.0f : glance ? 10.0f : 0.0f) * DEG2RAD, v = (rail ? 40.0f : glance ? 50.0f : 8.0f) / 3.6f;
    // Turned, its corner stands further out than its side: it is to come at them from beside.
    h->place(Vec3(rail ? -0.10f : glance ? -0.45f : 0.0f, 0.0f, 0.0f), a);
    h->car.setBodyState(h->car.position(), h->car.rotation(), rail || glance ? Vec3(std::sin(a) * v, 0, std::cos(a) * v) : Vec3(v, 0, 0), Vec3());
    const float end = 1.6f;
    sc.shots = { rail || glance ? 0.25f : 0.15f, end, end + 0.04f, end + 0.08f, end + 0.12f, end + 0.16f };
    sc.tick = [h, end, away = !rail && !glance](Scene& s, float t) {
        const Vec3 fw = h->car.forward(), rt = h->car.right(), at = h->car.position() + Vec3(0, 0.05f, 0);
        const float y = std::atan2(fw.x, fw.z);
        if (away && t > 0.6f) s.world.disable(0);    // to see what the post left
        s.focus = at + fw * 0.4f;
        s.camAng = y + 0.9f; s.camDist = 4.4f; s.camHeight = 1.5f;
        if (t > end - 0.02f) { s.focus = at; s.camAng = y + HALF_PI; s.camDist = 3.9f; s.camHeight = 0.6f; }
        if (t > end + 0.02f) { s.focus = at + rt * 0.9f + fw * 1.1f; s.camAng = y + 0.5f; s.camDist = 1.9f; s.camHeight = 0.5f; }
        if (t > end + 0.06f) { s.focus = at + rt * 0.9f + fw * 0.2f; s.camAng = y + 0.22f; s.camDist = 1.5f; s.camHeight = 0.25f; }
        if (t > end + 0.10f) { s.focus = at + rt * 0.9f - fw * 0.8f; s.camAng = y + 2.8f; s.camDist = 1.9f; s.camHeight = 0.4f; }
        if (t > end + 0.14f) { s.focus = at; s.camAng = y - 0.8f; s.camDist = 4.6f; s.camHeight = 1.4f; }
    };
    const auto say = sc.report;
    sc.report = [say, h](Scene& s, FILE* f, float t) {
        say(s, f, t);
        for (size_t p = 0; p < h->lat.groups.size(); ++p) {
            int n = 0;
            float deep = 0.0f;
            for (const SoftFold& d : h->body.folds)
                if (d.press > 0.0f && d.group == (int)p && std::fabs(d.gap - d.flat) > 0.005f) { ++n; deep = std::max(deep, std::fabs(d.gap - d.flat)); }
            if (n) std::fprintf(f, "    %s: %d dents, to %.0f mm\n", h->lat.groups[p].name.c_str(), n, deep * 1000.0f);
        }
    };
}

static bool viewLattice(const std::string& name, Scene& sc) {
    if (name == "lat_row") latticeRow(sc, false);
    else if (name == "lat_row_top") latticeRow(sc, true);
    else if (name == "lat_truck50") latticeTruck(sc, 50.0f, true);
    else if (name == "lat_truck80") latticeTruck(sc, 80.0f, true);
    else if (name == "lat_truck80x") latticeTruck(sc, 80.0f, false);
    else if (name == "lat_rear50") latticeRear(sc);
    else if (name == "lat_corner50") latticeCorner(sc, true);
    else if (name == "lat_corner50x") latticeCorner(sc, false);
    else if (name == "lat_scrape" || name == "lat_glance" || name == "lat_poke") latticeSide(sc, name.substr(4));
    else return false;
    return !sc.shots.empty();
}
