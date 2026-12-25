// =============================================================================
//  jump_land.cpp - what the ground gets of a man who comes down on it.
//
//  Off a ledge into the frame of the game (jump_game.h): every height the plan
//  names, from a stand, a walk, a jog and a sprint; 1.55, 1.79 and 1.96 m tall;
//  at 15, 30, 36, 60 and 144 fps; far from the origin and not along an axis.
//
//    * the landing is the one its height asks for, and he is on his feet after
//    * nothing of him is more than 2 cm in the ground
//    * a palm, and a foot that kneels, stay where they were put, within 2 cm
//    * no bone jumps when one owner of the body hands it to another
//    * the run goes on after a roll
//    * ice and a lame leg are a slip he catches: only more than 2.5 of his height fells him
//
//    jump_land.exe [-v] [stature] [fps]
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\jump_land.cpp
//       src\anim\Jump.cpp src\anim\HeroMotion.cpp src\anim\Vault.cpp src\anim\Locomotion.cpp src\anim\Knockdown.cpp
//       src\anim\Skeleton.cpp src\anim\BodyPlan.cpp src\game\Jumper.cpp src\game\Character.cpp
//       src\game\Physique.cpp src\body\AirBody.cpp src\body\Dive.cpp src\body\BodyTypes.cpp src\phys\Static.cpp
//       /Fobuild\tobj\ /Fe:build\jump_land.exe
// =============================================================================
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "jump_game.h"

static int g_fail = 0, g_ok = 0;
static bool g_loud = false;

struct Worst {
    float v = 0; char at[96] = "";
    void see(float x, const char* tag) { if (x > v) { v = x; std::snprintf(at, sizeof at, "%s", tag); } }
};
static void most(const char* what, const Worst& w, float lim) {
    const bool ok = w.v <= lim;
    std::printf("  %s  %-52s %7.3f (%.3f)  %s\n", ok ? "ok  " : "FAIL", what, w.v, lim, w.at);
    ok ? ++g_ok : ++g_fail;
}
static void check(bool ok, const char* what) {
    if (!ok || g_loud) std::printf("  %s  %s\n", ok ? "ok  " : "FAIL", what);
    ok ? ++g_ok : ++g_fail;
}

static const char* kPace[4] = { "stand", "walk", "jog", "sprint" };

int main(int argc, char** argv) {
    float onlyTall = 0, onlyHz = 0;
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "-v")) g_loud = true;
        else { const float x = (float)std::atof(argv[i]); (x < 3.0f ? onlyTall : onlyHz) = x; }
    }
    const float yaw = 0.64f;
    const Vec3 fwd(std::sin(yaw), 0, std::cos(yaw)), from(412.0f, 0, -655.0f);
    const float room[4] = { 0.30f, 1.8f, 4.5f, 8.0f };

    Worst deepOwn, deepFeet, palm, knee, jumpSlow, jumpFast, seam;
    for (float tall : { 1.55f, 1.79f, 1.96f }) for (float hz : { 15.0f, 30.0f, 36.0f, 60.0f, 144.0f }) {
        if ((onlyTall > 0 && tall != onlyTall) || (onlyHz > 0 && hz != onlyHz)) continue;
        for (float h : { 0.5f, 1.0f, 1.5f, 2.5f, 3.5f, 8.0f }) for (int pace = 0; pace < 4; ++pace) {
            Game g;
            g.phys = makePhysique(tall, 0.0f);
            const float edge = room[pace];
            g.ground = [=](float x, float z) { return (x - from.x) * fwd.x + (z - from.z) * fwd.z < edge ? h : 0.0f; };
            g.init(from, yaw);
            BodyBalls balls; balls.build(g.rig);
            const float dt = 1.0f / hz;
            char tag[96];
            float before = 0, landT = -1, after = 0;
            AirLanding how = AirLanding::Knees;
            std::vector<Vec3> was, vel;
            int frames = 0, mode = 0, modeAge = 99;
            Vec3 hand[2]; bool on[2] = { false, false };
            float lying = 0;
            while (g.t < 14.0f && (landT < 0 || g.t < landT + 3.0f)) {
                const Vec3 p = g.hero.state().pos;
                const float along = dot(p - from, fwd);
                Move m; m.gait = std::max(pace - 1, 0);
                if (g.t > 0.5f && !(pace == 0 && along > edge)) m.dir = fwd;
                if (along < edge) before = g.hero.state().speed;
                g.step(m, dt);
                std::snprintf(tag, sizeof tag, "%.1f m %s, %.2f tall, %.0f fps, %.2f s", h, kPace[pace], tall, hz, landT < 0 ? 0.0f : g.t - landT);
                if (g.jumper.state().landed && landT < 0) { landT = g.t; how = g.landed; }
                if (g.fall.active()) { lying += dt; was.clear(); vel.clear(); frames = 0; continue; }
                const bool own = g.air.owns();
                const int now = own ? 2 : g.jumper.airborne() ? 1 : 0;
                if (now != mode) { mode = now; modeAge = 0; } else ++modeAge;

                if (landT >= 0) {
                    if (own) {
                        AcroWorld w; w.groundY = 0;
                        deepOwn.see(-balls.gap(g.pose, w, false), tag);
                    } else for (int i = 0; i < 2; ++i) {
                        const Vec3 kn = g.pose.worldPos[(size_t)g.rig.calf[i]];
                        knee.see(0.055f * g.rig.scale - kn.y, tag);
                        // Against the ground he landed on: the ledge behind his heels has no wall here.
                        const Vec3 a = g.pose.worldPos[(size_t)g.rig.foot[i]];
                        for (float z : { -0.055f * g.rig.scale, g.rig.plan.ballZ })
                            deepFeet.see(-(a + rotate(g.pose.worldRot[(size_t)g.rig.foot[i]], Vec3(0, -g.rig.ankleHeight, z))).y, tag);
                    }
                    if (own && how == AirLanding::Hands) for (int i = 0; i < 2; ++i) {
                        // A palm carries while it lies on the ground.
                        const Vec3 q = g.pose.worldPos[(size_t)g.rig.hand[i]];
                        const float since = g.t - landT;
                        const bool down = since > 0.36f && since < 0.50f;
                        if (down && on[i]) palm.see(lengthXZ(q - hand[i]), tag);
                        if (down && !on[i]) hand[i] = q;
                        if (down) palm.see(std::fabs(q.y - 0.045f * g.rig.scale), tag);
                        if (g_loud && down) std::printf("palm %s hand %d y %.3f moved %.3f\n", tag, i, q.y - 0.045f * g.rig.scale, on[i] ? lengthXZ(q - hand[i]) : 0.0f);
                        on[i] = down;
                    }
                }
                const int bones[9] = { g.rig.pelvis, g.rig.head, g.rig.chest, g.rig.hand[0], g.rig.hand[1], g.rig.foot[0], g.rig.foot[1], g.rig.calf[0], g.rig.calf[1] };
                std::vector<Vec3> at(9), v(9);
                for (int i = 0; i < 9; ++i) at[i] = g.pose.worldPos[(size_t)bones[i]];
                if (frames > 0) for (int i = 0; i < 9; ++i) v[i] = (at[i] - was[i]) * hz;
                // How far a bone is from where its own speed would have put it: a
                // jump is that distance whatever the frame rate.
                if (frames > 1 && along > edge - 0.5f) for (int i = 0; i < 9; ++i) {
                    // What the ground itself takes off him, on the frames about the touch, is his.
                    const bool touch = (landT >= 0 && g.t - landT < 0.05f) || (landT < 0 && along > edge + 0.3f && std::min(g.sole(0), g.sole(1)) < 0.02f);
                    const float own_ = touch ? length(Vec3(before, landT < 0 ? g.jumper.state().vy : g.landVy, 0)) : 0.0f;
                    const float off = std::max(length(v[i] - vel[i]) - own_, 0.0f) * dt;
                    static const char* kBone[9] = { "pelvis", "head", "chest", "hand L", "hand R", "foot L", "foot R", "knee L", "knee R" };
                    std::snprintf(tag, sizeof tag, "%.1f m %s, %.2f tall, %.2f s, %s", h, kPace[pace], tall, landT < 0 ? along - edge : g.t - landT, kBone[i]);
                    if (g_loud && hz > 100 && off > 0.045f) std::printf("jump %.3f %s own %d v %.1f %.1f %.1f was %.1f %.1f %.1f\n", off, tag, own, v[i].x, v[i].y, v[i].z, vel[i].x, vel[i].y, vel[i].z);
                    if (hz > 100.0f) { (own ? jumpFast : jumpSlow).see(off, tag); if (modeAge < 2) seam.see(off, tag); }
                }
                was = at; vel = v; ++frames;
                if (landT >= 0) after = g.hero.state().speed;
            }
            char what[160];
            const AirLanding want = h > 2.5f * tall ? AirLanding::Fall : h < 1.2f * tall ? AirLanding::Knees : pace >= 2 ? AirLanding::Roll : AirLanding::Hands;
            std::snprintf(what, sizeof what, "%.1f m %s, %.2f tall, %.0f fps: lands on %s, wanted %s", h, kPace[pace], tall, hz, airLandingName(how), airLandingName(want));
            check(how == want, what);
            if (want != AirLanding::Fall) {
                std::snprintf(what, sizeof what, "%.1f m %s, %.2f tall, %.0f fps: %.2f s down, wanted none", h, kPace[pace], tall, hz, lying);
                check(lying == 0, what);
                if (pace > 0 && want != AirLanding::Hands) {
                    std::snprintf(what, sizeof what, "%.1f m %s, %.2f tall, %.0f fps: runs on at %.2f of %.2f m/s", h, kPace[pace], tall, hz, after, before);
                    check(after > 0.85f * before, what);
                }
            }
        }
    }
    // The player is steady: ice, a lame leg or both never put him down from anything
    // under two and a half of his own heights, stepping off or jumping off.
    int runs = 0, fell = 0, stood = 0, slips = 0; float held = 0;
    for (float tall : { 1.55f, 1.79f, 1.96f }) for (float hz : { 15.0f, 30.0f, 36.0f, 60.0f, 144.0f }) {
        if ((onlyTall > 0 && tall != onlyTall) || (onlyHz > 0 && hz != onlyHz)) continue;
        for (float share : { 0.10f, 0.35f, 0.70f, 1.10f, 1.30f, 1.90f, 2.40f, 2.75f }) for (int pace = 0; pace < 4; ++pace)
        for (int bad = 0; bad < 4; ++bad) for (int leap = 0; leap < 2; ++leap) {
            const float h = share * tall, edge = room[pace];
            if (leap && (pace == 0 || (h + 1.0f > 2.5f * tall && share < 2.5f))) continue;    // he falls from the top of a leap
            Game g;
            g.phys = makePhysique(tall, 0.0f);
            g.traction = bad & 1 ? 0.14f : 1.0f; g.limp = bad & 2 ? 0.9f : 0.0f;
            g.ground = [=](float x, float z) { return (x - from.x) * fwd.x + (z - from.z) * fwd.z < edge ? h : 0.0f; };
            g.init(from, yaw);
            const float dt = 1.0f / hz;
            float landT = -1, noStick = 0; bool pressed = false;
            while (g.t < 40.0f && (landT < 0 || g.t < landT + 2.5f)) {
                const float along = dot(g.hero.state().pos - from, fwd);
                Move m; m.gait = std::max(pace - 1, 0);
                if (g.t > 0.5f && !(pace == 0 && along > edge)) m.dir = fwd;
                if (leap && !pressed && along > edge - 0.3f) m.jump = pressed = true;
                g.step(m, dt);
                if (g.jumper.state().landed && landT < 0 && along > edge - 0.3f) landT = g.t;
                if (g.air.owns()) noStick += dt;
            }
            ++runs; slips += g.slips;
            const bool up = share > 2.5f;
            if (!up && g.trips) { ++fell; std::printf("  down: %.2f of %.2f m, %s, %.0f fps, %s%s%s\n", share, tall, kPace[pace], hz, bad & 1 ? "ice " : "", bad & 2 ? "lame " : "", leap ? "leap" : ""); }
            if (up && !g.trips) ++stood;
            if (pace > 0) held = std::max(held, noStick);
        }
    }
    std::printf("  %d drops dry, on ice, lame and both: %d slips caught, stick held at most %.2f s\n", runs, slips, held);
    check(fell == 0, "nothing under 2.5 of his height puts him down");
    check(stood == 0, "everything over it does");
    most("rolling or kneeling, deepest in the ground, m", deepOwn, 0.02f);
    most("landing and running on, deepest sole, m", deepFeet, 0.02f);
    most("landing and running on, deepest knee, m", knee, 0.02f);
    most("a palm off its spot, m", palm, 0.02f);
    if (onlyHz == 0 || onlyHz > 100) {
        most("a bone off its own way in 1/144 s, m", jumpSlow, 0.05f);
        most("... in a roll or on the hands, m", jumpFast, 0.09f);
        most("... where the owner changes, m", seam, 0.05f);
    }
    std::printf("%s (%d ok, %d failed)\n", g_fail ? "FAILED" : "PASSED", g_ok, g_fail);
    return g_fail != 0;
}
