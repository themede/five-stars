// =============================================================================
//  touch_bump.cpp - somebody walked, run and sprinted into: when does he answer,
//  how fast is he thrown, do his feet stand. docs/touch/bump.md.
//
//  The player's whole frame against the real Crowd, in the order of main.cpp, 1 km
//  from the origin. What is measured is the drawn pose and the controller.
//
//    touch_bump.exe [table]          "table" prints every run, not only the worst
//    touch_bump.exe trace <gait> <face deg> <fps> [his m/s] [his height]       one run, frame by frame
//
//  Build: node tools\phys\ctest.js touch_bump --wx --dir build_bump
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /D_CRT_SECURE_NO_WARNINGS tests\touch_bump.cpp
//        src\anim\Melee.cpp src\anim\Knockdown.cpp src\anim\Locomotion.cpp
//        src\anim\Skeleton.cpp src\game\Crowd.cpp src\touch\BodyContact.cpp src\touch\Brush.cpp src\touch\Fist.cpp src\body\HitReact.cpp src\anim\BodyPlan.cpp src\touch\Underfoot.cpp src\touch\BodyShape.cpp src\body\BodyTypes.cpp src\game\CarContact.cpp
//        src\game\Character.cpp src\game\Physique.cpp src\game\Pedestrian.cpp
//        src\world\Sidewalks.cpp src\world\Roads.cpp src\damage\Wound.cpp
//        src\world\Ground.cpp src\world\Water.cpp
//        /Fobuild\tobj\ /Fe:build\touch_bump.exe
// =============================================================================
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "../src/game/Crowd.h"
#include "../src/body/HitReact.h"

using namespace pm;

static int g_red = 0;
static void check(bool ok, const char* what, double got, double want) {
    std::printf("  %s  %-58s %8.3f  (%.3f)\n", ok ? "ok  " : "FAIL", what, got, want);
    if (!ok) ++g_red;
}

struct Run {
    // what happened
    float delay = 9.0f;         // s from the first touch until his chest has gone 1 cm
    float before = 0.0f;        // m of air when his speed first jumped, > 0.05 is hit by nothing
    float closing = 0.0f;       // m/s at the touch
    float jump = 0.0f;          // m/s, the most his speed changed in one frame
    float top = 0.0f;           // m/s, the fastest his weight went after it
    float slip = 0.0f;          // m/s, a standing sole along the ground
    float jerk = 0.0f;          // m/s, his head from one frame to the next, the most
    float lift = 0.0f;          // m, his lowest bone over the ground while falling, the most
    float went = 0.0f;          // m he was moved altogether
    float along = 1.0f;         // cosine between that and the push
    float heroLost = 0.0f;      // m/s
    float held = 0.0f;          // s the player, stick forward, was under half his pace after it
    float past = 0.0f;          // m, how far the player is beyond him in the end
    int   steps = 0;
    bool  fell = false, heroFell = false, staggered = false, up = false, bad = false;
    float lies = 1.0f;          // cosine, from his feet to his head on the ground against the push
    float looked = 0.0f;        // cosine, his face against the way to the player, at the end
};

static Run run(int gait, float faceDeg, float fps, float height, float walks, bool trace) {
    const float dt = 1.0f / fps;
    const Vec3 O(1000.0f, 0.0f, -730.0f);
    static HumanRig mesh;
    if (mesh.skel.bones.empty()) mesh.build();
    Crowd c;
    c.init(&mesh, 1, 7u, 5000.0f);
    Actor& a = c.actor(0);
    const float meet = gait == 2 ? 6.5f : gait == 1 ? 4.0f : 2.4f;
    const float yaw = PI + faceDeg * DEG2RAD;
    const Vec3 own(std::sin(yaw), 0, std::cos(yaw));
    const float pace[3] = { 1.45f, 3.3f, 6.2f };
    a.phys = makePhysique(height, 0.0f); a.rig.build(height); a.radius = a.phys.radius();
    a.ctrl.init(O + Vec3(0, 0, meet) - own * (walks * meet / pace[gait]), yaw); a.ctrl.applyPhysique(a.phys);
    a.loco.init(&a.rig); a.loco.reset(a.ctrl.state());
    a.fall.init(&a.rig, 9u); a.fall.setBody(a.phys);
    a.brush.init(&a.rig); a.under.init(&a.rig); a.react->init(&a.rig, a.phys, 5u);
    a.fists.init(&a.rig, 21u); a.fists.setBody(a.phys); a.pose.init(a.rig.skel);
    a.held = a.unaware = true; a.nerve = 0.9f;

    const Physique body = makePhysique(1.79f, 0.0f);
    HumanRig rig; rig.build(body.height);
    Character me; me.init(O, 0.0f); me.applyPhysique(body);
    Locomotion loco; loco.init(&rig); loco.reset(me.state());
    Knockdown fall; fall.init(&rig, 3u); fall.setBody(body); fall.cfg.peopleProof = true;
    Brush brush; brush.init(&rig);
    Underfoot under; under.init(&rig);
    Pose pose; pose.init(rig.skel);

    Run r;
    float touchT = -1.0f, quiet = 0.0f, fast = 0.0f, stepOf = 0.0f;
    float slipNow = 0.0f;
    Vec3 chest0, was, wasHead, wasAnk[2], wasToe[2], start;
    bool stood[2] = {}, seen = false;
    const int frames = (int)(7.5f * fps);
    for (int f = 0; f < frames; ++f) {
        const float t = f * dt;
        const Vec3 dir = t > 0.2f && t < 0.2f + meet / pace[gait] + 1.4f ? Vec3(0, 0, 1) : Vec3();
        a.heldGo = own * walks;
        c.think(dt, me.state().pos, body.radius(), false, me.state().velocity);
        me.update(c.floor().bend(0, me.state().pos, dir), gait, dt);
        if (!fall.active()) me.addImpulse(brush.push(dt, me.state().velocity));
        c.setPlayerGround(&rig, &pose, under.raised());
        const Vec3 hisV = a.ctrl.state().velocity, myV = me.state().velocity;
        c.resolve(me, body.radius(), dt, &fall);
        const bool touching = !c.touches().empty();
        if (fall.active()) { fall.update(dt, me, pose); under.fall(dt, c.floor(), 0, fall, pose); }
        else { loco.update(me.state(), dt, pose); under.walk(dt, c.floor(), 0, me.state(), loco, pose); }
        c.animate(dt);
        const BrushBody b{ &brush, &rig, &pose, me.state().velocity, dir * pace[std::min(gait, 1)], me.mass(), fall.active(), false, false, true };
        c.touch(dt, &b);

        const HumanRig& g = a.rig;
        const Vec3 chest = a.pose.worldPos[(size_t)g.chest], head = a.pose.worldPos[(size_t)g.head];
        const Vec3 v = a.ctrl.state().velocity;
        for (const Vec3& p : a.pose.worldPos) r.bad = r.bad || !(std::fabs(p.x) < 1e5f);
        const float dv = seen ? lengthXZ(v - was) : 0.0f;
        if (touchT < 0.0f && touching && c.touches()[0].closing > 0.3f) {
            touchT = t; start = a.pos();
            r.closing = lengthXZ(myV - hisV);
            stepOf = lengthXZ(myV);
        }
        if (touchT < 0.0f) {
            // Thrown by nothing but air?
            if (dv > 0.6f) r.before = std::max(r.before, lengthXZ(a.pos() - me.state().pos) - 0.30f);
            chest0 = chest;
        } else {
            // Where the chest would be if nobody had come.
            const Vec3 free = chest0 + own * (walks * (t - touchT));
            if (r.delay > 8.0f && lengthXZ(chest - free) > 0.01f) r.delay = t - touchT;
            if (!r.fell || a.fall.phase() == FallPhase::Falling) r.jump = std::max(r.jump, dv);
            // Walking off afterwards is his own doing.
            if (a.fall.active() || t < touchT + 1.0f) r.top = std::max(r.top, lengthXZ(v));
            r.jerk = std::max(r.jerk, length(head - wasHead) / dt);
            if (lengthSq(dir) > 0.0f && t < touchT + 1.3f && lengthXZ(me.state().velocity) < 0.5f * pace[gait]) r.held += dt;
            if (t - touchT < 0.5f) r.heroLost = std::max(r.heroLost, stepOf - lengthXZ(me.state().velocity));
        }
        if (a.fall.shoved()) {
            r.staggered = true;
            r.steps = std::max(r.steps, a.fall.steps());
        } else r.staggered = r.staggered || a.fall.staggering();
        for (int i = 0; i < 2; ++i) {
            const Vec3 an = a.pose.worldPos[(size_t)g.foot[i]], to = a.pose.worldPos[(size_t)g.toe[i]];
            const bool stands = a.fall.shoved() ? a.fall.planted(i) : a.fall.staggering();
            // The end that moved less: up on the ball the ankle goes round it.
            if (i == 0) slipNow = 0.0f;
            if (stands && stood[i]) slipNow = std::max(slipNow, std::min(lengthXZ(an - wasAnk[i]), lengthXZ(to - wasToe[i])) / dt);
            r.slip = std::max(r.slip, slipNow);
            stood[i] = stands; wasAnk[i] = an; wasToe[i] = to;
        }
        if (a.fall.phase() == FallPhase::Falling || a.fall.phase() == FallPhase::Down) {
            float low = 9.0f;
            for (const Vec3& p : a.pose.worldPos) low = std::min(low, p.y);
            r.lift = std::max(r.lift, low);
        }
        if (a.fall.phase() == FallPhase::Falling) r.fell = true;
        if (a.fall.phase() == FallPhase::Down) {
            const Vec3 d = head - (a.pose.worldPos[(size_t)g.foot[0]] + a.pose.worldPos[(size_t)g.foot[1]]) * 0.5f;
            r.lies = normalizeSafe(Vec3(d.x, 0, d.z), Vec3(0, 0, 1)).z;
        }
        r.heroFell = r.heroFell || fall.active();
        if (touchT >= 0.0f && a.fall.active()) r.went = std::max(r.went, lengthXZ(a.pos() - start));
        if (touchT >= 0.0f && a.fall.active() && t < touchT + 1.2f && lengthXZ(a.pos() - start) > 0.10f) r.along = normalizeSafe(a.pos() - start, Vec3()).z;
        quiet = !a.fall.active() && touchT >= 0.0f ? quiet + dt : 0.0f;
        r.up = quiet > 0.2f;
        if (quiet > 0.7f && r.looked == 0.0f) {
            const Vec3 face = rotate(a.pose.worldRot[(size_t)g.head], Vec3(0, 0, 1));
            const Vec3 to = me.state().pos - a.pos();
            r.looked = dot(normalizeSafe(Vec3(face.x, 0, face.z), Vec3()), normalizeSafe(Vec3(to.x, 0, to.z), Vec3()));
        }
        fast = std::max(fast, lengthXZ(v));
        if (trace && touchT >= -1.0f && t > 0.3f)
            std::printf("%6.3f %s apart %.3f | his z %6.3f x %6.3f v %5.2f ph %d tilt %.2f steps %d feet %d%d | head y %.2f at %5.1f | my v %5.2f | slip %.3f\n", t,
                        touching ? "T" : " ", lengthXZ(a.pos() - me.state().pos), a.pos().z - O.z - meet, a.pos().x - O.x, lengthXZ(v),
                        (int)a.fall.phase(), a.fall.tilt(), a.fall.steps(), (int)a.fall.planted(0), (int)a.fall.planted(1), head.y, length(head - wasHead) / dt,
                        lengthXZ(me.state().velocity), slipNow);
        r.past = me.state().pos.z - a.pos().z;
        was = v; wasHead = head; seen = true;
    }
    return r;
}

int main(int argc, char** argv) {
    if (argc >= 5 && !std::strcmp(argv[1], "trace")) {
        run(std::atoi(argv[2]), (float)std::atof(argv[3]), (float)std::atof(argv[4]), argc > 6 ? (float)std::atof(argv[6]) : 1.79f, argc > 5 ? (float)std::atof(argv[5]) : 0.0f, true);
        return 0;
    }
    const bool table = argc > 1 && !std::strcmp(argv[1], "table");
    const char* name[3] = { "walked", "run", "sprinted" };
    const float fps[] = { 15, 20, 36, 60, 144 };
    const struct { const char* n; float face, walks; } how[] = {
        { "his face", 0, 0 }, { "his side", 90, 0 }, { "his back", 180, 0 }, { "he comes", 0, 1.4f }, { "he goes", 180, 1.0f } };
    for (int g = 0; g < 3; ++g) {
        std::printf("[%d] %s into\n", g + 1, name[g]);
        Run w; w.delay = 0; w.looked = 1; w.along = 1;
        int past = 0, stood = 0, n = 0, falls = 0, still = 0, notUp = 0, most = 0, least = 99, met = 0;
        float farthest = 0, over = 0, jumpOver = -9, slowest = 9;
        for (const auto& h : how) for (float f : fps) for (float tall : { 1.60f, 1.79f, 1.95f }) {
            const Run r = run(g, h.face, f, tall, h.walks, false);
            ++n;
            const float mv = makePhysique(tall, 0.0f).mass, mh = makePhysique(1.79f, 0.0f).mass;
            const float fair = r.closing * mh / (mh + mv);         // what two bodies share out
            const float pre = h.walks;
            if (table) std::printf("   %-9s %3.0f fps %.2f m: touch at %4.1f m/s, answers %.3f s, jump %.2f top %.2f (share %.2f) went %.2f along %.2f slip %.3f head %.1f steps %d%s%s lost %.2f looks %.2f lies %.2f\n",
                                   h.n, f, tall, r.closing, r.delay, r.jump, r.top, fair, r.went, r.along, r.slip, r.jerk, r.steps, r.staggered ? " staggers" : "", r.fell ? " FALLS" : "", r.heroLost, r.looked, r.lies);
            if (r.bad) { w.bad = true; continue; }
            if (r.heroFell) w.heroFell = true;
            w.before = std::max(w.before, r.before);
            if (r.closing < 0.5f) continue;                       // went round him
            ++met;
            w.delay = std::max(w.delay, r.delay - std::max(0.0f, 1.0f / f - 0.02f));
            falls += r.fell; still += !r.staggered; notUp += !r.up;
            most = std::max(most, r.steps); least = std::min(least, r.steps);
            farthest = std::max(farthest, r.went);
            slowest = std::min(slowest, r.heroLost);
            if (h.walks == 0.0f) w.held = std::max(w.held, r.held);
            over = std::max(over, r.top - (fair * 1.15f * 1.35f + pre + 0.3f));
            // In one frame no more than that frame's part of the push.
            jumpOver = std::max(jumpOver, r.jump - (fair * 1.15f * 1.35f * std::min(1.0f, (1.0f / f) / 0.11f) + 0.45f + 30.0f / f * 0.4f));
            w.lies = std::min(w.lies, r.lies);
            w.slip = std::max(w.slip, r.slip);
            w.lift = std::max(w.lift, r.lift);
            if (h.walks == 0.0f) past += r.past > 0.0f, ++stood;
            w.jerk = std::max(w.jerk, r.jerk);
            if (r.went > 0.25f && h.walks == 0.0f) w.along = std::min(w.along, r.along);
            if (r.staggered && !r.fell) w.looked = std::min(w.looked, r.looked);
        }
        std::printf("      %d of %d met, %d fell, %d without a step; %d..%d steps, up to %.2f m; head at most %.1f m/s\n", met, n, falls, still, least, most, farthest, w.jerk);
        check(!w.bad, "every number is a number", w.bad, 0);
        check(met >= n * 2 / 3, "most of them are met at all", met, n * 2 / 3);
        check(w.before <= 0.18f, "nobody is thrown before he is touched, m of air", w.before, 0.18);
        check(w.delay <= (g ? 0.05f : 0.08f), "his chest has gone 1 cm this long after the touch, s", w.delay, g ? 0.05 : 0.08);
        check(jumpOver <= 0.0f, "his speed comes with the push, not in a frame, m/s over", jumpOver, 0);
        check(over <= 0.0f, "and is not more than the push gives, m/s over", over, 0);
        check(w.slip <= 0.12f, "standing feet stand, m/s", w.slip, 0.12);
        check(w.along >= 0.35f, "he goes the way he was pushed, cosine", w.along, 0.35);
        check(w.lies >= -0.2f, "and falls that way or aside, not back onto who pushed", w.lies, -0.2);
        check(!w.heroFell, "the player keeps his feet", w.heroFell, 0);
        check(slowest >= (g ? 0.35f : 0.10f), "and feels it, m/s lost", slowest, g ? 0.35 : 0.10);
        if (g) check(w.held <= 0.35f, "and runs on through him: under half his pace, s", w.held, 0.35);
        check(notUp == 0, "he is up again in the end", notUp, 0);
        if (g < 2) check(past * 10 >= stood * 9, "nobody blocks the way: the player is past him", past, stood);
        if (g == 0) { check(falls == 0, "nobody falls from a walk", falls, 0);
                      check(farthest <= 1.6f, "a few steps, m", farthest, 1.6); }
        if (g == 1) { check(still == 0, "everybody has to step", still, 0);
                      check(falls <= met / 3, "few of them fall", falls, met / 3); }
        if (g == 2) { check(falls >= met * 2 / 3, "most of them fall", falls, met * 2 / 3);
                      check(farthest <= 4.0f, "where they are pushed, not across the street, m", farthest, 4.0); }
        if (g < 2) check(w.looked >= 0.3f, "then he looks at who it was, cosine", w.looked, 0.3);
    }
    std::printf("\n%s (%d)\n", g_red ? "FAILED" : "PASSED", g_red);
    return g_red ? 1 : 0;
}
