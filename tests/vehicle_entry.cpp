// =============================================================================
//  vehicle_entry.cpp - getting into a car and out of it, in numbers.
//
//  Every body gets into every city car by either door and out again, at three
//  frame rates, and on every frame somebody with a ruler asks:
//
//    is the palm on the door while the hand works it
//    does a foot that stands stay where it is
//    is the crown under the roof once it is inside
//    is anything in the sill, the pillar behind the door, or the door itself
//    did any joint jump, at the start, at the end or in between
//
//  Then the second thoughts: the key pressed again at any moment of it, a door
//  that is not there, the seat beside the wheel, and the way there on foot.
//
//  Build: against the objects of the game (build.bat first), all but main's,
//    with the two stand-ins for GpuMesh and Renderer below left out:
//    cl /nologo /std:c++17 /EHsc /W4 /O2 tests\vehicle_entry.cpp
//        /Fe:build\vehicle_entry.exe build\CMakeFiles\person.dir\src\**\*.obj
//    -v tells which joint, at which moment.
// =============================================================================
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include "../src/anim/VehicleEntry.h"
#include "../src/game/CarBody.h"
#include "../src/game/CrashDoor.h"
#include "../src/vehicle/VehicleFile.h"
#include "../src/game/DoorWalk.h"
#include "../src/render/Renderer.h"

using namespace pm;

// CarBody.cpp carries its GPU meshes along; nothing here draws one.
void pm::GpuMesh::release() {}
void pm::Renderer::updateDynamicMesh(GpuMesh&, const std::vector<SimpleVertex>&, const std::vector<uint32_t>&) {}

static int g_fail = 0;
static bool g_talk = false;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-58s got %.4f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-58s %.4f\n", what, got);
}

struct Car {
    ChassisSpec spec;
    Vec3 origin;
    Quat rot;
    SeatRig seat;
    Doorway door;
    SeatRig beside;
};

// The same numbers CarPlay takes for a city car, away from the origin, turned.
// With `def` it is a vehicle of the crash engine, seated the way CarPlay does.
static Car carOf(CarKind kind, bool left, const VehicleDef* def = nullptr) {
    Car c;
    c.spec = carChassis(kind);
    if (def) {
        c.spec.cgHeight = def->totalCg().y;
        c.spec.groundClearance = def->clearance;
        c.spec.bodyWidth = def->width;
        c.spec.bodyLength = def->length;
    }
    c.rot = Quat::rotY(0.7f);
    c.origin = Vec3(120.0f, c.spec.cgHeight, -340.0f);
    auto W = [&](const Vec3& p) { return c.origin + rotate(c.rot, p); };
    Cockpit k = cockpitFor(c.spec.cgHeight, c.spec.groundClearance, c.spec.bodyWidth);
    if (def) {
        const Vec3 rim = def->toBody(def->parts[(size_t)def->firstOf(PartKind::SteerWheel)].center);
        Vec3 by = rim - k.wheelHub;
        by.y = std::min(by.y, def->height - def->totalCg().y - 0.92f - k.hip.y);
        for (Vec3* v : { &k.hip, &k.pedal[0], &k.pedal[1] }) *v += by;
        k.wheelHub = rim;
    }
    SeatRig& s = c.seat;
    s.bodyRot = c.rot;
    s.hip = W(k.hip);
    s.wheelHub = W(k.wheelHub);
    s.wheelRot = c.rot * k.wheelRot;
    s.wheelRadius = k.wheelRadius;
    s.pedal[0] = W(k.pedal[0]);
    s.pedal[1] = W(k.pedal[1]);
    s.elbows = true;
    s.grip = true;          // the player has fingers
    c.beside = s;
    c.beside.hip = W(Vec3(-k.hip.x, k.hip.y, k.hip.z));
    c.beside.pedal[0] = W(Vec3(-k.hip.x - 0.11f, k.pedal[0].y + 0.06f, k.pedal[0].z - 0.06f));
    c.beside.pedal[1] = W(Vec3(-k.hip.x + 0.11f, k.pedal[0].y + 0.06f, k.pedal[0].z - 0.02f));
    c.beside.wheel = false;
    c.beside.footPitch = 0.1f;

    CarBody::CityDoor g = CarBody::cityDoor(kind, c.spec, left);
    Vec3 pin(0, 0, 0), axis;
    float open = 1.10f;
    if (def) frontDoor(*def, left, g, pin, axis, open);
    const float side = left ? -1.0f : 1.0f;
    Doorway& d = c.door;
    d.bodyRot = c.rot;
    d.leftSide = left;
    d.groundY = 0.0f;
    d.hinge = W(def ? pin : Vec3(side * 0.44f * c.spec.bodyWidth, 0, g.hingeZ));
    d.hingeAxis = Vec3(0, left ? 1.0f : -1.0f, 0);
    d.handleOuter = W(g.grip);
    d.handleInner = W(g.pull);
    d.sill = W(Vec3(g.sill.x, g.sill.y, k.hip.z));
    d.floorY = W(Vec3(0, g.floorY, 0)).y;
    d.doorLen = g.hingeZ - g.rearZ;
    if (d.floorY > 0.62f) d.treadY = 0.48f * d.floorY;
    if (g.roofY < 1.0e5f) {
        d.roofY = W(Vec3(0, g.roofY, 0)).y;
        d.roofIn = std::fabs(g.grip.x) - g.roofX;
    }
    d.standSpot = W(Vec3(g.grip.x + side * 0.42f, -c.spec.cgHeight, g.grip.z - 0.30f));
    d.openAngle = std::min(1.10f, reachableOpening(d));
    return c;
}

// What went wrong at worst, over a whole move.
struct Worst {
    float hand = 0, shortHand = 0, slide = 0, roof = 0, sill = 0, pillar = 0, door = 0, speed = 0, jolt = 0;
    int   bothUp = 0;
    bool  finite = true;
    void add(const Worst& o) {
        hand = std::max(hand, o.hand); shortHand = std::max(shortHand, o.shortHand); slide = std::max(slide, o.slide); roof = std::max(roof, o.roof);
        sill = std::max(sill, o.sill); pillar = std::max(pillar, o.pillar); door = std::max(door, o.door);
        speed = std::max(speed, o.speed); jolt = std::max(jolt, o.jolt); bothUp += o.bothUp;
        finite = finite && o.finite;
    }
};

struct Watch {
    HumanRig* rig;
    const Car* car;
    const Pose* seated;
    std::vector<Vec3> last, vel;
    Vec3 planted[2];
    bool was[2] = { false, false };
    Worst w;
    const char* tag = "";

    void see(float& worst, float v, const char* what, float t, float over) {
        if (g_talk && v > over && v > worst) std::printf("      %s t=%.2f %s %.3f\n", tag, t, what, v);
        worst = std::max(worst, v);
    }

    void frame(const VehicleEntry& e, const Pose& p, float dt) {
        const HumanRig& r = *rig;
        const Doorway& d = car->door;
        const float t = e.time();
        const Vec3 out = rotate(d.bodyRot, Vec3(d.leftSide ? -1.0f : 1.0f, 0, 0)), fwd = rotate(d.bodyRot, Vec3(0, 0, 1));
        for (int i = 0; i < r.skel.count(); ++i) {
            const Vec3& v = p.worldPos[(size_t)i];
            w.finite = w.finite && std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
        }
        if (!last.empty()) {
            const int joint[] = { r.pelvis, r.chest, r.head, r.upperarm[0], r.upperarm[1], r.lowerarm[0], r.lowerarm[1],
                                  r.hand[0], r.hand[1], r.calf[0], r.calf[1], r.foot[0], r.foot[1] };
            for (int j : joint) {
                const Vec3 v = (p.worldPos[(size_t)j] - last[(size_t)j]) / dt;
                see(w.speed, length(v), r.skel.bones[(size_t)j].name.c_str(), t, 6.5f);
                if (!vel.empty()) see(w.jolt, length(v - vel[(size_t)j]) * dt, r.skel.bones[(size_t)j].name.c_str(), t, 0.075f);
            }
            std::vector<Vec3> now(p.worldPos.size());
            for (size_t i = 0; i < now.size(); ++i) now[i] = (p.worldPos[i] - last[i]) / dt;
            vel = now;
        }
        last = p.worldPos;
        if (!e.active()) return;

        const int doorHand = d.leftSide ? 0 : 1;
        // The shortest arm does not get to the door of every car: near it then.
        if (e.armWeight() > 0.995f)
            see(r.scale < 0.9f ? w.shortHand : w.hand, length(VehicleEntry::palm(r, p, doorHand) - e.handTarget()), "hand off the door", t, 0.03f);

        const bool afoot = e.stage() != EntryStage::SlideIn && e.stage() != EntryStage::SlideOut;
        int up = 0;
        for (int i = 0; i < 2 && afoot; ++i) {
            const Vec3 ball = p.worldPos[(size_t)r.toe[i]];
            const bool down = e.planted(i) && e.seatWeight() < 0.02f;
            if (down && was[i]) see(w.slide, lengthXZ(ball - planted[i]), i ? "right foot slides" : "left foot slides", t, 0.02f);
            if (!down || !was[i]) planted[i] = ball;
            was[i] = down;
            up += !e.planted(i);
        }
        // ... unless it sits already: from a high seat the feet hang.
        if (up == 2 && length(p.worldPos[(size_t)r.pelvis] - seated->worldPos[(size_t)r.pelvis]) > 0.20f) ++w.bothUp;
        if (!afoot) return;

        // Along the car, out of it from the skin of the door, above the ground.
        const Vec3 o = d.handleOuter;
        auto in = [&](const Vec3& q) { const Vec3 v = q - o; return Vec3(dot(v, out), q.y - d.groundY, dot(v, fwd)); };
        const Vec3 crown = in(p.worldPos[(size_t)r.head] + rotate(p.worldRot[(size_t)r.head], Vec3(0, 0.196f * r.headScale, 0)));
        // Somebody too tall for the car touches the lining sitting in it.
        const Vec3 sat = in(seated->worldPos[(size_t)r.head] + rotate(seated->worldRot[(size_t)r.head], Vec3(0, 0.196f * r.headScale, 0)));
        const float lining = std::max(d.roofY - d.groundY, sat.y + 0.005f);
        if (crown.x < -d.roofIn) see(w.roof, crown.y - lining, "head in the roof", t, 0.0f);

        const float rear = in(d.hinge).z - d.doorLen, sill = d.sill.y - d.groundY;
        const Quat shut = Quat::axisAngle(d.hingeAxis, -e.doorAngle());
        const float hingeIn = in(d.hinge).x;
        auto touch = [&](const Vec3& q, float radius, const char* name) {
            const Vec3 v = in(q);
            if (d.openAngle < 0.05f) return;       // a hole where the door was
            if (v.x < 0.0f && v.x > -0.13f) {
                see(w.sill, sill - (v.y - radius), name, t, 0.03f);
                if (v.y > sill) see(w.pillar, rear - (v.z - radius), name, t, 0.03f);
            }
            // The door where it is now, taken back to where it hangs shut.
            const Vec3 s = rotate(shut, q - d.hinge);
            const float along = dot(s, fwd), off = dot(s, out) + hingeIn;
            const float top = d.handleOuter.y - d.groundY + 0.05f;
            if (along > -d.doorLen && along < 0.0f && v.y > sill && v.y < top)
                see(w.door, std::min(off + 0.10f + radius, -off + radius), name, t, 0.05f);
        };
        for (int i = 0; i < 2; ++i) {
            touch(p.worldPos[(size_t)r.calf[i]], 0.05f, "knee");
            touch(p.worldPos[(size_t)r.foot[i]], 0.04f, "ankle");
            touch(p.worldPos[(size_t)r.toe[i]], 0.02f, "toe");
            touch(lerp(p.worldPos[(size_t)r.calf[i]], p.worldPos[(size_t)r.foot[i]], 0.5f), 0.05f, "shin");
            touch(p.worldPos[(size_t)r.thigh[i]], 0.07f, "hip");
            touch(lerp(p.worldPos[(size_t)r.thigh[i]], p.worldPos[(size_t)r.calf[i]], 0.5f), 0.07f, "thigh");
        }
        touch(p.worldPos[(size_t)r.chest], 0.12f, "chest");
    }
};

// A body in the middle of a stride, with a foot in front and one behind.
static Pose midStride(HumanRig& rig, const Vec3& feet, float yaw) {
    Pose p;
    p.init(rig.skel);
    p.resetToBind(rig.skel);
    p.localPos[(size_t)rig.root] = feet + Vec3(0, rig.plan.pelvisY - 0.03f, 0);
    p.localRot[(size_t)rig.root] = Quat::rotY(yaw);
    p.localPos[(size_t)rig.pelvis] = Vec3();
    p.computeWorld(rig.skel);
    const Vec3 f(std::sin(yaw), 0, std::cos(yaw)), s(f.z, 0, -f.x);
    for (int i = 0; i < 2; ++i) {
        const Vec3 at = feet + s * ((i ? 1 : -1) * rig.hipHalfWidth) + f * (i ? 0.24f : -0.22f) + Vec3(0, rig.ankleHeight, 0);
        solveTwoBoneIK(p, rig.skel, rig.thigh[i], rig.calf[i], at, f, rig.thighLen, rig.calfLen, 1.0f);
    }
    for (int i = 0; i < 2; ++i) p.setWorldRot(rig.skel, rig.foot[i], Quat::rotY(yaw));
    p.computeWorld(rig.skel);
    return p;
}

struct Actor {
    HumanRig rig;
    SeatedPose sp, side;
    VehicleEntry e;
    Pose seated, beside, out;
    explicit Actor(float height) {
        rig.build(height);
        sp.init(&rig);
        side.init(&rig);
        e.init(&rig);
        seated.init(rig.skel);
        beside.init(rig.skel);
        out.init(rig.skel);
    }
    void step(const Car& c, float dt, bool cross) {
        sp.update(c.seat, dt, seated);
        EntryVia via;
        if (cross) {
            side.update(c.beside, dt, beside);
            via.rig = &c.beside;
            via.seated = &beside;
        }
        e.update(dt, c.door, c.seat, seated, out, via);
    }
};

// In, a moment in the seat, and out. Returns the worst of it.
static Worst both(const Car& c, float height, float dt, bool cross, const char* tag, bool* ended = nullptr) {
    Actor a(height);
    Watch w;
    w.rig = &a.rig;
    w.car = &c;
    w.seated = &a.seated;
    w.tag = tag;
    const Vec3 fwd = rotate(c.rot, Vec3(0, 0, 1));
    const float yaw = quatYawOf(c.rot) + (c.door.leftSide ? 0.3f : -0.3f);
    const Pose walk = midStride(a.rig, c.door.standSpot - fwd * 0.2f, yaw);
    a.out = walk;
    a.e.beginEnter(c.door, c.door.standSpot - fwd * 0.2f, yaw, &walk, fwd * 1.1f, cross);
    w.last = walk.worldPos;
    bool ok = true;
    float t = 0;
    for (; t < 6.0f && a.e.active(); t += dt) { a.step(c, dt, cross); w.frame(a.e, a.out, dt); }
    ok = ok && a.e.inSeat() && a.e.doorAngle() < 0.01f && a.e.consumeFinished() && !a.e.consumeFinished();
    for (int i = 0; i < 12; ++i) { a.step(c, dt, cross); a.out = a.seated; w.frame(a.e, a.out, dt); }
    const Pose now = a.out;
    a.e.beginExit(c.door, &now, cross);
    ok = ok && !a.e.inSeat();
    for (t = 0; t < 6.0f && a.e.active(); t += dt) { a.step(c, dt, cross); w.frame(a.e, a.out, dt); }
    ok = ok && !a.e.inSeat() && a.e.doorAngle() < 0.01f && a.e.consumeFinished();
    // Outside, clear of the paint, and on its feet.
    const Vec3 at = rotate(conjugate(c.rot), a.e.feet() - c.origin);
    ok = ok && std::fabs(at.x) > 0.5f * c.spec.bodyWidth + 0.10f && a.out.worldPos[(size_t)a.rig.pelvis].y > 0.9f * a.rig.plan.pelvisY;
    if (ended) *ended = *ended && ok;
    return w.w;
}

static void judge(const Worst& w, float dt, float fastest = 7.5f) {
    // A frame at 30 Hz is a long time: the same curve steps further in it.
    const float k = std::max(1.0f, dt * 60.0f);
    check(w.hand < 0.03f, "the palm is on the door it moves, m", w.hand);
    check(w.shortHand < 0.14f, "... or by it, for somebody of 1.55, m", w.shortHand);
    check(w.slide < 0.03f, "a foot that stands does not slide, m", w.slide);
    check(w.bothUp == 0, "one foot at a time, frames with both up", w.bothUp);
    check(w.roof < 0.0f || w.roof == 0.0f, "the crown is under the roof, m into it", w.roof);
    check(w.sill < 0.03f, "nothing in the sill, m", w.sill);
    check(w.pillar < 0.03f, "nothing in the pillar behind the door, m", w.pillar);
    check(w.door < 0.06f, "nothing in the door, m", w.door);
    check(w.speed < fastest, "no joint faster than a hand goes, m/s", w.speed);
    check(w.jolt < 0.08f * k * k, "no joint jumps, m in a frame", w.jolt);
    check(w.finite, "every bone is a number", w.finite);
}

int main(int argc, char** argv) {
    if (argc > 1 && !std::strcmp(argv[1], "-g")) for (int k = 0; k < 7; ++k) {
        const Car c = carOf((CarKind)k, true);
        const Vec3 p = rotate(conjugate(c.rot), c.door.handleInner - c.seat.hip), h = rotate(conjugate(c.rot), c.door.hinge - c.seat.hip);
        std::printf("%d pull %.2f %.2f %.2f hinge %.2f %.2f %.2f len %.2f open %.2f roof %.2f sill %.2f floor %.2f\n", k, p.x, p.y, p.z, h.x, h.y, h.z, c.door.doorLen, c.door.openAngle, c.door.roofY, c.door.sill.y, c.door.floorY);
    }
    g_talk = argc > 1 && !std::strcmp(argv[1], "-v");

    for (int k = 0; k < (int)CarKind::Count; ++k) {
        std::printf("[%s: three heights, both doors, 60 Hz]\n", carName((CarKind)k));
        Worst w;
        bool ended = true;
        for (float h : { 1.55f, 1.79f, 1.96f })
            for (bool left : { true, false }) {
                char tag[32];
                std::snprintf(tag, sizeof tag, "%.2f %s", h, left ? "left" : "right");
                w.add(both(carOf((CarKind)k, left), h, 1.0f / 60.0f, !left, tag, &ended));
            }
        judge(w, 1.0f / 60.0f);
        check(ended, "in the seat, then beside the car, the door shut", ended);
    }
    for (const char* name : { "hatch", "sports", "suv", "pickup", "van", "box_truck", "tipper", "tractor" }) {
        std::string err;
        const VehicleDef def = vehicleNamed(name, err, "assets/vehicles");
        std::printf("[crash engine, %s: three heights, both doors]\n", name);
        check(err.empty(), "there is one", 1.0);
        if (!err.empty()) continue;
        Worst w;
        bool ended = true;
        for (float h : { 1.55f, 1.79f, 1.96f })
            for (bool left : { true, false }) {
                char tag[32];
                std::snprintf(tag, sizeof tag, "%.2f %s", h, left ? "left" : "right");
                w.add(both(carOf(CarKind::Hatchback, left, &def), h, 1.0f / 60.0f, !left, tag, &ended));
            }
        judge(w, 1.0f / 60.0f, 9.6f);
        check(ended, "in the seat, then beside it, the door shut", ended);
    }
    for (float hz : { 30.0f, 144.0f }) {
        std::printf("[%.0f Hz]\n", hz);
        Worst w;
        bool ended = true;
        for (int k = 0; k < (int)CarKind::Count; ++k) w.add(both(carOf((CarKind)k, true), 1.79f, 1.0f / hz, false, carName((CarKind)k), &ended));
        judge(w, 1.0f / hz);
        check(ended, "in the seat, then beside the car, the door shut", ended);
    }

    std::printf("[thought better of it, at any moment]\n");
    {
        const Car c = carOf(CarKind::Hatchback, true);
        const float dt = 1.0f / 60.0f;
        Worst all;
        int stuck = 0, away = 0, back = 0;
        for (float when = 0.1f; when < 2.9f; when += 0.1f) {
            Actor a(1.79f);
            Watch w;
            w.rig = &a.rig;
            w.car = &c;
            w.seated = &a.seated;
            w.tag = "cancel";
            a.e.beginEnter(c.door, c.door.standSpot, quatYawOf(c.rot));
            float t = 0;
            bool asked = false;
            for (; t < 9.0f && a.e.active(); t += dt) {
                if (!asked && t >= when) { asked = true; if (a.e.cancel()) break; }
                a.step(c, dt, false);
                w.frame(a.e, a.out, dt);
            }
            if (a.e.doorAngle() > 0.0f || t < 2.0f) ++away; else ++back;
            Pose none;
            for (float u = 0; u < 2.5f && a.e.doorAngle() > 0.0f; u += dt) a.e.update(dt, c.door, c.seat, a.seated, none);
            if (a.e.active() || a.e.inSeat() || a.e.doorAngle() > 0.0f) ++stuck;
            all.add(w.w);
        }
        check(stuck == 0, "always ends outside with the door shut", stuck);
        check(away > 5 && back > 5, "at once on the feet, the other way from inside", away + back);
        check(all.jolt < 0.06f, "and without a jump, m in a frame", all.jolt);
        check(all.slide < 0.03f, "or a slide, m", all.slide);
    }

    std::printf("[no door, still gets in]\n");
    {
        Car c = carOf(CarKind::Sports, true);
        c.door.openAngle = 0.0f;
        bool ended = true;
        const Worst w = both(c, 1.79f, 1.0f / 60.0f, false, "bare", &ended);
        check(ended, "in and out", ended);
        check(w.jolt < 0.06f, "without a jump, m in a frame", w.jolt);
    }

    std::printf("[the way to the door]\n");
    {
        const Car c = carOf(CarKind::Hatchback, true);
        const Vec3 half(0.5f * c.spec.bodyWidth, 0, 0.5f * c.spec.bodyLength);
        std::vector<SolidBox> blocks;
        std::vector<MovingHull> cars;
        const NearSolids s{ &blocks, &cars };
        auto walk = [&](const Vec3& from, const Vec3& goal, float& nearest) {
            DoorWalk w;
            nearest = 1e9f;
            if (!w.plan(from, goal, c.origin, quatYawOf(c.rot), half, s)) return -1.0f;
            Vec3 at = from;
            for (float t = 0; t < 14.0f; t += 1.0f / 60.0f) {
                int gait = 0;
                const Vec3 dir = w.steer(1.0f / 60.0f, at, gait);
                if (w.there()) return t;
                at += dir * ((gait ? 3.0f : 1.4f) / 60.0f);
                const Vec3 q = rotate(conjugate(c.rot), at - c.origin);
                nearest = std::min(nearest, std::max(std::fabs(q.x) - half.x, std::fabs(q.z) - half.z));
            }
            return -2.0f;
        };
        auto W = [&](float x, float z) { Vec3 p = c.origin + rotate(c.rot, Vec3(x, 0, z)); p.y = 0; return p; };
        float near_ = 0, worstTime = 0, worstNear = 1e9f;
        for (int i = 0; i < 24; ++i) {
            const float a = i * TWO_PI / 24.0f;
            const float t = walk(W((half.x + 0.6f) * 1.5f * std::cos(a), (half.z + 0.6f) * 1.5f * std::sin(a)), c.door.standSpot, near_);
            worstTime = t < 0 ? 99.0f : std::max(worstTime, t);
            worstNear = std::min(worstNear, near_);
        }
        check(worstTime < 8.0f, "there from anywhere round the car, s", worstTime);
        check(worstNear > 0.12f, "and never through it, m from the paint", worstNear);

        // Somebody who already leans on it: at every side, from a hand inside its box to a hand off it.
        float slow = 0, deep = 1e9f;
        for (float off = -0.20f; off < 0.21f; off += 0.05f)
            for (float u = -0.9f; u < 0.91f; u += 0.3f)
                for (const Vec3& p : { W(u * half.x, half.z + off), W(u * half.x, -half.z - off), W(half.x + off, u * half.z), W(-half.x - off, u * half.z) }) {
                    const float t = walk(p, c.door.standSpot, near_);
                    slow = t < 0 ? 99.0f : std::max(slow, t);
                    deep = std::min(deep, near_ - std::min(off, 0.0f));
                }
        check(slow < 8.0f, "there from right beside it too, s", slow);
        check(deep > -0.03f, "and out of it first, m", deep);

        check(s.doorRoom(c.door) >= c.door.openAngle - 0.01f, "a door in the open opens all the way", s.doorRoom(c.door));
        // Another car 0.35 m off that side.
        MovingHull m;
        m.half = Vec3(0.9f, 0.7f, 2.2f);
        m.rot = c.rot;
        m.center = c.origin + rotate(c.rot, Vec3(-(half.x + 0.35f + 0.9f), 0, 0));
        cars.push_back(m);
        check(s.doorRoom(c.door) < 0.62f, "one beside another car does not", s.doorRoom(c.door));
        check(!s.free(c.door.standSpot, 0.2f), "and there is no room to stand", 0.0);
        const Car r = carOf(CarKind::Hatchback, false);
        check(s.doorRoom(r.door) >= r.door.openAngle - 0.01f, "the other door is free", s.doorRoom(r.door));
        check(walk(W(half.x + 1.5f, 0), r.door.standSpot, near_) >= 0.0f, "and can be walked to", near_);
    }

    if (g_fail) { std::printf("\n%d FAILED\n", g_fail); return 1; }
    std::printf("\nall passed\n");
    return 0;
}
