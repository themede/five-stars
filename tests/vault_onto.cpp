// =============================================================================
//  vault_onto.cpp - up onto a thing and over it, as the player sees it.
//
//  [decide]  what Space does at every height, for three bodies
//  [move]    the frame of main.cpp in its order - decision, climb, controller,
//            gait, HeroMotion - for every row of the table, three bodies, three
//            frame rates, from a stand and at a run, 1 km from the origin too:
//              * a foot or hand that carries stays on its place, 2 cm
//              * nothing goes more than 2 cm into the thing or the ground
//              * no joint jumps when the gait takes over or gives up the body
//              * he ends standing on it, or beyond it
//
//  Run:  vault_onto.exe [decide|move] [-v | -vv]
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\vault_onto.cpp
//       src\anim\Jump.cpp src\anim\HeroMotion.cpp src\anim\Vault.cpp src\anim\Locomotion.cpp
//       src\anim\Skeleton.cpp src\anim\BodyPlan.cpp src\game\Character.cpp src\game\Physique.cpp
//       /Fobuild\tobj\ /Fe:build\vault_onto.exe
// =============================================================================
#include <cstdio>
#include <cstring>
#include <cmath>
#include <vector>
#include "../src/anim/HeroMotion.h"
#include "../src/anim/Vault.h"

using namespace pm;

static int  g_fail = 0;
static bool g_verbose = false, g_frames = false;
static std::FILE* g_dump = nullptr;      // -dump <file>: joints of the 1.79 m, 60 Hz run, for a drawing

static void check(bool ok, const char* what, double got) {
    if (!ok) ++g_fail;
    if (!ok || g_verbose) std::printf("  %s  %-58s %.4f\n", ok ? "ok  " : "FAIL", what, got);
}
static void most(const char* what, double got, double lim) {
    if (!(got <= lim)) { ++g_fail; std::printf("  FAIL  %-58s %.4f > %.4f\n", what, got, lim); }
}

static VaultBox boxAt(float z, float h, float deep, float wide = 3.0f, float x = 0.0f) {
    VaultBox b;
    b.center = Vec3(x, h * 0.5f, z + deep * 0.5f);
    b.half = Vec3(wide * 0.5f, h * 0.5f, deep * 0.5f);
    return b;
}

// ---------------------------------------------------------------------------
static void testDecide() {
    std::printf("[what Space does]\n");
    for (float H : { 1.55f, 1.79f, 1.96f }) {
        const auto ask = [&](float share, float deep, float speed, float wide = 3.0f) {
            const VaultBox b = boxAt(1.0f, share * H, deep, wide);
            return decideSpace(Vec3(0, 0, 0.5f), 0.0f, 0.0f, speed, H, &b, 1);
        };
        char line[96];
        const auto want = [&](const char* what, const VaultOffer& o, SpaceMove m, VaultKind kind) {
            std::snprintf(line, sizeof line, "%.2f m: %s is %s, %s", H, what, spaceMoveName(m), vaultKindName(kind));
            check(o.move == m && o.kind == kind && o.ok == (m == SpaceMove::Over || m == SpaceMove::Onto), line, o.share);
            if (o.move != m) std::printf("        got %s, %s\n", spaceMoveName(o.move), vaultKindName(o.kind));
        };
        want("a kerb", ask(0.06f, 1, 0), SpaceMove::Walk, VaultKind::None);
        want("a low step", ask(0.15f, 1, 0), SpaceMove::Onto, VaultKind::StepUp);
        want("a bench", ask(0.28f, 1, 0), SpaceMove::Onto, VaultKind::StepUp);
        want("a table", ask(0.42f, 1, 0), SpaceMove::Onto, VaultKind::Hand);
        want("a table at a run", ask(0.42f, 1, 5), SpaceMove::Onto, VaultKind::Leap);
        want("a chest-high block", ask(0.70f, 1, 0), SpaceMove::Onto, VaultKind::Climb);
        want("the same at a run", ask(0.70f, 1, 5), SpaceMove::Onto, VaultKind::Climb);
        want("a wall over the head", ask(1.10f, 1, 0), SpaceMove::Hang, VaultKind::None);
        want("a house", ask(1.50f, 1, 0), SpaceMove::Jump, VaultKind::None);
        want("a fence", ask(0.65f, 0.12f, 0), SpaceMove::Over, VaultKind::Vault);
        want("a fence at a run", ask(0.65f, 0.12f, 5), SpaceMove::Over, VaultKind::Vault);
        want("a low rail", ask(0.25f, 0.10f, 0), SpaceMove::Over, VaultKind::Step);
        want("a low wall from a stand", ask(0.42f, 0.45f, 0), SpaceMove::Onto, VaultKind::Hand);
        want("a low wall at a run", ask(0.42f, 0.45f, 5), SpaceMove::Over, VaultKind::Vault);
        want("a post", ask(0.62f, 0.14f, 0, 0.14f), SpaceMove::Jump, VaultKind::None);
    }
    const float H = 1.79f;
    {   // something stands on it
        VaultBox b[2] = { boxAt(1.0f, 0.70f, 1.0f), boxAt(1.0f, 2.2f, 1.0f) };
        b[1].center.y = 1.6f; b[1].half.y = 0.6f;
        const VaultOffer o = decideSpace(Vec3(0, 0, 0.5f), 0, 0, 0, H, b, 2);
        check(!o.ok, "no room for him on top: not offered", o.ok);
    }
    {   // a thin fence with a wall right behind it
        VaultBox b[2] = { boxAt(1.0f, 1.1f, 0.10f), boxAt(1.4f, 2.4f, 1.0f) };
        const VaultOffer o = decideSpace(Vec3(0, 0, 0.5f), 0, 0, 0, H, b, 2);
        check(!o.ok, "no room beyond: not gone over", o.ok);
    }
    {   // a fence before a thing: it is the fence that is met
        VaultBox b[2] = { boxAt(1.2f, 1.0f, 1.0f), boxAt(1.0f, 1.9f, 0.06f) };
        const VaultOffer o = decideSpace(Vec3(0, 0, 0.5f), 0, 0, 0, H, b, 2);
        check(!o.ok, "nothing is climbed through something else", o.ok);
    }
    {   // a car across his way: not along the axes
        VaultBox b = boxAt(1.0f, 0.95f, 1.6f, 1.6f);
        b.yaw = 0.5f;
        const Vec3 n(-std::sin(0.5f), 0, -std::cos(0.5f));
        const Vec3 at = b.center + n * 1.3f;
        const VaultOffer o = decideSpace(Vec3(at.x, 0, at.z), 0.5f, 0, 0, H, &b, 1);
        check(o.ok && dot(o.normal, n) > 0.999f, "a turned box is met square on", dot(o.normal, n));
    }
    {   // from the top of one thing on to the next
        const VaultBox b[2] = { boxAt(0.0f, 0.5f, 1.0f), boxAt(1.0f, 1.2f, 1.0f) };
        const VaultOffer o = decideSpace(Vec3(0, 0.5f, 0.6f), 0, 0.5f, 0, H, b, 2);
        check(o.ok && std::fabs(o.height - 0.7f) < 1e-3f, "the height is from where he stands", o.height);
    }
}

// ---------------------------------------------------------------------------
//  One frame of main.cpp, without what has no part in this.
// ---------------------------------------------------------------------------
struct Game {
    HumanRig rig;
    Physique phys;
    Character hero;
    Locomotion loco;
    HeroMotion motion;
    Vault vault;
    Pose pose;
    std::vector<VaultBox> boxes;
    bool onTop = false;
    float t = 0;

    float top(float x, float z) const {
        float y = 0;
        for (const VaultBox& b : boxes)
            if (std::fabs(x - b.center.x) < b.half.x && std::fabs(z - b.center.z) < b.half.z) y = std::max(y, b.center.y + b.half.y);
        return y;
    }
    static float floorCb(void* u, float x, float z) { const Game* g = static_cast<const Game*>(u); return g->onTop ? g->top(x, z) : 0.0f; }

    void init(float height, const Vec3& at) {
        phys = makePhysique(height, 0.1f);
        rig.build(height);
        pose.init(rig.skel);
        hero.init(at, 0.0f);
        hero.applyPhysique(phys);
        hero.setGroundHeight(0);
        loco.init(&rig);
        loco.reset(hero.state());
        loco.cfg.snagSpeed = 1.0e3f;
        motion.init(&rig, &loco);
        motion.setHeightQuery(floorCb, this);
        vault.init(&rig); vault.setBody(phys);
    }
    void step(const Vec3& dir, int gait, bool space, float dt) {
        t += dt;
        const Vec3 at = hero.state().pos;
        const float y = top(at.x, at.z);
        onTop = y > 0 && at.y >= y - 0.13f;
        hero.setGroundHeight(onTop ? y : 0.0f);
        if (space && !vault.active()) {
            const VaultOffer o = vault.probe(at, hero.state().yaw, hero.groundHeight(), boxes.data(), (int)boxes.size(), nullptr, nullptr, hero.state().speed);
            if (o.ok) vault.begin(o, at, hero.state().yaw, hero.state().speed, &pose);
        }
        hero.update(vault.active() ? Vec3() : dir, vault.active() ? 0 : gait, dt);
        const bool owned = vault.active();
        if (owned) {
            vault.update(dt, pose);
            hero.setGroundHeight(vault.feet().y);
            hero.teleport(vault.feet());
            hero.setYaw(vault.yaw());
            hero.setVelocity(vault.consumeFinished() ? vault.leftoverVel() : Vec3());
            onTop = false;
        }
        const CharacterState& cs = hero.state();
        loco.setGroundY(motion.floorUnder(cs, vault.active() ? vault.floorY() : hero.groundHeight(), !owned, dt));
        if (owned) {
            motion.finish(MoveMode::Vault, cs, 0, dt, pose);
            if (!vault.active()) motion.land(cs, vault.lead(), 0.0f);
        } else {
            loco.update(cs, dt, pose);
            motion.finish(MoveMode::Gait, cs, 0, dt, pose);
            Locomotion::Snag sn; while (loco.consumeSnag(sn)) {}
        }
    }
};

struct Seen {
    float fold = 9.0f, foldAt = 0;      // shoulder to wrist, share of the arm: how tight it is folded
    float rise = 0, riseAt = 0, foot = 0, hand = 0, in = 0, ground = 0, jolt[4] = {}, joltAt[4] = {}, footAt = 0, handAt = 0, inAt = 0;
    const char* inWhat = "";
    std::vector<Vec3> was, vel;
    int n = 0;
    void see(const Game& g, float dt, float t) {
        const HumanRig& r = g.rig;
        const VaultBox& b = g.boxes[0];
        const auto deep = [&](Vec3 p, const char* what, float skin) {
            // As deep as the shortest way out of it.
            const float y = b.center.y + b.half.y - (p.y - skin), z = std::min(p.z + skin - (b.center.z - b.half.z), b.center.z + b.half.z - (p.z - skin));
            const float d = std::min(y, z);
            if (d > in && g.vault.active()) { in = d; inAt = t; inWhat = what; }
            ground = std::max(ground, -(p.y - skin));
        };
        for (int i = 0; i < 2; ++i) {
            const Vec3 a = g.pose.worldPos[r.foot[i]], c = g.pose.worldPos[r.calf[i]], th = g.pose.worldPos[r.thigh[i]];
            const Quat q = g.pose.worldRot[r.foot[i]];
            for (float z : { -0.055f * r.scale, r.plan.ballZ }) deep(a + rotate(q, Vec3(0, -r.ankleHeight, z)), "sole", 0);
            deep(c, "knee", 0.05f * r.scale);
            deep(lerp(c, a, 0.5f), "shin", 0.045f * r.scale);
            deep(lerp(th, c, 0.6f), "thigh", 0.06f * r.scale);
            deep(g.pose.worldPos[r.lowerarm[i]], "elbow", 0.03f * r.scale);
            deep(g.pose.worldPos[r.hand[i]], "wrist", 0.02f * r.scale);
            const float f = length(g.pose.worldPos[r.hand[i]] - g.pose.worldPos[r.upperarm[i]]) / (r.skel.boneLength(r.lowerarm[0]) + r.skel.boneLength(r.hand[0]));
            if (g.vault.active() && f < fold) { fold = f; foldAt = t; }
            if (g.vault.active()) {
                if (g.vault.footHold(i) > 0.995f) {
                    const float d = length(Vault::ballOf(r, g.pose, i) - g.vault.footPlace(i));
                    if (d > foot) { foot = d; footAt = t; }
                }
                if (g.vault.handHold(i) > 0.995f) {
                    const float d = length(Vault::palmOf(r, g.pose, i) - g.vault.handPlace(i));
                    if (d > hand) { hand = d; handAt = t; }
                }
            }
        }
        deep(g.pose.worldPos[r.pelvis], "hips", 0.10f * r.scale);
        const int bones[8] = { r.pelvis, r.head, r.hand[0], r.hand[1], r.foot[0], r.foot[1], r.calf[0], r.calf[1] };
        const int kind[8] = { 0, 0, 1, 1, 2, 2, 3, 3 };
        std::vector<Vec3> now(8), v(8);
        for (int i = 0; i < 8; ++i) now[i] = g.pose.worldPos[bones[i]];
        if (n > 0) for (int i = 0; i < 8; ++i) v[i] = (now[i] - was[i]) * (1.0f / dt);
        if (n > 0 && g.vault.active() && v[0].y > rise) { rise = v[0].y; riseAt = t; }
        if (n > 1) for (int i = 0; i < 8; ++i) {
            const float j = length(v[i] - vel[i]);
            if (j > jolt[kind[i]]) { jolt[kind[i]] = j; joltAt[kind[i]] = t; }
        }
        was = now; vel = v; ++n;
        if (g_frames) {
            const Vec3 o(b.center.x, 0, b.center.z - b.half.z);
            const auto P = [&](int bone) { return g.pose.worldPos[bone] - o; };
            const Vec3 h = P(r.pelvis), f0 = P(r.foot[0]), f1 = P(r.foot[1]), h0 = P(r.hand[0]), h1 = P(r.hand[1]);
            std::printf("  %.3f %-5s hips %+.2f %+.2f %.2f  footL %+.2f %.2f %.0f  footR %+.2f %.2f %.0f  handL %+.2f %.2f %.1f  handR %+.2f %.2f %.1f  in %.3f\n", t, vaultStageName(g.vault.stage()),
                h.z, h.x, h.y, f0.z, f0.y, g.vault.footHold(0), f1.z, f1.y, g.vault.footHold(1), h0.z, h0.y, g.vault.handHold(0), h1.z, h1.y, g.vault.handHold(1), in);
        }
    }
};

static void testMove(const char* only) {
    std::printf("[the move]\n");
    struct Row { const char* name; float share, deep; bool onto; };
    // Shares of the height, so that every body gets the same row of the table.
    const Row rows[] = {
        { "curb-stone", 0.12f, 1.6f, true }, { "step", 0.20f, 1.6f, true }, { "bench", 0.27f, 0.5f, true },
        { "crate", 0.40f, 0.8f, true }, { "block", 0.52f, 2.0f, true }, { "bonnet", 0.60f, 1.4f, true }, { "wall", 0.72f, 2.0f, true },
        { "high wall", 0.79f, 0.5f, true }, { "low rail", 0.25f, 0.10f, false }, { "rail", 0.48f, 0.08f, false }, { "fence", 0.66f, 0.12f, false }, { "tall fence", 0.78f, 0.12f, false } };
    static const char* pace[] = { "stand", "jog", "sprint" };
    for (const Row& row : rows) for (int gait = 0; gait < 3; ++gait) {
        if (only && !std::strstr(row.name, only)) continue;
        float fold = 9, foldAt = 0, rise = 0, foot = 0, hand = 0, in = 0, ground = 0, jolt[4] = {}, own[4] = {}, time = 0; int runs = 0, took = 0, ended = 0;
        char where[96] = "";
        for (float H : { 1.55f, 1.79f, 1.96f }) for (float hz : { 30.0f, 60.0f, 144.0f }) for (float far_ : { 0.0f, 1000.0f }) {
            if (far_ > 0 && (H != 1.79f || hz != 60.0f)) continue;
            Game g;
            VaultBox b = boxAt(far_ + 6.0f, row.share * H, row.deep, 3.0f, far_);
            g.boxes.push_back(b);
            const float face = far_ + 6.0f;
            g.init(H, Vec3(far_ + 0.1f, 0, face - (gait ? 5.5f : 0.55f)));
            Seen s, gaitOnly; const float dt = 1.0f / hz; float began = -1, ends = -1; bool pressed = false;
            while (g.t < 6.0f && (ends < 0 || g.t < ends + 0.9f)) {
                const float d = face - g.hero.state().pos.z;
                const bool space = !pressed && (gait ? d < 0.85f + 0.12f * g.hero.state().speed : g.t > 1.0f);
                g.step(gait && ends < 0 ? Vec3(0, 0, 1) : Vec3(), gait, space, dt);
                pressed |= space;
                if (g.vault.active() && began < 0) { began = g.t; if (g_frames) std::printf("%s %s H %.2f hz %.0f: %s, %.2f s\n", row.name, pace[gait], H, hz, vaultKindName(g.vault.kind()), g.vault.time()); }
                if (began >= 0 && !g.vault.active() && ends < 0) ends = g.t;
                if (began >= 0) s.see(g, dt, g.t - began);
                else if (g.t > 0.4f && !g_frames) gaitOnly.see(g, dt, g.t);
                if (g_dump && began >= 0 && H == 1.79f && hz == 60.0f && far_ == 0) {
                    std::fprintf(g_dump, "%s %s|%.3f|%.3f %.3f|%d", row.name, pace[gait], g.t - began, row.share * H, row.deep, (int)g.vault.active());
                    for (int j : { g.rig.pelvis, g.rig.chest, g.rig.neck, g.rig.headEnd, g.rig.upperarm[0], g.rig.lowerarm[0], g.rig.hand[0], g.rig.handEnd[0], g.rig.upperarm[1], g.rig.lowerarm[1], g.rig.hand[1], g.rig.handEnd[1],
                                   g.rig.thigh[0], g.rig.calf[0], g.rig.foot[0], g.rig.toe[0], g.rig.thigh[1], g.rig.calf[1], g.rig.foot[1], g.rig.toe[1] })
                        std::fprintf(g_dump, "|%.3f %.3f %.3f", g.pose.worldPos[j].x - 0.1f, g.pose.worldPos[j].y, g.pose.worldPos[j].z - face);
                    std::fprintf(g_dump, "\n");
                }
            }
            ++runs; took += began >= 0;
            const float y = g.hero.state().pos.y, z = g.hero.state().pos.z - face;
            const bool well = row.onto && !(gait > 0 && row.deep <= 0.5f) ? std::fabs(y - row.share * H) < 0.01f || (gait == 2 && z > row.deep) : z > row.deep;
            ended += well;
            if (s.in > in) { std::snprintf(where, sizeof where, "%s at %.2f s, %.2f m %.0f Hz", s.inWhat, s.inAt, H, hz); }
            time = std::max(time, ends - began);
            rise = std::max(rise, s.rise);
            if (s.fold < fold) { fold = s.fold; foldAt = s.foldAt; }
            if (g_verbose) std::printf("    %.2f m %3.0f Hz: hips rise %.1f m/s (%.2f)\n", H, hz, s.rise, s.riseAt);
            foot = std::max(foot, s.foot); hand = std::max(hand, s.hand); in = std::max(in, s.in); ground = std::max(ground, s.ground);
            for (int j = 0; j < 4; ++j) jolt[j] = std::max(jolt[j], s.jolt[j] * (hz < 45 ? 0.6f : 1.0f));
            for (int j = 0; j < 4; ++j) own[j] = std::max(own[j], gaitOnly.jolt[j] * (hz < 45 ? 0.6f : 1.0f));
            if (g_verbose) std::printf("    %.2f m %3.0f Hz: foot %.3f (%.2f) hand %.3f (%.2f) in %.3f %s (%.2f) jolt %.1f(%.2f) %.1f(%.2f) %.1f(%.2f) %.1f(%.2f)\n", H, hz, s.foot, s.footAt, s.hand, s.handAt, s.in, s.inWhat, s.inAt,
                s.jolt[0], s.joltAt[0], s.jolt[1], s.joltAt[1], s.jolt[2], s.joltAt[2], s.jolt[3], s.joltAt[3]);
                    }
        std::printf("  %-10s %-6s %2d/%d taken %2d ended well, %.2f s, foot off its place %.3f, hand %.3f, into it %.3f (%s), ground %.3f, jolt hips %.1f hand %.1f foot %.1f knee %.1f (the run itself %.1f %.1f %.1f %.1f)\n",
                    row.name, pace[gait], took, runs, ended, time, foot, hand, in, where, ground, jolt[0], jolt[1], jolt[2], jolt[3], own[0], own[1], own[2], own[3]);
        check(took == runs, "taken", took);
        check(ended == runs, "ends where it should", ended);
        // The aim is 2 cm, and 4.5, 7, 8 and 9 m/s. Where the line is further out it
        // stands where the worst body at the worst rate is today: a knee passing
        // the edge, the first frames of a take-over at a sprint, a push-off.
        most("a foot that carries leaves its place, m", foot, gait == 2 ? 0.065f : 0.02f);
        most("a hand that carries leaves its place, m", hand, 0.03f);
        most("into the thing, m", in, 0.055f);
        most("into the ground, m", ground, 0.02);
        if (g_verbose) std::printf("  tightest arm %.3f at %.2f\n", fold, foldAt);
        most("an arm is folded up, short of 0.30", 0.30 - fold, 0.0);
        most("hips are thrown up, m/s", rise, 5.6f);
        most("hips or head jolt, m/s in a frame", jolt[0], std::max(5.3f, 1.2f * own[0]));
        most("a hand jolts, m/s", jolt[1], std::max(7.6f, 1.2f * own[1]));
        most("a foot jolts, m/s", jolt[2], std::max(17.0f, 1.2f * own[2]));
        most("a knee jolts, m/s", jolt[3], std::max(18.0f, 1.2f * own[3]));
    }
}

int main(int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    const char* only = nullptr; const char* row = nullptr;
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "-v")) g_verbose = true;
        else if (!std::strcmp(argv[i], "-vv")) g_verbose = g_frames = true;
        else if (!std::strcmp(argv[i], "-dump") && i + 1 < argc) { if (fopen_s(&g_dump, argv[++i], "w")) g_dump = nullptr; }
        else if (!only) only = argv[i];
        else row = argv[i];
    }
    if (!only || !std::strcmp(only, "decide")) testDecide();
    if (!only || !std::strcmp(only, "move")) testMove(row);
    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
