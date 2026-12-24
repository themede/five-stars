// =============================================================================
//  parts.inl - phys_view scenes: doors, bonnet, boot, bumpers and wheels that hang and come off.
//  Included by tests/phys_view.cpp after Scene and its helpers.
//
//  The partsSwipe and partsClip ones are drawn as the game does (CrashShell), all
//  of the struck side. The rest are drawn from CarParts alone: the lattice's skin, every node where nodePos()
//  says it is, on the car or off it. Doors blue, bonnet and bumpers yellow, the
//  body red; glass dark while it is whole, white when it has cracked, gone when
//  it has burst; a lamp yellow, or black once broken.
//
//  Scenes:
//    partsPost50   the hatchback side on into a post at 50 km/h, the middle of its door
//    partsPost60   ... at 60: the far door's latch goes and it hangs
//    partsWheel    a front wheel off at 60 km/h, the car and then the wheel
//    partsSwing    door and bonnet unlatched: a bend, then a fast road
//    partsCrush    side on into a post at 90: the near door rammed in, the far one hanging
//    partsTruck    the box truck brakes from 50 with its doors unlatched, then loses its box
//    partsTruckWall  ... into a wall at 80
//    partsSwipe    60 km/h along a wall it meets at 12 degrees: the hatchback's near side
//    partsClip     60 km/h past a post that takes 12 cm of its bumper's corner
//    partsClipVan  ... the van, the post 5 cm outside its side: the mirror
//    partsSwipeVan  the van along the wall
//    partsSwipePickup, partsClipPickup  the same two for the pickup, whose bumper peels off from one end
//    partsBumper   the pickup with its bumper left on the bolts of one side
// =============================================================================
#include "../../src/phys/CarParts.h"

struct PartsView {
    CarParts parts;
    DynMesh  mesh;
    float    hit = -1.0f;
    int      told = 0;
};

static void partsMesh(const CarHybrid& h, const CarParts& parts, std::vector<SimpleVertex>& vs, std::vector<uint32_t>& is) {
    vs.clear();
    is.clear();
    const CarLattice& lat = h.lat;
    const std::vector<PartDef>& defs = h.def.parts;
    std::vector<Vec3> col(lat.groups.size(), Vec3(0.55f, 0.10f, 0.08f));
    for (size_t g = 0; g < lat.groups.size(); ++g) {
        const std::string& k = lat.groups[g].name;
        if (k.rfind("door", 0) == 0) col[g] = Vec3(0.10f, 0.25f, 0.60f);
        else if (k == "hood" || k.rfind("bumper", 0) == 0 || k == "trunk") col[g] = Vec3(0.70f, 0.55f, 0.12f);
    }
    auto tri = [&](const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& cl) {
        const Vec3 n = normalizeSafe(cross(b - a, c - a), Vec3(0, 1, 0));
        for (int side = 0; side < 2; ++side) {
            const uint32_t at = (uint32_t)vs.size();
            for (const Vec3& p : { a, side ? c : b, side ? b : c }) {
                SimpleVertex v;
                v.pos = p; v.nrm = side ? n * -1.0f : n; v.col = cl;
                v.uv[0] = p.x; v.uv[1] = p.z;
                v.tan[0] = 127; v.tan[1] = 0; v.tan[2] = 0; v.tan[3] = 127;
                vs.push_back(v);
            }
            is.push_back(at); is.push_back(at + 1); is.push_back(at + 2);
        }
    };
    for (size_t t = 0; t < h.body.tris.size(); ++t) {
        const SoftTri& tr = h.body.tris[t];
        if (h.body.gone(tr.a) != h.body.gone(tr.b) || h.body.gone(tr.a) != h.body.gone(tr.c)) continue;
        Vec3 c = col[(size_t)tr.group];
        const float z = (h.factory()[tr.a].z + h.factory()[tr.b].z + h.factory()[tr.c].z) / 3.0f;
        int pane = -1;
        for (size_t p = 0; p < defs.size(); ++p) {
            const PartKind k = defs[p].kind;
            if ((k != PartKind::Windscreen && k != PartKind::RearWindow && k != PartKind::SideWindow) ||
                lat.groupOfPart[p] != tr.group) continue;
            if (pane < 0 || std::fabs(h.def.toBody(defs[p].center).z - z) < std::fabs(h.def.toBody(defs[(size_t)pane].center).z - z))
                pane = (int)p;
        }
        if (pane >= 0) {
            const GlassState g = parts.glass(pane);
            if (g == GlassState::Burst) continue;
            c = g == GlassState::Cracked ? Vec3(0.85f, 0.90f, 0.92f) : Vec3(0.05f, 0.08f, 0.10f);
        }
        for (const auto& l : lat.lamps)
            if (l.tri == (int)t) c = parts.lampBroken(h.def.part(l.id.c_str())) ? Vec3(0.02f, 0.02f, 0.02f) : Vec3(1.0f, 0.95f, 0.5f);
        tri(parts.nodePos(tr.a), parts.nodePos(tr.b), parts.nodePos(tr.c), c);
    }
    for (const Beam& b : h.body.beams)
        if (!b.broken && b.kind != BeamKind::Limit && b.kind != BeamKind::Support)
            addRod(vs, is, h.body.pos(b.a), h.body.pos(b.b), 0.010f, strainColour(std::fabs(b.rest - b.rest0) / b.rest0));
}

static std::shared_ptr<PartsView> partsScene(Scene& sc, const char* def = "hatch") {
    sc.world.setGround(0.0f);
    sc.world.build();
    sc.pw.init(&sc.world, 0);
    auto pv = std::make_shared<PartsView>();
    sc.hybrid = std::make_shared<CarHybrid>();
    sc.hybrid->init(vehicleDef(def), sc.pw);
    sc.hybrid->addSystem(&pv->parts);
    sc.hybrid->place(Vec3(), 0.0f);
    sc.rods = false;
    CarHybrid* h = sc.hybrid.get();
    sc.gfxFrame = [pv, h](Scene&, Renderer& gfx) {
        std::vector<SimpleVertex> vs;
        std::vector<uint32_t> is;
        partsMesh(*h, pv->parts, vs, is);
        pv->mesh.upload(gfx, vs, is);
    };
    sc.gfxDraw = [pv](Scene&, Renderer& gfx, bool shadow) {
        if (pv->mesh.empty()) return;
        if (!shadow) gfx.setMaterial(Materials::polymer());
        gfx.drawStatic(pv->mesh.gpu(), Mat4::identity(), Vec3(1, 1, 1), shadow);
    };
    sc.gfxDone = [pv](Scene&, Renderer&) { pv->mesh.release(); };
    sc.report = [pv, h](Scene&, FILE* f, float t) {
        std::fprintf(f, "t=%5.3f  %.1f km/h  lattice %s  torn %d |", t, h->car.speedKmh(), h->latticeAwake() ? "awake" : "asleep",
                     h->body.brokenBeams());
        for (; pv->told < (int)h->events.size(); ++pv->told) {
            const CrashEvent& e = h->events[(size_t)pv->told];
            const char* what[] = { "hit", "scrape", "loose", "off", "wheel off", "cracked", "burst", "lamp" };
            if ((int)e.type > (int)CrashEventType::LampBroken) continue;
            std::fprintf(f, " %s %s;", e.part >= 0 ? h->def.parts[(size_t)e.part].name.c_str() : "", what[(int)e.type]);
        }
        for (const char* n : { "door_fl", "door_fr", "door_rl", "door_rr", "hood" }) {
            const int p = h->def.part(n);
            if (p >= 0 && pv->parts.state(p) == PartState::Loose) std::fprintf(f, " %s %.1f deg open", n, pv->parts.opening(p) / DEG2RAD);
        }
        std::fprintf(f, "\n");
    };
    return pv;
}

static void partsDrive(CarHybrid& h, float kmh, float steer) {
    CarInput& in = h.input;
    in.steer = steer;
    in.throttle = h.car.speedKmh() < kmh ? 1.0f : 0.1f;
    if (h.car.pt().gear() == 0) in.gearRequest = 1;
    else if (h.car.out().engineRpm > 6300.0f && h.car.pt().gear() < h.car.pt().gearCount()) in.shiftUp = true;
    else if (h.car.out().engineRpm < 1250.0f && h.car.pt().gear() > 1) in.shiftDown = true;
}

static void partsPost(Scene& sc, float kmh) {
    sc.world.addCapsule(Vec3(-1.6f, -0.5f, 0.27f), Vec3(-1.6f, 4.0f, 0.27f), 0.15f);
    partsScene(sc);
    CarHybrid* h = sc.hybrid.get();
    h->car.setBodyState(h->car.position(), h->car.rotation(), Vec3(-kmh / 3.6f, 0, 0), Vec3());
    // Hit at about 0.04 s. Near side, near side, from above, far side, far side at rest, near side at rest.
    sc.shots = { 0.07f, 0.12f, 0.30f, 0.60f, 5.0f, 6.0f };
    sc.tick = [h](Scene& s, float t) {
        s.focus = h->car.position() + Vec3(0.0f, 0.1f, 0.0f);
        const Vec3 fw = h->car.forward();
        const float yaw = std::atan2(fw.x, fw.z);
        s.camDist = 4.3f; s.camHeight = 1.3f;
        s.camAng = yaw - 0.5f * PI + 0.6f;
        if (t > 0.14f && t < 0.35f) { s.camHeight = 5.0f; s.camDist = 1.5f; }
        else if (t > 0.35f && t < 5.5f) s.camAng = yaw + 0.5f * PI - 0.5f;
    };
}

static void partsWheel(Scene& sc) {
    auto pv = partsScene(sc);
    CarHybrid* h = sc.hybrid.get();
    PhysWorld* pw = &sc.pw;
    sc.groundHalf = 300.0f;
    sc.groundAt = Vec3(0.0f, 0.0f, 150.0f);
    sc.shots = { 1000.0f, 1001.0f, 1002.0f, 1003.0f, 1004.0f, 1005.0f };
    sc.tick = [h, pv, pw](Scene& s, float t) {
        s.focus = h->car.position();
        s.camDist = 4.5f; s.camHeight = 1.2f; s.camAng = -0.5f * PI + 0.7f;
        if (pv->hit < 0.0f) {
            partsDrive(*h, 60.0f, 0.0f);
            if (h->car.speedKmh() >= 60.0f) {
                pv->parts.tearWheel(0);
                pv->hit = t;
                s.shots = { t + 0.10f, t + 0.6f, t + 3.5f, t + 12.0f, t + 57.2f, t + 62.0f };
            }
            return;
        }
        h->input.throttle = 0.0f;
        h->input.brake = 1.0f;
        const float since = t - pv->hit;
        if (since > 4.0f && pv->parts.wheelBody(0) >= 0) {
            s.focus = pw->rigids().body(pv->parts.wheelBody(0)).x;
            s.camDist = 2.2f; s.camHeight = 0.8f;
        }
    };
}

static void partsSwing(Scene& sc) {
    auto pv = partsScene(sc);
    CarHybrid* h = sc.hybrid.get();
    sc.groundHalf = 400.0f;
    sc.shots = { 1000.0f, 1001.0f, 1002.0f, 1003.0f, 1004.0f, 1005.0f };
    sc.tick = [h, pv](Scene& s, float t) {
        const Vec3 fw = h->car.forward();
        const float yaw = std::atan2(fw.x, fw.z);
        s.focus = h->car.position() + Vec3(0.0f, 0.2f, 0.0f);
        s.camDist = 4.8f; s.camHeight = 1.4f; s.camAng = yaw - 0.5f * PI + 0.7f;
        if (pv->hit < 0.0f) {
            partsDrive(*h, 50.0f, 0.0f);
            if (h->car.speedKmh() >= 50.0f) {
                pv->parts.unlatch(h->def.part("door_fl"));
                pv->parts.unlatch(h->def.part("hood"));
                pv->hit = t;
                s.shots = { t + 0.4f, t + 0.8f, t + 4.0f, 2000.0f, 2001.0f, 2002.0f };
            }
            return;
        }
        const float since = t - pv->hit;
        partsDrive(*h, since < 5.0f ? 50.0f : 100.0f, since < 5.0f ? 0.3f : 0.0f);
        if (s.shots[3] > 1999.0f && pv->parts.opening(h->def.part("hood")) > 0.2f) {
            s.shots[3] = t + 0.02f;
            s.shots[4] = t + 0.25f;
            s.shots[5] = t + 1.5f;
        }
    };
}

static void partsTruck(Scene& sc, bool wall) {
    const VehicleDef d = vehicleDef("box_truck");
    if (wall) sc.world.addBox(Vec3(0.0f, 1.5f, d.zFront + 1.6f), Vec3(3.0f, 1.5f, 0.5f));
    auto pv = partsScene(sc, "box_truck");
    CarHybrid* h = sc.hybrid.get();
    sc.groundHalf = 300.0f;
    const float v = (wall ? 80.0f : 50.0f) / 3.6f;
    h->car.setBodyState(h->car.position(), h->car.rotation(), Vec3(0, 0, v), Vec3());
    if (wall) sc.shots = { 0.10f, 0.20f, 0.4f, 1.0f, 3.0f, 3.5f };
    else sc.shots = { 0.6f, 1.2f, 2.5f, 4.1f, 4.5f, 8.0f };
    sc.tick = [h, pv, wall](Scene& s, float t) {
        s.focus = h->car.position() + Vec3(0.0f, 0.2f, 0.0f);
        s.camDist = 9.5f; s.camHeight = 2.6f;
        s.camAng = wall ? -0.5f * PI + (t > 3.2f ? 2.6f : 0.4f) : -0.5f * PI + (t > 2.0f && t < 3.0f ? -0.9f : 0.7f);
        if (wall) { h->input.brake = t > 0.5f ? 0.5f : 0.0f; return; }
        if (pv->hit < 0.0f) {
            for (const char* n : { "door_fl", "door_fr", "roll_door" }) pv->parts.unlatch(h->def.part(n));
            pv->hit = t;
        }
        h->input.brake = 0.8f;
        if (t > 4.0f && pv->parts.state(h->def.part("box")) != PartState::Off) pv->parts.tearOff(h->def.part("box"));
        if (t > 4.0f) { h->input.brake = 0.0f; partsDrive(*h, 20.0f, 0.0f); }
    };
}

// Close up on the near side, front three quarters, from beside the wall's line.
static void partsSwipe(Scene& sc, const char* def, int how) {
    const VehicleDef d = vehicleDef(def);
    const float half = 0.5f * d.width;
    const float yaw = how == 0 ? -12.0f * DEG2RAD : 0.0f, v = 60.0f / 3.6f;
    // The wall ends before the car stops, or it would hide what it did.
    if (how == 0) sc.world.addBox(Vec3(-half - 1.6f, 0.6f, 7.0f), Vec3(0.3f, 0.6f, 7.0f));
    else {
        const float x = how == 1 ? -half - 0.10f + 0.12f : -half - 0.15f;
        sc.world.addCapsule(Vec3(x, -0.5f, d.zFront + 3.0f), Vec3(x, 2.2f, d.zFront + 3.0f), 0.10f);
    }
    if (!kitWreck(sc, def)) return;                  // drawn as the game draws it
    CarHybrid* h = sc.hybrid.get();
    sc.groundHalf = 200.0f;
    h->place(Vec3(), yaw);
    h->car.setBodyState(h->car.position(), h->car.rotation(), h->car.forward() * v, Vec3());
    // Two on the way, then stopped, all of the struck side: from its front
    // corner, square on, and close to the bumper and to the door.
    sc.shots = { how == 0 ? 0.45f : 0.32f, how == 0 ? 0.80f : 0.50f, 6.0f, 6.1f, 6.2f, 6.3f };
    const float nose = d.zFront;
    sc.tick = [h, nose](Scene& s, float t) {
        const Vec3 f = h->car.forward();
        const float yaw = std::atan2(f.x, f.z);
        s.camSpin = 0.0f;
        const Vec3 at = h->car.position();
        if (t < 2.0f) { s.focus = at + f * 0.9f; s.camDist = 3.6f; s.camHeight = 1.3f; s.camAng = yaw - 0.35f; }
        else if (t < 6.05f) { s.focus = at + f * 0.5f; s.camDist = 4.0f; s.camHeight = 1.2f; s.camAng = yaw - 0.8f; }
        else if (t < 6.15f) { s.focus = at; s.camDist = 4.4f; s.camHeight = 0.9f; s.camAng = yaw - 0.5f * PI; }
        else if (t < 6.25f) { s.focus = at + f * (nose - 0.3f) + Vec3(0, -0.25f, 0); s.camDist = 2.2f; s.camHeight = 0.7f; s.camAng = yaw - 0.6f; }
        else { s.focus = at + f * 0.5f; s.camDist = 2.4f; s.camHeight = 0.7f; s.camAng = yaw - 1.2f; }
        h->input.brake = t > 1.4f ? 0.6f : 0.0f;
    };
}

static void partsBumper(Scene& sc) {
    auto pv = partsScene(sc, "pickup");
    CarHybrid* h = sc.hybrid.get();
    sc.shots = { 0.3f, 0.7f, 1.2f, 2.0f, 4.0f, 6.0f };
    sc.tick = [h, pv](Scene& s, float t) {
        s.focus = h->car.position() + rotate(h->car.rotation(), Vec3(0.0f, -0.2f, 1.6f));
        s.camDist = 3.8f; s.camHeight = 0.9f; s.camAng = 0.5f * PI - 0.6f;
        h->input.handbrake = 1.0f;
        if (pv->hit >= 0.0f || t < 0.2f) return;
        pv->hit = t;
        SoftBody& b = h->body;
        const int g = h->lat.groupOfPart[(size_t)h->def.part("bumper_f")];
        for (Beam& bm : b.beams)
            if ((b.ngroup[bm.a] == g) != (b.ngroup[bm.b] == g) && bm.kind != BeamKind::Support && bm.kind != BeamKind::Limit &&
                h->factory()[b.ngroup[bm.a] == g ? bm.a : bm.b].x < 0.0f) bm.broken = 1;
        b.beamsChanged();
        h->wakeNow();
    };
}

static bool viewParts(const std::string& name, Scene& sc) {
    if (name == "partsPost50") partsPost(sc, 50.0f);
    else if (name == "partsPost60") partsPost(sc, 60.0f);
    else if (name == "partsCrush") partsPost(sc, 90.0f);
    else if (name == "partsTruck") partsTruck(sc, false);
    else if (name == "partsTruckWall") partsTruck(sc, true);
    else if (name == "partsSwipe") partsSwipe(sc, "hatch", 0);
    else if (name == "partsClip") partsSwipe(sc, "hatch", 1);
    else if (name == "partsSwipePickup") partsSwipe(sc, "pickup", 0);
    else if (name == "partsClipPickup") partsSwipe(sc, "pickup", 1);
    else if (name == "partsClipVan") partsSwipe(sc, "van", 2);
    else if (name == "partsSwipeVan") partsSwipe(sc, "van", 0);
    else if (name == "partsBumper") partsBumper(sc);
    else if (name == "partsWheel") partsWheel(sc);
    else if (name == "partsSwing") partsSwing(sc);
    else return false;
    return true;
}
