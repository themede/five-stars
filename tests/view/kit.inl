// =============================================================================
//  kit.inl - phys_view scenes: every vehicle as its parts and slots, plain panels and models in them.
//  Included by tests/phys_view.cpp after Scene and its helpers.
//
//  Scenes:
//    kit_row     the whole catalogue standing in a row, then its groups closer:
//                cars, light ones, trucks, tractor with its trailer and the bus
//    kit_side    the same from the side, nose to tail, in colour and then black
//                on the sky: a class has to be told by its outline alone
//    kit_parts   six of them taken apart, every part moved away from what it
//                is held to
//    kit_one_X   vehicle X of the catalogue close up: from ahead, from behind,
//                and with all it has standing open
//    kit_skin    what is in assets/vehicles worn: models and pictures in slots
//                of six vehicles, then each close up
//    kit_break   a rally car half its width into a wall at 64 km/h, lights on, as
//                the game would have it (CrashShell): what bends, hangs, falls
//                off, cracks and goes dark
//    kit_side_on a hatchback side on into a post at 60 km/h: glass
//    kit_shed    doors, bonnet, bumper and a wheel off at 40 km/h, then how they lie
//    kit_crash   a hatchback into the edge of a wall at 80 km/h, drawn by its
//                shell on its lattice. Its bonnet and left front door
//                are models put in those slots (striped), the rest is
//                plain panels: they have to go together
//
//@src src\game\VehicleShell.cpp
//@src src\game\VehicleSkin.cpp
//@src src\game\CrashShell.cpp
//@src src\phys\CarParts.cpp
//@src src\render\Gltf.cpp
//@src src\render\Json.cpp
//@src src\render\Surface.cpp
//@src src\game\VehiclePanels.cpp
//@src src\game\PanelKit.cpp
//@src src\phys\VehicleLattice.cpp
// =============================================================================
#include "../../src/game/CrashShell.h"
#include "../../src/game/VehicleShell.h"
#include "../../src/game/VehicleSkin.h"
#include "../../src/phys/VehicleLattice.h"

// The checkout's, found by where its shaders are.
static std::string kitAssets() {
    std::string s;
    for (const wchar_t* c = PM_SHADER_DIR; *c; ++c) s.push_back((char)*c);
    return s + "../assets/vehicles";
}

struct KitStage {
    struct Stand { VehicleShell shell; Vec3 at; float turn = 0.0f; int set = 0; };
    std::vector<std::unique_ptr<Stand>> stands;
    struct Look { std::vector<int> sets; Vec3 focus; float dist, height, ang; bool black; };
    std::vector<Look> looks;              // one a shot
    size_t now = 0;
    VehicleSkins skins;
    bool dressed = false;                 // what is added wears what is in its folder

    Stand& add(const std::string& name, const Vec3& at, int set, float turn = 0.0f) {
        stands.push_back(std::make_unique<Stand>());
        Stand& s = *stands.back();
        const VehicleDef d = vehicleDef(name);
        s.shell.build(d, usualPaint(d));
        if (dressed) {
            skins.load(d, kitAssets());
            skins.dress(s.shell);
            for (const std::string& n : skins.notes(name)) std::printf("%s\n", n.c_str());
        }
        s.at = at + Vec3(0.0f, d.cg.y, 0.0f);
        s.turn = turn;
        s.set = set;
        return s;
    }
};

static void kitStage(Scene& sc, std::shared_ptr<KitStage> st) {
    sc.world.setGround(0.0f);
    sc.world.build();
    sc.pw.init(&sc.world, 0);
    sc.rods = false;
    sc.groundHalf = 60.0f;
    const float each = 0.25f;             // s a shot: the picture settles after the camera jumps
    for (size_t i = 0; i < st->looks.size(); ++i) sc.shots.push_back(each * (float)(i + 1));
    sc.tick = [st, each](Scene& s, float t) {
        st->now = std::min((size_t)(t / each), st->looks.size() - 1);
        const KitStage::Look& l = st->looks[st->now];
        s.focus = l.focus; s.camDist = l.dist; s.camHeight = l.height; s.camAng = l.ang; s.camSpin = 0.0f;
    };
    sc.gfxInit = [st](Scene&, Renderer& gfx) { st->skins.upload(gfx); for (auto& s : st->stands) s->shell.upload(gfx); };
    sc.gfxDone = [st](Scene&, Renderer&) { for (auto& s : st->stands) s->shell.release(); st->skins.release(); };
    sc.gfxDraw = [st](Scene&, Renderer& gfx, bool shadow) {
        const KitStage::Look& l = st->looks[st->now];
        for (auto& s : st->stands)
            if (std::find(l.sets.begin(), l.sets.end(), s->set) != l.sets.end())
                s->shell.draw(gfx, matFromQuatPos(Quat::rotY(s->turn), s->at), l.black ? Vec3() : Vec3(1, 1, 1), shadow);
    };
}

// The trailer's pin over the tractor's fifth wheel.
static float kitHitchZ() {
    const VehicleDef tr = vehicleDef("tractor"), semi = vehicleDef("semi_trailer");
    return tr.parts[(size_t)tr.firstOf(PartKind::FifthWheel)].center.z - semi.parts[(size_t)semi.firstOf(PartKind::Hitch)].center.z;
}

static void sceneKitRow(Scene& sc) {
    auto st = std::make_shared<KitStage>();
    // Cars, light ones, trucks, the rig, the bus: each group together.
    const auto group = [](const std::string& n) {
        return n == "van" || n == "pickup" || n == "suv" ? 1 : n == "box_truck" || n == "tipper" ? 2 : n == "tractor" || n == "semi_trailer" ? 3 : n == "bus" ? 4 : 0;
    };
    std::vector<std::string> names = vehicleNames();
    std::stable_sort(names.begin(), names.end(), [&](const std::string& a, const std::string& b) { return group(a) < group(b); });
    float x = 0.0f;
    std::vector<float> at;
    for (const std::string& n : names) {
        const bool semi = n == "semi_trailer";
        const int set = group(n);
        if (semi) { at.push_back(at.back()); st->add(n, Vec3(at.back(), 0, kitHitchZ()), set); continue; }
        st->add(n, Vec3(x, 0, 0), set);
        at.push_back(x);
        x += vehicleDef(n).width + 1.3f;
    }
    // Stand back far enough to have them all in; then a group at a time.
    const float mid = 0.5f * at.back();
    st->looks.push_back({ { 0, 1, 2, 3, 4 }, Vec3(mid, 0.0f, -3.0f), 31.0f, 10.0f, 0.45f, false });
    auto closer = [&](int set, float dist, float height, float ang) {
        float lo = 1e9f, hi = -1e9f;
        for (auto& s : st->stands) if (s->set == set) { lo = std::min(lo, s->at.x); hi = std::max(hi, s->at.x); }
        st->looks.push_back({ { set }, Vec3(0.5f * (lo + hi), 0.8f, set == 3 ? -5.0f : 0.0f), dist, height, ang, false });
    };
    closer(0, 13.0f, 4.2f, 0.45f);
    closer(1, 7.0f, 2.4f, 0.60f);
    closer(1, 7.0f, 2.4f, PI - 0.60f);
    closer(2, 8.0f, 2.6f, 0.65f);
    closer(2, 8.5f, 2.6f, PI - 0.65f);
    closer(3, 13.5f, 3.6f, 0.90f);
    closer(4, 10.0f, 2.8f, 0.80f);
    kitStage(sc, st);
}

static void sceneKitSide(Scene& sc) {
    auto st = std::make_shared<KitStage>();
    // Nose to tail along Z, seen from the left.
    const std::vector<std::vector<std::string>> rows = { { "hatch", "sports", "muscle", "ev" }, { "van", "pickup", "suv" }, { "box_truck", "tipper", "bus" }, { "tractor", "semi_trailer" } };
    for (size_t r = 0; r < rows.size(); ++r) {
        float z = 0.0f, z0 = 0.0f;
        for (const std::string& n : rows[r]) {
            const VehicleDef d = vehicleDef(n);
            const bool semi = n == "semi_trailer";
            const float at = semi ? z0 + kitHitchZ() : z - d.zFront;
            st->add(n, Vec3(0, 0, at), (int)r);
            z0 = at;
            z = at + d.zFront - d.length - 1.2f;
        }
        const float half = -0.5f * z;
        for (int black = 0; black < 2; ++black)
            st->looks.push_back({ { (int)r }, Vec3(0, black ? 1.6f : 1.1f, -half), half * 1.13f + 1.2f, black ? -0.9f : 0.6f, -HALF_PI, black == 1 });
    }
    // Colour first, then the outlines.
    std::stable_partition(st->looks.begin(), st->looks.end(), [](const KitStage::Look& l) { return !l.black; });
    kitStage(sc, st);
}

static void sceneKitSkin(Scene& sc) {
    auto st = std::make_shared<KitStage>();
    st->dressed = true;
    const char* names[2][3] = { { "hatch", "sports", "rally" }, { "box_truck", "tipper", "tractor" } };
    for (int g = 0; g < 2; ++g) for (int k = 0; k < 3; ++k) st->add(names[g][k], Vec3((k - 1) * (g ? 4.4f : 3.0f), 0, 0), g);
    for (int k = 0; k < 3; ++k) for (int g = 0; g < 2; ++g) st->add(names[g][k], Vec3(), 2 + 2 * k + g);
    st->looks.push_back({ { 0 }, Vec3(0, 0.6f, 0), 8.0f, 2.2f, 0.55f, false });
    st->looks.push_back({ { 1 }, Vec3(0, 1.4f, 0), 12.0f, 3.0f, 0.55f, false });
    auto close = [&](int set, const Vec3& at, float dist, float height, float ang) { st->looks.push_back({ { set }, at, dist, height, ang, false }); };
    close(6, Vec3(-0.8f, 0.7f, 0.2f), 3.0f, 1.0f, -HALF_PI + 0.35f);       // the livery from the left ...
    close(6, Vec3(0.6f, 0.7f, 0.9f), 3.2f, 1.6f, 0.9f);                    // ... and from the right, ahead
    close(2, Vec3(0.75f, 0.35f, 1.2f), 1.6f, 0.5f, HALF_PI - 0.35f);       // the wheel
    close(4, Vec3(0, 0.8f, -1.6f), 2.6f, 1.2f, PI - 0.6f);                 // the spoiler
    close(3, Vec3(1.1f, 1.7f, -1.0f), 3.6f, 1.9f, HALF_PI - 0.5f);         // ribs and dirt
    close(5, Vec3(1.2f, 1.6f, -1.5f), 4.0f, 2.4f, HALF_PI + 0.45f);        // worn steel
    close(7, Vec3(1.0f, 0.8f, 0.2f), 3.4f, 1.3f, HALF_PI + 0.3f);          // brushed metal
    kitStage(sc, st);
}

// Every part away from what it is held to, the way it is off its middle.
static void kitApart(VehicleShell& sh, float by) {
    const VehicleDef& d = sh.def();
    for (size_t i = 1; i < d.parts.size(); ++i) {
        const PartDef &p = d.parts[i], &on = d.parts[(size_t)p.parent];
        Vec3 off = p.center - on.center;
        off = Vec3(off.x / std::max(on.half.x, 0.2f), off.y / std::max(on.half.y, 0.2f), off.z / std::max(on.half.z, 0.2f));
        if (p.kind == PartKind::Cabin || p.kind == PartKind::CargoBox || p.kind == PartKind::FlatBed) off = Vec3(0, 2.2f, 0);
        if (p.kind == PartKind::Seat || p.kind == PartKind::SteerWheel) off = off + Vec3(0, 3.0f, 0);
        if (p.kind == PartKind::Hood || p.kind == PartKind::Trunk) off = off + Vec3(0, 1.0f, 0);
        if (p.kind == PartKind::Axle) off = Vec3(0, -0.4f, 0);
        sh.hold((int)i, Quat::identity(), clampLength(off, 3.0f) * by);
    }
    for (int w = 0; w < d.wheelCount(); ++w) sh.hold((int)d.parts.size() + w, Quat::identity(), Vec3((w & 1) ? by : -by, 0, 0));
}

static void sceneKitParts(Scene& sc) {
    auto st = std::make_shared<KitStage>();
    const char* names[] = { "hatch", "pickup", "box_truck", "tractor", "semi_trailer", "bus" };
    int set = 0;
    for (const char* n : names) {
        KitStage::Stand& s = st->add(n, Vec3(0, 1.0f, 0), set);
        const float len = s.shell.def().length;
        kitApart(s.shell, 0.55f);
        const Vec3 mid(0, 2.0f, s.shell.def().zFront - 0.5f * len);
        s.at.z = 0.0f;
        st->looks.push_back({ { set++ }, mid, 2.6f + 0.72f * len, 1.6f + 0.22f * len, 0.85f, false });
    }
    kitStage(sc, st);
}

// What is hinged or slides, opened by hand as far as the def lets it.
static void kitOpen(VehicleShell& sh) {
    const VehicleDef& d = sh.def();
    for (size_t i = 0; i < d.parts.size(); ++i) {
        const PartJoint& j = d.parts[i].joint;
        if (j.open <= 0.0f) continue;
        if (j.kind == HoldKind::Hinged) sh.hold((int)i, Quat::axisAngle(normalize(j.axis), j.open), Vec3());
        if (j.kind == HoldKind::Sliding && !sh.roll((int)i, j.open)) sh.hold((int)i, Quat::identity(), normalize(j.axis) * j.open);
    }
}

static void sceneKitOne(Scene& sc, const std::string& name) {
    auto st = std::make_shared<KitStage>();
    const VehicleDef d = vehicleDef(name);
    if (d.axles.empty()) return;
    const float mid = d.zFront - 0.5f * d.length, dist = 1.6f + 0.95f * std::max(d.length, 1.4f * d.height);
    for (int k = 0; k < 2; ++k) st->add(name, Vec3(0, 0, -mid), k);
    kitOpen(st->stands[1]->shell);
    const Vec3 at(0, 0.45f * d.height, 0);
    st->looks.push_back({ { 0 }, at, dist, 0.9f + 0.25f * d.height, 0.75f, false });
    st->looks.push_back({ { 0 }, at, dist, 0.9f + 0.25f * d.height, PI + 0.75f, false });
    st->looks.push_back({ { 1 }, at, dist * 1.1f, 1.2f + 0.45f * d.height, 0.75f, false });
    st->looks.push_back({ { 1 }, at, dist * 1.1f, 1.2f + 0.45f * d.height, PI - 0.75f, false });
    kitStage(sc, st);
}

// Somebody's model of a flat part: a slab as big as its slot, striped, so its
// bending can be followed.
static ShellModel kitStriped(const VehicleDef& d, const VehicleSlot& s) {
    ShellModel m;
    m.material.roughness = 0.4f;
    const PartDef& p = d.parts[(size_t)s.part];
    const Vec3 mid = rotate(conjugate(s.rot), p.center - s.origin), h = p.half;
    const int ax = h.x < h.y && h.x < h.z ? 0 : h.y < h.z ? 1 : 2, n = 24;
    const Vec3 out = ax == 0 ? Vec3(1, 0, 0) : ax == 1 ? Vec3(0, 1, 0) : Vec3(0, 0, 1), u = ax == 0 ? Vec3(0, 0, 1) : Vec3(1, 0, 0), v = ax == 1 ? Vec3(0, 0, 1) : Vec3(0, 1, 0);
    for (int side = -1; side <= 1; side += 2)
        for (int j = 0; j < n; ++j) for (int i = 0; i < n; ++i) {
            const uint32_t base = (uint32_t)m.mesh.verts.size();
            for (int k = 0; k < 4; ++k) {
                const float a = -1.0f + 2.0f * (float)(i + (k == 1 || k == 2)) / n, b = -1.0f + 2.0f * (float)(j + (k >= 2)) / n;
                SimpleVertex x;
                x.pos = mid + rotate(p.rot, (u * a + v * b + out * (float)side) * h);
                x.nrm = rotate(p.rot, out * (float)side);
                x.col = (j / 3) % 2 ? Vec3(0.85f, 0.35f, 0.02f) : Vec3(0.80f, 0.80f, 0.76f);
                m.mesh.verts.push_back(x);
            }
            for (uint32_t k : { 0u, 1u, 2u, 0u, 2u, 3u }) m.mesh.idx.push_back(base + k);
        }
    return m;
}

static void sceneKitCrash(Scene& sc) {
    struct Crash { VehicleShell shell; CarLattice lat; SoftBody* car = nullptr; std::vector<Vec3> rest, x; Mat4 at; int broken = 0; float yaw = 0.0f; };
    auto st = std::make_shared<Crash>();
    const VehicleDef d = vehicleDef("hatch");
    auto car = std::make_unique<SoftBody>();
    if (!buildVehicleLattice(d, *car, st->lat)) return;
    st->rest = car->x;
    st->shell.build(d, usualPaint(d));
    st->shell.bind(*car, st->lat, st->rest);
    for (const char* n : { "hood", "door_fl" }) {
        const int s = st->shell.slot(n);
        if (s >= 0) st->shell.put(n, { kitStriped(d, st->shell.slots()[(size_t)s]) });
    }
    car->transform(Quat::identity(), Vec3(0.0f, d.totalCg().y, 0.0f));
    car->canSleep = false;
    float front = -1e9f;
    for (int i = 0; i < car->nodeCount(); ++i) front = std::max(front, car->pos(i).z + car->radius[(size_t)i]);
    sc.world.setGround(0.0f);
    sc.world.addBox(Vec3(-2.1f, 1.5f, front + 0.51f), Vec3(2.0f, 1.5f, 0.5f));      // to 10 cm left of the middle
    sc.world.build();
    sc.pw.init(&sc.world, 0);
    sc.pw.add(car.get());
    for (int i = 0; i < 120; ++i) sc.pw.stepOnce();
    car->setVelocity(Vec3(0.0f, 0.0f, 80.0f / 3.6f));
    st->car = car.get();
    sc.softs.push_back(std::move(car));
    sc.rods = false;
    sc.shots = { 0.004f, 0.05f, 0.10f, 0.40f, 1.0f, 1.2f, 1.4f, 1.6f };
    sc.tick = [st](Scene& s, float t) {
        Vec3 c;
        for (int i : st->lat.cabin) c += st->car->pos(i) * (1.0f / (float)st->lat.cabin.size());
        s.focus = c + Vec3(0, 0.1f, 0.6f);
        s.camDist = 4.6f; s.camHeight = 2.0f; s.camSpin = 0.0f;
        // The wall stands to its left, so from the right first; once it has
        // spun clear, round it: its left side, that corner, from above.
        s.camAng = t < 0.6f ? 0.9f : st->yaw + (t < 1.1f ? 0.9f : t < 1.3f ? -HALF_PI : t < 1.5f ? -0.8f : 0.35f);
        if (t > 1.5f) { s.camDist = 2.6f; s.camHeight = 4.2f; }
    };
    sc.gfxInit = [st](Scene&, Renderer& gfx) { st->shell.upload(gfx); };
    sc.gfxFrame = [st](Scene&, Renderer& gfx) {
        Quat q; Vec3 c, c0;
        carSpaceNodes(*st->car, st->lat.cabin, st->rest, st->x, &q, &c, &c0);
        int broken = 0;
        for (const Beam& b : st->car->beams) broken += b.broken;
        if (broken != st->broken) { st->shell.torn(*st->car); st->broken = broken; }
        st->shell.pose(st->x);
        st->shell.upload(gfx);
        st->at = matTranslate(c0 * -1.0f) * matFromQuatPos(q, c);
        const Vec3 ahead = rotate(q, Vec3(0, 0, 1));
        st->yaw = std::atan2(ahead.x, ahead.z);
    };
    sc.gfxDone = [st](Scene&, Renderer&) { st->shell.release(); };
    sc.gfxDraw = [st](Scene&, Renderer& gfx, bool shadow) { st->shell.draw(gfx, st->at, Vec3(1, 1, 1), shadow); };
    sc.report = [st](Scene&, FILE* f, float t) { std::fprintf(f, "t=%.2f  %d beams torn, shell posed in %.2f ms\n", t, st->broken, st->shell.lastPoseMs()); };
}

struct KitWreck {
    CarParts parts;
    CrashShell view;
    VehicleSkins skins;
    float drawn = 0.0f;                   // the time of the last picture
    size_t told = 0, heard = 0;
};

// Until the physics says so itself (CrashEventType::Scrape): what of the skin is
// at a wall x = `wall` and goes along it, the hardest pressed place of every
// half metre by half metre, once a tenth of a second.
static void kitRub(KitWreck& st, const CarHybrid& h, float wall, float z0, float z1) {
    struct Rub { float deep = 0.0f; int node = -1; };
    std::map<std::array<int, 2>, Rub> places;
    const Quat back = conjugate(h.car.rotation());
    const Vec3 v = h.car.velocity();
    if (std::fabs(v.z) < 0.5f) return;
    for (int i = 0; i < h.body.nodeCount(); ++i) {
        const Vec3 p = st.parts.nodePos(i);
        const float deep = p.x - wall + 0.05f;
        if (deep <= 0.0f || deep > 0.3f || p.z < z0 || p.z > z1) continue;
        const Vec3 c = rotate(back, p - h.car.position());
        Rub& r = places[{ (int)std::floor(c.z * 2.0f), (int)std::floor(c.y * 4.0f) }];
        if (deep > r.deep) r = { deep, i };
    }
    for (const auto& k : places) {
        CrashEvent e;
        e.type = CrashEventType::Scrape;
        e.index = k.second.node;
        e.point = st.parts.nodePos(k.second.node);
        e.dir = Vec3(0, 0, -v.z * 0.1f);
        e.value = 3000.0f * saturate(k.second.deep / 0.06f) * std::fabs(v.z) * 0.1f;
        st.view.tell(e);
    }
}

static std::shared_ptr<KitWreck> kitWreck(Scene& sc, const char* name) {
    sc.world.setGround(0.0f);
    sc.world.build();
    sc.pw.init(&sc.world, 0);
    auto st = std::make_shared<KitWreck>();
    sc.hybrid = std::make_shared<CarHybrid>();
    CarHybrid* h = sc.hybrid.get();
    if (!h->init(vehicleDef(name), sc.pw)) return nullptr;
    h->addSystem(&st->parts);
    h->place(Vec3(), 0.0f);
    st->view.build(*h, st->parts, usualPaint(h->def));
    st->skins.load(h->def, kitAssets());
    st->skins.dress(st->view.shell);
    st->view.lights(true, false);
    sc.rods = false;
    sc.ownWheels = true;
    sc.gfxInit = [st](Scene&, Renderer& gfx) { st->skins.upload(gfx); st->view.follow(0.0f); st->view.upload(gfx); };
    sc.gfxFrame = [st, h](Scene& s, Renderer& gfx) {
        const float now = (float)s.pw.timeNow();
        st->view.lights(true, h->input.brake > 0.0f);
        st->view.follow(now - st->drawn);
        st->drawn = now;
        for (; st->heard < h->events.size(); ++st->heard) st->view.tell(h->events[st->heard]);
        st->view.upload(gfx);
    };
    sc.gfxDone = [st](Scene&, Renderer&) { st->view.release(); st->skins.release(); };
    sc.gfxDraw = [st](Scene&, Renderer& gfx, bool shadow) { st->view.draw(gfx, Vec3(1, 1, 1), shadow); };
    sc.report = [st, h](Scene&, FILE* f, float t) {
        std::fprintf(f, "t=%5.3f  %.0f km/h, %d crumbs, followed in %.2f ms |", t, h->car.speedKmh(), (int)st->view.crumbs().size(), st->view.lastMs());
        for (; st->told < h->events.size(); ++st->told) {
            const CrashEvent& e = h->events[st->told];
            const char* what[] = { "", "", "loose", "off", "wheel off", "cracked", "burst", "lamp" };
            if (e.type >= CrashEventType::PartLoose && e.type <= CrashEventType::LampBroken) std::fprintf(f, " %s %s;", e.part >= 0 ? h->def.parts[(size_t)e.part].name.c_str() : "", what[(int)e.type]);
        }
        std::fprintf(f, "\n");
    };
    return st;
}

static void sceneKitBreak(Scene& sc) {
    sc.world.addBox(Vec3(-1.95f, 0.75f, 4.6f), Vec3(1.9f, 0.75f, 0.5f));
    if (!kitWreck(sc, "rally")) return;
    CarHybrid* h = sc.hybrid.get();
    h->car.setBodyState(h->car.position(), h->car.rotation(), Vec3(0, 0, 64.0f / 3.6f), Vec3());
    sc.shots = { 0.02f, 0.16f, 0.24f, 0.60f, 2.4f, 2.5f, 2.6f, 2.7f };
    sc.tick = [h](Scene& s, float t) {
        const Vec3 fw = h->car.forward();
        const float yaw = std::atan2(fw.x, fw.z);
        s.focus = h->car.position() + Vec3(0, 0.1f, 0) + fw * 0.6f;
        s.camDist = 4.8f; s.camHeight = 1.6f; s.camSpin = 0.0f;
        s.camAng = t < 1.0f ? 0.95f : yaw + (t < 2.45f ? 0.8f : t < 2.55f ? -0.8f : 0.3f);
        if (t > 2.55f) { s.focus = h->car.position() + fw * 0.9f + Vec3(0, 0.4f, 0); s.camDist = 2.3f; s.camHeight = 1.5f; }
        if (t > 2.65f) { s.camAng = yaw - 0.25f; }
    };
}

static void sceneKitSideOn(Scene& sc) {
    sc.world.addCapsule(Vec3(-1.9f, -0.5f, 0.3f), Vec3(-1.9f, 4.0f, 0.3f), 0.15f);
    if (!kitWreck(sc, "hatch")) return;
    CarHybrid* h = sc.hybrid.get();
    h->car.setBodyState(h->car.position(), h->car.rotation(), Vec3(-60.0f / 3.6f, 0, 0), Vec3());
    sc.shots = { 0.05f, 0.09f, 0.14f, 0.25f, 3.0f, 3.1f };
    sc.tick = [h](Scene& s, float t) {
        const Vec3 fw = h->car.forward();
        const float yaw = std::atan2(fw.x, fw.z);
        s.focus = h->car.position() + Vec3(0, 0.1f, 0);
        s.camDist = 4.0f; s.camHeight = 1.5f; s.camAng = t < 1.0f ? yaw - 0.75f : t < 3.05f ? yaw - 1.3f : yaw + 1.2f;
    };
}

static void sceneKitShed(Scene& sc) {
    auto st = kitWreck(sc, "hatch");
    if (!st) return;
    CarHybrid* h = sc.hybrid.get();
    h->car.setBodyState(h->car.position(), h->car.rotation(), Vec3(0, 0, 40.0f / 3.6f), Vec3());
    h->input.brake = 1.0f;
    sc.shots = { 0.10f, 0.30f, 0.60f, 5.0f, 5.1f, 5.2f, 5.3f, 5.4f };
    sc.tick = [h, st](Scene& s, float t) {
        CarParts& p = st->parts;
        if (st->told == 0 && t > 0.05f && p.state(h->def.part("door_fl")) == PartState::On) {
            for (const char* n : { "door_fl", "hood", "bumper_f" }) p.tearOff(h->def.part(n));
            p.tearWheel(1);
            p.unlatch(h->def.part("door_fr"));
            p.breakGlass(h->def.part("windscreen"));
            p.breakGlass(h->def.part("rear_window"));
        }
        s.focus = h->car.position() + Vec3(0, 0.1f, 0);
        s.camDist = 5.0f; s.camHeight = 1.9f; s.camAng = -0.8f;
        if (t < 5.05f) return;
        const int k = t < 5.15f ? 0 : t < 5.25f ? 1 : t < 5.35f ? 2 : 3;
        const char* n[] = { "door_fl", "hood", "bumper_f" };
        s.camDist = 2.4f; s.camHeight = 1.1f;
        if (k < 3) {
            Vec3 mid;
            const SoftBody* b = p.piece(h->def.part(n[k]));
            if (b) for (int i = 0; i < b->nodeCount(); ++i) mid += b->pos(i) / (float)b->nodeCount();
            s.focus = mid;
        } else if (p.wheelBody(1) >= 0) s.focus = s.pw.rigids().body(p.wheelBody(1)).x;
    };
}

// Along a concrete wall on its right, 12 degrees into it, at 60 km/h.
static void sceneKitScrape(Scene& sc, const char* name) {
    const VehicleDef d = vehicleDef(name);
    const float wall = 0.5f * d.width + 0.45f, z1 = 2.0f + 2.3f * d.length;
    sc.world.addBox(Vec3(wall + 0.5f, 0.5f, 0.5f * (2.0f + z1)), Vec3(0.5f, 0.5f, 0.5f * (z1 - 2.0f)));
    auto st = kitWreck(sc, name);
    if (!st) return;
    CarHybrid* h = sc.hybrid.get();
    const float a = 12.0f * PI / 180.0f;
    h->car.setBodyState(h->car.position(), Quat::axisAngle(Vec3(0, 1, 0), a), Vec3(std::sin(a), 0, std::cos(a)) * (60.0f / 3.6f), Vec3());
    sc.shots = { 0.30f, 0.50f, 4.0f, 4.1f, 4.2f, 4.3f };
    auto last = std::make_shared<float>(0.0f);
    sc.tick = [=](Scene& s, float t) {
        bool told = false;
        for (const CrashEvent& e : h->events) told |= e.type == CrashEventType::Scrape;
        if (t - *last >= 0.1f) { *last = t; if (!told) kitRub(*st, *h, wall, 2.0f, z1); }
        if (t > 0.9f + 0.05f * d.length) h->input.brake = 1.0f;
        const Vec3 fw = h->car.forward();
        const float yaw = std::atan2(fw.x, fw.z), len = 0.5f * d.length;
        const Vec3 side(fw.z, 0, -fw.x);              // its right
        s.focus = h->car.position() + Vec3(0, 0.1f, 0);
        s.camSpin = 0.0f;
        s.camDist = 4.0f + len; s.camHeight = 1.5f; s.camAng = yaw + (t < 1.0f ? -0.5f : 1.2f);
        if (t > 4.05f) { s.focus = h->car.position() + fw * (0.7f * len) + side * 0.6f; s.camDist = 2.4f; s.camHeight = 1.1f; s.camAng = yaw + 0.95f; }
        if (t > 4.15f) { s.focus = h->car.position() + side * 0.8f; s.camAng = yaw + 1.3f; }
        if (t > 4.25f) { s.focus = h->car.position() - fw * (0.7f * len) + side * 0.6f; s.camAng = yaw + 2.1f; }
    };
}

static bool viewKit(const std::string& name, Scene& sc) {
    if (name == "kit_row") sceneKitRow(sc);
    else if (name == "kit_side") sceneKitSide(sc);
    else if (name == "kit_parts") sceneKitParts(sc);
    else if (name == "kit_skin") sceneKitSkin(sc);
    else if (name == "kit_crash") sceneKitCrash(sc);
    else if (name == "kit_break") sceneKitBreak(sc);
    else if (name == "kit_side_on") sceneKitSideOn(sc);
    else if (name == "kit_shed") sceneKitShed(sc);
    else if (name.rfind("kit_scrape_", 0) == 0) sceneKitScrape(sc, name.substr(11).c_str());
    else if (name.rfind("kit_one_", 0) == 0) sceneKitOne(sc, name.substr(8));
    else return false;
    return !sc.shots.empty();
}
