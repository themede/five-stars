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
//
//@src src\game\VehicleShell.cpp
//@src src\game\VehiclePanels.cpp
//@src src\game\PanelKit.cpp
// =============================================================================
#include "../../src/game/VehicleShell.h"

struct KitStage {
    struct Stand { VehicleShell shell; Vec3 at; float turn = 0.0f; int set = 0; };
    std::vector<std::unique_ptr<Stand>> stands;
    struct Look { std::vector<int> sets; Vec3 focus; float dist, height, ang; bool black; };
    std::vector<Look> looks;              // one a shot
    size_t now = 0;

    Stand& add(const std::string& name, const Vec3& at, int set, float turn = 0.0f) {
        stands.push_back(std::make_unique<Stand>());
        Stand& s = *stands.back();
        const VehicleDef d = vehicleDef(name);
        s.shell.build(d, usualPaint(d));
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
    sc.gfxInit = [st](Scene&, Renderer& gfx) { for (auto& s : st->stands) s->shell.upload(gfx); };
    sc.gfxDone = [st](Scene&, Renderer&) { for (auto& s : st->stands) s->shell.release(); };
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
    const std::vector<std::string> names = vehicleNames();
    float x = 0.0f;
    std::vector<float> at;
    for (const std::string& n : names) {
        const bool semi = n == "semi_trailer";
        const int set = n == "pickup" || n == "suv" || n == "van" ? 1 : n == "box_truck" || n == "tipper" ? 2 : n == "tractor" || semi || n == "bus" ? 3 : 0;
        if (semi) { at.push_back(at.back()); st->add(n, Vec3(at.back(), 0, kitHitchZ()), set); continue; }
        st->add(n, Vec3(x, 0, 0), set);
        at.push_back(x);
        x += vehicleDef(n).width + 1.3f;
    }
    // Stand back far enough to have them all in; then a group at a time.
    const float mid = 0.5f * at.back();
    st->looks.push_back({ { 0, 1, 2, 3 }, Vec3(mid, 0.0f, -3.0f), 38.0f, 13.0f, 0.55f, false });
    auto closer = [&](int set, float dist, float height, float ang) {
        float lo = 1e9f, hi = -1e9f;
        for (auto& s : st->stands) if (s->set == set) { lo = std::min(lo, s->at.x); hi = std::max(hi, s->at.x); }
        st->looks.push_back({ { set }, Vec3(0.5f * (lo + hi), 0.8f, set == 3 ? -3.0f : 0.0f), dist, height, ang, false });
    };
    closer(0, 15.0f, 5.5f, 0.50f);
    closer(1, 9.0f, 3.2f, 0.60f);
    closer(1, 9.0f, 3.2f, PI - 0.60f);
    closer(2, 11.0f, 3.5f, 0.65f);
    closer(2, 11.0f, 3.5f, PI - 0.65f);
    closer(3, 17.0f, 5.0f, 0.75f);
    closer(3, 17.0f, 5.0f, PI - 0.75f);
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
        if (j.kind == HoldKind::Sliding) sh.hold((int)i, Quat::identity(), normalize(j.axis) * j.open);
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

static bool viewKit(const std::string& name, Scene& sc) {
    if (name == "kit_row") sceneKitRow(sc);
    else if (name == "kit_side") sceneKitSide(sc);
    else if (name == "kit_parts") sceneKitParts(sc);
    else if (name.rfind("kit_one_", 0) == 0) sceneKitOne(sc, name.substr(8));
    else return false;
    return !sc.shots.empty();
}
