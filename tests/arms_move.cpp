// =============================================================================
//  arms_move.cpp - what the hands do while the rest of the body is going somewhere.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /I%VULKAN_SDK%\Include
//        tests\arms_move.cpp src\anim\WeaponHold.cpp src\anim\Melee.cpp
//        src\anim\Locomotion.cpp src\anim\BodyFit.cpp src\anim\Seated.cpp
//        src\anim\Swim.cpp src\anim\BodyPlan.cpp src\anim\Skeleton.cpp
//        src\render\MeshBuilder.cpp src\weapon\WeaponSpecs.cpp
//        src\game\Character.cpp src\game\Physique.cpp
//        /Fobuild\tobj\ /Fe:build\arms_move.exe
//
//  soldier_hold asks whether the hands are on the gun of a body that stands and
//  sways. Here the player goes through what the game puts them through, with the
//  layers in the order main.cpp runs them, for every gun and for bare hands, at
//  30, 60 and 144 frames a second. Measured:
//
//    off     a hand off its place on the gun, once it is held
//    skin    the forearm and the hand under the skin of the trunk, a thigh or the
//            head. The lofted body stands for the one that is drawn
//    gun     the same for the box and the barrel the game draws, held steady, and
//            on its way up or down or while the body turns. A stock at the shoulder
//            reads about 20 mm: each direction has the largest radius near it
//    jump    how far a hand or an elbow is thrown off its own way in one frame:
//            the second difference at 144 frames, where an honest movement
//            leaves about a centimetre
//    bore    the barrel against the aim line, once it has had time to come up
//
//  With an argument it prints every row, not only the bad ones.
// =============================================================================
#include <atomic>
#include <mutex>
#include <thread>
#include "skeleton_gait.h"
#include "../src/anim/Melee.h"
#include "../src/weapon/WeaponTypes.h"

using namespace pm;

namespace {

int  g_bad = 0;
bool g_all = false;

void check(bool ok, const char* what, double got) {
    printf("  %s %s (%.4g)\n", ok ? "ok  " : "FAIL", what, got);
    if (!ok) ++g_bad;
}

const std::vector<WeaponSpec>& guns() {
    static const std::vector<WeaponSpec> g = { makePistol(), makeSMG(), makeAssaultRifle(),
                                               makeShotgun(), makeSniperRifle(), makeGrenadeLauncher() };
    return g;
}

// What main.cpp makes of a gun.
WeaponGrip gripOf(int k) {
    const WeaponSpec& s = guns()[(size_t)k];
    WeaponGrip g;
    g.right = Vec3(0.0f, -0.030f, -0.015f);
    g.left = s.leftGripOffset;
    g.longGun = s.cls != WeaponClass::Pistol;
    return g;
}

struct Cmd {
    Vec3 dir;
    int  gait = 0;
    bool crouch = false;
    int  gun = -1;                 // -1 = bare hands
    bool aim = false, fire = false;
    float aimYaw = 0, aimPitch = 0;
    bool guard = false;
    int  punch = 0;                // pressed this frame: 1 light, 2 heavy
    bool foe = false;              // somebody stands in front of the fists
};

Vec3 dirOf(float yaw, float pitch) {
    return Vec3(std::sin(yaw) * std::cos(pitch), std::sin(pitch), std::cos(yaw) * std::cos(pitch));
}

// The upper body of the player as main.cpp has it, frame by frame.
struct Player {
    GaitWalker w;
    WeaponHold hold;
    Melee fists;
    WeaponGrip grip;
    float shot = 99.0f;
    bool  unarmed = true;

    explicit Player(float height = 1.82f) {
        HumanRig r; r.build(height);
        w.init(r, nullptr, Vec3(), true);
        const Physique p = makePhysique(height, 0.15f);
        w.body.applyPhysique(p);
        hold.init(&w.rig);
        fists.init(&w.rig, 0xF157u);
        fists.setBody(p);
        fists.cfg.clench = true;
    }
    void step(float dt, const Cmd& c) {
        unarmed = c.gun < 0;
        const Vec3 look = dirOf(c.aimYaw, c.aimPitch);
        shot = (c.fire && !unarmed) ? 0.0f : shot + dt;
        if (unarmed) {
            fists.setGuard(c.guard);
            if (c.punch) fists.throwPunch(c.punch == 2);
            fists.setTarget(true, look);
        } else { fists.setGuard(false); fists.setTarget(false, Vec3(0, 0, 1)); }
        const bool up = unarmed && (c.guard || fists.busy());
        const bool aiming = !unarmed && (c.aim || firingTurns(c));
        w.body.setAimLock(aiming || up, c.aimYaw);
        w.body.setGaitCap(up ? 0 : 2);
        w.body.setCrouch(c.crouch);
        w.loco.setAim(aiming, look);
        w.loco.setLook(look);
        float armed = unarmed ? 0.0f : aiming ? 0.45f : 1.0f;
        if (up) armed = std::max(armed, 0.55f);
        w.loco.setBurden(0, 0, 0, armed);
        const int gait = aiming ? std::min(c.gait, 1) : c.gait;
        w.body.update(c.dir, gait, dt);
        const CharacterState& cs = w.body.state();
        w.loco.update(cs, dt, w.pose);
        if (unarmed || fadeFists()) {
            if (!unarmed) fists.drop();
            else if (c.foe) fists.aimAt(cs.pos + dirOf(c.aimYaw, 0) * 0.52f + Vec3(0, 1.56f, 0));
            else fists.clearAim();
            fists.update(dt, cs, w.pose);
        } else fists.reset();
        WeaponHoldInput in;
        in.armed = in.hands = !unarmed;
        in.aim = (!unarmed && (c.aim || shot < 0.70f)) ? 1.0f : 0.0f;
        in.aimDir = look;
        in.sprint = (w.body.gaitUsed() == 2 && !aiming) ? saturate((cs.speed - 3.4f) / 1.6f) : 0.0f;
        if (!unarmed) grip = gripOf(c.gun);
        hold.update(dt, in, grip, w.pose);
    }
    // Whoever fires turns to where he fires, and fists come down before a gun goes up.
    bool firingTurns(const Cmd& c) const { return c.fire || shot < 0.70f; }
    bool fadeFists() const { return fists.raised(); }
};

struct Row {
    std::string name;
    float off = 0, skin = -9, gun = -9, gunMove = -9, jumpHand = 0, jumpElbow = 0, bore = 0, step = 0;
    int   skinAt = -1, gunAt = -1;
    float skinT = 0, gunT = 0, jumpT = 0, boreT = 0;
};

const char* boneName(const HumanRig& r, int b) {
    return b < 0 ? "-" : b == r.thigh[0] || b == r.thigh[1] ? "thigh" : b == r.head ? "head"
         : b == r.chest ? "chest" : b == r.pelvis ? "hips" : "belly";
}

struct Case {
    std::string name;
    float seconds = 4;
    std::function<Cmd(float t, float dt)> drive;
    bool  bore = false;            // the barrel has to be on the line all the time after `from`
    float from = 1.0f;
};

Row run(const Case& c, int hz) {
    Player p;
    const HumanRig& r = p.w.rig;
    const float dt = 1.0f / (float)hz;
    Row row; row.name = c.name;
    Vec3 was[4], was2[4];
    int seen = 0;
    float held = 0, still = 0, yawWas = 0;
    bool aimWas = false;
    int gunNow = -1;
    const auto now = [&](float t) { return c.drive(t, dt); };
    for (int i = 0; i < (int)(c.seconds * (float)hz); ++i) {
        const float t = (float)i * dt;
        const Cmd cmd = now(t);
        if (cmd.gun != gunNow) { gunNow = cmd.gun; held = 0; }
        p.step(dt, cmd);
        held += dt;
        const Pose& q = p.w.pose;
        const CharacterState& cs = p.w.body.state();
        const bool up = cmd.aim || p.shot < 0.70f;
        still = up != aimWas || std::fabs(wrapPi(cs.yaw - yawWas)) > 0.5f * dt ? 0.0f : still + dt;
        aimWas = up; yawWas = cs.yaw;
        const Vec3 pts[4] = { q.worldPos[(size_t)r.hand[0]], q.worldPos[(size_t)r.hand[1]],
                              q.worldPos[(size_t)r.lowerarm[0]], q.worldPos[(size_t)r.lowerarm[1]] };
        const Quat back = Quat::rotY(-cs.yaw);
        for (int k = 0; k < 4; ++k) {
            const Vec3 l = rotate(back, pts[k] - q.worldPos[(size_t)r.pelvis]);
            if (seen >= 2 && t > 0.5f) {
                const float d = length(l - was[k] * 2.0f + was2[k]);
                float& j = k < 2 ? row.jumpHand : row.jumpElbow;
                if (d > j) { j = d; if (k < 2) row.jumpT = t; }
                if (k < 2) row.step = std::max(row.step, length(l - was[k]));
            }
            was2[k] = was[k]; was[k] = l;
        }
        ++seen;
        if (t < c.from) continue;
        if (cmd.gun >= 0 && held > 0.55f) row.off = std::max(row.off, holdMiss(r, q, p.hold, p.grip));
        if (c.bore && held > 0.6f) {
            const Vec3 z = rotate(p.hold.gripRot(), Vec3(0, 0, 1));
            const float a = std::acos(clampf(dot(z, dirOf(cmd.aimYaw, cmd.aimPitch)), -1, 1)) * RAD2DEG;
            if (a > row.bore) { row.bore = a; row.boreT = t; }
        }
        if (i % std::max(1, hz / 30)) continue;
        p.w.fit.palette(q, p.w.bones);
        // Arms that hang belong to the gait and have tests of their own.
        if (cmd.gun < 0 && !p.fists.raised() && held > 0.3f) continue;
        for (int s = 0; s < 2; ++s)
            for (int v : gaitMesh().arm[s]) {
                // A clenched fist is shorter than the open hand of the mesh.
                if (cmd.gun < 0 && GaitMesh::mainBone(gaitMesh().body.verts[(size_t)v]) != gaitMesh().ref.lowerarm[s]) continue;
                int where = -1;
                const float d = p.w.solid.depth(q, p.w.skinned(v), &where);
                if (d > row.skin) { row.skin = d; row.skinAt = where; row.skinT = t; }
            }
        if (cmd.gun >= 0 && held > 0.55f)
            for (int n = 0; n < 2; ++n)
                for (int k = 0; k < 45; ++k) {
                    const Vec3 u((float)(k % 3) - 1.0f, (float)(k / 3 % 3) - 1.0f, (float)(k / 9) * 0.5f - 1.0f);
                    const Vec3 h = n ? Vec3(0.018f, 0.018f, 0.24f) : Vec3(0.035f, 0.075f, 0.16f);
                    const Vec3 l = Vec3(u.x * h.x, u.y * h.y, u.z * h.z) + (n ? Vec3(0, 0.03f, 0.30f) : Vec3());
                    int where = -1;
                    const float d = p.w.solid.depth(q, p.hold.gripPos() + rotate(p.hold.gripRot(), l), &where);
                    if (still < 0.30f) row.gunMove = std::max(row.gunMove, d);
                    else if (d > row.gun) { row.gun = d; row.gunAt = where; row.gunT = t; }
                }
    }
    return row;
}

// ---------------------------------------------------------------------------
Vec3 zigzag(float t) {              // a corner of ninety degrees every 0.7 s
    static const Vec3 way[4] = { Vec3(0, 0, 1), Vec3(1, 0, 0), Vec3(0, 0, 1), Vec3(-1, 0, 0) };
    return way[(int)(t / 0.7f) & 3];
}
bool pressed(float t, float dt, float at) { return t >= at && t < at + dt * 0.999f; }

std::vector<Case> armedCases(int g) {
    std::vector<Case> v;
    const std::string n = guns()[(size_t)g].name + ": ";
    const auto add = [&](const char* what, float sec, std::function<Cmd(float, float)> f, bool bore = false) {
        Case c; c.name = n + what; c.seconds = sec; c.bore = bore;
        c.drive = [f, g](float t, float dt) { Cmd k = f(t, dt); if (k.gun == -1) k.gun = g; if (k.gun == -2) k.gun = -1; return k; };
        v.push_back(c);
    };
    const char* pace[3] = { "carried at a walk", "carried at a jog", "carried at a sprint" };
    const char* cut[3] = { "corners at a walk", "corners at a jog", "corners at a sprint" };
    for (int k = 0; k < 3; ++k) {
        add(pace[k], 4, [k](float, float) { Cmd c; c.dir = Vec3(0, 0, 1); c.gait = k; return c; });
        add(cut[k], 5, [k](float t, float) { Cmd c; c.dir = zigzag(t); c.gait = k; return c; });
    }
    add("aim up and down at a jog", 6, [](float t, float) {
        Cmd c; c.dir = Vec3(0, 0, 1); c.gait = 1; c.aim = std::fmod(t, 1.2f) > 0.6f; return c; });
    add("aim up and down at a sprint", 6, [](float t, float) {
        Cmd c; c.dir = Vec3(0, 0, 1); c.gait = 2; c.aim = std::fmod(t, 1.2f) > 0.6f; return c; });
    add("aiming, sideways and back", 8, [](float t, float) {
        Cmd c; c.aim = true; c.gait = t < 4 ? 0 : 1;
        const int k = (int)t & 3;
        c.dir = k == 0 ? Vec3(1, 0, 0) : k == 1 ? Vec3(-1, 0, 0) : k == 2 ? Vec3(0, 0, -1) : Vec3(0, 0, 1);
        return c; }, true);
    add("aiming up and down on the move", 8, [](float t, float) {
        Cmd c; c.aim = true; c.gait = 0; c.dir = Vec3(t < 4 ? 1.0f : 0.0f, 0, t < 4 ? 0.0f : -1.0f);
        c.aimPitch = 0.80f * std::sin(t * 1.6f); return c; }, true);
    add("aiming, the camera sweeps round", 8, [](float t, float) {
        Cmd c; c.aim = true; c.gait = 0; c.dir = Vec3(1, 0, 0);
        c.aimYaw = 1.5f * std::sin(t * 1.3f); return c; }, true);
    add("fire from the hip, looking behind", 5, [](float t, float) {
        Cmd c; c.dir = Vec3(0, 0, 1); c.gait = 1; c.aimYaw = 2.4f + t * 0.5f; c.fire = t > 1.0f; return c; });
    add("fire on the run, looking ahead", 5, [](float t, float) {
        Cmd c; c.dir = Vec3(0, 0, 1); c.gait = 2; c.aimYaw = 0.3f; c.fire = std::fmod(t, 1.5f) < 0.3f; return c; });
    add("drawn and put away at a jog", 6, [](float t, float) {
        Cmd c; c.dir = Vec3(0, 0, 1); c.gait = 1; if (std::fmod(t, 1.4f) > 0.7f) c.gun = -2; return c; });
    add("changed for the next one at a jog", 6, [g](float t, float) {
        Cmd c; c.dir = Vec3(0, 0, 1); c.gait = 1; if (std::fmod(t, 1.4f) > 0.7f) c.gun = (g + 1) % 6; return c; });
    add("changed while aiming", 6, [g](float t, float) {
        Cmd c; c.aim = true; if (std::fmod(t, 1.4f) > 0.7f) c.gun = (g + 5) % 6; return c; });
    add("crouched, still and walking", 6, [](float t, float) {
        Cmd c; c.crouch = true; if (t > 2.5f) c.dir = Vec3(0, 0, 1); return c; });
    add("crouched, aiming about", 8, [](float t, float) {
        Cmd c; c.crouch = c.aim = true; if (t > 3) c.dir = Vec3(1, 0, 0);
        c.aimPitch = 0.5f * std::sin(t * 1.6f); return c; }, true);
    return v;
}

std::vector<Case> fistCases() {
    std::vector<Case> v;
    const auto add = [&](const std::string& what, float sec, std::function<Cmd(float, float)> f) {
        Case c; c.name = "fists: " + what; c.seconds = sec; c.drive = f; c.from = 0.5f; v.push_back(c);
    };
    const char* where[4] = { "standing", "walking", "walking sideways", "turning" };
    for (int foe = 0; foe < 2; ++foe)
        for (int m = 0; m < 4; ++m) {
            const auto base = [m, foe](float t) {
                Cmd c; c.foe = foe != 0; c.gait = 1;
                if (m == 1) c.dir = Vec3(0, 0, 1);
                if (m == 2) c.dir = Vec3(1, 0, 0);
                if (m == 3) c.aimYaw = 1.4f * std::sin(t * 2.0f);
                return c; };
            const std::string at = std::string(where[m]) + (foe ? ", at a face" : ", at the air");
            if (!foe) add("guard up and down, " + std::string(where[m]), 5, [base](float t, float) {
                Cmd c = base(t); c.guard = std::fmod(t, 1.0f) > 0.5f; return c; });
            add("jabs, " + at, 5, [base](float t, float dt) {
                Cmd c = base(t); c.punch = pressed(std::fmod(t, 0.8f), dt, 0.4f) ? 1 : 0; return c; });
            add("cross and hook, " + at, 5, [base](float t, float dt) {
                Cmd c = base(t); c.punch = pressed(std::fmod(t, 0.8f), dt, 0.4f) ? 2 : 0; return c; });
            add("one after another, " + at, 5, [base](float t, float dt) {
                Cmd c = base(t); c.punch = pressed(std::fmod(t, 0.2f), dt, 0.1f) ? (std::fmod(t, 0.8f) < 0.4f ? 1 : 2) : 0; return c; });
            add("jabs out of the guard, " + at, 5, [base](float t, float dt) {
                Cmd c = base(t); c.guard = true; c.punch = pressed(std::fmod(t, 0.6f), dt, 0.3f) ? 1 : 0; return c; });
        }
    add("a gun drawn out of the guard", 6, [](float t, float) {
        Cmd c; c.dir = Vec3(0, 0, 1); c.guard = true; if (std::fmod(t, 1.6f) > 0.8f) c.gun = 2; return c; });
    add("a gun drawn in the middle of a punch", 6, [](float t, float dt) {
        Cmd c; const float u = std::fmod(t, 1.6f);
        c.punch = pressed(u, dt, 0.5f) ? 2 : 0; if (u > 0.65f && u < 1.2f) c.gun = 0; return c; });
    return v;
}

// ---------------------------------------------------------------------------
//  From the button to the thing done, seconds.
// ---------------------------------------------------------------------------
float timeToAim(int gun, int gait, int hz) {
    Player p;
    const float dt = 1.0f / (float)hz;
    float t = 0;
    Cmd c; c.gun = gun; c.gait = gait; if (gait >= 0) c.dir = Vec3(0, 0, 1); else c.gait = 0;
    for (int i = 0; i < 2 * hz; ++i) p.step(dt, c);
    c.aim = true;
    for (int i = 0; i < 2 * hz; ++i) {
        p.step(dt, c); t += dt;
        const Vec3 z = rotate(p.hold.gripRot(), Vec3(0, 0, 1));
        if (dot(z, Vec3(0, 0, 1)) > std::cos(3.0f * DEG2RAD)) return t;
    }
    return 9;
}

// ... to the arm being out.
float timeToHit(bool heavy, int hand, int hz) {
    Player p;
    const HumanRig& r = p.w.rig;
    const float dt = 1.0f / (float)hz;
    Cmd c;
    for (int i = 0; i < hz; ++i) p.step(dt, c);
    if (hand == 0) {                       // the other hand first
        c.punch = 1; p.step(dt, c); c.punch = 0;
        for (int i = 0; i < 2 * hz; ++i) p.step(dt, c);
    }
    c.punch = heavy ? 2 : 1;
    float best = 0, at = 9;
    std::vector<float> out;
    for (int i = 0; i < hz; ++i) {
        p.step(dt, c); c.punch = 0;
        const Pose& q = p.w.pose;
        float m = 0;
        for (int s = 0; s < 2; ++s)
            m = std::max(m, dot(q.worldPos[(size_t)r.hand[s]] - q.worldPos[(size_t)r.chest], dirOf(p.w.body.state().yaw, 0)));
        out.push_back(m); best = std::max(best, m);
    }
    for (size_t i = 0; i < out.size(); ++i) if (out[i] > 0.93f * best) { at = (float)(i + 1) * dt; break; }
    return at;
}

// Pressed five times, a fifth of a second apart: how many blows come of it.
int blowsOf(int presses, float apart, int hz) {
    Player p;
    const float dt = 1.0f / (float)hz;
    int n = 0; bool was = false;
    for (int i = 0; i < 4 * hz; ++i) {
        const float t = (float)i * dt;
        Cmd c;
        for (int k = 0; k < presses; ++k) if (pressed(t, dt, 1.0f + (float)k * apart)) c.punch = 1;
        p.step(dt, c);
        const bool on = p.fists.striking();
        if (on && !was) ++n;
        was = on;
    }
    return n;
}

} // namespace

int main(int argc, char** argv) {
    g_all = argc > 1;
    (void)argv;
    gaitMesh(); guns();
    const float arm = [] { HumanRig r; r.build(1.82f); return r.armReach; }();

    std::vector<Case> cases;
    for (int g = 0; g < 6; ++g) for (Case& c : armedCases(g)) cases.push_back(c);
    const size_t armedN = cases.size();
    for (Case& c : fistCases()) cases.push_back(c);
    const int rate[3] = { 30, 60, 144 };
    std::vector<Row> rows(cases.size() * 3);
    std::atomic<size_t> next{ 0 };
    std::vector<std::thread> pool;
    for (unsigned i = 0; i < std::max(2u, std::thread::hardware_concurrency() / 3); ++i)
        pool.emplace_back([&] {
            for (size_t k; (k = next++) < rows.size();) rows[k] = run(cases[k / 3], rate[k % 3]);
        });
    for (std::thread& t : pool) t.join();

    // What is allowed. A hand presses into what it leans on, cloth gives.
    // The arm that hangs is 30 mm in the hips of the lofted body before a fist is up.
    // Going up it passes its own shoulder, and there the lofted body bulges.
    const float kSkinFist = 0.076f;
    const float kOff = 0.006f, kSkin = 0.035f, kGun = 0.030f, kGunMove = 0.080f, kBore = 3.0f;
    const float kJumpGun = 0.030f, kJumpFist = 0.120f;
    const HumanRig& ref = gaitMesh().ref;
    Row w[2][3];
    printf("%-52s  hz  off mm  skin mm        gun mm         hand/elbow mm   bore\n", "");
    for (size_t k = 0; k < rows.size(); ++k) {
        const Row& r = rows[k];
        const int hz = rate[k % 3];
        const bool gun = k / 3 < armedN;
        const float jump = gun ? kJumpGun : kJumpFist;
        const bool bad = r.off > kOff || r.skin > (gun ? kSkin : kSkinFist) || r.gun > kGun || r.gunMove > kGunMove || r.bore > kBore ||
                         (hz == 144 && std::max(r.jumpHand, r.jumpElbow) > jump);
        if (bad || g_all)
            printf("%-52s %3d  %5.1f  %5.0f %-6s@%.1f %5.0f %-6s@%.1f %4.0f/%-4.0f@%.2f %5.1f@%.1f\n",
                   r.name.c_str(), hz, r.off * 1000, r.skin * 1000, boneName(ref, r.skinAt), r.skinT, r.gun * 1000,
                   boneName(ref, r.gunAt), r.gunT, r.jumpHand * 1000, r.jumpElbow * 1000, r.jumpT, r.bore, r.boreT);
        Row& t = w[gun ? 0 : 1][k % 3];
        t.off = std::max(t.off, r.off); t.skin = std::max(t.skin, r.skin); t.gun = std::max(t.gun, r.gun); t.gunMove = std::max(t.gunMove, r.gunMove);
        t.jumpHand = std::max(t.jumpHand, r.jumpHand); t.jumpElbow = std::max(t.jumpElbow, r.jumpElbow);
        t.bore = std::max(t.bore, r.bore);
    }
    for (int k = 0; k < 3; ++k) {
        printf("with a gun, %d fps\n", rate[k]);
        check(w[0][k].off < kOff, "worst hand off the gun, m", w[0][k].off);
        check(w[0][k].skin < kSkin, "forearm or hand in the body, m", w[0][k].skin);
        check(w[0][k].gun < kGun, "the gun in the body, held steady, m", w[0][k].gun);
        check(w[0][k].gunMove < kGunMove, "the gun in the body on its way, m", w[0][k].gunMove);
        check(w[0][k].bore < kBore, "the bore off the aim line, degrees", w[0][k].bore);
        if (k == 2) check(std::max(w[0][k].jumpHand, w[0][k].jumpElbow) < kJumpGun, "a hand or an elbow jumps, m",
                          std::max(w[0][k].jumpHand, w[0][k].jumpElbow));
        printf("bare hands, %d fps\n", rate[k]);
        check(w[1][k].skin < kSkinFist, "forearm in the body, m", w[1][k].skin);
        if (k == 2) check(std::max(w[1][k].jumpHand, w[1][k].jumpElbow) < kJumpFist, "a hand or an elbow jumps, m",
                          std::max(w[1][k].jumpHand, w[1][k].jumpElbow));
    }
    printf("arm %.3f m; worst forearm in the body is %.0f %% of it\n", arm, 100.0f * w[0][2].skin / arm);

    printf("times\n");
    float aimLo = 9, aimHi = 0;
    for (int hz : rate) {
        printf("  %3d fps: aim up", hz);
        for (int g : { 0, 2 }) for (int m : { -1, 1, 2 }) {
            const float t = timeToAim(g, m, hz);
            aimLo = std::min(aimLo, t); aimHi = std::max(aimHi, t);
            printf(" %.3f", t);
        }
        printf(" | jab %.3f cross %.3f hook %.3f", timeToHit(false, 1, hz), timeToHit(true, 1, hz), timeToHit(true, 0, hz));
        printf(" | blows of 5 presses 0.20 apart %d, 0.30 apart %d\n", blowsOf(5, 0.20f, hz), blowsOf(5, 0.30f, hz));
    }
    check(aimHi < 0.30f, "slowest gun on the line, s", aimHi);
    for (int heavy = 0; heavy < 2; ++heavy) {
        const float a = timeToHit(heavy != 0, 1, 30), b = timeToHit(heavy != 0, 1, 144);
        check(std::fabs(a - b) < 0.034f, heavy ? "a cross at 30 fps against 144, s" : "a jab at 30 fps against 144, s", a - b);
    }
    check(blowsOf(5, 0.30f, 60) == 5, "five presses 0.3 s apart are five blows", blowsOf(5, 0.30f, 60));
    printf(g_bad ? "\n%d FAILED\n" : "\nall ok\n", g_bad);
    return g_bad ? 1 : 0;
}
