// =============================================================================
//  skeleton_gait_view.cpp - eight frames of a cycle for anybody, to look at.
//
//    skeleton_gait_view                     every sheet
//    skeleton_gait_view walk "boy 2"        one motion, people whose name has this
//
//  Motions: walk, jog, sprint, turn, crouch, stand, sit, drive, swim, carry, aim.
//  Writes <exe folder>\shots\gait_<motion>_<n>.png, one line per person: the
//  cycle from the side, then the same frames from the front. Children wear the
//  stage's neutral clothes.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /MP /I%VULKAN_SDK%\Include /DUNICODE /D_UNICODE
//        /DPM_SHADER_DIR=L\"C:/projects/person/shaders/\"
//        tests\skeleton_gait_view.cpp src\anim\Locomotion.cpp src\anim\BodyFit.cpp
//        src\anim\Seated.cpp src\anim\Swim.cpp src\anim\WeaponHold.cpp
//        src\game\Character.cpp src\game\Physique.cpp
//        src\anim\Skeleton.cpp src\anim\BodyPlan.cpp
//        src\core\Window.cpp src\gpu\Vk.cpp src\gpu\Gfx.cpp src\render\Renderer.cpp src\render\RtEffects.cpp src\gpu\RayScene.cpp
//        src\render\ShaderUtil.cpp src\render\PostFX.cpp src\render\IBL.cpp src\render\Textures.cpp
//        src\render\SSAO.cpp src\render\Shadows.cpp src\render\Png.cpp src\render\Jpeg.cpp
//        src\render\MeshBuilder.cpp src\render\DevUI.cpp
//        /Fobuild\tobj\ /Fe:build_skel_motion\skeleton_gait_view.exe
//        /link user32.lib gdi32.lib gdiplus.lib
// =============================================================================
#include "skeleton_stage.h"
#include "skeleton_gait.h"

using namespace pm;

struct Frame { Pose pose; std::vector<Mat4> bones; };

// The pose put back on the spot: feet at the origin, facing +Z.
static Frame take(GaitWalker& w, bool turned = false) {
    Frame f;
    f.pose = w.pose;
    const size_t root = (size_t)w.rig.root;
    f.pose.localPos[root] = Vec3(0, w.pose.localPos[root].y, 0);
    if (!turned) f.pose.localRot[root] = Quat::identity();
    f.pose.computeWorld(w.rig.skel);
    w.fit.palette(f.pose, f.bones);
    return f;
}

static std::vector<Frame> cycle(const HumanRig& rig, const std::string& what) {
    GaitWalker w; w.init(rig);
    const float dt = 1.0f / 120.0f;
    std::vector<Frame> out;
    const bool still = what == "stand", low = what == "crouch";
    const int gait = what == "sprint" ? 2 : (what == "jog" ? 1 : 0);
    float t = 0;
    const auto step = [&](bool go) {
        GaitCommand c; c.gait = gait; c.crouch = low && t > 0.5f;
        const float a = what == "turn" ? 1.6f * t : 0.0f;
        if (go) c.dir = Vec3(std::sin(a), 0, std::cos(a));
        w.step(dt, c); t += dt;
    };
    if (low) {                                        // going down, then low walking
        for (int i = 0; i < 60; ++i) step(false);
        for (int k = 0; k < 4; ++k) { for (int i = 0; i < 24; ++i) step(false); out.push_back(take(w)); }
    }
    for (int i = 0; i < 480; ++i) step(!still);
    const int n = 8 - (int)out.size();
    if (still) { for (int k = 0; k < n; ++k) { for (int i = 0; i < 100; ++i) step(false); out.push_back(take(w)); } return out; }
    // From one touch-down of the right foot to the next, in n equal parts.
    // In a tight turn the feet step before the clock says so and set it back, so
    // it may never get there: a second is enough then, and equal times after it.
    int wait = 0;
    while (w.loco.gaitPhase() < 0.9f && wait++ < 240) step(true);
    while (w.loco.gaitPhase() > 0.5f && wait++ < 480) step(true);
    float last = -1.0f;
    for (int k = 0; k < n; ++k) {
        if (what == "turn") { for (int i = 0; i < 14; ++i) step(true); out.push_back(take(w)); continue; }
        const float want = (float)k / (float)n;
        for (int guard = 0; guard < 2000 && (w.loco.gaitPhase() < want || (last > w.loco.gaitPhase() && k)); ++guard) step(true);
        last = w.loco.gaitPhase();
        out.push_back(take(w));
    }
    return out;
}

// Setting off, stopping and turning round on the spot, with the game's own
// controller, a tenth of a second between the frames (0.15 s for the stop).
static std::vector<Frame> event(const HumanRig& rig, const std::string& what) {
    GaitWalker w; w.init(rig, nullptr, Vec3(), true);
    const float dt = 1.0f / 120.0f;
    std::vector<Frame> out;
    const auto run = [&](int n, Vec3 dir) { for (int i = 0; i < n; ++i) { GaitCommand c; c.dir = dir; w.step(dt, c); } };
    const Vec3 none, ahead(0, 0, 1);
    run(240, none);
    if (what == "stop") run(400, ahead);
    for (int k = 0; k < 8; ++k) {
        out.push_back(take(w, what == "spin"));
        if (what == "start") run(12, ahead);
        else if (what == "stop") run(18, none);
        else run(12, k < 3 ? Vec3(0, 0, -1) : none);
    }
    return out;
}

// Anything that is not a walk: a pose made by `at(frame, w)`, put on the mesh.
static std::vector<Frame> frames(const HumanRig& rig, const std::function<void(int, GaitWalker&)>& at) {
    GaitWalker w; w.init(rig);
    std::vector<Frame> out;
    for (int k = 0; k < 8; ++k) {
        at(k, w);
        Frame f; f.pose = w.pose;
        w.fit.palette(f.pose, f.bones);
        out.push_back(f);
    }
    return out;
}

static std::vector<Frame> sit(const HumanRig& rig, SitOn what) {
    SeatedPose sp; float t = 0;
    bool first = true;
    return frames(rig, [&](int, GaitWalker& w) {
        if (first) { sp.init(&w.rig); first = false; }
        for (int i = 0; i < 80; ++i, t += 1.0f / 120.0f) sp.update(sittingOn(what, w.rig, t).seat, 1.0f / 120.0f, w.pose);
    });
}

static std::vector<Frame> swim(const HumanRig& rig, int how) {
    SwimPose sw; float t = 0; bool first = true;
    return frames(rig, [&](int k, GaitWalker& w) {
        if (first) { sw.init(&w.rig); first = false; for (; t < 2.0f; t += 1.0f / 120.0f) sw.update(swimAt(w.rig, how, t), 1.0f / 120.0f, w.pose); }
        const float cycle = how == 1 ? 1.25f : 2.0f, until = 2.0f + cycle * (float)(k + 1) / 8.0f;
        for (; t < until; t += 1.0f / 120.0f) sw.update(swimAt(w.rig, how, t), 1.0f / 120.0f, w.pose);
    });
}

// Walking, or crouched in the last two frames, with something in both hands.
struct Held { WeaponGrip grip; std::vector<Vec3> at; std::vector<Quat> rot; };
static std::vector<Frame> hold(const HumanRig& rig, bool aim, Held& held) {
    held.grip = aim ? WeaponGrip() : WeaponGrip::thing(Vec3(0.11f, 0.09f, 0.09f));
    WeaponHold h; bool first = true; float t = 0;
    std::vector<Frame> out = frames(rig, [&](int k, GaitWalker& w) {
        if (first) { h.init(&w.rig); first = false; }
        for (int i = 0; i < 100; ++i, t += 1.0f / 120.0f) {
            GaitCommand c; c.crouch = k > 5; if (k > 0 && k < 6) c.dir = Vec3(0, 0, 1);
            w.step(1.0f / 120.0f, c);
            WeaponHoldInput in; in.armed = in.hands = true; in.aim = aim && k > 1 ? 1.0f : 0.0f;
            in.aimDir = normalize(Vec3(0, k == 3 ? 0.5f : (k == 4 ? -0.5f : 0.0f), 1));
            h.update(1.0f / 120.0f, in, held.grip, w.pose);
        }
        held.at.push_back(h.gripPos()); held.rot.push_back(h.gripRot());
    });
    return out;
}

int main(int argc, char** argv) {
    const std::string only = argc > 1 ? argv[1] : "", who = argc > 2 ? argv[2] : "";
    SkeletonStage st;
    if (!st.open(1760, 700)) return 0;
    st.showBones = st.showHeads = st.showRuler = false;
    st.showJoints = false;
    st.gap = 0.05f;
    st.maxShotHeight = 330;
    std::vector<GaitPerson> row = gaitRow();
    if (who == "adult") {                          // the body of build(1.79) beside a planned one
        GaitPerson old; old.name = "adult 1.79 (old rig)"; old.rig.build(1.79f);
        GaitPerson made; made.name = "adult man 1.76"; made.who.age = 30; made.who.height = 1.76f; made.who.female = 0;
        made.rig.build(planFor(made.who));
        row = { old, made };
    }
    for (const std::string what : { "walk", "jog", "sprint", "turn", "crouch", "stand", "start", "stop", "spin", "sit", "ride", "drive", "tread", "swim", "glide", "carry", "aim" }) {
        if (!only.empty() && only != what) continue;
        int sheet = 0, inSheet = 0;
        const auto finish = [&] {
            if (!inSheet) return;
            st.sheetEnd("gait_" + what + "_" + std::to_string(sheet++));
            inSheet = 0;
        };
        for (const GaitPerson& p : row) {
            if (!who.empty() && p.name.find(who) == std::string::npos) continue;
            if ((what == "drive" || what == "aim") && p.child()) continue;
            const bool water = what == "tread" || what == "swim" || what == "glide";
            Held held;
            if (!inSheet) st.sheetBegin(1);
            const std::vector<Frame> f = what == "sit" ? sit(p.rig, SitOn::Chair)
                                       : what == "ride" ? sit(p.rig, SitOn::Passenger)
                                       : what == "drive" ? sit(p.rig, SitOn::Driver)
                                       : what == "carry" || what == "aim" ? hold(p.rig, what == "aim", held)
                                       : what == "start" || what == "stop" || what == "spin" ? event(p.rig, what)
                                       : water ? swim(p.rig, what == "tread" ? 0 : what == "swim" ? 1 : 2) : cycle(p.rig, what);
            for (StageView v : { StageView::Side, StageView::Front }) {
                st.clear();
                if (water) st.gap = v == StageView::Side && what != "tread" ? 0.75f * p.rig.height : 0.15f;
                else if (what == "aim") st.gap = v == StageView::Side ? 0.45f : 0.05f;
                else st.gap = v == StageView::Side && (what == "sit" || what == "ride" || what == "drive") ? 0.40f : 0.05f;
                for (size_t i = 0; i < f.size(); ++i) {
                    StagePerson& s = st.add(p.rig, i ? std::wstring() : std::wstring(p.name.begin(), p.name.end()), &f[i].pose);
                    s.bones = f[i].bones;
                    if (water) s.pose.worldPos[(size_t)p.rig.root] = Vec3(0, 0, 0);
                    if (!held.at.empty()) {                       // the thing, dotted
                        const Vec3 h = held.grip.half;
                        for (int d = 0; d <= 24; ++d) {
                            const float u = (float)d / 12.0f - 1.0f;
                            std::vector<Vec3> dots;
                            if (held.grip.carry) for (int e = 0; e < 4; ++e) {
                                const float a = e & 1 ? 1.0f : -1.0f, b = e & 2 ? 1.0f : -1.0f;
                                dots.push_back(Vec3(u * h.x, a * h.y, b * h.z)); dots.push_back(Vec3(a * h.x, u * h.y, b * h.z));
                                dots.push_back(Vec3(a * h.x, b * h.y, u * h.z));
                            } else dots.push_back(Vec3(0, 0.03f, lerpf(-0.30f, 0.45f, 0.5f + 0.5f * u)));
                            for (const Vec3& q : dots) s.marks.push_back({ held.at[i] + rotate(held.rot[i], q), Vec3(0.85f, 0.25f, 0.10f), 2.0f });
                        }
                    }
                    if (what != "sit" && what != "ride" && what != "drive") continue;
                    // The seat, dotted: cushion, backrest, front edge, floor.
                    const Sitting k = sittingOn(what == "sit" ? SitOn::Chair : what == "ride" ? SitOn::Passenger : SitOn::Driver, p.rig);
                    const Vec3 colour(0.85f, 0.25f, 0.10f);
                    // The stage stands people on their root; these sit on theirs.
                    s.pose.worldPos[(size_t)p.rig.root] = Vec3(0, k.floor, k.back + 0.35f);
                    const float front = k.back + 0.115f + k.seat.edge;
                    for (int d = 0; d <= 24; ++d) {
                        const float u = (float)d / 24.0f;
                        s.marks.push_back({ Vec3(0, k.cushion, lerpf(k.back, front, u)), colour, 2.0f });
                        s.marks.push_back({ Vec3(0, k.cushion + 0.55f * u, k.back - 0.55f * u * std::tan(k.seat.recline)), colour, 2.0f });
                        s.marks.push_back({ Vec3(0, lerpf(k.floor, k.cushion, u), front), colour, 2.0f });
                        s.marks.push_back({ Vec3(0, k.floor, lerpf(front, front + 0.4f, u)), colour, 2.0f });
                    }
                }
                st.look(StageFrame::Bodies, v);
                st.shot("tile_" + what + "_" + std::to_string(inSheet) + (v == StageView::Side ? "s" : "f"));
            }
            if (++inSheet == 3) finish();
        }
        finish();
    }
    return 0;
}
