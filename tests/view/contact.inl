// =============================================================================
//  contact.inl - phys_view scenes: car against car, post, kerb and tyre against wall.
//  Included by tests/phys_view.cpp after Scene and its helpers.
//
//  Scenes (the crashes veh_contact.cpp checks; each car in a colour of its
//  own, its beams under the skin coloured by strain):
//    headon   headontop    two hatchbacks at 50 km/h, full width
//    offset   offsettop    the same, 40% of the width
//    side     sidetop      nose at 50 km/h into the doors of a standing car
//    tail                  nose at 50 km/h into the tail of a standing car
//    post     posttop      60 km/h into a 15 cm post
//    postoff               the same, the post on one rail
//    truckhead  truckside  a hatchback head on into a box truck; the truck into its doors
//    truckbar   bustail    the car under the truck's rear bar; a bus into the car's tail
//    boxoff                a truck at 30 km/h whose box has come off its rails
// =============================================================================
#include "../veh_contact.h"

struct ContactView {
    std::vector<std::unique_ptr<CarParts>> parts;      // of each; outlives the cars
    std::vector<std::unique_ptr<CarHybrid>> cars;
    DynMesh skins;
    GpuMesh tyre;
    std::vector<SimpleVertex> vs;
    std::vector<uint32_t> is;
};

static void contactSkin(const SoftBody& b, const Vec3& col, std::vector<SimpleVertex>& vs, std::vector<uint32_t>& is) {
    for (const SoftTri& t : b.tris) {
        if (t.bits & TriGone) continue;
        const Vec3 p[3] = { b.pos(t.a), b.pos(t.b), b.pos(t.c) };
        const Vec3 n = normalizeSafe(cross(p[1] - p[0], p[2] - p[0]), Vec3(0, 1, 0));
        for (int back = 0; back < 2; ++back) {
            const uint32_t base = (uint32_t)vs.size();
            for (int k = 0; k < 3; ++k) {
                SimpleVertex sv;
                sv.pos = p[back ? 2 - k : k]; sv.nrm = back ? -1.0f * n : n; sv.col = col;
                sv.uv[0] = sv.pos.x; sv.uv[1] = sv.pos.z;
                sv.tan[0] = 127; sv.tan[1] = 0; sv.tan[2] = 0; sv.tan[3] = 127;
                vs.push_back(sv);
            }
            for (uint32_t k = 0; k < 3; ++k) is.push_back(base + k);
        }
    }
}

// What every contact scene draws and logs: its cars.
static void contactShow(Scene& sc, const std::shared_ptr<ContactView>& cv) {
    sc.gfxInit = [cv](Scene&, Renderer& gfx) {
        SimpleMeshData md;
        buildUnitCylinder(md);
        // The unit cylinder stands on end and is open: laid along X, with a disc in it.
        for (SimpleVertex& v : md.verts) { v.pos = Vec3(v.pos.y, v.pos.x, v.pos.z); v.nrm = Vec3(v.nrm.y, v.nrm.x, v.nrm.z); }
        for (size_t i = 0; i + 2 < md.idx.size(); i += 3) std::swap(md.idx[i + 1], md.idx[i + 2]);
        for (int side = -1; side <= 1; side += 2)
            for (int j = 0; j < 20; ++j) {
                const float a0 = 2.0f * PI * (float)j / 20.0f, a1 = 2.0f * PI * (float)(j + 1) / 20.0f, x = 0.4f * (float)side;
                const Vec3 n((float)side, 0, 0);
                pushTri(md, Vec3(x, 0, 0), Vec3(x, 0.5f * std::cos(a0), 0.5f * std::sin(a0)),
                        Vec3(x, 0.5f * std::cos(a1), 0.5f * std::sin(a1)), n, n, n);
            }
        cv->tyre = gfx.createSimpleMesh(md.verts, md.idx);
    };
    sc.gfxFrame = [cv](Scene& s, Renderer& gfx) {
        const Vec3 paint[4] = { Vec3(0.62f, 0.10f, 0.08f), Vec3(0.10f, 0.28f, 0.60f), Vec3(0.75f, 0.70f, 0.20f), Vec3(0.2f, 0.5f, 0.25f) };
        std::vector<SoftBody*> bodies;
        std::vector<size_t> whose;
        for (size_t c = 0; c < cv->cars.size(); ++c) {
            bodies.push_back(&cv->cars[c]->body);
            whose.push_back(c);
            for (int p = 0; p < (int)cv->cars[c]->def.parts.size(); ++p) {
                SoftBody* piece = const_cast<SoftBody*>(cv->parts[c]->piece(p));
                if (!piece || std::find(bodies.begin(), bodies.end(), piece) != bodies.end()) continue;
                bodies.push_back(piece);
                whose.push_back(c);
            }
        }
        buildSoftMesh(bodies, s.rodThick, false, cv->vs, cv->is);
        if (s.skin) for (size_t i = 0; i < bodies.size(); ++i) contactSkin(*bodies[i], paint[whose[i] % 4], cv->vs, cv->is);
        cv->skins.upload(gfx, cv->vs, cv->is);
    };
    sc.gfxDraw = [cv](Scene&, Renderer& gfx, bool shadow) {
        if (!shadow) gfx.setMaterial(Materials::polymer());
        gfx.drawStatic(cv->skins.gpu(), Mat4::identity(), Vec3(1, 1, 1), shadow);
        if (!shadow) gfx.setMaterial(Materials::gunmetal());
        for (auto& c : cv->cars) {
            const float r = c->car.spec.tyre.radius, w = c->car.spec.tyre.width;
            for (int k = 0; k < c->lat.wheels; ++k) {
                if (c->wheel(k).lost) continue;
                gfx.drawStatic(cv->tyre, matScale(Vec3(w, 2.0f * r, 2.0f * r)) * matFromQuatPos(c->car.wheel(k).rot, c->car.wheel(k).pos),
                               Vec3(0.16f, 0.16f, 0.18f), shadow);
            }
        }
    };
    sc.gfxDone = [cv](Scene&, Renderer&) { cv->skins.release(); cv->tyre.release(); };
    sc.report = [cv](Scene&, FILE* f, float t) {
        std::fprintf(f, "t=%5.3f", t);
        for (auto& c : cv->cars)
            std::fprintf(f, " | %5.1f km/h plastic %6.1f kJ torn %2d %s", length(c->car.velocity()) * 3.6f,
                         c->body.plasticWork() / 1000.0f, c->body.brokenBeams(), c->latticeAwake() ? "awake" : "asleep");
        if (cv->cars.size() > 1) {
            const Pierced p = pierced(cv->cars[0]->body, cv->cars[1]->body);
            std::fprintf(f, " | through each other: %d places, deepest %.3f m", p.count, p.deepest);
        }
        std::fprintf(f, "\n");
    };
}

static bool viewContact(const std::string& name, Scene& sc) {
    const bool top = name.size() > 3 && name.compare(name.size() - 3, 3, "top") == 0;
    const std::string what = top ? name.substr(0, name.size() - 3) : name;
    auto cv = std::make_shared<ContactView>();
    sc.world.setGround(0.0f);
    auto fit = [&](std::unique_ptr<CarHybrid> c) {
        cv->parts.push_back(std::make_unique<CarParts>());
        c->addSystem(cv->parts.back().get());
        cv->cars.push_back(std::move(c));
    };
    auto car = [&](const Vec3& at, float yaw, float kmh) { fit(rolling(sc.pw, CarKind::Hatchback, at, yaw, kmh)); };
    auto named = [&](const char* n, const Vec3& at, float yaw, float kmh) { fit(rolling(sc.pw, vehicleDef(n), at, yaw, kmh)); };
    auto go = [&]() { sc.world.build(); sc.pw.init(&sc.world, 0); };
    // Set off so that they meet about 0.1 s in.
    const float half = 2.16f, v50 = 50.0f / 3.6f, v60 = 60.0f / 3.6f;
    float meet = 0.1f;
    if (what == "headon" || what == "offset") {
        go();
        const float z = half + v50 * meet;
        car(Vec3(0, 0, -z), 0.0f, 50.5f);
        car(Vec3(what == "offset" ? -1.08f : 0.0f, 0, z), PI, 50.5f);
        sc.focus = Vec3(what == "offset" ? -0.5f : 0.0f, 0.6f, 0.0f);
        sc.camDist = 5.2f; sc.camHeight = 1.8f; sc.camAng = 0.5f * PI + 0.45f;
    } else if (what == "side") {
        go();
        car(Vec3(-(half + 0.9f + v50 * meet), 0, -0.2f), 0.5f * PI, 50.5f);
        car(Vec3(), 0.0f, 0.0f);
        sc.focus = Vec3(-0.6f, 0.6f, 0.0f);
        sc.camDist = 4.6f; sc.camHeight = 2.0f; sc.camAng = -2.55f;
    } else if (what == "tail") {
        go();
        car(Vec3(0, 0, -(2.0f * half + v50 * meet)), 0.0f, 50.5f);
        car(Vec3(), 0.0f, 0.0f);
        sc.focus = Vec3(0.0f, 0.6f, -1.8f);
        sc.camDist = 5.2f; sc.camHeight = 1.8f; sc.camAng = 0.5f * PI + 0.35f;
    } else if (what == "post" || what == "postoff") {
        const float x = what == "postoff" ? 0.45f : 0.0f;
        sc.world.addCapsule(Vec3(x, -0.5f, 0.0f), Vec3(x, 3.0f, 0.0f), 0.075f);
        go();
        car(Vec3(0, 0, -(half + v60 * meet)), 0.0f, 60.5f);
        sc.focus = Vec3(0.0f, 0.5f, -0.8f);
        sc.camDist = 3.4f; sc.camHeight = 1.6f; sc.camAng = 0.75f;
    } else if (what == "truckhead" || what == "truckside" || what == "truckbar" || what == "bustail") {
        const char* big = what == "bustail" ? "bus" : "box_truck";
        Vec3 clo, chi, blo, bhi;
        reach("hatch", clo, chi);
        reach(big, blo, bhi);
        go();
        sc.camDist = 8.5f; sc.camHeight = 2.8f; sc.camAng = 0.5f * PI + 0.55f;
        if (what == "truckhead") {
            named("hatch", Vec3(0, 0, -chi.z - v50 * meet), 0.0f, 50.5f);
            named(big, Vec3(0, 0, bhi.z + v50 * meet), PI, 50.5f);
            sc.focus = Vec3(0, 1.0f, 0.5f);
        } else if (what == "truckside") {
            named(big, Vec3(clo.x - bhi.z - v50 * meet, 0, 0), 0.5f * PI, 50.5f);
            named("hatch", Vec3(), 0.0f, 0.0f);
            sc.focus = Vec3(0, 1.0f, 0); sc.camAng = -2.4f;
        } else if (what == "truckbar") {
            named("hatch", Vec3(0, 0, blo.z - chi.z - 56.0f / 3.6f * meet), 0.0f, 56.5f);
            named(big, Vec3(), 0.0f, 0.0f);
            sc.focus = Vec3(0, 1.0f, blo.z);
        } else {
            named(big, Vec3(0, 0, clo.z - bhi.z - v50 * meet), 0.0f, 50.5f);
            named("hatch", Vec3(), 0.0f, 0.0f);
            sc.focus = Vec3(0, 1.0f, clo.z);
        }
    } else if (what == "boxoff") {
        go();
        named("box_truck", Vec3(0, 0, -2.0f), 0.0f, 30.0f);
        cv->cars[0]->wakeNow();
        cv->parts[0]->tearOff(cv->cars[0]->def.part("box"));
        sc.focus = Vec3(0, 1.2f, 1.0f);
        sc.camDist = 10.0f; sc.camHeight = 3.0f; sc.camAng = 0.6f;
    } else {
        return false;
    }
    if (top) { sc.camHeight = 5.2f; sc.camDist = 0.3f; sc.camAng = what == "side" ? PI : 0.5f * PI; }
    sc.rodThick = 0.010f;
    sc.shots = { meet + 0.02f, meet + 0.05f, meet + 0.085f, meet + 0.15f, meet + 0.4f, meet + 1.2f };
    contactShow(sc, cv);
    return true;
}
